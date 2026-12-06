"""CLI for synchronized, deterministic OpenClonk scenario authoring."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
if sys.platform == 'win32':
    import msvcrt
else:
    import fcntl

from .checkout import engine_checkout

ROOT = engine_checkout()
BASE = Path(__file__).resolve().parents[1]


def read(path):
    return json.loads(Path(path).read_text())


def write(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    text = json.dumps(value, indent=2, sort_keys=True) + '\n'
    with tempfile.NamedTemporaryFile('w', dir=path.parent, delete=False) as out:
        out.write(text)
        name = out.name
    os.replace(name, path)


def emit(value):
    print(json.dumps(value, indent=2, sort_keys=True))


def source(args):
    from .figma import fetch_snapshot, normalize_snapshot
    if getattr(args, 'file_key', None):
        raw = fetch_snapshot(args.file_key, getattr(args, 'node', None))
        return normalize_snapshot(raw, getattr(args, 'node', None))
    raw = read(args.source)
    if 'nodes' in raw and 'width' in raw and 'version' in raw:
        return raw
    return normalize_snapshot(raw, getattr(args, 'node', None))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    for name in ('sync', 'detail', 'validate', 'import-figma'):
        p = commands.add_parser(name)
        choice = p.add_mutually_exclusive_group(required=True)
        choice.add_argument('--source', type=Path, help='World JSON or bridge/REST snapshot')
        choice.add_argument('--file-key', help='Pull Figma via REST using FIGMA_ACCESS_TOKEN')
        p.add_argument('--node', help='Figma root node ID')
        if name in ('sync', 'detail'):
            p.add_argument('--state', type=Path, required=True, help='Accepted detailed world baseline')
            p.add_argument('--library', type=Path, help='Scenario-local library JSON or directory')
            p.add_argument('--global-library', type=Path, action='append', default=[])
            p.add_argument('--refresh-libraries', action='store_true')
        if name in ('sync', 'import-figma'):
            p.add_argument('--output', type=Path, required=True)
        if name == 'sync':
            p.add_argument('--repo', type=Path, default=ROOT)
            p.add_argument('--pack', type=Path, metavar='ARCHIVE.ocs', help='Also create a verified archive; keep the unpacked output')
    p = commands.add_parser('compile')
    p.add_argument('world', type=Path)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--repo', type=Path, default=ROOT)
    p.add_argument('--pack', type=Path, metavar='ARCHIVE.ocs', help='Also create a verified archive; keep the unpacked output')
    p = commands.add_parser('agent-job')
    p.add_argument('world', type=Path)
    p.add_argument('region')
    p.add_argument('--output', type=Path, required=True)
    p = commands.add_parser('apply-agent-patch')
    p.add_argument('world', type=Path)
    p.add_argument('job', type=Path)
    p.add_argument('patch', type=Path)
    p.add_argument('--output', type=Path, required=True)
    p = commands.add_parser('bridge')
    p.add_argument('operation', choices=['snapshot', 'materialize'])
    p.add_argument('--world', type=Path)
    p.add_argument('--root', help='Existing Figma scenario frame ID')
    p.add_argument('--expected-snapshot', type=Path)
    target = p.add_mutually_exclusive_group(required=True)
    target.add_argument('--output', type=Path)
    target.add_argument('--batch-dir', type=Path, help='Write sequential bounded materialization scripts and manifest')
    p.add_argument('--max-script-chars', type=int, default=45000)
    p = commands.add_parser('edit')
    p.add_argument('world', type=Path)
    p.add_argument('edit', type=Path, help='Structured edit JSON')
    p.add_argument('--output', type=Path, required=True)
    p = commands.add_parser('agent-run')
    p.add_argument('world', type=Path)
    p.add_argument('region')
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--timeout', type=int, default=180)
    p.add_argument('--runner', nargs=argparse.REMAINDER, required=True, help='Executable and args; reads job JSON stdin, writes patch JSON stdout')
    p = commands.add_parser('check-layout')
    p.add_argument('scenario', type=Path)
    p.add_argument('--anchors', type=Path, required=True, help='Entrance, chamber and ocean center coordinates in JSON')
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--repo', type=Path, default=ROOT)
    p = commands.add_parser('coverage')
    p.add_argument('world', type=Path)
    p.add_argument('--output', type=Path, required=True, help='Coverage JSON; sibling Markdown table also written')
    p = commands.add_parser('launch')
    p.add_argument('scenario', type=Path)
    p.add_argument('--player', type=Path, required=True)
    p.add_argument('--mode', choices=['editor', 'play'], default='play')
    p.add_argument('--log', type=Path)
    p.add_argument('--config', type=Path)
    p.add_argument('--repo', type=Path, default=ROOT)
    p = commands.add_parser('smoke')
    p.add_argument('scenario', type=Path)
    p.add_argument('--player', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--timeout', type=int, default=60)
    p.add_argument('--repo', type=Path, default=ROOT)
    p.add_argument('--reference', action='store_true', help='Capture an existing scenario without generated-world assertion markers')
    args = parser.parse_args(argv)
    lock = None
    try:
        if args.command in ('sync', 'detail'):
            args.state.parent.mkdir(parents=True, exist_ok=True)
            lock = args.state.with_name(args.state.name+'.lock').open('a+b')
            try:
                if sys.platform == 'win32':
                    lock.seek(0)
                    msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
                else:
                    fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError as error:
                raise ValueError('Cannot lock synchronization state: ' + str(error)) from error
        if args.command in ('sync', 'detail', 'validate', 'import-figma'):
            world = source(args)
            from .model import validate_world
            errors = validate_world(world)
            if errors:
                raise ValueError('; '.join(errors))
            if args.command == 'validate':
                emit({'valid': True, 'id': world['id']})
            elif args.command == 'import-figma':
                write(args.output, world)
                emit({'imported': str(args.output), 'id': world['id']})
            else:
                from .sync import synchronize
                previous = read(args.state) if args.state.exists() else None
                from .library import load_library
                if previous and not args.refresh_libraries:
                    world['library_locks'] = previous.get('library_locks', {})
                elif args.refresh_libraries:
                    world.pop('library_locks', None)
                world = load_library(world, BASE/'library', args.global_library, args.library)
                detailed, report = synchronize(world, previous)
                if args.command == 'sync':
                    from .compiler import compile_world
                    result = compile_world(detailed, args.output, args.repo)
                    report['export'] = result
                    if args.pack:
                        from .packaging import pack_scenario
                        report['archive'] = pack_scenario(args.output, args.pack, args.repo)
                # Advance baseline only after successful compile.
                write(args.state, detailed)
                emit(report)
        elif args.command == 'compile':
            from .compiler import compile_world
            result = compile_world(read(args.world), args.output, args.repo)
            if args.pack:
                from .packaging import pack_scenario
                result['archive'] = pack_scenario(args.output, args.pack, args.repo)
            emit(result)
        elif args.command == 'check-layout':
            from .layout_checks import verify_scenario
            report = verify_scenario(args.scenario, args.repo, read(args.anchors))
            write(args.output, report)
            emit(report)
            return 0 if report['success'] else 2
        elif args.command == 'coverage':
            from .coverage import catalogue_coverage, coverage_markdown
            report = catalogue_coverage(read(args.world))
            write(args.output, report)
            args.output.with_suffix('.md').write_text(coverage_markdown(report))
            emit({key:value for key,value in report.items() if key != 'objects'})
        elif args.command == 'agent-job':
            from .sync import make_agent_job
            write(args.output, make_agent_job(read(args.world), args.region))
            emit({'job': str(args.output)})
        elif args.command == 'apply-agent-patch':
            from .sync import apply_agent_patch
            write(args.output, apply_agent_patch(read(args.world), read(args.job), read(args.patch)))
            emit({'world': str(args.output)})
        elif args.command == 'bridge':
            from .figma import snapshot_script, materialize_script, materialize_scripts
            if args.batch_dir:
                if args.operation != 'materialize':
                    raise ValueError('--batch-dir is only supported for materialize')
                scripts = materialize_scripts(read(args.world), args.root,
                    read(args.expected_snapshot) if args.expected_snapshot else None,
                    max_chars=args.max_script_chars)
                args.batch_dir.mkdir(parents=True, exist_ok=True)
                paths = []
                for index, script in enumerate(scripts):
                    stage = 'init' if index == 0 else 'finalize' if index == len(scripts)-1 else 'baseline' if '"stage":"baseline"' in script else 'append'
                    path = args.batch_dir / f'{index:03d}-{stage}.js'
                    path.write_text(script)
                    paths.append(str(path))
                manifest = {'operation': 'materialize', 'scripts': paths,
                    'characters': [len(script) for script in scripts],
                    'instructions': 'Execute scripts in listed order on the same Figma Design page; retries are idempotent. Only finalize publishes the draft.'}
                write(args.batch_dir / 'manifest.json', manifest)
                emit(manifest)
            else:
                script = snapshot_script(args.root) if args.operation == 'snapshot' else materialize_script(read(args.world), args.root, read(args.expected_snapshot) if args.expected_snapshot else None)
                args.output.parent.mkdir(parents=True, exist_ok=True)
                args.output.write_text(script)
                emit({'script': str(args.output), 'operation': args.operation})
        elif args.command == 'edit':
            from .sync import apply_edit
            write(args.output, apply_edit(read(args.world), read(args.edit)))
            emit({'world': str(args.output)})
        elif args.command == 'agent-run':
            from .sync import make_agent_job, apply_agent_patch
            world = read(args.world)
            job = make_agent_job(world, args.region)
            runner = args.runner[1:] if args.runner[:1] == ['--'] else args.runner
            if not runner:
                raise ValueError('Provide an agent runner executable after --')
            completed = subprocess.run(runner, input=json.dumps(job), text=True, capture_output=True, timeout=args.timeout)
            if completed.returncode:
                raise ValueError('Agent runner failed with code '+str(completed.returncode))
            # Re-read current source to detect a concurrent on-disk edit.
            write(args.output, apply_agent_patch(read(args.world), job, json.loads(completed.stdout)))
            emit({'world': str(args.output), 'target': args.region})
        elif args.command == 'launch':
            cmd = [sys.executable, str(BASE/'skills/openclonk-scenarios/scripts/launch.py'), str(args.scenario), '--mode', args.mode, '--player', str(args.player), '--repo', str(args.repo)]
            for name in ('log', 'config'):
                if getattr(args, name):
                    cmd += ['--'+name, str(getattr(args, name))]
            return subprocess.call(cmd)
        elif args.command == 'smoke':
            from .runtime import smoke
            emit(smoke(args.scenario, args.player, args.output, args.repo, args.timeout, args.reference))
        return 0
    except (ValueError, OSError, KeyError, TypeError, subprocess.TimeoutExpired) as error:
        print('ocworld: ' + str(error), file=sys.stderr)
        return 2
    finally:
        if lock is not None:
            lock.close()


if __name__ == '__main__':
    raise SystemExit(main())
