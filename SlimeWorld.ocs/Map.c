#include Library_Map

static slime_race_pads;

protected func InitializeMap(proplist map)
{
	slime_race_pads = [];
	Draw("Sky");

	var last_pad = 7;
	var deck_y = 63;
	for (var i = 0; i <= last_pad; ++i)
	{
		var x = 16 + i * (map.Wdt - 32) / last_pad;
		if (i > 0 && i < last_pad) x += RandomX(-2, 2);
		if (i > 0) deck_y = BoundBy(deck_y + RandomX(-8, 8), 53, 72);
		PushBack(slime_race_pads, [x, deck_y]);
	}

	var obstacle = 0;
	var first_ridge_or_overhang = RandomX(1, 2);
	for (var i = 1; i <= last_pad; ++i)
	{
		DrawRaceObstacle(slime_race_pads[i - 1], slime_race_pads[i], obstacle);
		if (i == 1) obstacle = first_ridge_or_overhang;
		else if (i == 2) obstacle = 3 - first_ridge_or_overhang;
		else obstacle = (obstacle + RandomX(1, 2)) % 3;
	}

	// Draw the decks last so no rolled terrain can bury a flag or its respawn.
	for (var pad in slime_race_pads)
	{
		var x = pad[0], y = pad[1];
		// Extend past the bottom so turbulence cannot expose sky under the support.
		var support = {Algo = MAPALGO_Polygon,
		               X = [x - 9, x + 9, x + 6, x - 6],
		               Y = [y, y, map.Hgt + 4, map.Hgt + 4]};
		Draw("Slime-slime", RaceTurbulence(support, [3, 4], 8));
		// Give racers a chance to recover near the sides of the support.
		DrawSlimeIsland(x - 8, y + 12, 6, 4);
		DrawSlimeIsland(x + 8, y + 20, 6, 4);
		Draw("Sky", nil, [x - 9, y - 6, 19, 6]);
		Draw("Granite-granite", nil, [x - 9, y, 19, 3]);
	}
	return true;
}

private func RaceTurbulence(proplist shape, array amplitude, int scale)
{
	return {Algo = MAPALGO_Turbulence, Op = shape, Amplitude = amplitude,
	        Scale = scale, Seed = Random(65536), Iterations = 3};
}

private func DrawSlimeIsland(int x, int y, int width, int height)
{
	var island = {Algo = MAPALGO_Ellipse, X = x, Y = y, Wdt = width, Hgt = height};
	Draw("Slime-slime", RaceTurbulence(island, [2, 2], 7));
}

private func DrawRaceObstacle(array left, array right, int variant)
{
	var middle_x = (left[0] + right[0]) / 2;
	var middle_y = (left[1] + right[1]) / 2;
	var landing_y = Max(right[1] + 6, left[1] + 8);
	if (variant == 0)
	{
		// Drop onto the first ledge to bounce across the center gap.
		DrawSlimeIsland(left[0] + 13, left[1] + 9, 5, 3);
		DrawSlimeIsland(right[0] - 13, landing_y, 5, 3);
	}
	else if (variant == 1)
	{
		// A low slime ridge can be jumped over or dug through.
		var ridge = {Algo = MAPALGO_Polygon,
		             X = [left[0] + 8, middle_x - 3, middle_x + 4, right[0] - 7,
		                  right[0] - 7, left[0] + 8],
		             Y = [left[1] + 10, middle_y - 4, middle_y - 7, right[1] + 8,
		                  middle_y + 17, middle_y + 17]};
		Draw("Slime-slime", RaceTurbulence(ridge, [2, 2], 8));
		DrawMaterial("Rock-rock", ridge, [3, 2], 12);
	}
	else
	{
		// Cross below a hanging slime mass, with a broken landing underneath.
		DrawSlimeIsland(middle_x, middle_y - 13, 11, 6);
		DrawSlimeIsland(left[0] + 13, left[1] + 9, 6, 3);
		DrawSlimeIsland(right[0] - 13, landing_y, 6, 3);
	}
}
