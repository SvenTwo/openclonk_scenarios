// The camera stays at (800,600). Combat uses a 1000 x 500 flight corridor.
// Velocities are tenths of a pixel per tick, including inherited fragment motion.
static pilots, threats, rounds, crates, belt_camera, belt_goal, clock_tick, boss, departure, destination;
static portrait, radio, radio_end;
static difficulty;

// Speed and enemy health are percentages of the original Normal settings.
static const BeltLevels = [
	{Hull = 14, Speed = 80, Health = 75, GroupSize = 2, Gap = 170, Interval = 220, Riders = 4},
	{Hull = 10, Speed = 100, Health = 100, GroupSize = 3, Gap = 134, Interval = 170, Riders = 6},
	{Hull = 8, Speed = 120, Health = 125, GroupSize = 4, Gap = 96, Interval = 135, Riders = 8}
];

func EnemyHealth(int hp)
{
	return (hp * difficulty.Health + 50) / 100;
}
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
	difficulty = BeltLevels[BoundBy(SCENPAR_Difficulty, 1, 3) - 1];
	pilots = []; threats = []; rounds = []; crates = [];
	clock_tick = departure = 0;
	BeltMusic("@DriftSignal.ogg", 0);
	belt_camera = CreateObject(MissionCamera, 800, 600);
	belt_goal = CreateObject(Goal_Script);
	belt_goal->SetMissionAccess("SpaceBelt");
	belt_goal->SetName("Cross the asteroid belt");
	belt_goal->SetOverlayPicture(MiningShip);
	belt_goal.Description = "Steer with the movement keys. Hold Use or Interact for rapid fire.||Green repairs hull damage. Gold upgrades your guns. Blue upgrades your engines.||Shoot the riders first, then the snowball. Only the dragon's head is vulnerable.";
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
	ship.hull = difficulty.Hull;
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
	if (boss)
	{
		progress = 100 * boss.hp / boss.total;
		label = Format("SNOW  %d%%", progress);
		if (boss.dragon) label = Format("<c ff815c>DRAGON  %d%%</c>", progress);
		else if (RiderCount())
		{
			label = Format("RIDERS  %d", RiderCount());
			progress = 100 * RiderCount() / difficulty.Riders;
		}
		color = 0xffff5433;
	}
	if (departure) { progress = 100; label = "BELT CLEAR"; }
	var tint = "65ffce";
	if (ship.hull <= 3) tint = "ff584e";
	var line = Format("<c %s>HULL  %d/%d</c>     <c ffc354>GUN  %d</c>     <c 75cdff>DRIVE  %d</c>     %s",
	                  tint, ship.hull, difficulty.Hull, ship.power, ship.drive + 1, label);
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
	ship->Sound("Belt::Pulse?", {volume = 19, pitch = RandomX(-5, 5)});
	Bolt(ship, 36, 0, 145, 0, true);
	if (ship.power >= 2) Bolt(ship, 27, -9, 145, -6, true);
	if (ship.power >= 3) Bolt(ship, 27, 9, 145, 6, true);
	if (ship.power >= 4) Bolt(ship, 35, 6, 145, 0, true);
}

func HitPilot(object ship, int damage)
{
	// A charged beam still hits during the brief shield after ordinary impacts.
	if (ship.shield && !damage) return;
	ship.shield = 43;
	ship.hull = Max(0, ship.hull - Max(1, damage));
	ship->Sound("Belt::Hull?", {volume = 90});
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
	// Keep the escort moving with the pickup. Never spawn rocks on top of
	// a pilot when a destroyed enemy drops a bonus inside the arena.
	if (x < 1300) return;
	for (var side in [-1, 1])
	{
		Rock(x - 42, y + side * 76, 1, item.vx, 0);
		Rock(x + 53, y + side * 55, 0, item.vx, 0);
	}
	Rock(x - 107, y, 1, item.vx, 0);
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
			else ship.hull = Min(difficulty.Hull, ship.hull + 2);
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
	return obj;
}

func RotateRock(object obj)
{
	obj.MeshTransformation = Trans_Mul(Trans_Scale(obj.radius * 205), Trans_Rotate(obj.spin + obj.age * (3 - obj.tier), 1, 2, 1));
}

// Radio portraits use the same graphics as the ships in the flight corridor.
func Radio(string graphic, string speaker, string message)
{
	CloseRadio();
	var face = Sprite(graphic, 100, 100, 160);
	face.Visibility = VIS_None;
	portrait = face;
	radio_end = clock_tick + 132;
	radio = GuiOpen({
		Style = GUI_Multiple | GUI_IgnoreMouse, Left = "22%", Right = "78%", Top = "4%", Bottom = "16%",
		BackgroundColor = 0xe606162b,
		accent = {Right = "0.23em", BackgroundColor = 0xff63e7ff},
		face = {Left = "2%", Right = "20%", Symbol = face},
		line = {Left = "21%", Style = GUI_TextVCenter, Text = Format("<c 7deaff>%s</c>|%s", speaker, message)}
	});
}

func CloseRadio()
{
	if (radio) GuiClose(radio);
	radio = nil;
	if (portrait) portrait->RemoveObject();
}

func Enemy(int type, int x, int y, int size)
{
	var foe = Sprite([nil, "Monster", "Fire", "Jumper", "Kamikaze"][type], x, y, size);
	foe.kind = type;
	foe.hp = EnemyHealth([3, 4, 6, 3, 4][type]);
	// The glass helmet sprites have lower guns than the Hazard insects.
	foe.mx = -size * [46, 46, 46, 38, 36][type] / 100;
	foe.my = size * [10, 11, 12, 2, 2][type] / 100;
	foe.lane = y;
	return Launch(threats, foe, [-28, -31, -22, 0, 0][type] * difficulty.Speed / 100, 0, size * 39 / 100);
}

func GunRock(int type, int y)
{
	var rock = Rock(1350, y, 2, -24, 0);
	var gun = Enemy(type, 1350, y - 55, 68);
	gun.perched = true;
	gun.mount = rock;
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
	return Angle(foe->GetX() + foe.mx, foe->GetY() + foe.my, target->GetX(), target->GetY());
}

func Volley(object foe, int angle, int count, int spread, int speed)
{
	// Enemy guns run at 2.5x their original speed. Keep dragon volleys
	// separate so pilots have time to dodge the charged beam.
	if (!foe.dragon) speed = (5 * speed + 1) / 2;
	speed = speed * difficulty.Speed / 100;
	foe->Sound("Belt::Ray?", {volume = 42, pitch = RandomX(-10, 12)});
	foe->CreateParticle("Magic", foe.mx, foe.my, 0, 0, 6, {Size = PV_Linear(23, 0), G = 153, B = 45});
	for (var i = 0; i < count; ++i)
	{
		var a = angle + (2 * i - count + 1) * spread / 2;
		Bolt(foe, foe.mx, foe.my, Sin(a, speed), -Cos(a, speed), false);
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
		var speed = 53 * difficulty.Speed / 100;
		foe.vx = Sin(foe.heading, speed);
		foe.vy = -Cos(foe.heading, speed);
		var a = foe.heading - 270;
		foe->SetObjDrawTransform(Cos(a, 215), -Sin(a, 215), 0, Sin(a, 215), Cos(a, 215), 0);
		foe->CreateParticle("Magic", 0, 0, 0, 0, 10, {Size = PV_Linear(12, 0), G = 119, B = 10});
		if (t > 225) foe->RemoveObject();
		return;
	}
	if (foe == boss) return BossAttack(foe, target);
	if (foe.tier != nil) { RotateRock(foe); return; }
	if (foe.perched)
	{
		if (!foe.mount)
		{
			// The destroyed platform throws its gunner clear with the rock's drift.
			foe.vx = -24;
			foe.vy = -48;
			foe->SetObjDrawTransform(Cos(t * 11, 425), -Sin(t * 11, 425), 0, Sin(t * 11, 425), Cos(t * 11, 425), 0);
			return;
		}
		foe.px = foe.mount.px + Sin(t * 2, 55);
		foe.py = foe.mount.py - 550;
	}
	if (foe.kind == 0) foe.py = foe.lane * 10 + Sin(t * 2, 590);
	if (foe.kind == 1) foe.py = foe.lane * 10 + Sin(t * 4, 1030);
	if (foe.kind == 2) foe.py = foe.lane * 10 + Sin(t * 2, 330);
	if (foe->GetX() < target->GetX() || foe->GetX() > 1280) return;
	if (foe.kind == 0 && t % 76 == 28) Volley(foe, Aim(foe, target), 1, 0, 57);
	if (foe.kind == 1 && t % 90 == 40) Volley(foe, 270, 3, 18, 46);
	if (foe.kind == 2 && t % 140 >= 50 && t % 140 <= 90 && !(t % 10))
		Volley(foe, 270 + t % 140 - 70, 1, 0, 50);
	if (foe.kind == 3 && t % 105 == 44) Volley(foe, Aim(foe, target), 2, 12, 43);
	if (foe.kind == 4 && t % 130 == 55)
	{
		var rocket = Sprite("Rocket", foe->GetX() + foe.mx, foe->GetY() + foe.my, 34);
		rocket.rocket = true;
		rocket.heading = Aim(foe, target);
		rocket.mx = rocket.my = 0;
		rocket.hp = 2;
		Launch(threats, rocket, -50, 0, 14);
		foe->Sound("Fire::BlastFirework", {volume = 60});
	}
}

func SnowBoss()
{
	boss = Launch(threats, Sprite("Snow", 1350, 600, 218), -26, 0, 101);
	boss->SetName("Wipfemonsterschnee");
	boss.total = boss.hp = EnemyHealth(25) * ObjectCount(Find_ID(MiningShip));
	boss.riders = [];
	for (var i = 0; i < difficulty.Riders; ++i)
	{
		var gun = Enemy(i % 3, 1350, 600, 54);
		gun.rider = true;
		gun.Plane = 465;
		gun.vx = 0;
		gun.hp = EnemyHealth(3);
		PushBack(boss.riders, gun);
	}
}

func RiderCount()
{
	var n = 0;
	for (var gun in boss.riders) if (gun) ++n;
	return n;
}

func OrbitGuns(object ball)
{
	var t = ball.age;
	ball->SetObjDrawTransform(Cos(t, 1362), -Sin(t, 1362), 0, Sin(t, 1362), Cos(t, 1362), 0);
	for (var i = 0; i < difficulty.Riders; ++i)
	{
		var gun = ball.riders[i];
		if (!gun) continue;
		var a = t + 360 * i / difficulty.Riders;
		gun.px = ball.px + ball.vx + Sin(a, 1190);
		gun.py = ball.py - Cos(a, 1190);
		gun->SetPosition(gun.px / 10, gun.py / 10);
		var target = NearestPilot(gun);
		if (!target || ball->GetX() > 1200) continue;
		// The outward normal must point into the pilot's hemisphere.
		var facing = Cos(a - Angle(ball->GetX(), ball->GetY(), target->GetX(), target->GetY()), 100);
		if (facing > 0 && !gun.facing) gun.next_shot = t + (i % 3) * 5;
		gun.facing = facing > 0;
		if (gun.facing && t >= gun.next_shot)
		{
			Volley(gun, Aim(gun, target), 3, 13, 44);
			gun.next_shot = t + 40;
		}
	}
}

func RevealDragon(object ball)
{
	ball->CreateParticle("Magic", PV_Random(-77, 77), PV_Random(-77, 77), PV_Random(-52, 52), PV_Random(-52, 52),
	  PV_Random(19, 56), {Size = PV_Linear(24, 1), R = 205, G = 239, B = 255, Alpha = PV_Linear(255, 0)}, 185);
	ball->Sound("Belt::Burst2", {pitch = -31});
	boss = Launch(threats, CreateObject(BeltBoss, ball->GetX(), ball->GetY() - 39), 0, 0, 0);
	boss->SetName("Armoured Dragon");
	boss.dragon = true;
	boss.flight = 0;
	boss.reveal_y = boss.py;
	boss.Plane = 455;
	boss.total = boss.hp = EnemyHealth(60) * ObjectCount(Find_ID(MiningShip));
	boss.MeshTransformation = Trans_Rotate(23, 0, 1, 0);
	boss.port = boss->TransformBone("Port", Trans_Rotate(1, 0, 0, 1), 1, Anim_Const(1000));
	boss.starboard = boss->TransformBone("Starboard", Trans_Rotate(1, 0, 0, 1), 2, Anim_Const(1000));
	boss.mx = -139;
	boss.my = 45;
	Radio("Dragon", "Armoured Dragon", "Guard my head! Charging the beam!");
}

// Lock the mouth and target together. The warning and the hit test use the same ray.
func SuperShot(object dragon, object target, int phase)
{
	if (!phase)
	{
		dragon.axis = Aim(dragon, target);
		dragon->Sound("Belt::Super", {volume = 85});
	}
	var x = dragon->GetX() + dragon.mx, y = dragon->GetY() + dragon.my;
	var dx = Sin(dragon.axis, 1000), dy = -Cos(dragon.axis, 1000);
	// At 36 ticks per second, warn for 0.61 seconds.
	if (phase < 22)
	{
		DrawParticleLine("Magic", x, y, x + dx, y + dy, 7, 0, 0, 2, {Size = 5, R = 255, G = 48, B = 35});
		dragon->CreateParticle("Magic", dragon.mx, dragon.my, 0, 0, 3, {Size = 10 + phase, G = 130, B = 20});
		return;
	}
	DrawParticleLine("Magic", x, y, x + dx, y + dy, 8, 0, 0, 9,
	                 {Size = PV_Linear(58, 0), R = 255, G = 89, B = 20, BlitMode = GFX_BLIT_Additive});
	for (var ship in pilots) if (ship)
	{
		var sx = ship->GetX() - x, sy = ship->GetY() - y;
		if (sx * dx + sy * dy >= 0 && Abs(sx * dy - sy * dx) < 38000)
			HitPilot(ship, 4);
	}
}

func BossAttack(object foe, object target)
{
	var t = foe.age;
	if (!foe.dragon)
	{
		foe.vx = -BoundBy(foe.px - 11100, 0, 26);
		foe.py = 6000 + Sin(t, 720);
		OrbitGuns(foe);
		return;
	}
	var flap = 10 + Sin(7 * t, 27);
	foe->SetAnimationBoneTransform(foe.port, Trans_Rotate(flap, 0, 0, 1));
	foe->SetAnimationBoneTransform(foe.starboard, Trans_Rotate(-flap, 0, 0, 1));
	var phase = t % 165;
	if (phase >= 115 && phase <= 137)
	{
		SuperShot(foe, target, phase - 115);
		return;
	}
	++foe.flight;
	var blend = Min(30, foe.flight);
	foe.py = foe.reveal_y + (5610 + Sin(foe.flight * 2, 1350) - foe.reveal_y) * blend / 30;
	if (phase == 45 || phase == 85) Volley(foe, Aim(foe, target), 5, 14, 45);
}

func BreakApart(object foe)
{
	var x = foe->GetX(), y = foe->GetY();
	if (foe == boss && !foe.dragon)
	{
		RevealDragon(foe);
		foe->RemoveObject();
		return;
	}
	if (foe.tier != nil) Burst(foe, foe.radius);
	else
	{
		foe->Sound("Belt::Burst?", {pitch = RandomX(-15, 12)});
		Burst(foe, 9);
	}
	if (foe.tier > 0)
	{
		for (var side in [-1, 1])
			Rock(x, y + side * foe.radius / 2, foe.tier - 1, foe.vx + 5 * side, foe.vy + 17 * side);
	}
	else if (foe == boss)
	{
		CloseRadio();
		departure = 1;
		BeltMusic("@DriftSignal.ogg", 1600);
		Announce("Belt clear!  Setting course for Pelagios V.");
	}
	else if (foe.kind != nil && !foe.rider && !Random(5)) Supply(Random(3), x, y);
	foe->RemoveObject();
}

// 0 misses, 1 hits, 2 glances off the armour or a protected snow core.
func Contact(object foe, object obj, int pad)
{
	var dx = obj->GetX() - foe->GetX(), dy = obj->GetY() - foe->GetY();
	if (foe.dragon)
	{
		if (Distance(dx, dy, -105, 38) <= 34 + pad) return 1;
		if (Inside(dx, -81 - pad, 122 + pad) && Abs(dy - 41) < 24 + pad) return 2;
		if (Inside(dx, -54 - pad, 51 + pad) && Inside(dy, -54 - pad, 20)) return 2;
		return 0;
	}
	if (Distance(dx, dy) > foe.radius + pad) return 0;
	if (foe == boss && RiderCount()) return 2;
	return 1;
}

func CheckThreat(object foe)
{
	// The snowball places and fires its own riders.
	if (!foe.rider)
	{
		Attack(foe);
		if (!foe) return;
		MoveBody(foe);
	}
	if (!foe || (foe.perched && !foe.mount)) return;
	for (var ship in pilots)
		if (ship && Contact(foe, ship, 20))
		{
			HitPilot(ship);
			if (foe != boss && !foe.rider) BreakApart(foe);
			return;
		}
}

func UpdateVisor(object dragon)
{
	// Material slot 2 is the curved glass, independent of head and armour.
	if (dragon.hp == dragon.total * 2 / 3) dragon->SetMeshMaterial("BeltVisor1", 2);
	if (dragon.hp == dragon.total / 3) dragon->SetMeshMaterial("BeltVisor2", 2);
}

func CheckShot(object bolt)
{
	MoveBody(bolt);
	if (!bolt) return;
	if (bolt.friendly)
	{
		for (var foe in threats)
		{
			if (!foe || (foe.perched && !foe.mount)) continue;
			var hit = Contact(foe, bolt, bolt.radius);
			if (!hit) continue;
			if (hit == 2)
			{
				bolt->CreateParticle("Magic", 0, 0, PV_Random(-74, -35), PV_Random(-59, 59), 9,
				                     {Size = PV_Linear(9, 0), R = 115, G = 221, B = 255}, 6);
				bolt->RemoveObject();
				return;
			}
			Burst(bolt, 5);
			bolt->RemoveObject();
			--foe.hp;
			if (foe.dragon) UpdateVisor(foe);
			if (foe.hp <= 0)
			{
				var rider = foe.rider;
				BreakApart(foe);
				if (rider && !RiderCount()) Radio("Snow", "Wipfemonsterschnee", "No more guards? Don't shoot the shell!");
			}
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
		if (clock_tick > BossTime && !(t % 450)) Supply(0, 1320, RandomX(410, 790));
		if (clock_tick == BossTime)
		{
			BeltMusic("@TheMaw.ogg", 550);
			SnowBoss();
		}
		return;
	}
	// Leave the end of each formation open for fragments and a warning.
	if (t == 756)
	{
		if (!wave) Radio(nil, "Space Wipf", "Stop them! Aim for the cockpit!");
		if (wave == 1) Radio("Monster", "Monster", "Three shots at once. Dodge this!");
		if (wave == 2) Radio("Fire", "Firemonster", "Sweep the whole belt with fire!");
		if (wave == 3) Radio("Snow", "Wipfemonsterschnee", "Keep firing! Protect the snowball!");
	}
	if (wave == 1 && t == 290) Radio("Jumper", "Jumper", "Hold this rock! Don't let them split it!");
	if (wave == 2 && t == 290) Radio("Kamikaze", "Kamikaze", "Homing rocket locked. Fire!");
	if (wave && (t == 415 || (wave == 3 && t == 95))) GunRock([0, 3, 4, 3][wave], RandomX(500, 730));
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
	// Centre even and odd formations around the middle of the corridor.
	if (wave && (t == 84 || t == 424))
		for (var row = 0; row < difficulty.GroupSize; ++row)
		{
			var offset = 2 * row - (difficulty.GroupSize - 1);
			Enemy(wave - 1, 1340 + 53 * Abs(offset) / 2, 600 + difficulty.Gap * offset / 2, 66);
		}
	if (wave == 3 && t % 210 == 90) Enemy(0, 1350, RandomX(470, 730), 66);
	if (wave && t % difficulty.Interval == 12) Enemy(wave - 1, 1350, RandomX(470, 730), 66);
	if (wave > 1 && t % 250 == 90) Enemy(wave - 2, 1350, RandomX(470, 730), 66);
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
	if (radio && clock_tick >= radio_end) CloseRadio();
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
