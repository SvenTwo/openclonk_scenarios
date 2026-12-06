# Agentic scenario editing

This is the optional Figma/world-generator route. For native scenario or custom-object work without
Figma, start at [scenario authoring](https://github.com/SvenTwo/openclonk/blob/master/tools/scenario-authoring/AGENTS.md).

Read [README.md](README.md) for CLI usage and status, then [the implemented contract](design/implemented-contract.md) for supported fields and limitations. Use
[the scenario skill](skills/openclonk-scenarios/SKILL.md) before creating, editing,
launching, or testing engine scenarios.

## Route the work

- Architecture and scope: [overview](design/overview.md).
- Region ownership, overlap, coordinates, and leaf types: [representation](design/representation.md).
- Figma layers and authoring gestures: [Figma contract](design/figma-contract.md).
- Vegetation, buildings, environment objects and habitat recommendations: [object catalogue](design/environment-catalogue.md).
- Biome defaults, executable Include/Exclude text, and population placement: [ecosystems](design/ecology.md).
- Optional object packs, safe setup calls and survival checks: [environment export](design/environment-object-export.md).
- Detailing, generators, and reusable region definitions: [generation](design/generation.md).
- Continuous coast, hills, mountain caves and topology checks: [natural landscapes](design/natural-landscapes.md).
- Curved mineral seam parameters and host masks: [veins](design/veins.md).
- Natural terrain quality defaults and actual-game references: [reference study](design/terrain-reference-study.md) and [agent guidance](prompts/natural-region.md).
- Change detection, regeneration, conflict handling: [incremental editing](design/incremental-editing.md).
- Deterministic bitmap/object compilation: [export](design/export.md).
- Engine checks and screenshot feedback: [validation](design/validation.md).
- Implementation order and unresolved choices: [roadmap](design/roadmap.md).

## Working rules

The Python CLI, Figma bridge, generators, compiler, and graphical smoke harness are implemented.
Architecture documents extend beyond current support: do not claim automatic watching, granular
Figma patching, arbitrary transform support, or parallel orchestration exists.
Preserve user-authored and pinned details. Treat generated edits as patches against a
known revision; do not overwrite concurrent edits. Keep ownership separate from dependencies.
Export only resolved terrain and object leaves; an unresolved region is an error, not a
license to generate during export. Read the relevant detailed document before changing a contract.
Update linked documentation together when a decision changes.

The staging test file and root are recorded in [validation evidence](examples/VALIDATION.md). For file operations, use the available
Figma tools and applicable Figma skills; verify API capabilities before implementing an adapter.
The [scenario skill](skills/openclonk-scenarios/SKILL.md) lives in this repository.
