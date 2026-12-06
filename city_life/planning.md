# City Life

[Figma Design — City Life](https://staging.figma.com/design/f3XHkj6LFKNvvpzUaGLwDk?node-id=41-86) → [CityLife.ocs](CityLife.ocs/)

[Generated details layer](https://staging.figma.com/design/f3XHkj6LFKNvvpzUaGLwDk?node-id=54-2) — toggle independently from the original map. See [layer guide](design/DETAILS-LAYER.md).

## Core idea

The player lives in a large castle city and can take different jobs. The initial jobs are **builder**, **miner**, and **castle combat**. Builder work begins directly at an empty construction site. Mining also begins directly by entering the mine and mining. Any restrictions on changing roles or combining them are still to be decided.

## Builder

The player starts builder work by going to an empty construction site in the city and beginning to build. No separate job-selection interaction is required for this builder loop.

Intended loop: find an empty construction site → build a house or other building → finish construction → the buyer arrives → the buyer pays the builder.

### Building sizes and payment

| Building size | Minimum pieces | Payment to the builder |
| --- | ---: | ---: |
| Small | 20 | 10 gold |
| Medium | 50 | 40 gold |
| Big | 70 | 60 gold |

These amounts are payments **received** by the builder, not construction fees. Payment happens after the building is finished: the person buying the building comes to the site and pays the player.

Proposed tier interpretation: use the highest qualifying size once per finished building (20–49 pieces: small; 50–69: medium; 70 or more: big). Do not pay each tier cumulatively as the building grows. A building below 20 pieces does not yet meet the smallest payment threshold. Confirm this tier interpretation when implementing transactions.

Still to define: what counts as one building piece; whether structural or habitability requirements apply; how the player declares a building finished; the building catalogue and construction tools/material costs; buyer identity and arrival behavior; ownership after sale; and how payment is delivered. Unlike the miner's explicitly specified gold drop, the builder's payment delivery method is not yet specified.

The four reserved plots now support a first native-building implementation; see the implementation status below and [playing instructions](PLAYING.md).

## Miner

The player starts mining by going into the mine and mining ores or gems. No separate job-selection interaction is required. The player can then bring the mined goods to a businessman in the city and sell them.

Intended loop: enter the mine → mine and collect ores or gems → bring them to the city businessman → sell them → collect the gold he drops.

### Sale prices

| Resource | Gold paid per item |
| --- | ---: |
| Ruby | 10 |
| Diamond | 20 |
| Iron | 3 |
| Amethyst | 10 |
| Gold nugget | 5 |
| Coal | 2 |

These are the initial specified sale prices. The businessman drops gold when the player sells the goods. For multiple items, the proposed transaction total is quantity multiplied by the listed per-item price, summed across the accepted goods.

Deposits should be clustered in different parts of the mine, with quieter stretches between them. Rising and falling passages, side galleries, and deeper chambers make exploration useful.

The resource names are gameplay requirements. Mapping each resource to existing OpenClonk definitions or new objects remains implementation work, particularly diamond, iron, and gold nuggets. The current map's mineral set is a blockout and does not yet contain every sellable resource.

## Castle combat job

The castles are already present in the city. Hostile NPCs inside them can attack the player. The player clears a castle by defeating all of its enemies.

Intended loop: enter an existing castle → fight its hostile NPCs → collect the gold dropped by defeated enemies → defeat every enemy to clear the castle.

| Castle size | Total gold reward for defeating all enemies |
| --- | ---: |
| Small | 20 gold |
| Medium | 30 gold |
| Big | 50 gold |

Enemies drop gold when killed. The listed amount is the total available from clearing that castle, distributed through enemy drops. The allocation among enemies remains to be defined.

Still to define: enemy types, counts, equipment and AI; how the reward total is divided among enemies (including whether it is concentrated on the last enemy); whether enemies respawn; rules for repeated rewards and multiple players; and how entering or selecting this job works. The diagram's grand citadel has no separately specified reward tier yet; decide whether it counts as a big castle or receives its own rules.

Existing castles remain masonry blockouts, now with hostile native Clonks, gold drops, and castle-clear tracking.

## Businessman and gold exchange

The businessman buys ore from the player. After a successful sale, he **drops gold into the world** for the player to collect.

Proposed transaction requirements:

- Identify the accepted ore and quantity before the sale.
- Consume only the ore that was sold.
- Drop the corresponding gold once, near the businessman, in a reachable location.
- Reject unsupported goods without consuming them or paying gold.

Still to define: the businessman object and location, interaction controls, partial-stack sales, and whether dropped gold is reserved for the seller. The initial accepted resources and their prices are specified in the miner table above. “Gold” may mean existing Gold objects or a new currency object; that choice is open.

## Map support

The current map reserves four open building plots among twelve retained castle blockouts. The underground route rises and falls, with branches and loops linking separate coal, ore, firestone, and gold provinces. Castles, distant skyscrapers, enemies, and custom objects will receive their final definitions later.

## Implementation status

The unpacked scenario now includes the terrain, traversable castle masonry, four construction plots with supplies, connected caves, clustered ruby/amethyst/ore/coal/gold deposits, starting equipment, merchant sales, hostile castle guards, and dropped gold payments.

The first builder implementation uses existing cabin/windmill/workshop definitions with 20/50/70 construction material units, paying 10/40/60 gold. This is a provisional interpretation of “pieces”; free-form architectural block counting remains future work. Each plot supports one sale. Buyers approach the completed building and drop payment.

Small/medium/large castles have 2/3/5 sword-and-shield guards, paying 10 gold each on death. The grand citadel currently uses the large tier. No guard respawning or job-selection requirement is imposed. The businessman buys all supported carried goods at the prices above; iron maps to native Ore. Diamonds and custom skyline objects are omitted. Mined nuggets and payment coins are distinguished so payments cannot be resold.

See [PLAYING.md](PLAYING.md) for controls, native object mappings, rebuild commands, test coverage and remaining limitations. These choices implement an initial playable version; earlier open questions above remain design questions for the fuller system.
