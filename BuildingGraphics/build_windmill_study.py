"""Generate the Windmill texture studies from the archived stock UV atlases and ImageGen swatches.

Run with Blender in background mode. The output keeps atlas coordinates, sizes
and alpha channels so it can use the game's existing meshes and sprite facets.
"""

import argparse
from pathlib import Path
import re
import shutil
import sys

import bpy
import numpy as np

PROJECT = Path(__file__).resolve().parent
ARCHIVE = PROJECT / "OriginalTextures"
OUTPUT = PROJECT / "BuildingGraphics.ocs/CollageTextures.ocd"

# Stock effects, cloth cutouts and the Windmill reference retain their source art.
KEEP = {
    "windmill.jpg", "moltenmetal.png", "blade.png",
    "bladespin.png", "overlay.png",
}
SPRITES = {
    "Basement.ocd/Graphics.6.png": "Basement.6",
    "StoneDoor.ocd/Graphics.4.png": "StoneDoor.4",
    "StoneDoor.ocd/GraphicsCracked1.4.png": "StoneDoorCracked1.4",
    "StoneDoor.ocd/GraphicsCracked2.4.png": "StoneDoorCracked2.4",
    "StoneDoor.ocd/GraphicsCracked3.4.png": "StoneDoorCracked3.4",
    "Ladder.ocd/LadderPart.ocd/Graphics.10.png": "Ladder.10",
    "Ladder.ocd/LadderPart.ocd/GraphicsTop.10.png": "LadderTop.10",
    "Ladder.ocd/LadderPart.ocd/GraphicsBottom.10.png": "LadderBottom.10",
    "Elevator.ocd/Case.ocd/Graphics.png": "ElevatorCase",
    "Elevator.ocd/Rope.ocd/Graphics.png": "ElevatorRope",
}
TEXTURE = re.compile(r"(?m)^(\s*texture[ \t]+)(\S+)")
MATERIAL = re.compile(r"(?m)^material[ \t]+(\S+)(?:[ \t]*:[ \t]*(\S+))?")
IMAGE_TYPES = {".png", ".jpg", ".jpeg"}


def read_pixels(path):
    image = bpy.data.images.load(str(path), check_existing=False)
    image.colorspace_settings.name = "Non-Color"
    image.alpha_mode = "STRAIGHT"
    width, height = image.size
    data = np.empty(width * height * 4, dtype=np.float32)
    image.pixels.foreach_get(data)
    bpy.data.images.remove(image)
    return data.reshape(height, width, 4)


def write_pixels(path, data):
    height, width = data.shape[:2]
    image = bpy.data.images.new(path.stem, width=width, height=height, alpha=True)
    image.colorspace_settings.name = "Non-Color"
    image.alpha_mode = "STRAIGHT"
    image.pixels.foreach_set(data.ravel())
    image.filepath_raw = str(path)
    image.file_format = "PNG"
    image.save()
    bpy.data.images.remove(image)


def material_samples():
    sheet = read_pixels(PROJECT / "Studies/Windmill/surface-swatches.png")[:, :, :3]
    height, width = sheet.shape[:2]
    return [
        sheet[int(height * y):int(height * (y + .38)),
              int(width * x):int(width * (x + .38))]
        for y, x in [(.56, .06), (.56, .56), (.06, .06), (.06, .56)]
    ]



def restyle_surfaces(source, rgb, painted, detail, luminance):
    """Use UV island boundaries for surfaces that need a change of material."""
    height, width = luminance.shape
    y, x = np.ogrid[0:height, 0:width]
    x, y = x / width, 1 - y / height  # Atlas coordinates measured from the top.
    r, g, b = rgb.transpose(2, 0, 1)

    wall_regions = {
        "woodencabin.jpg": [(.01, .50, .31, .62), (.34, .45, .70, .63),
                            (.70, .49, .99, .60), (.01, .81, .31, .99)],
        "workshop.jpg": [(.118, .186, .478, .404)],
        "kitchen.png": [(.004, .256, .137, .352), (.43, .206, .627, .305)],
    }
    for left, top, right, bottom in wall_regions.get(source.name.lower(), []):
        region = (x >= left) & (x <= right) & (y >= top) & (y <= bottom)
        # Keep voids dark and use the original shading over the new plaster.
        strength = region * np.clip((luminance - .07) * 9, 0, .94)
        base = np.array([.77, .73, .64])
        relief = np.clip((luminance - .31) * .76, -.28, .17) + .54 * detail
        plaster = base + relief[:, :, None]
        painted = painted * (1 - strength[:, :, None]) + plaster * strength[:, :, None]

    if source.name.lower() == "loom.png":
        # The chartreuse tile islands become fired clay. Keep dark mortar seams.
        roof = np.clip((g - r + .025) * 10, 0, 1) * np.clip((g - b - .095) * 8, 0, 1)
        clay_shading = .49 + .55 * luminance + .21 * detail
        clay = clay_shading[:, :, None] * np.array([.67, .31, .22])
        painted = painted * (1 - roof[:, :, None]) + clay * roof[:, :, None]

    if source.name.lower() == "armory.png":
        # The earth-covered mound shares the Windmill foundation's cooler stone palette.
        mound = (y > .46) * np.clip((g - b - .025) * 9, 0, .93)
        mound *= np.clip((g - .66 * r) * 8, 0, 1)
        stone = (.38 + .54 * luminance + .31 * detail)[:, :, None] * np.array([.85, .85, .83])
        painted = painted * (1 - mound[:, :, None]) + stone * mound[:, :, None]
    return painted

def recolor(source, destination, swatches):
    data = read_pixels(source)
    rgb = data[:, :, :3]
    r, g, b = rgb.transpose(2, 0, 1)
    luminance = .25 * r + .61 * g + .14 * b
    spread = rgb.max(axis=2) - rgb.min(axis=2)

    # Soft material masks preserve the original seams, markings and baked shadows.
    warm = np.clip((r - b - .045) * 5, 0, 1)
    red = np.clip((1.45 * (r - g) - (g - b) - .035) * 4, 0, 1)
    timber = warm * (1 - red)
    plaster = np.clip((luminance - .42) * 2.3, 0, 1) * (1 - spread)
    plaster *= 1 - np.maximum(timber, red)
    stone = np.maximum(0, 1 - timber - red - plaster)
    weights = np.stack([timber, plaster, red, stone], axis=-1)
    weights /= weights.sum(axis=-1, keepdims=True)

    target_colors = np.array([[.42, .28, .17], [.86, .82, .73],
                              [.61, .24, .17], [.47, .47, .44]])
    tint = weights @ target_colors
    tint_luma = tint @ np.array([.25, .61, .14])
    # Slate and rust reduce the saturation of painted accents without removing them.
    target_luma = luminance + (.08 * plaster - .09 * timber - .05 * red)
    target = target_luma[:, :, None] + (tint - tint_luma[:, :, None])
    strength = (.65 + .14 * spread)[:, :, None]
    painted = rgb * (1 - strength) + target * strength

    height, width = data.shape[:2]
    detail = np.zeros((height, width))
    for index, tile in enumerate(swatches):
        samples = tile[
            (np.arange(height)[:, None] * 3) % tile.shape[0],
            (np.arange(width)[None, :] * 3) % tile.shape[1],
        ]
        detail += weights[:, :, index] * (samples.mean(axis=-1) - tile.mean())
    painted += (.58 * detail * np.clip(luminance * 5, 0, 1))[:, :, None]
    painted = restyle_surfaces(source, rgb, painted, detail, luminance)
    data[:, :, :3] = np.clip(painted, 0, 1)
    write_pixels(destination, data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path, help="OpenClonk checkout for refreshing the stock archive")
    parser.add_argument("--style", choices=("study", "guild"), default="study")
    options = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    source_root = options.engine / "planet/Objects.ocd/Structures.ocd"
    if not source_root.is_dir():
        parser.error(f"Stock structures not found at {source_root}")
    for source in sorted(source_root.rglob("*")):
        if source.suffix.lower() not in IMAGE_TYPES | {".material"}:
            continue
        destination = ARCHIVE / source.relative_to(source_root)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)

    if options.style == "guild":
        from runpy import run_path

        guild = run_path(str(PROJECT / "windmill_guild.py"))
        study = PROJECT / "Studies/WindmillGuild"
        sheet = read_pixels(study / "surface-swatches.png")
        swatches = guild["material_samples"](
            sheet,
            read_pixels(study / "aged-bronze.png"),
            read_pixels(ARCHIVE / "Windmill.ocd/Windmill.jpg"),
        )
        prefix = "V2_"
        material_file = "WindmillGuild.material"
        cloth = read_pixels(ARCHIVE / "Flagpole.ocd/SettlementFlagBanner.png")
        guild["flag_overlay"](cloth)
        write_pixels(OUTPUT / "V2_Flagpole_GuildCross.png", cloth)

        def repaint(source, destination):
            pixels = read_pixels(source)
            guild["paint_guild"](source, pixels, swatches)
            write_pixels(destination, pixels)
    else:
        swatches = material_samples()
        prefix = "V1_"
        material_file = "WindmillStudy.material"

        def repaint(source, destination):
            recolor(source, destination, swatches)

    write_variant(prefix, material_file, repaint)


def write_variant(prefix, material_file, repaint):
    output_materials = []
    texture_names = {}

    def replace_texture(match, directory):
        filename = match[2]
        source = next(path for path in sorted(directory.iterdir())
                      if path.name.lower() == filename.lower())
        if source not in texture_names:
            relative = source.relative_to(ARCHIVE).with_suffix("")
            key = "_".join(part.removesuffix(".ocd") for part in relative.parts)
            target = OUTPUT / f"{prefix}{key}.png"
            if filename.lower() in KEEP:
                target = target.with_suffix(source.suffix)
                shutil.copyfile(source, target)
            else:
                repaint(source, target)
            texture_names[source] = target.name
        return match[1] + texture_names[source]

    for material in sorted(ARCHIVE.rglob("*.material")):
        if material.parent.name == "Windmill.ocd":
            continue
        text = material.read_text(encoding="utf-8-sig")
        # Clone complete blocks to retain culling, alpha, blending and animation.
        definitions = list(MATERIAL.finditer(text))
        for index, declaration in enumerate(definitions):
            end = definitions[index + 1].start() if index + 1 < len(definitions) else len(text)
            block = text[declaration.start():end].strip()
            body = block[block.index("{"):]
            name, parent = declaration.groups()
            header = f"material {prefix}{name}"
            if parent:
                header += f" : {prefix}{parent}"
            body = TEXTURE.sub(lambda match: replace_texture(match, material.parent), body)
            if prefix == "V2_" and name == "FlagBanner":
                # Let the native owner tint color the cloth under the uncolored emblem.
                closing = body.index("}") + 1
                overlay = """
            texture_unit
            {
                texture V2_Flagpole_GuildCross.png
                tex_address_mode wrap
                filtering trilinear
                colour_op_ex blend_texture_alpha src_texture src_current
                alpha_op_ex source1 src_current src_texture
            }"""
                body = body[:closing] + overlay + body[closing:]
            output_materials.append(header + "\n" + body)

    for original, name in SPRITES.items():
        repaint(ARCHIVE / original, OUTPUT / f"Graphics{prefix}{name}.png")

    material_text = "\n\n".join(output_materials)
    material_text = "\n".join(line.expandtabs(4).rstrip() for line in material_text.splitlines())
    (OUTPUT / material_file).write_text(
        "// Generated by build_windmill_study.py.\n\n" + material_text + "\n",
        encoding="utf-8",
    )
    print(f"Generated {len(texture_names)} UV textures and {len(SPRITES)} named sprite sheets.")


if __name__ == "__main__":
    main()
