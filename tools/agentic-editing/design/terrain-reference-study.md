# Natural terrain reference study

These are actual game captures from this checkout, taken on 2026-11-08 using the opt-in
full-landscape capture hook, copied player profiles and isolated config. All three runs linked
without script errors and exited normally. Captures occur early in gameplay; introductory sequences
and changing lighting may still be active. They are examples of authored/procedural terrain, not
promises that every new world should have the same difficulty, climate or resource balance.

## Gold Rush — layered earth and buried objects

![Gold Rush](../examples/evidence/references/gold-rush.png)

[Map.c](https://github.com/SvenTwo/openclonk/blob/master/planet/Worlds.ocf/GoldRush.ocs/Map.c) uses a turbulent earth surface, three Earth
texture variants, and masked depth layers: coal/firestone toward the top, ore/rock/granite deeper,
and substantial gold patches near the bottom. Patches are irregular and large enough to read as
material deposits rather than pixel noise. The surface mixes earth with sand and root textures.

[Script.c](https://github.com/SvenTwo/openclonk/blob/master/planet/Worlds.ocf/GoldRush.ocs/Script.c) separately places forests and grass,
then scatters Rock, Firestone and Loam objects specifically in Earth. Material patches and collectable
objects are both required; one does not replace the other. The screenshot shows the small buried
objects amid much larger material clusters.

## Iron Peak — broken outline and mixed mountain interior

![Iron Peak](../examples/evidence/references/iron-peak.png)

[Map.c](https://github.com/SvenTwo/openclonk/blob/master/planet/Worlds.ocf/IronPeak.ocs/Map.c) starts with a mountain polygon and applies
multi-iteration turbulence. The interior mixes earth textures, granite, rock, snow/ice, ore,
firestone and coal. Additional turbulent tunnels cross the mountain; the crust has its own mixture.
The useful lesson for a general mountain default is variation at several scales, meaningful material
clusters, and a different-looking crust/interior. Snow/ice and extreme fragmentation should remain
biome-specific, rather than appearing in every mountain.

## Mine Rescue — authored static terrain and vegetation placement

![Mine Rescue](../examples/evidence/references/mine-rescue.png)

[Scenario directory](https://github.com/SvenTwo/openclonk/blob/master/planet/Missions.ocf/MineRescue.ocs) contains a static indexed Map.bmp.
Its [Objects.c](https://github.com/SvenTwo/openclonk/blob/master/planet/Missions.ocf/MineRescue.ocs/Objects.c) places grasses, trees, trunks,
structures and gameplay objects explicitly. Large curved material boundaries and resource seams
work alongside small scattered objects. Surface objects follow actual terrain rather than an
assumed straight ground line. This is the reference for preserving precise authored placement
while making newly generated surroundings more detailed.

## Default generation policy

Natural regions should have a coherent large shape, uneven silhouette, nested material variation,
and appropriate objects. Sand remains predominantly sand, earth predominantly earth. Avoid a
uniform checkerboard of unrelated materials. Host-mask containment, clear cave passages, safe spawn,
and supported objects are constraints, not optional polish.

`flat:true` requests an even silhouette while retaining interior detail. `empty:true` requests no
additional generated inclusions/debris. Combining them produces a deliberately simple region.
Preserve authored/pinned geometry and instances during regeneration. Agent jobs include the same
[default detailing guidance](../prompts/natural-region.md).

Reproduce a reference capture with:

```sh
python3 tools/agentic-editing/ocworld.py smoke planet/Worlds.ocf/GoldRush.ocs \
  --player "$HOME/Library/Application Support/OpenClonk/Player.ocp" \
  --reference --output build/reference-goldrush-new
```

`--reference` checks ordinary game startup, player join, script error summaries, capture and clean
shutdown without expecting the generated-world assertion markers. It does not disable error checking.


## Dense polygon mixing (Tidewood revision 2)

The initial Tidewood had too much uniform host material despite its handful of texture ribbons.
Reinspection of the captures and `DrawMaterial` passes above led to three overlapping polygon passes:
broad lobed lenses, medium clusters and fine inclusions. Earth alternates earth/root/spongy textures
with local stone; rock alternates rough/smooth textures with granite and earth pockets. Seeded cell
jitter and harmonic lobes avoid rows and oval polka dots. Patches stay inside the original host and
below the surface; subsequent cave carving still wins. This shared default now serves coast, earth,
mountain and beach generators. The optional bottom lava reservoir remains specific to the coast recipe.

See [Tidewood](../examples/TIDEWOOD.md) for the latest actual-game image and two-layer Figma source.
