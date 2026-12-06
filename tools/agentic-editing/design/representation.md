# World representation

This is a proposed versioned intermediate representation, not a format understood by the engine.
Define a machine-readable schema during implementation; the field names below establish intent.

## Ownership tree and reference graph

Each entity has one stable `id` and one `parentId` except the scenario root. Figma node IDs
are adapter locators, not domain identity. Duplication assigns new domain IDs and remaps
internal references; external references remain explicit. Never infer identity from layer names.

Ownership controls transforms, edit scope, generated-child lifecycle, and default inheritance.
References express support, containment constraints, connectivity, story links, and generator
inputs. References do not establish transform parents. Reject ownership cycles; schedule derived
dependencies as a DAG. Cyclic creative constraints require one joint detailing task or an explicit
bounded solver, never an endless automatic regeneration loop.

A feature spanning siblings should be reparented to their lowest suitable common ancestor.
Preserve its world transform during reparenting, then recompute inherited defaults and dependencies.
Geometric overlap is legal; ownership need not encode every spatial relationship.

## Entity kinds

| Kind | Required meaning |
| --- | --- |
| Scenario | World extent, units, map zoom, catalog/version references, export root |
| Region | Intent, planning extent, optional boundary, generator binding, parameters, outputs |
| Terrain leaf | Explicit path/polygon, holes/fill rule, material-texture key, foreground/background channel, operation and composition order |
| Object leaf | Definition ID, anchor, transform, properties, owner, stable references |
| Anchor | Named position/area such as entrance, spawn, support line, or quest target |
| Annotation | Text, target IDs/selection, operation intent, pending/applied state |
| Story entity | Narrative intent and references; separate from spatial containment |

Common data: local affine transform, source node locator, authoring policy, export-enabled flag,
provenance, and content revision. Keep lifecycle state (dirty/generating/conflicted) in the job
manifest, separate from semantic authoring fields.

## Region contract

Store intent separately from generated children. A region carries:
- Extent/boundary and optional explicit clip mask; boundary hardness is declared.
- Output channels: terrain, objects, child regions, later story/script bindings.
- Generator reference/version, parameters, seed, and constraints.
- Inherited defaults with explicit local overrides (biome, materials, placement policy).
- Input references, boundary ports, and preservation rules.

A child cave can override mountain materials and carve foreground while retaining background.
A parent is not required to paint its entire extent. Separate its base-terrain leaf from its
organizational frame so child geometry cannot accidentally become a second mountain fill.

## Composition is distinct from ownership

Use explicit ordered terrain passes, initially `base`, `carve`, `deposit`, `surface`, with
stable order within each pass. Each leaf specifies channel and operation (`paint` or `clear`);
compile a total ordered list. Authoring order defaults from a captured layer traversal but is
stored explicitly. Reordering ordinary organizational groups does not silently change geology.
An explicit “use layer order” action may update composition order and show a diff.

Cave clear operations affect foreground; tunnel background is a separate paint operation.
Gold deposition must have an explicit host mask so it cannot refill cave air. A village may
paint foundations only within its declared footprint. Overlaps use declared order and masks,
not numerical averaging of material indices. Ambiguous ordering is a validation error.

## Coordinates and fidelity

Use local coordinates and full affine transforms, resolved relative to the scenario frame.
X points right and Y down. Store world units as landscape pixels, with a declared Figma-unit
scale and integer `MapZoom`. Terrain rasterization converts to map pixels at the final step.
Object anchors use landscape pixels. Region boundaries and object icon bounds are different.

Curves are flattened with a specified tolerance; polygon fill/hole rules and clipping are explicit.
No implicit rasterization of text, shadows, strokes, or decorative icons. Define the handling of
sub-map-pixel features (reject or explicitly enlarge), and report any lost detail. Precision refers
to the vector source; map zoom and engine expansion limit final geometry fidelity.

Dragging transforms descendants. Resizing a planning frame changes its extent, not necessarily
its contents: choose `extent-only` (default) or an explicit scale-contents operation. Nonuniform
scaling of object icons must not become unsupported game-object deformation. Validate or reject
unsupported object rotation/scale mappings; never silently discard them.

## Provenance and preservation

Each leaf is `authored`, `generated`, or `generated-overridden`; pinning is independent.
Record source region, generator/version, generation input hash, and stable generated key.
Manual edits to generated geometry become overrides against the previous generated baseline.
Pinned leaves survive regeneration. Deleted generated leaves create suppression records, preventing
immediate recreation. Explicitly resetting overrides/suppressions is a separate scoped edit.

See [Figma contract](figma-contract.md) and [incremental editing](incremental-editing.md).
