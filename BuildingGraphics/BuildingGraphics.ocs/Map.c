#include Library_Map

func InitializeMap(proplist map)
{
	for (var row = 0; row < 4; ++row)
	{
		var y = 128 + 132 * row;
		var shelf = {Algo = MAPALGO_Rect, X = 24, Y = y, Wdt = map.Wdt - 48, Hgt = 19};
		Draw("Earth-earth", shelf);
	}
	return true;
}
