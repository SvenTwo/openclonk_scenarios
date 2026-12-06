# Tidewood Coast

[Editable Figma Design](https://staging.figma.com/design/f3XHkj6LFKNvvpzUaGLwDk?node-id=31-27) · [High-level source](tidewood.world.json) · [Unpacked scenario](../../../build/tidewood/Tidewood.ocs/Scenario.txt)

A 3200×1600 continuous landscape: sea and sandy coast on the left, temperate woodland across rolling central hills, and a rocky ridge to the right. A mountain entrance leads to a mushroom garden, mineral hall and deeper vault, joined by branching passages and a loop. There are 78 objects and 779 terrain leaves, versus the Atlas's 269 objects. This is a smaller exploratory landscape, without the Atlas's buildings and machinery collection.

![Actual OpenClonk landscape](evidence/tidewood-game.png)

## Regenerate and play

Run from the repository root:

```sh
python3 tools/agentic-editing/ocworld.py sync \
  --source tools/agentic-editing/examples/tidewood.world.json \
  --state build/tidewood/tidewood.state.json --output build/tidewood/Tidewood.ocs
python3 tools/agentic-editing/ocworld.py check-layout build/tidewood/Tidewood.ocs \
  --anchors tools/agentic-editing/examples/tidewood.anchors.json \
  --output build/tidewood/layout.json
python3 tools/agentic-editing/ocworld.py launch build/tidewood/Tidewood.ocs \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp"
```

To use changes made in Figma, generate `bridge snapshot --root 31:2 --output build/tidewood/read-design.js`, execute that script through the connected Figma tool, save the returned JSON, and use it as the sync source. This transport step is explicit; the local source JSON is not a live connection. The current readback is `build/tidewood/concept.snapshot.json`.

The Figma wrapper `31:27` contains two aligned, independently toggleable frames:

- **01 Concept — regions & descriptions** (`31:2`): high-level recipes and editable intent; no generated material polygons. Colored silhouettes are conceptual guides. Edit the typed region frames/parameters and their intent to change generation; decorative silhouettes are not terrain masks.
- **02 Generated — terrain & objects** (`29:2`): the detailed editable terrain, object placements and provenance. It sits above Concept. Hide it with the layer eye icon to see the source. For direct polygon/object edits, snapshot this root instead.

Both are scenario roots. Snapshot **one chosen child root**, not the wrapper or both together; otherwise IDs would be duplicated. Visibility toggles are presentation-only and do not suppress game export. Use the metadata `export` field for that. Generated intent labels and background-channel duplicates are hidden visually but retained for export. Two authored weather/daylight controls remain in the conceptual source as hidden markers. Preserve generation metadata to retain overrides and detect deletions. The CLI does not watch or automatically reconcile simultaneous edits to both frames.

## Recipes and evidence

[Continuous terrain and caves](../design/natural-landscapes.md) generate the overall landform. [Curved seams](../design/veins.md) provide 85–240-pixel mineral ribbons with 14–68-pixel full widths and pronounced neck/lobe variation. Three passes of overlapping material polygons mix all three earth textures, both rock textures, granite and soil pockets; a granite-lined lava reservoir fills the bottom. The ecosystem regions select fewer compatible species: deciduous forest, scattered mountain pines, marine life, mushrooms, vines, bats and fireflies. Buried rocks, loam and firestones are distributed through depth rather than aligned in one row.

The actual game run in `build/tidewood/smoke-04` loaded the player, checked materials and native object attachment, retained all 78 exported object identities for 45 frames, captured the full landscape and quit with exit code 0. Native material chunk borders are enabled. The Figma readback yielded no changed/added/removed/regenerated nodes; both bitmaps and all game scripts compiled byte-identically. Only the provenance manifest differs.

Static layout validation confirms all three chamber anchors connect to the entrance with an 8×20-pixel rectangular clearance model and no hydrostatic ocean route. This is not a gravity/jump navigation proof, long simulation, or complete gameplay test. The full Python suite has 123 tests.
