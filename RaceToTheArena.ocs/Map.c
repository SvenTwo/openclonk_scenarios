#include Library_Map

func InitializeMap(proplist map)
{
	var center = map.Wdt / 2;
	var surface = RACE_SURFACE_Y / 4;
	var island_end = center - (RACE_ARENA_HALF + RACE_GAP) / 4;

	// Generate one mining island and mirror it so both teams face the same route.
	var island = {
		Algo = MAPALGO_Polygon,
		X = [0, island_end, island_end, island_end - 10, island_end - 29, 0],
		Y = [surface, surface, surface + 23, surface + 52, map.Hgt, map.Hgt]
	};
	Draw("Earth-earth", island);
	DrawMaterial("Earth-earth_root", island, [9, 4], 29);
	DrawMaterial("Earth-earth_spongy", island, [7, 5], 19);
	Draw("Earth-earth_root", {Algo = MAPALGO_And, Op = [
		island, {Algo = MAPALGO_Rect, X = 0, Y = surface, Wdt = island_end, Hgt = 3}
	]});

	var veins = [0, surface + 6, island_end, 104 - surface - 6];
	DrawSpots("Rock-rock", 15, [10, 29], [4, 10], veins);
	DrawSpots("Granite-granite", 5, [9, 17], [4, 8], veins);
	DrawSpots("Ore-ore", 10, [7, 17], [3, 6], veins);
	DrawSpots("Coal-coal", 9, [7, 22], [3, 7], veins);
	DrawSpots("Firestone-firestone", 6, [6, 13], [3, 6], veins);

	// Keep a winding band of soil between the shelves so random veins cannot seal the route.
	var soil_band = {Algo = MAPALGO_And, Op = [island, {
		Algo = MAPALGO_Polygon, Open = true, Empty = true, Wdt = 5,
		X = [20, 32, 46, 57, 57, 45, 28, 22, 20, 27, 37],
		Y = [33, 36, 39, 43, 56, 61, 68, 74, 94, 105, 115]
	}]};
	Draw("Earth-earth", soil_band);
	DrawMaterial("Earth-earth_root", soil_band, [9, 4], 29);
	DrawMaterial("Earth-earth_spongy", soil_band, [7, 5], 19);

	DrawLiquidPocket("Water", 10 + Random(4), 60 + Random(4), 7, 6);
	DrawLiquidPocket("Water", 58 + Random(4), 64 + Random(4), 9, 5);
	DrawLiquidPocket("DuroLava", 39 + Random(5), 87 + Random(4), 8, 6);
	DrawLiquidPocket("DuroLava", 56 + Random(4), 95 + Random(3), 9, 5);

	// Overlapping rock shelves reach opposite edges, leaving room to dig around each end.
	var upper_shelf = {
		Algo = MAPALGO_Polygon,
		X = [-1, 10, 24, 36, 46, 51, 46, 35, 20, 8, -1],
		Y = [46, 44, 47, 44, 46, 49, 53, 51, 55, 51, 52]
	};
	var lower_shelf = {
		Algo = MAPALGO_Polygon,
		X = [32, 37, 48, 61, 74, island_end, island_end, 73, 60, 48, 36],
		Y = [77, 74, 76, 73, 75, 74, 81, 83, 80, 82, 81]
	};
	for (var shelf in [upper_shelf, lower_shelf])
		Draw("Granite-granite", {Algo = MAPALGO_And, Op = [island, shelf]});
	Draw("Granite-granite", {Algo = MAPALGO_And, Op = [
		island, {Algo = MAPALGO_Rect, X = 0, Y = map.Hgt - 8, Wdt = island_end, Hgt = 8}
	]});
	Blit({Algo = MAPALGO_Scale, X = -100, OffX = center, Op = Duplicate()});

	// A stone fighting platform with an open, level approach on both sides.
	var half = RACE_ARENA_HALF / 4;
	var arena = {
		Algo = MAPALGO_Polygon,
		X = [center - half, center + half, center + half, center + 25, center + 10,
		     center - 10, center - 25, center - half],
		Y = [surface, surface, surface + 8, surface + 19, surface + 26,
		     surface + 26, surface + 19, surface + 8]
	};
	Draw("Granite-granite", arena);
	Draw("Brick-brick", {Algo = MAPALGO_And, Op = [
		arena, {Algo = MAPALGO_Rect, X = center - half, Y = surface, Wdt = 2 * half, Hgt = 4}
	]});
	for (var side in [-1, 1])
	{
		var pier = center + side * 22;
		Draw("Brick-brick", nil, [pier - 3, surface + 4, 6, 12]);
		Draw("Brick-brick", nil, [pier - 6, surface - 11, 12, 2]);
	}
	return true;
}

func DrawLiquidPocket(string material, int x, int y, int rx, int ry)
{
	// The stone bowl holds the liquid. Its roof stays diggable.
	var lower_half = {Algo = MAPALGO_Rect, X = x - rx - 2, Y = y - 1, Wdt = 2 * rx + 4, Hgt = ry + 4};
	var shell = {Algo = MAPALGO_Ellipse, X = x, Y = y, Wdt = rx + 2, Hgt = ry + 2};
	var pocket = {Algo = MAPALGO_Ellipse, X = x, Y = y, Wdt = rx, Hgt = ry};
	Draw("Granite-granite", {Algo = MAPALGO_And, Op = [shell, lower_half]});
	Draw("Tunnel-tunnel", pocket);
	Draw(material, {Algo = MAPALGO_And, Op = [pocket, lower_half]});
}
