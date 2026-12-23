"""Build the rotating Mission Control globe from the Meshy source."""
from export_static import src, export

dest = src.parents[1] / "SpaceExplorers.ocf/Space.ocd/MissionControl.ocd"
export(src / "Asteroid.glb", dest, "ExplorerAsteroid", 10, "Graphics.mesh", "Asteroid.png")
