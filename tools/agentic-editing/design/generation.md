# Detailing and region libraries

## Natural defaults

Use rich natural detail unless explicitly constrained: irregular outlines, biome-appropriate mixed
textures/materials, substantial veins, and suitable buried/surface objects. See the
[reference study](terrain-reference-study.md) for real Gold Rush, Iron Peak and Mine Rescue captures,
and [agent guidance](../prompts/natural-region.md) for the default LLM policy. `flat` and `empty`
are separate opt-outs. The [implemented contract](implemented-contract.md) lists current parameters.

## Generator interface

A region definition binds either a deterministic function, an LLM prompt/workflow, a reusable
fragment, or a pipeline of these. All return the same typed child-entity patch format.

Inputs: region ID/revision, intent, local boundary and transform, resolved parameters/defaults,
seed, material/object catalog, relevant sibling/ancestor context, explicit referenced inputs,
protected leaves, boundary ports, and previous output when refining.

Outputs: proposed children/edits, stable generated keys, explicit dependencies, constraints checked,
warnings/unresolved decisions, and provenance. Return geometry and object data, not arbitrary engine
code for the terrain export stage. A child region may need further detailing. Set recursion/entity
budgets and stop with unresolved status if a generator cannot terminate or satisfy constraints.

Agents can query the complete hierarchy, but receive focused regional context first. Every node read
that affects a result becomes an input dependency; otherwise “only changes” processing is unsound.
For unrestricted untracked reads, conservatively invalidate against the whole scenario snapshot.
Write authority remains scoped to the assigned region plus explicitly agreed shared interfaces.

Deterministic functions are reproducible for pinned inputs, seed, and implementation version. LLM
results are accepted artifacts: a seed/prompt does not guarantee reproducibility. Cache accepted
results by input signature, record model/prompt/version where available, and compile the materialized
result. Re-running an LLM is an explicit regeneration, not an export side effect.

## Library resolution

A definition has a namespaced ID/version, parameter schema, output channels, generator binding,
defaults, constraints, dependency declaration, examples, and migrations. Proposed lookup order:
scenario-local definition -> repository library -> explicitly configured global library.
Reject ambiguous matches. Pin the resolved definition and content hash in the scenario lock manifest;
a global library update must not silently alter existing worlds.

Examples: `terrain/mountain`, `terrain/cave`, `biome/beach`, `settlement/village`, `objects/palm-grove`.
Scenario definitions may extend a pinned base with explicit overrides. Components can present these
presets in Figma, while executable functions/prompt templates live in versioned library files.
Definitions describe how to generate; placed region instances carry parameters and accepted results.

## Regional work

First establish global structure: world extent, coast/surface, required connections, water levels,
major gameplay anchors, and shared material vocabulary. Then detail regional interiors.
A region's task includes a read-only halo of neighboring geometry and declared boundary ports.
Use coordinate-based noise/stable sub-seeds so unrelated edits do not reshuffle every feature.

Parallel region tasks, when authorized, propose isolated patches. Shared boundary changes go through
a parent/interface task. A single merge step checks baseline revisions, references, overlaps, global
connectivity, and resource/placement constraints. One region owns each object, including seam objects.
Raster tiles may accelerate compilation; they do not replace semantic ownership regions.

## Alternative detail backends

- Vector recipes and deterministic carving/noise are the initial preferred backend.
- Direct material-mask tools are useful for imports and precision repairs; preserve masks as typed
  assets with transforms and material catalogs, not arbitrary RGB artwork.
- Image generation may propose silhouettes/segmentation masks. Resolve and validate them into typed
  terrain before acceptance; nearest-color conversion alone cannot infer foreground vs background.
- Authored patches are reusable fragments with explicit edge ports and stable instance identities.

All backends converge to resolved geometry/masks and objects before [export](export.md).

## Implemented mineral seam backend

See [curved veins](veins.md) for the reusable `veins` generator, explicit centerline ribbons,
host containment, parameter units and versioning.
