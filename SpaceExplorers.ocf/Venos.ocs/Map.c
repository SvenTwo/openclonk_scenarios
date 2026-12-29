#include Library_Map

// Two broad ridges at opposite longitudes. Taper their coastlines but keep
// the central peaks high enough to dig a mine without flooding it.
private func Island(int distance, int radius, int ridge)
{
	if (distance >= radius) return -100;
	return 4 + (radius - distance) * 19 / radius + ridge;
}

protected func InitializeMap(proplist map)
{
	var sea = map.Hgt - 84;
	var home = map.Wdt / 4, far = 3 * home;
	var phase = Random(360), crests = [], surface = [];
	// Leave a string of narrow stepping stones on both routes.
	for (var side in [-1, 1])
		for (var step = 1; step <= 5; ++step)
			PushBack(crests, (home + map.Wdt + side * (55 + step * 67) + RandomX(-12, 12)) % map.Wdt);

	for (var x = 0; x < map.Wdt; ++x)
	{
		var a = 3600 * x / map.Wdt;
		var ridge = Sin(43 * a + phase * 10, 5, 10) + Sin(91 * a, 3, 10) + RandomX(-2, 2);
		var h = -24 + Sin(17 * a, 8, 10) + ridge;
		h = Max(h, Island(Abs(x - home), 69, ridge));
		h = Max(h, Island(Abs(x - far), 51, ridge));
		for (var peak in crests)
		{
			var dist = Min(Abs(x - peak), map.Wdt - Abs(x - peak));
			h = Max(h, 10 - 3 * dist + ridge / 2);
		}
		var y = surface[x] = sea - h;
		if (y > sea) Draw("^DuroLava", nil, [x, sea, 1, y - sea]);
		var rock = "Rock";
		if (Sin(21 * a, 10, 10) > 0) rock = "Rock-rock_smooth";
		Draw(rock, nil, [x, y, 1, map.Hgt - y]);
		var crust = y + 11 + Cos(19 * a, 5, 10);
		Draw("Granite", nil, [x, crust, 1, map.Hgt - crust]);
		// Follow the ridge profile, leaving solid rock beneath the habitat.
		if (Inside(Abs(x - home), 26, 64) && y < sea)
			Draw("Ashes", nil, [x, y, 1, 7 + Sin(29 * a, 2, 10)]);
		var core = map.Hgt - 7 + Sin(13 * a, 3, 10);
		Draw("Everrock", nil, [x, core, 1, map.Hgt - core]);
	}

	var stone = Duplicate(["Granite", "Rock", "Rock-rock_smooth"]);
	for (var i = 0; i < 140; ++i)
	{
		var x = Random(map.Wdt);
		Seam(stone, "Rock-rock_smooth", x, surface[x] + RandomX(12, 43), RandomX(4, 12), 3);
	}
	for (var i = 0; i < 65; ++i)
	{
		var x = home + RandomX(-65, 65);
		Seam(stone, ["Ashes", "Coal", "Ore"][i % 3], x, surface[x] + RandomX(6, 54), RandomX(4, 9), RandomX(2, 4));
	}
	for (var i = 0; i < 32; ++i)
	{
		var x = far + RandomX(-47, 47);
		Seam(stone, "Gold", x, surface[x] + RandomX(7, 46), RandomX(3, 7), RandomX(2, 4));
	}
	// Keep the island deposits intact. The deep seams rise farther below
	// the home island than below the narrow stepping stones.
	stone = Duplicate(["Granite", "Rock", "Rock-rock_smooth"]);
	for (var x in [home - 43, home, home + 45, crests[0], crests[2], crests[6], crests[9]])
	{
		var steps = 3;
		if (Abs(x - home) < 69) steps = 8;
		var slope = Random(2) * 2 - 1;
		for (var j = 0; j <= steps; ++j)
			Seam(stone, "Firestone", x + slope * (j * 3 - steps) + RandomX(-1, 1), sea + 64 - j * 5, 7, 5);
	}

	// Break up the remaining granite with irregular bands of mineable rock.
	DrawMaterial("Rock", Duplicate("Granite"), [8, 5], 60);
	return true;
}

private func Seam(proplist stone, string mat, int x, int y, int w, int h)
{
	Draw(mat, {Algo = MAPALGO_And, Op = [stone, {Algo = MAPALGO_Ellipse, X = x, Y = y, Wdt = w, Hgt = h}]});
}
