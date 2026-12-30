#include Library_Map

protected func InitializeMap(proplist map)
{
	var floor = map.Hgt - 80, sector = map.Wdt / 6, phase = Random(360);
	for (var x = 0; x < map.Wdt; ++x)
	{
		// A shallow lee between each fin and the next dune.
		var u = x % sector, a = 3600 * x / map.Wdt;
		var dune = Sin(13 * a + 10 * phase, 7, 10) + Sin(37 * a, 3, 10);
		var y = floor + dune * BoundBy(Abs(u - 60) - 15, 0, 18) / 18;
		Draw("Sand", nil, [x, y, 1, map.Hgt - y]);
		for (var j = 0; j < 4; ++j)
		{
			var band = y + 2 + j * 18 + Sin(11 * a + 500 * j, 2, 10);
			Draw("Sand-dune", nil, [x, band, 1, 4 + Cos(9 * a, 2, 10)]);
		}
	}

	for (var i = 0; i < 6; ++i)
	{
		var base = i * sector + 30;
		for (var j = 0; j < 14; ++j)
		{
			var kind = ["Earth", "Earth", "Rock", "Coal", "Ore", "Firestone", "Oil"][j % 7];
			var depth = RandomX(20, 63);
			if (kind == "Oil") depth = RandomX(47, 64);
			Draw(kind, {Algo = MAPALGO_Ellipse, X = base + RandomX(4, 80), Y = floor + depth, Wdt = RandomX(4, 12), Hgt = RandomX(2, 6)});
		}
		// Unrolled spirals. Draw overlapping rows so jitter never opens a gap.
		var height = RandomX(24, 32), bend = Random(360);
		for (var h = -79; h <= height; ++h)
		{
			var x = base + h / 2 + Sin(h * 9 + bend, 3) + Sin(h * 19, 1);
			var w = BoundBy(8 - h / 5, 2, 9) + Random(2);
			var stone = "Granite";
			if (h > -31 + Sin(i * 73, 6)) stone = "Rock-rock_smooth";
			if (h > 0) stone = "Rock";
			for (var dx = -w; dx <= w; ++dx)
				Draw(stone, nil, [(map.Wdt + x + dx) % map.Wdt, floor - h, 1, 1]);
		}
	}
	for (var x = 0; x < map.Wdt; ++x)
		Draw("Everrock", nil, [x, map.Hgt - RandomX(5, 7), 1, 7]);
	return true;
}
