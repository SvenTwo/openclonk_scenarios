# Incremental edits and regeneration

## Baselines and hashes

Maintain last accepted normalized hierarchy, last generated baseline per region, current Figma
snapshot, and export manifest. Hash semantic fields separately: intent, geometry/transform, object
properties, ordering, defaults, library bindings, and references. Ignore cosmetic panel layout and
selection. Detect additions, deletions, reparenting, and manual leaf overrides by stable IDs.

Changes select work; they are not all the context provided to a worker. Retrieve relevant ancestry,
neighbors, and dependencies from the full hierarchy. Invalidate transitive dependents, including
external regions and story bindings. Validate references after deletion/reparenting.

## Transaction

1. Snapshot and normalize; compare with the last accepted baseline.
2. Classify changes and resolve explicit pending annotations to typed edit requests.
3. Build affected-region/dependency plan; show scope and preservation policy.
4. Apply deterministic edits or run scoped detailing jobs against recorded input hashes.
5. Merge against the latest document, using baseline/current/proposed three-way comparison.
6. Preserve disjoint manual edits. Surface incompatible edits as conflicts; do not overwrite them.
7. Validate and materialize accepted patches into Figma with an operation ID and retry journal.
8. Read back affected nodes, update baseline, then compile a revision-stamped scenario.

Do not assume Figma offers a cross-node atomic transaction. Check hashes before writing, journal
partial writes, make retries idempotent, and reconcile after interrupted applications. Stage engine
outputs separately and publish the complete set only after validation. Keep previous accepted output
available for rollback. Changes during a job invalidate or rebase it; never label stale output current.

## Minimal work by change type

| Change | Work |
| --- | --- |
| Rename decorative label | No export/detail change |
| Translate region | Transform resolved children; recheck external support, ports and intersections |
| Resize extent/change boundary | Re-detail dependent unpinned content; preserve overrides |
| Edit polygon | Compile geometry; revalidate dependent placements; re-detail only violated dependencies |
| Move object | Update instance and validate; no terrain regeneration |
| Change region intent/parameter | Re-detail outputs that consumed it; invalidate descendants as needed |
| Change inherited default | Invalidate descendants that inherit it, not explicit overrides |
| Reorder terrain composition | Recompile affected footprint; validate dependent placements |
| Change generator version | Explicit migration/regeneration plan against pinned outputs |

## Regeneration vocabulary

- **Refine:** satisfy an instruction with the smallest patch to existing detail.
- **Regenerate generated details:** recreate generated children within scope, preserving authored,
  overridden, pinned, and suppressed entities.
- **Replace subtree:** explicit destructive scope; specify whether overrides/pins/authored children
  are included. “Completely recreate” should produce a concrete replacement plan, not silently erase
  protected work. Existing user authorization can cover that scope without repetitive confirmation.
- **Reset override:** return a selected leaf/property to generator control.

Stable generated keys allow “fewer trees” to remove a deterministic subset without moving survivors.
Manually deleted trees remain suppressed until the rule is reset or an explicit recreation includes them.
If preserved geometry makes the new intent impossible, report a constraint conflict rather than relocating
it secretly. A request applies once, keyed by annotation ID and content revision.

## Story interactions

Story layers refer to stable spatial IDs/anchors. Moving a target updates its spatial binding without
rewriting dialogue. Deleting a target produces a broken reference requiring repair. Later script
generation will have its own dependency and preservation rules; it must not be mixed into bitmap export.
See [validation](validation.md) for feedback-driven edit requests.
