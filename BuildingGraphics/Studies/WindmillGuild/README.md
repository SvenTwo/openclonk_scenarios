# Windmill Guild

Variant 2 uses the stock Windmill's limewash, exposed timber, red roof and canvas as a reference. The study features ivory limewash between exposed oak beams, red terracotta roofs, striped sails, aged-bronze machinery, and a cream sail cross over the native player-colored flag. This iteration restores stock machinery on the Chemical Lab, Steam Engine, Elevator and Pump, with local changes to wood or stone on each building. The original Windmill serves as a reference inside the collage.

[Surface swatches](surface-swatches.png) were generated with the built-in ImageGen tool, using the project's `OriginalTextures/Windmill.ocd/Windmill.jpg` as the material reference. The machinery uses a separate [aged-bronze swatch](aged-bronze.png) generated from the same Windmill reference. The recipes in `../../windmill_guild.py` paint selected UV islands and preserve the original mesh and sprite layouts.

## Rebuild and capture

Run from the Building Graphics project directory.

```sh
blender --background --factory-startup --python-exit-code 1 --python build_windmill_study.py -- /path/to/openclonk --style guild
python capture.py --left 0 --right 2
python capture.py --left 1 --right 2
```

## ImageGen prompt for the original swatch atlas

Use case: stylized-concept. Generate a game texture swatch atlas for an expressive hand-painted village building retexture. Input 1 is the original game Windmill UV atlas, material style reference only. Produce an exact edge-to-edge 3-column by 2-row grid in a 3:2 landscape image, six roughly square cells, with no margins, no borders, and no words. Top row left to right: sunlit ivory limewash with large trowel marks and scattered chipped edges; deeply weathered near-black oak with long bold grain and saw marks; saturated warm terracotta fish-scale shingles with distinct rows and silhouetted overlapping tile seams. Bottom row left to right: charcoal and blue-gray irregular fieldstone blocks with hand-painted light edges and mortar; weathered turquoise verdigris panels with softly mottled patina and touches of exposed copper, no rivets or seams; coarse honey-colored linen canvas with bold woven fibers. Orthographic flat diffuse material, zero perspective or directional drop shadow, no objects, no drawings overlaid, no text. Match the folk craft of the supplied Windmill texture but exaggerate contrast and hand-painted brushwork for small on-screen buildings.


## ImageGen prompt for the aged-bronze swatch

Use case: stylized-concept. Create one square hand-painted diffuse texture swatch of dark aged hammered bronze for tiny machinery in a timber-framed windmill village. Use the supplied Windmill UV atlas only as a reference for its stylized material finish. Dominant warm smoked chestnut brown and umber, gently worn honey-bronze high spots and muted copper flecks, softly mottled cast-metal grain. Cohesive alongside dark oak, ivory limewash and deep red terracotta. Broad readable tonal variation within a restrained palette. Flat orthographic albedo under diffuse even illumination. Edge-to-edge seamless-looking continuous surface, no borders, lettering, silhouettes, rivets, seams, plates, or reflections. Use strictly warm metallic colors, with no teal, turquoise, blue, or green patina.
