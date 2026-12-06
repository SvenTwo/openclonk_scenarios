# Continuous landscapes and cave networks

The `coastal-landscape` and `cave-network` deterministic recipes (coast version 2, caves version 1) build a connected setting from a small hierarchy. [Tidewood Coast](../examples/TIDEWOOD.md) is the tested example.

## Coastal landscape

Use `coastal-landscape` as the terrain parent. Parameters are landscape pixels: `width`, `height`, `water_level`, `sea_floor`, `shore_x`, `beach_width`, `hill_start`, `mountain_start`, `peak_y`, `roughness` (0–40), `entry_x`, `mix_density` (0.1–3, default 1), optional `lava_depth` (default 0, up to 20% of height), and paint `order` (default 10). The example uses 3200×1600, water 620, shore 800, hills 1000, mountain 2100 and peak y=180.

A continuous sampled surface interpolates sea floor, shore, rolling hills and ridge, with seeded multiscale irregularity. Five base leaves paint water, earth, a tapered sand skin, mountain rock and deep bedrock. Anchors record shoreline, seabed, hill surface, mountain peak and entrance surface. By default, three seeded passes add overlapping lobed polygons: broad lenses, medium clusters and smaller inclusions. All three Earth textures, both Rock textures, granite and earthy rock pockets intermix inside their original host. Patches shrink near host boundaries and retain surface clearance. `empty:true` omits mixing; `mix_density` adjusts coverage. Overlay child `veins` regions for mineral seams. `lava_depth` adds a sealed bottom reservoir, with a granite shell and Tunnel background; it is an explicit scenario choice, not enabled in every natural region. These recipes produce polygons, not rendered image approximations; the compiler uses the game's indexed material palette and native chunk expansion.

## Cave network

Nest `cave-network` under the coastal region so it inherits its Earth silhouette as the host mask. Parameters: `width`, `height`, `wall_margin` (default 32), `minimum_x` (default 850 at width 3200), `entry_x` (default 2050), `order` (100), and `rooms`. Each room has `id`, `x`, `floor`, `width`, `height`. The current recipe requires distinct `garden`, `crystal`, and `vault` rooms and supports 3–12 descriptions. Extra rooms receive chambers but are not automatically connected: provide connecting geometry and validate topology.

The three required rooms get a fixed branching-and-loop topology, scaled with the landscape; this is a specialized coastal layout recipe, not a general cave route planner. Irregular corridors are at least 48 pixels wide. Geometry is clipped below the surface, except the entrance, and kept away from the sea. Rooms have broad floor shelves for supported vegetation. Garden soil is painted before carving. Foreground and background Tunnel layers are both emitted, and carving follows mineral painting so veins cannot block the passage.

Keep ecosystem populations separate from geology: attach broadleaf trees and forest undergrowth to the hills, a few pines to the ridge, marine objects to water, and mushrooms/vines/fauna to caves. `buried_depth:[min,max]` scatters resources below a region's surface reference. The ecosystem recipe is version 5, including a bounded 3-pixel Grass root allowance while retaining strict center and upper-body clearance checks.

## Validate changes

`ocworld check-layout SCENARIO --anchors anchors.json --output report.json` reads the compiled indexed maps. Anchors include `surface_entrance`, named `cave_chambers`, `ocean`, and `water_surface_y`; see [Tidewood anchors](../examples/tidewood.anchors.json).

It checks dry four-neighbor connectivity, 8×20 rectangular body clearance, and potential water reachability at or below the sea surface. It reports straight material/solid boundaries diagnostically. It exits 2 on failures. These checks run before native chunk expansion and do not simulate gravity, jumps, digging or fluid dynamics. Always follow with the graphical smoke test and inspect the full-world image.
