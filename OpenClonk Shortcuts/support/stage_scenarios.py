"""Stage the existing Web client with all current Slime World maps."""

import json
from pathlib import Path
import re
import shutil
import sys
import tempfile


def stage(engine, scenarios, tool, base, output):
    sys.path.insert(0, str(engine / "tools/web"))
    from deploy_tonky import verified_packs
    from pack_assets import GROUPS, SHELL_FILES, build_manifest, pack_group

    maps = sorted(path for path in scenarios.glob("SlimeWorld*.ocs") if path.is_dir())
    if not maps or any(
        not re.fullmatch(r"SlimeWorld[A-Za-z0-9_-]*\.ocs", path.name)
        or not (path / "Scenario.txt").is_file() for path in maps
    ):
        raise ValueError("Expected unpacked SlimeWorld*.ocs folders with Scenario.txt")

    list(verified_packs(base))
    old = json.loads((base / "asset-manifest.json").read_text(encoding="utf-8"))
    group = "Experimental.ocf"
    output.mkdir(parents=True, exist_ok=False)
    with tempfile.TemporaryDirectory(prefix="pack-", dir=output) as temp:
        work = Path(temp)
        source = work / "source" / group
        shutil.copytree(engine / "planet" / group, source,
                        ignore=shutil.ignore_patterns("SlimeWorld*.ocs"))
        for path in maps:
            shutil.copytree(path, source / path.name)
        required = tuple(GROUPS[group]) + tuple(f"{path.name}/Scenario.txt" for path in maps)
        packed = work / group
        size, sha = pack_group(tool, source, packed, work, required)
        entries = [
            {**entry, "size": size, "sha256": sha} if entry["path"] == group else entry
            for entry in old["entries"]
        ]
        manifest = build_manifest(entries)
        assets = output / "assets" / manifest["buildId"]
        assets.mkdir(parents=True)
        for entry in entries:
            name = entry["path"]
            original = packed if name == group else base / "assets" / old["buildId"] / name
            shutil.copyfile(original, assets / name)

    for name in (*SHELL_FILES, "openclonk.mjs", "openclonk.wasm"):
        shutil.copyfile(base / name, output / name)
    profiles = output / "profiles.mjs"
    launcher = profiles.read_text(encoding="utf-8")
    prefix = "export const SCENARIOS = Object.freeze([\n"
    if launcher.count(prefix) != 1:
        raise ValueError("Could not find the scenario list in the built launcher")
    launcher = re.sub(r'(?m)^  \{ path: "Experimental\.ocf/SlimeWorld[^"]*\.ocs",[^\n]*\n', "", launcher)
    links = []
    for path in maps:
        title_file = path / "Title.txt"
        title = next((line[3:] for line in title_file.read_text(encoding="utf-8-sig").splitlines()
                      if line.startswith("US:")), path.stem) if title_file.is_file() else path.stem
        links.append(f'  {{ path: {json.dumps(f"{group}/{path.name}")}, label: {json.dumps(title)} }},\n')
    # Keep the tutorial first in the launcher's default selection.
    before, scenarios_and_rest = launcher.split(prefix, 1)
    list_end = scenarios_and_rest.index("]);")
    profiles.write_text(
        before + prefix + scenarios_and_rest[:list_end] + "".join(links) + scenarios_and_rest[list_end:],
        encoding="utf-8",
    )
    (output / "asset-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    list(verified_packs(output))
    print("Staged " + ", ".join(path.stem for path in maps))


if __name__ == "__main__":
    try:
        stage(*(Path(arg).resolve() for arg in sys.argv[1:]))
    except (OSError, ValueError, TypeError) as error:
        raise SystemExit(f"Could not stage Slime World: {error}")
