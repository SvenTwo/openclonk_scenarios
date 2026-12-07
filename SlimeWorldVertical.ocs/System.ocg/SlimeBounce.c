global func SlimeWorldOnImpact(object obj, int material, int vertex, int x, int y, int direction, int xdir, int ydir)
{
	if (!(direction & CNAT_Bottom)) return;
	if (!(obj->GetCategory() & (C4D_Object | C4D_Living))) return;
	if (obj->GetID() == SlimeBall || obj->GetID() == SlimeArrow || obj->~IsExplosive() || obj->GetID() == SlimeEgg || obj->GetID() == SlimeMonster) return;

	var crew = obj->GetOCF() & OCF_CrewMember;
	var min_speed = 150;
	if (crew) min_speed = 250;
	if (ydir < min_speed || obj->GetProcedure() == "DIG") return;

	var rebound = -Min(ydir * 3 / 4, 600);
	if (crew)
	{
		var player = obj->GetController();
		if (GetPlayerControlState(player, CON_Down))
			rebound = -Min(ydir / 2, 400);
		else if (GetPlayerControlState(player, CON_Up))
			rebound = -Max(ydir * 5 / 4, SkyClimbLaunchSpeed(y));
	}
	if (obj->GetYDir(100) > rebound)
	{
		// The normal landing action may have put the Clonk back into Walk.
		if (crew && !obj->SetAction("Jump")) return;
		obj->SetYDir(rebound, 100);
	}

	// A single landing can hit slime with more than one vertex.
	if (obj.slime_bounce_frame == FrameCounter()) return;
	obj.slime_bounce_frame = FrameCounter();
	obj->Sound("Slime::SlimeBounce24", { volume = BoundBy(ydir / 8, 28, 75), pitch = BoundBy(15 - ydir / 35, -12, 12) });
}

// Give an Up bounce enough height to steer onto the next island on descent.
global func SkyClimbLaunchSpeed(int contact_y)
{
	var zoom = GetScenarioVal("MapZoom", "Landscape");
	for (var i = 0; i < GetLength(slime_climb_islands) - 1; ++i)
	{
		var island_y = slime_climb_islands[i][1] * zoom;
		if (Abs(contact_y - island_y) > 2 * zoom) continue;
		var rise = island_y - slime_climb_islands[i + 1][1] * zoom;
		if (rise > 40)
			return Sqrt(2 * GetGravity() * (rise + 65) * 100);
		return 0;
	}
	return 0;
}
