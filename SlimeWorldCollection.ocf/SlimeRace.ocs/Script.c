protected func Initialize()
{
	var goal = CreateObject(Goal_Parkour);
	var zoom = GetScenarioVal("MapZoom", "Landscape");
	var mode = PARKOUR_CP_Check | PARKOUR_CP_Ordered | PARKOUR_CP_Respawn;
	var supplies = [Loam, Firestone, WallKit];
	for (var i = 0; i < GetLength(race_flags); ++i)
	{
		var x = race_flags[i] * zoom;
		var floor_y = 62 * zoom;
		var base = CreateObject(Basement, x, floor_y + 4);
		base->SetWidth(22 * zoom);
		base->MakeInvincible();
		var y = floor_y - 12;
		if (!i) goal->SetStartpoint(x, y);
		else if (i == GetLength(race_flags) - 1)
		{
			goal->SetFinishpoint(x, y);
			break;
		}
		else goal->AddCheckpoint(x, y, mode);

		var pickup = x + 14 * zoom;
		ItemSpawn->Create(supplies[i % 3], pickup, RaceSurface(pickup) - 10);
		for (var offset in [56, 102])
		{
			var wx = x + (offset + RandomX(-2, 2)) * zoom;
			CreateObject(SlimeMonster, wx, RaceSurface(wx) - 14);
		}
	}
	// Two roof mounts in each armed third, with a little variation in spacing.
	var third = LandscapeWidth() / 3;
	var index = 0;
	for (var section in [1, 2])
		for (var slot in [1, 3])
		{
			var mount = section * third + slot * third / 4 + RandomX(-8, 8) * zoom;
			var roof = 6 * zoom;
			for (var width in [44, 30])
			{
				var support = CreateObject(Basement, mount, roof + 4);
				support->SetWidth(width);
				support->MakeInvincible();
				roof += 8;
			}
			// Four evenly spaced speeds from one third to full speed, in ninths.
			CreateObject(Cannon, mount, roof + 8)->MountOnRoof(section, 3 + 2 * index);
			++index;
		}

	var buried = 68 * zoom;
	PlaceObjects(Loam, 65, "Earth", 0, buried, LandscapeWidth(), LandscapeHeight() - buried);
	PlaceObjects(Rock, 45, "Earth", 0, buried, LandscapeWidth(), LandscapeHeight() - buried);
	PlaceObjects(Firestone, 32, "Earth", 0, buried, LandscapeWidth(), LandscapeHeight() - buried);
	return true;
}

private func RaceSurface(int x)
{
	var y = LandscapeHeight() / 3;
	while (y < LandscapeHeight() && !GBackSolid(x, y)) ++y;
	return y;
}

protected func OnPlayerRespawn(int plr, object checkpoint)
{
	var clonk = GetCrew(plr);
	if (!clonk) return;
	clonk.race_safe_until = FrameCounter() + 5 * 36;
	clonk->CreateContents(Shovel);
	clonk->CreateContents(Club);
	clonk->CreateContents(Loam);
}

protected func InitializePlayer(int plr)
{
	SetPlayerZoomByViewRange(plr, 520, 400, PLRZOOM_Direct | PLRZOOM_LimitMax | PLRZOOM_LimitMin);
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
