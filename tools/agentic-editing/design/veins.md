# Curved mineral seams and path ribbons

The `veins` deterministic generator creates long, curved, tapered seams with varying width, including pronounced thick lobes and thin necks.
It produces precise polygon leaves rather than oval deposits or image-derived color guesses.
Mountain/earth mineral inclusions use the same ribbons for Ore, Firestone and Coal; cave roof gold
uses a narrow version constrained by available roof space. Non-mineral soil/granite texture patches
remain irregular patches so the geology has both inclusions and elongated seams.

```json
{
  "id": "deep-minerals",
  "kind": "region",
  "generator": "veins",
  "seed": "coast-minerals-01",
  "params": {
    "width": 800,
    "height": 400,
    "count": 8,
    "materials": ["Ore-ore", "Firestone-firestone", "Coal-coal", "Gold-gold"],
    "length": [160, 400],
    "thickness": [14, 32],
    "bend": 0.25,
    "order": 50
  }
}
```

All coordinates and dimensions are landscape pixels. `thickness` is the **full transverse width**,
not a radius. `length` and `thickness` accept a positive scalar or `[minimum, maximum]` range.
`bend` is a fraction of seam length, between 0 and 0.6; available region height limits the actual
amplitude. Seams use per-index seeded randomness, so reducing count preserves surviving IDs and shapes.
Order 50 paints before standard cave carving at 100, allowing a cave to expose/cut a seam without
filling the passage with mineral. Explicit terrain ordering remains authoritative.

## Containment

An optional `host_polygon` supplies a precise local-space host. Otherwise the generator derives the
nearest ancestor's resolved base `earth`, `rock` or `sand` polygon when available. Each proposed ribbon
must fit wholly inside its region and host. Rejection sampling is bounded; `count` is a target maximum,
not a guarantee when the host cannot fit the requested seams. Inspect the resulting leaf count.
Lengths/widths are reduced when needed to fit small regions, particularly narrow cave roofs. Empty
regions (`empty:true`) emit no seams. All accepted output has explicit stable IDs and provenance.

These are geometric host masks, not a geological material solver. A later paint operation can cover a
vein, and a later cave cut can remove part of it. Choose the dependency hierarchy and terrain order
accordingly. The compiler performs no new generation.

## Intentional paths

Use `paths` for authored centerlines instead of random placement:

```json
{
  "width": 300,
  "height": 180,
  "materials": ["Gold-gold"],
  "thickness": 20,
  "paths": [[[20,80],[90,40],[180,100],[270,70]]]
}
```

Each path becomes one polygon; `count` is ignored. Paths are sampled densely and stroked with varying
width and tapered ends. Explicit paths that leave the region/host fail rather than being silently
moved. With a thickness range, explicit paths use its midpoint.

The reusable Python `terrain.ribbon_polygon(path, thickness, seed, taper=True)` utility can also
produce tunnel corridors for other generators. Paths must progress monotonically along their
first-to-last axis; U-turns/backtracking are rejected. This deliberate restriction guarantees a simple
ribbon instead of self-crossing offset geometry. Split complex routes into multiple overlapping
corridor polygons or author their union explicitly. The utility does not assign material or operation;
the calling generator chooses those semantics.

## Versions and validation

Mountain, earth, cave and veins use recipe version 6. Beach is 5, ecosystem is 5 (Grass attachment update), agent remains 1;
this change does not invalidate unrelated accepted agent content. Existing authored overrides and pins
continue to survive regeneration. The preset is in [regions.json](../library/regions.json).

Tests in [test_veins.py](../tests/test_veins.py) verify seeded reproducibility, substantial centerline
curvature, simple polygons, host containment, count reduction, explicit-path rejection, ancestor masks,
override preservation and repeated synchronization. These checks establish geometry and compilation
inputs; actual gameplay/appearance still need the normal engine feedback loop.
