# Generated details in Figma

The City Life board contains two aligned, independently toggleable map frames:

- `01 · ORIGINAL MAP — high-level design (toggle eye)` retains the original conceptual map.
- `02 · GENERATED DETAILS — terrain + objects (toggle eye)` shows the current compiled scenario details at 1 Figma unit per landscape pixel.

The generated layer contains all 977 material polygons, separated into foreground and background channels. Foreground polygons follow compiler order; their source region ownership is recorded in shared metadata. Background geometry is retained but hidden by default to avoid covering the foreground. Individual leaves are named with material and source ID and remain editable vectors. Figma colors identify materials; OpenClonk's textures and native pixel-edge chunking are applied by the engine, not reproduced as polygons.

Gameplay markers show initial player/merchant/guard/chest positions and their inventory contents. Spawn markers that use ground search are approximate until the engine resolves ground contact. Buyers and payment drops are triggered during play, so their rules are annotated rather than falsely shown as initial objects. No nonexistent assets are added.

`prepare-detail-sync.py` prepares terrain and region coordinates from `detailed.world.json`. Runtime object annotations mirror `gameplay/Jobs.c`. This details layer is an inspection/editing view; the current builder still consumes the original source format and installs gameplay scripts separately. Dragging runtime markers does not yet rewrite the C4Script placement logic automatically.
