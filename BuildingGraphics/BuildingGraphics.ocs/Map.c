#include Library_Map

func InitializeMap(proplist map)
{
	var row_count = 3 + SCENPAR_ShowExtraBuildings;
	if (row_count == 3) map->Resize(map.Wdt, map.Hgt - 132);
	for (var row = 0; row < row_count; ++row)
	{
		var y = 128 + 132 * row;
		var shelf = {Algo = MAPALGO_Rect, X = 24, Y = y, Wdt = map.Wdt - 48, Hgt = 19};
		Draw("Earth-earth", shelf);
	}
	return true;
}
