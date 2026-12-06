#include Library_Map

static slime_climb_islands;

protected func InitializeMap(proplist map)
{
	Draw("Sky");
	slime_climb_islands = [];
	var columns = [-2, -1, 0, 1, 2, 1, 0, -1];
	var rises = [0, 7, 7, 7, 7, 7, 7, 8, 8, 9, 9, 10, 10,
	             11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 15, 15];
	var y = map.Hgt - 12;
	var last = GetLength(rises) - 1;
	for (var i = 0; i <= last; ++i)
	{
		var column_spacing = 19 + Max(0, i - 5) / 3;
		var x = map.Wdt / 2 + columns[i % GetLength(columns)] * column_spacing;
		y -= rises[i];
		var width = 7;
		if (i == 0 || i == last) width = 10;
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
