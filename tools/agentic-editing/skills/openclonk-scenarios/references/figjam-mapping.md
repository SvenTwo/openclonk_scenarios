# Earlier FigJam → scenario design contract

Historical proposal: the [Figma Design architecture](../../../design/overview.md) now supersedes
the authoring model below. Coordinate and engine-output notes remain useful background.

This is a proposed authoring convention for a future converter. The engine does not read FigJam files, board coordinates, or this metadata directly. This skill currently edits local scenarios; it does not implement a Figma plugin, board importer, watcher, or bidirectional sync.

## Read the board semantically

Use the connected Figma tools and their applicable skills to inspect a supplied file. Read only the material needed for the requested scenario. Do not infer a concrete material or object solely from a color or icon; establish labels/metadata or confirm an ambiguous mapping. An unlabeled rectangle could mean solid terrain, a room, a trigger, or decoration.

Identify one explicit world frame or bounds region and a legend. Separate terrain polygons, placed objects, spawn anchors, triggers, and gameplay notes. Connections on a board can describe dependencies, transitions, wiring, or simply annotations; resolve which interpretation is intended before generating code.

## Coordinate contract

Store the world bounds `(x0,y0,width,height)` in board units, a scale `s` in landscape pixels per board unit, and integer `MapZoom=z`. FigJam/world axes both use x right and y down; no y flip is needed. Resolve nested transforms into world-frame coordinates before converting.

- Landscape coordinates: `X = round((boardX - x0) * s)`, `Y = round((boardY - y0) * s)`.
- Map coordinates: `mapX ≈ X / z`, `mapY ≈ Y / z`, with a declared rounding policy. Rasterize polygon coverage consistently; define whether sub-map-pixel features are rejected or enlarged.
- Map dimensions: derive integer map width/height from the intended landscape dimensions and zoom, and record the resulting actual landscape bounds. Do not silently change the world extent to fit an unrelated `Resize()` call.
- For a solid rectangle, scale its edges before rasterization; a thin platform that rounds to zero pixels must be handled explicitly.
- Object positions are landscape pixels, not map pixels. Resolve anchor semantics: center/origin for `CreateObject`, bottom-center for `CreateObjectAbove`. A node's top-left corner is not automatically an object's origin.

Example: a world-frame-relative point `(100,50)` at `s=2` is landscape `(200,100)`; at zoom 4 it corresponds to map `(50,25)`. Use the landscape coordinates for a spawn/object and map coordinates for terrain geometry.

## Output responsibilities

| Board semantics | Generated component |
| --- | --- |
| World size, player count, chosen zoom, resource groups | `Scenario.txt` |
| Material regions and boolean cuts | `Map.c` shape algorithms, or deliberately indexed foreground/background bitmaps |
| Object instances, containers, links | `Objects.c` with stable variables and configuration calls |
| Player spawns and starting equipment | `Script.c::InitializePlayer` |
| Trigger areas, goals, sequences, timed events | Scenario functions/effects and existing goal/rule definitions |
| Difficulty or world-size choices | `ParameterDefs.txt` + `SCENPAR_...` references |
| Descriptions and dialogue | `Title.txt`, `DescUS.txt`, `StringTblUS.txt` and other requested languages |
| Source node IDs, conversions, unresolved notes | Separate exporter metadata, not invented engine fields |

For new authored geometry, `Map.c` is often the easiest reviewable representation: named regions, explicit material strings, boolean combinations, and deterministic geometry. Preserve an existing bitmap or Landscape.txt workflow when it is already the source of truth.

Validate materials against `TexMap.txt` and definitions against `DefCore.txt id`. Prefer existing definitions for doors, goals, items, vegetation, and mechanisms. Turn descriptive intent into concrete supported API calls; if an interaction needs custom logic, put it in `Script.c`/local definitions rather than assuming a connector creates engine behavior.

## Repeatable regeneration

For an eventual exporter, keep an intermediate world description with source node IDs, resolved geometry/transforms, explicit material/definition IDs, anchors, foreground/background designation, and gameplay parameters. Record its source revision and units. Stable output ordering, variable naming, and region IDs make diffs reviewable.

Define which files/regions are generated and where hand-authored mission logic lives before overwriting an existing scenario. Keep source metadata separate from engine files (for example a sibling `MyWorld.world.json`, if that format is chosen). This filename/schema is a suggestion, not an implemented engine or skill format. Savegame object numbers are runtime IDs, not stable FigJam identifiers.

Validate each conversion in the engine using `launch-and-test.md`: source provenance and geometric correctness are separate from script linking, player playability, and goal behavior. If no board has been supplied, create the local scenario workflow first rather than inventing board contents.
