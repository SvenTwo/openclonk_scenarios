// Shared by both species. Only search when hungry, then track one moving tip.
local heading, food_plant, food_tip, hungry_at, abandon_at, chewing_until;

private func StopFeeding()
{
	food_plant = food_tip = nil;
	chewing_until = 0;
	hungry_at = FrameCounter() + RandomX(360, 1080);
}

private func SeekSeed()
{
	for (var plant in FindObjects(Find_ID(GlassCoral), Find_Distance(180), Sort_Distance()))
	{
		for (var tip in plant.lights)
		{
			if (!tip.halo) continue;
			if (!PathFree(GetX(), GetY(), plant->GetX() + tip.dx, plant->GetY() + tip.dy)) continue;
			food_plant = plant;
			food_tip = tip;
			abandon_at = FrameCounter() + 360;
			return;
		}
	}
	hungry_at = FrameCounter() + RandomX(120, 270);
}

private func Feed()
{
	var now = FrameCounter();
	if (now < chewing_until)
	{
		SetSpeed(0, 0);
		return true;
	}
	if (food_tip && (!food_plant || !food_tip.halo || now >= abandon_at)) StopFeeding();
	if (now < hungry_at) return false;
	if (!food_tip) SeekSeed();
	if (!food_tip) return false;

	var dx = WorldDeltaX(GetX(), food_plant->GetX() + food_tip.dx);
	var dy = food_plant->GetY() + food_tip.dy - GetY();
	var distance = Distance(0, 0, dx, dy);
	if (dx) heading = BoundBy(dx, -1, 1);
	if (distance <= 9)
	{
		var ate = food_plant->EatSeed(food_tip);
		StopFeeding();
		if (!ate) return false;
		SetSpeed(0, 0);
		chewing_until = now + 36;
		return true;
	}
	SetSpeed(7 * dx / distance, 7 * dy / distance);
	return true;
}
