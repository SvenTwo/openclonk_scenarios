"""Change reports, targeted edits, and revision-guarded external agent jobs."""
import copy
from .generation import GENERATOR_VERSION, detail_world, generation_input, generator_version
from .model import WorldError, has_protected_content, index_nodes, require_valid, semantic_node, stable_hash


def synchronize(current, previous=None):
    current, annotation_report = apply_annotations(current, previous)
    detailed = detail_world(current, previous)
    before = index_nodes(previous) if previous else {}
    after = index_nodes(detailed)
    added = sorted(set(after)-set(before))
    removed = sorted(set(before)-set(after))
    changed = sorted(key for key in set(before)&set(after)
                     if stable_hash(semantic_node(before[key])) != stable_hash(semantic_node(after[key])))
    regenerated = []
    for key, node in after.items():
        if not node.get('generator'):
            continue
        old = before.get(key)
        signature = node.get('_generation', {}).get('input_hash')
        unchanged = bool(old and old.get('generator') and
                         old.get('_generation', {}).get('version') == generator_version(generation_input(previous,old)[0]) and
                         generation_input(previous, old)[2] == signature)
        if not unchanged:
            regenerated.append(key)
    regenerated.sort()
    return detailed, {'added':added,'removed':removed,'changed':changed,'regenerated':regenerated,
                      'unresolved':sorted(key for key,n in after.items() if n.get('resolved') is False),
                      'revision':stable_hash(detailed), **annotation_report}


def _edit_fields(node, edit):
    operation = edit.get('operation')
    if operation == 'set_params':
        return {key: node.get('params', {}).get(key) for key in edit.get('params', {})}
    if operation == 'move':
        return {'position':node.get('position')} if node.get('kind') in ('object','anchor') else {'position':[node.get('x',0),node.get('y',0)]}
    if operation == 'pin': return {'value':node.get('pinned',False)}
    return {}


def apply_annotations(world, previous=None):
    """Execute structured annotation edits once; preserve free text as pending agent work."""
    result = copy.deepcopy(world)
    receipts = copy.deepcopy((previous or {}).get('annotation_receipts', {}))
    receipts.update(result.get('annotation_receipts', {}))
    applied, pending = [], []
    for annotation in list(index_nodes(result).values()):
        if annotation.get('kind') != 'annotation' or annotation.get('disabled'):
            continue
        ident = annotation['id']
        revision = stable_hash({key:annotation.get(key) for key in ('target','edit','intent','text')})
        receipt = receipts.get(ident)
        edit = copy.deepcopy(annotation.get('edit'))
        if receipt and receipt.get('revision') == revision:
            # An unchanged source snapshot may still contain pre-annotation values, even
            # when it was materialized. Reconstruct accepted effects; later edits win.
            if edit and edit.get('operation') in ('set_params','move','pin'):
                edit.setdefault('target', annotation.get('target'))
                target = index_nodes(result).get(edit['target'])
                if target and _edit_fields(target,edit) == receipt.get('before'):
                    result = apply_edit(result,edit)
            continue
        if edit is None:
            pending.append({'annotation':ident,'target':annotation.get('target'),
                            'intent':annotation.get('intent',annotation.get('text','')),
                            'revision':revision})
            continue
        if not isinstance(edit,dict): raise WorldError(f'{ident}: annotation edit must be an object')
        edit.setdefault('target',annotation.get('target'))
        target = index_nodes(result).get(edit['target'])
        before = _edit_fields(target,edit) if target else {}
        result = apply_edit(result,edit)
        receipts[ident] = {'revision':revision,'edit':edit,'before':before}
        applied.append(ident)
    if receipts: result['annotation_receipts'] = receipts
    return result, {'applied_annotations':applied,'pending_agent_requests':pending}


def apply_edit(world, edit):
    """Apply one explicit structured edit; free text is routed to agent jobs, never guessed."""
    result = copy.deepcopy(world)
    nodes = index_nodes(result)
    ident = edit.get('target')
    if ident not in nodes: raise WorldError(f'Unknown edit target {ident}')
    node = nodes[ident]
    operation = edit.get('operation')
    if operation == 'set_params':
        node.setdefault('params', {}).update(edit.get('params', {}))
    elif operation == 'move':
        if node['kind'] in ('object','anchor'):
            node['position'] = edit['position']
        else:
            node['x'],node['y'] = edit['position']
        if node.get('generated_by'): node['authoring'] = 'generated-overridden'
    elif operation == 'regenerate':
        node['regenerate'] = True
    elif operation == 'pin':
        node['pinned'] = bool(edit.get('value', True))
    elif operation == 'reset_override':
        node['authoring'] = 'generated'
        node.pop('pinned',None)
        parent = nodes.get(node.get('generated_by'))
        if not parent: raise WorldError('Only generated leaves can reset overrides')
        # Hash current value so intentional reset is not detected as a new override.
        node['generated_hash'] = stable_hash(semantic_node(node))
        parent['regenerate'] = True
    elif operation == 'delete':
        def remove(children):
            children[:] = [c for c in children if c['id'] != ident]
            for c in children: remove(c.get('children', []))
        remove(result['nodes'])
        parent = nodes.get(node.get('generated_by'))
        if parent: parent['suppressions'] = sorted(set(parent.get('suppressions',[]))|{ident})
    else:
        raise WorldError(f'Unsupported edit operation {operation!r}')
    require_valid(result)
    return result


def _natural_guidance():
    from pathlib import Path
    return (Path(__file__).resolve().parents[1]/'prompts/natural-region.md').read_text()


def make_agent_job(world, region_id):
    require_valid(world)
    node = index_nodes(world).get(region_id)
    if not node or node.get('kind') != 'region': raise WorldError('Agent target must be a region')
    annotations = []
    for annotation in index_nodes(world).values():
        if annotation.get('kind') == 'annotation' and annotation.get('target') == region_id and not annotation.get('edit') and not annotation.get('disabled'):
            revision = stable_hash({key:annotation.get(key) for key in ('target','edit','intent','text')})
            if world.get('annotation_receipts',{}).get(annotation['id'],{}).get('revision') != revision:
                annotations.append({'id':annotation['id'],'revision':revision,
                                    'intent':annotation.get('intent',annotation.get('text',''))})
    return {'version':1, 'target':region_id, 'base_hash':stable_hash(world), 'annotations':annotations,
            'instructions':node.get('intent',''), 'quality_guidance':_natural_guidance(), 'world':copy.deepcopy(world),
            'patch_contract':{'target':region_id,'base_hash':stable_hash(world),'children':[]},
            'policy':'Replace generated children only; preserve authored, overridden and pinned children. Full-world hash guards all reads.'}


def apply_agent_patch(world, job, patch):
    """Conservative all-read dependency check. Reject stale work rather than overwrite edits."""
    revision = stable_hash(world)
    if job.get('base_hash') != revision or patch.get('base_hash') != revision:
        raise WorldError('Stale agent patch: world changed; generate a new job')
    if patch.get('target') != job.get('target'): raise WorldError('Agent patch target outside job scope')
    if not isinstance(patch.get('children'),list): raise WorldError('Agent patch requires children list')
    result = copy.deepcopy(world)
    target = index_nodes(result)[job['target']]
    keep = []
    for child in target.get('children', []):
        if child.get('generated_by') != target['id'] or has_protected_content(child):
            keep.append(child)
    keep_ids = {n['id'] for n in keep}
    children = copy.deepcopy(patch['children'])
    suppressions = set(target.get('suppressions',[]))
    for child in children:
        if child.get('id') in keep_ids or child.get('id') in suppressions:
            raise WorldError(f"Agent patch attempts to replace protected/suppressed child {child.get('id')}")
        child['generated_by'] = target['id']
        child['authoring'] = 'generated'
        child['generated_hash'] = stable_hash(semantic_node(child))
    target['children'] = keep + children
    target['resolved'] = True
    state = target.setdefault('_generation',{})
    state['accepted_hash'] = state.get('input_hash')
    for annotation in job.get('annotations',[]):
        result.setdefault('annotation_receipts',{})[annotation['id']] = {'revision':annotation['revision'],'agent_target':target['id']}
    require_valid(result)
    return result
