# Playing City Life

Open the unpacked [CityLife.ocs](CityLife.ocs/) with an existing player:

```sh
python3 tools/agentic-editing/skills/openclonk-scenarios/scripts/launch.py \
  city_life/CityLife.ocs --mode play \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp"
```

You start near the western coast with a shovel, pickaxe, hammer, sword, and grapple bow. Use the game's configured movement, interaction and inventory controls. This is a single-player sandbox; there is no victory screen. Save/reload persistence of job state has not been implemented or tested.

- **Miner:** explore the connected underground passages. Use the pickaxe on mineral deposits and collect resources. Interact with the blue businessman near the starting area and choose “Sell carried resources.” Ruby and amethyst pay 10 each, iron ore 3, gold nuggets 5, coal 2. The sale consumes all supported carried goods; unsupported items remain. Diamonds are omitted because no native Diamond definition exists.
- **Builder:** visit one of the four open plots. Each has a supply chest. Use the hammer's normal construction menu, place a cabin, windmill or tools workshop wholly inside the plot, and supply its required materials. Native construction completion triggers a buyer who walks over and drops payment. One building can be sold per plot.
- **Castle combat:** enter the street-level passages through the castles and fight red guards. Small castles have 2 guards, medium 3, large 5, each dropping 10 gold. The grand citadel uses the large tier. Guards do not respawn.

Dropped payments use existing gold nuggets marked as currency: collecting one adds 1 to player wealth. Mined nuggets remain resources worth 5 each. Payment coins cannot be sold back to the businessman.

## Provisional builder interpretation

“Pieces” currently means construction material units, rather than individually placed architectural blocks. This lets the scenario use native objects while a custom house-building system is deferred.

| Native building | Materials | Pieces | Payment |
| --- | --- | ---: | ---: |
| Wooden cabin | 12 wood, 8 rock | 20 | 10 |
| Windmill | 25 wood, 15 rock, 10 metal | 50 | 40 |
| Tools workshop | 30 wood, 20 rock, 20 metal | 70 | 60 |

## Rebuild and test

`python3 city_life/build.py` regenerates the unpacked scenario from `design/world.json`, then installs `gameplay/Jobs.c` and `gameplay/System.ocg`. Edit these source files; generated scenario edits are protected against overwrite. `--gameplay-only` updates scripts without recompiling the landscape.

The earlier Figma snapshot remains a record of the diagram before the added ruby/amethyst material choices; the current local source is `design/world.json`. Figma source imports remain supported with `--source`.

```sh
python3 city_life/test_gameplay.py \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp" \
  --output city_life/evidence/my-new-test
```

The test runs an isolated scenario copy in the actual graphical engine. It checks sales and duplicate-sale prevention, coin collection, guard death rewards, completion callback acceptance, duplicate completion rejection and buyer arrival/payment for all three building tiers. It does not simulate the mouse-driven hammer UI or manually play a whole mining expedition.
