// Wind coordinates are absolute, including when queried from a tree.
static dust_floor, dust_edge, dust_roof, dust_phase;
static const DustStep = 4;
static const DustDepth = 200;

global func DustWind(int x, int y)
{
	if (!dust_edge || y <= dust_floor - DustDepth) return 0;
	var edge = dust_edge[NormalizeX(x) / DustStep];
	if (y >= edge) return 0;
	// The same air accelerates through the smaller gap over high ground.
	var speed = BoundBy(280 * DustDepth / Max(50, edge - dust_floor + DustDepth), 210, 720);
	return speed * BoundBy(y - dust_floor + DustDepth, 0, 18) / 18;
}

global func GetWind(int x, int y, bool global_wind)
{
	if (global_wind) return 47;
	return DustWind(x + GetX(), y + GetY()) / 6;
}

global func DustSlope(int x)
{
	return BoundBy(dust_edge[NormalizeX(x + 8) / DustStep] - dust_edge[NormalizeX(x - 8) / DustStep], -24, 8);
}
