# Space Explorers

The two missions in `SpaceExplorers.ocf` load the shared definitions in `Space.ocd`. The shuttle keeps its manual asteroid flight. Pelagos adds its guided landing and recovery mission via `System.ocg/SurveyShuttle.c`. Stars and difficulty options stay in each scenario so direct launches can resolve them.

## Lunar lander

The active model is V2. Its [front](front.png) and [three-quarter](side.png) references went into Meshy multi-image task `01a2a0d9-6f72-7029-aa30-f402cf1e4e3a`. The converter extracts the magenta bands into an OpenClonk player-color overlay. [See it in flight](lander.png).

V1 is the compact module from Meshy tasks `01a2a0c4-0e79-72a0-ae0f-415398e790ec` and `01a2a0c4-d4a6-76b5-b386-fdd6e2396333`. Both GLBs are here. Use `SetGraphics("V1")` on a lander to preview the old artwork. Flight and footprint are tuned for V2.

With OpenClonk checked out beside this repository and Python 3, NumPy and Pillow installed, run `python SourceAssets/SpaceExplorers/build_lander.py` from the repository root. Rebuilding uses local files only.

## Flying

Engine commands stay active until replaced. W fires both, A fires the left engine, D fires the right engine and S cuts thrust. Use the right engine to tip left and brake a rightward drift. Use the left engine to level out. Green readings indicate safe speed and angle. Both feet still need a level surface. On Pelagos, aim for either ice cap and watch the wind streaks.

## Veilfins

[Compare all four patterns](fish.png). The lineup is staged with full opacity. In play the fish are translucent and brighten as they discharge. The three new patterns are baked in model coordinates by `SourceAssets/Pelagos/skins.py` when rebuilding the fish.
