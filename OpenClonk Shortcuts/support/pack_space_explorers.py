"""Pack the current working copy, including uncommitted scenario changes."""
import os
from pathlib import Path
import sys
import tempfile

scenarios = Path(__file__).resolve().parents[2]
engine = Path(os.environ.get("OPENCLONK_REPO", scenarios.parent / "openclonk")).resolve()
sys.path.insert(0, str(engine / "tools/web"))
from pack_assets import pack_group


def main():
    source = scenarios / "SpaceExplorers.ocf"
    output = engine / "build/ScenarioPacks"
    build = Path(os.environ["LOCALAPPDATA"]) / "OpenClonkBuild"
    if not build.is_dir():
        build = Path.home() / "AppData/Local/OpenClonkBuild"
    tools = [build / "web-native-tools/c4group.exe", build / "build-x64/c4group.exe",
             engine / "build/c4group.exe", engine / "build/pr-verification/web-host/c4group.exe"]
    tool = next((path for path in tools if path.is_file()), None)
    if not tool:
        sys.exit("Cannot find c4group.exe in OpenClonkBuild or the engine build folder.")
    os.environ["PATH"] = str(build / "msys64/ucrt64/bin") + os.pathsep + os.environ["PATH"]
    required = ["FolderMap.txt", "FolderMap.png", "Space.ocd/MissionControl.ocd/Script.c"]
    required.extend(f"{mission.name}/Scenario.txt" for mission in source.glob("*.ocs"))
    output.mkdir(parents=True, exist_ok=True)
    print(f"Packing {source} ...", flush=True)
    with tempfile.TemporaryDirectory(dir=output) as tmp:
        archive = Path(tmp) / source.name
        size, _ = pack_group(tool, source, archive, Path(tmp), required)
        archive.replace(output / source.name)
    print(f"Saved {output / source.name} ({size / 1e6:.1f} MB)")


if __name__ == "__main__":
    main()
