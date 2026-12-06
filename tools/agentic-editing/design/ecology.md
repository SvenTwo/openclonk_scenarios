# Biome population detailing

`generator: "ecosystem"` creates explicit, stable-ID object leaves from the verified
[environment catalogue](../library/environment-objects.json). It participates in
normal detailing, preservation, incremental synchronization and deterministic export.
It does not call random `Place()` functions during compilation.

```json
{
  "id": "forest-life",
  "kind": "region",
  "generator": "ecosystem",
  "x": 400,
  "y": 0,
  "intent": "A fern-filled forest.\nInclude: Fern, Flower\nExclude: Tree_Coconut",
  "params": {
    "biome": "forest",
    "width": 800,
    "height": 600,
    "surface_y": 500,
    "density": 1,
    "showcase": false,
    "use_defaults": true,
    "include": [],
    "exclude": []
  }
}
```

All coordinates are local to the region. Its extent must contain the desired object
footprints: vegetation needs room above `surface_y`; underwater populations need
actual Water in the final composed terrain. Regions do not create that terrain.

## Selection

Biomes: `coastal`/`beach`, `desert`, `forest`, `grassland`, `swamp`, `cave`,
`alpine`, `mountain`, `village`, `industrial`, `ruins`, `water`, `volcanic`, `sky`.
Defaults match catalogue habitat tags. `include` adds exact definition IDs;
`exclude` removes them and wins if both list the same ID. `use_defaults: false`
selects only explicitly included objects, useful for curated thematic displays.
Unknown IDs fail with an error. Catalogue entries marked `auto_select: false` require
explicit inclusion (for example hostile fauna or machinery). Invisible helpers, controller-only entries and
unsupported placement modes never appear in automatic populations.

Only loaded definition groups are eligible. Set world-level
`definition_groups: ["Objects.ocd", "Decoration.ocd"]` to enable decorative
ruins, extra trees, signs and furniture. Explicitly requesting an unloaded entry
fails instead of creating a broken scenario.

`showcase: true` requests one object of each selected definition. Otherwise
`density` scales per-category counts; density zero emits nothing. Each leaf uses
a key such as `Tree_Coconut-0`. Lowering density removes later instances without
changing survivor IDs or candidate positions. Adding/removing definition types
may change showcase spacing, so pin placements that must remain fixed.

## Editable Figma intent text

Two explicit line directives are executable:

```text
A quiet beach near the old village.
Include: Tree_Coconut, Fern
Exclude: Flower
```

The IDs are comma-separated, case-sensitive game definition IDs; directive labels
are case-insensitive. They merge with the corresponding parameter lists. Ordinary
prose remains design guidance and does not pretend to be a natural-language parser.
The existing bridge makes these intent labels editable in Figma; a text edit
changes detailing inputs on the next synchronization.

## Placement

After all terrain is composed, the ecology solver samples the same map-pixel
centers as the compiler. It resolves supported surfaces, underwater floors or
water volumes, ceiling attachments, open air, and permitted buried materials.
The object's catalogue dimensions determine clearance. Tree types allow at most
12 pixels of uneven terrain in their outer root zone; the center trunk always
requires clear space and the full crown is checked above that margin. Tree roots
keep minimum spacing, so the solver cannot pile every species at one coordinate.
BigRock's rounded base has a separate bounded relief of at most 20 pixels (half
its height); its center contact and upper body remain clear. This profile is
specific to that decoration, not a blanket permission to embed other objects.
Structures require a
supported footprint. Village/industrial showcases should use actual flat plateaus,
not rely on unrequested terraforming. Ecology does not generate cabin foundations.

Optional parameters: `support_search` (vertical search radius), `x_search`
(horizontal search radius), `water_floor_y`, `water_y`, `ceiling_y`, and `air_y`.
`buried_depth: [minimum, maximum]` scatters buried resources through a seeded range of depth offsets below `surface_y`, instead of a single depth row.
These are local preferred coordinates, not promises that unsuitable terrain will
be accepted. Generated candidates stay within the region bounds. Suitable contacts,
clearance, medium and substrate are checked against final terrain; nearby candidates
are considered deterministically. Rigid structures/vehicles avoid each other's
footprints. Different vegetation may intentionally overlap visually.

Failed placement retains an inspectable object with `export: false` and a specific
`_placement.warning`; it does not silently export an embedded or dry aquatic object.
Authored/pinned/manual overrides are preserved by the normal editing policy.
Catalogue `setup` entries document APIs and can contain placeholders; they are
never executed automatically. A separate small vetted profile emits concrete calls
for Vine attachment, Flower skin, friendly Squid and decorative lights. Required
relationship/controller configuration without such a profile is rejected. Low-level
objects may carry authored typed `setup` data, checked by the compiler's strict
allowlist; arbitrary script strings are never accepted here.

Compiler validation and actual-game checks remain required. Native engine terrain
expansion and growth/animal behavior can differ from the static raster, so a good
material-mask placement alone is not proof of runtime appearance or survival.
