static control, habitat, mission_goal, rocket;

private func SeaY() { return LandscapeHeight() - 84 * 4; }

func Initialize()
{
	InstallLavaShader();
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
	var players = GetPlayerCount(C4PT_User);
	for (var entry in [[Hammer, players], [PowderKeg, 1], [DynamiteBox, 2 + players], [Boompack, 6], [Loam, 4]])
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
	for (var item in [Axe, Shovel, Pickaxe]) crew->CreateContents(item);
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
	mission_goal->SetMissionAccess("SpaceVenos");
	mission_goal->SetName("Gold for the return flight");
	mission_goal->SetOverlayPicture(GoldBar);
	mission_goal.Description = "Chop ember willows for wood. The habitat holds your hammer and explosives. Level a building site near the habitat at 90 degrees. Build an orbital foundry with four rocks and two wood. Mine ore and coal to smelt metal for the workshop and rocket. No power is needed.||The gold island is halfway around Venos in either direction. Blast out nuggets and smelt fifteen into five bars.||Build a V1 rocket on clear ground using your hammer. Interact to load gold and a powder keg, then launch with the crew.";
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

// Hot Ice's LavaShader graph, adapted to the DuroLava entry in Material.ocg/TexMap.txt.
// Both landscape samples must be shaded before edge blending and fog of war.
// 256 cells and four surface waves meet exactly at the horizontal wrap.
// Only the thin crest band checks the first row of the sea for lava.
// Replace empty samples before lighting, leaving the actual landscape intact.
private func InstallLavaShader()
{
	var source = "";
	for (var line in
	[
		"uniform int time;",
		"",
		"float venosCells(vec2 p, float t)",
		"{",
		"    vec2 cell = floor(p), f = fract(p);",
		"    float nearest = 2.0;",
		"    for (int y = -1; y <= 1; ++y)",
		"    for (int x = -1; x <= 1; ++x) {",
		"        vec2 offset = vec2(float(x), float(y));",
		"        vec2 id = cell + offset;",
		"        id.x = mod(id.x, 256.0);",
		"        vec2 seed = fract(sin(mat2(15.27, 47.63, 99.41, 89.98) * id) * 46839.32);",
		"        vec2 bubble = 0.5 + 0.5 * vec2(sin(seed.y * t), cos(seed.x * t));",
		"        vec2 delta = offset + bubble - f;",
		"        nearest = min(nearest, dot(delta, delta));",
		"    }",
		"    return sqrt(nearest);",
		"}",
		"",
		// A triangular filter over material IDs keeps the reflection smooth at high zoom.
		// Four pixels is the width of the web renderer's tile border.
		"float venosHeat(vec2 row, vec2 stepX, float offsetX)",
		"{",
		"    float heat = 0.0;",
		"    for (int i = -4; i <= 4; ++i) {",
		"        vec2 uv = landscapeMetadataCoord(row + stepX * float(i));",
		"        if (f2i(textureLod(landscapeTex[0], uv, 0.0).r) == 19)",
		"            heat += max(0.0, 4.0 - abs(float(i) - offsetX));",
		"    }",
		"    return min(heat / 8.0, 1.0);",
		"}",
		"",
		"slice(texture+1)",
		"{",
		Format("    float venosDepth = pixelCoo.y - %d.0;", SeaY()),
		"    if (venosDepth > -7.0 && venosDepth < 1.0 && (landscapePx.r == 0.0 || landscapePx2.r == 0.0)) {",
		"        vec2 below = centerCoo - fullStepY * floor(venosDepth);",
		"        float surface = textureLod(landscapeTex[0], landscapeMetadataCoord(below), 0.0).r;",
		"        if (f2i(surface) == 19) {",
		"            if (landscapePx.r == 0.0) landscapePx.r = surface;",
		"            if (landscapePx2.r == 0.0) landscapePx2.r = surface;",
		"        }",
		"    }",
		"}",
		"",
		"slice(material+1)",
		"{",
		"    if (matMapIx == 19 || matMapIx2 == 19) {",
		"        float t = float(time) * 0.001;",
		Format("        float x = pixelCoo.x * 256.0 / %d.0;", LandscapeWidth()),
		"        float wave = 0.2 * sin(x * 0.09817477 + t);",
		"        vec2 p = vec2(x, -venosDepth / 8.0 + 5.0 * wave - 0.5 * t);",
		"        float cells = venosCells(p, t);",
		"        vec3 lava = mix(vec3(1.0, 0.852, 0.0), vec3(1.0, 0.467, 0.0), min(cells, 1.0));",
		"        float opacity = smoothstep(0.0, 0.65, 1.0 + venosDepth / 5.5 + wave - cells);",
		"        if (venosDepth < -7.0) opacity = 1.0;",
		"        if (matMapIx == 19) materialPx = vec4(lava, opacity);",
		"        if (matMapIx2 == 19) materialPx2 = vec4(lava, opacity);",
		"    }",
		"}",
		"",
		"slice(color+6)",
		"{",
		"    bool bank = matMapIx != 0 && matMapIx != 19;",
		"    bool bank2 = matMapIx2 != 0 && matMapIx2 != 19;",
		"    if ((bank || bank2) && venosDepth > -4.0) {",
		// Blend adjacent rows, holding the surface row above the lava line.
		"        float y = max(venosDepth - 0.5, 0.0);",
		"        vec2 row = centerCoo + fullStepY * (floor(y) - floor(venosDepth));",
		"        float dx = fract(pixelCoo.x) - 0.5;",
		"        float heat = venosHeat(row, fullStepX, dx);",
		"        if (y > 0.0) heat = mix(heat, venosHeat(row + fullStepY, fullStepX, dx), fract(y));",
		// Add reflected light before edge blending, respecting fog of war.
		"        vec3 glow = vec3(0.66, 0.20, 0.025) * heat * smoothstep(-4.0, 0.0, venosDepth) * lightBright;",
		"        if (bank) fragColor.rgb += glow;",
		"        if (bank2) color2.rgb += glow;",
		"    }",
		"}"
	])
		source = Format("%s%s\n", source, line);
	AddFragmentShader("Landscape", source);
}
