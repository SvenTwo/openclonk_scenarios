static control, wreck, escape_goal, escaping, grain, haze;

func Initialize()
{
	// Tint both sides of blended sand edges before lighting. Dust uses TexMap slots 55-57.
	AddFragmentShader("Landscape", Format("slice(material+1)\n{\n%s%s%s}\n",
		"    vec3 ochre = vec3(1.0, 0.78, 0.53);\n",
		"    if (matMapIx >= 55 && matMapIx <= 57) materialPx.rgb *= ochre;\n",
		"    if (matMapIx2 >= 55 && matMapIx2 <= 57) materialPx2.rgb *= ochre;\n"));
	CreateObject(Rule_NoPowerNeed);
	CreateObject(DistantSun, 520, 80);
	control = CreateObject(MissionControl, 220, LandscapeHeight() - 430);
	control->Prepare(false, [], {
		name = "Dust", headline = "10    /    Dust", fixed = true, selection = 3, graphics = "Dust",
		report = "The lander broke apart on impact. Six black ridges keep turning up on the radar. Behind each one, the wind falls quiet and something glints in the sand.",
		objective = "Salvage the scattered hull and fuel. Build a V1 rocket and get everyone off this rock."
	});
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	for (var tool in [Shovel, Pickaxe, Hammer]) crew->CreateContents(tool);
	for (var plan in [DustRocket, VenosFoundry, Metal, Chest, Basement, WoodenBridge])
		SetPlrKnowledge(plr, plan);
	if (control) control->WaitForLaunch(crew);
	else wreck->Board(crew);
}

func LaunchMission(int selection)
{
	dust_floor = LandscapeHeight() - 320;
	CoatFins();
	// The fin can overhang the crash site. Probe down from inside the pocket.
	wreck = CreateObject(DustWreck, 210, ShelterFloor(210) - 4);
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
	escape_goal.Description = "Follow the wind to the five other rock fins. The shelters alternate between hull panels and fuel. Take three panels and two full powder kegs.||An axe is buried just right of the wreck. Chop willows for wood. Build an orbital foundry with four rocks and two wood. Use coal to smelt ore into four metal. No power needed.||Build the V1 with three panels, four metal and three wood. Drop the kegs beside it and interact to load. Gather the crew and interact again to launch.||The gale stops 200 pixels above the dunes. Rock holds, but exposed soil and loam will blow away.";
	CustomMessage("An axe lies buried to the right of the wreck. Check the goal for the salvage list.", nil, NO_OWNER, 0, 108, 0xffdc98, nil, nil, MSG_Top | MSG_HCenter, 420);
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
		if (i)
		{
			var cache = CreateObjectAbove(Chest, x + 117, ShelterFloor(x + 117));
			if (i % 2) cache->CreateContents(DustPanel);
			else cache->CreateContents(PowderKeg);
			cache->CreateContents(Loam, 2);
			cache->CreateContents(Ore, 2);
			cache->CreateContents(Coal);
			cache->SetLightColor(0xffb34a);
			cache->SetLightRange(44, 16);
		}
		else
		{
			CreateObject(Axe, x + 162, dust_floor + 14);
			for (var item in [Rock, Rock, Rock, Rock, Loam, Loam, GrappleBow, DynamiteBox])
			{
				var px = x + RandomX(78, 117);
				CreateObjectAbove(item, px, ShelterFloor(px) - 3);
			}
		}
		// Keep one tree near the wind shadow and one out on the dune.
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

func UpdateShelter()
{
	var n = LandscapeWidth() / DustStep, peak = 0;
	for (var i = 0; i < n; ++i)
	{
		var x = i * DustStep;
		dust_roof[x + dust_phase] = ReadRoof(x + dust_phase);
		dust_edge[i] = Min(Min(dust_roof[x], dust_roof[x+1]), Min(dust_roof[x+2], dust_roof[x+3]));
		if (dust_edge[i] < dust_edge[peak]) peak = i;
	}
	dust_phase = (dust_phase + 1) % DustStep;
	// The highest obstacle is a fixed point. Start both passes there so
	// neither lift nor the wind shadow has a discontinuity at x = 0.
	for (var k = 1; k < n; ++k)
	{
		var i = (peak + k) % n;
		dust_edge[i] = Min(dust_edge[i], dust_edge[(i+n-1)%n] + DustStep / 2);
	}
	for (var k = 1; k < n; ++k)
	{
		var i = (peak + n - k) % n;
		dust_edge[i] = Min(dust_edge[i], dust_edge[(i+1)%n] + 3 * DustStep / 2);
	}
}

private func StartStorm()
{
	haze = {R = 252, G = 166, B = 78, Alpha = PV_KeyFrames(0, 0, 0, 370, 80, 600, 80, 1000, 0),
	        Size = PV_Linear(45, 72), Stretch = 2000, OnCollision = PC_Stop(), CollisionVertex = 0};
	grain = {R = 255, G = 213, B = 142, Alpha = PV_Linear(175, 0), Size = 2, Stretch = 5000,
	         Rotation = PV_Direction(), OnCollision = PC_Die(), CollisionVertex = 0};
	dust_roof = [];
	dust_edge = [];
	dust_phase = 0;
	for (var x = 0; x < LandscapeWidth(); ++x) dust_roof[x] = ReadRoof(x);
	UpdateShelter();
	ScheduleCall(nil, Scenario.UpdateShelter, 5, 0x7fffffff);
	ScheduleCall(nil, Scenario.Storm, 2, 0x7fffffff);
	Sound("Environment::WindLoop", {global = true, loop_count = 1, volume = 55});
}

func Storm()
{
	BlowDust();
	// Show the gale during the countdown. Start physics with the crew.
	if (control) return;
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

	// Sample exposed crests. Use real material pixels, preserving material
	// type and digging behavior even for bridges built after landing.
	for (var i = 0; i < 108; ++i)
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

private func BlowDust()
{
	// Seed one cloud per strip, cycling through four altitude bands.
	// Adjacent strips start out of phase and each cloud has its own lifetime.
	var strips = 36, phase = FrameCounter() / 2;
	for (var i = 0; i < strips; ++i)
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
