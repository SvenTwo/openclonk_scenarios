"""Convert both lunar modules and extract V2 player stripes."""
from io import BytesIO
from PIL import Image
import numpy as np
from export_static import src, export

dest = src.parents[1] / "SpaceExplorers.ocf/Space.ocd/Lander.ocd"


def lander(version, material, mesh_file, texture_file):
    texture = export(src / f"LanderV{version}.glb", dest, material, 62, mesh_file, texture_file)
    if version == 2:
        # Pack the chroma key from the GLB into OpenClonk's owner overlay.
        rgb = np.asarray(Image.open(BytesIO(texture)).convert("RGB"), dtype=np.int16)
        r, g, b = rgb.transpose(2, 0, 1)
        coverage = np.clip((np.minimum(r, b) - g - 10) * 7, 0, 255)
        intensity = np.where(coverage > 0, np.minimum(np.maximum(r, b) + 30, 255), 255)
        overlay = np.stack([intensity]*3 + [coverage], axis=2)
        Image.fromarray(overlay.astype(np.uint8)).save(dest / "Stripes.png")


lander(1, "ExplorerLander", "GraphicsV1.mesh", "Lander.jpg")
lander(2, "ExplorerLanderV2", "Graphics.mesh", "LanderV2.jpg")
