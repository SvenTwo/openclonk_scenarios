#include Library_Map

static slime_climb_islands;

protected func InitializeMap(proplist map)
{
	Draw("Sky");
	slime_climb_islands = [];
	var columns = [24, 43, 62, 81, 100, 81, 62, 43];
	for (var i = 0; i <= 19; ++i)
	{
		var x = columns[i % GetLength(columns)];
		var y = map.Hgt - 12 - i * 7;
		var width = 7;
		if (i == 0 || i == 19) width = 10;
		PushBack(slime_climb_islands, [x, y]);

		var island = {
			Algo = MAPALGO_Polygon,
			X = [x - width, x + width + 1, x + width - 2, x, x - width + 2],
			Y = [y, y, y + 4, y + 6, y + 4]
		};
		Draw("Slime-slime", island);
	}
	return true;
}
