"""Update existing tonky.cc packs without rebuilding the live client or changing its picker."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile
from urllib.request import Request, urlopen

HERE = Path(__file__).resolve().parent
MAPS = HERE.parents[1]
ENGINE = MAPS.parent / "openclonk"
sys.path.insert(0, str(ENGINE / "tools/web"))
import deploy_tonky as deploy
import pack_assets as packs

BUILD = Path(os.environ["LOCALAPPDATA"]) / "OpenClonkBuild"
TOOL = BUILD / "web-native-tools/c4group.exe"
CACHE = BUILD / "tonky-pack-cache.json"
SKY = Path.home() / ".codex/worktrees/planet/openclonk/planet"
PLANET = ENGINE / "planet"
EXPERIMENTAL = "Experimental.ocf"


def fetch(path):
    request = Request(deploy.SITE + path, headers={"Cache-Control": "no-cache"})
    with urlopen(request, timeout=30) as response:
        return response.read()


def live_id():
    return re.search(rb'data-openclonk-release="([0-9a-f]{64})"', fetch("index.html"))[1].decode()


def sources(group, scenarios):
    # The web picker combines the stock Experimental folder with sibling scenarios.
    # Planet uses the same sky worktree as the desktop shortcut when available.
    if group == "SpaceExplorers.ocf":
        return {"": MAPS / group}
    if group != EXPERIMENTAL:
        return {"": PLANET / group}
    roots = {"": PLANET / group}
    for name in scenarios:
        if (PLANET / group / name).is_dir():
            continue
        if name == "Planet.ocs":
            base = SKY if (SKY / "Tests.ocf/Planet.ocs").is_dir() else PLANET
            roots[name] = base / "Tests.ocf" / name
        else:
            roots[name] = MAPS / name
    return roots


def fingerprint(roots):
    # scandir provides size and write time without opening every file on Windows.
    digest = hashlib.sha256()
    def visit(path):
        for item in sorted(os.scandir(path), key=lambda entry: entry.name):
            if item.is_symlink():
                raise ValueError(f"Unexpected link in pack: {item.path}")
            stat = item.stat()
            digest.update(f"{item.path}\0{stat.st_size}:{stat.st_mtime_ns}\n".encode())
            if item.is_dir():
                visit(item.path)
    for root in roots.values():
        visit(root)
        if root.name == "SpaceExplorers.ocf":
            digest.update((HERE / "WebPlayer.c").read_bytes())
    return digest.hexdigest()


def web_source(source):
    # The planet web build uses LF. Reuse its bytes only when the main checkout
    # has exactly the same files and content, allowing Windows text endings.
    web = SKY / source.name
    if not web.is_dir():
        return source
    def files(root):
        return {p.relative_to(root) for p in root.rglob("*") if p.is_file()}
    paths = files(source)
    if paths != files(web):
        return source
    for path in paths:
        a, b = (source / path).read_bytes(), (web / path).read_bytes()
        if a == b:
            continue
        if path.suffix.lower() not in {".c", ".txt", ".material", ".ocm", ".glsl"}:
            return source
        if a.replace(b"\r\n", b"\n") != b.replace(b"\r\n", b"\n"):
            return source
    return web


def pack(group, roots, scenarios, work):
    source = web_source(roots[""])
    if group == "SpaceExplorers.ocf":
        # Remove this bridge when tonky.cc upgrades past the player API change.
        source = shutil.copytree(source, work / group)
        for mission in source.glob("*.ocs"):
            system = mission / "System.ocg"
            system.mkdir(exist_ok=True)
            shutil.copyfile(HERE / "WebPlayer.c", system / "WebPlayer.c")
    if group == EXPERIMENTAL:
        stock = source
        source = work / group
        shutil.copytree(stock, source, ignore=shutil.ignore_patterns("StyleTestbed.ocs"))
        for name, path in roots.items():
            if name:
                shutil.copytree(path, source / name)
    required = tuple(packs.GROUPS.get(group, ())) + tuple(
        name + "/Scenario.txt" for name in scenarios)
    return packs.pack_group(TOOL, source, work / "delta" / group, work, required)


def publish(work, previous, before, manifest, changed, identity):
    build = manifest["buildId"]
    data = (json.dumps(manifest, indent=2) + "\n").encode()
    (work / "asset-manifest.json").write_bytes(data)
    archive = work / "delta.tar"
    with tarfile.open(archive, "w") as tar:
        tar.add(work / "asset-manifest.json", "asset-manifest.json")
        tar.add(work / "delta", f"assets/{build}")
    print(f"Uploading {archive.stat().st_size:,} bytes: {', '.join(changed)}", flush=True)
    options = deploy.ssh_options(identity)
    host = deploy.SSH_HOST
    script = (HERE / "publish_packs.sh").read_bytes().replace(b"\r\n", b"\n")
    with deploy.remote_upload(host, options) as (ssh, upload):
        remote = upload + "/release.tgz"
        subprocess.run(["scp", *options, str(archive), host + ":" + remote], check=True)
        command = ["sudo", "-n", "bash", "-s", "--", deploy.WEB_ROOT, previous, remote,
                   deploy.digest_file(archive), before, build]
        result = subprocess.run([*ssh, shlex.join(command)], input=script,
                                stdout=subprocess.PIPE, check=True)
        release = result.stdout.decode().strip()
        if not deploy.HEX_DIGEST.fullmatch(release):
            raise ValueError("Invalid staged release ID")
        base = f"releases/{release}/"
        if fetch(base + "asset-manifest.json") != data:
            raise ValueError("Staged manifest mismatch")
        for name, digest in changed.items():
            if hashlib.sha256(fetch(base + f"assets/{build}/{name}")).hexdigest() != digest:
                raise ValueError(f"Staged pack mismatch: {name}")
        subprocess.run([*ssh, shlex.join(command + [release])], input=script, check=True)
    if live_id() != release:
        raise ValueError("Could not verify the active release")
    print("Published", release)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--identity", type=Path)
    parser.add_argument("--check", action="store_true", help="compare only")
    parser.add_argument("--force", action="store_true", help="ignore local fingerprint cache")
    parser.add_argument("groups", nargs="*", help="optional pack names, e.g. Objects.ocd System.ocg")
    args = parser.parse_args()
    os.environ["PATH"] = str(BUILD / "msys64/ucrt64/bin") + os.pathsep + os.environ["PATH"]
    previous = live_id()
    base = f"releases/{previous}/"
    manifest = json.loads(fetch(base + "asset-manifest.json"))
    catalog = json.loads(fetch(base + "scenario-catalog.json"))
    entries = {e["path"]: e for e in manifest["entries"]}
    if manifest != packs.build_manifest(list(entries.values())):
        raise ValueError("Unexpected live manifest")
    available = {g for g in entries if re.fullmatch(r"[A-Za-z0-9_-]+\.ocf", g)}
    available.update({"System.ocg", "Objects.ocd", "Decoration.ocd"})
    selected = set(args.groups) or available
    if not selected <= available & entries.keys():
        parser.error("Expected live packs: " + ", ".join(sorted(available)))
    print("Comparing with", previous, flush=True)
    cache = json.loads(CACHE.read_bytes()) if CACHE.exists() else {}
    changed = {}
    with tempfile.TemporaryDirectory() as directory:
        work = Path(directory)
        (work / "delta").mkdir()
        for group in sorted(selected):
            names = sorted({e["path"].split("/")[1] for f in catalog for e in f["entries"]
                            if re.fullmatch(re.escape(group) + r"/[A-Za-z0-9_-]+\.ocs", e["path"])})
            roots = sources(group, names)
            stamp = fingerprint(roots)
            entry = entries[group]
            if not args.force and cache.get(group) == [stamp, entry["sha256"]]:
                continue
            print("Packing", group, flush=True)
            size, digest = pack(group, roots, names, work)
            if stamp != fingerprint(roots):
                raise ValueError(f"{group} changed while packing. Please retry.")
            cache[group] = [stamp, digest]
            if digest == entry["sha256"]:
                (work / "delta" / group).unlink()
            else:
                entry.update(size=size, sha256=digest)
                changed[group] = digest
        # This cache maps sources to pack hashes, never to assumed deployment state.
        with tempfile.NamedTemporaryFile(dir=BUILD, delete=False) as temp:
            temp.write(json.dumps(cache).encode())
        os.replace(temp.name, CACHE)
        if not changed:
            print("Already up to date. Nothing uploaded.")
        elif args.check:
            print("Would upload:", ", ".join(changed))
        else:
            publish(work, previous, manifest["buildId"], packs.build_manifest(list(entries.values())),
                    changed, args.identity)


if __name__ == "__main__":
    main()
