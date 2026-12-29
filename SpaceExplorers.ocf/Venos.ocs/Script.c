static control, habitat, mission_goal, rocket;

private func SeaY() { return LandscapeHeight() - 84 * 4; }

func Initialize()
{
	CreateObject(Rule_NoPowerNeed);
	CreateObject(Venus, 565, -35);
	CreateObject(DistantSun, 615, 100)->SetObjDrawTransform(1650, 0, 0, 0, 1650, 0);
	control = CreateObject(MissionControl, LandscapeWidth() / 4, SeaY() - 180);
	control->Prepare(false, [], {
		name = "Venos", headline = "09    /    Venos", graphics = "Venos", fixed = true, selection = 3,
		report = "The supply ship left us on a ridge above a sea of lava. Across the planet, our instruments picked up a vein of gold. Watch the surface for bursts of molten rock.",
		objective = "Bring five gold bars home. Build a V1 rocket and save a powder keg for liftoff."
	});
}

// Map pixels expand to irregular edges. Trim the tops of the three basalt
// shelves so construction checks have a continuous five-pixel footing.
private func Terrace(int x, int y)
{
	ClearFreeRect(x - 46, y - 18, 92, 18);
	DrawMaterialQuad("Rock-rock_smooth", x - 46, y, x + 46, y, x + 46, y + 12, x - 46, y + 12);
}

func LaunchMission(int selection)
{
	var x = LandscapeWidth() / 4;
	Terrace(x - 164, SeaY() - 52);
	Terrace(x + 164, SeaY() - 52);
	Terrace(3 * x, SeaY() - 80);
	var site = SpaceBase->Site(x, 520);
	for (var dx = -40; dx <= 40; dx += 10)
	{
		var candidate = SpaceBase->Site(x + dx, 520);
		if (candidate.access < site.access) site = candidate;
	}
	habitat = SpaceBase->Deploy(site);
	for (var entry in [[Wood, 32], [Metal, 8], [Rock, 8], [Coal, 6], [PowderKeg, 2],
	                   [DynamiteBox, 5], [Boompack, 10], [Loam, 16], [GrappleBow, 2], [WallKit, 6]])
		habitat->CreateContents(entry[0], entry[1]);
	return habitat;
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	SpaceHelmet->Equip(crew);
	for (var item in [Hammer, Shovel, Pickaxe, DynamiteBox, GrappleBow]) crew->CreateContents(item);
	for (var plan in [VenosWorkshop, Foundry, VenosRocket, Basement, Chest, WoodenBridge, Metal,
	                  GoldBar, Hammer, Shovel, Pickaxe, Axe, Torch, Lantern, Ropeladder, Barrel, PowderKeg, Dynamite, GrappleBow, WallKit, Loam])
		SetPlrKnowledge(plr, plan);
	if (control) control->WaitForLaunch(crew);
	else habitat->Board(crew);
}

func StartMission()
{
	control = nil;
	mission_goal = CreateObject(Goal_Script);
	mission_goal->SetName("Gold for the return flight");
	mission_goal->SetOverlayPicture(GoldBar);
	mission_goal.Description = "Our base at 90 degrees holds tools, wood, fuel and boompacks. Mine ore and coal here. Build a workshop for tools or a foundry for bars. No power is needed.||The gold island is halfway around Venos in either direction. Blast out nuggets and smelt fifteen into five bars.||Build a V1 rocket on clear ground using your hammer. Interact to load gold and a powder keg, then launch with the crew.";
	CustomMessage("Cross the lava sea and bring home five gold bars. Check the goal for your flight plan.", nil, NO_OWNER, 0, 105, 0xffcf88, nil, nil, MSG_Top | MSG_HCenter, 440);
	SetPlayList("@CinderRun.ogg;@Caldera.ogg", nil, true, 1200);
	ScheduleCall(nil, Scenario.Erupt, 16, 0x7fffffff);
}

func Erupt()
{
	var x = Random(LandscapeWidth()), y = SeaY();
	if (GetMaterial(x, y + 6) != Material("DuroLava") || GBackSemiSolid(x, y - 5)) return;
	var ball = CreateObject(LavaChunk, x, y - 7);
	if (ball) ball->Eject();
}

func Departing(object ship)
{
	rocket = ship;
	ClearScheduleCall(nil, Scenario.Erupt);
	MissionControl->FlightMusic();
	ScheduleCall(nil, Scenario.TrackRocket, 1, 145);
}

func TrackRocket()
{
	if (rocket) MissionCamera->Orbit(rocket, rocket.outbound, 145);
}

func Recovered()
{
	if (rocket && rocket->ContentsCount(GoldBar) >= 5) mission_goal->Fulfill();
}
