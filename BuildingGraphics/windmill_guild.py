"""UV painting recipes for the Windmill Guild texture study."""

import numpy as np


SWATCH_CELLS = {"plaster": (0, 0), "oak": (0, 1), "tile": (0, 2), "stone": (1, 0), "linen": (1, 2)}
PALETTE = {
    "plaster": (.96, .88, .73),
    "oak": (.29, .17, .105),
    "tile": (.84, .27, .14),
    "stone": (.47, .53, .56),
    "bronze": (.66, .43, .24),
    "linen": (.96, .80, .55),
}

# UV rectangles are normalized and measured from the top-left of the stock atlas.
# Recipes run in order, so painted roofs and metal can overlap a broad body pass.
REGIONS = {
    "woodencabin.jpg": [
        ("tile", (.40, .015, .99, .35)), ("tile", (.035, .275, .327, .497)),
        ("braced", (.010, .50, .316, .627)), ("braced", (.337, .42, .70, .631)),
        ("braced", (.70, .485, .993, .606)), ("braced", (.01, .81, .31, .994)),
        ("stone", (.01, .68, .98, .796)),
    ],
    "workshop.jpg": [
        ("braced", (.117, .185, .484, .405)), ("tile", (.514, .336, .983, .536)),
        ("plaster", (.49, .909, .99, .99)), ("bronze", (.30, .681, .445, .928)),
        ("tile", (.014, .006, .534, .189)),
    ],
    "kitchen.png": [
        ("braced", (.065, .226, .253, .357)), ("braced", (.43, .207, .634, .309)),
        ("braced", (.632, .202, .791, .606)), ("braced", (.81, .261, .998, .602)),
        ("tile", (.006, .11, .344, .225)), ("tile", (.417, .139, .787, .206)),
        ("stone", (.33, .73, .581, .983)),
    ],
    "armory.png": [
        ("plaster", (.006, .098, .335, .293)), ("braced", (.555, .251, .83, .462)),
        ("tile", (.55, .018, .785, .225)),
    ],
    "foundry.jpg": [
        ("plaster", (.005, .18, .82, .439)), ("tile", (.88, .025, .992, .734)),
        ("bronze", (.514, .529, .85, .813)), ("stone", (.005, .583, .33, .968)),
    ],
    "shipyard.jpg": [
        ("bronze", (.007, .005, .236, .393)), ("bronze", (.295, .02, .684, .193)),
        ("plaster", (.649, .223, .989, .354)), ("tile", (.585, .372, .997, .556)),
    ],
    "shipyarddoor.png": [("braced", (0, 0, 1, 1))],
    "sawmill.jpg": [
        ("plaster", (.005, .36, .301, .492)), ("bronze", (.675, .002, .994, .513)),
        ("bronze", (.361, .24, .509, .49)), ("braced", (.387, .543, .661, .793)),
    ],
    "chemtex.png": [
        ("ochre", (.007, .005, .994, .108)), ("tile", (.176, .33, .452, .50)),
        ("plaster", (.002, .447, .468, .996)), ("bronze", (.454, .785, .655, .996)),
    ],
    "inventormain.png": [
        ("tile", (.529, .136, .841, .523)), ("braced", (.006, .77, .374, .997)),
        ("stone", (.362, .791, .504, .997)), ("bronze", (.64, .553, .855, .802)),
    ],
    "inventortelescope.png": [("bronze", (.008, .185, .961, .691))],
    "loom.png": [("oak", (.135, .064, .753, .335))],
    "windgenerator.jpg": [
        ("oak", (.005, .475, .492, .994)), ("sail", (.502, .448, .999, .783)),
    ],
    "steam.jpg": [
        ("bronze", (.225, .337, .722, .664)), ("stone", (.006, .689, .694, .993)),
        ("stone", (.007, .345, .217, .661)),
    ],
    "elevator.jpg": [
        ("plaster", (.006, .012, .163, .984)), ("oak", (.163, .021, .245, .952)),
        ("bronze", (.471, .005, .994, .237)), ("bronze", (.469, .65, .876, .992)),
    ],
    "pumpjack.png": [("bronze", (0, 0, 1, 1))],
    "compensator.png": [("bronze", (.005, .015, .688, .478))],
    "defaultchest_uv.jpg": [("bronze", (0, 0, 1, 1))],
    "hatch.png": [("tile", (.235, .385, .917, .831))],
    "hatch2.png": [("tile", (0, 0, 1, 1))],
    "conssigntex.png": [("tile", (.008, .137, .994, .696))],
    "goldidol_uv.jpg": [("plaster", (0, 0, 1, 1)), ("linen", (.425, .665, .965, .797))],
}


def material_samples(sheet, bronze):
    """Crop the atlas cells and sample the dedicated bronze texture."""
    height, width = sheet.shape[:2]
    cells = {}
    for surface, (row, column) in SWATCH_CELLS.items():
        y0, y1 = (row + .045) / 2, (row + .955) / 2
        x0, x1 = (column + .045) / 3, (column + .955) / 3
        cell = sheet[int(height * y0):int(height * y1), int(width * x0):int(width * x1), :3]
        cells[surface] = cell - cell.mean(axis=(0, 1))
    bronze = bronze[:, :, :3]
    cells["bronze"] = bronze - bronze.mean(axis=(0, 1))
    return cells


def paint_guild(source, data, samples):
    """Replace selected surfaces while retaining the stock UVs and alpha."""
    rgb = data[:, :, :3].copy()
    r, g, b = rgb.transpose(2, 0, 1)
    luma = .25 * r + .61 * g + .14 * b
    height, width = luma.shape
    y, x = np.ogrid[0:height, 0:width]
    x = (x + .5) / width
    y = 1 - (y + .5) / height
    visible = np.clip((luma - .025) * 13, 0, 1)
    painted = rgb.copy()
    name = source.name.lower()

    def paint(surface, mask, u, v, opacity=1):
        tile = samples[surface]
        shade = np.clip(.46 + .93 * luma, .42, 1.24)
        detail = tile[(np.clip(v, 0, .999) * tile.shape[0]).astype(int),
                      (np.clip(u, 0, .999) * tile.shape[1]).astype(int)]
        if surface in ("tile", "stone"):
            # Preserve the original island's seams as shading over the new material.
            detail *= .57
        color = shade[:, :, None] * np.array(PALETTE[surface]) + detail * .79
        mix = (mask * visible * opacity)[:, :, None]
        painted[:] = painted * (1 - mix) + np.clip(color, 0, 1) * mix

    # The base pass unifies common hardware and dark timber across the catalog.
    warm = np.clip((r - b - .06) * 5, 0, 1)
    red = np.clip((r - g - .055) * 5, 0, 1)
    metal = np.clip((luma - .16) * 2.5, 0, .82) * (1 - warm)
    paint("stone", metal, x, y, .56)
    paint("oak", warm * (1 - red), x, y, .63)
    paint("tile", red, x, y, .54)

    if name == "kitchen.png":
        # Bring out the main framework. Dry oak, painted trim, and bright panels
        # should still read as separate materials under the mesh's baked shadows.
        redwood = np.clip((r - g - .03) * 7, 0, 1)
        paint("plaster", warm * (1 - redwood), x, y, .85)
        paint("tile", redwood, x, y, .95)

    for surface, (left, top, right, bottom) in REGIONS.get(name, ()):
        u, v = (x - left) / (right - left), (y - top) / (bottom - top)
        mask = (u >= 0) & (u < 1) & (v >= 0) & (v < 1)
        if surface == "braced":
            paint("plaster", mask, u, v)
            frame = (u < .055) | (u > .945) | (v < .085) | (v > .915)
            brace = (np.abs(u - v) < .043) | (np.abs(u + v - 1) < .043)
            paint("oak", mask & (frame | brace), u, v)
        elif surface == "sail":
            # Broad sail bands survive the small in-game mesh and its animation.
            paint("linen", mask, u, v)
            paint("tile", mask & ((v < .24) | (v > .76)), u, v)
        elif surface == "ochre":
            paint("linen", mask, u, v, .75)
        else:
            # Retain the red pump controls and steel edges as distinct accents.
            if name == "pumpjack.png":
                mask = mask * (1 - red)
            paint(surface, mask, u, v, .95)

    if name == "armory.png":
        moss = (y > .46) * np.clip((g - b - .025) * 10, 0, 1)
        moss *= np.clip((g - .68 * r) * 8, 0, 1)
        paint("stone", moss, x, (y - .46) / .54)
    if name == "loom.png":
        green = np.clip((g - r + .025) * 10, 0, 1) * np.clip((g - b - .095) * 8, 0, 1)
        paint("tile", green, x * 2 % 1, y * 2 % 1)
        pale = np.clip((luma - .55) * 4, 0, 1) * (1 - green)
        paint("linen", pale, x, y, .8)
    if name == "defaultchest_uv.jpg":
        band = np.clip((b - r + .07) * 9, 0, 1) * np.clip((luma - .23) * 5, 0, 1)
        paint("linen", band, x, y)
    if source.parent.name == "LadderPart.ocd":
        paint("bronze", np.ones_like(luma), x, y)
    if name in ("settlementflagbanner.png", "neutralflagbanner.png"):
        paint("tile", np.ones_like(luma), x, y)
        # Four cream sails around a small pivot, with a narrow woven border.
        u, v = x - .5, y - .5
        for _ in range(4):
            sail = (v < -.04) & (v > -.29) & (u > -.035) & (u < .15) & (u < .19 + v * .23)
            paint("linen", sail, x, y)
            u, v = -v, u
        pivot = (x - .5) ** 2 + (y - .5) ** 2 < .065 ** 2
        trim = (y < .055) | (y > .945)
        paint("linen", pivot | trim, x, y)
    if source.parent.name == "StoneDoor.ocd" or source.parent.name == "Basement.ocd":
        paint("stone", np.ones_like(luma), x, y)

    data[:, :, :3] = np.clip(painted, 0, 1)
