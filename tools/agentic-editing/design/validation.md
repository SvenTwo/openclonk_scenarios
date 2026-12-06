# Validation and feedback

## Layers of evidence

1. **Document:** unique IDs, acyclic ownership, valid references, explicit export flags, current resolved
   regions, supported transforms, consistent units, pinned catalog/generator versions.
2. **Geometry:** world bounds, valid paths, pass ordering, allowed materials, clipping, post-rasterization
   passage/feature widths, declared terrain-connectivity and water constraints.
3. **Objects:** valid definitions/anchors, support, clearance, spacing, container/reference integrity,
   safe player spawn. Connectivity tests must account for intended walking/jumping/digging capabilities.
4. **Artifact:** 8-bit foreground/background maps, exact index roundtrip, deterministic hashes, generated
   object/script diff, no competing map sources, complete staged scenario.
5. **Engine:** script linking, actual expanded terrain, object initialization, spawn, representative
   interactions, fluid behavior, clean quit. Follow [launch and test](../skills/openclonk-scenarios/references/launch-and-test.md).

A visually plausible image is not proof of playability. A zero exit code is not proof that the intended
map loaded. Record source revision and initialization markers. The current Mac headless-server limitation
is documented in the scenario skill; do not claim automated headless verification until fixed and tested.

## Review views

Produce a material-ID preview, object footprint/ID overlay, and region/dependency overlay. Later capture
in-engine overview and close-up images. Attach world-space camera bounds, zoom, viewport dimensions,
scenario revision, capture time, and relevant runtime state to each screenshot. Account separately for
Retina/UI scale. Avoid inferring world coordinates from an uncalibrated screenshot.

A screenshot annotation becomes a world-space selection and typed edit request, then follows the same
incremental pipeline as a Figma annotation. Preserve original source evidence and mark requests applied
at a specific revision. Compare before/after region crops and count changes, not just full-world images.

## Feedback loop

Compile -> launch isolated scenario/profile -> wait for readiness -> capture/check -> propose scoped
patch -> re-detail if necessary -> compile again. Set iteration/time budgets and stop on unresolved
constraints rather than repeatedly generating. Agents may assess appearance and propose fixes; use engine
queries/logs for facts screenshots cannot establish. Human acceptance of appearance remains independent
of automatic structural checks.

No screenshot automation is implemented here. Existing launch helper and starter were previously run
successfully; new editor code will require its own evidence, not inheritance of those results.
