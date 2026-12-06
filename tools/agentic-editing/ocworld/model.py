"""Version-one world documents, validation and stable semantic hashing."""
import hashlib
import json
import math


class WorldError(ValueError):
    pass


def canonical(value):
    if isinstance(value, float):
        value = round(value, 4)
        return int(value) if value.is_integer() else value
    if isinstance(value, dict):
        return {key: canonical(item) for key, item in value.items()}
    if isinstance(value, list):
        return [canonical(item) for item in value]
    return value


def stable_hash(value):
    return hashlib.sha256(json.dumps(canonical(value), sort_keys=True, separators=(',', ':'), allow_nan=False).encode()).hexdigest()


def walk_nodes(world):
    def descend(nodes):
        for node in nodes:
            yield node
            yield from descend(node.get('children', []))
    yield from descend(world.get('nodes', []))


def index_nodes(world):
    return {node['id']: node for node in walk_nodes(world)}


def semantic_node(node):
    """Content used to recognize user edits, excluding bookkeeping and labels."""
    result = {key: value for key, value in node.items()
              if not key.startswith('_') and key not in ('name', 'source', 'source_node', 'generated_hash', 'authoring')}
    x, y = result.pop('x', 0), result.pop('y', 0)
    if node.get('kind') == 'terrain' and 'polygon' in result:
        result['polygon'] = [[px+x, py+y] for px, py in result['polygon']]
    elif node.get('kind') in ('object', 'anchor') and 'position' in result:
        result['position'] = [result['position'][0]+x, result['position'][1]+y]
    else:
        if x: result['x'] = x
        if y: result['y'] = y
    # Planning extent is canonical in params; Figma frame dimensions are presentation.
    result.pop('width', None); result.pop('height', None)
    if result.get('children'):
        result['children'] = sorted((semantic_node(child) for child in result['children']), key=lambda child: child['id'])
    else:
        result.pop('children', None)
    return canonical(result)


def has_protected_content(node):
    """Preserve a generated container if replacing it would erase protected descendants."""
    if node.get('pinned') or node.get('authoring') in ('authored', 'generated-overridden') or not node.get('generated_by'):
        return True
    if node.get('generated_hash') and stable_hash(semantic_node(node)) != node['generated_hash']:
        return True
    return any(has_protected_content(child) for child in node.get('children', []))


def validate_world(world):
    errors = []
    if not isinstance(world, dict):
        return ['World must be an object']
    if world.get('version') != 1:
        errors.append('World version must be 1')
    def number(v):
        return isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v)
    for key in ('width', 'height', 'map_zoom'):
        value = world.get(key)
        if not number(value) or value <= 0 or int(value) != value:
            errors.append(f'{key} must be a positive integer')
    if not isinstance(world.get('id'), str) or not world['id']:
        errors.append('World requires a nonempty id')
    nodes = {}
    count = 0
    def visit(items, depth=0):
        nonlocal count
        if not isinstance(items, list):
            errors.append('nodes/children must be lists'); return
        if depth > 64:
            errors.append('Hierarchy exceeds depth 64'); return
        for node in items:
            count += 1
            if count > 100000:
                errors.append('Hierarchy exceeds 100000 entities'); return
            if not isinstance(node, dict):
                errors.append('Each node must be an object'); continue
            ident = node.get('id')
            if not isinstance(ident, str) or not ident:
                errors.append('Each node requires nonempty string id')
            elif ident in nodes:
                errors.append(f'Duplicate id: {ident}')
            else:
                nodes[ident] = node
            kind = node.get('kind')
            if kind not in ('region', 'terrain', 'object', 'anchor', 'story', 'annotation'):
                errors.append(f'{ident}: unknown kind {kind!r}')
            for key in ('x', 'y'):
                if not number(node.get(key, 0)):
                    errors.append(f'{ident}: {key} must be finite')
            if kind == 'terrain':
                polygon = node.get('polygon')
                if not isinstance(polygon, list) or len(polygon) < 3 or any(not isinstance(p, list) or len(p) != 2 or not all(number(v) for v in p) for p in polygon):
                    errors.append(f'{ident}: polygon needs at least three finite [x,y] vertices')
                if node.get('channel', 'fg') not in ('fg', 'bg'):
                    errors.append(f'{ident}: invalid channel')
                if node.get('operation', 'paint') not in ('paint', 'clear'):
                    errors.append(f'{ident}: invalid operation')
            if kind in ('object', 'anchor'):
                pos = node.get('position')
                if not isinstance(pos, list) or len(pos) != 2 or not all(number(v) for v in pos):
                    errors.append(f'{ident}: position must be finite [x,y]')
            deps = node.get('depends_on', [])
            if not isinstance(deps, list) or any(not isinstance(d, str) for d in deps):
                errors.append(f'{ident}: depends_on must be string ID list')
            visit(node.get('children', []), depth + 1)
    visit(world.get('nodes', []))
    for ident, node in nodes.items():
        for dep in node.get('depends_on', []) if isinstance(node.get('depends_on', []), list) else []:
            if isinstance(dep, str) and dep not in nodes:
                errors.append(f'{ident}: missing dependency {dep}')
    visited, active = set(), set()
    def check_cycle(ident):
        if ident in active:
            errors.append(f'Dependency cycle at {ident}'); return
        if ident in visited: return
        active.add(ident)
        for dep in nodes[ident].get('depends_on', []):
            if isinstance(dep, str) and dep in nodes: check_cycle(dep)
        active.remove(ident); visited.add(ident)
    if not errors:
        for ident in nodes: check_cycle(ident)
    return errors


def require_valid(world):
    errors = validate_world(world)
    if errors:
        raise WorldError('; '.join(errors))
