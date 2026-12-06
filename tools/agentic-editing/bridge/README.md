# Figma Design bridge

`export.js` defines `ocExportWorld(root)`, producing a snapshot accepted by
`ocworld.figma.normalize_snapshot`. It reads current transforms, shapes, sizes,
and annotation text. Shared metadata uses namespace `openclonk`, key `entity`.

`import.js` defines `ocImportWorld(world, options)`, creating editable frames,
terrain vectors and object markers in a Figma Design file. Append an invocation
and return its result when using the staging `use_figma` tool. Follow that tool's
skills and page-selection rules first. This is plugin code, not Node.js code.
For example, concatenate import.js with:

```js
return await ocImportWorld(world);
```

To materialize a new revision, load both scripts and pass `rootId` and
`expectedSnapshot` (the JSON string of the prior exported snapshot). It checks
for concurrent edits before writing and retains the previous root as a hidden
backup. This initial bridge replaces a root with new Figma node IDs; domain IDs
remain stable. It does not yet implement in-place differential Figma mutations.
Pass a root explicitly when exporting files containing retained revisions.

The CLI can fetch an existing file through Figma REST with `FIGMA_ACCESS_TOKEN`,
or consume this JSON snapshot without network access. MCP authentication is not
a reusable REST token; the bridge supports a tokenless MCP-assisted workflow.

Current geometry support: nested translations, rectangle terrain and a single
closed straight polygon per vector. Rotation/skew, curved paths, multiple contours,
and boolean geometry must be flattened to supported polygons before import. The
adapter rejects unsupported forms rather than silently interpreting them.
Region resize updates generator width/height. Markers export position from their
actual location plus `marker_offset`, independently of the engine anchor type.
Unmarked wrappers are traversed; explicitly decorative/intent nodes are excluded.

## Drawing order

The bridge orders sibling subtrees by their earliest terrain operation, placing
base terrain before nested caves and terrain before object-only groups. Intent
labels are appended last. The result includes every created node ID, with separate
entity and intent-label mappings. Nested Figma ownership groups cannot represent
all possible interleaved global material operations; the compiled preview remains
the authoritative composition view. The bridge returns this limitation explicitly.

Figma normalizes a vector path to its bounding-box origin. The importer subtracts
that origin from the path, adds it to the node position, and records
`_polygon_offset`; the adapter reverses this bookkeeping while preserving subsequent
user drag deltas. The regression fixture in `tests/fixtures/figma-normalized-vector.json`
is a trimmed real staging response from the initial buggy import, used to verify
that authored sand at y=400 is not silently moved to the top of the world.

## Large designs: bounded sequential batches

Staging `use_figma` accepts fewer than 50,000 script characters per call. Use the
batch generator for detailed worlds instead of sending a single oversized script:

```sh
python3 tools/agentic-editing/ocworld.py bridge materialize \
  --world build/world.state.json \
  --root 7:2 --expected-snapshot build/current.snapshot.json \
  --batch-dir build/figma-batches
```

Run the scripts in `manifest.json` order, on the same Design page, using the
staging tool and its applicable skills. Scripts default to at most 45,000
characters. `--max-script-chars` can lower that cap. Each payload carries a stable
operation ID, so retrying completed batches does not duplicate nodes.

The first script creates a hidden root marked `draft`, which the snapshot adapter
cannot compile as a scenario. Append scripts construct typed entities breadth-first
and record completion receipts. The final script checks the previous design's
snapshot again, all receipts, entity count/identity, parent relationships, and any
manual changes to the draft. Only then does it publish the new scenario root and
hide the previous revision. A failed or interrupted operation leaves the previous
scenario visible; resume by replaying the scripts. Do not edit a draft in progress.

Large expected snapshots are split into hidden draft metadata chunks and compared
in full at finalization. The current geometry batching unit is one entity: one
entity's metadata/geometry, and the root's own metadata, must fit one call. Oversized
units produce an explicit error. Split such geometry or reduce root metadata.
The CLI does not claim that arbitrarily large worlds fit a single staging call.
