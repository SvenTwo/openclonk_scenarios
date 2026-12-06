#include Library_Map

func InitializeMap(proplist map)
{
	Resize(120, 80);
	Draw("Sky");
	Draw("Earth-earth", nil, [0, 40, 120, 40]);
	Draw("Rock-rock", nil, [0, 72, 120, 8]);
	return true;
}
