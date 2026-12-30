"""Convert the Venos Meshy assets using the shared OpenClonk exporter."""
from shutil import copyfile
from PIL import Image
from export_static import src, export

folder = src.parents[1] / "SpaceExplorers.ocf"
# Use the shared V1 material and texture with its narrower construction footprint.
copyfile(folder / "Space.ocd/Lander.ocd/GraphicsV1.mesh", folder / "Venos.ocs/Rocket.ocd/Graphics.mesh")
for name, dest, mesh, height, width in [
    ("Venos", folder / "Space.ocd/MissionControl.ocd", "GraphicsVenos.mesh", 10, None),
    ("Workshop", folder / "Space.ocd/OrbitalWorkshop.ocd", "Graphics.mesh", 50, 78),
    ("Foundry", folder / "Space.ocd/OrbitalFoundry.ocd", "Graphics.mesh", 52, 37),
    ("AshWillow", folder / "Space.ocd/AshWillow.ocd", "Graphics.mesh", 54, None),
    ("AshWillowB", folder / "Space.ocd/AshWillow.ocd", "GraphicsB.mesh", 54, None),
]:
    texture = name + ".png"
    crown = None
    if name == "AshWillow":
        crown = (src / "AshWillowB.glb", "ExplorerAshWillowB", 0.92, 1)
    if name == "AshWillowB":
        crown = (src / "AshWillow.glb", "ExplorerAshWillow", 0.88, -1)
    export(src / (name + ".glb"), dest, "Explorer" + name, height, mesh, texture,
           extra_crown=crown, width=width)
    image = Image.open(dest / texture)
    image.thumbnail((1024, 1024))
    image.save(dest / texture)
