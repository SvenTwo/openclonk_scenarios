"""Static material-grid topology checks, not a Clonk movement or fluid simulation."""
from array import array
from collections import Counter
import math
from pathlib import Path
import re
import struct

from .compiler import load_catalog, make_artifacts, read_bmp_indices


def _densities(repo):
    result = {'Sky': 0}
    for path in (Path(repo)/'planet/Material.ocg').glob('*.ocm'):
        text = path.read_text(errors='replace')
        name = re.search(r'^Name=(.+)$', text, re.M)
        density = re.search(r'^Density=(\d+)', text, re.M)
        if name:
            result[name[1].strip()] = int(density[1]) if density else 0
    return result


def _flood(mask, width, height, seeds):
    visited = bytearray(len(mask))
    queue = array('I')
    for seed in seeds:
        if 0 <= seed < len(mask) and mask[seed] and not visited[seed]:
            visited[seed] = 1
            queue.append(seed)
    cursor = 0
    while cursor < len(queue):
        cell = queue[cursor]; cursor += 1
        x = cell % width
        neighbors = []
        if x: neighbors.append(cell-1)
        if x+1 < width: neighbors.append(cell+1)
        if cell >= width: neighbors.append(cell-width)
        if cell+width < len(mask): neighbors.append(cell+width)
        for neighbor in neighbors:
            if mask[neighbor] and not visited[neighbor]:
                visited[neighbor] = 1
                queue.append(neighbor)
    return visited, len(queue)


def _component_sizes(mask, width, height):
    visited = bytearray(len(mask)); sizes = []
    for seed in range(len(mask)):
        if not mask[seed] or visited[seed]: continue
        queue = array('I', [seed]); visited[seed] = 1; cursor = 0
        while cursor < len(queue):
            cell = queue[cursor]; cursor += 1; x = cell % width
            neighbors = []
            if x: neighbors.append(cell-1)
            if x+1 < width: neighbors.append(cell+1)
            if cell >= width: neighbors.append(cell-width)
            if cell+width < len(mask): neighbors.append(cell+width)
            for neighbor in neighbors:
                if mask[neighbor] and not visited[neighbor]:
                    visited[neighbor] = 1; queue.append(neighbor)
        sizes.append(len(queue))
    return sorted(sizes, reverse=True)


def _clearance_mask(dry, width, height, body_width, body_height):
    """Integer rectangle erosion using blocked-cell prefix sums; outside is blocked."""
    stride = width+1
    sums = array('I', [0]) * ((width+1)*(height+1))
    for y in range(height):
        row = 0
        for x in range(width):
            row += not dry[y*width+x]
            sums[(y+1)*stride+x+1] = sums[y*stride+x+1]+row
    left, top = body_width//2, body_height//2
    right, bottom = body_width-left, body_height-top
    mask = bytearray(len(dry))
    for y in range(top, height-bottom+1):
        y0, y1 = y-top, y+bottom
        for x in range(left, width-right+1):
            x0, x1 = x-left, x+right
            blocked = sums[y1*stride+x1]-sums[y0*stride+x1]-sums[y1*stride+x0]+sums[y0*stride+x0]
            if blocked == 0: mask[y*width+x] = 1
    return mask


def _long_boundaries(solid, width, height, zoom, limit=8):
    """Diagnostic long axis-aligned label edges; never an organicness verdict."""
    runs = []
    for orientation in ('horizontal', 'vertical'):
        outer = height if orientation == 'horizontal' else width
        inner = width if orientation == 'horizontal' else height
        for boundary in range(1, outer):
            start = None; previous = None
            for along in range(inner+1):
                pair = None
                if along < inner:
                    if orientation == 'horizontal':
                        pair = (solid[(boundary-1)*width+along], solid[boundary*width+along])
                    else:
                        pair = (solid[along*width+boundary-1], solid[along*width+boundary])
                    if pair[0] == pair[1]: pair = None
                if pair != previous:
                    if start is not None and along-start >= 2:
                        if orientation == 'horizontal':
                            a, b = [start*zoom,boundary*zoom], [along*zoom,boundary*zoom]
                        else:
                            a, b = [boundary*zoom,start*zoom], [boundary*zoom,along*zoom]
                        runs.append({'orientation':orientation,'start':a,'end':b,'length':(along-start)*zoom,'values':list(previous)})
                    start = along if pair is not None else None
                    previous = pair
    return sorted(runs,key=lambda r:(-r['length'],r['orientation'],r['start']))[:limit]


def analyze_maps(foreground, background, zoom, repo, anchors, clearance_width=8, clearance_height=20):
    """Analyze BMP bytes. Anchors are landscape-pixel rectangle centers.

    anchors: {surface_entrance:[x,y], cave_chambers:{name:[x,y],...},
              ocean:[x,y] (optional), water_surface_y:number (optional)}.
    `cave_chamber:[x,y]` is shorthand for a single chamber. Four-neighbor dry-air
    paths and axis-aligned rectangle clearance are measured, not walking/jumping.
    Ocean risk is a conservative static hydrostatic reachability test below its
    waterline; it excludes above-water sky routes and is not a fluid simulator.
    """
    if isinstance(zoom,bool) or not isinstance(zoom,int) or zoom<=0:
        raise ValueError('Map zoom must be a positive integer')
    for dimension in (clearance_width,clearance_height):
        if isinstance(dimension,bool) or not isinstance(dimension,(int,float)) or not math.isfinite(dimension) or dimension<=0:
            raise ValueError('Clearance dimensions must be positive finite landscape-pixel sizes')
    try:
        width,height,fg = read_bmp_indices(foreground)
        bw,bh,bg = read_bmp_indices(background)
    except (ValueError, struct.error) as error:
        raise ValueError('Invalid indexed terrain BMP: '+str(error)) from error
    if (bw,bh)!=(width,height) or width<=0 or height<=0 or len(fg)!=width*height or len(bg)!=width*height:
        raise ValueError('Foreground/background BMP dimensions or pixel buffers are inconsistent')
    if width*height > 16000000: raise ValueError('Layout analysis is limited to 16 million map cells')
    _,indices,_ = load_catalog(repo)
    density = _densities(repo)
    names = ['Sky' if index==0 else indices.get(index,'').split('-')[0] for index in range(256)]
    unknown = sorted(index for index in set(fg) | set(bg) if index and not names[index])
    if unknown: raise ValueError(f'Map contains unknown material indices: {unknown}')
    dry = bytearray(density.get(names[index],0)<25 for index in fg)
    liquid = bytearray(25<=density.get(names[index],0)<50 for index in fg)
    solid = bytearray(density.get(names[index],0)>=50 for index in fg)
    body_width,body_height = math.ceil(clearance_width/zoom),math.ceil(clearance_height/zoom)
    clearance = _clearance_mask(dry,width,height,body_width,body_height)
    errors=[];warnings=[];locations={}
    def locate(name, point):
        if not isinstance(point,(list,tuple)) or len(point)!=2 or any(isinstance(v,bool) or not isinstance(v,(int,float)) or not math.isfinite(v) for v in point):
            raise ValueError(f'{name}: anchor must be a finite [x,y] point')
        x,y=math.floor(point[0]/zoom),math.floor(point[1]/zoom)
        result={'position':list(point),'map_cell':[x,y],'in_bounds':0<=x<width and 0<=y<height}
        locations[name]=result
        if not result['in_bounds']:
            errors.append(f'{name}: anchor is outside the world');return None
        index=y*width+x
        result.update(material=names[fg[index]],background=names[bg[index]],dry=bool(dry[index]),clearance=bool(clearance[index]))
        return index
    if not isinstance(anchors,dict) or 'surface_entrance' not in anchors:
        raise ValueError('Layout checks require a surface_entrance anchor')
    entrance=locate('surface_entrance',anchors['surface_entrance'])
    chambers=dict(anchors.get('cave_chambers',{}))
    if 'cave_chamber' in anchors:chambers.setdefault('chamber',anchors['cave_chamber'])
    if not chambers:raise ValueError('Layout checks require cave_chamber or nonempty cave_chambers')
    chamber_cells={name:locate('chamber:'+name,point) for name,point in sorted(chambers.items())}
    entrance_seed=[] if entrance is None else [entrance]
    dry_reach,dry_count=_flood(dry,width,height,entrance_seed)
    clear_reach,clear_count=_flood(clearance,width,height,entrance_seed)
    if entrance is not None and not dry[entrance]:errors.append('surface_entrance: anchor is not dry traversable material')
    if entrance is not None and not clearance[entrance]:errors.append('surface_entrance: requested body rectangle does not fit')
    connectivity={}
    for name,cell in chamber_cells.items():
        connected=cell is not None and bool(dry_reach[cell]);body_connected=cell is not None and bool(clear_reach[cell])
        connectivity[name]={'dry_connected':connected,'clearance_connected':body_connected}
        if not connected:errors.append(f'{name}: no dry-cell route from the surface entrance')
        elif not body_connected:errors.append(f'{name}: dry route exists but requested body clearance is disconnected')
    ocean_report={'checked':False,'model':'static hydrostatic reachability at or below water surface'}
    if 'ocean' in anchors:
        ocean=locate('ocean',anchors['ocean'])
        if ocean is None or names[fg[ocean]]!='Water':
            errors.append('ocean: anchor must be in Water')
        else:
            watermask=bytearray(names[index]=='Water' for index in fg)
            water_component,water_count=_flood(watermask,width,height,[ocean])
            inferred=min(index//width for index,yes in enumerate(water_component) if yes)
            water_y=anchors.get('water_surface_y',inferred*zoom)
            if isinstance(water_y,bool) or not isinstance(water_y,(int,float)) or not math.isfinite(water_y) or not 0<=water_y<height*zoom:
                raise ValueError('water_surface_y must lie inside the world')
            row=math.floor(water_y/zoom)
            flooding_mask=bytearray(not solid[index] and index//width>=row for index in range(len(fg)))
            seeds=[index for index,yes in enumerate(water_component) if yes and flooding_mask[index]]
            reached,flood_count=_flood(flooding_mask,width,height,seeds)
            threatened={name:cell is not None and bool(reached[cell]) for name,cell in chamber_cells.items()}
            flooded_tunnel_cells=sum(bool(reached[index]) and names[fg[index]]=='Tunnel' for index in range(len(fg)))
            ocean_report.update(checked=True,water_surface_y=water_y,waterline_source='explicit' if 'water_surface_y' in anchors else 'top of connected Water component',
                                source_water_cells=water_count,potential_flood_cells=flood_count,chambers_at_risk=threatened,
                                potentially_flooded_tunnel_cells=flooded_tunnel_cells,any_cave_connection=bool(flooded_tunnel_cells or any(threatened.values())))
            if flooded_tunnel_cells:
                errors.append(f'ocean has a non-solid route into {flooded_tunnel_cells} dry Tunnel cells at or below its waterline')
            for name,risk in threatened.items():
                if risk:errors.append(f'{name}: ocean has a non-solid route into the chamber at or below its waterline')
    else:warnings.append('Ocean connection was not checked because no ocean anchor was supplied')
    sizes=_component_sizes(dry,width,height)
    materials=Counter(names[index] for index in fg)
    return {'success':not errors,'errors':errors,'warnings':warnings,
            'assumptions':['Static map pixels before native chunk expansion and simulation',
                           'Four-neighbor connectivity; rectangular body has no rotation, gravity, jumps or digging',
                           'Clearance uses ceil(body size / MapZoom), centered with even-cell ties toward top/left',
                           'Flooding is a static waterline model, not a guarantee about engine fluid dynamics',
                           'Long straight boundary metrics are diagnostic, not a judgment that terrain is unnatural'],
            'map_size':[width,height],'world_size':[width*zoom,height*zoom],'map_zoom':zoom,
            'clearance':{'landscape_size':[clearance_width,clearance_height],'map_cells':[body_width,body_height]},
            'anchors':locations,'chambers':connectivity,'ocean':ocean_report,
            'metrics':{'material_cells':dict(sorted(materials.items())),'dry_cells':sum(dry),'liquid_cells':sum(liquid),'solid_cells':sum(solid),
                       'dry_component_count':len(sizes),'largest_dry_components':sizes[:10],
                       'entrance_dry_component_cells':dry_count,'entrance_clearance_component_cells':clear_count,
                       'longest_axis_aligned_boundaries':_long_boundaries(solid,width,height,zoom),
                       'longest_axis_aligned_material_boundaries':_long_boundaries(fg,width,height,zoom)}}


def verify_landscape(world, repo, anchors=None, clearance_width=8, clearance_height=20):
    """Compile a resolved world and report static connectivity/clearance/flooding checks."""
    files,manifest=make_artifacts(world,repo)
    if anchors is None:anchors=world.get('layout_checks',{})
    report=analyze_maps(files['MapFg.bmp'],files['MapBg.bmp'],manifest['map_zoom'],repo,anchors,clearance_width,clearance_height)
    report['input_hash']=manifest['input_hash']
    return report


def verify_scenario(scenario, repo, anchors, clearance_width=8, clearance_height=20):
    """Analyze an already compiled unpacked scenario without recompiling its hierarchy."""
    import json
    scenario=Path(scenario)
    manifest=json.loads((scenario/'manifest.json').read_text())
    report=analyze_maps((scenario/'MapFg.bmp').read_bytes(),(scenario/'MapBg.bmp').read_bytes(),manifest['map_zoom'],repo,anchors,clearance_width,clearance_height)
    report['input_hash']=manifest.get('input_hash')
    return report
