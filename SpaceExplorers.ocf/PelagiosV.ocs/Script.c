static control;
static dive_time;
static habitat, lander, survey_goal, survey_stage;

func Initialize()
{
	SetTemperature(0);
	CreateObject(Jupiter, 238, 125);
	CreateObject(DistantSun, 740, 104);
	CreateObject(Rule_NoPowerNeed);
	CreateObject(Rule_FastPump)->SetPumpSpeed(160);
	control = CreateObject(MissionControl, LandscapeWidth() / 4, PelagoMist->EntryY());
	control->Prepare(true, [[Hammer, 1, 1], [Pipe, 2, 4], [Wood, 5, 10], [Metal, 6, 12], [Rock, 4, 4], [IceWallKit, 4, 12],
	                        [Loam, 2, 4], [Shovel, 1, 0], [Pickaxe, 1, 0], [GrappleBow, 1, 1], [Bread, 4, 4], [Lantern, 2, 2]]);
	var sea = PelagoMist->SeaY();
	PelagoMist->Cover(sea);
	// Spread the school around the planet, clear of the undersides of the caps.
	for (var x = 96; x < LandscapeWidth(); x += 192)
		CreateObject(Veilfin, x, sea + RandomX(65, 150))->SetPattern((x / 192) % 4);

	// One patrol every other trench, with all four sizes represented.
	for (var i = 0; i < 8; ++i)
		CreateObject(ExplosiveFish, 192 + 384 * i, sea + RandomX(60, 120))->SetSize(i % 4);

	// Grow from the seabed upward, ignoring the ice overhead and leaving the pump sumps clear.
	for (var x = 15; x < LandscapeWidth(); x += RandomX(36, 72))
	{
		if (Abs(x % 192 - 96) < 22) continue;
		var y = LandscapeHeight() - 1;
		while (y > sea && !GBackLiquid(x, y)) --y;
		// Embed the root line eight pixels below the local floor, including on steep lips.
		while (y < LandscapeHeight() - 9 && !GBackSolid(x, y + 8)) ++y;
		if (y > sea + 64 && GBackSolid(x, y + 8) && GBackLiquid(x, y - 60))
			CreateObject(GlassCoral, x, y - 22)->Grow(Random(3));
	}
}

func LaunchMission(int selection)
{
	survey_goal = CreateObject(Goal_Script);
	survey_goal->SetMissionAccess("SpacePelagios");
	survey_goal->SetName("A spark in the deep");
	if (selection == 3)
	{
		// Leave room for the recovery shuttle on the same ice shelf.
		var pole = LandscapeWidth() / 4;
		habitat = SpaceBase->Deploy(SpaceBase->Site(pole - 62));
		var pad = SpaceBase->Site(pole + 60);
		lander = CreateObjectAbove(MiningShip, pad.x, pad.level);
		lander.landed = true;
		CreateObject(PelagoLights)->Follow(lander);
		lander->SetHatchOpen(true);
		survey_goal->SetOverlayPicture(SpaceBase);
		return habitat;
	}
	var craft = MiningShip;
	if (selection) craft = LunarLander;
	survey_goal->SetOverlayPicture(craft);

	var sea = PelagoMist->SeaY();
	// The shuttle travels three pixels sideways for every two pixels of descent.
	var lead = 465 + PelagoMist->UpperDepth() * 3 / 2;
	lander = CreateObject(craft, LandscapeWidth() / 4 - lead, PelagoMist->EntryY());
	if (craft == LunarLander)
	{
		if (selection == 1) lander->UseV1();
		SetWind(26);
		lander->BeginApproach(LandscapeWidth() / 4, sea - 24, true);
	}
	else lander->BeginApproach(sea);
	CreateObject(PelagoLights)->Follow(lander);
	return lander;
}

func StartMission(int selection)
{
	control = nil;
	if (habitat) return OnIce();
	lander->StartFlight();
	Briefing(0);
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	SpaceHelmet->Equip(crew);
	crew->SetMaxBreath(36 * 120);
	crew->AddTimer("SuitBreathing", 54);
	crew->CreateContents(Shovel);
	crew->CreateContents(IceWallKit);
	crew->CreateContents(Pickaxe);
	for (var plan in [Pump, Flagpole, Basement, WindGenerator, Chest, Compensator, ToolsWorkshop])
		SetPlrKnowledge(plr, plan);
	if (control) control->WaitForLaunch(crew);
	else if (habitat) habitat->Board(crew);
	else if (!survey_stage) lander->Board(crew);
	else crew->SetPosition(lander->GetX(), lander->GetY() + 16);
	if (!control && lander.camera_range) MissionCamera->Lock(plr, lander.camera_range, 0);
	else if (!control) MissionCamera->Surface(plr);
	if (!control && lander) ScheduleCall(nil, Scenario.ShowBriefing, 24, 1, plr);
}

private func Briefing(int stage)
{
	if (stage != survey_stage)
	{
		if (stage == 2 && survey_stage == 1) Sound("UI::Ding", {global = true, volume = 55, pitch = 22});
		if (stage == 4) Sound("UI::Confirmed", {global = true, volume = 66});
	}
	survey_stage = stage;
	var hints = [
		"Land on an ice cap. Steer left or right, Up to hover. Press Down over the ice to deploy the landing gear.",
		"Dive off the ice and watch for translucent fish. Your suit has two minutes of air.",
		"Mysterious Fish shock swimmers! Put the intake in a pit and seal it from inside with ice panels. Pump it dry.",
		"Pick up the stranded Mysterious Fish with both hands before it flops back into water.",
		"Carry the fish back to your spacecraft and press Interact to return home.",
		"Specimen secure. Leaving Pelagios V for home."
	];
	var approach = "Approach: fly over either polar ice shelf. Press Down to land.";
	if (habitat)
	{
		approach = "Your supplies are in the base. The return shuttle is parked beside it.";
		hints[3] = "Pick up the stranded Mysterious Fish before it escapes.";
		hints[4] = "Carry the fish to the habitat or parked shuttle and press Interact to deliver it.";
		if (lander->FindContents(Veilfin)) hints[4] = "Fish delivered. Interact with the parked shuttle to fly home.";
	}
	if (lander->GetID() == LunarLander)
	{
		hints[0] = LunarLander.Description;
		approach = "Land on ice. Tilt against the wind to slow down, then level out. Green readings mean a safe approach. Keep drift within 8, fall within 10 and tilt within 11 degrees.";
	}
	survey_goal.Description = Format("<c 8deaff>%s</c>||%s||%s||%s||%s", hints[stage],
		approach,
		"Survey: approach from above to herd a Mysterious Fish down into a pit. Stay back to avoid its shock. Red spiky fish chase divers and explode.",
		"Capture: build a pump on the cap with a hammer, 1 wood and 3 metal. It needs no generator. Connect a source pipe, drop its end in the low center of a pit, and discharge outside it. From inside the pit, aim straight up and overlap ice panels from rim to rim.",
		"Recovery: plan a way out before picking up the fish. You need both hands to carry it. Return to your spacecraft and press Interact.");
	survey_goal.hint = hints[stage];
	for (var i = 0; i < GetPlayerCount(); ++i) ShowBriefing(GetPlayerByIndex(i));
}

func ShowBriefing(int plr)
{
	CustomMessage(survey_goal.hint, nil, plr, 0, 108, 0xc2f7ff, nil, nil, MSG_Top | MSG_HCenter, 450);
}

func OnIce()
{
	dive_time = [];
	SetPlayList("@IceShelf.ogg", nil, true, 800, 10000);
	Briefing(1);
	ScheduleCall(nil, Scenario.IceCreak, 36 * 19);
	ScheduleCall(nil, Scenario.CheckSurvey, 12, 0x7fffffff);
}

func IceCreak()
{
	if (survey_stage >= 5) return;
	var sea = PelagoMist->SeaY();
	for (var x in [LandscapeWidth() / 4, 3 * LandscapeWidth() / 4])
		if (GetMaterial(x, sea) == Material("Ice"))
			SoundAt("Hits::IceHit*", x, sea, {volume = 19, pitch = -68});
	ScheduleCall(nil, Scenario.IceCreak, 36 * RandomX(22, 48));
}

func LifeDetected()
{
	if (survey_stage == 1) Briefing(2);
}

func SampleSecured()
{
	if (survey_stage > 0 && survey_stage < 4) Briefing(4);
}

// Poll with the survey. Require a second underwater and a second clear
// before switching back, so swimming at the surface keeps a steady score.
private func UpdateDiveMusic()
{
	for (var i = 0; i < GetPlayerCount(); ++i)
	{
		var plr = GetPlayerByIndex(i);
		var crew = GetPlayer(plr)->GetCursor();
		var diving = crew && !crew->Contained() && crew->GBackLiquid(0, -6);
		var old = dive_time[plr] ?? 0;
		var now = Max(old - 1, 0);
		if (diving) now = Min(old + 1, 3);
		if (old == now) continue;
		dive_time[plr] = now;
		if (now == 3) SetPlayList("@BelowTheIce.ogg", plr, true, 800, 10000);
		if (now == 0) SetPlayList("@IceShelf.ogg", plr, true, 800, 10000);
	}
}

func CheckSurvey()
{
	UpdateDiveMusic();
	var dry = false;
	for (var fish in FindObjects(Find_ID(Veilfin)))
	{
		if (fish->Contained()) return;
		if (fish.Collectible) dry = true;
		if (survey_stage == 1 && fish->FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Distance(116)))
			LifeDetected();
	}
	if (dry && survey_stage != 3) Briefing(3);
	if (!dry && survey_stage >= 3) Briefing(2);
}

func DeliverToHabitat(object crew)
{
	var fish = crew->GetCarryHeavy();
	if (!fish || fish->GetID() != Veilfin || !habitat || !lander || !lander.landed) return false;
	if (!fish->Enter(lander)) return false;
	habitat->Sound("Library_FlightAudio::Airlock", {volume = 65});
	Briefing(4);
	return true;
}

func CanDepart(object crew, object ship)
{
	return crew->FindContents(Veilfin) || ship->FindContents(Veilfin);
}

func Departing()
{
	ClearScheduleCall(nil, Scenario.CheckSurvey);
	MissionControl->FlightMusic();
	Briefing(5);
}
func Recovered()
{
	Sound("UI::Cleared", {global = true, volume = 72});
	// The habitat transfers the sample to the hold. Direct boarding leaves it with the carrier.
	var specimen = lander->FindContents(Veilfin);
	if (!specimen)
		for (var passenger in FindObjects(Find_Container(lander), Find_OCF(OCF_CrewMember)))
		{
			specimen = passenger->FindContents(Veilfin);
			if (specimen) break;
		}
	CreateObject(MissionControl)->ShowRecovery(specimen);
}

func FinishRecovery()
{
	survey_goal->Fulfill();
}
