# Environment and building object export

The compiler exports verified object definition IDs with explicit positions, anchors, properties,
contents, and a small typed setup interface. The catalog is a discovery aid, not executable script.
Documentation examples containing placeholders are never copied into setup automatically.

## Definitions and setup

`definition_groups` defaults to `["Objects.ocd"]`. A scenario can explicitly include
`"Decoration.ocd"` as well. The compiler only resolves IDs from these selected groups and writes
matching `DefinitionN` settings; it does not accept arbitrary resource paths.

Existing properties map to `SetR`, `SetCon`, `SetClrModulation`, and `SetName`. Dimensions are
not inferred from Figma icon bounds: use a verified definition-specific setup method where available.

```json
{
  "id": "cave-sign",
  "kind": "object",
  "definition": "StoneSign",
  "anchor": "origin",
  "position": [700, 280],
  "setup": [{"method": "SetInscription", "args": ["Gold workings below"]}]
}
```

`setup` is an ordered list of `{method,args}` records, limited to 16 calls. Methods and argument
counts/types/ranges are validated against a closed definition-specific whitelist in
[compiler.py](../ocworld/compiler.py). Unknown methods, raw script, expressions, and placeholder
arguments fail validation. Setup runs after normal properties and before contents/dialogues.

Supported families include:

| Definitions | Setup |
| --- | --- |
| Flower | SetSkin 0..3; SetSeedChance 0..100 |
| Fern, Mushroom, Seaweed | SetSeedChance 0..100 |
| Rock | SetGraphics with base empty string or variants 1..9 |
| Branch, Trunk | AdjustOrientation and AdjustPosition |
| Vine, Coral | AdjustPosition |
| MetalLadder | SetLength with 2..256 segments and extension direction -1, 0, or 1 |
| StoneDoor | SetAutoControl with concrete team number |
| Elevator | CreateShaft, SetCasePosition, SetNoPowerNeed |
| MovingBrick | SetSize, SetMoveSpeed, MoveHorizontal, MoveVertical |
| Deco_TunnelSupport | Extend 0..100 |
| EnvPack_Guidepost, EnvPack_Guidepost2, StoneSign, WoodenSign | SetInscription |
| EnvPack_Candle, EnvPack_CandleSmall, EnvPack_Lantern | SetOn boolean |
| Torch / Lantern / Flagpole / Squid | AttachToWall / TurnOn, TurnOff / SetNeutral / SetFriendly |
| Time | SetTime in minutes 0..1439; SetCycleSpeed 0..3600, with zero freezing the cycle |
| Cloud | SetPrecipitation using Water, Snow, or Ashes and amount 0..100; SetInsertMaterial boolean |

Sources are the definitions' checked-in Script.c files under `planet/Objects.ocd` and
`planet/Decoration.ocd`. Factory-only helpers such as CreateWaterfall are not implemented by
pretending ordinary CreateObject initializes the effect. Object-reference setup calls such as
AttachToTree are also outside this interface until a validated reference phase is implemented.

## Placement and native chunks

Material raster checks validate generated, unmodified placements before export:
- Surface: supported contact offsets and a clear footprint above the anchor.
- Buried: the final foreground material belongs to the declared allowed host list.
- Water: Water-filled clearance, and solid-floor support for bottom-anchored plants.
- Ceiling: solid ceiling above the anchor, with open clearance extending downward.
- Air: an open Sky/Tunnel footprint around the origin.

Authored, pinned, and overridden placements are preserved. Wall-mode ecological placement is not
implemented and is rejected instead of guessing a direction or attachment API.

These are checks against the low-resolution map, not an assertion that native chunk edges equal
vector boundaries. Native material chunk rendering remains enabled. For unmodified generated nodes
marked `_placement.ecology=true`, surface/ceiling/water-floor placements additionally emit a bounded
local search in C4Script against the actual expanded landscape before creating the object.
The search uses actual solidity/liquid/material queries and the declared support/clearance footprint.
It first refines the accepted x coordinate, then searches neighboring x positions up to 16 pixels away (bounded by the declared lateral search and region bounds). Vertical refinement is limited to four map pixels, at least 16 landscape pixels, and never exceeds the declared detailing search; upward wins vertical ties. It records both resolved x and y coordinates. Single-contact vegetation requires
exact surface support; multi-contact structures allow at most two map pixels of edge variation.
For tree definitions only, an explicit root margin of at most 12 pixels (also bounded by one quarter
of clearance height) permits shallow terrain beside the base: trunk-center clearance is still checked
all the way to ground, and crown clearance resumes above that margin. This does not permit an embedded
trunk or obstructed canopy. Grass has a separate allowance of at most three pixels (also bounded by half its clearance height): its DefCore has one center collision vertex at y=1, and its native Place implementation checks center Sky/Earth three pixels apart while drawing the blades behind the landscape. Its center and upper blades remain checked. BigRock alone may declare ground relief up to 20 pixels (also bounded by half its height): its native DefCore has center collision vertices at y=0 and y=3, so the lower corners of its rectangular visual bounds are not a solid collision footprint. Its center and upper body remain fully checked; this is not a blanket clearance exemption for other props. No valid anchor is a visible initialization error, not a floating object fallback.

Resolved positions appear in `OCWORLD_PLACED` log lines. Cloud.Initialize deliberately moves a low
cloud upward until it has sufficient sky depth (see Objects.ocd/Environment.ocd/Cloud.ocd/Script.c).
For Cloud only, initialization permits upward Y adjustment while requiring exact X, an in-world Y,
and actual Sky material at the resulting origin. Its final position is logged as
`OCWORLD_CONSTRUCTOR_POSITION`. Other origin-anchored objects retain the exact initial Y assertion. Stalactites are placed two pixels into the
ceiling, matching their native factory; other ceiling objects use the air-side anchor and optional
verified adjustment setup. Native definition callbacks can still change position, grow, or spawn
subparts. Such behavior must be assessed in the game, not inferred from the planned manifest.

## Optional survival evidence

A showcase/test world can set `validation.survival_frames` (for example 45). Zero or absence disables
this check, so ordinary gameplay does not fail when a player intentionally removes objects.
With validation enabled, generated code retains the original object handles and checks them after
the requested number of simulation frames. It logs per-definition initial/current counts followed
by `OCWORLD_SURVIVAL_VERIFIED`. Counts alone do not pass the check: original required handles must
still exist, so a newly spawned replacement cannot conceal a removed specimen.

`expect_survival:false` exempts an intentionally transient controller from the handle assertion;
this requires an explicit source decision, not an automatic exemption when a test fails. The smoke
runner requires the survival marker when the export manifest enables validation. Use a frame value
below the smoke capture/exit frames (capture at 60, exit five frames later).
