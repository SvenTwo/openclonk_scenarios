#!/usr/bin/env python3
"""Launch an unpacked or packed OpenClonk scenario with explicit mode and paths."""
import argparse
from pathlib import Path
import shlex
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scenario", type=Path, help=".ocs directory or archive")
    parser.add_argument("--repo", type=Path, help="checkout root; otherwise discover from this script")
    parser.add_argument("--mode", choices=("editor", "play"), default="editor")
    parser.add_argument("--player", type=Path, action="append", default=[], help=".ocp profile; repeat for more players")
    parser.add_argument("--config", type=Path, help="isolated engine config; engine may create/update it")
    parser.add_argument("--log", type=Path, help="capture stdout/stderr; also prints the engine exit code")
    parser.add_argument("--data", type=Path, help="additional data directory, e.g. planet/ to use live definitions")
    parser.add_argument("--parameter", action="append", default=[], metavar="KEY=VALUE", help="scenario parameter")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    repo = args.repo.expanduser().resolve() if args.repo else next(
        (p for p in Path(__file__).resolve().parents if (p / "CMakeLists.txt").is_file() and (p / "planet").is_dir()), None)
    if repo is None:
        parser.error("Cannot locate checkout; supply --repo")
    scenario = args.scenario.expanduser().resolve()
    if not scenario.exists() or scenario.suffix.lower() != ".ocs":
        parser.error("Scenario must be an existing .ocs directory or archive")
    if scenario.is_dir() and not (scenario / "Scenario.txt").is_file():
        parser.error("Unpacked scenario is missing Scenario.txt")
    if args.mode == "play" and not args.player:
        parser.error("Play mode requires --player PATH.ocp; create/select a profile in the game first")
    engine = repo / "build/openclonk.app/Contents/MacOS/openclonk" if sys.platform == "darwin" else repo / "build/openclonk"
    if not engine.is_file():
        parser.error(f"Engine missing: {engine}; build the project first")
    command = [str(engine), "--editor" if args.mode == "editor" else "--fullscreen", "--nonetwork"]
    for player in args.player:
        player = player.expanduser().resolve()
        if not player.exists() or player.suffix.lower() != ".ocp":
            parser.error(f"Player profile missing or not .ocp: {player}")
    if args.config:
        command.append("--config=" + str(args.config.expanduser().resolve()))
    if args.data:
        data = args.data.expanduser().resolve()
        if not data.is_dir():
            parser.error(f"Data directory missing: {data}")
        command.append("--data=" + str(data))
    for parameter in args.parameter:
        key, separator, value = parameter.partition("=")
        if not separator or not key or not value:
            parser.error("Parameters must have the form KEY=VALUE")
        command.append("--scenpar=" + parameter)
    command.append(str(scenario))
    command.extend(str(p.expanduser().resolve()) for p in args.player)
    print(shlex.join(command), flush=True)
    if args.dry_run:
        return 0
    if args.log:
        path = args.log.expanduser().resolve()
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("w") as output:
            result = subprocess.run(command, cwd=repo, stdout=output, stderr=subprocess.STDOUT)
    else:
        result = subprocess.run(command, cwd=repo)
    print(f"Engine exit code: {result.returncode}", flush=True)
    return result.returncode if result.returncode >= 0 else 128 - result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
