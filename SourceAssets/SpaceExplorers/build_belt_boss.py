"""Rebuild the Maw from its textured Meshy source (BeltBoss.png concept)."""
from export_static import export, src

dest = src.parents[1] / "SpaceExplorers.ocf/AsteroidBelt.ocs/BeltBoss.ocd"
export(src / "BeltBoss.glb", dest, "BeltMaw", 168, "Graphics.mesh", "Maw.png")
