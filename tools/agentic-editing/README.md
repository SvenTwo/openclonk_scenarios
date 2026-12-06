# OpenClonk world editor CLI

Keep an OpenClonk checkout beside this repository, or set `OPENCLONK_REPO` to its path.
Commands that use the engine also accept `--repo PATH`. Run the examples from the scenarios repository root.

`ocworld` is a Python 3.10+ command-line pipeline for a hierarchical Figma Design world:
read the design, detail regions, preserve edits, compile terrain/objects, and test in the game.
It uses the Python standard library; no pip install or model-provider SDK is required.

## What works

- Nested regions and exact terrain polygons/object placements, using stable domain IDs.
- Figma Design snapshot import, REST pull, and Plugin API scripts to materialize/read editable layers.
- Seeded coast-to-mountain landscapes, connected caves, winding mineral veins, mountain, beach, earth, palms and village recipes; scoped versioned libraries.
- External agent jobs with full hierarchy context and revision-checked patch acceptance.
- Structured annotations, targeted edits, overrides, pins, suppression, dependency invalidation.
- Deterministic 8-bit `MapFg.bmp`/`MapBg.bmp`, `Objects.c`, scenario/spawn scripts, object manifest,
  material preview, and simple explicit NPC dialogue script generation.
- Safe generated-output replacement, state locking, stale-input checks, and byte-level regression tests.
- Actual graphical engine smoke testing with copied player/config, runtime assertions, full-world PNG,
  captured logs, bounded timeout, and normal shutdown.

Use [AGENTS.md](AGENTS.md) for task routing, [implemented contract](design/implemented-contract.md)
for exact supported fields, and [architecture overview](design/overview.md) for the longer-term design.
The canonical [scenario skill](skills/openclonk-scenarios/SKILL.md) is linked from the project's
`.agents/skills/openclonk-scenarios` discovery path.

Latest compact example: [Tidewood Coast](examples/TIDEWOOD.md), with editable Figma layers and an actual-game screenshot.

## Quick start

Run from the repository root:

```sh
python3 tools/agentic-editing/ocworld.py sync \
  --source tools/agentic-editing/examples/island.world.json \
  --state build/my-world/state.json \
  --output build/my-world/Island.ocs

python3 tools/agentic-editing/ocworld.py launch build/my-world/Island.ocs \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp"
```

The example contains Mountain -> Cave -> Chest, Beach -> Palms, and a Village referencing
both terrain regions. Every coordinate is in landscape pixels. MapZoom is explicit.
Generated files are inspectable in the output scenario; `preview.svg` shows exact raster material
composition and object anchors. Repeating sync with unchanged input preserves the outputs.

## Unpacked output and optional packing

**Scenario output is an unpacked `.ocs` directory by default.** You can inspect/edit `MapFg.bmp`,
`MapBg.bmp`, `Objects.c`, `Script.c`, `Scenario.txt`, the object list and manifest directly.
No packing occurs during normal `sync`, `compile`, `launch`, or `smoke`.

If you explicitly want a distributable archive, add `--pack PATH.ocs` to `sync` or `compile`:

```sh
python3 tools/agentic-editing/ocworld.py sync \
  --source tools/agentic-editing/examples/island.world.json \
  --state build/my-world/state.json --output build/my-world/Island.ocs \
  --pack build/my-world/Island-distribution.ocs
```

Packing creates a **separate** archive and retains the unpacked folder. Existing archive paths are
refused. The helper verifies a full unpack roundtrip because c4group's exit code alone is insufficient.
The previously generated test archives have been unpacked; the current inspection-ready outputs are
linked from [the scenario index](../../build/terrain-detail/SCENARIOS.md).

## Synchronize a Figma Design

The Figma hierarchy needs typed shared metadata; an arbitrary unlabeled UI file is not a world.
Create an editable design from an accepted world using the bridge:

```sh
python3 tools/agentic-editing/ocworld.py bridge materialize \
  --world build/my-world/state.json --output build/my-world/materialize.js
```

Execute the generated script with Figma's Plugin API or the connected staging `use_figma` tool.
It returns the root frame ID and all created node IDs. Then either:

**Direct REST pull** (requires your `FIGMA_ACCESS_TOKEN` in the environment; never put it in JSON):

```sh
python3 tools/agentic-editing/ocworld.py sync \
  --file-key YOUR_FILE_KEY --node YOUR_ROOT_ID \
  --state build/my-world/state.json --output build/my-world/Island.ocs
```

**Connected-tool snapshot** (used for the actual staging test, without a separate REST token):

```sh
python3 tools/agentic-editing/ocworld.py bridge snapshot \
  --root YOUR_ROOT_ID --output build/my-world/snapshot.js
# Execute snapshot.js with the connected staging tool; save its returned JSON as snapshot.json.
python3 tools/agentic-editing/ocworld.py sync \
  --source build/my-world/snapshot.json \
  --state build/my-world/state.json --output build/my-world/Island.ocs
```

The CLI does not borrow the desktop connector's OAuth credentials. Direct REST access and the
connected staging bridge are distinct transports. The bridge execution is an explicit tool step;
there is no undocumented background connection or claim that the standalone CLI calls desktop tools.

To return newly detailed geometry to Figma, generate a guarded replacement script:

```sh
python3 tools/agentic-editing/ocworld.py bridge materialize \
  --world build/my-world/state.json --root YOUR_ROOT_ID \
  --expected-snapshot build/my-world/snapshot.json \
  --output build/my-world/apply.js
```

Execute it and save the returned **new** root ID. The old root becomes a hidden backup; domain IDs
survive, Figma node IDs change. A concurrent design edit causes rejection rather than overwrite.
[Bridge documentation](bridge/README.md) explains metadata and geometry details.

## Edit and detail

Drag typed object markers or region frames; edit terrain vector vertices or region intent labels.
The next snapshot reads actual positions, paths, and text. A structured annotation can contain:

```json
{"id":"fewer-palms","kind":"annotation","target":"palms",
 "edit":{"operation":"set_params","params":{"count":3}}}
```

Sync applies it and records a receipt. To undo a still-present instruction back to its original value,
disable/reset the annotation; without a source revision, a return to the original value is ambiguous
with replaying an older snapshot. Ordinary different manual values take precedence.

Equivalent CLI edit (write that operation, including `target`, into `edit.json`):

```sh
python3 tools/agentic-editing/ocworld.py edit build/my-world/state.json edit.json \
  --output build/my-world/edited.json
python3 tools/agentic-editing/ocworld.py sync --source build/my-world/edited.json \
  --state build/my-world/state.json --output build/my-world/Island.ocs
```

`detail` performs generation without compiling, useful while an agent region is unresolved.
`compile WORLD --output SCENARIO.ocs` only accepts current resolved detail: no creative work occurs there.
`validate --source WORLD` checks document structure; it does not substitute for compiler/engine checks.

## LLM agent work

Set a region's generator to `agent`, supply its intent, and run `detail` to establish its input signature.
A free-text targeted annotation is also included in the agent's job. The job contains the complete
hierarchy and a strict patch contract; it does not assume any particular model service.

```sh
python3 tools/agentic-editing/ocworld.py agent-job build/my-world/state.json REGION_ID \
  --output build/my-world/job.json
# Give job.json to an agent; it returns {target, base_hash, children:[...]} in patch.json.
python3 tools/agentic-editing/ocworld.py apply-agent-patch \
  build/my-world/state.json build/my-world/job.json patch.json \
  --output build/my-world/accepted.json
python3 tools/agentic-editing/ocworld.py sync --source build/my-world/accepted.json \
  --state build/my-world/state.json --output build/my-world/Island.ocs
```

For an existing command-line agent integration, `agent-run` passes the job on stdin and reads only
patch JSON from stdout. It invokes argv directly, without a shell, enforces a timeout, re-reads the
source to reject concurrent changes, and validates the patch before saving:

```sh
python3 tools/agentic-editing/ocworld.py agent-run build/my-world/state.json REGION_ID \
  --output build/my-world/accepted.json --runner YOUR_AGENT_COMMAND ARGUMENTS
```

Natural language is not silently interpreted by deterministic code. Accepted agent artifacts are
reproducible inputs to export; rerunning an LLM is not promised to produce identical results.

## Natural terrain defaults

Natural regions are detailed by default: dunes and uneven earth surfaces, rugged mountain outlines,
material/texture mixtures, substantial irregular mineral deposits, and scattered objects. The
[reference study](design/terrain-reference-study.md) includes real game captures and the scenario
code that informed these defaults. Agent jobs receive the same [quality guidance](prompts/natural-region.md).

Use explicit region parameters when simplicity is intentional:

```json
{"generator":"beach","params":{"width":800,"height":400,"surface_y":160,
 "flat":true,"empty":true}}
```

`FlatChunkShapes` is omitted so the engine retains native chunky material borders.
`flat` controls the authored region outline; `empty` suppresses generated inclusions/debris. They are independent.
These flags do not erase authored/pinned child regions or manually placed objects. Region defaults
can be inherited through `defaults`, while explicit child parameters win. Regeneration preserves
manual overrides and stable IDs. Existing library locks require `--refresh-libraries` to adopt the
new repository presets intentionally.

Use `smoke ... --reference` to capture an existing game scenario such as Gold Rush without requiring
the generated scenario's custom initialization assertions. Startup, script errors, capture integrity,
player join and shutdown are still checked.

## Libraries

Repository presets live in [library/regions.json](library/regions.json). `sync`/`detail` accept
`--library` for scenario definitions and repeated `--global-library` paths. Scenario definitions
win over repository definitions, which win over global ones. Inline world definitions win last.
Hashes lock resolved definitions; use `--refresh-libraries` deliberately to accept upgrades.
Definitions are JSON data extending built-in recipes or `agent`, not arbitrary downloaded executable code.

## Test in OpenClonk

Build the engine with `cmake --build build --parallel 10` after pulling the new `--world-smoke` hook.
Then use a fresh output directory per run:

```sh
python3 tools/agentic-editing/ocworld.py smoke build/my-world/Island.ocs \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp" \
  --output build/my-world/smoke-01
```

This runs the real graphical engine, verifies initialization/material/spawn markers, captures the
full landscape at one pixel per world pixel, and quits. It validates PNG chunks/checksums/dimensions
and writes `result.json` with revision evidence and camera bounds. On timeout only the spawned process
is terminated. It does not modify your original player. Smoke is for generated scenarios with the
expected assertions. It does not prove reachability, successful dialogue interaction, or mission completion.

```sh
PYTHONPATH=tools/agentic-editing python3 -m unittest discover -s tools/agentic-editing/tests -v
```

See [validation evidence](examples/VALIDATION.md) for the actual staging/game exercise.

## Current boundaries

- The adapter accepts nested translations, rectangles, and straight closed vector polygons. Rotation,
  scaling, curved paths, and multi-contour Figma vectors are rejected, not silently approximated.
  The compiler itself also supports explicit polygon holes in world JSON.
- Re-materialization replaces the scenario root with a guarded new revision; granular Figma writes,
  automatic three-way conflict rebasing, continuous watching, and parallel job orchestration are future work.
- Generated surface objects resolve against the exported terrain and buried objects are checked against
  allowed host materials. This is not a general building-foundation, spacing, hydrology, or pathfinding solver.
- Arbitrary interleaved terrain composition cannot always be shown by nested Figma draw order. The compiled
  material preview and game screenshot are authoritative.
- The compiler resolves the standard Objects.ocd and material catalog. Custom inherited definition/material
  catalogs, image-generation segmentation, and automatic bitmap-to-vector editing are not implemented.
- Story support is explicit linear NPC dialogue with stable target references, not automatic quest synthesis.
- Runtime screenshot capture is automated; aesthetic assessment and subsequent creative revisions are agent/human work.

The architecture documents remain the broader target. The implemented contract and tests identify what
can be relied on today.

## Living Atlas: biome-driven object showcase

The [object index](design/environment-catalogue.md) lists vegetation, buildings, scenery, props,
fauna and useful resources, including suitable locations and source-backed setup constraints.
The machine-readable [catalogue](library/environment-objects.json) drives the
[ecosystem generator](design/ecology.md); it is not arbitrary executable script.
See [object export](design/environment-object-export.md) for optional Decoration.ocd loading,
whitelisted setup calls and post-initialization survival validation.

The [Living Atlas guide](examples/BIOME-ATLAS.md) links the Figma design, actual game gallery and coverage report.
The [Living Atlas source](examples/biome-atlas.world.json) uses high-level habitat regions,
terrain recipes and executable `Include:` / `Exclude:` intent text. It can be synchronized offline:

```sh
python3 tools/agentic-editing/ocworld.py sync \
  --source tools/agentic-editing/examples/biome-atlas.world.json \
  --state build/biome-showcase/atlas.state.json \
  --output build/biome-showcase/LivingAtlas.ocs
python3 tools/agentic-editing/ocworld.py coverage build/biome-showcase/atlas.state.json \
  --output build/biome-showcase/coverage.json
```

`coverage` writes JSON plus a sibling Markdown table of exported/missing types and placement warnings.
Counting exported types does not substitute for the game smoke run and survival marker.
The output remains an unpacked `.ocs` folder. The design source and detailed baseline are separate:
edit the conceptual Figma root or source JSON, then synchronize again to regenerate details.
