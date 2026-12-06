"""Deterministic OpenClonk terrain/object compilation, using only the standard library."""
from __future__ import annotations
import hashlib
import html
import json
import math
import os
from pathlib import Path
import re
import shutil
import struct
import tempfile

VERSION = '2'
OWNER = 'ocworld-compiler'


def canonical(value):
    return json.dumps(value, sort_keys=True, ensure_ascii=False, separators=(',', ':'), allow_nan=False)


def digest(value):
    return hashlib.sha256(value if isinstance(value, bytes) else canonical(value).encode()).hexdigest()


def number(value, label):
    if isinstance(value, bool) or not isinstance(value, (float, int)) or not math.isfinite(value):
        raise ValueError(f'{label} must be a finite number')
    return value


def integer(value, label):
    number(value, label)
    if int(value) != value:
        raise ValueError(f'{label} must be an integer')
    return int(value)


def palette_color(index, material=''):
    colors = {'Sky': '#a9d8ef', 'Tunnel': '#453b35', 'Earth': '#926135', 'Rock': '#777c82',
              'Gold': '#e9bb39', 'Sand': '#e2c783', 'SandDry': '#eed699', 'Water': '#3d94d4',
              'Granite': '#aaa9a4', 'Coal': '#303235', 'Everrock': '#50525a'}
    if index == 0:
        return '#a9d8ef'
    return colors.get(material.split('-')[0], f'#{(index * 71237 + 0x405060) % 0x1000000:06x}')


def load_catalog(repo, groups=None):
    path = Path(repo) / 'planet/Material.ocg/TexMap.txt'
    indices, materials = {}, {'Sky': 0}
    for line in path.read_text().splitlines():
        match = re.fullmatch(r'\s*(\d+)\s*=\s*([^#]+?)\s*', line)
        if match:
            index, material = int(match[1]), match[2]
            if not 1 <= index <= 255:
                raise ValueError(f'Invalid material index {index}')
            indices[index] = material
            materials.setdefault(material, index)
    definitions = set()
    for group in groups or ['Objects.ocd']:
        for path in sorted((Path(repo) / 'planet' / group).rglob('DefCore.txt')):
            match = re.search(r'^id\s*=\s*(\w+)', path.read_text(errors='replace'), re.M)
            if match:
                definitions.add(match[1])
    return materials, indices, definitions


def walk_nodes(nodes, dx=0, dy=0, active=True):
    for node in nodes:
        x = dx + number(node.get('x', 0), 'node.x')
        y = dy + number(node.get('y', 0), 'node.y')
        enabled = active and node.get('export', node.get('export_enabled', True)) is not False
        yield node, x, y, enabled
        yield from walk_nodes(node.get('children', []), x, y, enabled)


def polygon_points(raw, x, y, label):
    if not isinstance(raw, list) or len(raw) < 3:
        raise ValueError(f'{label}: polygon requires at least three points')
    points = []
    for point in raw:
        if not isinstance(point, (list, tuple)) or len(point) != 2:
            raise ValueError(f'{label}: invalid polygon point')
        points.append((number(point[0], label) + x, number(point[1], label) + y))
    area = sum(a[0]*b[1]-b[0]*a[1] for a, b in zip(points, points[1:] + points[:1]))
    if abs(area) < 1e-9:
        raise ValueError(f'{label}: zero-area polygon')
    return points


def inside(x, y, polygon):
    """Even-odd coverage at pixel centers; half-open edge rule."""
    hit = False
    previous = polygon[-1]
    for current in polygon:
        ax, ay = previous
        bx, by = current
        if (ay > y) != (by > y) and x < (bx-ax)*(y-ay)/(by-ay) + ax:
            hit = not hit
        previous = current
    return hit


def bmp_bytes(width, height, pixels, indices):
    stride = (width + 3) & ~3
    size = stride * height
    offset = 14 + 40 + 256 * 4
    header = struct.pack('<2sIHHI', b'BM', offset + size, 0, 0, offset)
    header += struct.pack('<IiiHHIIiiII', 40, width, height, 1, 8, 0, size, 2835, 2835, 256, 256)
    palette = bytearray()
    for index in range(256):
        color = bytes.fromhex(palette_color(index, indices.get(index, ''))[1:])
        palette.extend((color[2], color[1], color[0], 0))
    rows = b''.join(bytes(pixels[y*width:(y+1)*width]) + b'\0'*(stride-width)
                    for y in range(height-1, -1, -1))
    return header + palette + rows


def read_bmp_indices(data):
    if data[:2] != b'BM' or struct.unpack_from('<H', data, 28)[0] != 8:
        raise ValueError('Not an indexed BMP')
    width, height = struct.unpack_from('<ii', data, 18)
    offset = struct.unpack_from('<I', data, 10)[0]
    stride = (width + 3) & ~3
    return width, height, b''.join(data[offset+y*stride:offset+y*stride+width]
                                  for y in range(height-1, -1, -1))


def validate_setup(definition, setup):
    """A closed, definition-specific list of verified C4Script methods; never raw code."""
    scalar_rules = {
        'Time': {'SetTime': [('int', 0, 1439)], 'SetCycleSpeed': [('int', 0, 3600)]},
        'Cloud': {'SetPrecipitation': [('enum', ['Water', 'Snow', 'Ashes']), ('int', 0, 100)], 'SetInsertMaterial': [('bool',)]},
        'Torch': {'AttachToWall': [('bool',)]},
        'Lantern': {'TurnOn': [], 'TurnOff': []},
        'Flagpole': {'SetNeutral': [('bool',)]},
        'Squid': {'SetFriendly': [('bool',)]},
        'Flower': {'SetSkin': [('int', 0, 3)], 'SetSeedChance': [('int', 0, 100)]},
        'Rock': {'SetGraphics': [('enum', ['', *map(str, range(1, 10))])]},
        'Branch': {'AdjustOrientation': [], 'AdjustPosition': []},
        'Trunk': {'AdjustOrientation': [], 'AdjustPosition': []},
        'Vine': {'AdjustPosition': []},
        'Coral': {'AdjustPosition': []},
        'Fern': {'SetSeedChance': [('int', 0, 100)]},
        'Mushroom': {'SetSeedChance': [('int', 0, 100)]},
        'Seaweed': {'SetSeedChance': [('int', 0, 100)]},
        'MetalLadder': {'SetLength': [('int', 2, 256), ('int', -1, 1)]},
        'StoneDoor': {'SetAutoControl': [('int', 0, 32)]},
        'Elevator': {'CreateShaft': [('int', 1, 10000)], 'SetCasePosition': [('int', -10000, 10000)], 'SetNoPowerNeed': [('bool',)]},
        'MovingBrick': {'SetSize': [('int', 1, 4)], 'SetMoveSpeed': [('int', 1, 100)],
                        'MoveHorizontal': [('int', -10000, 10000), ('int', -10000, 10000), ('int', 1, 100)],
                        'MoveVertical': [('int', -10000, 10000), ('int', -10000, 10000), ('int', 1, 100)]},
        'Deco_TunnelSupport': {'Extend': [('int', 0, 100)]},
    }
    for name in ('EnvPack_Guidepost', 'EnvPack_Guidepost2', 'StoneSign', 'WoodenSign'):
        scalar_rules[name] = {'SetInscription': [('text',)]}
    for name in ('EnvPack_Candle', 'EnvPack_CandleSmall', 'EnvPack_Lantern'):
        scalar_rules[name] = {'SetOn': [('bool',)]}
    if not isinstance(setup, list) or len(setup) > 16:
        raise ValueError('Object setup must be a list of at most 16 verified calls')
    allowed = scalar_rules.get(definition, {})
    for call in setup:
        if not isinstance(call, dict) or set(call) != {'method', 'args'}:
            raise ValueError('Setup calls require exactly method and args')
        method, args = call['method'], call['args']
        if method not in allowed or not isinstance(args, list) or len(args) != len(allowed[method]):
            raise ValueError(f'{definition}: unsupported setup call {method}')
        for arg, rule in zip(args, allowed[method]):
            if rule[0] == 'int':
                if not rule[1] <= integer(arg, method) <= rule[2]:
                    raise ValueError(f'{definition}.{method}: integer outside supported range')
            elif rule[0] == 'bool' and not isinstance(arg, bool):
                raise ValueError(f'{definition}.{method}: expected boolean')
            elif rule[0] == 'text' and (not isinstance(arg, str) or len(arg) > 4096):
                raise ValueError(f'{definition}.{method}: expected text up to 4096 characters')
            elif rule[0] == 'enum' and arg not in rule[1]:
                raise ValueError(f'{definition}.{method}: unsupported variant')
    return setup


def validate_world(world, repo):
    if world.get('version') != 1:
        raise ValueError('World version must be 1')
    width = integer(world.get('width'), 'width')
    height = integer(world.get('height'), 'height')
    zoom = integer(world.get('map_zoom', 4), 'map_zoom')
    if width <= 0 or height <= 0 or zoom <= 0 or width % zoom or height % zoom:
        raise ValueError('Positive world dimensions must be divisible by positive map_zoom')
    if width // zoom * (height // zoom) > 16000000:
        raise ValueError('Map exceeds 16 million pixels')
    # Verify accepted generation inputs without invoking a recipe or an agent.
    from .generation import current_signatures, generation_input
    signatures = current_signatures(world)
    for generated, _, _, enabled in walk_nodes(world.get('nodes', [])):
        if enabled and generated.get('generator'):
            state = generated.get('_generation', {})
            signature = signatures[generated['id']]
            kind, _, _ = generation_input(world, generated)
            if state.get('input_hash') != signature or (kind == 'agent' and state.get('accepted_hash') != signature):
                raise ValueError(f'{generated["id"]}: stale generation inputs; run detail before compile')
    groups = world.get('definition_groups', ['Objects.ocd'])
    if not isinstance(groups, list) or not groups or len(set(groups)) != len(groups) or any(group not in ('Objects.ocd', 'Decoration.ocd') for group in groups) or 'Objects.ocd' not in groups:
        raise ValueError('definition_groups must contain Objects.ocd and optionally Decoration.ocd, without duplicates')
    materials, indices, definitions = load_catalog(repo, groups)
    frames = integer(world.get('validation', {}).get('survival_frames', 0), 'survival_frames')
    if not 0 <= frames <= 3600:
        raise ValueError('survival_frames must be 0 (disabled) or between 1 and 3600')
    terrain, objects, stories, ids, nodes = [], [], [], set(), list(walk_nodes(world.get('nodes', [])))
    for node, x, y, enabled in nodes:
        node_id = node.get('id')
        if not isinstance(node_id, str) or not node_id or node_id in ids:
            raise ValueError(f'Missing or duplicate node ID: {node_id}')
        ids.add(node_id)
        if not enabled:
            continue
        if node.get('rotation', 0) or node.get('scale', 1) != 1 or 'transform' in node:
            raise ValueError(f'{node_id}: unsupported transform; flatten into explicit geometry first')
        if node.get('status') in ('dirty', 'unresolved', 'generating', 'conflicted') or node.get('resolved') is False:
            raise ValueError(f'{node_id}: unresolved or stale detailing')
        kind = node.get('kind')
        if kind == 'region':
            if node.get('generator') and not node.get('children') and not node.get('resolved'):
                raise ValueError(f'{node_id}: generator has no resolved children')
        elif kind == 'terrain':
            channel, operation = node.get('channel', 'fg'), node.get('operation', 'paint')
            if channel not in ('fg', 'bg') or operation not in ('paint', 'clear'):
                raise ValueError(f'{node_id}: unsupported channel or operation')
            material = node.get('material', 'Sky') if operation == 'paint' else 'Sky'
            if material not in materials:
                raise ValueError(f'{node_id}: unknown material {material}')
            polygon = polygon_points(node.get('polygon'), x, y, node_id)
            holes = [polygon_points(p, x, y, node_id) for p in node.get('holes', [])]
            if any(px < 0 or py < 0 or px > width or py > height for p in [polygon, *holes] for px, py in p):
                raise ValueError(f'{node_id}: polygon outside world bounds')
            terrain.append(dict(id=node_id, polygon=polygon, holes=holes, index=materials[material],
                                material=material, channel=channel, order=number(node.get('order', 0), 'order')))
        elif kind == 'object':
            definition = node.get('definition')
            if definition not in definitions:
                raise ValueError(f'{node_id}: unknown object definition {definition}')
            position = node.get('position', [0, 0])
            if len(position) != 2:
                raise ValueError(f'{node_id}: invalid object position')
            px, py = round(x + number(position[0], 'position.x')), round(y + number(position[1], 'position.y'))
            if not (0 <= px < width and 0 <= py < height):
                raise ValueError(f'{node_id}: object outside world bounds')
            anchor = node.get('anchor', 'bottom')
            if anchor not in ('bottom', 'origin'):
                raise ValueError(f'{node_id}: unsupported anchor {anchor}')
            properties = node.get('properties', {})
            if set(properties) - {'rotation', 'construction', 'color', 'name'}:
                raise ValueError(f'{node_id}: unsupported object properties')
            for key, value in properties.items():
                if key == 'name':
                    if not isinstance(value, str):
                        raise ValueError('Object name must be a string')
                else:
                    integer(value, key)
            contents = node.get('contents', [])
            if not isinstance(contents, list) or any(item not in definitions for item in contents):
                raise ValueError(f'{node_id}: unknown container contents')
            setup = validate_setup(definition, node.get('setup', []))
            from .model import has_protected_content
            runtime_placement = dict(node['_placement']) if node.get('_placement', {}).get('ecology') and not has_protected_content(node) else None
            if runtime_placement is not None:
                bounds = runtime_placement.get('bounds', [0, 0, width, height])
                if not isinstance(bounds, list) or len(bounds) != 4:
                    raise ValueError('Ecology placement bounds must be [x,y,width,height]')
                runtime_placement['world_bounds'] = [x+bounds[0], y+bounds[1], bounds[2], bounds[3]]
            expect_survival = node.get('expect_survival', True)
            if not isinstance(expect_survival, bool):
                raise ValueError('expect_survival must be a boolean')
            objects.append(dict(id=node_id, definition=definition, position=[px, py], anchor=anchor,
                                properties=properties, contents=contents, setup=setup, expect_survival=expect_survival, runtime_placement=runtime_placement))
        elif kind == 'story':
            if node.get('script_type') != 'dialogue':
                raise ValueError(f'{node_id}: unsupported story script_type')
            lines = node.get('lines')
            if not isinstance(lines, list) or not lines or any(not isinstance(line, str) for line in lines):
                raise ValueError(f'{node_id}: dialogue requires nonempty string lines')
            stories.append(dict(id=node_id, target=node.get('target'), lines=lines))
        elif kind not in ('anchor', 'annotation', 'group'):
            raise ValueError(f'{node_id}: unknown kind {kind}')
    for node, _, _, enabled in nodes:
        if enabled:
            for reference in node.get('depends_on', []):
                if reference not in ids:
                    raise ValueError(f'{node["id"]}: broken reference {reference}')
    object_ids = {obj['id'] for obj in objects}
    targets = set()
    for story in stories:
        if story['target'] not in object_ids:
            raise ValueError(f'{story["id"]}: dialogue target is not an exported object')
        if story['target'] in targets:
            raise ValueError(f'{story["id"]}: multiple dialogues on one object are unsupported')
        targets.add(story['target'])
    spawn = world.get('spawn', [40, 40])
    if not isinstance(spawn, list) or len(spawn) != 2:
        raise ValueError('spawn must be [x,y]')
    spawn = [integer(value, 'spawn') for value in spawn]
    if not (0 <= spawn[0] < width and 0 <= spawn[1] < height):
        raise ValueError('Spawn outside world bounds')
    return dict(width=width, height=height, zoom=zoom, definition_groups=groups, survival_frames=frames, terrain=sorted(terrain, key=lambda t:(t['order'], t['id'])),
                objects=sorted(objects, key=lambda o:o['id']), stories=sorted(stories, key=lambda s:s['id']), spawn=spawn, indices=indices)


def c4_string(value):
    return json.dumps(value, ensure_ascii=False)


def validate_generated_placements(world, data, grids, repo):
    """Reject stale generated placement without re-solving or changing accepted geometry."""
    from .model import has_protected_content
    sources = {node['id']: node for node, _, _, _ in walk_nodes(world.get('nodes', []))}
    densities = {}
    for path in (Path(repo)/'planet/Material.ocg').glob('*.ocm'):
        text = path.read_text(errors='replace')
        name = re.search(r'^Name=(.+)$', text, re.M)
        density = re.search(r'^Density=(\d+)', text, re.M)
        if name:
            densities[name[1].strip()] = int(density[1]) if density else 0
    zoom = data['zoom']; mw = data['width']//zoom; mh = data['height']//zoom
    def material(x, y):
        mx, my = math.floor(x/zoom), math.floor(y/zoom)
        if not 0 <= mx < mw or not 0 <= my < mh:
            return None
        index = grids['fg'][my*mw+mx]
        return data['indices'].get(index, 'Sky').split('-')[0]
    for obj in data['objects']:
        source = sources[obj['id']]
        placement = source.get('_placement')
        if not placement or not source.get('generated_by') or has_protected_content(source):
            continue
        x, y = obj['position']
        mode = placement.get('mode')
        if mode == 'buried':
            allowed = placement.get('allowed', ['Earth'])
            if material(x, y) not in allowed:
                raise ValueError(f'{obj["id"]}: stale buried placement; final material is not in {allowed}; run detail before compile')
        elif mode in ('surface', 'water', 'air', 'ceiling'):
            clearance = integer(placement.get('clearance_height', zoom), 'clearance height')
            clear_width = integer(placement.get('clearance_width', 0), 'clearance width')
            if clearance < 0 or clearance > data['height'] or clear_width < 0 or clear_width > data['width']:
                raise ValueError(f'{obj["id"]}: invalid placement clearance dimensions')
            root_margin = integer(placement.get('root_margin', 0), 'root margin')
            root_limit = min(12, clearance//4) if obj['definition'].startswith(('Tree_', 'Deco_Tree_')) else min(3, clearance//2) if obj['definition'] == 'Grass' else 0
            if root_margin and (mode != 'surface' or not 0 <= root_margin <= root_limit):
                raise ValueError(f'{obj["id"]}: invalid definition-specific root margin')
            relief = integer(placement.get('ground_relief', 0), 'ground relief')
            if relief and (mode != 'surface' or obj['definition'] != 'BigRock' or not 0 <= relief <= min(20, clearance//2)):
                raise ValueError(f'{obj["id"]}: invalid boulder ground relief')
            base_margin = max(root_margin, relief)
            half_width = math.ceil(clear_width/2)
            clear_offsets = sorted(set([-half_width, 0, half_width]))
            supports = placement.get('support_offsets', [0])
            allowed = placement.get('allowed') or (['Water'] if mode == 'water' else ['Sky', 'Tunnel'])
            substrate = placement.get('substrate') or []
            floor = mode == 'surface' or (mode == 'water' and (placement.get('water_floor') or obj['anchor'] == 'bottom'))
            if floor:
                for offset in supports:
                    px = x + number(offset, 'support offset')
                    above, below = material(px, y-zoom), material(px, y)
                    if above not in allowed or below is None or densities.get(below, 0) < 50 or (substrate and below not in substrate):
                        raise ValueError(f'{obj["id"]}: stale surface placement at offset {offset}; final raster lacks clear supported ground; run detail before compile')
                vertical = range(-clearance, 0, zoom)
            elif mode == 'ceiling':
                if densities.get(material(x, y-zoom), 0) < 50 or material(x,y) not in allowed:
                    raise ValueError(f'{obj["id"]}: stale ceiling placement; missing supported ceiling')
                vertical = range(0, clearance+1, zoom)
            else:
                half_height = math.ceil(clearance/2)
                vertical = range(-half_height, half_height+1, zoom)
            for offset in clear_offsets:
                for delta in vertical:
                    if base_margin and offset and delta > -base_margin:
                        continue
                    if material(x+offset, y+delta) not in allowed:
                        raise ValueError(f'{obj["id"]}: stale {mode} placement has obstructed footprint clearance; run detail before compile')
        else:
            raise ValueError(f'{obj["id"]}: unsupported generated placement mode {mode}')



def make_artifacts(world, repo):
    data = validate_world(world, repo)
    width, height, zoom = data['width'], data['height'], data['zoom']
    mw, mh = width // zoom, height // zoom
    grids = {channel: bytearray(mw * mh) for channel in ('fg', 'bg')}
    for terrain in data['terrain']:
        polygon, holes = terrain['polygon'], terrain['holes']
        minx = max(0, math.floor(min(x for x,y in polygon)/zoom))
        maxx = min(mw, math.ceil(max(x for x,y in polygon)/zoom))
        miny = max(0, math.floor(min(y for x,y in polygon)/zoom))
        maxy = min(mh, math.ceil(max(y for x,y in polygon)/zoom))
        grid = grids[terrain['channel']]
        for my in range(miny, maxy):
            for mx in range(minx, maxx):
                px, py = (mx+0.5)*zoom, (my+0.5)*zoom
                if inside(px, py, polygon) and not any(inside(px, py, hole) for hole in holes):
                    grid[my*mw+mx] = terrain['index']
    for offset, (fg, bg) in enumerate(zip(grids['fg'], grids['bg'])):
        if fg == 0 and bg != 0:
            mx, my = offset % mw, offset // mw
            raise ValueError(f'Background at map pixel ({mx},{my}) has zero foreground and would be invisible in this engine; paint nonsolid Tunnel-tunnel in the foreground for a cave')
    validate_generated_placements(world, data, grids, repo)
    files = {}
    for channel, name in [('fg', 'MapFg.bmp'), ('bg', 'MapBg.bmp')]:
        files[name] = bmp_bytes(mw, mh, grids[channel], data['indices'])
        rw, rh, pixels = read_bmp_indices(files[name])
        if (rw, rh, pixels) != (mw, mh, bytes(grids[channel])):
            raise ValueError('BMP index roundtrip failed')
    # Preview is generated from the exact compiled grids, not an approximate vector rendering.
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" width="{width}" height="{height}">',
           f'<rect width="{width}" height="{height}" fill="#a9d8ef"/>']
    for my in range(mh):
        row = [grids['fg'][my*mw+mx] or grids['bg'][my*mw+mx] for mx in range(mw)]
        start = 0
        while start < mw:
            index = row[start]; end = start + 1
            while end < mw and row[end] == index: end += 1
            if index:
                color = palette_color(index, data['indices'].get(index,''))
                svg.append(f'<rect x="{start*zoom}" y="{my*zoom}" width="{(end-start)*zoom}" height="{zoom}" fill="{color}"/>')
            start = end
    obj_lines = ['/* Generated by ocworld; edit the source hierarchy. */']
    if data['survival_frames']:
        obj_lines.append('static g_ocworld_instances;')
    obj_lines += ['func InitializeObjects()', '{']
    if data['survival_frames']:
        obj_lines.append('\tg_ocworld_instances = [];')
    for i, obj in enumerate(data['objects']):
        x, y = obj['position']; var = f'obj{i:04d}'
        create = 'CreateObjectAbove' if obj['anchor'] == 'bottom' else 'CreateObject'
        create_x, create_y = str(x), str(y)
        placement = obj.get('runtime_placement')
        mode = placement.get('mode') if placement else None
        water_floor = mode == 'water' and (placement.get('water_floor') or obj['anchor'] == 'bottom')
        if mode in ('surface', 'ceiling') or water_floor:
            radius = integer(placement.get('search', 48), 'runtime placement search')
            if not 0 <= radius <= 512:
                raise ValueError('Runtime placement search must be within 0..512 pixels')
            support = [integer(v, 'support offset') for v in placement.get('support_offsets', [0])]
            placement_width = integer(placement.get('clearance_width', 0), 'clearance width')
            placement_height = integer(placement.get('clearance_height', zoom), 'clearance height')
            kind = 1 if mode == 'ceiling' else 2 if water_floor else 0
            substrate = placement.get('substrate', [])
            if not isinstance(substrate, list) or any(not isinstance(v, str) or not re.fullmatch(r'[A-Za-z_][A-Za-z_0-9]*', v) for v in substrate):
                raise ValueError('Placement substrate must be a list of material names')
            substrate_code = '[' + ', '.join(f'Material({c4_string(v)})' for v in substrate) + ']'
            tolerance = zoom*2 if len(support)>1 else 0
            margin = max(integer(placement.get('root_margin', 0), 'root margin'), integer(placement.get('ground_relief', 0), 'ground relief'))
            radius = min(radius, max(16, zoom*4))
            x_search = min(16, max(0, round(number(placement.get('x_search', 0), 'x search'))))
            bounds = placement.get('world_bounds', [0,0,width,height])
            left = max(math.ceil(placement_width/2), math.ceil(bounds[0]+placement_width/2))
            right = min(width-1-math.ceil(placement_width/2), math.floor(bounds[0]+bounds[2]-placement_width/2))
            top, bottom = max(0, math.ceil(bounds[1])), min(height-1, math.floor(bounds[1]+bounds[3]))
            options = f'{{Margin={margin}, XSearch={x_search}, Left={left}, Right={right}, Top={top}, Bottom={bottom}}}'
            place_var = f'place{i:04d}'
            obj_lines.append(f'\tvar {place_var} = OcworldFindAnchor({x}, {y}, {kind}, {radius}, {c4_string(support)}, {placement_width}, {placement_height}, {tolerance}, {substrate_code}, {options});')
            obj_lines.append(f'\tif (!{place_var}) FatalError({c4_string("OCWORLD no native terrain attachment: " + obj["id"])});')
            if mode == 'ceiling' and obj['definition'] == 'Stalactite':
                obj_lines.append(f'\t{place_var}[1] -= 2;')
            create_x, create_y = f'{place_var}[0]', f'{place_var}[1]'
            obj_lines.append(f'\tLog("OCWORLD_PLACED: %s x=%d y=%d", {c4_string(obj["id"])}, {create_x}, {create_y});')


        obj_lines += [f'\tvar {var} = {create}({obj["definition"]}, {create_x}, {create_y}, NO_OWNER);',
                      f'\tif (!{var}) FatalError("Failed to create {obj["definition"]}");']
        obj_lines.append(f'\tif ({var}->GetX() != {create_x}) FatalError({c4_string("OCWORLD object X mismatch: " + obj["id"])});')
        if obj['definition'] == 'Cloud':
            # Cloud.Initialize deliberately lifts low clouds to a sufficiently deep sky area.
            # Preserve that verified behavior, but reject downward, out-of-world or non-sky results.
            obj_lines.append(f'\tif ({var}->GetY() > {create_y} || {var}->GetY() < 0 || {var}->GetY() >= {height} || {var}->GetMaterial() != Material("Sky")) FatalError("OCWORLD Cloud constructor placement invalid");')
            obj_lines.append(f'\tLog("OCWORLD_CONSTRUCTOR_POSITION: %s x=%d y=%d", {c4_string(obj["id"])}, {var}->GetX(), {var}->GetY());')
        elif obj['anchor'] == 'origin':
            obj_lines.append(f'\tif ({var}->GetY() != {create_y}) FatalError({c4_string("OCWORLD object Y mismatch: " + obj["id"])});')
        methods = {'rotation':'SetR', 'construction':'SetCon', 'color':'SetClrModulation', 'name':'SetName'}
        for key, value in sorted(obj['properties'].items()):
            arg = c4_string(value) if key == 'name' else str(value)
            obj_lines.append(f'\t{var}->{methods[key]}({arg});')
        for call in obj['setup']:
            arguments = ', '.join(c4_string(value) if isinstance(value, str) else ('true' if value else 'false') if isinstance(value, bool) else str(value) for value in call['args'])
            obj_lines.append(f'\t{var}->{call["method"]}({arguments});')
        if data['survival_frames']:
            required = 'true' if obj['expect_survival'] else 'false'
            obj_lines.append(f'\tPushBack(g_ocworld_instances, [{c4_string(obj["id"])}, {var}, {required}]);')
        for item in obj['contents']:
            obj_lines.append(f'\t{var}->CreateContents({item});')
        svg += [f'<circle cx="{x}" cy="{y}" r="5" fill="#f85" stroke="#222"/>',
                f'<text x="{x+7}" y="{y-4}" font-size="11">{html.escape(obj["id"])}</text>']
    dialogue_lines = ['#appendto Dialogue', '']
    object_vars = {obj['id']: f'obj{i:04d}' for i, obj in enumerate(data['objects'])}
    for story in data['stories']:
        name = 'World' + digest(story['id'])[:16]
        obj_lines.append(f'\t{object_vars[story["target"]]}->SetDialogue("{name}", true);')
        for line_number, line in enumerate(story['lines'], 1):
            dialogue_lines += [f'func Dlg_{name}_{line_number}(object clonk)', '{',
                              f'\tMessageBox({c4_string(line)}, clonk, dlg_target);']
            if line_number == len(story['lines']):
                dialogue_lines += ['\tStopDialogue();', '\tSetDialogueProgress(1);']
            dialogue_lines += ['\treturn true;', '}', '']
    if data['stories']:
        files['System.ocg/GeneratedDialogues.c'] = ('\n'.join(dialogue_lines)+'\n').encode()
    obj_lines += [f'\tLog("OCWORLD_OBJECTS_READY: {len(data["objects"])}");', '\treturn true;', '}']
    sx, sy = data['spawn']
    svg += [f'<circle cx="{sx}" cy="{sy}" r="7" fill="#5f5" stroke="#222"/>', '</svg>']
    title = str(world.get('title', world.get('id', 'Agent World'))).replace('\n',' ').replace('\r',' ')
    group_lines = '\n'.join(f'Definition{i}={group}' for i, group in enumerate(data['definition_groups'], 1))
    files['Scenario.txt'] = f'''[Head]
Title={title}
Version=8,0
MaxPlayer=1
NoInitialize=true

[Definitions]
{group_lines}

[Player1]
Crew=Clonk=1

[Landscape]
MapWidth={mw}
MapHeight={mh}
MapZoom={zoom}
TopOpen=1
BottomOpen=0
'''.encode()
    if any(obj.get('runtime_placement') for obj in data['objects']):
        obj_lines.append(NATIVE_ANCHOR_SCRIPT)
    files['Objects.c'] = ('\n'.join(obj_lines)+'\n').encode()
    # Native material chunks extend across map-cell borders. Choose the deepest
    # available interior per material, rather than the first five-cell cross.
    best_samples = {}
    for my in range(1, mh-1):
        for mx in range(1, mw-1):
            index = grids['fg'][my*mw+mx]
            material = data['indices'].get(index, '').split('-')[0]
            if not index or material not in {'Earth','Rock','Gold','Sand','SandDry','Granite','Coal','Everrock','Ore','Tunnel'}:
                continue
            radius = 0
            for r in range(1, min(8, mx, my, mw-1-mx, mh-1-my)+1):
                edge = [(dx,dy) for dx in range(-r,r+1) for dy in (-r,r)]
                edge += [(dx,dy) for dy in range(-r+1,r) for dx in (-r,r)]
                if any(grids['fg'][(my+dy)*mw+mx+dx] != index for dx,dy in edge):
                    break
                radius = r
            if radius and radius > best_samples.get(material, (0,None))[0]:
                best_samples[material] = (radius, {'position':[int((mx+.5)*zoom),int((my+.5)*zoom)],'material':material})
    terrain_samples = [sample for radius, sample in best_samples.values()]
    terrain_assertions = '\n'.join(f'    if (GetMaterial({sample["position"][0]}, {sample["position"][1]}) != Material("{sample["material"]}")) FatalError("OCWORLD terrain material mismatch");' for sample in terrain_samples)
    tunnel_assertions = '\n'.join(f'    if (GBackSolid({sample["position"][0]}, {sample["position"][1]}) || GetBackMaterial({sample["position"][0]}, {sample["position"][1]}) != Material("Tunnel")) FatalError("OCWORLD cave background or clearance mismatch");' for sample in terrain_samples if sample['material'] == 'Tunnel' and grids['bg'][(sample['position'][1]//zoom)*mw+sample['position'][0]//zoom] in {index for index, material in data['indices'].items() if material == 'Tunnel-tunnel'})
    count_assertions = '\n'.join(f'    if (ObjectCount(Find_ID({definition})) < {sum(o["definition"] == definition for o in data["objects"])}) FatalError("OCWORLD missing {definition}");' for definition in sorted({o['definition'] for o in data['objects']}))
    survival_schedule = f'    ScheduleCall(nil, Scenario.CheckWorldSurvival, {data["survival_frames"]}, 1);' if data['survival_frames'] else ''
    files['Script.c'] = f'''func Initialize()
{{
    if (LandscapeWidth() != {width} || LandscapeHeight() != {height})
        FatalError("OCWORLD landscape dimensions mismatch");
{count_assertions}
{terrain_assertions}
{tunnel_assertions}
    Log("OCWORLD_TERRAIN_VERIFIED");
    Log("OCWORLD_WORLD_READY: {width}x{height}");
{survival_schedule}
    return true;
}}

func InitializePlayer(int plr)
{{
    var crew = GetCrew(plr, 0);
    if (!crew) FatalError("OCWORLD requires a player crew");
    if (GBackSolid({sx}, {sy})) FatalError("OCWORLD spawn is inside solid terrain");
    crew->SetPosition({sx}, {sy});
    crew->CreateContents(Shovel);
    SetFoW(false, plr);
    SetPlayerZoomByViewRange(plr, 600, nil, PLRZOOM_Direct);
    Log("OCWORLD_PLAYER_READY: %d", plr);
    return true;
}}
'''.encode()
    if data['survival_frames']:
        survival = ['func CheckWorldSurvival()', '{']
        for definition in sorted({obj['definition'] for obj in data['objects']}):
            count = sum(obj['definition'] == definition for obj in data['objects'])
            survival.append(f'    Log("OCWORLD_SURVIVORS: {definition} initial={count} actual=%d", ObjectCount(Find_ID({definition})));')
        survival += ['    for (var record in g_ocworld_instances)',
                     '        if (record[2] && !record[1]) FatalError(Format("OCWORLD object did not survive: %s", record[0]));',
                     '    Log("OCWORLD_SURVIVAL_VERIFIED");', '    return true;', '}', '']
        files['Script.c'] += ('\n'+'\n'.join(survival)).encode()
    files['Title.txt'] = ('US:'+title+'\n').encode()
    files['DescUS.txt'] = b'Generated editable scenario sandbox. No victory condition is defined.\n'
    files['preview.svg'] = ('\n'.join(svg)+'\n').encode()
    files['objects.json'] = (json.dumps(data['objects'], indent=2, sort_keys=True)+'\n').encode()
    manifest = dict(owner=OWNER, compiler_version=VERSION, input_hash=digest(world),
                    map_width=mw, map_height=mh, width=width, height=height, map_zoom=zoom,
                    terrain_count=len(data['terrain']), object_count=len(data['objects']), story_count=len(data['stories']),
                    survival_frames=data['survival_frames'], definition_groups=data['definition_groups'],
                    terrain_samples=terrain_samples, catalog_hash=digest(data['indices']),
                    files={name:digest(content) for name, content in sorted(files.items())})
    files['manifest.json'] = (json.dumps(manifest, indent=2, sort_keys=True)+'\n').encode()
    return files, manifest


def _verify_output(output):
    marker = output/'manifest.json'
    if not marker.is_file():
        raise ValueError('Refusing to overwrite scenario not owned by ocworld')
    previous = json.loads(marker.read_text())
    if previous.get('owner') != OWNER:
        raise ValueError('Refusing to overwrite foreign scenario')
    expected = previous.get('files', {})
    if any(p.is_symlink() for p in output.rglob('*')):
        raise ValueError('Refusing to replace output containing symlinks')
    actual = {p.relative_to(output).as_posix() for p in output.rglob('*') if p.is_file()}
    if actual != set(expected) | {'manifest.json'}:
        raise ValueError('Output has added/deleted files; preserve or remove manual changes before compiling')
    for name, expected_hash in expected.items():
        if digest((output/name).read_bytes()) != expected_hash:
            raise ValueError(f'Output was manually modified: {name}')
    return digest(marker.read_bytes())


def compile_world(world: dict, output: Path, repo: Path) -> dict:
    """Stage and publish an owned .ocs; refuse manual edits and competing compilers."""
    output = Path(output).absolute()
    if output.suffix.lower() != '.ocs' or output.is_symlink():
        raise ValueError('Output must be a non-symlink .ocs directory')
    files, manifest = make_artifacts(world, repo)
    output.parent.mkdir(parents=True, exist_ok=True)
    lock = output.parent / ('.' + output.name + '.ocworld-lock')
    try:
        fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
    except FileExistsError:
        raise ValueError(f'Output is locked by another compiler: {lock}') from None
    os.close(fd)
    stage = backup = None
    try:
        baseline = _verify_output(output) if output.exists() else None
        stage = Path(tempfile.mkdtemp(prefix='.ocworld-stage-', dir=output.parent))
        for name, content in files.items():
            (stage/name).parent.mkdir(parents=True, exist_ok=True)
            (stage/name).write_bytes(content)
        if output.exists():
            if baseline is None or _verify_output(output) != baseline:
                raise ValueError('Output changed during compilation')
            backup = Path(tempfile.mkdtemp(prefix='.ocworld-backup-', dir=output.parent))
            backup.rmdir()
            output.rename(backup)
        elif baseline is not None:
            raise ValueError('Output disappeared during compilation')
        try:
            if backup and _verify_output(backup) != baseline:
                raise ValueError('Output changed while publishing')
            stage.rename(output)
        except BaseException:
            if backup and not output.exists(): backup.rename(output)
            raise
        if backup: shutil.rmtree(backup)
    finally:
        if stage and stage.exists(): shutil.rmtree(stage)
        lock.unlink()
    return manifest


# Only used for generated ecology placements. This bounded geometric query handles
# native chunk expansion without changing the authored material map.
NATIVE_ANCHOR_SCRIPT = r"""
func OcworldFindAnchor(int x, int expected, int mode, int radius, array contacts, int width, int height, int tolerance, array substrate, proplist options)
{
    for (var xdelta=0; xdelta<=options.XSearch; ++xdelta)
        for (var xside=0; xside<2; ++xside)
        {
            if (!xdelta && xside) continue;
            var px=x-xdelta;
            if (xside) px=x+xdelta;
            if (px<options.Left || px>options.Right) continue;
            for (var delta=0; delta<=radius; ++delta)
                for (var side=0; side<2; ++side)
                {
                    if (!delta && side) continue;
                    var y=expected-delta;
                    if (side) y=expected+delta;
                    if (y<1 || y>=LandscapeHeight()-1) continue;
                    if (mode==1)
                    {
                        if (y<options.Top || y+height>options.Bottom) continue;
                    }
                    else if (y-height<options.Top || y>options.Bottom) continue;
                    var good=true;
                    if (mode==1)
                    {
                        if (!GBackSolid(px,y-1) || GBackSolid(px,y) || GBackLiquid(px,y)) continue;
                    }
                    else
                    {
                        for (var dx in contacts)
                        {
                            if (GBackSolid(px+dx,y-1)) {good=false;break;}
                            if (mode==2 && GetMaterial(px+dx,y-1)!=Material("Water")) {good=false;break;}
                            if (mode==0 && GBackLiquid(px+dx,y-1)) {good=false;break;}
                            var found=false;
                            for (var depth=0; depth<=tolerance; ++depth)
                                if (GBackSolid(px+dx,y+depth) && (!GetLength(substrate) || GetIndexOf(substrate,GetMaterial(px+dx,y+depth))>=0)) {found=true;break;}
                            if (!found) {good=false;break;}
                        }
                    }
                    if (!good) continue;
                    for (var clear_dx in [-width/2,0,width/2])
                    {
                        for (var dy=1; dy<=height; ++dy)
                        {
                            if (options.Margin && clear_dx && dy<options.Margin) continue;
                            var cy=y-dy;
                            if (mode==1) cy=y+dy;
                            if (cy<0 || cy>=LandscapeHeight() || GBackSolid(px+clear_dx,cy)) good=false;
                            if (mode==2)
                            {
                                if (GetMaterial(px+clear_dx,cy)!=Material("Water")) good=false;
                            }
                            else if (GBackLiquid(px+clear_dx,cy)) good=false;
                            if (!good) break;
                        }
                        if (!good) break;
                    }
                    if (good) return [px,y];
                }
        }
    return nil;
}
"""
