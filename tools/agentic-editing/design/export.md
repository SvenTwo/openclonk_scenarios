# Deterministic scenario compilation

## Preconditions

Input is a resolved, validated snapshot of one scenario frame plus pinned material/object catalogs
and compiler settings. All required detailing is current. Reject unresolved concepts, stale generation,
broken references, ambiguous composition, unsupported transforms, and unknown materials/definitions.
Export never invokes agents, chooses random objects, or guesses what text means.

Existing [scenario skill](../skills/openclonk-scenarios/SKILL.md) documents engine loading and launch
behavior. The following compiler is proposed, not implemented.

## Terrain

1. Resolve affine transforms, explicit clips, curve flattening, holes/fill rules, and world bounds.
2. Resolve material-texture keys against effective scenario/parent/default TexMap catalogs.
3. Sort explicit terrain operations deterministically by pass/order/stable ID.
4. Rasterize into foreground and background integer material-index grids. Define pixel-center coverage,
   edge ties, coordinate rounding, and polygon precision as versioned compiler rules.
5. Write 8-bit indexed `MapFg.bmp` and `MapBg.bmp`; palette colors are previews, index values are data.
6. Reopen and verify dimensions, bit depth, index bytes, and material validity. Produce previews and hashes.

Use zero for open sky. Cave foreground and background are independently authored, but this engine's
visible traversable cave representation is `Tunnel-tunnel` in both channels (default index 10).
Tunnel is nonsolid. `C4Landscape::TexOZoom` and `ChunkOZoom` expand nonzero foreground texture entries;
fg=0/bg=10 produces sky rather than the intended tunnel. Real Tutorial01 static maps use fg=10/bg=10.
The cave generator therefore paints foreground Tunnel instead of literally clearing to Sky, and the
compiler emits runtime material/background/non-solid checks. This is the engine-specific realization
of the conceptual cave-carving operation. Reject ambiguous material catalog conflicts. No antialiasing,
dithering, palette optimization, or RGB resampling on material-label grids. Mask assets follow the same
rules. Check narrow passages and features after rasterization, not only on vector outlines.

MapZoom reduces authored precision and expands pixels into landscape geometry. Keep native material chunk shapes enabled: generated scenarios omit `FlatChunkShapes` (engine default false).
The standard TexMap indices preserve engine texture order, rough/smooth chunks, and custom material
shapes. A region’s `flat:true` only changes its authored outline; it does not disable engine chunks.
Validate the actual engine result; material assertions select deep interior samples because native
chunks can extend across map-cell borders. Deterministic
compiler output does not itself guarantee identical simulation behavior or runtime random effects.
Do not leave a competing legacy Map.bmp or modifying Map.c in a newly generated export directory; existing
scenarios need an explicit migration/composition plan rather than deleting their sources indiscriminately.

## Objects

Compile resolved object instances in stable order. Translate anchors into landscape pixels and choose
CreateObject/CreateObjectAbove appropriately. Map supported orientation/size/properties through verified
object APIs. Containers and other referenced instances are created before dependent configuration calls;
use two-phase create/configure where references require it. Validate definition availability and ownership.

Emit an inspectable object manifest plus Objects.c. Explicit seeds and generation happen during detailing,
so export does not scatter objects anew. Terrain-supported placement is resolved before strict export;
engine feedback may require a subsequent accepted placement correction.

Emit Scenario.txt with size/zoom/definitions and explicit spawn configuration. Keep hand-authored mission
logic separate from generated output using a declared file ownership contract. Do not overwrite arbitrary
Script.c files. Story/NPC script synthesis is a later compiler with separately validated inputs.

## Artifact contract

Stage a complete `.ocs` plus sidecar export manifest: input revision/hash, compiler version, catalogs,
generator locks, geometry/object counts, file hashes, and validation results. Manifest is tooling data,
not an invented OpenClonk engine field. Atomically publish the staged directory where supported, with
rollback; avoid running an engine against half-written output.

Acceptance: two compilations of the same resolved snapshot/settings produce identical bitmap index
buffers, object manifest and generated scripts. Include deterministic BMP palette/header handling for
byte-identical files; keep timestamps out of hashed output. A subsequent localized change should have a
bounded, explainable diff. See [validation](validation.md).
