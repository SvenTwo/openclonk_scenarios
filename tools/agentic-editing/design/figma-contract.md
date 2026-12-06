# Figma Design authoring contract

## Layer structure

One selected scenario frame is the export boundary. Nested region frames/groups mirror ownership;
terrain vectors and object markers are leaves. Story and annotation layers are separate branches
within the scenario frame. Organizational wrappers are allowed but must be marked as such.
World geometry uses free positioning, not auto layout. Inspector/legend panels can use auto layout.

Use human-readable names, but identify types and stable IDs through persistent semantic metadata.
Proposed adapter: plugin-owned metadata on nodes, plus visible intent/parameter text panels. The
exact storage/API mechanism must be verified when implementing the adapter. Local manifests hold
transient agent state; do not store running job logs or progress inside the design file.

An intent panel is attached to its region by ID and excluded from geometry. Explicit annotation
layers contain requests; ordinary text is not automatically an executable instruction. A user may
write “recreate this cave” on an annotation and bind it through selection or a target reference.
Applied annotations retain a revision marker so they are not executed repeatedly.

## Rough and detailed views

A region can begin as an extent plus description. Detailing materializes visible child regions,
terrain vectors, and object markers in the same hierarchy. Collapse detailed branches to edit the
conceptual layout; expand to edit exact polygons or individual objects. A summary preview is derived
and never an additional export source. Export uses typed leaves, not the screenshot of a frame.

A cave may contain nested rooms and objects at mixed detail levels. All output-producing regions
must be resolved and up to date before strict export; conceptual labels alone cannot be compiled.
A reference-only region can be explicitly marked as emitting nothing.

## Gestures

| User action | Interpretation |
| --- | --- |
| Drag a region | Move its local transform and descendants; validate outside dependencies |
| Resize its frame | Edit planning extent by default; mark dependent generation dirty |
| Edit a terrain vector | Manual terrain override; invalidate geometry-dependent placement |
| Drag an object marker | Manual anchor override; check support/clearance |
| Reparent a region | Preserve world geometry; recompute inheritance/references |
| Duplicate | New stable IDs; remap subtree-local references |
| Delete generated detail | Record suppression; validate references |
| Edit intent text | Mark that region's applicable generation inputs dirty |
| Add a targeted request | Queue a scoped patch/detailing operation |

Figma visibility and locking are presentation/edit affordances; use explicit export and preservation
flags so hiding a working layer or locking a group does not unexpectedly remove/pin game content.
Figma clipping likewise does not implicitly define terrain clipping; import an explicit clip contract.

## Synchronization boundary

Read a consistent snapshot of the selected hierarchy and relevant definitions. Normalize it locally.
Materialized detailing results are patches back to the hierarchy with expected baseline hashes.
A future Apply Changes action performs diff, detailing, reconciliation, and compilation. Continuous
watching is an optional later layer; it must debounce edits and never interpret every drag frame as
a new creative request. If updates arrive during generation, rebase or mark the job stale.

Components can provide reusable authoring templates. Published Figma component identity is not
itself a generator version. Start with ordinary editable generated nodes; do not assume nested
instance overrides or arbitrary generated children can be written into every component instance.
Verify adapter support for vectors, transforms, metadata, and components before implementing these paths.

See [generation](generation.md) for definition libraries and [incremental editing](incremental-editing.md)
for the actual synchronization algorithm. No Figma file has been read or modified for this proposal.


## Concept and generated layers

The Tidewood example uses an untyped presentation wrapper with two overlapping scenario-root frames.
The bottom Concept frame contains the raw region recipes and intent text; the top Generated frame
contains the materialized hierarchy. Toggle them independently in Figma. Snapshot exactly one root
for CLI synchronization. Figma visibility is presentation state, not the domain `export` flag.
Decorative conceptual silhouettes explain regions; typed frames and recipe parameters drive generation.
There is no automatic two-way watcher or simultaneous merging of two edited scenario roots.
