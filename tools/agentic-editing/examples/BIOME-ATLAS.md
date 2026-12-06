# Living Atlas

[Edit the high-level Figma Design map](https://staging.figma.com/design/f3XHkj6LFKNvvpzUaGLwDk?node-id=17-2).
This root contains habitat regions and terrain recipes. Most objects come from habitat defaults;
the visible intent labels also explicitly request a fallen coastal tree, cave formations/fauna,
and industrial transport/machinery. Global daylight and a cloud are individually drawn markers.

- [Object index and suitable places](../design/environment-catalogue.md)
- [Coverage table](biome-atlas-coverage.md)
- [Actual game screenshot gallery, with detail zoom](biome-atlas-gallery.html)
- [High-level source JSON](biome-atlas.world.json)
- [Actual saved Figma snapshot](biome-atlas.snapshot.json)
- [Unpacked scenario](../../../build/biome-showcase/LivingAtlas.ocs/Scenario.txt)
- [Generated objects](../../../build/biome-showcase/LivingAtlas.ocs/Objects.c)
- [Detailed editable hierarchy](../../../build/biome-showcase/atlas.state.json)

## Change the design

Edit a region's intent text with exact, comma-separated definition IDs:

```text
A quiet coastal grove with an old fallen tree.
Include: Trunk
Exclude: Tree_Coniferous
```

The ecosystem generator uses habitat defaults plus these requests. `Exclude` wins; unknown IDs
are errors. Prose supplies agent context, but the deterministic tool only executes the explicit
directives. Dragging/resizing typed region frames changes local placement bounds and recipe dimensions.

Read the changed Figma root through the bridge (the local JSON is not a live connection):

```sh
python3 tools/agentic-editing/ocworld.py bridge snapshot --root 17:2 \
  --output build/biome-showcase/read-design.js
```

Execute that script with the connected Figma tool or Plugin API runner in the linked staging file,
and save its returned JSON as `build/biome-showcase/design.snapshot.json`. Then:

```sh
python3 tools/agentic-editing/ocworld.py sync \
  --source build/biome-showcase/design.snapshot.json \
  --state build/biome-showcase/atlas.state.json \
  --output build/biome-showcase/LivingAtlas.ocs
python3 tools/agentic-editing/ocworld.py coverage build/biome-showcase/atlas.state.json \
  --output build/biome-showcase/coverage.json
python3 tools/agentic-editing/ocworld.py smoke build/biome-showcase/LivingAtlas.ocs \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp" \
  --output build/biome-showcase/my-new-smoke
```

Use a new smoke directory each time. For a fully offline reproduction, substitute
`tools/agentic-editing/examples/biome-atlas.world.json` for the snapshot source. Output stays unpacked.

## Verified result

The 9200×1400 landscape contains 234 terrain leaves and 269 exported object instances, covering
96 of the 143 catalogue definition types. That includes 30/31 vegetation, 24/28 structures and
22/30 props. The three unsuitable ecological requests remain disabled with warnings; those object
types also appear in suitable locations elsewhere. Helpers, controllers, dangerous wildlife and
objects requiring explicit puzzle links are indexed even when omitted from this showcase.

All 269 exported identities survived the 45-frame game check. The actual game linked without errors,
verified native attachments/materials/player initialization, captured the full landscape, and quit
with exit code 0. An unchanged final Figma readback produced no added/changed/removed/regenerated nodes.
The complete Python suite passes 100 tests.

This is a showcase sandbox: buildings are not all connected into working production/power/pipe
networks, and short smoke validation does not establish long-term ecosystem or mission behavior.
