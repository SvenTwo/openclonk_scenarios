protected func Initialize()
{
	var goal = CreateObject(Goal_Parkour, 0, 0, NO_OWNER);
	var mode = PARKOUR_CP_Check | PARKOUR_CP_Ordered | PARKOUR_CP_Respawn;
	var zoom = GetScenarioVal("MapZoom", "Landscape");
	var last = GetLength(slime_race_pads) - 1;
	for (var i = 0; i <= last; ++i)
	{
		var pad = slime_race_pads[i];
		var x = pad[0] * zoom + zoom / 2;
		var deck_y = pad[1] * zoom;
		var marker_y = FindRaceDeckFloor(x, deck_y, zoom) - 12;
		if (i == 0)
		{
			goal->SetStartpoint(x, marker_y);
			PlaceStartingSupplies(x, deck_y, zoom);
		}
		else if (i == last)
			goal->SetFinishpoint(x, marker_y);
		else
		{
			goal->AddCheckpoint(x, marker_y, mode);
			var spawn_item = Loam;
			if (i % 3 == 0) spawn_item = WallKit;
			ItemSpawn->Create(spawn_item, x + 23, FindRaceDeckFloor(x + 23, deck_y, zoom) - 12);
		}

		if (i < last)
		{
			var left = x + 16;
			var width = slime_race_pads[i + 1][0] * zoom - left - 16;
			PlaceObjects(Firestone, 8, "Slime", left, 0, width, LandscapeHeight());
			PlaceObjects(Dynamite, 4, "Slime", left, 0, width, LandscapeHeight());
			PlaceObjects(SlimeEgg, 5, "Slime", left, 0, width, LandscapeHeight());
		}
	}
	ScheduleCall(nil, Global.SlimeWorldRain, RandomX(125, 230), 1);
	return true;
}

// Zooming the map into landscape chunks can move the surface by a few pixels.
private func FindRaceDeckFloor(int x, int deck_y, int zoom)
{
	for (var y = deck_y - 5 * zoom; y <= deck_y + 4 * zoom; ++y)
		if (GBackSolid(x, y)) return y;
	return deck_y;
}

private func PlaceStartingSupplies(int x, int deck_y, int zoom)
{
	var cabin = CreateObjectAbove(WoodenCabin, x - 31, FindRaceDeckFloor(x - 31, deck_y, zoom), NO_OWNER);
	if (cabin) cabin->MakeInvincible();
	var chest = CreateObjectAbove(Chest, x + 25, FindRaceDeckFloor(x + 25, deck_y, zoom), NO_OWNER);
	if (chest)
	{
		chest->CreateContents(Pickaxe);
		chest->CreateContents(Hammer);
		chest->CreateContents(Axe);
		chest->CreateContents(DynamiteBox);
		chest->CreateContents(Firestone, 12);
		chest->CreateContents(Dynamite, 8);
		chest->CreateContents(Loam, 4);
	}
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
	if (clonk) clonk->CreateContents(Shovel);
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

global func SlimeWorldRain()
{
	for (var i = RandomX(1, 3); i > 0; --i)
	{
		// Keep the starting deck clear.
		var x = RandomX(120, LandscapeWidth() - 12);
		if (!GBackSky(x, 8)) continue;
		var ball = CreateObject(SlimeBall, x, 8, NO_OWNER);
		if (!ball) continue;
		ball->SetXDir(RandomX(-35, 35), 100);
		ball->SetYDir(175, 100);
	}
	ScheduleCall(nil, Global.SlimeWorldRain, RandomX(180, 330), 1);
}
