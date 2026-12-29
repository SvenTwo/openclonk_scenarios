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

func LaunchMission(int selection)
{
	var x = LandscapeWidth() / 4;
	var site = SpaceBase->Site(x, 520);
	for (var dx = -40; dx <= 40; dx += 10)
	{
		var candidate = SpaceBase->Site(x + dx, 520);
		if (candidate.access < site.access) site = candidate;
	}
	habitat = SpaceBase->Deploy(site);
	PlantWillows(x);
	for (var entry in [[Axe, 2], [PowderKeg, 1], [DynamiteBox, 2], [Boompack, 6], [Loam, 4]])
		habitat->CreateContents(entry[0], entry[1]);
	return habitat;
}

private func PlantWillows(int center)
{
	for (var side in [-1, 1])
		for (var i = 0; i < 3; ++i)
		{
			// Pick the least steep ash patch in each band without grading it.
			var best = 100, root_x, root_y;
			for (var dx = 110 + i * 47; dx < 152 + i * 47; dx += 2)
			{
				var x = center + side * dx, y = SeaY() - 160;
				while (y < SeaY() && !GBackSolid(x, y)) ++y;
				if (GetMaterial(x, y) != Material("Ashes")) continue;
				var score = Random(4);
				for (var offset in [-8, -3, 3, 8])
				{
					if (!GBackSolid(x + offset, y + 2)) score += 8;
					if (GBackSolid(x + offset, y - 2)) score += 8;
				}
				if (score >= best) continue;
				best = score;
				root_x = x;
				root_y = y;
			}
			if (best == 100) continue;
			// Place the mesh foot three pixels below the first exposed ash pixel.
			var tree = CreateObjectAbove(AshWillow, root_x, root_y + 3);
			if ((i + (side > 0)) % 2) tree->SetGraphics("B");
			tree->StartWind();
		}
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	SpaceHelmet->Equip(crew);
	for (var item in [Hammer, Shovel, Pickaxe, DynamiteBox, GrappleBow]) crew->CreateContents(item);
	for (var plan in [VenosWorkshop, VenosFoundry, VenosRocket, Basement, Chest, WoodenBridge, Metal,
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
	mission_goal.Description = "Take an axe from the habitat and chop ember willows for wood. Level a building site near the habitat at 90 degrees. Build an orbital foundry with four rocks and two wood. Mine ore and coal to smelt metal for the workshop and rocket. No power is needed.||The gold island is halfway around Venos in either direction. Blast out nuggets and smelt fifteen into five bars.||Build a V1 rocket on clear ground using your hammer. Interact to load gold and a powder keg, then launch with the crew.";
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
