# Build, launch, test, and package

Run shell examples from the checkout root. Use absolute scenario/player paths: the Cocoa app changes its working directory to the directory containing the `.app`.

## Engine and data

The macOS build instructions are in the root `README`:

```sh
brew install cmake freetype libpng jpeg-turbo libepoxy libogg libvorbis freealut sdl2
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --parallel 10
```

The native app is `build/openclonk.app`; its executable is `build/openclonk.app/Contents/MacOS/openclonk`. This checkout has fixes for current macOS/Apple Silicon: gzip archive creation, bundled SDL3 for sdl2-compat, final signing after packing resources, Retina viewport/input scaling, game mouse routing, Escape, and deferred shutdown cleanup. Do not discard these workspace changes during scenario work.

Scenario text/map changes do not require an engine rebuild. The app loads a source scenario passed by absolute path while using base game data from `build/openclonk.app/Contents/Resources`. Editing a source `.ocs` does **not** edit the copy packed in the bundle. Conversely, running the packed bundled scenario does not test an edited source `.ocs`.

`--data=/absolute/path/to/planet` adds a search path for live resources/definitions; it is not a replacement for the app's system resource path. Existing installation paths have priority. If changes to shared `.ocd`/`.ocg` files appear stale, inspect `src/config/C4Reloc.cpp` and the logged paths; explicitly refresh the bundled resource or use a development bundle with source links. Do not assume an incremental CMake build reruns post-build packing after only content edits. `tools/osx_pack_gamedata.sh` is the bundling helper; if modifying an installed bundle, re-sign it after its contents are final.

On Linux, the launcher expects `build/openclonk`; use the platform's build instructions and check its data paths. The verified runtime in this workspace is the native Mac app.

## Editor versus playable game

```sh
# Editor: omit a player for terrain/object inspection, or pass one to exercise player initialization.
python3 .agents/skills/openclonk-scenarios/scripts/launch.py \
  planet/Experimental.ocf/MyWorld.ocs --mode editor --log build/world-editor.log

# Game mode: --fullscreen means player mode, not just a window-size preference.
python3 .agents/skills/openclonk-scenarios/scripts/launch.py \
  planet/Experimental.ocf/MyWorld.ocs --mode play \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp" \
  --log build/world-play.log
```

For a scenario that declares Difficulty, add `--parameter Difficulty=2`. The starter declares no parameters. Only use `--parameter` for a parameter declared by the scenario or its inherited definitions. The helper translates it to `--scenpar=KEY=VALUE`. `--dry-run` prints the validated command without running it. `--repo` supports running a copied helper outside the checkout.

A bare `.ocs` argument normally selects editor mode; always pass the intended mode explicitly. With no player joined, `InitializePlayer` and player-dependent logic are untested. A visible viewport alone does not prove the game is playable.

Use the player's menu to create/select profiles. `.ocp` may be an archive or a directory. Never overwrite an existing profile to make a test pass. This workspace already has `~/Library/Application Support/OpenClonk/Player.ocp`, but discover rather than assume that filename elsewhere. Default controls are A/D movement, W jump, S down, plus mouse. The first tutorial deliberately disables movement until its opening guide messages have advanced.

## Isolated testing

Use a copied player and a separate config so tests don't alter personal progress or preferences:

```sh
check_dir="$(mktemp -d "$PWD/build/scenario-check.XXXXXX")"
mkdir -p "$check_dir/userdata"
cp -R "$HOME/Library/Application Support/OpenClonk/Player.ocp" "$check_dir/TestPlayer.ocp"
cat > "$check_dir/engine.config" <<CONFIG
[General]
UserDataPath="$check_dir/userdata"
LanguageEx="US"
[Graphics]
Windowed=1
CONFIG
python3 .agents/skills/openclonk-scenarios/scripts/launch.py \
  planet/Experimental.ocf/MyWorld.ocs --mode editor \
  --player "$check_dir/TestPlayer.ocp" --config "$check_dir/engine.config" \
  --log "$check_dir/engine.log"
```

This is an interactive launch and waits until the app closes. Use `--mode play` for a gameplay pass. Prefer a separate test directory for each run. Close the test app normally; avoid terminating another user game just to run a scenario test.

### What to check

1. **Structure:** `Scenario.txt` exists, referenced definitions and material/texture combinations exist, source dependencies are available, and generated IDs/coordinates are valid. C4Script is case-sensitive. Search function docs under `docs/sdk/script/fn/`.
2. **Load:** inspect captured output for the intended `Scenario:` path, script linking counts, runtime `ERROR:`/script errors, map creation, `Game started.`, and `Player join:` when applicable. A nonzero error count or fallback map can be hidden by a game that still starts.
3. **Assertions:** add targeted `FatalError(...)` invariants or explicit completion markers for generated dimensions, required objects, spawn safety, and goal dependencies. Do not treat every log line containing the word "error" as a failure: the good link summary says `0 errors`. The starter checks its dimensions and chest/crew existence, not collision safety or chest interaction; expect `SCENARIO_WORLD_READY` and `SCENARIO_PLAYER_READY`.
4. **Behavior:** inspect terrain and background, camera, collision, reachable spawns/exits/resources, mouse alignment, keyboard/mouse actions, triggers, and goal completion/loss. In the starter, explicitly open the chest and retrieve its shovel; the crew already carries another shovel, so possession alone does not prove the interaction works. Try relevant player counts and parameter values; use deterministic geometry or explicit supported map-algorithm seeds when comparing generated worlds.
5. **Shutdown:** quit via normal UI and inspect the process exit code and final `Game cleared.` / `Engine shut down.` messages. On macOS, compare new reports under `~/Library/Logs/DiagnosticReports/openclonk*.ips` if shutdown fails. Do not mistake a forced termination for clean shutdown.

Default Mac engine log: `~/Library/Application Support/OpenClonk/OpenClonk.log`; an isolated `UserDataPath` moves it into the test directory. Captured stdout/stderr gives each run its own evidence. The configuration normally lives at `~/Library/Preferences/org.openclonk.openclonk.config`.

### Tool limits

- `build/c4script -e 'func Main() { Log("%d", 6 * 7); }'` runs standalone C4Script. It does not load game definitions, the map host, or the full game API. It is useful for isolated language logic; it is not a whole-scenario validator. Inspect its output as well as exit status.
- `planet/Tests.ocf` contains in-engine behavioral tests. For example, `LiquidContainer.ocs` starts its test controller in `InitializePlayer` and logs per-test/final outcomes. Do not assume every scenario in the folder is automatic, bounded, or player-free.
- `tests/` contains C++/AUL engine tests. GTest/GMock are optional build dependencies; they are not required to validate an ordinary scenario content edit.
- **Current Mac server limitation:** this checkout's `openclonk-server` links the Cocoa app delegate into its platform sources and enters AppKit rather than starting a functional headless game in the tested configuration. A direct terminal smoke test stalled before scenario logs. Do not claim a passing headless test on this build. Use the GUI/editor tests above. For a functioning server build elsewhere, pass base data explicitly, keep stdin open, bound execution, and require scenario-specific success markers; EOF may exit a console engine before initialization finishes.

Sources: `docs/sdk/cmdline.xml`, `src/game/C4Application.cpp`, `src/script/C4ScriptStandalone.cpp`, `src/platform/C4StdInProc.cpp`, and the platform source lists in `CMakeLists.txt`.

## Packaging

Use `c4group` to pack **to a different destination**, preserving the source directory:

```sh
mkdir -p build/scenario-export
build/c4group "$PWD/planet/Experimental.ocf/MyWorld.ocs" \
  -t "$PWD/build/scenario-export/MyWorld.ocs"
build/c4group "$PWD/build/scenario-export/MyWorld.ocs" -l
```

Check that the archive is nonempty and contains its expected files; this tool can report packing failures without a trustworthy failure exit code. The archive should list at least `Scenario.txt` and the components you authored. For a round-trip check, copy the archive into a fresh temporary directory, run `c4group COPY.ocs -x` there, then compare its unpacked contents with the source. `-p`, `-u`, and `-x` can modify the supplied group in place; use a copy.

Launch the exported archive too when distribution is in scope. A packed child scenario still needs its parent `.ocf` dependencies unless they have deliberately been included or replaced.

## Agentic editor smoke capture

The implemented `ocworld smoke` command runs a generated scenario in graphical game mode with
an isolated copied player/config, captures the full landscape, verifies initialization markers and
PNG integrity, then exits normally. See [the CLI README](../../../README.md) for commands and limits.
The opt-in engine flag is `--world-smoke=/absolute/path/landscape.png`; it captures at 1x landscape
resolution after 60 simulation frames and quits five frames later. Ordinary launches are unaffected.
This does not fix the separate headless Mac server limitation above.
