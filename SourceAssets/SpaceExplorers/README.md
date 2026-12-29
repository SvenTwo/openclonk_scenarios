# Space Explorers

The missions in `SpaceExplorers.ocf` load the shared definitions in `Space.ocd`. The shuttle keeps its manual asteroid flight. Pelagios V adds its guided landing and recovery mission via `System.ocg/SurveyShuttle.c`. All three missions open Mission Control.

## Mission Control

Launch from the briefing with the shuttle on Asteroid mining or Lander V2 on Pelagios V. Customize Lander opens a shared draft. OK applies it and Cancel discards it.

Choose the assisted shuttle (1200 kg), compact V1 (650 kg), wide V2 (900 kg) or Base (1200 kg). Click supplies to load a batch or cargo to unload one. The gauge counts the definition mass of every item in the hold. Personal gear travels separately. Switching craft keeps the manifest, so unload any excess before launching.

The crew shares one manifest. Launch holds the planet in view for one second, then zooms toward the craft over two seconds. The first player takes control at GO. Flight locks the view to 800 px in clear air, eases from 700 to 400 px throughout the upper clouds and holds 400 px in the lower clouds. On landing, the view starts at 800 px and can widen to 1000 px. For Pelagios V, keep a hammer, wood, metal, pipes and wall kits to drain a pit.

Base skips the flight. The crew starts at a habitat with the selected cargo. On the asteroid the deck sits at the 80th percentile of surface elevation across its footprint. Repeating steel trusses extend behind the rock. On Pelagios V the habitat sits on the ice beside the shuttle that takes the specimen home.

[Asteroid mining](asteroid-menu.png) and [Pelagios V](pelagos-menu.png)

## Rotating previews

Meshy image-to-3D task `01a2a0ea-e0cc-7651-9e42-52832a721ce5` used [the original menu illustration](Asteroid-reference.png) to make [Asteroid.glb](Asteroid.glb) with 1,970 triangles and a base color texture. Run `python SourceAssets/SpaceExplorers/build_asteroid.py` with the same dependencies as the landers. Mission Control rotates the object picture once every 1,080 game frames (30 seconds).

The same command builds Pelagios V. Meshy task `01a2a438-3854-776a-b986-050d5a41b33a` turned [the ocean illustration](Pelagos-reference.png) into [Pelagos.glb](Pelagos.glb) with 1,668 triangles. The exporter assigns the two polar regions to the ice material. A second shell with longitude and latitude UVs carries the drifting cloud texture. The menu tilts the globe toward the viewer so the northern cap stays visible.

## Lunar lander

V2 is the wide lander. Its [front](front.png) and [three-quarter](side.png) references went into Meshy multi-image task `01a2a0d9-6f72-7029-aa30-f402cf1e4e3a`. The converter extracts the magenta bands into an OpenClonk player-color overlay. [See it in flight](lander.png).

V1 is the compact module from Meshy tasks `01a2a0c4-0e79-72a0-ae0f-415398e790ec` and `01a2a0c4-d4a6-76b5-b386-fdd6e2396333`. Both GLBs are here. The V1 option uses `UseV1()` to change the graphics, foot spacing and nozzle height together.

With OpenClonk checked out beside this repository and Python 3, NumPy and Pillow installed, run `python SourceAssets/SpaceExplorers/build_lander.py` from the repository root. Rebuilding uses local files only.

## Flying

Hold W for both engines, A for the right engine or D for the left engine. Release to cut thrust. Use the right engine to tip left and brake a rightward drift. Use the left engine to level out. Green readings indicate safe speed and angle. Both feet still need a level surface. On Pelagios V, aim for either ice cap and watch the wind streaks.

## Veilfins

[Compare all four patterns](fish.png). The lineup is staged with full opacity. In play the fish are translucent and brighten as they discharge. The three new patterns are baked in model coordinates by `SourceAssets/Pelagos/skins.py` when rebuilding the fish.

## Venos

The mission uses a fixed habitat at 90 degrees. Only the habitat uses the common terrain sampler and truss builder. Level the surrounding ash and rock yourself. Each Clonk starts with an axe, shovel and pickaxe. Collect the hammer and explosives from the habitat. Each ember willow splits into four pieces of dark wood. Mine four rocks and use two wood to build an orbital foundry. Smelt ore with coal to make the metal for a workshop and return rocket. The narrower V1 construction plan reuses the lander mesh, material and powered ascent.

The foundry turns 15 nuggets into five gold bars. Load them and a nonempty powder keg by interacting with the rocket, then interact again to depart. Nearby crew board together. Cinder Run and Caldera play on the surface. The briefing and ascent use Quiet Orbit.

The globe, workshop, foundry and two willow forms use the matching PNG concepts and Meshy GLBs. Each willow combines both crowns at right angles with an additional twist out of plane. The game rotates each whole tree on placement. Run build_venos.py to export the five GLBs and copy the V1 construction mesh. Run mission_titles.py to regenerate the title frames.
