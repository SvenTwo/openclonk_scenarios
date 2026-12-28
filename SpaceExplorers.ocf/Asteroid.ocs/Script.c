static control;
static ship;

private func Ground(int x)
{
	// Only the bottom 72 map rows contain terrain.
	var y = LandscapeHeight() - 72 * 4;
	while (y < LandscapeHeight() && !GBackSolid(x, y)) ++y;
	return y;
}

func Initialize()
{
	if (!LandscapeWrapX() || LandscapeWrapY()) FatalError("Planet requires horizontal wrapping only.");
	// Fixed display pixels, independent of the projected world's camera.
	CreateObject(Jupiter, 238, 125);
	CreateObject(DistantSun, 740, 104);
	control = CreateObject(MissionControl, 1960, Ground(1960) - 130);
	control->Prepare(false, [[Dynamite, 4, 12], [DynamiteBox, 1, 2], [Pickaxe, 1, 1], [Hammer, 1, 1], [Axe, 1, 0], [GrappleBow, 1, 1],
	                         [Boompack, 2, 4], [Wood, 4, 8], [Metal, 4, 8], [Rock, 4, 0], [Loam, 2, 4], [Arrow, 2, 0]]);

	CreateObjectAbove(Catapult, 52, Ground(52));
	for (var x in [LandscapeWidth() - 27, LandscapeWidth() - 21, 26, 32, 74, 80])
		CreateObjectAbove(Rock, x, Ground(x));
	for (var x in [LandscapeWidth() - 105, LandscapeWidth() - 32, 92])
		CreateObjectAbove(DynamiteBox, x, Ground(x));
	for (var x in [LandscapeWidth() - 149, LandscapeWidth() - 39, 103, 108])
		CreateObjectAbove(Dynamite, x, Ground(x));
	for (var x in [LandscapeWidth() - 164, 80, 121, 149])
		CreateObjectAbove(Boompack, x, Ground(x) - 6);
	CreateObjectAbove(Wipf, 136, Ground(136));
}

func LaunchMission(int selection)
{
	if (selection == 3)
	{
		// Pick a ridge close to the landing shelf with a walkable approach.
		var site = SpaceBase->Site(300);
		for (var x = 340; x <= 580; x += 40)
		{
			var candidate = SpaceBase->Site(x);
			if (candidate.access < site.access) site = candidate;
		}
		ship = SpaceBase->Deploy(site);
		return ship;
	}
	if (selection)
	{
		ship = CreateObject(LunarLander, 1960, Ground(1960) - 247);
		if (selection == 1) ship->UseV1();
		ship->BeginApproach(1960, Ground(1960), false);
	}
	else ship = CreateObjectAbove(MiningShip, 1960, Ground(1960));
	return ship;
}

func RockRumble()
{
	SoundAt("Environment::Disasters::EarthquakeEnd", Random(LandscapeWidth()), LandscapeHeight() - 100, {volume = 18, pitch = -20});
	ScheduleCall(nil, Scenario.RockRumble, 36 * RandomX(35, 70));
}

func StartMission(int selection)
{
	ScheduleCall(nil, Scenario.RockRumble, 36 * 30);
	control = nil;
	if (selection == 3) return;
	if (!selection) return ship->Launch(ship->GetPilot(), true);
	ship->StartFlight();
	CustomMessage(Format("%s|Land on the flat shelf with green readings.", ship.Description), nil, NO_OWNER, 0, 108, 0xc2f7ff, nil, nil, MSG_Top | MSG_HCenter, 450);
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	// Start within sight of one another across the wrap seam.
	var x = 20;
	if (plr != GetPlayerByIndex(0)) x = LandscapeWidth() - 40;
	crew->SetPosition(x, Ground(x) - 13);
	crew->MakeInvincible();
	SpaceHelmet->Equip(crew);
	crew->CreateContents(Pickaxe);
	crew->CreateContents(Blunderbuss)->CreateContents(LeadBullet);
	crew->CreateContents(Bow)->CreateContents(Arrow);
	crew->CreateContents(Shovel);
	crew->CreateContents(DynamiteBox);

	var cannon_x = NormalizeX(x - 18);
	var cannon = CreateObjectAbove(Cannon, cannon_x, Ground(cannon_x) - 8, plr);
	cannon->CreateContents(PowderKeg);

	for (var plan in [Flagpole, Basement, Sawmill, ToolsWorkshop, Foundry, WindGenerator,
	                  SteamEngine, Elevator, Chest, WoodenBridge, Metal, Loam, Hammer, Axe, Shovel, Pickaxe])
		SetPlrKnowledge(plr, plan);
	if (control) control->WaitForLaunch(crew);
	else if (ship->GetID() == SpaceBase) ship->Board(crew);
	else if (ship->GetID() == LunarLander && !ship.landed)
	{
		ship->Board(crew);
		CustomMessage(Format("%s|Land on the flat shelf with green readings.", ship.Description), nil, plr);
	}
	if (!control && ship.camera_range) MissionCamera->Lock(plr, ship.camera_range, 0);
	else if (!control) MissionCamera->Surface(plr);
}
