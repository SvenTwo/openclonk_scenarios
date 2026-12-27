"""Build the rotating Mission Control globes from their Meshy sources."""
from export_static import src, export

dest = src.parents[1] / "SpaceExplorers.ocf/Space.ocd/MissionControl.ocd"
export(src / "Asteroid.glb", dest, "ExplorerAsteroid", 10, "Graphics.mesh", "Asteroid.png")
export(src / "Pelagos.glb", dest, "ExplorerPelagos", 10, "GraphicsPelagos.mesh", "Pelagos.png", polar_material="ExplorerIce", cloud_material="ExplorerClouds")
