"""Deterministic region recipes with stable leaf identities and override preservation."""
import copy
import random
import math
from .terrain import profile, sample_profile, ground_polygon, interior_patch, blob, contains_polygon, flatten_terrain, material_at, is_solid, inside, interior_vein, seeded_vein, ribbon_polygon, polygon_is_simple
from .model import WorldError, has_protected_content, index_nodes, require_valid, semantic_node, stable_hash, walk_nodes

GENERATOR_VERSION = 3
AGENT_VERSION = 1

def generator_version(kind):
    return 2 if kind == 'coastal-landscape' else 1 if kind == 'cave-network' else AGENT_VERSION if kind == 'agent' else (6 if kind in ('cave','mountain','earth','veins') else 5 if kind == 'ecosystem' else (5 if kind in ('beach',) else GENERATOR_VERSION))
BUILTINS = ('mountain', 'beach', 'earth', 'cave', 'palms', 'village', 'ecosystem', 'veins', 'coastal-landscape', 'cave-network')


def _terrain(key, polygon, material, order, channel='fg', operation='paint'):
    return {'id': key, 'kind': 'terrain', 'polygon': polygon, 'material': material,
            'order': order, 'channel': channel, 'operation': operation}


def _rectangle(x, y, w, h):
    return [[x,y], [x+w,y], [x+w,y+h], [x,y+h]]


def _resolve(world, node):
    generator = node['generator']
    if not isinstance(generator, str):
        raise WorldError(f"{node['id']}: generator must be a string")
    params = {}
    seen = set()
    library = world.get('library', {})
    def resolve(name):
        if name in seen: raise WorldError('Generator library inheritance cycle')
        seen.add(name)
        if name in library:
            definition = library[name]
            base = resolve(definition.get('extends', ''))
            params.update(definition.get('params', {}))
            return base
        if name not in BUILTINS and name != 'agent':
            raise WorldError(f'Unknown generator: {name}')
        return name
    builtin = resolve(generator)
    params.update(node.get('params', {}))
    return builtin, params


def _recipe(kind, p, seed):
    if kind in ('coastal-landscape','cave-network'):
        from .natural_world import natural_recipe
        return natural_recipe(kind,p,seed)
    if kind == 'ecosystem':
        from .ecology import ecosystem_recipe
        return ecosystem_recipe(p,seed)
    w, h = p.get('width', 400), p.get('height', 240)
    if not all(isinstance(v, (int, float)) and 0 < v <= 100000 for v in (w, h)):
        raise WorldError('Generator width and height must be positive and bounded')
    order = int(p.get('order', 10))
    empty=bool(p.get('empty',False))
    if kind in ('mountain','beach','earth'):
        surface=profile(kind,w,h,p,seed)
        key={'mountain':'rock','beach':'sand','earth':'earth'}[kind]
        material=p.get('material',{'mountain':'Rock-rock','beach':'Sand-sand','earth':'Earth-earth'}[kind])
        result=[_terrain(key,ground_polygon(surface,w,h),material,order)]
        if empty:return result
        from .geology import mixed_geology
        result += mixed_geology(result,surface,w,h,seed,order+1,float(p.get('mix_density',1)))
        palettes={
          'mountain':['Rock-rock_smooth','Granite-granite','Earth-earth','Firestone-firestone','Coal-coal','Ore-ore'],
          'beach':['SandDry-sand','Earth-earth','Earth-earth_root','SandDry-sand','Rock-rock_smooth'],
          'earth':['Earth-earth_root','Earth-earth_spongy','Rock-rock','Granite-granite','Firestone-firestone','Coal-coal']}
        count=int(p.get('patches',max(12,min(120,w*h/5200))))
        if not 0<=count<=1000:raise WorldError('patches outside 0..1000')
        for i in range(count):
            mat=palettes[kind][i%len(palettes[kind])]
            if mat.split('-')[0] in ('Ore','Firestone','Coal','Gold'):
                polygon=interior_vein(surface,w,h,seed,i,p.get('vein_length',[100,230]),p.get('vein_thickness',[12,26]),p.get('vein_bend',.22))
            else:
                polygon=interior_patch(surface,w,h,seed,i,(18,68),(10,38))
            if polygon:
                result.append(_terrain(f'patch-{i}',polygon,mat,order+4))
        count=int(p.get('embedded_objects',max(8,min(100 if kind=='earth' else 80,w*h/(4200 if kind=='earth' else 9500)))))
        if not 0<=count<=1000:raise WorldError('embedded_objects outside 0..1000')
        earth_hosts=[n['polygon'] for n in result if n['material'].split('-')[0]=='Earth']
        for i in range(count):
            definition=['Rock','Loam','Firestone'][i%3]
            rng=random.Random(f'{seed}:buried:{i}')
            candidates=[]
            for attempt in range(12):
                if definition!='Rock' and earth_hosts:
                    host=earth_hosts[(i+attempt)%len(earth_hosts)]
                    left,right=min(x for x,y in host),max(x for x,y in host)
                    top,bottom=min(y for x,y in host),max(y for x,y in host)
                    for _ in range(20):
                        x,y=rng.uniform(left,right),rng.uniform(top,bottom)
                        if inside(x,y,host):break
                    else:continue
                elif definition=='Rock' or kind=='earth':
                    polygon=interior_patch(surface,w,h,f'{seed}:objects:{i}',attempt,(3,4),(3,4))
                    if not polygon:continue
                    x=sum(v[0] for v in polygon)/len(polygon);y=sum(v[1] for v in polygon)/len(polygon)
                else:continue
                candidates.append([round(x,4),round(y,4)])
            if candidates:
                result.append({'id':f'buried-{i}','kind':'object','definition':definition,
                               'position':candidates[0],'anchor':'origin',
                               '_placement':{'mode':'buried','candidates':candidates,
                                             'allowed':['Earth'] if definition!='Rock' else ['Earth','Rock','Granite','Sand','SandDry']}})
        surface_count=int(p.get('surface_objects',max(3,min(30,w/(65 if kind=='earth' else 170)))))
        if not 0<=surface_count<=1000:raise WorldError('surface_objects outside 0..1000')
        for i in range(surface_count):
            rng=random.Random(f'{seed}:surface:{i}')
            x=rng.uniform(min(8,w/4),max(w-8,w*3/4));y=sample_profile(surface,x)
            definition=['Grass','Grass','Wood','Rock'][i%4] if kind=='earth' else ['Wood','Rock'][i%2]
            result.append({'id':f'surface-{i}','kind':'object','definition':definition,
                           'position':[round(x,4),round(y,4)],'anchor':'bottom',
                           '_placement':{'mode':'surface','requested_y':round(y,4),'search':80}})
        return result
    if kind == 'cave':
        roof = float(p.get('roof',36))
        if not 0<=roof<h:raise WorldError('cave roof must be between zero and height')
        if p.get('flat',False):
            polygon=_rectangle(0,roof,w,h-roof)
        else:
            rng=random.Random(f'{seed}:cave-wall')
            n=max(16,min(96,int(w/10)))
            depth=h-roof
            phase=rng.uniform(0,math.tau)
            upper=[];lower=[]
            # Narrow rounded ends, broad asymmetric chambers, and rock teeth at
            # several scales. Amplitudes scale with chamber height, not fixed pixels.
            for i in range(n+1):
                t=i/n
                taper=abs(2*t-1)**6
                ceiling=(.06+.30*taper+.13*(.5+.5*math.sin(t*math.tau*2+phase))
                         +.09*(.5+.5*math.sin(t*math.tau*7+phase))
                         +rng.uniform(0,.045))
                floor=(.025+.28*taper+.055*(.5+.5*math.sin(t*math.tau*3+phase))
                       +rng.uniform(0,.035))
                upper.append([round(w*t,4),round(roof+depth*min(.52,ceiling),4)])
                lower.append([round(w*t,4),round(h-depth*floor,4)])
            lower.reverse()
            polygon=upper+lower
        result = [_terrain('background', polygon, 'Tunnel-tunnel', 100, 'bg'),
                  _terrain('air', polygon, 'Tunnel-tunnel', 100)]
        count=0 if empty else int(p.get('gold_veins',3))
        if not 0<=count<=1000:raise WorldError('gold_veins outside 0..1000')
        host=p.get('_host_polygon')
        for i in range(count):
            vein=seeded_vein(w,roof,seed,i,p.get('vein_length',[80,160]),p.get('vein_thickness',[8,18]),p.get('vein_bend',.2),host)
            if vein:result.append(_terrain(f'gold-{i}',vein,'Gold-gold',50))
        return result
    if kind == 'veins':
        if empty:return []
        count=int(p.get('count',6))
        if not 0<=count<=1000:raise WorldError('vein count outside0..1000')
        materials=p.get('materials',['Ore-ore','Firestone-firestone','Coal-coal','Gold-gold'])
        if not isinstance(materials,list) or not materials or not all(isinstance(m,str) for m in materials):
            raise WorldError('veins materials must be a nonempty string list')
        host=p.get('host_polygon',p.get('_host_polygon'))
        paths=p.get('paths')
        if paths is not None and (not isinstance(paths,list) or len(paths)>1000):raise WorldError('paths must be a bounded list')
        result=[]
        for i in range(len(paths) if paths is not None else count):
            if paths is not None:
                thickness=p.get('thickness',18)
                if isinstance(thickness,list):thickness=sum(thickness)/2
                polygon=ribbon_polygon(paths[i],thickness,f'{seed}:explicit:{i}')
                if any(x<0 or y<0 or x>w or y>h for x,y in polygon):raise WorldError('Explicit vein path extends outside region')
                if host and not contains_polygon(host,polygon):raise WorldError('Explicit vein path extends outside host')
            else:
                polygon=seeded_vein(w,h,seed,i,p.get('length',[110,250]),p.get('thickness',[12,26]),p.get('bend',.22),host)
            if polygon:result.append(_terrain(f'vein-{i}',polygon,materials[i%len(materials)],p.get('order',50)))
        return result
    if kind in ('palms', 'village'):
        count = 0 if empty else int(p.get('count', 5 if kind == 'palms' else 2))
        if not 0 <= count <= 1000: raise WorldError('object count outside 0..1000')
        surface = p.get('surface_y', h)
        # Per-index samples do not depend on count: reducing density preserves survivors.
        result = []
        for i in range(count):
            rng = random.Random(f'{seed}:{kind}:{i}')
            x = p.get('positions', [])[i] if i < len(p.get('positions', [])) else rng.uniform(min(24,w/4),max(w-24,w*3/4))
            result.append({'id': f'instance-{i}', 'kind': 'object', 'definition': 'Tree_Coconut' if kind == 'palms' else 'WoodenCabin', 'position': [round(x,4),surface], 'anchor': 'bottom', '_placement':{'mode':'surface','requested_y':surface,'search':p.get('support_search',100)}})
        return result
    raise WorldError(f'No deterministic recipe for {kind}')


def generation_input(world, node, version=None):
    """Pure generation input resolution: no recipe execution, suitable for compiler freshness checks."""
    nodes = index_nodes(world)
    ancestors = {}
    def collect(items, chain=()):
        for item in items:
            ancestors[item['id']] = chain
            collect(item.get('children', []), chain+(item['id'],))
    collect(world.get('nodes', []))
    kind, params = _resolve(world, node)
    inherited = {}
    for parent in ancestors.get(node['id'], ()):
        inherited.update(nodes[parent].get('defaults', {}))
    inherited.update(node.get('defaults', {}))
    inherited.update(params)
    params = inherited
    if kind == 'ecosystem':
        from .ecology import catalogue_hash, intent_parameters
        params = intent_parameters(node.get('intent',''),params)
        params['_ecology_catalogue_hash'] = catalogue_hash()
        params['_definition_groups'] = world.get('definition_groups',['Objects.ocd'])
    if kind in ('cave','veins','cave-network'):
        # Derive nearest ancestor's base terrain in cave-local coordinates. Exclude cave
        # descendants to avoid cyclic input signatures and deposits in carved air.
        def offset(ident):
            chain=ancestors.get(ident,())+(ident,)
            return (sum(nodes[key].get('x',0) for key in chain),sum(nodes[key].get('y',0) for key in chain))
        nx,ny=offset(node['id'])
        for parent in reversed(ancestors.get(node['id'],())):
            candidate=next((child for child in nodes[parent].get('children',[]) if child.get('kind')=='terrain'
                            and child.get('generated_key') in ('rock','earth','sand')),None)
            if candidate:
                px,py=offset(parent)
                params['_host_polygon']=[[x+px+candidate.get('x',0)-nx,y+py+candidate.get('y',0)-ny] for x,y in candidate['polygon']]
                break
    context = {dep: {'node': semantic_node(nodes[dep]),
                     'ancestors': [{key: nodes[parent].get(key, 0) for key in ('x','y')}
                                   for parent in ancestors.get(dep, ())]}
               for dep in node.get('depends_on', [])}
    signature = stable_hash({'version': generator_version(kind) if version is None else version, 'generator':kind, 'params':params,
                             'intent':node.get('intent'), 'seed':node.get('seed',node['id']), 'dependencies':context})
    return kind, params, signature


def current_signatures(world):
    return {node['id']: generation_input(world,node)[2]
            for node in walk_nodes(world) if node.get('generator') and node.get('export',True)}


def _ground_candidates(terrain,x,expected,radius,zoom,height,allow_tunnel=True):
    candidates=[]
    lo=max(zoom,int((expected-radius)//zoom)*zoom)
    hi=min(height-zoom,int((expected+radius)//zoom)*zoom)
    for y in range(lo,hi+1,zoom):
        above=material_at(terrain,x,y-zoom,zoom);below=material_at(terrain,x,y,zoom)
        if not is_solid(above) and is_solid(below) and above.split('-')[0] in (('Sky','Tunnel') if allow_tunnel else ('Sky',)):
            candidates.append(y)
    return candidates


def resolve_placements(world):
    terrain,objects=flatten_terrain(world)
    zoom=world['map_zoom'];height=world['height'];width=world['width']
    nodes=index_nodes(world)
    offsets={}
    def locate(items,ox=0,oy=0):
        for item in items:
            x=ox+item.get('x',0);y=oy+item.get('y',0)
            offsets[item['id']]=(x,y);locate(item.get('children',[]),x,y)
    locate(world['nodes'])
    # Old automatic foundations cannot become their own supporting ground on a later sync.
    natural=[item for item in terrain if not item[2].get('_foundation_for') or has_protected_content(item[2])]
    for node,ox,oy in objects:
        placement=node.get('_placement')
        if node.get('definition')!='WoodenCabin' or not placement or placement.get('ecology') or has_protected_content(node):continue
        owner=nodes.get(node.get('generated_by'))
        if not owner:continue
        x=round(ox+node['position'][0]);expected=round(oy+placement['requested_y'])
        support_offsets=list(range(-47,48,zoom))
        if support_offsets[-1]!=47:support_offsets.append(47)
        placement['support_offsets']=support_offsets;placement['clearance_height']=40
        foundation_id=f"{owner['id']}/foundation-{node.get('generated_key',node['id'].split('/')[-1])}"
        existing=nodes.get(foundation_id)
        failure=None;levels=[]
        if x-47<0 or x+47>=width:failure='Cabin footprint extends outside world'
        for dx in support_offsets:
            candidates=_ground_candidates(natural,x+dx,expected,placement.get('search',100),zoom,height,allow_tunnel=False)
            if not candidates:failure='No ground under entire cabin footprint';break
            levels.append(min(candidates,key=lambda y:(abs(y-expected),y)))
        if levels and max(levels)-min(levels)>64:failure='Cabin foundation would exceed maximum height64'
        if foundation_id in owner.get('suppressions',[]):failure='Cabin foundation was explicitly suppressed'
        if not failure:
            top=min(levels);bottom=min(height,max(levels)+zoom)
            px,py=offsets[owner['id']]
            left=math.floor((x-47)/zoom)*zoom;right=(math.floor((x+47)/zoom)+1)*zoom
            foundation=_terrain('foundation-'+node.get('generated_key','cabin'),
                                _rectangle(left-px,top-py,right-left,bottom-top),'Brick-brick',90)
            foundation.update(id=foundation_id,generated_by=owner['id'],generated_key=foundation['id'],
                              authoring='generated',_foundation_for=node['id'])
            foundation['generated_hash']=stable_hash(semantic_node(foundation))
            if existing and has_protected_content(existing):
                # Preserve edited foundation; validation below decides whether building can stay.
                pass
            else:
                owner['children']=[c for c in owner.get('children',[]) if c['id']!=foundation_id]+[foundation]
                nodes[foundation_id]=foundation
            placement['foundation_y']=top-oy
        else:
            placement.pop('foundation_y',None)
            placement['warning']=failure
            if existing and not has_protected_content(existing):
                owner['children']=[c for c in owner.get('children',[]) if c['id']!=foundation_id]
    terrain,objects=flatten_terrain(world)
    for node,ox,oy in objects:
        placement=node.get('_placement')
        if not placement or placement.get('ecology') or has_protected_content(node):continue
        x=round(ox+node['position'][0])
        if placement['mode']=='buried':
            y=round(oy+node['position'][1]);allowed=placement.get('allowed',['Earth'])
            if material_at(terrain,x,y,zoom).split('-')[0] not in allowed:
                for cx,cy in placement.get('candidates',[]):
                    if material_at(terrain,round(ox+cx),round(oy+cy),zoom).split('-')[0] in allowed:
                        node['position']=[cx,cy];x=round(ox+cx);y=round(oy+cy);break
            node['export']=material_at(terrain,x,y,zoom).split('-')[0] in allowed
        elif placement['mode']=='surface':
            expected=round(oy+placement['requested_y']);radius=placement.get('search',100)
            if node.get('definition')=='WoodenCabin':
                candidates=[] if 'foundation_y' not in placement else [round(oy+placement['foundation_y'])]
            else:candidates=_ground_candidates(terrain,x,expected,radius,zoom,height)
            valid=[]
            for y in candidates:
                contacts=placement.get('support_offsets',[0])
                supported=all(is_solid(material_at(terrain,x+dx,y,zoom)) and
                              material_at(terrain,x+dx,y-zoom,zoom).split('-')[0] in ('Sky','Tunnel') for dx in contacts)
                clear=all(material_at(terrain,x+dx,y-dy,zoom).split('-')[0] in ('Sky','Tunnel') for dx in contacts
                          for dy in range(zoom,placement.get('clearance_height',zoom)+1,zoom))
                if supported and clear:valid.append(y)
            if valid:
                node['position'][1]=min(valid,key=lambda y:(abs(y-expected),y))-oy
                node['export']=True;placement.pop('warning',None)
            else:
                node['export']=False
                placement.setdefault('warning','No supported, clear surface at requested placement')
        node['generated_hash']=stable_hash(semantic_node(node))
    from .ecology import resolve_ecology_placements
    resolve_ecology_placements(world)


def detail_world(world, previous=None):
    require_valid(world)
    result = copy.deepcopy(world)
    prior = index_nodes(previous) if previous else {}
    current = index_nodes(result)
    materialized = bool(world.get('materialized'))
    processing, done = set(), set()
    def process(node):
        ident = node['id']
        if ident in done: return
        if ident in processing: raise WorldError(f'Detail dependency cycle at {ident}')
        processing.add(ident)
        for dep in node.get('depends_on', []): process(current[dep])
        if node.get('generator') and node.get('export', True):
            kind, params, signature = generation_input(result, node)
            old = prior.get(ident, {})
            oldstate = old.get('_generation', {})
            state = node.get('_generation', oldstate)
            # Canonicalization improvements (e.g. Figma paint-order sorting) may change an
            # old hash without changing generator inputs. Preserve accepted cached detail.
            equivalent_previous = bool(previous and old.get('generator') and
                oldstate.get('version') == generator_version(kind) and
                generation_input(previous, old)[2] == signature and
                state.get('input_hash') == oldstate.get('input_hash'))
            oldchildren = old.get('children', [])
            children = node.get('children', [])
            if not materialized:
                existing = {c['id'] for c in children}
                children += [copy.deepcopy(c) for c in oldchildren if c.get('generated_by') == ident and c['id'] not in existing]
            generated = {c['id']:c for c in children if c.get('generated_by') == ident}
            suppress = set(node.get('suppressions', [])) | set(old.get('suppressions', []))
            if materialized and state.get('input_hash') == oldstate.get('input_hash'):
                suppress.update(c['id'] for c in oldchildren if c.get('generated_by') == ident and c['id'] not in generated)
            children = [c for c in children if c['id'] not in suppress or c.get('generated_by') != ident]
            preserved = []
            for child in children:
                manual = child.get('generated_hash') and stable_hash(semantic_node(child)) != child['generated_hash']
                if child.get('generated_by') != ident or has_protected_content(child):
                    if manual: child['authoring'] = 'generated-overridden'
                    preserved.append(child)
            if kind == 'agent':
                if state.get('accepted_hash') == generation_input(result,node,version=2)[2]:
                    state = dict(state,accepted_hash=signature)
                if state.get('accepted_hash') != signature:
                    node['resolved'] = False
                else: node['resolved'] = True
                node['children'] = children
            elif (state.get('input_hash') == signature or equivalent_previous) and not node.get('regenerate'):
                node['children'] = children
                node['resolved'] = True
            else:
                new = _recipe(kind,params,node.get('seed',ident))
                kept = {c['id'] for c in preserved}
                output = []
                for child in new:
                    key = child['id']; child['id'] = f'{ident}/{key}'
                    child.update(generated_by=ident,generated_key=key,authoring='generated')
                    child['generated_hash'] = stable_hash(semantic_node(child))
                    if child['id'] not in kept and child['id'] not in suppress: output.append(child)
                node['children'] = preserved + output
                node['resolved'] = True
            node['_generation'] = {'input_hash': signature, 'version': generator_version(kind)}
            if state.get('accepted_hash'):
                node['_generation']['accepted_hash'] = state['accepted_hash']
            node['suppressions'] = sorted(suppress)
            node.pop('regenerate',None)
        processing.remove(ident); done.add(ident)
        for child in node.get('children', []):
            current[child['id']] = child
            process(child)
    for node in result.get('nodes', []): process(node)
    resolve_placements(result)
    # Placement is a deterministic final detailing pass over the final composed landscape.
    # Refresh input receipts after it so dependent object subtrees do not spuriously stale.
    for node in walk_nodes(result):
        if node.get('generator') and node.get('export',True):
            kind,_,signature=generation_input(result,node)
            if kind!='agent':
                node['_generation']['input_hash']=signature
    result['materialized'] = True
    require_valid(result)
    return result
