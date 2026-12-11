# Windmill material study

Reference image `OriginalTextures/Windmill.ocd/Windmill.jpg` in the project. The built-in ImageGen tool generated [surface-swatches.png](surface-swatches.png). The build script samples these swatches, regrades the stock UV atlases and applies local paint changes to selected UV islands. The game's stock geometry determines every silhouette.

## ImageGen prompt

Use case: stylized-concept. Generate one square game albedo material swatch sheet for retexturing an existing low-poly building lineup to match the supplied Windmill UV atlas (style reference only). Exact 2 by 2 grid of equal, edge-to-edge square swatches. Top left dark muted hand-hewn brown timber with very fine directional grain, without any plank seams. Top right warm ivory limewashed rough plaster, fine stipple and trowel marks. Bottom left muted iron-oxide brick-red worn terracotta, close-up flat surface without tile seams. Bottom right cool charcoal-grey worn fieldstone, close-up fine mottling, no stone seams. Even flat illumination, no shadows, no lettering, no borders, no objects, no highlights, no gutters. Medium-low contrast in each swatch, craftsman-painted matte materials, cohesive Windmill palette. Swatches will be sampled for fine surface detail over existing UV atlases, so no major pattern or large shapes.
