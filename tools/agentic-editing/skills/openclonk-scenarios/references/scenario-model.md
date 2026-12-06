# Scenario model and source map

All paths in this reference are relative to the checkout root. The canonical local documentation is XML under `docs/sdk`; it is readable without building the documentation website. Use `rg` to find the relevant function or field instead of guessing C4Script APIs.

## Containers and inheritance

An `.ocs` may be an unpacked directory or a compressed C4Group archive. Edit directories; pack a copy for distribution. `.ocf` directories organize scenarios and can provide definitions, scripts, local media, and localized strings. `.ocd` groups are object definitions, `.ocg` groups hold system resources, and `.ocp` groups are persistent players. These are game containers, not ZIP files.

Inspect parent `.ocf` groups before relocating a scenario. In particular, `Tutorials.ocf/Tutorial01.ocs` depends on the tutorial library supplied by its parent. `planet/Objects.ocd` provides standard definitions. A definition's `DefCore.txt` contains its `id=...`; directory names are not always the script ID.

Sources: `docs/sdk/files.xml`, `docs/sdk/scenario/index.xml`, `docs/sdk/folder/index.xml`, `src/c4group/C4Components.h`.

## Settings

`Scenario.txt` uses sections such as `[Head]`, `[Definitions]`, `[Game]`, `[Player1]` through `[Player4]`, `[Landscape]`, and `[Weather]`. Copy settings appropriate to the target scenario; consult `docs/sdk/scenario/scenario.xml` and `src/landscape/C4Scenario.cpp` for accepted fields and defaults.

- `Definition1=Objects.ocd` in `[Definitions]` loads the standard definitions. Additional `DefinitionN` entries add groups. Scenario-local `.ocd` groups may extend them.
- `Crew=Clonk=1` in a player-start section declares starting crew. Use `InitializePlayer(int plr)` for per-player position, equipment, view range, wealth, and other runtime setup. Verify `GetCrew(plr, 0)` exists before using it.
- `NoInitialize=true` suppresses a collection of automatic environment/startup placements. It does **not** disable `Script.c::Initialize`, `InitializePlayer`, or `Objects.c::InitializeObjects`. Inspect existing rule/goal objects before adding duplicates. Player crew remains a separate concern.
- Randomized scalar values commonly use `standard,variation,min,max`, e.g. `MapWidth=100,0,64,250`; these are not arrays of separate map sizes. See `C4SVal::Evaluate` in `src/landscape/C4Scenario.cpp`.
- `ParameterDefs.txt` declares IDs exposed as `SCENPAR_<ID>` constants, usable in map and game scripts. Supply a value with `--scenpar=Difficulty=2`; include allowed options and defaults. Example: `planet/Worlds.ocf/AcidRift.ocs`.
- Do not promise that `[Head] RandomSeed` fixes an ordinary local game's randomness. This checkout restores it in `C4Game::InitControl` for network games/replays. Prefer explicit fixed geometry or supported algorithm `Seed` properties for reproducible generation; verify replay/seed behavior if it matters.

## Terrain and units

Both world and map coordinates use top-left origin, x right, y down. `Map.c` works in low-resolution map pixels. Objects, `SetPosition`, spawn points, and runtime landscape drawing use final landscape pixels:

`landscape_x = map_x * MapZoom`, `landscape_y = map_y * MapZoom`.

A 120×80 map at zoom 4 creates a 480×320 landscape. `Map.c::Resize()` can override the size implied by `Scenario.txt`. Terrain chunk shapes can roughen boundaries when expanding a map; `FlatChunkShapes=1` is useful when authored geometry should remain flat. UI Retina scaling is independent of these world units.

Choose one base representation deliberately:

- **Map script:** `#include Library_Map`; `func InitializeMap(proplist map)`; `Resize(w,h)`; `Draw("Sky")`; `Draw("Earth-earth", nil, [x,y,w,h])`; return `true` to use the generated map. Shapes can use `MAPALGO_Rect`, `MAPALGO_Polygon`, boolean operators, and turbulence. Material names are strings; verify texture combinations in `planet/Material.ocg/TexMap.txt` and local material overrides.
- **Indexed bitmap:** preserve the 8-bit indices mapped by `TexMap.txt`; visual RGB palette colors alone do not define material. Old `Map.bmp` uses the high bit for underground/background semantics. `MapFg.bmp` plus optional `MapBg.bmp` separates foreground/background and supports the fuller index range. Do not export a decorative FigJam PNG and rename it `.bmp`.
- **Landscape.txt:** a separate declarative map DSL; use `docs/sdk/scenario/MapCreatorS2.xml` and a nearby example.
- **Exact landscape:** `ExactLandscape` and engine-saved landscape data are a different path. Do not add it to a map-script scenario just to preserve geometry.

The paths can compose: the engine first reads `Map.bmp`, otherwise `MapFg.bmp` (+ background), otherwise `Landscape.txt`; then the map script can modify or replace that base. If no map is available, the default generator may run. `ExactLandscape` bypasses normal map generation. Inspect `C4Landscape::Init` in `src/landscape/C4Landscape.cpp` before changing competing map sources. A false-returning map script can fall back, so a plausible-looking landscape alone does not prove your generator ran.

For a visible, traversable cave in this checkout, use `Tunnel-tunnel` in both foreground and background (default index 10), not foreground Sky/index 0 with only a tunnel background. Tunnel has default density zero, so it is traversable while rendering the cave texture. `C4Landscape::TexOZoom`/`ChunkOZoom` expand only foreground texture entries; a zero foreground does not materialize its background chunk. The authored `Tutorial01.ocs/MapFg.bmp` and `MapBg.bmp` use `(10,10)` for cave interiors. Validate with `GetMaterial == Material("Tunnel")`, `GetBackMaterial == Material("Tunnel")`, and `!GBackSolid` at an interior coordinate. Ordinary sky remains `(0,0)`. See `src/landscape/C4Landscape.cpp` and `planet/Material.ocg/Tunnel.ocm`.

Map scripting sources: `docs/sdk/script/MapScript.xml`, `src/landscape/C4MapScript.cpp`, `planet/Objects.ocd/Libraries.ocd/Map.ocd/Script.c`.

## Objects and initialization

`Objects.c` runs as a scenario objects script, exposed as `ScenarioObjects`; its `InitializeObjects()` is called by the engine on fresh scenario initialization when saved runtime game data does not replace it. `Script.c` uses the `Scenario` context. It is C4Script, not C++, JavaScript, or TypeScript.

For a fresh scenario, relevant order is: definitions/scripts loaded and linked → map generated and expanded → `InitializeObjects()` → automatic environment initialization if enabled → scenario `Initialize()` → player initialization callbacks as players join. Saved games can bypass fresh initialization. See `src/game/C4Game.cpp::InitGame`, `InitGameFinal`, and `JoinPlayer`.

- `CreateObject(ID, x, y, owner)` places an object's origin. `CreateObjectAbove(ID, x, y, owner)` uses bottom-center placement, useful for objects sitting on terrain. These are absolute positions in scenario context; calls in an object context may be relative to that object. Read `docs/sdk/script/fn/CreateObject*.xml`.
- Create parent objects before calling `CreateContents(ID)` or connecting dependent objects. Keep references in named variables for doors, switches, containers, paths, and goal configuration.
- Rules and goals are usually objects too, e.g. `Rule_Gravestones`, `Goal_Melee`. A mission is not finished merely by placing scenery; define its win/loss conditions and test them.
- For callbacks, use `docs/sdk/scenario/script.xml`; for new definition behavior, inspect `docs/sdk/definition` and nearby `.ocd/Script.c`. Scenario `System.ocg` scripts can define global helpers or `#appendto ExistingID` behavior.
- The native editor's Save Scenario operation can regenerate `Objects.c` and landscape components. Inspect the resulting diff; preserve intentional procedural generation and avoid silently replacing it with a saved runtime snapshot.

## Useful examples

| Need | Inspect |
| --- | --- |
| Bare settings, no mission logic | `planet/Tests.ocf/Minimal.ocs` (not a playable template) |
| Foreground/background bitmap + procedural modification | `planet/Arena.ocf/MeltingCastle.ocs` |
| Parameterized map script and resources | `planet/Worlds.ocf/AcidRift.ocs` |
| Authored mission objects and gameplay | `planet/Missions.ocf/MineRescue.ocs` |
| Player spawn and tutorial sequence | `planet/Tutorials.ocf/Tutorial01.ocs/Script.c` plus parent definitions |
| In-engine behavioral tests | `planet/Tests.ocf/LiquidContainer.ocs` |
