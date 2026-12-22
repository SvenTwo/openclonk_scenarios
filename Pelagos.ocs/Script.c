static lander, survey_goal, survey_stage;

func Initialize()
{
	SetTemperature(0);
	CreateObject(Jupiter, 238, 125);
	CreateObject(DistantSun, 740, 104);
	CreateObject(Rule_NoPowerNeed);
	CreateObject(Rule_FastPump)->SetPumpSpeed(160);
	survey_goal = CreateObject(Goal_Script);
	survey_goal->SetName("A spark in the deep");
	survey_goal->SetOverlayPicture(MiningShip);
	Briefing(0);

	var sea = LandscapeHeight() - 66 * 4;
	lander = CreateObject(MiningShip, LandscapeWidth() / 4 - 465, sea - 152);
	lander->BeginApproach(sea);
	for (var supply in [[Hammer, 4], [Pipe, 16], [Wood, 30], [Metal, 48], [Rock, 24],
	                    [WallKit, 24], [Loam, 16], [Shovel, 4], [Pickaxe, 4], [GrappleBow, 3],
	                    [DynamiteBox, 2], [Bread, 12], [Lantern, 6]])
		lander->CreateContents(supply[0], supply[1]);

	// Each trench has a resident. Two lie directly under each cap.
	for (var x = 96; x < LandscapeWidth(); x += 192)
	{
		var y = sea + 80;
		while (y < LandscapeHeight() && GBackLiquid(x, y)) ++y;
		CreateObject(Veilfin, x, y - 18);
	}
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	crew->SetSkin(2); // The alchemist's coat forms the pressure suit.
	crew->SetColor(0xffffff);
	crew->AttachMesh(SpaceHelmet, "skeleton_head", "main",
	                 Trans_Mul(Trans_Translate(900, 0, 0), Trans_Rotate(90, 1, 0, 0), Trans_Rotate(90, 0, 1, 0), Trans_Scale(800)));
	crew->SetMaxBreath(36 * 120);
	crew->SetLightRange(112, 45);
	crew->CreateContents(Shovel);
	crew->CreateContents(WallKit);
	crew->CreateContents(Pickaxe);
	for (var plan in [Pump, Flagpole, Basement, WindGenerator, Chest, Compensator, ToolsWorkshop])
		SetPlrKnowledge(plr, plan);
	if (!survey_stage) lander->Board(crew);
	else crew->SetPosition(lander->GetX(), lander->GetY() + 16);
	SetPlayerZoomByViewRange(plr, 490, 0, PLRZOOM_Direct | PLRZOOM_Set);
	ScheduleCall(nil, Scenario.ShowBriefing, 24, 1, plr);
}

private func Briefing(int stage)
{
	survey_stage = stage;
	var hints = [
		"Land on an ice cap. Steer left or right, Up to hover. Press Down over the ice to deploy the landing gear.",
		"Dive off the ice and search the seabed for faint blue light. Your suit has two minutes of air.",
		"Veilfins shock swimmers! Put the intake in a pit and seal it from inside with a wall kit. Pump it dry.",
		"Collect the stranded veilfin on the dry floor. Return to the shuttle with it.",
		"Use the veilfin to open the ice roof. Swim back to the shuttle and interact to launch.",
		"Specimen secure. Leaving Pelagos for home."
	];
	survey_goal.Description = Format("<c 8deaff>%s</c>||%s||%s||%s||%s", hints[stage],
		"Approach: fly over either polar ice shelf. Press Down to land.",
		"Survey: look in the pits near the seabed. Watch your air and avoid electrical discharges.",
		"Capture: build a pump on the cap with a hammer, 1 wood and 3 metal. It needs no generator. Connect a source pipe, drop its end in the low center of a pit, and discharge outside it. Stay inside and aim a wall kit straight up between the two rims to seal the pit.",
		"Recovery: pick up the fish and use it beneath the ice roof to open a passage. Swim back and interact with the shuttle. All supplies are in its hold.");
	survey_goal.hint = hints[stage];
	for (var i = 0; i < GetPlayerCount(); ++i) ShowBriefing(GetPlayerByIndex(i));
}

func ShowBriefing(int plr)
{
	CustomMessage(survey_goal.hint, nil, plr, 0, 108, 0xc2f7ff, nil, nil, MSG_Top | MSG_HCenter, 450);
}

func OnIce()
{
	Briefing(1);
	ScheduleCall(nil, Scenario.CheckSurvey, 12, 0x7fffffff);
}

func LifeDetected()
{
	if (survey_stage == 1) Briefing(2);
}

func SampleSecured()
{
	if (survey_stage > 0 && survey_stage < 4) Briefing(4);
}

func CheckSurvey()
{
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

func Departing()
{
	ClearScheduleCall(nil, Scenario.CheckSurvey);
	Briefing(5);
}
func Recovered() { survey_goal->Fulfill(); }
