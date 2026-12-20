# Building Graphics

An OpenClonk scenario for comparing stock building graphics with scenario-local texture studies. The default three earth shelves show 18 core buildings. The optional fourth shelf adds the remaining seven top-level definitions in `Objects.ocd/Structures.ocd`. Each pair has its own spacing so the left and right buildings sit close together. Both sides use the same camera, lighting and capture frame. The Windmill stays stock as the visual reference.

## Capture

Run from this directory with Python 3 and a graphical OpenClonk build from the sibling `openclonk` checkout.

```sh
python capture.py
python capture.py --left 0 --right 2
```

The first command writes [original-vs-windmill.png](screenshots/original-vs-windmill.png). The second writes [original-vs-windmill-guild.png](screenshots/original-vs-windmill-guild.png). Use `--left 1 --right 2` for the [first study next to Windmill Guild](screenshots/windmill-vs-windmill-guild.png). Use `--show-extra-buildings` to include the fourth row and append `-all-buildings` to the filename. Use `--out PATH` to write the screenshot to another folder. Use `--repo PATH` or `OPENCLONK_REPO` to select another checkout and `--engine PATH` to select its executable. The capture uses the hidden renderer, seed 42 and frame 20. Each launch uses a fresh configuration and player.

For an interactive launch, choose **Left textures** and **Right textures** in the scenario parameters. Each setting accepts `0` for the original textures, `1` for the Windmill study, and `2` for Windmill Guild. The defaults are original on the left and Windmill on the right. Enable **Extra buildings** in the scenario settings or pass `--scenpar=ShowExtraBuildings=1` to include the bridge, hatch, stone door, basement, ladder, idol and construction site. To pass both values directly to OpenClonk, use `--scenpar=LeftTextures=0 --scenpar=RightTextures=1`.

## Assets

- [OriginalTextures](OriginalTextures) archives the 57 stock raster assets under their original paths, including sprite sheets, effect maps and masks. It also carries the stock Ogre material definitions for reference.
- [CollageTextures.ocd](BuildingGraphics.ocs/CollageTextures.ocd) contains the texture studies as local Ogre materials and named sprite sheets. The Windmill study uses dark timber, warm limewash, brick-red terracotta and cool stone. Its new surface detail follows the existing UV layouts and sprite alpha.
- [Windmill study source](Studies/Windmill) and [Windmill Guild source](Studies/WindmillGuild) contain their ImageGen swatches and prompts.

To regenerate the textures from the source art, run Blender and its bundled NumPy from this directory. Add `--style guild` after the checkout path to build variant 2.

```sh
blender --background --factory-startup --python-exit-code 1 --python build_windmill_study.py -- /path/to/openclonk
```

See [the scenario agent rules](BuildingGraphics.ocs/AGENTS.md) for adding a new variant.
