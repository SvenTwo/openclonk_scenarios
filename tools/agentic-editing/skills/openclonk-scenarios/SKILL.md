---
name: openclonk-scenarios
description: Create, edit, launch, and test OpenClonk .ocs scenarios in this checkout, including C4Script, terrain maps, object placement, player starts, and preparing Figma Design world hierarchies for scenario generation.
---

# OpenClonk scenarios

For native scenario/object authoring, first use the [focused task router](https://github.com/SvenTwo/openclonk/blob/master/tools/scenario-authoring/AGENTS.md).
Read only relevant rules; Figma is optional. The rules cover native maps, materials, scripts, callbacks, objects,
audio and tests. Keep this skill as the compatibility launch/editor entry point rather than duplicating those rules.

Work in the current OpenClonk checkout. Paths below are relative to its root; resolve the root before running commands. Use the checked-in SDK and nearby scenarios as the API reference for this engine version.

## Choose the edit

1. Inspect the target `.ocs`, its parent `.ocf` folders, and any local `System.ocg`, `Material.ocg`, or `.ocd` definitions. Parent folders can supply scripts, definitions, strings, and materials: copying a child scenario elsewhere can remove dependencies.
2. Identify the terrain representation and initialization code before editing. Read [scenario-model.md](references/scenario-model.md) for file roles, load order, coordinates, and examples.
3. Change the smallest relevant scenario files. Keep source scenarios unpacked. A scenario-only change does not need a C++ rebuild. Edit engine code only when the task actually requires an engine fix.
4. Launch the source `.ocs` by absolute path. Use editor mode for placement/debugging and game mode with an explicit `.ocp` for playability. Read [launch-and-test.md](references/launch-and-test.md) for build, data paths, logging, packaging, and test limits.
5. Verify script linking, map creation, intended placements, player spawn, interactions, goals, and clean shutdown as relevant. Report what actually ran; successful linking alone does not prove playability.

## File responsibilities

| File | Use |
| --- | --- |
| `Scenario.txt` | INI-style settings, definitions, player crew, landscape size/zoom, weather |
| `Map.c` | C4Script `InitializeMap` creates/modifies a low-resolution terrain map |
| `Map.bmp` or `MapFg.bmp` / `MapBg.bmp` | Indexed material/texture maps, not arbitrary RGB artwork |
| `Landscape.txt` | Existing declarative procedural-map format; preserve when editing an existing scenario |
| `Objects.c` | `InitializeObjects()` recreates fixed placements and relationships |
| `Script.c` | `Initialize()`, `InitializePlayer(plr)`, mission progression and runtime behavior |
| `System.ocg/*.c`, local `.ocd` | Shared/local functions, definition appends, custom objects |
| `ParameterDefs.txt`, `Teams.txt`, `StringTblUS.txt` | Parameters, multiplayer teams, localized script strings |

Keep fixed object placement in `Objects.c` and mission logic in `Script.c` when that separation fits the existing scenario. Do not place the same objects in both initializers. Do not manually call `InitializeObjects()` again unless duplication is intentional.

## Create a scenario

For a small independent sandbox, copy the tested [starter.ocs](assets/starter.ocs) directory to the requested location (for example `planet/Experimental.ocf/MyWorld.ocs`) and change its title, geometry, placements, and player start. It contains a 120×80 map at `MapZoom=4`, a chest, one Clonk, and initialization assertions. When changing map dimensions/zoom, update the corresponding 480×320 assertion in `Script.c`. It has no victory condition; add an appropriate existing goal definition or explicit mission logic for a complete mission.

For a mission, arena, tutorial, or parameterized generator, use a matching existing scenario as the starting point instead of forcing the sandbox structure. The reference lists useful examples.

## Natural landscape quality

Unless the user asks for a flat/empty/sparse area, generate uneven natural outlines, multiple appropriate
material textures, sizeable irregular veins, and suitable scattered objects. Material deposits and
buried Rock/Loam/Firestone objects are separate layers. Keep features in their host material and resolve
surface placements against the actual map. Preserve authored/pinned content. Read the
[reference study](../../design/terrain-reference-study.md) and [default guidance](../../prompts/natural-region.md)
for actual OpenClonk examples and explicit opt-outs. Keep native material chunk shapes enabled;
`FlatChunkShapes=1` disables the rough/smooth/custom borders during map enlargement. Standard
TexMap indices alone cannot restore those shapes when that flag is set.

## Habitat-driven objects

Consult the [environment catalogue](../../design/environment-catalogue.md) before choosing vegetation,
buildings or scenery. It inventories source definitions, habitat suggestions, attachment/substrate needs,
optional Decoration.ocd objects, and helpers that should not be placed independently. Use the
[ecosystem recipe](../../design/ecology.md) for biome defaults and exact `Include:` / `Exclude:`
intent-text directives. Check exported-type coverage separately from runtime object survival.
The [Living Atlas example](../../examples/biome-atlas.world.json) is a high-level source, not a hand-written object dump.

## Launch

The helper executes the actual engine with quoted absolute paths and explicit mode. It prints the command; `--dry-run` validates paths without opening the app. `--log` captures engine output and prints its exit code when it closes. It does not create player profiles or stop other running games.

```sh
python3 .agents/skills/openclonk-scenarios/scripts/launch.py \
  planet/Experimental.ocf/MyWorld.ocs --mode editor --log build/my-world-editor.log

python3 .agents/skills/openclonk-scenarios/scripts/launch.py \
  planet/Experimental.ocf/MyWorld.ocs --mode play \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp" \
  --log build/my-world-play.log
```

Discover an existing player or create/select one through the game's player menu; the filename above is this workspace's existing example, not a required universal filename. Player profiles contain persistent progress; use copies and an isolated `--config` for repeatable tests.

## Figma Design world authoring

For hierarchical regions, detailing, incremental edits, and deterministic export, start at
[the agentic-editing entry point](../../AGENTS.md) and read the relevant linked design documents.
The [CLI README](../../README.md) documents implemented Figma snapshot synchronization, region
detailing, indexed-map export, and graphical smoke tests. The design documents also describe
future extensions; consult the implemented contract before claiming support. This skill supplies
the engine authoring/launch workflow beneath the editor.

Use the applicable Figma skills/tools when a file is supplied. Keep world coordinates, map zoom,
material indices, object anchors, authored overrides, and generated ownership explicit. Do not
export unresolved region descriptions as if they were fully specified geometry.

The earlier [FigJam mapping notes](references/figjam-mapping.md) remain useful for coordinate and
engine-output background; the Figma Design architecture supersedes their authoring proposal.
