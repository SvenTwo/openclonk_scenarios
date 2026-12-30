"""Typeset the large Mission Control captions using the game font.

The script GUI has one text size. Each frame keeps the full caption width
so the first letter stays put as the rest of the name appears.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

repo = Path(__file__).resolve().parents[2]
dest = repo / "SpaceExplorers.ocf/Space.ocd/MissionControl.ocd/MissionTitle.ocd"
font = ImageFont.truetype(str(repo.parent / "openclonk/planet/Graphics.ocg/Endeavour.ttf"), 94)

for name, variant in [("Pelagios V", "Pelagos"), ("Asteroid mining", ""), ("Venos", "Venos"), ("Dust", "Dust")]:
    sheet = Image.new("RGBA", (768, 128 * len(name)))
    draw = ImageDraw.Draw(sheet)
    x = (768 - font.getlength(name) - (len(name) - 1) * 4) / 2
    for index, letter in enumerate(name):
        for row in range(index, len(name)):
            y = row * 128 + 14
            draw.text((x, y + 4), letter, font=font, fill="#061429", stroke_width=5, stroke_fill="#061429")
            draw.text((x, y), letter, font=font, fill="#f1ffff", stroke_width=3, stroke_fill="#0e2c47")
        x += font.getlength(letter) + 4
    sheet.save(dest / f"Graphics{variant}.png", optimize=True)
