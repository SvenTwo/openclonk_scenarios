#include Library_Map

protected func InitializeMap(proplist map)
{
	var sea = map.Hgt - 66;
	// Only the top four rows have open sky behind the water.
	Draw("^Water", nil, [0, sea, map.Wdt, 4]);
	Draw("Water", nil, [0, sea + 4, map.Wdt, 62]);
	// Sixteen trenches. A pair of high lips makes each one easy to seal.
	var phase = Random(360);
	for (var x = 0; x < map.Wdt; ++x)
	{
		var angle = x * 3600 / map.Wdt;
		var floor = map.Hgt - 18 + Sin(7 * angle + phase * 10, 4, 10) + Sin(23 * angle, 3, 10);
		var d = Abs(x % 48 - 24);
		if (d < 11) floor = map.Hgt - 9 - d / 4;
		else if (d < 16) floor = map.Hgt - 25 + (d - 11) * 2;
		floor += RandomX(-1, 1);
		// Leave a low, level sump for the pipe, clear of raised rocks.
		if (d <= 3) floor = map.Hgt - 8;
		Draw("Everrock", nil, [x, floor, 1, map.Hgt - floor]);
		if (d < 10)
		{
			var silt = RandomX(2, 4);
			if (d <= 3) silt = 2;
			Draw("Ashes", nil, [x, floor - silt, 1, silt]);
			if (!Random(4) && d > 3) Draw("Rock", nil, [x, floor - silt - 1, 1, 2]);
		}
	}
	// Opposite longitudes. Keep the central shelf level for the landing gear.
	for (var pole in [map.Wdt / 4, 3 * map.Wdt / 4])
		for (var dx = -43; dx <= 43; ++dx)
		{
			var edge = Max(0, Abs(dx) - 32);
			var top = sea - 6 + edge / 2;
			var depth = 10 - edge / 2 + Random(3) + Cos(dx * 16, 2);
			Draw("Ice", nil, [pole + dx, top, 1, depth + sea - top]);
			if (Abs(dx) < 28) Draw("Ice-ice2", nil, [pole + dx, top + 5, 1, RandomX(2, 5)]);
		}
	return true;
}
