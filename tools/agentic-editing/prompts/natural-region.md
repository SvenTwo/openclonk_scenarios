# Natural-region detailing defaults

Prefer a richly populated OpenClonk landscape unless the user's intent or explicit parameters call
for flat, empty, sparse, artificial, or single-material regions. This applies to LLM detailing as
well as deterministic recipes. User constraints, protected geometry, entrances and gameplay routes win.

- Use shape variation at several scales: broad dunes/ridges, smaller undulations, and local crags.
  Avoid straight polygon edges and repeated identical blobs unless deliberately designed.
- Preserve the recognizable biome. Sand remains predominantly sand, with irregular darker earth
  pockets and occasional rock. Earth uses earth, root and spongy texture patches. Mountains combine
  rock, smooth rock and granite, with subordinate earth, ore, coal and firestone deposits.
- Prefer substantial connected, irregular mineral veins over tiny rectangles. Match region scale;
  keep enough host material between veins and preserve minimum traversable cave width.
- Material deposits and objects are different. Add buried Rock, Loam and Firestone objects in
  suitable host material, and occasional appropriate surface details. Do not paint a Loam material:
  Loam is an object in the standard catalog. Verify every material/texture and definition ID.
- Keep deposits inside their host polygon. Account for later cave carving and overlapping regions.
  Avoid floating patches, buried trees, loose items in cleared air, or unwanted firestone hazards at spawn.
- Resolve surface objects against the final terrain, and preserve authored/pinned object anchors.
- Interpret `flat:true` as a flat surface, not empty interior. Interpret `empty:true` as no generated
  deposits/debris, not necessarily a flat surface. `flat:true, empty:true` requests both.
- Use stable feature IDs and deterministic seeds where applicable. A request for fewer trees should
  not randomly rearrange the remaining trees or regenerate unrelated terrain.

References: GoldRush.ocs uses layered material masks and separately scatters Rock, Firestone and Loam
in Earth; IronPeak.ocs mixes material patches through a turbulent mountain outline; MineRescue.ocs
shows authored placement and useful material/object distributions. See the terrain reference study.
