"""Optional verified archive export; editable scenario directories remain untouched."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def _files(directory):
    result = {}
    for path in sorted(directory.rglob('*')):
        if path.is_symlink():
            raise ValueError('Packing does not follow symlinks: '+str(path))
        if path.is_file():
            result[path.relative_to(directory).as_posix()] = hashlib.sha256(path.read_bytes()).hexdigest()
        elif not path.is_dir():
            raise ValueError('Packing supports regular files and directories only: '+str(path))
    return result


def _run(tool, *args):
    try:
        result = subprocess.run([str(tool), *map(str,args)], capture_output=True, text=True, timeout=120)
    except subprocess.TimeoutExpired as error:
        raise ValueError('c4group timed out while verifying archive export') from error
    if result.returncode:
        raise ValueError('c4group failed: '+(result.stdout+result.stderr)[-2000:])
    # The executable sometimes returns zero on failure. Filesystem verification below
    # is authoritative; an exit code alone is deliberately not a success criterion.
    return result


def pack_scenario(source: Path, destination: Path, repo: Path) -> dict:
    """Create a separate .ocs archive only after a byte-exact unpacked roundtrip.

    Existing destinations are never overwritten. All staging/roundtrip files are private
    temporary copies. The source remains an unpacked directory throughout the operation.
    """
    source = Path(source).expanduser().absolute()
    destination = Path(destination).expanduser().absolute()
    if source.is_symlink() or not source.is_dir() or source.suffix.lower() != '.ocs':
        raise ValueError('Pack source must be an unpacked, non-symlink .ocs directory')
    if destination.suffix.lower() != '.ocs' or destination.is_symlink():
        raise ValueError('Archive destination must be a separate non-symlink .ocs path')
    source = source.resolve()
    destination = destination.resolve()
    if destination == source:
        raise ValueError('Archive destination must differ from unpacked source')
    if source in destination.parents:
        raise ValueError('Archive destination must not be inside the source scenario')
    if destination.exists():
        raise ValueError('Archive destination already exists; refusing to overwrite it')
    if not (source/'Scenario.txt').is_file():
        raise ValueError('Unpacked scenario is missing Scenario.txt')
    tool = Path(repo).expanduser().resolve()/'build/c4group'
    if not tool.is_file():
        raise ValueError('Build c4group before exporting an archive')
    baseline = _files(source)
    destination.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.ocworld-pack-',dir=destination.parent) as temporary:
        temp = Path(temporary)
        archive = temp/'Export.ocs'
        _run(tool,source,'-t',archive)
        if not archive.is_file() or archive.stat().st_size == 0:
            raise ValueError('c4group did not create a nonempty archive')
        # Explode only a copy; never run -p, -u, or -x on the source.
        roundtrip = temp/'Roundtrip.ocs'
        shutil.copyfile(archive,roundtrip)
        _run(tool,roundtrip,'-x')
        if not roundtrip.is_dir():
            raise ValueError('c4group roundtrip did not unpack the archive')
        restored = _files(roundtrip)
        if restored != baseline:
            missing = sorted(set(baseline)-set(restored))
            added = sorted(set(restored)-set(baseline))
            changed = sorted(name for name in set(baseline)&set(restored) if baseline[name]!=restored[name])
            raise ValueError(f'Archive roundtrip mismatch: missing={missing}, added={added}, changed={changed}')
        if _files(source) != baseline:
            raise ValueError('Source changed during packing; archive was not published')
        archive_hash = hashlib.sha256(archive.read_bytes()).hexdigest()
        size = archive.stat().st_size
        try:
            # Same-filesystem hardlink publishes without replacing a concurrently created path.
            os.link(archive,destination)
        except FileExistsError as error:
            raise ValueError('Archive destination appeared during packing; refusing to overwrite it') from error
    return {'source':str(source),'archive':str(destination),'bytes':size,
            'sha256':archive_hash,'file_count':len(baseline),'roundtrip_verified':True,
            'source_remains_unpacked':source.is_dir()}
