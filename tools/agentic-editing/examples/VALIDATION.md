# Staging Figma and actual-game validation

Performed 2026-11-08 in this checkout on Apple Silicon/macOS, using the staging Figma connector
and the native OpenClonk build. The final editable scenario is:

[OpenClonk — Island World Editor Test](https://staging.figma.com/design/f3XHkj6LFKNvvpzUaGLwDk?node-id=7-2)

Root frame `7:2`. Prior roots are hidden revision/regression backups. This is a **Figma Design** file;
the staging FigJam skill was consulted, but Design is required for the agreed nested editable-vector model.

## Exercised workflow

1. Detailed the conceptual island using seeded beach/mountain/cave/palms/village functions.
2. Materialized editable nested regions, polygons, object markers, and intent labels in the real file.
3. Exported actual Figma node geometry and synchronized it through the CLI.
4. Ran the exported scenario in the actual game, discovering and fixing vector-origin normalization.
5. Corrected cave rendering after verifying engine behavior: foreground/background Tunnel indices,
   rather than zero foreground with Tunnel background.
6. Dragged the chest 32 landscape pixels right in Figma and added a targeted “keep three palms” annotation.
   The object edit preserved the terrain BMPs. Repeated snapshot sync retained three palms.
7. Added an unresolved nested agent region in Figma. Exported its complete hierarchy as an agent job.
   An actual sub-agent authored three irregular Ore-ore seams. Applied its guarded patch through the CLI.
8. Materialized the accepted result back into Figma, then read it again. All exported scenario artifacts
   were byte-identical after the final roundtrip; semantic diff reported no changed/regenerated nodes.
9. Ran the final 1200×640 world in the game with an isolated copied player/config. Confirmed map-material
   samples (Rock, Tunnel, Sand, Ore), cave background/non-solidity, five placed objects (three palms,
   cabin, chest), player initialization, full-landscape PNG capture, and clean exit code 0.
10. Separately compiled and launched an NPC with generated explicit dialogue scripts to verify linking
    and initialization. Interactive conversation/quest completion is not claimed by this smoke run.

The tests caught real problems beyond script linking: Figma path offsets, float32 identity noise,
organizational layer-order changes, annotation replay, and cave foreground/background semantics.

## Evidence

- [Game capture](evidence/island-game.png): actual engine render, one pixel per landscape pixel.
- [Design capture](evidence/island-design.png): editable source hierarchy visualized in Figma.
- [Captured Figma snapshot](../tests/fixtures/staging-island.snapshot.json): input for offline adapter regression.
- Local full logs/results: `build/agentic-test/game-final/engine.log` and `result.json`.
- Local final generated scenario: `build/agentic-test/FinalIsland.ocs`.

The PNG has verified chunk checksums and dimensions. The engine logged zero script warnings/errors,
OCWORLD_OBJECTS_READY, OCWORLD_TERRAIN_VERIFIED, OCWORLD_WORLD_READY, OCWORLD_PLAYER_READY,
OCWORLD_CAPTURE_READY, OCWORLD_SMOKE_COMPLETE, and Engine shut down.

This verifies compilation, geometry/material interpretation, initialization, capture, and shutdown.
It does not establish all routes are traversable, NPC dialogue is interactively completed, arbitrary
library overrides work, or every future architecture capability is implemented. Direct authenticated
REST transport was unit-tested with a mock response; this live staging exercise used the connected bridge.

Automated suite at handoff: **55 tests passed**, including the captured staging snapshot, repeated synchronization, external-runner stdin/stdout protocol, stale patch rejection, manual output protection, PNG integrity, and deterministic exports.

## Richer natural defaults follow-up

The later default-quality pass inspected and captured Gold Rush, Iron Peak and Mine Rescue;
see the [reference study](../design/terrain-reference-study.md) for screenshots and source findings.
The regenerated Figma-derived island has **192 terrain leaves and 126 exported objects**, including
42 Rocks, 38 Loam, 36 Firestones, five Branches, three palms, the chest and cabin. The cabin sits on
a local brick foundation; manually placed chest and accepted agent ore detail are preserved.

![Richer island in the actual game](evidence/island-game-rich.png)

The new [earth example](earth.world.json) produced mixed soil/material layers and **115 objects**:
37 Rocks, 33 Loam, 33 Firestones, eight Grass and four Branch objects.

![Earth defaults in the actual game](evidence/earth-game.png)

Both generated runs passed initialization/material assertions, full-map capture and clean shutdown.
Reference scenarios also loaded without script errors and exited normally. Local evidence is under
`build/terrain-detail/`; final generated island run is `rich-final-smoke`, earth is `earth-smoke-01`.
Independent flat/empty behavior, patch containment, generator upgrades, preserved agent output,
rounded placement, stale placement rejection, tiny caves, platform density and cabin foundation
failure/recovery have regression tests. The suite passed **66 tests** before the batched Figma bridge
extension necessitated by the richer design's payload size.

The rich design is now published in [the same staging file, root 13:2](https://staging.figma.com/design/f3XHkj6LFKNvvpzUaGLwDk?node-id=13-2).
It contains 327 typed entities (including 192 editable terrain vectors). Guarded sequential batches
avoid the staging tool's 50,000-character input limit. A readback split into bounded pieces with
matching snapshot checksums was reassembled and synchronized: **zero changed or regenerated nodes**,
and **all exported files byte-identical**. The adapter preserves exact authored values across Figma
float32 noise while retaining real one-pixel edits.

![Richer editable design](evidence/island-design-rich.png)

All retained test scenarios are now unpacked. See [the inspection index](../../../build/terrain-detail/SCENARIOS.md).
Optional `--pack ARCHIVE.ocs` creates a separately verified distribution archive and keeps the unpacked
source. Packaging is covered by actual c4group roundtrip tests; temporary test archives are cleaned up.

## Native chunk and cave correction

The earlier compiler incorrectly forced `FlatChunkShapes=1`. Compiler v2 omits this flag and
keeps standard TexMap indices/order, restoring native rough/smooth/custom material boundaries.
Cave recipe v4 tapers the ends and varies ceiling/floor at multiple scales. The original authored
chest position and accepted agent ore details remain intact. RichFinal.ocs has been regenerated
in place as an unpacked directory; the live Figma revision has not been republished in this pass.

The first native run exposed a boundary-sensitive material assertion. Sampling now selects the
deepest available material interiors; the corrected run passed all scenario assertions and exited
cleanly. Smoke also reads the engine's own OpenClonk.log, since macOS may omit script errors from stdout.
Evidence: `build/terrain-detail/native-final-smoke/`, updated screenshot below.

![Native material chunks and tapered cave](evidence/island-game-native-chunks.png)

Final verification: 80 Python tests passed; native RichFinal smoke passed with no reported errors and exit code 0.

## Living Atlas object catalogue and biome showcase

[Figma source root 17:2](https://staging.figma.com/design/f3XHkj6LFKNvvpzUaGLwDk?node-id=17-2)
contains conceptual habitat regions and editable Include/Exclude directives, not a manually enumerated object list.
The actual Figma bridge snapshot was imported and synchronized into unpacked
`build/biome-showcase/LivingAtlas.ocs` (9200×1400, 234 terrain leaves).
The same input synchronized again with zero added, changed, removed or regenerated nodes.

[Catalogue](../design/environment-catalogue.md): 143 records, including complete primary-directory
coverage and optional Decoration.ocd. [Coverage](biome-atlas-coverage.md): 96 exported definition types,
including 30/31 vegetation and 24/28 structures; 269 total object instances.
All exported object identities survived the 45-frame check. Actual game smoke
`build/biome-showcase/smoke-04/` passed script linking, native attachments, material checks, player join,
survival checks, full-landscape capture, and clean exit (0). Native chunk shapes remain enabled.

[Zoomable native-resolution screenshot gallery](biome-atlas-gallery.html).

The remaining ecological placement warnings concern a fallen trunk, a redundant industrial cabin,
and a seaweed request outside the lagoon. Each type appears in another suitable habitat.
Most omissions are controllers, helper relationships, hazardous fauna, or structures that need an
explicit puzzle/transport setup. Buildings are not all supplied with production resources, power,
pipe networks or operating crews. Short survival checks do not prove long-term gameplay stability.

Final Living Atlas verification: 100 Python tests pass. See [reproduction and editing instructions](BIOME-ATLAS.md).


## Tidewood Coast

See [example and reproduction](TIDEWOOD.md). Figma root `23:2` in staging file `f3XHkj6LFKNvvpzUaGLwDk` round-trips without semantic changes; compiled game maps/scripts match the tested scenario. `build/tidewood/smoke-02/result.json` records success, exit 0, 82 objects and a 3200×1600 capture. All original object identities survived the 45-frame check. `build/tidewood/layout.json` passes chamber clearance/connectivity and ocean separation. Full suite: 119 tests. The output remains unpacked in `build/tidewood/Tidewood.ocs`.


### Tidewood dense-material revision

Current wrapper: `31:27`; Concept source: `31:2`; Generated detail: `29:2` in the same staging file.
`build/tidewood/smoke-04/result.json` succeeds with 779 terrain leaves and 78 surviving exported objects.
`layout-v2.json` passes dry cave/clearance and ocean separation checks. Actual Concept readback in
`concept.snapshot.json` re-syncs with no semantic changes and all game payload files byte-identical;
only the provenance manifest changes. The Python suite passes 123 tests (`tests-v2.log`). Earlier
smoke-02 and root 23:2 document the superseded sparse-material revision.
