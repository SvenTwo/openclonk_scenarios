static control, escape_goal, escaping, grain, haze;
static dust_next, dust_peak, dust_tick;

func Initialize()
{
	// Tint both sides of blended sand edges before lighting. Dust uses TexMap slots 55-57.
	AddFragmentShader("Landscape", Format("slice(material+1)\n{\n%s%s%s}\n",
		"    vec3 ochre = vec3(1.0, 0.78, 0.53);\n",
		"    if (matMapIx >= 55 && matMapIx <= 57) materialPx.rgb *= ochre;\n",
		"    if (matMapIx2 >= 55 && matMapIx2 <= 57) materialPx2.rgb *= ochre;\n"));
	CreateObject(DistantSun, 520, 80);
	control = CreateObject(MissionControl, 220, LandscapeHeight() - 430);
	control->Prepare(false, [], {
		name = "Dust", headline = "10    /    Dust", fixed = true, selection = 3, graphics = "Dust",
		report = "Help! Our rocket broke apart and we are stranded on this desolate planet. The storm has scattered the wreckage across the dunes.",
		objective = "Rebuild the launcher, fuel it and get us home!"
	});
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	for (var tool in [Shovel, Pickaxe, Hammer]) crew->CreateContents(tool);
	for (var plan in [DustRocket, VenosFoundry, VenosWorkshop, WindGenerator, Elevator, Flagpole,
	                  Compensator, Pump, Pipe, Metal, Chest, Basement, WoodenBridge, Hammer, Shovel, Pickaxe, Axe,
	                  Torch, Lantern, Ropeladder, Barrel, PowderKeg, Dynamite, GrappleBow, WallKit, Loam])
		SetPlrKnowledge(plr, plan);
	if (control) control->WaitForLaunch(crew);
	else AtCrash(crew);
}

func AtCrash(object crew)
{
	var plr = crew->GetOwner();
	var x = 246 + 12 * (plr != GetPlayerByIndex(0));
	crew->SetPosition(x, ShelterFloor(x) - 18);
	crew->SetSpeed(0, 0);
	MissionCamera->Surface(plr);
	GetPlayer(plr)->ResetCursorView(true);
}

func LaunchMission(int selection)
{
	dust_floor = LandscapeHeight() - 320;
	CoatFins();
	// The fin can overhang the crash site. Probe down from inside the pocket.
	var wreck = CreateObject(DustWreck, 199, ShelterFloor(199) - 7);
	ScatterSalvage();
	StartStorm();
	return wreck;
}

func StartMission()
{
	control = nil;
	escape_goal = CreateObject(Goal_Script);
	escape_goal->SetMissionAccess("SpaceDust");
	escape_goal->SetName("Escape from Dust");
	escape_goal->SetOverlayPicture(DustRocket);
	escape_goal.Description = "Our rocket broke apart. Rebuild the launcher, fuel it and escape!||Build a new launcher site with the hammer; then collect all needed parts by putting them in or pushing them close.||Chop willows and smelt ore in the orbital foundry.||Drop two full powder kegs by the rocket and interact to load them. Gather everyone nearby and interact again to launch.";
}

// Rock texture shapes can swallow thin map borders. Apply one map pixel
// (four landscape pixels) to the finished top and windward contours.
private func CoatFins()
{
	var rock = Material("Rock"), granite = Material("Granite");
	for (var i = 0; i < 6; ++i)
	{
		var base = i * LandscapeWidth() / 6 + 120;
		for (var x = base - 72; x <= base + 116; ++x)
			for (var y = dust_floor - 96; y < dust_floor + 48; ++y)
			{
				var mat = GetMaterial(x, y);
				if (mat != rock && mat != granite) continue;
				if (GBackSolid(x - 1, y) && GBackSolid(x, y - 1)) continue;
				DrawMaterialQuad("Sand-sand", x-4, y-4, x+1, y-4, x+1, y+1, x-4, y+1, DMQ_Bridge);
			}
	}
}

private func ShelterFloor(int x)
{
	var ground = PathFree2(x, dust_floor - 28, x, dust_floor + 28);
	if (ground) return ground[1];
	return dust_floor;
}

private func ScatterSalvage()
{
	for (var i = 0; i < 6; ++i)
	{
		var x = LandscapeWidth() / 6 * i + 120;
		// Match the pockets in Map.c. Probe the actual floor after map zoom.
		var cx = x + 48 * 4, cy = dust_floor + (28 + (i * 7) % 15) * 4;
		var floor = cy + 48;
		for (var dx in [-8, 0, 8])
		{
			var hit = PathFree2(cx + dx, cy, cx + dx, floor);
			if (hit) floor = Min(floor, hit[1]);
		}
		var cache = CreateObjectAbove(Chest, cx, floor - 1);
		for (var supply in [Loam, Loam, Ore, Ore, Ore, Coal, Coal, Ropeladder, Dynamite])
			cache->CreateContents(supply);
		if (i == 2 || i == 4) cache->CreateContents(PowderKeg);
		cache->SetLightColor(0xffb34a);
		cache->SetLightRange(28, 12);

		// Leave enough metal showing to spot the fragments before digging.
		var panel = [DustPanel, DustStrut, nil, DustWires, nil, DustPanel][i];
		if (panel)
		{
			var px = x + 105;
			CreateObject(panel, px, ShelterFloor(px) - 2);
		}
		var part = [DustEngine, nil, DustTank, nil, DustEngine, nil][i];
		if (part)
		{
			var px = x + 148;
			CreateObject(part, px, ShelterFloor(px) - 6);
		}

		var supplies = [Loam, Rock, Coal, Ore];
		if (!i)
		{
			CreateObject(Axe, x + 162, dust_floor + 14);
			supplies = [Rock, Rock, Rock, Rock, Loam, DynamiteBox];
		}
		for (var item in supplies)
		{
			// Leave the buried panel visible between the two piles.
			var px = x + RandomX(116, 130);
			if (Random(2))
			{
				var left = x + RandomX(52, 64);
				if (PathFree(left, dust_floor - 28, left, dust_floor - 5)) px = left;
			}
			CreateObjectAbove(item, px, ShelterFloor(px) - 3);
		}
		// Leave one tree near the wind shadow and two out on the dune.
		for (var offset in [186, 282, 355])
		{
			var px = x + offset + RandomX(-10, 10);
			var tree = CreateObjectAbove(AshWillow, px, ReadRoof(px) + 3);
			if (Random(2)) tree->SetGraphics("B");
			tree->StartWind();
		}
		for (var j = 0; j < 32; ++j)
		{
			var px = x + RandomX(40, 340), py = dust_floor + RandomX(18, 215);
			if (GetMaterial(px, py) == Material("Sand"))
				CreateObject([Rock, Firestone, Loam, Coal, Ore][j % 5], px, py);
		}
	}
}

func Departing(object rocket)
{
	escaping = rocket;
	MissionControl->FlightMusic();
	ScheduleCall(nil, Scenario.TrackRocket, 1, 145);
}

func TrackRocket()
{
	if (escaping) MissionCamera->Orbit(escaping, escaping.outbound, 145);
}

func Recovered()
{
	if (escaping) escape_goal->Fulfill();
}

// Cache the first solid pixel of every column. Refresh one quarter per
// pass so even a one-pixel pole is detected without scanning every frame.
private func ReadRoof(int x)
{
	var hit = PathFree2(x, dust_floor - DustDepth, x, LandscapeHeight() - 1);
	if (!hit) return LandscapeHeight();
	return hit[1];
}

// Keep the last complete wind field visible until both wrapped passes finish.
// Each five-frame cycle scans a third of the strips on each of the first
// three frames, then spends one frame on each direction of propagation.
private func UpdateShelter(int frame, bool initial)
{
	var n = LandscapeWidth() / DustStep;
	if (frame < 3)
	{
		if (!frame) dust_peak = 0;
		var end = n * (frame + 1) / 3;
		for (var i = n * frame / 3; i < end; ++i)
		{
			var x = i * DustStep;
			if (!initial) dust_roof[x + dust_phase] = ReadRoof(x + dust_phase);
			dust_next[i] = Min(Min(dust_roof[x], dust_roof[x+1]), Min(dust_roof[x+2], dust_roof[x+3]));
			if (dust_next[i] < dust_next[dust_peak]) dust_peak = i;
		}
		return;
	}

	// The highest obstacle is a fixed point for both passes across the seam.
	if (frame == 3)
	{
		for (var k = 1; k < n; ++k)
		{
			var i = (dust_peak + k) % n;
			dust_next[i] = Min(dust_next[i], dust_next[(i+n-1)%n] + DustStep / 2);
		}
		return;
	}
	for (var k = 1; k < n; ++k)
	{
		var i = (dust_peak + n - k) % n;
		dust_next[i] = Min(dust_next[i], dust_next[(i+1)%n] + 3 * DustStep / 2);
	}
	var previous = dust_edge;
	dust_edge = dust_next;
	dust_next = previous;
	if (!initial) dust_phase = (dust_phase + 1) % DustStep;
}

private func StartStorm()
{
	haze = {R = 252, G = 166, B = 78, Alpha = PV_KeyFrames(0, 0, 0, 370, 80, 600, 80, 1000, 0),
	        Size = PV_Linear(45, 72), Stretch = 2000, OnCollision = PC_Stop(), CollisionVertex = 0};
	grain = {R = 255, G = 213, B = 142, Alpha = PV_Linear(175, 0), Size = 2, Stretch = 5000,
	         Rotation = PV_Direction(), OnCollision = PC_Die(), CollisionVertex = 0};
	dust_roof = [];
	dust_edge = [];
	dust_next = [];
	dust_tick = 0;
	dust_phase = 0;
	for (var x = 0; x < LandscapeWidth(); ++x) dust_roof[x] = ReadRoof(x);
	for (var frame = 0; frame < 5; ++frame) UpdateShelter(frame, true);
	ScheduleCall(nil, Scenario.Storm, 1, 0x7fffffff);
	Sound("Environment::WindLoop", {global = true, loop_count = 1, volume = 55});
}

func Storm()
{
	var tick = dust_tick++;
	UpdateShelter(tick % 5);
	BlowDust(tick);
	// Show the gale during the countdown. Start physics with the crew.
	if (control) return;
	if (tick % 2) PushObjects();
	ErodeSurface();
}

private func PushObjects()
{
	for (var obj in FindObjects(Find_NoContainer(), Find_Category(C4D_Living | C4D_Object | C4D_Vehicle),
	                            Find_InRect(0, dust_floor - DustDepth, LandscapeWidth(), DustDepth + 100)))
	{
		var x = obj->GetX(), y = obj->GetY();
		var speed = DustWind(x, y);
		if (!speed || obj->Stuck()) continue;
		var vx = obj->GetXDir(100), vy = obj->GetYDir(100);
		var slope = DustSlope(x);
		var push = speed / 12;
		if (obj->GetCategory() & C4D_Living) push = speed / 14;
		var ax = BoundBy(speed - vx, 0, push);
		// Updrafts must overcome gravity between the two-frame impulses.
		var lift = push + Max(0, -slope);
		var ay = BoundBy(slope * speed / 16 - vy, -lift, push);
		// Preserve jumps and gravity on straight stretches.
		if (slope * ay <= 0) ay = 0;
		if (!ax && !ay) continue;
		if (Distance(vx, vy) > 500) obj->Fling(ax, ay, 100, true);
		else obj->SetSpeed(vx + ax, vy + ay, 100);
	}
}

private func ErodeSurface()
{
	// Sample exposed crests. Use real material pixels, preserving material
	// type and digging behavior even for bridges built after landing.
	for (var i = 0; i < 54; ++i)
	{
		var x = Random(LandscapeWidth()), y = dust_roof[x];
		var speed = DustWind(x, y - 2);
		if (!speed || Random(12000) >= speed + Max(0, dust_floor - y) * 42) continue;
		var mat = GetMaterial(x, y);
		if (mat < 0 || !GetMaterialVal("DigFree", "Material", mat) || GBackSolid(x, y - 1)) continue;
		if (ExtractMaterialAmount(x, y, mat, 1))
		{
			// Leave headroom beneath the grain so the engine gives it velocity.
			InsertMaterial(mat, x, y - 5, RandomX(16, 34) + speed / 25, -RandomX(16, 32));
			dust_roof[x] = ReadRoof(x);
		}
	}
}

private func BlowDust(int tick)
{
	// Alternate even and odd strips so each gets one cloud every two frames.
	// Adjacent strips start out of phase and each cloud has its own lifetime.
	var strips = 36, phase = tick / 2;
	for (var i = tick % 2; i < strips; i += 2)
	{
		var x = (i * LandscapeWidth() + Random(LandscapeWidth())) / strips;
		var edge = dust_edge[x / DustStep];
		if (edge <= dust_floor - DustDepth) continue;
		var top = dust_floor - DustDepth;
		var band = (i + phase) % 4;
		var y = top + (edge - top) * (band * 100 + Random(100)) / 400;
		var speed = DustWind(x, y);
		if (!speed) continue;
		var lift = DustSlope(x) * BoundBy(y - dust_floor + DustDepth, 0, 100) / 100;
		var vx = speed / 10 + Random(10), vy = vx * lift / 16 + RandomX(-3, 3);
		// Keep the angle on contact so a stopped cloud fades without flipping upright.
		haze.Rotation = Angle(0, 0, vx, vy);
		CreateParticle("Dust", x, y, vx / 2, vy / 2, RandomX(46, 68), haze, 1);
		if (Random(6)) CreateParticle("Magic", x, y, vx, vy, 12, grain, 1);
	}
}
