"""Load versioned JSON region definitions with explicit precedence and content locks."""
import copy
import json
from pathlib import Path
from .model import WorldError, stable_hash


def load_library(world, repository=None, global_paths=(), scenario_path=None):
    """Return world with resolved library and locks. Later (more local) entries override.

    Each path is a JSON file {version:1, definitions:{name:{version,extends,params,...}}}
    or a directory containing such files. No downloaded or executable code is loaded.
    Inline world.library is the highest-priority scenario scope.
    """
    result = copy.deepcopy(world)
    merged, sources = {}, {}
    def layer(paths, label):
        local = {}
        for path in paths:
            path = Path(path).expanduser().resolve()
            files = sorted(path.glob('*.json')) if path.is_dir() else [path]
            for file in files:
                try: document = json.loads(file.read_text())
                except (OSError, ValueError) as error: raise WorldError(f'Cannot read library {file}: {error}') from error
                if document.get('type') == 'environment-catalogue' and document.get('version') == 1:
                    continue  # Object habitat data lives beside executable recipe presets.
                if document.get('version') != 1 or not isinstance(document.get('definitions'),dict):
                    raise WorldError(f'{file}: expected version:1 and definitions object')
                for name, definition in document['definitions'].items():
                    if name in local: raise WorldError(f'Ambiguous definition {name} in {label} scope')
                    if not isinstance(definition,dict) or not isinstance(definition.get('version'),str):
                        raise WorldError(f'{file}: {name} requires a string version')
                    if not isinstance(definition.get('extends'),str):
                        raise WorldError(f'{file}: {name} requires extends')
                    local[name] = copy.deepcopy(definition)
                    sources[name] = {'scope':label,'path':str(file)}
        merged.update(local)
    layer(global_paths, 'global')
    if repository and Path(repository).exists(): layer([repository], 'repository')
    if scenario_path: layer([scenario_path], 'scenario')
    inline = copy.deepcopy(world.get('_library_inline', world.get('library',{})))
    # Materialized snapshots include resolved external entries. They must not silently
    # become inline overrides on reload, otherwise upstream upgrades evade lock checks.
    if '_library_inline' in world:
        for name, definition in world.get('library',{}).items():
            old_lock = world.get('library_locks',{}).get(name)
            if old_lock and stable_hash(definition) != old_lock['hash']:
                inline[name] = copy.deepcopy(definition)
    for name, definition in inline.items():
        if not isinstance(definition,dict): raise WorldError(f'Invalid inline definition {name}')
        merged[name] = copy.deepcopy(definition)
        sources[name] = {'scope':'inline'}
    locks = {name:{'version':definition.get('version','inline'), 'hash':stable_hash(definition), **sources[name]}
             for name,definition in sorted(merged.items())}
    # Existing locks forbid silent library upgrades, but location changes are immaterial.
    for name, lock in world.get('library_locks',{}).items():
        if name not in locks or locks[name]['hash'] != lock['hash']:
            raise WorldError(f'Library definition {name} changed; explicitly refresh library_locks to migrate')
    result['_library_inline'] = inline
    result['library'] = merged
    result['library_locks'] = locks
    return result
