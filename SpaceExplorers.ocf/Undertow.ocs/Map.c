#include Library_Map

protected func InitializeMap(proplist map)
{
	for (var x = 0; x < 400; ++x)
	{
		var top = 115 + Sin(x * 5, 3) + Cos(x * 17, 2);
		Draw("Rock", nil, [x, top, 1, 400 - top]);
	}
	for (var i = 0; i < 440; ++i)
	{
		var mat = ["Rock-rock_smooth", "Granite", "Ashes", "Coal", "Ore", "Granite"][i % 6];
		Draw(mat, {Algo = MAPALGO_Ellipse, X = Random(400), Y = RandomX(130, 380), Wdt = RandomX(4, 19), Hgt = RandomX(2, 9)});
	}
	for (var j = 0; j < 45; ++j)
		Draw("Acid", {Algo = MAPALGO_Ellipse, X = Random(400), Y = RandomX(132, 377), Wdt = RandomX(4, 13), Hgt = 2});

	for (var y = 109; y < 380; ++y)
	{
		var shaft = 100 + Sin(4*y, 3);
		for (var edge in [shaft - 33, shaft + 25])
			if (y >= 120)
			{
				Draw("Granite", nil, [edge, y, 8, 1]);
				Draw("Everrock", nil, [edge + 2, y, 3, 1]);
			}
		var fill = "Tunnel";
		if (y < 120) fill = "Sky";
		Draw(fill, nil, [shaft - 25, y, 50, 1]);
	}

	// Each run shares its end height with the next. Leave both crossings open.
	for (var x = 0; x < 400; ++x)
	{
		if (x >= 120 && x <= 369) Passage(x, 367 - Max(0, x - 170) * 65 / 195, true);
		if (x >= 18 && x <= 369) Passage(x, 231 + (x - 20) * 60 / 345, false);
		if (x >= 18 && x <= 375) Passage(x, 210 - (x - 20) * 69 / 350, false);
	}
	Draw("Tunnel",nil,[336,276,33,28]);
	Draw("Tunnel",nil,[18,193,19,34]);
	// Behind the lip of the final skylight.
	Draw("Tunnel", nil, [357,120,15,18]);
	Draw("Sky", nil, [357,100,15,20]);
	Draw("Rock", nil, [347,113,15,5]);
	Draw("Ashes", nil, [12,343,69,28]);
	Draw("Rock", nil, [59,346,5,21]);
	Draw("Tunnel", nil, [14,348,40,18]);
	for (var y = 120; y < 380; ++y) Draw("Tunnel",nil,[75+Sin(4*y,3), y, 50, 1]);
	// Cut through both linings, without capping the shaft.
	for (var opening in [[71,129,176,192],[71,129,231,241],[118,140,339,366]])
		Draw("Tunnel",nil,[opening[0],opening[2], opening[1]-opening[0],opening[3]-opening[2]]);
	Draw("Acid", nil, [0,380,400,20]);
	return true;
}

private func Passage(int x, int floor_y, bool lower)
{
	var bay = lower && x < 170;
	var y = floor_y + Sin(9*x, 2) + Sin(21*x, 1);
	if (bay) y = floor_y;
	var h = 20 + Cos(7*x, 3) + Random(3);
	if (x < 39) h = 31;
	if (lower && x>300) h=16;
	if (bay) h = 29;
	if (Inside(x, 78, 121)) return;

	var roof = "Granite";
	if (Sin(23*x,10) < 0) roof = "Rock";
	Draw(roof, nil, [x, y-h-5, 1, 6]);
	Draw("Rock", nil, [x,y,1,8]);
	if (bay || Sin(8*x,10) > -5) Draw("Ashes", nil, [x,y,1,4]);
	Draw("Tunnel", nil, [x,y-h,1,h]);
	for (var pool in [207, 313])
		if (Abs(x-pool) <= 6 && (!lower || pool<300))
		{
			var rim = floor_y + (x-pool) / 4 + 2;
			Draw("Rock", nil, [x,rim,1,6]);
			Draw("Tunnel", nil, [x,rim-7,1,7]);
			if (Abs(x-pool) < 5) Draw("Acid", nil, [x,rim,1,2]);
		}
}
