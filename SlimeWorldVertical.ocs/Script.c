protected func Initialize()
{
	var goal = CreateObject(Goal_Parkour, 0, 0, NO_OWNER);
	var mode = PARKOUR_CP_Check | PARKOUR_CP_Ordered | PARKOUR_CP_Respawn;
	var zoom = GetScenarioVal("MapZoom", "Landscape");
	var last = GetLength(slime_climb_islands) - 1;
	for (var i = 0; i <= last; ++i)
	{
		var island = slime_climb_islands[i];
		var x = island[0] * zoom + zoom / 2;
		var y = FindIslandSurface(x, island[1] * zoom, zoom) - 12;
		if (i == 0)
		{
			goal->SetStartpoint(x, y);
		}
		else if (i == last)
		{
			goal->SetFinishpoint(x, y);
		}
		else
		{
			var spawn_item = SlimeBall;
			if (i % 3 == 0)
			{
				goal->AddCheckpoint(x, y, mode);
				spawn_item = WallKit;
			}
			else if (i % 3 == 1)
				spawn_item = SlimeArrow;
			// Leave the flag clear and put the supply toward the next jump.
			var exit_dir = Sign(slime_climb_islands[i + 1][0] - island[0]);
			var spawn_x = x + exit_dir * 16;
			var spawn = ItemSpawn->Create(spawn_item, spawn_x, FindIslandSurface(spawn_x, island[1] * zoom, zoom) - 12);
			if (spawn && spawn_item != WallKit)
				spawn->SetClrModulation(RGB(115, 255, 120), 1);
		}
	}
	return true;
}

private func FindIslandSurface(int x, int y, int zoom)
{
	for (var offset = -zoom; offset <= zoom; ++offset)
		if (GBackSolid(x, y + offset)) return y + offset;
	return y;
}

protected func InitializePlayer(int plr)
{
	SetPlayerZoomByViewRange(plr, 480, nil, PLRZOOM_Direct | PLRZOOM_LimitMax);
	SetPlayerViewLock(plr, true);
	if (GetPlayerType(plr) == C4PT_User)
		ScheduleCall(nil, Scenario.ShowRaceIntro, 2 * 36, 1, plr);
	return true;
}

protected func OnPlayerRespawn(int plr, object checkpoint)
{
	var clonk = GetCrew(plr);
	if (!clonk) return;
	clonk->CreateContents(Shovel);
	clonk->CreateContents(Bow);
}

func ShowRaceIntro(int plr)
{
	var clonk = GetCursor(plr) ?? GetCrew(plr);
	if (!clonk) return;

	var text = Format("<c %x>%s:</c> %s", clonk->GetColor(), clonk->GetName(), "$RaceIntro$");
	CustomMessage(text, nil, plr, 150, 150, nil, GUI_MenuDeco, clonk->~GetPortrait() ?? clonk);
	Sound("Slime::LetsRunToTheEnd", {global = true, player = plr});
}

protected func OnGoalsFulfilled()
{
	CustomMessage("$RaceFinish$", nil, NO_OWNER, 150, 150, nil, GUI_MenuDeco);
	Sound("Slime::Phew_i_did_it", {global = true});
	// Let the finish clip play before the results screen.
	ScheduleCall(nil, Scenario.FinishSlimeWorld, 84, 1);
	return true;
}

func FinishSlimeWorld()
{
	GameOver();
}
