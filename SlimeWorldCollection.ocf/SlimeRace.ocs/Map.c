#include Library_Map

static race_flags, race_landings;

protected func InitializeMap(proplist map)
{
	Draw("Sky");
	Draw("Everrock-everrock", nil, [0, 0, map.Wdt, 6]);

	// Each leg has a level landing at either end and two rolling hills.
	race_flags = [];
	race_landings = [];
	var heights = [];
	var hard = SCENPAR_Difficulty == 3;
	for (var x = 0; x < map.Wdt; ++x) heights[x] = 62;
	for (var i = 0; i <= 5; ++i)
	{
		var start = 24 + i * 120;
		PushBack(race_flags, start);
		if (i == 5) break;
		for (var hill in [start + 12, start + 60])
		{
			var rise = RandomX(3, 8);
			for (var j = 0; j < 48; ++j)
				heights[hill + j] -= (rise - Cos(j * 360 / 48, rise)) / 2;
		}
		if (hard && i < 4)
		{
			// A flat run-up, a steep face, then a gentler landing slope.
			// The 72-88 pixel climb fits below a held-Up rebound (~119 pixels).
			var peak = RandomX(18, 22);
			for (var j = 60; j < 108; ++j)
			{
				var rise = Min(peak, Min((j - 80) * 4, (108 - j) * peak / 16));
				heights[start + j] = 62 - Max(0, rise);
			}
		}
	}
	for (var x = 0; x < map.Wdt; ++x)
		Draw("Earth-earth", nil, [x, heights[x], 1, map.Hgt - heights[x]]);

	var soil = Duplicate("Earth");
	DrawMaterial("Earth-earth_root", soil, [10, 3], 24);
	DrawMaterial("Earth-earth_spongy", soil, [6, 3], 18);
	DrawMaterial("Rock-rock", soil, [12, 4], 15);
	DrawMaterial("Coal-coal", soil, [7, 3], 7);
	DrawMaterial("Firestone-firestone", soil, [5, 3], 6);
	DrawMaterial("Ore-ore", soil, [8, 2], 6);

	// Keep the running surface soft even where a vein rises to a hilltop.
	var sand = 0;
	for (var x = 0; x < map.Wdt; ++x)
	{
		if (!Random(9)) sand = Random(3);
		Draw("Earth-earth", nil, [x, heights[x], 1, 6]);
		if (sand) Draw("Sand-sand", nil, [x, heights[x], 1, sand]);
	}

	// Cut the drops last so no vein seals a shaft or catches a falling runner.
	for (var leg = 0; leg < 5; ++leg)
		for (var offset in [36, 84])
		{
			if (!hard && leg < 3) continue;
			var edge = race_flags[leg] + offset + RandomX(-3, 3);
			if (hard && leg < 4 && offset == 84) edge = race_flags[leg] + 80;
			for (var x = edge - 18; x < edge; ++x)
				Draw("Slime-slime", nil, [x, heights[x], 1, 4]);
			if (leg == 4 || (hard && leg > 0 && offset == 36))
			{
				var width = RandomX(8, 12);
				Draw("Sky", nil, [edge, 45, width, map.Hgt - 45]);
				if (hard) PushBack(race_landings, edge + width);
			}
		}
	return true;
}
