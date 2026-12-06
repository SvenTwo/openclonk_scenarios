"""Bounded graphical engine validation using isolated player/config state."""
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib


def smoke(scenario, player, output, repo, timeout=60, reference=False):
    scenario, player, output, repo = [Path(p).expanduser().resolve() for p in (scenario, player, output, repo)]
    if not scenario.is_dir() or not (scenario/'Scenario.txt').is_file():
        raise ValueError('Smoke requires an unpacked scenario')
    if not player.exists() or player.suffix.lower() != '.ocp':
        raise ValueError('Provide an existing .ocp player; smoke copies it')
    if output.exists():
        raise ValueError('Smoke output must be a new directory to keep evidence isolated')
    if timeout < 5 or timeout > 600:
        raise ValueError('Smoke timeout must be between 5 and 600 seconds')
    engine = repo/('build/openclonk.app/Contents/MacOS/openclonk' if sys.platform == 'darwin' else 'build/openclonk')
    if not engine.is_file():
        raise ValueError('Build the OpenClonk engine before running smoke')
    output.mkdir(parents=True)
    profile = output/'TestPlayer.ocp'
    if player.is_dir():
        shutil.copytree(player, profile)
    else:
        shutil.copy2(player, profile)
    userdata = output/'userdata'
    userdata.mkdir()
    config = output/'engine.config'
    config.write_text('[General]\nUserDataPath="'+str(userdata)+'"\nLanguageEx="US"\n[Graphics]\nWindowed=1\nResX=1024\nResY=768\n[Sound]\nMusic=0\nFEMusic=0\n')
    screenshot = output/'landscape.png'
    command = [str(engine), '--fullscreen', '--nonetwork', '--config='+str(config), '--world-smoke='+str(screenshot), str(scenario), str(profile)]
    started = time.monotonic()
    log = output/'engine.log'
    with log.open('w') as stream:
        process = subprocess.Popen(command, cwd=repo, stdout=stream, stderr=subprocess.STDOUT)
        try:
            code = process.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
            raise ValueError('Engine smoke timed out; only its own process was terminated. See '+str(log))
    text = log.read_text(errors='replace')
    # macOS script errors can appear only in the engine's own log, not stdout.
    native_log = userdata/'OpenClonk.log'
    if native_log.is_file():
        text += '\n'+native_log.read_text(errors='replace')
    problems = []
    if code != 0:
        problems.append('exit code '+str(code))
    markers = ['Game started.', 'OCWORLD_CAPTURE_READY', 'OCWORLD_SMOKE_COMPLETE', 'Engine shut down.']
    if not reference:
        markers += ['OCWORLD_OBJECTS_READY', 'OCWORLD_WORLD_READY', 'OCWORLD_PLAYER_READY']
    for marker in markers:
        if marker not in text:
            problems.append('missing '+marker)
    if 'Player join:' not in text:
        problems.append('no player joined')
    if re.search(r'\b[1-9][0-9]* errors\b|ERROR:|script error|FatalError', text, re.I):
        problems.append('engine reported errors')
    if not screenshot.is_file():
        problems.append('missing screenshot')
    else:
        try:
            size = validate_png(screenshot.read_bytes())
        except ValueError as error:
            problems.append(str(error))
    manifest = scenario/'manifest.json'
    export = json.loads(manifest.read_text()) if manifest.is_file() else None
    if export and export.get('survival_frames') and 'OCWORLD_SURVIVAL_VERIFIED' not in text:
        problems.append('missing OCWORLD_SURVIVAL_VERIFIED')
    if export and 'size' in locals() and size != (export['width'], export['height']):
        problems.append('screenshot dimensions do not match exported world')
    result = {'reference_scenario': reference, 'scenario': str(scenario), 'success': not problems, 'exit_code': code, 'seconds': round(time.monotonic()-started,2), 'log':str(log), 'screenshot':str(screenshot), 'problems':problems}
    if export:
        result['export'] = export
    if 'size' in locals():
        result['capture'] = {'world_bounds':[0,0,*size], 'pixel_size':list(size), 'scale':1, 'mode':'full-landscape'}
    (output/'result.json').write_text(json.dumps(result,indent=2,sort_keys=True)+'\n')
    if problems:
        raise ValueError('; '.join(problems)+'; see '+str(log))
    return result


def validate_png(data):
    """Validate complete screenshot chunks/CRCs and return IHDR dimensions."""
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('invalid PNG signature')
    offset=8; size=None; image_data=False
    while offset < len(data):
        if offset+12 > len(data): raise ValueError('truncated PNG chunk')
        length=struct.unpack('>I',data[offset:offset+4])[0]
        end=offset+12+length
        if end > len(data): raise ValueError('truncated PNG payload')
        kind=data[offset+4:offset+8]; payload=data[offset+8:offset+8+length]
        crc=struct.unpack('>I',data[end-4:end])[0]
        if zlib.crc32(kind+payload)&0xffffffff != crc: raise ValueError('invalid PNG checksum')
        if kind == b'IHDR':
            if size is not None or length != 13 or offset != 8: raise ValueError('invalid PNG header')
            size=struct.unpack('>II',payload[:8])
            if not all(size): raise ValueError('empty PNG dimensions')
        if kind == b'IDAT': image_data=True
        if kind == b'IEND':
            if not size or not image_data or length or end != len(data): raise ValueError('invalid PNG end')
            return size
        offset=end
    raise ValueError('missing PNG end')
