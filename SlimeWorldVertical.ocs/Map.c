#include Library_Map

static slime_climb_islands;

protected func InitializeMap(proplist map)
{
	Draw("Sky");
	slime_climb_islands = [];
	var columns = [-2, -1, 0, 1, 2, 1, 0, -1];
	var rises = [0, 7, 7, 7, 7, 9, 12, 18, 28, 42, 58, 71, 75, 77];
	var y = map.Hgt - 12;
	var last = GetLength(rises) - 1;
	for (var i = 0; i <= last; ++i)
	{
		var jitter = BoundBy(i - 2, 0, 7);
		var column_spacing = 21 + BoundBy(i - 4, 0, 5);
		var x = map.Wdt / 2 + columns[i % GetLength(columns)] * column_spacing + RandomX(-jitter, jitter);
		if (i > 0) y -= rises[i] + RandomX(-jitter / 2, jitter / 2);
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
