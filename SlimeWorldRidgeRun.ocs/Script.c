protected func Initialize()
{
	var goal = CreateObject(Goal_Parkour, 0, 0, NO_OWNER);
	var zoom = GetScenarioVal("MapZoom", "Landscape");
	var last = GetLength(ridge_pads) - 1;
	var mode = PARKOUR_CP_Check | PARKOUR_CP_Ordered | PARKOUR_CP_Respawn;
	for (var i = 0; i <= last; ++i)
	{
		var x = ridge_pads[i][0] * zoom + zoom / 2;
		var top = ridge_pads[i][1] * zoom;
		var y = RidgeSurface(x, top) - 12;
		if (i == 0)
		{
			goal->SetStartpoint(x, y);
			continue;
		}
		if (i == last)
			goal->SetFinishpoint(x, y);
		else
			goal->AddCheckpoint(x, y, mode);

		var statue_x = x + 57;
		if (i == last) statue_x = x - 57;
		CreateObjectAbove(SlimeStatue, statue_x, RidgeSurface(statue_x, top), NO_OWNER);
	}
	return true;
}

private func RidgeSurface(int x, int top)
{
	for (var y = top - 5; y <= top + 5; ++y)
		if (GBackSolid(x, y)) return y;
	return top;
}

protected func OnPlayerRespawn(int plr, object checkpoint)
{
	var clonk = GetCrew(plr);
	if (!clonk) return;
	clonk.ridge_spawn_protected_until = FrameCounter() + 3 * 36;
	var bow = clonk->CreateContents(Bow);
	if (bow) bow->CreateContents(Arrow);
	clonk->CreateContents(Sword);
	clonk->CreateContents(Shovel);
}

global func IsRidgeSpawnProtected()
{
	return FrameCounter() < (this.ridge_spawn_protected_until ?? 0);
}

protected func InitializePlayer(int plr)
{
	SetPlayerZoomByViewRange(plr, 740, nil, PLRZOOM_Direct | PLRZOOM_LimitMax);
	SetPlayerViewLock(plr, true);
	if (GetPlayerType(plr) == C4PT_User)
		ScheduleCall(nil, Scenario.ShowRaceIntro, 2 * 36, 1, plr);
	return true;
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
