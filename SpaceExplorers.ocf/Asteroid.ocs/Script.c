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
	if (SCENPAR_Difficulty == 2)
	{
		ship = CreateObject(LunarLander, 1960, Ground(1960) - 247);
		ship->BeginApproach(1960, Ground(1960), false);
	}
	else ship = CreateObjectAbove(MiningShip, 1960, Ground(1960));
	ship->CreateContents(Dynamite, 24);
	ship->CreateContents(DynamiteBox, 3);
	ship->CreateContents(Pickaxe, 2);
	ship->CreateContents(Hammer, 2);
	ship->CreateContents(Axe, 2);
	ship->CreateContents(GrappleBow, 2);
	ship->CreateContents(Boompack, 6);
	ship->CreateContents(Wood, 16);
	ship->CreateContents(Metal, 8);
	ship->CreateContents(Rock, 8);
	ship->CreateContents(Loam, 4);
	ship->CreateContents(Arrow, 2);
	ship->CreateContents(LeadBullet, 2);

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
	if (ship->GetID() == LunarLander && !ship.landed)
	{
		ship->Board(crew);
		CustomMessage(Format("%s|Land on the flat shelf with green readings.", ship.Description), nil, plr);
	}
	SetPlayerZoomByViewRange(plr, 560, 0, PLRZOOM_Direct | PLRZOOM_Set);
}
