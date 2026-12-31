// The camera stays at (800,600). Combat uses a 1000 x 500 flight corridor.
// Velocities are tenths of a pixel per tick, including inherited fragment motion.
static pilots, threats, rounds, crates, belt_camera, belt_goal, clock_tick, maw, departure, destination;
static const BeltStart = 210;
static const WaveLength = 900;
static const BossTime = BeltStart + 4 * WaveLength;

// Keep a single cue looping until the next wave changes the playlist.
func BeltMusic(string cue, int fade)
{
	SetPlayList({PlayList = cue, MusicBreakChance = 0}, nil, true, fade);
}

func Initialize()
{
	pilots = []; threats = []; rounds = []; crates = [];
	clock_tick = departure = 0;
	BeltMusic("@DriftSignal.ogg", 0);
	belt_camera = CreateObject(MissionCamera, 800, 600);
	belt_goal = CreateObject(Goal_Script);
	belt_goal->SetMissionAccess("SpaceBelt");
	belt_goal->SetName("Cross the asteroid belt");
	belt_goal->SetOverlayPicture(MiningShip);
	belt_goal.Description = "Steer with the movement keys. Hold Use or Interact for rapid fire.||Green repairs hull damage. Gold upgrades your guns. Blue upgrades your engines.||Blast the rockets before they hit!";
	ScheduleCall(nil, Scenario.Fly, 1, 0x7fffffff);
}

func InitializePlayer(int plr)
{
	var player = GetPlayer(plr), crew = player->GetCrew(0);
	if (!crew) return;
	var ship = CreateObject(MiningShip, 470, 600 + 90 * GetLength(pilots), plr);
	ship->SetCategory(C4D_StaticBack);
	ship.Plane = 470;
	// The shuttle hull has no player-colour material. Match the tint to the HUD.
	ship.tint = 0xffa8eaff;
	ship.callsign = "<c 88e4ff>BLUE</c>";
	if (GetLength(pilots))
	{
		ship.tint = 0xffffae77;
		ship.callsign = "<c ffa468>AMBER</c>";
	}
	ship->SetClrModulation(ship.tint);
	ship->Board(crew);
	ship->SetGearStowed(true, true);
	ship.MeshTransformation = Trans_Scale(680);
	// Handle held keys before normal crew input can reset the fixed camera.
	AddEffect("BeltControl", crew, 100, 0, crew);
	for (var ctrl in [CON_InteractNext_Left, CON_InteractNext_Right, CON_InteractNext_CycleObject, CON_InteractNext_Stop])
		player->SetControlEnabled(ctrl, false);
	RemoveAll(Find_ID(GUI_Controller), Find_Owner(plr));
	ship.hull = 10;
	ship.power = 1;
	ship.drive = ship.cooldown = ship.shield = 0;
	PushBack(pilots, ship);
	MissionCamera->Lock(plr, 1080, 650);
	player->SetViewTarget(belt_camera, true);
	ship.hud = GuiOpen({
		Player = plr, Style = GUI_Multiple | GUI_IgnoreMouse,
		Left = "0%", Top = "0%", Right = "100%", Bottom = "100%",
		stats = {Top = "91%", Bottom = "97%", Left = "16%", Right = "84%", BackgroundColor = 0xdd09172a,
		         Style = GUI_TextHCenter | GUI_TextVCenter},
		track = {Top = "97%", Bottom = "97.6%", Left = "16%", Right = "84%", BackgroundColor = 0xff223552,
		         fill = {Right = "0%", BackgroundColor = 0xff54eede}},
		notice = {Top = "15%", Bottom = "27%", Left = "6%", Right = "94%", Style = GUI_TextHCenter | GUI_TextVCenter}
	});
	UpdatePanel(ship);
}

func RemovePlayer(int plr)
{
	for (var ship in pilots)
		if (ship && ship->GetOwner() == plr)
		{
			GuiClose(ship.hud);
			ship->RemoveObject();
		}
}

func Announce(string message)
{
	for (var ship in pilots)
		if (ship) GuiUpdate({notice = {Text = message}}, ship.hud);
}

func UpdatePanel(object ship)
{
	var progress = Min(90, clock_tick * 90 / BossTime);
	var label = Format("BELT  %d%%", progress);
	var color = 0xff54eede;
	if (maw)
	{
		progress = 100 * maw.hp / maw.total;
		label = Format("<c ff815c>THE MAW  %d%%</c>", progress);
		color = 0xffff5433;
	}
	if (departure) { progress = 100; label = "BELT CLEAR"; }
	var tint = "65ffce";
	if (ship.hull <= 3) tint = "ff584e";
	var line = Format("<c %s>HULL  %d/10</c>     <c ffc354>GUN  %d</c>     <c 75cdff>DRIVE  %d</c>     %s",
	                  tint, ship.hull, ship.power, ship.drive + 1, label);
	if (GetLength(pilots) > 1) line = Format("%s    %s", ship.callsign, line);
	GuiUpdate({stats = {Text = line}, track = {fill = {Right = Format("%d%%", progress), BackgroundColor = color}}}, ship.hud);
}

func Sprite(string graphics, int x, int y, int size)
{
	var obj = CreateObject(BeltSprite, x, y);
	if (graphics) obj->SetGraphics(graphics);
	obj.Plane = 460;
	var scale = size * 1000 / 160;
	obj->SetObjDrawTransform(scale, 0, 0, 0, scale, 0);
	return obj;
}

func Launch(array list, object obj, int vx, int vy, int radius)
{
	obj.px = 10 * obj->GetX();
	obj.py = 10 * obj->GetY();
	obj.vx = vx; obj.vy = vy;
	obj.radius = radius;
	obj.age = 0;
	PushBack(list, obj);
	return obj;
}

func MoveBody(object obj)
{
	obj.px += obj.vx;
	obj.py += obj.vy;
	obj->SetPosition(obj.px / 10, obj.py / 10);
	++obj.age;
	if (!Inside(obj->GetX(), 200, 1430) || !Inside(obj->GetY(), 245, 955))
		obj->RemoveObject();
}

func Burst(object obj, int size)
{
	obj->CreateParticle("Magic", 0, 0, PV_Random(-35, 27), PV_Random(-30, 30), PV_Random(9, 29),
	  {Size = PV_Linear(size, 0), R = 255, G = PV_Linear(218, 49), B = 37, Alpha = PV_Linear(255, 0), BlitMode = GFX_BLIT_Additive}, 17);
	if (size >= 10) obj->Sound("Fire::Blast?", {volume = Min(90, size * 2)});
}

func Bolt(object from, int dx, int dy, int vx, int vy, bool friendly)
{
	var kind = "Shot", size = 21;
	if (friendly) { kind = "Beam"; size = 16; }
	var bolt = Launch(rounds, Sprite(kind, from->GetX() + dx, from->GetY() + dy, size), vx, vy, 6);
	bolt.friendly = friendly;
	bolt.Plane = 480;
	if (friendly) bolt->SetObjDrawTransform(180, 0, 0, 0, 65, 0);
}

func FlyShip(object ship)
{
	var x = 0, y = 0;
	if (ship.right) ++x;
	if (ship.left) --x;
	if (ship.down) ++y;
	if (ship.up) --y;
	var speed = 6 + ship.drive;
	if (x && y) speed = speed * 7 / 10;
	ship->SetPosition(BoundBy(ship->GetX() + x * speed, 350, 1245), BoundBy(ship->GetY() + y * speed, 372, 828));
	ship->CreateParticle("Magic", -37, PV_Random(-3, 9), PV_Random(-46, -23), PV_Random(-4, 4), 13,
	  {Size = PV_Linear(13, 0), R = 120, G = 222, B = 255, Alpha = PV_Linear(232, 0), BlitMode = GFX_BLIT_Additive}, 4);
	if (ship.shield)
	{
		--ship.shield;
		if (ship.shield % 4 == 0) ship->SetClrModulation((ship.tint & 0xffffff) | 0x66000000);
		if (ship.shield % 4 == 2 || !ship.shield) ship->SetClrModulation(ship.tint);
	}
	if (ship.cooldown) --ship.cooldown;
	if (clock_tick < 80 || ship.cooldown) return;
	ship.cooldown = 11;
	if (ship.fire || ship.alt_fire || ship.interact_fire) ship.cooldown = 6;
	ship->Sound("UI::Tick", {volume = 30, pitch = 45});
	Bolt(ship, 36, 0, 145, 0, true);
	if (ship.power >= 2) Bolt(ship, 27, -9, 145, -6, true);
	if (ship.power >= 3) Bolt(ship, 27, 9, 145, 6, true);
	if (ship.power >= 4) Bolt(ship, 35, 6, 145, 0, true);
}

func HitPilot(object ship)
{
	if (ship.shield) return;
	ship.shield = 43;
	--ship.hull;
	if (maw) ship.hull = Max(0, ship.hull - 1);
	Burst(ship, 15);
	UpdatePanel(ship);
	if (ship.hull > 0) return;
	GuiClose(ship.hud);
	var plr = ship->GetOwner();
	Burst(ship, 46);
	ship->RemoveObject();
	GetPlayer(plr)->Eliminate();
}

func Supply(int type, int x, int y)
{
	var item = Sprite(["Repair", "Gun", "Drive"][type], x, y, 34);
	item.bonus = type;
	Launch(crates, item, -34, 0, 17);
}

func CollectSupply(object item)
{
	MoveBody(item);
	if (!item) return;
	for (var ship in pilots)
		if (ship && ObjectDistance(ship, item) < 48)
		{
			if (item.bonus == 1 && ship.power < 4) ++ship.power;
			else if (item.bonus == 2 && ship.drive < 3) ++ship.drive;
			else ship.hull = Min(10, ship.hull + 2);
			ship->Sound("UI::Ding");
			UpdatePanel(ship);
			item->RemoveObject();
			return;
		}
}

func Rock(int x, int y, int tier, int vx, int vy)
{
	var obj = Launch(threats, CreateObject(MissionControl, x, y), vx, vy, [14, 28, 47][tier]);
	obj.Plane = 450;
	obj.tier = tier;
	obj.spin = Random(360);
	obj.hp = [1, 2, 4][tier];
	RotateRock(obj);
}

func RotateRock(object obj)
{
	obj.MeshTransformation = Trans_Mul(Trans_Scale(obj.radius * 205), Trans_Rotate(obj.spin + obj.age * (3 - obj.tier), 1, 2, 1));
}

func Raider(int type, int y)
{
	var foe = Sprite([nil, "Bat", "Crawler"][type], 1350, y, [58, 66, 79][type]);
	Launch(threats, foe, [-28, -34, -19][type], 0, [23, 25, 34][type]);
	foe.kind = type;
	foe.hp = [3, 3, 7][type];
	foe.lane = y;
}

func NearestPilot(object foe)
{
	var best;
	for (var ship in pilots)
		if (ship && (!best || ObjectDistance(ship, foe) < ObjectDistance(best, foe))) best = ship;
	return best;
}

func Aim(object foe, object target)
{
	return Angle(foe->GetX(), foe->GetY(), target->GetX(), target->GetY());
}

func Volley(object foe, int angle, int count, int spread, int speed)
{
	foe->Sound("Animals::Zap::Zap?", {volume = 39});
	for (var i = 0; i < count; ++i)
	{
		var a = angle + (2 * i - count + 1) * spread / 2;
		Bolt(foe, 0, 0, Sin(a, speed), -Cos(a, speed), false);
	}
}

func Attack(object foe)
{
	var t = foe.age, target = NearestPilot(foe);
	if (!target) return;
	if (foe.rocket)
	{
		// Limited steering and fuel let pilots dodge past the nose.
		if (t < 105) foe.heading += BoundBy(Normalize(Aim(foe, target) - foe.heading, -180), -2, 2);
		foe.vx = Sin(foe.heading, 53);
		foe.vy = -Cos(foe.heading, 53);
		var a = foe.heading - 270;
		foe->SetObjDrawTransform(Cos(a, 215), -Sin(a, 215), 0, Sin(a, 215), Cos(a, 215), 0);
		foe->CreateParticle("Magic", 0, 0, 0, 0, 10, {Size = PV_Linear(12, 0), G = 119, B = 10});
		if (t > 225) foe->RemoveObject();
		return;
	}
	if (foe == maw)
	{
		foe.vx = -BoundBy(foe->GetX() - 1140, 0, 25);
		foe.py = 6000 + Sin(t * 2, 1380);
		foe.MeshTransformation = Trans_Rotate(-62 + Sin(t * 2, 19), 0, 1, 0);
		if (t < 85) return;
		var angry = 0;
		if (foe.hp * 2 < foe.total) angry = 1;
		if (t % 68 == 22) Volley(foe, Aim(foe, target), 5 + 2 * angry, 14, 42);
		if (t % 150 == 90)
		{
			for (var side in [-1, 1])
			{
				var rocket = Sprite("Rocket", foe->GetX() - 40, foe->GetY() + 50 * side, 34);
				rocket.rocket = true;
				rocket.heading = 270 - side * 36;
				rocket.hp = 2;
				Launch(threats, rocket, -50, 0, 14);
			}
			foe->Sound("Fire::BlastFirework");
		}
		if (angry && t % 90 == 0) Volley(foe, 270 + Sin(t, 12), 8, 10, 33);
		return;
	}
	if (foe.tier != nil) { RotateRock(foe); return; }
	if (foe.kind == 0)
	{
		foe.py = foe.lane * 10 + Sin(t * 2, 590);
		if (t % 76 == 28) Volley(foe, Aim(foe, target), 1, 0, 57);
	}
	if (foe.kind == 1)
	{
		foe.py = foe.lane * 10 + Sin(t * 4, 1030);
		if (t % 90 == 40) Volley(foe, 270, 3, 18, 46);
	}
	if (foe.kind == 2 && t % 140 >= 50 && t % 140 <= 90 && !(t % 10))
		Volley(foe, 270 + t % 140 - 70, 1, 0, 50);
}

func BreakApart(object foe)
{
	var x = foe->GetX(), y = foe->GetY();
	Burst(foe, foe.radius);
	if (foe.tier > 0)
	{
		// Split about the parent's velocity, preserving the average trajectory.
		for (var side in [-1, 1])
			Rock(x, y + side * foe.radius / 2, foe.tier - 1, foe.vx + 5 * side, foe.vy + 17 * side);
	}
	else if (foe == maw)
	{
		departure = 1;
		BeltMusic("@DriftSignal.ogg", 1600);
		Announce("Belt clear!  Setting course for Pelagios V.");
	}
	else if (!foe.rocket && foe.kind != nil && !Random(5)) Supply(Random(3), x, y);
	foe->RemoveObject();
}

func CheckThreat(object foe)
{
	Attack(foe);
	if (!foe) return;
	MoveBody(foe);
	if (!foe) return;
	for (var ship in pilots)
		if (ship && ObjectDistance(ship, foe) < 20 + foe.radius)
		{
			HitPilot(ship);
			if (foe != maw) BreakApart(foe);
			return;
		}
}

func CheckShot(object bolt)
{
	MoveBody(bolt);
	if (!bolt) return;
	if (bolt.friendly)
	{
		for (var foe in threats)
			if (foe && ObjectDistance(bolt, foe) <= foe.radius + bolt.radius)
			{
				Burst(bolt, 5);
				bolt->RemoveObject();
				if (--foe.hp <= 0) BreakApart(foe);
				return;
			}
	}
	else for (var ship in pilots)
		if (ship && ObjectDistance(bolt, ship) < 27)
		{
			HitPilot(ship);
			bolt->RemoveObject();
			return;
		}
}

func Waves()
{
	if (clock_tick == 10) Announce("Approaching the asteroid belt!|Steer with movement keys. Hold Use or Interact for rapid fire.");
	if (clock_tick == 175) Announce("");
	if (clock_tick == 268) Announce("<c ffc354>Gold: gun</c>    <c 75cdff>Blue: engines</c>    <c 65ffce>Green: repair</c>");
	if (clock_tick == 385) Announce("");
	if (clock_tick < BeltStart) return;
	var wave = (clock_tick - BeltStart) / WaveLength;
	var t = (clock_tick - BeltStart) % WaveLength;
	if (wave == 2 && !t) BeltMusic("@RockSlalom.ogg", 1300);
	if (wave >= 4)
	{
		if (clock_tick > BossTime && !t) Supply(0, 1320, RandomX(410, 790));
		if (clock_tick == BossTime)
		{
			BeltMusic("@TheMaw.ogg", 550);
			maw = Launch(threats, CreateObject(BeltBoss, 1350, 600), -25, 0, 79);
			maw.Plane = 455;
			maw.total = maw.hp = 105 * ObjectCount(Find_ID(MiningShip));
		}
		return;
	}
	// Leave the end of each formation open for fragments and a warning.
	if (t == 756) Announce(["Space Wipfs! Dodge their aimed shots.", "Jet bats! Slip between their volleys.",
	                        "Armoured beetles! Watch for sweeping fire.", "The Maw! Shoot down its homing rockets."][wave]);
	if (t == 895) Announce("");
	if (t == 60 || t == 405 || t == 666)
	{
		// Reward leaving the centre lane. Alternate sides for each pass.
		var side = 1;
		if ((wave + t / 300) % 2) side = -1;
		Supply([1, 2, 0][t / 300], 1310, 600 + side * RandomX(85, 177));
	}
	if (t >= 610) return;
	if (t % 145 == 0)
	{
		var lane = RandomX(440, 750);
		Rock(1350, lane, 2, -RandomX(29, 40), RandomX(-5, 5));
		if (lane > 600) Rock(1340, 400, 1, -44, 6);
		else Rock(1340, 800, 1, -44, -6);
	}
	if ((t + 70) % 290 == 0)
	{
		var gap = Random(4);
		for (var i = 0; i < 5; ++i)
			if (i != gap && i != gap + 1) Rock(1310 + 20 * Abs(i - 2), 395 + i * 100, 1, -38, 0);
	}
	if (wave == 3 && t % 210 == 90) Raider(0, RandomX(470, 730));
	if (wave && t % 170 == 12) Raider(wave - 1, RandomX(470, 730));
	if (wave > 1 && t % 250 == 90) Raider(wave - 2, RandomX(470, 730));
}

func Arrive()
{
	if (departure == 1)
	{
		for (var list in [threats, rounds, crates])
			for (var obj in list) if (obj) obj->RemoveObject();
		destination = CreateObject(MissionControl, 1440, 600);
		destination->SetGraphics("Pelagos");
		destination.Plane = 400;
		for (var ship in pilots) if (ship)
		{
			ship->SetClrModulation(ship.tint);
			ship.origin_x = ship->GetX(); ship.origin_y = ship->GetY();
			UpdatePanel(ship);
		}
	}
	destination->SetPosition(Max(947, 1440 - 4 * departure), 600);
	destination.MeshTransformation = Trans_Mul(Trans_Scale(32000), Trans_Rotate(departure / 2, 0, 1, 0));
	var travel = BoundBy(departure - 90, 0, 145);
	for (var ship in pilots) if (ship)
	{
		ship->SetPosition(ship.origin_x + (947 - ship.origin_x) * travel / 145, ship.origin_y + (600 - ship.origin_y) * travel / 145);
		ship.MeshTransformation = Trans_Mul(Trans_Rotate(Min(90, travel * 2), 0, 1, 0), Trans_Scale(680 - travel * 4));
		if (travel == 145) ship.Visibility = VIS_None;
	}
	if (++departure == 258) belt_goal->Fulfill();
}

func Fly()
{
	++clock_tick;
	SetSkyTransform([1000, 0, -500 * clock_tick, 0, 1000, 0]);
	if (departure) { Arrive(); return; }
	if (!(clock_tick % 3))
		CreateParticle("Magic", 1380, RandomX(275, 925), -34, 0, 340, {Size = RandomX(1, 3), Alpha = 177, R = 165, G = 211});
	Waves();
	for (var ship in pilots) if (ship)
	{
		FlyShip(ship);
		if (!(clock_tick % 5)) UpdatePanel(ship);
	}
	for (var i = GetLength(threats) - 1; i >= 0; --i)
		if (threats[i]) CheckThreat(threats[i]); else RemoveArrayIndex(threats, i);
	for (var j = GetLength(rounds) - 1; j >= 0; --j)
		if (rounds[j]) CheckShot(rounds[j]); else RemoveArrayIndex(rounds, j);
	for (var k = GetLength(crates) - 1; k >= 0; --k)
		if (crates[k]) CollectSupply(crates[k]); else RemoveArrayIndex(crates, k);
}
