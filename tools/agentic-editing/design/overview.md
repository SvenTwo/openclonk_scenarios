# Hierarchical world authoring

## Central contract

Figma Design is the authoring surface. A selected scenario frame owns a hierarchy of
regions, precise terrain geometry, object instances, annotations, and independent story layers.
The hierarchy can mix rough concepts with resolved details during editing. Export requires
all export-enabled content to be resolved and current.

There are two distinct stages:

1. **Detail:** an LLM agent, deterministic function, or human turns intent into child regions,
   polygons, and objects. It may recurse and consult the full hierarchy.
2. **Compile:** a deterministic compiler consumes the resolved snapshot, producing indexed
   terrain maps and an object list/C4Script. No LLM, unseeded scatter, or interpretation occurs here.

Figma holds persistent authoring state and visible geometry. A normalized local snapshot
captures that state for diffing and compilation. A local manifest holds job state, hashes,
generator provenance, and the last synchronized baseline. It is not a second independently
editable world. Offline proposed edits are patches to reconcile with Figma before acceptance.

## Example ownership tree

```text
Scenario: Island
  World
    Mountain
      Terrain: mountain rock polygon
      Cave
        Terrain: cave foreground cut + tunnel background
        Gold deposits
          Terrain: resolved gold polygons
        Objects
          Chest #treasure-01
    Beach
      Terrain: sand and water polygons
      Vegetation
        Palm #palm-01
        Palm #palm-02
    Village                         [depends on Beach and Mountain]
      Terrain: foundation patches
      Objects: houses, props, NPC anchors
  Story
    Arrival quest                   [references village NPC and cave chest]
  Annotations
    “Fewer trees here” + selection
```

Mountain owns Cave; Cave owns its chest. Village spans multiple terrain regions, so World
owns Village. Its dependency links express support and access needs without creating multiple
parents. Story is an independent graph referencing stable world IDs.

## What changes at each level

- Move Mountain: transform its descendants; revalidate external dependents such as Village.
- Reshape Cave: regenerate affected unpinned details and check terrain/object clearance.
- Drag Chest: record a manual placement and validate it; do not regenerate the cave.
- Request fewer palms: change the vegetation rule and remove a stable subset of instances.
- Recreate Mountain: replace its generated subtree within an explicit scope, preserving
  authored/pinned content unless that content is explicitly included in the replacement.

A region may emit terrain, objects, child regions, or any combination. A conceptual region
with no own terrain is valid. Its extent is a planning/editing boundary, not automatically a
solid polygon or clipping mask.

See [representation](representation.md), [incremental editing](incremental-editing.md),
and [roadmap](roadmap.md) for the contracts that make these behaviors practical.
