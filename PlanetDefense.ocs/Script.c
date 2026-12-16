/* Planet Defense. The courtyard spans the wrap seam at longitude zero. */

// Set to false to play the scheduled waves instead of launching test meteors.
static const PlanetDefenseTest = true;
static raiders, test_drop;

static statue, west_gate, east_gate, goal, ground_y;
static emplacements, status_gui, last_status;
static waves, wave, pending, countdown, finished;

func Initialize()
{
	goal = CreateObject(Goal_PlanetDefense);
	CreateScriptPlayer("$Raiders$", RGB(64, 198, 28), 2, CSPF_NoEliminationCheck | CSPF_NoScenarioInit | CSPF_NoScenarioSave | CSPF_Invisible, Goal_PlanetDefense);
	raiders = [
		{Name = "$Blob$", Icon = WinterSlime},
		{Name = "$Spitter$", Icon = WinterSlime, Graphics = "Red"},
		{Name = "$Wipf$", Icon = Wipf},
		{Name = "$Scout$", Icon = Sword, Skin = CSKIN_Alchemist, Scale = 720, Energy = 30},
		{Name = "$Archer$", Icon = Bow, Skin = CSKIN_Farmer, Scale = 1150, Energy = 45},
		{Name = "$Ogre$", Icon = Club, Skin = CSKIN_Alchemist, Material = "Clonk_Ogre", Scale = 1630, Energy = 90}
	];
	if (PlanetDefenseTest) OpenMeteorPanel();
	status_gui = GuiOpen({
		Style = GUI_Multiple | GUI_IgnoreMouse | GUI_TextHCenter | GUI_TextVCenter,
		Left = "50% - 10em", Right = "50% + 10em", Top = "6.5em", Bottom = "9.1em",
		BackgroundColor = 0x90101b32, Text = ""
	});
	ground_y = LandscapeHeight() - 41 * 4;
	var w = LandscapeWidth();
	// Level the courtyard and approaches after map-to-landscape roughening.
	for (var x in [0, w - 150])
	{
		ClearFreeRect(x, ground_y - 14, 150, 24);
		DrawMaterialQuad("Earth", x, ground_y, x + 150, ground_y, x + 150, ground_y + 12, x, ground_y + 12);
	}
	CreateObject(PlanetKeep, 0, ground_y - 60);
	west_gate = MakeGate(w - 116);
	east_gate = MakeGate(116);
	statue = CreateObjectAbove(Idol, 0, ground_y);
	statue->SetMeshMaterial("SantaMarble");
	statue.Touchable = 0;
	CreateObject(SantaCap, 0, ground_y - 35);
	emplacements = [];
	GUI_Controller->ShowWealth();
	for (var side in [-1, 1])
	{
		for (var def in [Cannon, Catapult])
		{
			var offset = 84;
			if (def == Catapult) offset = 45;
			var pad = CreateObject(DefensePad, NormalizeX(side * offset), ground_y - 4);
			pad->Setup(def, side);
			PushBack(emplacements, pad);
		}
		for (var pos = 168; pos < w / 2; pos += RandomX(46, 68))
		{
			var tree_x = NormalizeX(pos * side);
			var y = ground_y - 88;
			while (y < LandscapeHeight() && !GBackSolid(tree_x, y)) ++y;
			if (y >= ground_y + 34 || GetMaterial(tree_x, y) == Material("Ice")) continue;
			var fir = CreateObject(WinterFir, tree_x, y + 2);
			fir->SetCon(RandomX(69, 100));
		}
	}

	for (var x = 80; x < w; x += 250)
	{
		var cloud = CreateObject(Cloud, x, ground_y - RandomX(126, 162));
		cloud->SetCon(100);
		var scale = RandomX(390, 510);
		cloud->SetObjDrawTransform(scale, 0, 0, 0, scale, 0);
		cloud->SetCloudRGB(154, 192, 239);
		cloud->SetPrecipitation("Snow", 30);
	}
	ScheduleCall(nil, Scenario.SweepSnow, 108, 999999);

	// Pair each landing longitude with a passenger. Boompacks fly straight to Santa.
	var jumper = 0, spitter = 1, wipf = 2, scout = 3, archer = 4, ogre = 5;
	waves = [
		{Drops = [[-200, jumper], [200, jumper]], Interval = 112},
		{Drops = [[180, jumper], [-220, wipf], [224, jumper], [-176, scout]], Interval = 88},
		{Drops = [[-180, scout], [190, spitter], [-230, wipf], [210, jumper], [-158, scout]], Interval = 74, Rockets = 1},
		{Drops = [[218, archer], [-184, jumper], [172, scout], [-228, spitter], [155, wipf], [-166, archer]], Interval = 62, Rockets = 2},
		{Drops = [[-220, ogre], [218, spitter], [-184, archer], [170, wipf], [-160, jumper], [229, scout], [-206, spitter], [152, ogre]], Interval = 51, Rockets = 3}
	];
	wave = 0;
	pending = 0;
	countdown = 36 * 9;
	ScheduleCall(nil, Scenario.TickDefense, 6, 999999);
}

func SweepSnow()
{
	// Only clear the air immediately above the flat foundation and tower tops.
	for (var x in [0, LandscapeWidth() - 148])
		ClearFreeRect(x, ground_y - 5, 148, 5);
	for (var gate_x in [116, LandscapeWidth() - 116])
		ClearFreeRect(gate_x - 16, ground_y - 90, 32, 5);
}

private func MakeGate(int x)
{
	var y = ground_y - 80;
	DrawMaterialQuad("Brick", x - 16, y - 5, x + 16, y - 5, x + 16, y, x - 16, y);
	var inside = 1;
	if (x < LandscapeWidth() / 2) inside = -1;
	CreateObject(MetalLadder, x + inside * 19, ground_y - 42)->SetLength(11);
	var gate = CreateObject(StoneDoor, x, ground_y - 20);
	gate->SetComDir(COMD_Down);
	gate->SetAutoControl(1);
	return gate;
}

func InitializePlayer(int plr)
{
	var crew = GetCrew(plr);
	if (!crew || GetPlayerType(plr) != C4PT_User) return;
	var side = -1;
	if (plr != GetPlayerByIndex(0, C4PT_User)) side = 1;
	crew->SetPosition(NormalizeX(side * 26), ground_y - 14);
	crew->CreateContents(Bow)->CreateContents(Arrow);
	DoWealth(plr, 100);
	CreateObject(Homebase, 0, 0, plr);
	SetPlayerZoomByViewRange(plr, 620, 0, PLRZOOM_Direct | PLRZOOM_Set);
	crew->PlayerMessage(plr, "$Hint$");
}

func GiveRandomAttackTarget(object attacker) { return statue; }

private func Health(object obj, int maximum)
{
	if (!obj) return 0;
	return Max(0, 100 - obj->GetDamage() * 100 / maximum);
}

func TickDefense()
{
	if (finished || !GetPlayerCount(C4PT_User)) return;
	if (!statue || statue->GetDamage() >= 180) return FinishDefense(false);
	var status;
	if (PlanetDefenseTest)
		status = "$Testing$";
	else if (countdown > 0)
	{
		countdown -= 6;
		status = Format("$Prepare$", wave + 1, GetLength(waves), (countdown + 35) / 36);
		if (!countdown) LaunchWave();
	}
	else
	{
		status = Format("$Wave$", wave, GetLength(waves));
		if (!pending && !FindObject(Find_Or(Find_ID(PlanetMeteor), Find_ID(DefenseBoomAttack),
		                                   Find_And(Find_Property("MeteorRaider"), Find_OCF(OCF_Alive)))))
		{
			if (wave == GetLength(waves)) return FinishDefense(true);
			countdown = 36 * 7;
			for (var plr in GetPlayers(C4PT_User))
			{
				DoWealth(plr, 55);
				if (GetCrew(plr)) GetCrew(plr)->DoEnergy(25);
			}
		}
	}
	var text = Format("$Status$", status, Health(west_gate, 180), Health(statue, 180), Health(east_gate, 180));
	if (text != last_status)
	{
		last_status = text;
		GuiUpdate({Text = text}, status_gui);
	}
}

private func LaunchWave()
{
	var data = waves[wave];
	++wave;
	pending = GetLength(data.Drops) + (data.Rockets ?? 0);
	for (var i = 0; i < GetLength(data.Drops); ++i)
		ScheduleCall(nil, Scenario.SpawnThreat, 1 + i * data.Interval, 1, data.Drops[i][0], false, data.Drops[i][1]);
	for (var i = 0; i < (data.Rockets ?? 0); ++i)
		ScheduleCall(nil, Scenario.SpawnThreat, 36 + i * 108, 1, (-1 + 2 * (i % 2)) * 92, true);
}

func SpawnThreat(int x, bool rocket, int enemy)
{
	if (finished || !statue) return;
	if (!PlanetDefenseTest) --pending;
	x = NormalizeX(x);
	if (rocket)
	{
		var pack = CreateObject(DefenseBoomAttack, x, ground_y - 320);
		pack.FlySpeed = 95;
		pack->SetTarget(statue);
	}
	else
		CreateObject(PlanetMeteor, x, ground_y - 310).Passenger = enemy;
	for (var plr in GetPlayers(C4PT_User))
	{
		var cursor = GetCursor(plr);
		if (cursor) CreateObject(GUI_GoalArrow, x, ground_y, plr)->ShowWave(cursor, x, ground_y - 200, 54);
	}
}

private func OpenMeteorPanel()
{
	test_drop = 0;
	var menu = {Style = GUI_Multiple, Left = "0.5em", Right = "8.6em", Top = "100%-15em", Bottom = "100%-0.5em", BackgroundColor = 0xb5101b32};
	for (var i = 0; i < GetLength(raiders); ++i)
	{
		var info = raiders[i];
		menu[Format("Drop%d", i)] = {
			Top = Format("%dem", 2*i), Bottom = Format("%dem-0.1em", 2*i+2),
			BackgroundColor = {Std = 0xc5273c56, Hover = 0xff426990},
			OnMouseIn = GuiAction_SetTag("Hover"), OnMouseOut = GuiAction_SetTag("Std"),
			OnClick = GuiAction_Call(Scenario, "TestMeteor", i),
			Icon = {Style = GUI_IgnoreMouse, Right = "2em", Symbol = info.Icon, GraphicsName = info.Graphics},
			Label = {Style = GUI_IgnoreMouse | GUI_TextVCenter, Left = "2.2em", Text = info.Name}
		};
	}
	menu.Side = {Top = "12em", Style = GUI_TextHCenter | GUI_TextVCenter | GUI_IgnoreMouse, Text = "$Alternate$"};
	GuiOpen(menu);
}

func TestMeteor(int index)
{
	if (!PlanetDefenseTest || index < 0 || index >= GetLength(raiders)) return;
	// Space successive drops apart so a rapid test volley can hatch on both slopes.
	var sites = [-184, 184, -224, 224, -261, 261];
	SpawnThreat(sites[test_drop], false, index);
	test_drop = (test_drop + 1) % GetLength(sites);
}

func HatchRaider(int index, int x, int y)
{
	var info = raiders[index];
	var obj;
	if (info.Icon == WinterSlime)
	{
		obj = CreateObject(WinterSlime, x, y - 2);
		obj->StartRaid(!!info.Graphics);
	}
	else if (info.Icon == Wipf)
	{
		obj = CreateObject(Wipf, x, y - 7);
		obj->StartRaid();
	}
	else
		obj = WinterAI->Launch(info, x, y, GetPlayerByIndex(0, C4PT_Script));
	obj.MeteorRaider = true;
}

private func FinishDefense(bool won)
{
	finished = true;
	GuiClose(status_gui);
	ClearScheduleCall(nil, Scenario.TickDefense);
	ClearScheduleCall(nil, Scenario.SpawnThreat);
	if (won)
	{
		goal.won = true;
		CustomMessage("$Won$");
	}
	else
	{
		if (statue) statue->RemoveObject();
		RemoveAll(Find_ID(SantaCap));
		CustomMessage("$Lost$");
		for (var plr in GetPlayers(C4PT_User)) EliminatePlayer(plr);
	}
	GameOver();
}

// Use the object and visual portions of an explosion only. There is no
// BlastFree, landscape ignition or global terrain modification here.
func DefenseBlast(object source, int radius)
{
	var x = source->GetX(), y = source->GetY();
	ExplosionEffect(radius, x, y);
	for (var obj in FindObjects(Find_Distance(radius, x, y), Find_NoContainer(), Find_Exclude(source)))
		if (obj && (obj->GetAlive() || obj->GetID() == StoneDoor || obj == statue || obj->~IsVehicle()))
			obj->BlastObject(radius, NO_OWNER);
}

func FillHomebase(object base)
{
	base->SetQuickbuyItems([Bow, Cannon, Catapult, Rock, Bread, Hammer, Sword, Blunderbuss, nil, nil]);
	base->AddCaption("$Courtyard$");
	base->AddHomebaseItem({ extra_width = 2, item = Cannon, cost = 80, desc = "$CannonDesc$" });
	base->AddHomebaseItem({ extra_width = 2, item = Catapult, cost = 55, desc = "$CatapultDesc$" });
	base->AddHomebaseItem({ extra_width = 2, item = Rock, name = "$Reload$", cost = 15, desc = "$ReloadDesc$" });
	base->AddHomebaseItem({ extra_width = 2, item = Hammer, name = "$Repair$", cost = 30, desc = "$RepairDesc$" });
	base->AddCaption("$Supplies$");
	base->AddHomebaseItem({ extra_width = 2, item = Bread, cost = 10, desc = "$HealDesc$" });
	base->AddHomebaseItem({ extra_width = 2, item = Sword, cost = 20 });
	base->AddHomebaseItem({ extra_width = 2, item = Blunderbuss, cost = 45 });
	base->AddHomebaseItem({ extra_width = 2, item = Bow, cost = 5 });
	base->AddHomebaseItem(new Homebase.ITEMTYPE_Technology {
		extra_width = 2, name = "$Faster$", item = Homebase_Icon, graphics = "LoadSpeed%d", costs = [40, 75],
		desc = "$FasterDesc$", tech = "LoadSpeed", tiers = 2 });
}

func BuyDefenseItem(int plr, id item)
{
	var crew = GetCursor(plr);
	if (!crew) return false;
	if (item == Cannon || item == Catapult)
	{
		var nearest;
		for (var pad in emplacements)
			if (pad.Kind == item && !pad.Machine && (!nearest || ObjectDistance(crew, pad) < ObjectDistance(crew, nearest)))
				nearest = pad;
		if (!nearest) return false;
		return nearest->Install(plr);
	}
	if (item == Hammer)
	{
		var repaired = false;
		for (var obj in [west_gate, east_gate, statue])
			if (obj && obj->GetDamage())
			{
				obj->DoDamage(-Min(60, obj->GetDamage()));
				repaired = true;
			}
		return repaired;
	}
	if (item == Bread)
	{
		if (crew->GetEnergy() >= crew.MaxEnergy / 1000) return false;
		crew->DoEnergy(45);
		return true;
	}
	if (item == Rock)
	{
		var changed = false;
		for (var pad in emplacements)
			if (pad.Machine && pad.Machine->Refill(10)) changed = true;
		for (var weapon in FindObjects(Find_Or(Find_ID(Bow), Find_ID(Blunderbuss))))
			if (Restock(weapon)) changed = true;
		return changed;
	}
	if (crew->FindContents(item) || crew->ContentsCount() >= 5) return false;
	var equipment = crew->CreateContents(item);
	if (!equipment) return false;
	if (item != Sword) Restock(equipment);
	return true;
}

private func Restock(object weapon)
{
	var def = Arrow;
	if (weapon->GetID() == Blunderbuss) def = LeadBullet;
	var ammo = weapon->FindContents(def);
	if (!ammo) return !!weapon->CreateContents(def);
	if (ammo->GetStackCount() >= ammo->MaxStackCount()) return false;
	ammo->SetStackCount(ammo->MaxStackCount());
	return true;
}
