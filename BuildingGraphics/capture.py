#!/usr/bin/env python3
"""Capture a full-map screenshot of two OpenClonk texture sets side by side."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

PROJECT = Path(__file__).resolve().parent
SCENARIO = PROJECT / "BuildingGraphics.ocs"
CAPTURE_NAMES = {0: "original", 1: "windmill", 2: "windmill-guild"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=Path(os.environ.get(
        "OPENCLONK_REPO", PROJECT.parent.parent / "openclonk"
    )))
    parser.add_argument("--engine", type=Path, help="Path to a graphical OpenClonk executable")
    parser.add_argument("--left", type=int, default=0, help="LeftTextures value (default: 0)")
    parser.add_argument("--right", type=int, default=1, help="RightTextures value (default: 1)")
    parser.add_argument("--show-extra-buildings", action="store_true",
                        help="Include the optional fourth row")
    parser.add_argument("--out", type=Path, default=PROJECT / "screenshots")
    args = parser.parse_args()
    repo = args.repo.resolve()
    runner = repo / "tools" / "oc_run.py"
    if not runner.is_file():
        parser.error(f"OpenClonk runner missing at {runner}. Use --repo or OPENCLONK_REPO.")

    engine = args.engine
    if engine is None and os.name == "nt":
        staged = repo / "build" / "native-rebuild-latest" / "stage" / "openclonk.exe"
        if not (repo / "build" / "openclonk.exe").is_file() and staged.is_file():
            engine = staged

    output = args.out.resolve()
    output.mkdir(parents=True, exist_ok=True)
    left_name = CAPTURE_NAMES.get(args.left, f"variant-{args.left}")
    right_name = CAPTURE_NAMES.get(args.right, f"variant-{args.right}")
    suffix = "-all-buildings" if args.show_extra_buildings else ""
    target = output / f"{left_name}-vs-{right_name}{suffix}.png"

    with tempfile.TemporaryDirectory(prefix="oc-building-graphics-") as scratch:
        run = Path(scratch)
        command = [
            sys.executable, str(runner), "--mode", "gui", "--size", "1152x768",
            "--seed", "42", "--unthrottled", "--frames", "25",
            "--capture-mode", "world", "--capture-at", "20", "--out", scratch,
            "--scenpar", f"LeftTextures={args.left}", "--scenpar", f"RightTextures={args.right}",
            "--scenpar", f"ShowExtraBuildings={int(args.show_extra_buildings)}",
        ]
        if engine:
            command += ["--engine", str(engine.resolve())]
        subprocess.run([*command, str(SCENARIO)], check=True)
        log = (run / "userdata" / "OpenClonk.log").read_text(errors="replace")
        if f"Building graphics: left {args.left}, right {args.right}," not in log:
            raise RuntimeError(f"OpenClonk did not select the requested textures.\n{log[-4000:]}")
        (capture,) = (run / "captures").glob("*.png")
        expected_pairs = 25 if args.show_extra_buildings else 18
        if f", {expected_pairs} pairs," not in log:
            raise RuntimeError(f"OpenClonk did not render the requested rows.\n{log[-4000:]}")
        shutil.copyfile(capture, target)
        print(target, flush=True)


if __name__ == "__main__":
    main()
