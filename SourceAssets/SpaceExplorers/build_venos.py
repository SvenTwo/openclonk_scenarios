"""Convert the Venos Meshy assets using the shared OpenClonk exporter."""
from shutil import copyfile
from PIL import Image
from export_static import src, export

folder = src.parents[1] / "SpaceExplorers.ocf"
# Use the shared V1 material and texture with its narrower construction footprint.
copyfile(folder / "Space.ocd/Lander.ocd/GraphicsV1.mesh", folder / "Venos.ocs/Rocket.ocd/Graphics.mesh")
for name, dest, mesh, height in [
    ("Venos", folder / "Space.ocd/MissionControl.ocd", "GraphicsVenos.mesh", 10),
    ("Workshop", folder / "Venos.ocs/Workshop.ocd", "Graphics.mesh", 50),
    ("Foundry", folder / "Venos.ocs/Foundry.ocd", "Graphics.mesh", 52),
]:
    texture = name + ".png"
    export(src / (name + ".glb"), dest, "Explorer" + name, height, mesh, texture)
    image = Image.open(dest / texture)
    image.thumbnail((1024, 1024))
    image.save(dest / texture)
