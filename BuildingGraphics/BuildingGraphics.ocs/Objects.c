static collage_pairs;
static collage_groups;

func InitializeObjects()
{
	collage_pairs = [];
	collage_groups = [[], []];
	// Each entry gives the definition and the center-to-center distance in its pair.
	var rows = [
		[[Windmill, 90], [WoodenCabin, 100], [Kitchen, 56], [ToolsWorkshop, 63], [Loom, 57], [Chest, 26]],
		[[Armory, 100], [Shipyard, 111], [Foundry, 57], [Sawmill, 60], [ChemicalLab, 60], [InventorsLab, 95]],
		[[WindGenerator, 67], [SteamEngine, 86], [Elevator, 71], [Pump, 45], [Compensator, 42], [Flagpole, 33]],
		[[WoodenBridge, 81], [Hatch, 36], [StoneDoor, 17], [Basement, 50], [MetalLadder, 13], [Idol, 28], [ConstructionSite, 24]]
	];
	var row_count = 3 + SCENPAR_ShowExtraBuildings;
	for (var row = 0; row < row_count; ++row)
	{
		var y = 128 + 132 * row;
		var label = CreateObject(CatalogLabels, LandscapeWidth() / 2, y + 9, NO_OWNER);
		label->SetGraphics(Format("Row%d", row + 1));

		var samples = rows[row];
		var occupied = 0;
		for (var sample in samples)
			occupied += 2 * sample[1];
		var x = 24;
		var gutter = (LandscapeWidth() - 2 * x - occupied) / (GetLength(samples) - 1);
		for (var sample in samples)
		{
			var distance = sample[1];
			var left_x = x + distance - distance / 2;
			var left = CreateCollageSample(sample[0], left_x, y, 0);
			var right = CreateCollageSample(sample[0], left_x + distance, y, 1);
			// Match the Wind Generator's randomized construction angle within the pair.
			if (sample[0] == WindGenerator)
				right.MeshTransformation = left.MeshTransformation;
			PushBack(collage_pairs, [left, right]);
			x += 2 * distance + gutter;
		}
	}
	return true;
}

func CreateCollageSample(id definition, int x, int y, int side)
{
	var building = CreateObjectAbove(definition, x, y, NO_OWNER);
	if (!building)
		FatalError(Format("Collage could not place %i", definition));
	building->~SetFlagRadius(0);
	if (definition == ConstructionSite)
		building.Visibility = VIS_All;

	// Native construction creates the display's ladder rungs, elevator case,
	// and other helpers synchronously. Keep those objects with their building.
	var first = building->ObjectNumber();
	for (var part in FindObjects(Find_Not(Find_ID(CatalogLabels)), Find_AnyLayer()))
		if (part->ObjectNumber() >= first)
			PushBack(collage_groups[side], part);
	return building;
}
