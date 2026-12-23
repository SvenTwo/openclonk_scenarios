#include Library_Map

protected func InitializeMap(proplist map)
{
	var base = map.Hgt - 72;
	var phase = Random(360), ridge = Random(360);
	var heights = [];
	for (var x = 0; x < map.Wdt; ++x)
	{
		var a = 3600 * x / map.Wdt;
		var relief = Sin(5 * a + 10 * phase, 13, 10) + Sin(13 * a + 10 * ridge, 8, 10)
		           + Sin(31 * a, 4, 10) + RandomX(-2, 2);
		// A flat landing shelf straddles the seam. Blend its ends into the ridges.
		var slope = BoundBy(Min(x, map.Wdt - x) - 40, 0, 18);
		var y = base + 31 + relief * slope / 18;
		heights[x] = y;
		Draw("Rock", nil, [x, y, 1, map.Hgt - y]);
		var crust = y + 7 + Sin(9 * a, 4, 10);
		Draw("Granite", nil, [x, crust, 1, map.Hgt - crust]);
		var core = base + 62 + Cos(7 * a, 4, 10);
		Draw("Everrock", nil, [x, core, 1, map.Hgt - core]);
	}
	// Cut into the flanks of high ridges, leaving ledges above the valleys.
	for (var x = 55; x < map.Wdt - 55; x += RandomX(12, 24))
	{
		var y = heights[x];
		var mat = "Ashes";
		if (heights[x + 8] > y + 6) mat = "Sky";
		Draw(mat, {Algo = MAPALGO_Ellipse, X = x + 4, Y = y + 6, Wdt = 7, Hgt = 3});
	}
	for (var i = 0; i < 60; ++i)
	{
		var x = Random(map.Wdt);
		var y = heights[x] + RandomX(6, 16);
		if (y < base + 53)
			Draw(["Rock", "Ore", "Ashes", "Coal"][Random(4)],
			     {Algo = MAPALGO_Ellipse, X = x, Y = y, Wdt = RandomX(2, 6), Hgt = 2});
	}
	// Clip the veins to the existing granite so neither the crust nor the
	// Everrock floor is replaced. A rich seam lies below the landing site.
	var granite = Duplicate("Granite");
	Draw("Ruby", {Algo = MAPALGO_And, Op = [granite,
	     {Algo = MAPALGO_Ellipse, X = 28, Y = base + 54, Wdt = 6, Hgt = 5}]});
	for (var i = 0; i < 54; ++i)
	{
		var x = RandomX(6, map.Wdt - 6);
		if (Abs(x - 28) < 10) continue;
		var y = base + RandomX(49, 61);
		if (i % 6 == 0) y = heights[x] + RandomX(7, 12);
		var vein = {Algo = MAPALGO_Ellipse, X = x, Y = y, Wdt = RandomX(2, 5), Hgt = RandomX(2, 4)};
		Draw(["Ruby", "Amethyst"][Random(2)], {Algo = MAPALGO_And, Op = [granite, vein]});
	}
	return true;
}
