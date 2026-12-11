// Mesh keys are live Ogre material names. Sprite keys are native object IDs.
global func CollageVariant(int number)
{
	if (number == 1 || number == 2)
		return {
			mesh = [
				"Armory", "Chemlab", "DefaultChest", "Compensator", "ConsSiteSign",
				"Elevator", "elevatorCase", "FlagBanner", "NeutralFlagBanner",
				"Foundry", "Hatch", "Hatch2", "GoldIdol", "inventorsLab",
				"inventorsLabNoCull", "inventorsLabDetail", "inventorsLabTeleScope",
				"Kitchen", "Loom", "LoomMat", "pumpJack", "Sawmill",
				"SawmillBelt", "BeltSpin", "Shipyard", "Shipyard.Door",
				"Shipyard.DoorRaise", "Steam", "ToolsWorkshop", "Windgenerator", "WoodenCabin"
			],
			sprites = {
				Basement = "Basement", ElevatorCase = "ElevatorCase",
				ElevatorRope = "ElevatorRope", StoneDoor = "StoneDoor"
			},
			ladders = true
		};
	return nil;
}

global func ApplyCollageVariant(int number, array group)
{
	if (!number)
		return 0;
	var variant = CollageVariant(number);
	if (!variant)
		FatalError(Format("Unknown building graphics variant %d", number));

	var changes = 0;
	for (var building in group)
	{
		if (!building)
			continue;
		var definition = building->GetID();
		var sprite = variant.sprites[Format("%i", definition)];
		if (definition == MetalLadderSegment && variant.ladders)
		{
			sprite = "Ladder";
			if (!building->GetNextLadder()) sprite = "LadderTop";
			if (!building->GetPreviousLadder()) sprite = "LadderBottom";
		}
		if (sprite)
		{
			if (!building->SetGraphics(Format("V%d_%s", number, sprite), CollageTextures))
				FatalError(Format("Variant %d could not set sprite %s", number, sprite));
			++changes;
		}
		var material = building->GetMeshMaterial(0);
		for (var index = 0; material; material = building->GetMeshMaterial(++index))
		{
			if (GetIndexOf(variant.mesh, material) < 0)
				continue;
			if (!building->SetMeshMaterial(Format("V%d_%s", number, material), index))
				FatalError(Format("Variant %d could not set material %s", number, material));
			++changes;
		}
	}
	return changes;
}
