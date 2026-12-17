#include Library_Map

protected func InitializeMap(proplist map)
{
	// Keep the terrain anchored to the core when adding more sky.
	var base = map.Hgt - 72;
	// A raised courtyard at the seam slopes down to a chain of frozen lakes.
	var sea = base + 40;
	for (var x = 0; x < map.Wdt; ++x)
	{
		var a = x * 360 / map.Wdt, dist = Min(x, map.Wdt - x);
		var y = base + 39 + Sin(6*a, 7) + Sin(13*a, 2) + Sin(27*a, 1);
		if (dist < 72) y = base + 31 + Max(0, dist - 38) / 3;
		Draw("Earth", {Algo = MAPALGO_Rect, X = x, Y = y, Wdt = 1, Hgt = map.Hgt - y});
		if (y > sea)
			Draw("Ice", {Algo = MAPALGO_Rect, X = x, Y = sea, Wdt = 1, Hgt = y - sea + 2});
		else if (dist >= 38)
			Draw("Snow", {Algo = MAPALGO_Rect, X = x, Y = y - 1, Wdt = 1, Hgt = 2});
		y += 7 + Cos(7*a, 2);
		Draw("Rock", {Algo = MAPALGO_Rect, X = x, Y = y, Wdt = 1, Hgt = map.Hgt - y});
		y = base + 58 + Sin(8*a, 3);
		Draw("Granite", {Algo = MAPALGO_Rect, X = x, Y = y, Wdt = 1, Hgt = map.Hgt - y});
	}
	var materials = ["Tunnel", "Ore", "Earth-earth_root", "Coal", "Gold"];
	for (var i = 0; i < 84; ++i)
		Draw(materials[Random(GetLength(materials))], {Algo = MAPALGO_Ellipse,
			X = RandomX(11, map.Wdt - 11), Y = base + RandomX(51, 59), Wdt = RandomX(4, 10), Hgt = RandomX(2, 3)});
	// Seal the core with a continuous, uneven layer of indestructible rock.
	for (var x = 0; x < map.Wdt; x += 5)
	{
		var depth = RandomX(1, 3);
		Draw("Everrock", {Algo = MAPALGO_Rect, X = x, Y = map.Hgt - depth, Wdt = 5, Hgt = depth});
	}
	return true;
}
