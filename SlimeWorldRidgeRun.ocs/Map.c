#include Library_Map

static ridge_pads;

protected func InitializeMap(proplist map)
{
	Draw("Sky");
	var deck_heights = [158, 83, 158, 83, 158, 50];
	ridge_pads = [];
	for (var i = 0; i < GetLength(deck_heights); ++i)
	{
		var x = 29 + 94 * i, y = deck_heights[i];
		PushBack(ridge_pads, [x, y]);
		DrawRidgePillar(x, y, map.Hgt);
	}
	return true;
}

private func DrawRidgePillar(int x, int y, int bottom)
{
	var shoulder_y = y + RandomX(25, 38);
	var foot_x = x + RandomX(-7, 7);
	var half_width = RandomX(7, 9);
	var beam_width = RandomX(2, 3);

	Draw("Slime-slime", {
		Algo = MAPALGO_Polygon,
		X = [x - half_width, x + half_width, foot_x + half_width, foot_x - half_width],
		Y = [y + 12, y + 12, bottom + 8, bottom + 8]
	});
	var shoulder = {
		Algo = MAPALGO_Polygon,
		X = [x - 21, x + 21, x + RandomX(14, 19), x + 6, x - 6, x - RandomX(13, 19)],
		Y = [y + 5, y + 5, y + RandomX(15, 23), shoulder_y, shoulder_y + 5, y + RandomX(16, 24)]
	};
	Draw("Slime-slime", {Algo = MAPALGO_Turbulence, Op = shoulder, Amplitude = [5, 4], Scale = 10, Seed = Random(65536)});

	var fill = {
		Algo = MAPALGO_Polygon,
		X = [x - 16, x + 16, x + 13, x + 4, x - 4, x - 12],
		Y = [y + 9, y + 9, y + 15, shoulder_y - 5, shoulder_y - 3, y + 15]
	};
	Draw("Earth-earth", fill);
	DrawMaterial("Rock-rock", fill, [5, 4], 34);

	Draw("Granite-granite", {
		Algo = MAPALGO_Polygon,
		X = [x - beam_width, x + beam_width, foot_x + beam_width, foot_x - beam_width],
		Y = [y + 8, y + 8, bottom + 8, bottom + 8]
	});
	Draw("Slime-slime", nil, [x - 22, y, 44, 7]);
}
