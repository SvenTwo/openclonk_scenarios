# Implemented world and detailing contract

This page specifies the Python implementation rather than the broader architecture. See
[world.schema.json](../schema/world.schema.json) for the interchange schema. Runtime validation
adds unique IDs, finite numbers, dependency existence/cycles, and hierarchy depth/entity limits.
The stdlib implementation does not depend on a JSON Schema validation package.

## World and nodes

World fields: `version:1`, `id`, `title`, integer `width`, `height`, `map_zoom`, `spawn:[x,y]`,
and nested `nodes`. Coordinates are landscape pixels. Node ownership is represented by nested
`children`, not a second independently writable parentId. `x/y` are local translations.
Terrain leaves contain `polygon:[[x,y],...]`, `material`, `channel:fg|bg`, `operation:paint|clear`,
and integer `order`. Object leaves contain `definition`, local `position`, `anchor:bottom|origin`,
and supported `properties`/`contents`. Arbitrary affine/curved path editing is not implied by this
initial translation-and-polygon interchange contract; the adapter/compiler must reject unsupported cases.

`depends_on` is a list of IDs. A dependency's ancestor translations are included in generation
signatures. Ancestor `defaults` merge toward a region, then explicit region parameters win.
Display names, adapter locators, integral floats versus integers, and omitted zero translations
are normalized when recognizing manual leaf edits. Terrain/object translations are normalized
into local geometry/position for semantic comparisons.

## Built-in detailing

| Generator | Parameters | Result |
| --- | --- | --- |
| coastal-landscape | width,height,water_level,sea_floor,shore_x,beach_width,hill_start,mountain_start,peak_y,roughness | Continuous terrain; see [natural landscapes](natural-landscapes.md) |
| cave-network | width,height,wall_margin,minimum_x,entry_x,rooms,order | Host-clipped chambers and branching passages; see [natural landscapes](natural-landscapes.md) |
| veins | width,height,count,materials,length,thickness,bend,host_polygon,paths,order | Tapered winding seams; see [veins](veins.md) |
| mountain | width,height,material,order,flat,empty,patches,embedded_objects,surface_objects | Rugged rock profile; smooth rock/granite/earth/coal/ore patches and scattered objects |
| beach | width,height,surface_y,roughness,order,flat,empty,patches,embedded_objects,surface_objects | Wavy dunes, dry sand/earth/root/smooth-rock inclusions and scattered objects |
| earth | width,height,surface_y,roughness,order,flat,empty,patches,embedded_objects,surface_objects | Rolling earth, root/spongy textures, rock/granite/firestone/coal and buried resources |
| cave | width,height,roof,gold_veins,flat,empty | Irregular traversable tunnel and larger irregular roof gold veins |
| palms | width,height,surface_y,count,positions,empty,support_search | Tree_Coconut instances resolved against the final ground |
| village | width,height,surface_y,count,positions,empty,support_search | WoodenCabin instances with validated terrain support |
| ecosystem | biome,width,height,surface_y,showcase,density,include,exclude,use_defaults | Catalogue-based biome populations with final-terrain placement; see [ecology](ecology.md) |
| agent | intent and supplied context | Remains unresolved until an external agent patch is accepted |

All use stable per-feature seeds/IDs. `flat:true` controls only the silhouette; `empty:true` suppresses
inclusions and generated scatter. Both default to false. Explicit child parameters override inherited
`defaults`. An empty generated region does not delete authored/pinned child entities.
`positions` specifies local x coordinates for palms/village; otherwise samples are deterministic.
Natural material patches have host-contained irregular boundaries. `patches`, `embedded_objects` and
`surface_objects` override area/width-scaled densities. Objects with no valid placement remain in the
hierarchy with `export:false`, so later terrain edits may make them viable without changing identity.

Loam and Firestone objects are placed only in final Earth material, including earth inclusions in a
beach/mountain. Rock objects may occupy earth, sand, rock or granite. Generated surface objects use
final map-grid ground boundaries. Manual overrides and pins retain their positions. These are placement
checks, not a general collision, route, hydrology or gameplay solver; verify the result in the game.
Generated WoodenCabin instances get local Brick-brick foundations spanning their 94-pixel footprint,
with maximum foundation height 64 and 40-pixel body clearance. Foundations cannot refill later cave
operations. Unsupported cabins are disabled with placement warnings, stale automatic foundations are
removed, and later suitable terrain can recover the cabin. Edited/pinned foundations remain protected.
The compiler independently checks unmodified generated placements against its final emitted raster;
changing terrain then calling compile directly cannot silently leave stale resource/tree placements.

Cave gold is emitted before the traversable Tunnel-tunnel foreground, preventing deposits from filling
the cavity. Veins use larger irregular geometry and are constrained to the available roof and nearest
ancestor host where available. This engine requires non-solid Tunnel foreground with Tunnel background
for visible cave interiors. Actual examples and screenshots are in the [reference study](terrain-reference-study.md).

Deterministic recipes are versioned independently from accepted agent detail. Upgrading the built-in
natural recipes regenerates their untouched output, while preserving accepted unchanged agent regions,
authored overrides and pins. Old materialized snapshots are not treated as deletions of details that
were added by a newer generator baseline. Repository presets are version 2.0.0 and require explicit
library lock refresh when upgrading an existing scenario.

`detail_world(world, previous=None)` returns a materialized hierarchy. Keep `materialized:true`
when round-tripping detailed Figma nodes: missing generated children then mean deliberate deletions.
A raw conceptual input without that flag carries previous generated outputs forward. Generated
leaves include `generated_by`, `generated_key`, `generated_hash`; regions retain `_generation`.
Preserve these through the adapter. Manual changes and pins survive regeneration. Deleted generated
leaves become region `suppressions`. Count reductions preserve surviving object positions.

## Libraries

`load_library(world, repository=None, global_paths=(), scenario_path=None)` accepts JSON files
or directories of JSON files. Format: `{"version":1,"definitions":{"id":{"version":"1.0.0",
"extends":"palms","params":{"count":5}}}}`. Resolution order is global, repository, scenario
file, then inline `world.library`. Duplicate names within one filesystem scope are errors.
Inline presets may omit a version and are locked by content hash. Definition inheritance is checked
for cycles. Libraries contain data/prompt bindings, not arbitrary imported Python code.

The returned `library_locks` records hashes, versions, and source locations. Existing locks reject
changed resolved definitions. To upgrade deliberately, clear the affected locks, resolve current
libraries, review the resulting diff, and regenerate. The built-in repository presets live in
[regions.json](../library/regions.json). CLI wiring may select which library paths to load.

## External agent jobs and edits

`make_agent_job(world, region_id)` packages the complete hierarchy, target intent, base hash,
and patch contract. An external LLM agent returns `{target,base_hash,children:[...]}`.
`apply_agent_patch` verifies the full-world hash, rejects out-of-scope/duplicate/protected IDs,
preserves authored/pinned/overridden children, and accepts the replacement generated children.
No API key or model-provider assumption is embedded. Stale work is rejected rather than silently
merged; automatic field-level three-way rebase remains future work.

Structured edit operations are `set_params`, `move`, `regenerate`, `pin`, `delete`, and
`reset_override`. Free-text requests are not guessed by deterministic code; use an agent job.
`synchronize(current,previous)` returns detailed world plus added/removed/changed/regenerated IDs,
unresolved IDs, and a revision hash. Changes identify affected work while jobs retain full context.

The broader [incremental design](incremental-editing.md) includes capabilities beyond these initial
operations; consult this contract and tests before claiming a feature is automated.

## Annotation synchronization and precision

An annotation may contain `target` and `edit:{operation,...}` for a structured command. Sync
applies it once per annotation-content revision and records `annotation_receipts`. Repeated source snapshots (including materialized Figma snapshots) reconstruct an accepted
set-parameters/move/pin effect only while the source still contains the original values; subsequent
manual changes to different values take precedence. A deliberate return to the original value is
indistinguishable from a stale snapshot without a source revision, so disable/reset the annotation
when intentionally undoing it. Accepted deletion suppressions persist across stale snapshots. Free-text `intent`/`text` becomes `pending_agent_requests` in the report.
Agent jobs targeting that region include these requests; accepting a patch receipts them once.
Deterministic sync does not interpret natural language.

Semantic numbers are rounded to 1e-4 landscape units for hashing, accommodating Figma float32
round-trip noise. This is much finer than a map pixel. Exact compile input geometry remains unchanged;
the tolerance is for identity/freshness comparisons. The compiler uses pure `current_signatures` to
reject changed generator inputs without invoking any generator during compilation.

Generated containers containing pinned, authored, or overridden descendants are preserved as a whole
during recipe regeneration and agent patching. Replacement patches cannot remove protected grandchildren
by deleting their otherwise generated parent.

### Native landscape expansion

Compiler version 2 leaves native material chunk shapes enabled (no `FlatChunkShapes=1`).
Standard texture-map indices/order are retained. Map polygons are the coarse input, not an exact
collision boundary after engine expansion. Runtime material checks sample deep interiors.
Cave recipe version 4 adds tapered ends and multiscale ceiling/floor relief within its bounds;
`flat:true` still explicitly requests a rectangular cave. Natural ground recipes are version 4 (ground debris uses Wood rather than the wall-attached Branch). Ecosystem recipes have their own version; consult `generator_version` for the current revision.
