# Building Graphics scenario

Keep the unpacked scenario and its original comparison usable. Use the engine repository's `tools/scenario-authoring/AGENTS.md` for native authoring and testing. Keep the earth shelves, sample positions, sky, seed and capture frame consistent when the task only changes textures.

## Add a texture variant

1. Pick an unused positive integer and add an option with that value to both `LeftTextures` and `RightTextures` in `ParameterDefs.txt`. Use `0` for the stock reference.
2. Find the source texture and Ogre material in `../OriginalTextures`. For a mesh, query the live material at each submesh with `GetMeshMaterial(index)` when the material script or mesh name is ambiguous. Carry over the original UV layout, alpha and material pass settings. Keep visual details that identify the structure, such as tools, glazing and metal fittings.
3. Put the new maps and an Ogre `.material` file in `CollageTextures.ocd`. Name replacement materials `V<number>_<stock material name>`. Give new texture files unique names that begin with the same variant prefix. For sprite textures, use a named sheet such as `GraphicsV2_Basement.6.png` and keep the stock sheet dimensions, frames and scale suffix.
4. Add a case to `CollageVariant()` in `System.ocg/Variants.c`. List the stock mesh material names the study supplies. Add sprite keys using the definition ID, with the sheet name after the variant prefix as the value. Use an empty list or proplist for untouched graphics. Enable `ladders` only if you also supply `Ladder`, `LadderTop` and `LadderBottom` sheets. Leave the Windmill stock if it is serving as the reference.
5. Add a name to `CAPTURE_NAMES` in `../capture.py` if the screenshot filename should use the variant's name. The script accepts its numeric value on either side. A failed material or sprite assignment stops the capture with an engine error.

## Verify and capture

From the project directory above this scenario, run `python capture.py --left 0 --right 2`, replacing `2` with the new value. Run `python capture.py` to refresh `screenshots/original-vs-windmill.png`. Use `--engine` or `--repo` when the default build is elsewhere. The capture uses `--scenpar=LeftTextures=<number>` and `--scenpar=RightTextures=<number>` and saves one full-landscape screenshot. The fourth shelf is hidden by default. Run `python capture.py --left 0 --right 2 --show-extra-buildings` to test the fourth shelf via `ShowExtraBuildings=1`.

Inspect the saved PNG. Check the labels and the spacing within each pair, compare the targeted surfaces with stock, and check for missing meshes, lost transparency and texture seams. If a sample is moved or renamed, update the corresponding row label graphic in `CatalogLabels.ocd`.
