"""Catalogue-driven biome populations, resolved against final terrain during detailing."""
from __future__ import annotations
import copy
import json
import math
from pathlib import Path
import random
import re
from functools import lru_cache

from .model import WorldError, has_protected_content, semantic_node, stable_hash
from .terrain import flatten_terrain, material_at, is_solid

CATALOGUE = Path(__file__).resolve().parents[1] / 'library/environment-objects.json'
BIOMES = {
    'coastal': {'beach'}, 'beach': {'beach'}, 'desert': {'desert'},
    'forest': {'forest','grassland'}, 'grassland': {'grassland'},
    'swamp': {'swamp'}, 'cave': {'cave','underground'},
    'alpine': {'mountain','tundra'}, 'mountain': {'mountain'},
    'village': {'village'}, 'industrial': {'industrial'}, 'ruins': {'ruins'},
    'water': {'water'}, 'volcanic': {'volcanic'}, 'sky': {'sky'},
}
MODES = {'surface','water','air','ceiling','buried'}
# Executable defaults are intentionally separate from catalogue API documentation.
# These exact calls are verified by the compiler's definition-specific allowlist.
SAFE_SETUP = {
    'Vine':[{'method':'AdjustPosition','args':[]}],
    'Flower':[{'method':'SetSkin','args':[0]}],
    'Squid':[{'method':'SetFriendly','args':[True]}],
    'EnvPack_Candle':[{'method':'SetOn','args':[True]}],
    'EnvPack_CandleSmall':[{'method':'SetOn','args':[True]}],
    'EnvPack_Lantern':[{'method':'SetOn','args':[True]}],
}


def load_catalogue():
    try:
        data=json.loads(CATALOGUE.read_text())
    except (OSError,ValueError) as error:
        raise WorldError(f'Environment object catalogue unavailable: {error}') from None
    if data.get('version')!=1 or not isinstance(data.get('objects'),list):
        raise WorldError('Unsupported environment object catalogue')
    return data


def catalogue_hash():
    return stable_hash(load_catalogue())


def _number(value,name,minimum=0,maximum=100000):
    if isinstance(value,bool) or not isinstance(value,(int,float)) or not math.isfinite(value) or not minimum<=value<=maximum:
        raise WorldError(f'ecosystem {name} must be between {minimum} and {maximum}')
    return value


def intent_parameters(intent,params):
    """Apply explicit Include:/Exclude: text directives; prose is not parsed."""
    result=copy.deepcopy(params)
    if not intent:return result
    for line in intent.splitlines():
        match=re.match(r'^\s*(Include|Exclude)\s*:\s*(.*?)\s*$',line,re.I)
        if not match:continue
        values=[value.strip() for value in match[2].split(',') if value.strip()]
        if any(not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*',value) for value in values):
            raise WorldError('Ecosystem Include:/Exclude: directives require comma-separated definition IDs')
        field=match[1].lower()
        result[field]=list(dict.fromkeys([*result.get(field,[]),*values]))
    return result


def ecosystem_recipe(params,seed):
    """Produce stable object leaves. Position solving happens after terrain composition."""
    p=params;biome=p.get('biome','forest')
    if biome not in BIOMES:raise WorldError(f'Unknown ecosystem biome {biome}')
    width=_number(p.get('width',400),'width',1)
    height=_number(p.get('height',240),'height',1)
    surface=_number(p.get('surface_y',height*.65),'surface_y',-100000)
    density=_number(p.get('density',1),'density',0,20)
    showcase=p.get('showcase',False)
    if not isinstance(showcase,bool) or not isinstance(p.get('use_defaults',True),bool):
        raise WorldError('ecosystem showcase and use_defaults must be booleans')
    include=p.get('include',[]);exclude=p.get('exclude',[])
    if any(not isinstance(v,list) or any(not isinstance(i,str) for i in v) for v in (include,exclude)):
        raise WorldError('ecosystem include/exclude must be lists of definition IDs')
    catalogue=load_catalogue();entries={entry['id']:entry for entry in catalogue['objects']}
    unknown=(set(include)|set(exclude))-set(entries)
    if unknown:raise WorldError('Unknown ecosystem definitions: '+', '.join(sorted(unknown)))
    groups=set(p.get('_definition_groups',['Objects.ocd']))
    selected=[]
    for ident,entry in sorted(entries.items()):
        requested=ident in include
        habitat=bool(set(entry.get('habitats',[])) & (BIOMES[biome]|{'any'}))
        if ident in exclude or not (requested or p.get('use_defaults',True) and habitat and entry.get('auto_select',True)):continue
        placement=entry.get('placement',{})
        unsupported=(entry.get('automation')=='helper' or placement.get('mode') not in MODES
                     or entry.get('definition_group','Objects.ocd') not in groups)
        if unsupported:
            if requested:raise WorldError(f'{ident}: helper/unsupported placement or definition group not enabled')
            continue
        required=[call for call in entry.get('setup',[]) if not call.get('optional',True)]
        if required and ident not in SAFE_SETUP:
            raise WorldError(f'{ident}: required setup needs an explicit authored configuration; catalogue examples are not executable defaults')
        selected.append(entry)
    result=[]
    # Showcase chooses one of every compatible entry. Normal density is per-kind;
    # per-definition slots do not move when density changes.
    for rank,entry in enumerate(selected):
        ident=entry['id'];placement=entry['placement'];mode=placement['mode']
        category=entry.get('category','prop')
        base=1 if showcase or category in ('structure','vehicle','environment','prop') else max(1,int(width/(160 if category in ('vegetation','resource') else 350)))
        count=0 if density==0 else (1 if showcase else max(0,math.ceil(base*density)))
        if len(result)+count>1000:raise WorldError('ecosystem population exceeds 1000 objects')
        object_width=max(1,float(placement.get('width',8)))
        object_height=max(1,int(math.ceil(placement.get('height',8))))
        anchor='bottom' if ident=='Coral' else placement.get('anchor','bottom' if mode=='surface' else 'origin')
        half=math.ceil(object_width/2)
        for index in range(count):
            rng=random.Random(f'{seed}:ecosystem:{ident}:{index}')
            if index==0:
                x=(rank+.5)*width/max(1,len(selected))
            else:x=rng.uniform(min(half+4,width/2),max(width-half-4,width/2))
            x=max(min(half+4,width/2),min(x,max(width-half-4,width/2)))
            requested=surface
            if mode=='water':
                requested=p.get('water_floor_y',surface+height*.3) if anchor=='bottom' else p.get('water_y',surface+height*.15)
            elif mode=='air':requested=p.get('air_y',max(object_height,surface-height*.3))
            elif mode=='ceiling':requested=p.get('ceiling_y',max(0,surface-height*.5))
            elif mode=='buried':
                depth=p.get('buried_depth')
                if depth is not None:
                    if not isinstance(depth,list) or len(depth)!=2:
                        raise WorldError('ecosystem buried_depth requires [minimum, maximum] offsets')
                    low=_number(depth[0],'buried_depth minimum');high=_number(depth[1],'buried_depth maximum')
                    if high<low:raise WorldError('ecosystem buried_depth maximum must not be below minimum')
                    requested=surface+rng.uniform(low,high)
                else:requested=surface+object_height+16
            requested=_number(requested,'placement y',-100000)
            constraint={
                'mode':mode,'ecology':True,'requested_y':requested,
                'search':p.get('support_search',height),
                'bounds':[0,0,width,height],
                'clearance_width':object_width,'clearance_height':max(object_height,int(placement.get('clearance',0))),
                'support_offsets':[-half,0,half] if category in ('structure','vehicle') else [0],
                'substrate':placement.get('substrate',[]),
                'allowed':(placement.get('allowed_materials',[]) or ['Water']) if mode=='water' else (placement.get('allowed_materials',[]) or ['Earth','Rock','Sand','SandDry','Granite']) if mode=='buried' else ['Sky','Tunnel'],
                'water_floor':mode=='water' and anchor=='bottom',
                'avoid_overlap':category in ('structure','vehicle'),
                'root_margin':(min(3,object_height//2) if ident=='Grass' else min(12,object_height//4) if ident.startswith(('Tree_','Deco_Tree_')) else 0) if mode=='surface' else 0,
                'root_spacing':12 if ident.startswith(('Tree_','Deco_Tree_')) and mode=='surface' else 0,
                'ground_relief':min(20,object_height//2) if ident=='BigRock' and mode=='surface' else 0,
                'requested_x':round(x,4),
                'x_search':p.get('x_search',width if showcase and category in ('structure','vehicle') else max(16,width/max(1,len(selected)))),
            }
            child={'id':f'{ident}-{index}','kind':'object','definition':ident,
                   'position':[round(x,4),round(requested,4)],'anchor':anchor,'_placement':constraint}
            if ident in SAFE_SETUP:child['setup']=copy.deepcopy(SAFE_SETUP[ident])
            if entry.get('properties'):child['properties']=copy.deepcopy(entry['properties'])
            result.append(child)
    return result


def resolve_ecology_placements(world):
    """Resolve support, medium and clearance against final pixel-center terrain."""
    terrain,objects=flatten_terrain(world)
    zoom=world['map_zoom'];world_width=world['width'];world_height=world['height']
    # Spatial bins bound the work for large multi-biome worlds: only nearby
    # ordered terrain operations can affect a queried map pixel.
    bins={};tile=128
    for item in terrain:
        poly=item[3];lo_x=min(p[0] for p in poly);hi_x=max(p[0] for p in poly)
        lo_y=min(p[1] for p in poly);hi_y=max(p[1] for p in poly)
        for tx in range(max(0,math.floor(lo_x/tile)),min(math.floor(world_width/tile),math.floor(hi_x/tile))+1):
            for ty in range(max(0,math.floor(lo_y/tile)),min(math.floor(world_height/tile),math.floor(hi_y/tile))+1):
                bins.setdefault((tx,ty),[]).append(item)
    @lru_cache(maxsize=None)
    def cell(mx,my):
        if not 0<=mx<world_width//zoom or not 0<=my<world_height//zoom:return None
        return material_at(bins.get((math.floor((mx+.5)*zoom/tile),math.floor((my+.5)*zoom/tile)),[]),mx*zoom,my*zoom,zoom).split('-')[0]
    def material(x,y):return cell(math.floor(x/zoom),math.floor(y/zoom))
    def solid(x,y):
        m=material(x,y);return m is not None and is_solid(m)
    occupied=[]
    for node,ox,oy in objects:
        p=node.get('_placement',{})
        if not p.get('ecology') or has_protected_content(node):continue
        mode=p['mode'];half=math.ceil(p.get('clearance_width',1)/2)
        height=math.ceil(p.get('clearance_height',zoom));contacts=p.get('support_offsets',[0])
        bounds=p.get('bounds',[0,0,world_width,world_height]);left=ox+bounds[0];top=oy+bounds[1]
        right=left+bounds[2];bottom=top+bounds[3]
        origin_x=round(ox+p.get('requested_x',node['position'][0]));origin_y=round(oy+p['requested_y'])
        radius=int(p.get('search',100));xradius=int(p.get('x_search',0))
        xs=range(max(math.ceil(left+half),origin_x-xradius),min(math.floor(right-half),origin_x+xradius)+1,zoom)
        xs=sorted(set([origin_x,*xs]),key=lambda v:(abs(v-origin_x),v))
        ys=range(max(0,math.ceil(top),int((origin_y-radius)//zoom)*zoom),min(world_height-zoom,math.floor(bottom),int((origin_y+radius)//zoom)*zoom)+1,zoom)
        ys=sorted(ys,key=lambda v:(abs(v-origin_y),v))
        allowed=p.get('allowed',['Water'])
        substrate=p.get('substrate',[])
        if isinstance(substrate,str):substrate=[substrate]
        def clear_rect(x,y,start,end,media,root_margin=0):
            steps=set(range(start,end+1,zoom))|{start,end}
            return all(material(x+dx,y+dy) in media for dx in (-half,0,half) for dy in steps
                       if not (dx and root_margin and dy>-root_margin))
        def acceptable(x,y):
            if not left+half<=x<=right-half or not 0<=x<world_width:return False
            if mode=='surface':
                if y-height<top or y>bottom:return False
                if not all(solid(x+dx,y) and material(x+dx,y-zoom) in ('Sky','Tunnel') for dx in contacts):return False
                if substrate and material(x,y) not in substrate:return False
                return clear_rect(x,y,-height,-zoom,('Sky','Tunnel'),max(p.get('root_margin',0),p.get('ground_relief',0)))
            if mode=='water':
                if p.get('water_floor'):
                    return y-height>=top and all(solid(x+dx,y) for dx in contacts) and clear_rect(x,y,-height,-zoom,allowed)
                hh=math.ceil(height/2)
                return y-hh>=top and y+hh<=bottom and clear_rect(x,y,-hh,hh,allowed)
            if mode=='ceiling':
                if y+height>bottom or not solid(x,y-zoom):return False
                if substrate and material(x,y-zoom) not in substrate:return False
                return clear_rect(x,y,0,height,('Sky','Tunnel'))
            if mode=='air':
                hh=math.ceil(height/2)
                return y-hh>=top and y+hh<=bottom and clear_rect(x,y,-hh,hh,('Sky','Tunnel'))
            if mode=='buried':return material(x,y) in allowed
            return False
        chosen=None
        for x in xs:
            for y in ys:
                if not acceptable(x,y):continue
                box=(x-half,y-height if node.get('anchor')=='bottom' else y-height/2,x+half,y if node.get('anchor')=='bottom' else y+height/2)
                collision_box=(x-p['root_spacing']/2,y-12,x+p['root_spacing']/2,y) if p.get('root_spacing') else box
                if (p.get('avoid_overlap') or p.get('root_spacing')) and any(collision_box[0]<b[2]+8 and collision_box[2]>b[0]-8 and collision_box[1]<b[3]+8 and collision_box[3]>b[1]-8 for b in occupied):continue
                chosen=(x,y,collision_box);break
            if chosen:break
        if chosen:
            x,y,box=chosen;node['position']=[x-ox,y-oy];node['export']=True;p.pop('warning',None)
            if p.get('avoid_overlap') or p.get('root_spacing'):occupied.append(box)
        else:
            node['export']=False;p['warning']=f'No valid {mode} placement in ecosystem region for {node["definition"]}'
        node['generated_hash']=stable_hash(semantic_node(node))
