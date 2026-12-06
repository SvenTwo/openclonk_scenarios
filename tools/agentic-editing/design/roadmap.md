# Implementation roadmap

Implementation status: the [CLI README](../README.md) and [implemented contract](implemented-contract.md)
now describe a working vertical slice through these stages. The list below remains the broader target;
arbitrary transforms, granular writeback/rebasing, placement solving and parallel orchestration are deferred.

## 1. Representation and deterministic vertical slice

Define machine-readable schemas, catalog resolution, stable IDs, transforms, terrain composition and
object anchors. Use a small manually authored normalized fixture with Mountain -> Cave -> Chest,
Beach -> Palms, and sibling Village referencing Beach/Mountain. Compile indexed BMPs and Objects.c,
validate in engine, and prove identical output from repeated compilation.

## 2. Figma Design adapter

Read a selected scenario hierarchy, typed metadata, vectors and markers; normalize to the schema.
Materialize detailed nodes and read them back. Verify nested transforms, reparenting with preserved
world position, duplicated IDs, clipping semantics, and component limitations. A user can drag a chest,
edit a polygon, and export the expected change without any LLM detailing.

## 3. Deterministic detailing library

Implement cave carve/veins, shoreline and vegetation recipes with stable seeds/keys, parameter schemas,
and scenario/repository/global definition resolution. Resolve placement rules into actual object leaves.
Demonstrate nested detailing and a village whose ground dependency spans sibling regions.

## 4. Agent detailing and incremental Apply Changes

Add scoped LLM patches, hierarchy queries/dependency tracking, annotations, three-way reconciliation,
manual override/pin/suppression policies, and revision guards. Demonstrate fewer palms, reshaped cave,
whole-region regeneration and a simultaneous manual edit. Unrelated geometry and object IDs stay stable.

## 5. Feedback and scaling

Add calibrated game screenshots and engine assertions, review overlays, regional job coordination,
shared boundary contracts and tile-level compilation. Measure bottlenecks before adding continuous
watching or broad parallelism. Keep an explicit Apply Changes command as a predictable initial workflow.

## 6. Independent narrative layer

Introduce story entities, NPC/quest anchor references, dialogue and script generation contracts.
Deleting/moving spatial targets must invalidate appropriate bindings without regenerating unrelated text.

## Decisions to verify during implementation

- Exact Figma metadata/annotation storage and adapter read/write capabilities.
- Curve flattening tolerance, raster edge rules, allowed object transforms, and map-zoom defaults.
- Initial supported material/object catalog and runtime placement validation hooks.
- Stable generated-key strategy for each recipe and override migration across generator upgrades.
- Local/global library packaging and distribution (start with versioned local files).
- Engine screenshot/camera automation on this Mac; avoid assuming native UI automation is available.

The architectural choices are fixed enough for a prototype; these details should be resolved through
small fixtures and engine tests, not by claiming an unimplemented full editor already exists.
