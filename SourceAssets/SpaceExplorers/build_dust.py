"""Export the Meshy globe for the rotating Dust briefing."""
from export_static import export, src
from PIL import Image

dest = src.parents[1] / "SpaceExplorers.ocf/Space.ocd/MissionControl.ocd"
export(src / "Dust.glb", dest, "ExplorerDust", 10, "GraphicsDust.mesh", "Dust.png")
image = Image.open(dest / "Dust.png")
image.thumbnail((1024, 1024))
image.save(dest / "Dust.png", optimize=True)
