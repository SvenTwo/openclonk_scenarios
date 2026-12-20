func InitializeObjects()
{
	CreateObject(Goal_Melee);
	CreateObject(Rule_KillLogs);

	for (var team in [1, 2])
	{
		var flag = CreateObjectAbove(Goal_Flag, Scenario->RaceSideX(54, team), RACE_SURFACE_Y);
		flag->DisablePickup();
		flag->SetColor([RGB(63, 195, 255), RGB(229, 67, 77)][team - 1]);

		// Individually buried pieces in two staggered rows near the bottom.
		for (var deposit in [[84, 459], [103, 435], [114, 470], [127, 450], [143, 472],
		                     [151, 437], [167, 460], [183, 440], [192, 470], [207, 453]])
			CreateObject(Loam, Scenario->RaceSideX(deposit[0], team), deposit[1]);
		var rock_area = Scenario->RaceSideX(105, team);
		if (team == 2) rock_area -= 115;
		PlaceObjects(Rock, 7, "Earth", rock_area, 173, 116, 240);

		ItemSpawn->Create(Sword, Scenario->RaceSideX(180, team), RACE_SURFACE_Y - 12)->SetTeam(team);
		ItemSpawn->Create(Club, Scenario->RaceSideX(232, team), RACE_SURFACE_Y - 12)->SetTeam(team);
		ItemSpawn->Create(Javelin, Scenario->RaceSideX(284, team), RACE_SURFACE_Y - 12)->SetTeam(team);
	}
	Grass->Place(40, Shape->Rectangle(0, RACE_SURFACE_Y - 5, LandscapeWidth(), 10));

	var center = LandscapeWidth() / 2;
	for (var post in [[-102, Club], [-34, Bow], [34, Sword], [102, Club]])
	{
		var guard = CreateObjectAbove(Clonk, center + post[0], RACE_SURFACE_Y, NO_OWNER);
		guard.race_arena_guard = true;
		guard->SetName("Arena Guard");
		guard->SetColor(RGB(207, 142, 52));
		var weapon = guard->CreateContents(post[1]);
		if (post[1] == Bow)
		{
			weapon->CreateContents(Arrow);
			guard->CreateContents(Sword);
		}
		AI->AddAI(guard);
		AI->SetGuardRange(guard, center - RACE_ARENA_HALF, 0, 2 * RACE_ARENA_HALF, RACE_SURFACE_Y + 1);
	}

	var chest = CreateObjectAbove(Chest, center, RACE_SURFACE_Y);
	chest->CreateContents(Sword, 2);
	chest->CreateContents(Bow, 2);
	chest->CreateContents(Arrow, 2);
	chest->CreateContents(Blunderbuss, 2);
	chest->CreateContents(LeadBullet, 2);
	return true;
}
