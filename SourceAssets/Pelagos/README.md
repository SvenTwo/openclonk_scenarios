# Mission 8 â€” Pelagios V

[Shuttle approach](Screenshots/approach.png) Â· [Ice camp](Screenshots/base.png) Â· [Veilfin discharge](Screenshots/dive.png)

The three in-game shots use a staged camera, hidden player HUD and disabled fog of war. Choose a craft and supplies in Mission Control before starting the approach.

## Rebuild the veilfin

Place the OpenClonk checkout beside this repository. With Python 3, NumPy and Pillow installed, run `python SourceAssets/Pelagos/build_veilfin.py` from the repository root. The converter reads the original textured GLB, builds the four-joint swim loop and writes the mesh, skeleton and texture into `SpaceExplorers.ocf/PelagiosV.ocs/Veilfin.ocd`. The material and creature behavior live in the definition.

The Meshy reference task was `01a29bfc-f529-7790-80db-fcaf6eaf9bad`. The textured mesh task was `01a29bfd-e044-7293-be7c-663b95f5c01b`. The source files here suffice to rebuild without spending credits.

## Play

In the shuttle, steer with Left and Right, hover with Up and press Down over either ice cap. The first pilot controls the shuttle. Open the goal for instructions at any time. The walls in this mission form wide ice panels so the captured veilfin can open an escape route with an electrical discharge.

## Rebuild the explosive fish

Run `python SourceAssets/Pelagos/build_explosive_fish.py` with NumPy installed.
Meshy task `01a2b909-9520-74d0-8e06-069988d2ba47` used [the red puffer reference](ExplosiveFish-reference.png)
to generate [a textured model](ExplosiveFish.glb) with 1,821 triangles. The converter
adds four joints and the Swim, Pursuit and Inflate clips for all sizes.
