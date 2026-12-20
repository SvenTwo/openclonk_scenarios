#appendto Boompack

local race_speed; // 900 is full speed, preserving the original ninths on Easy.

func FxFlightTimer(object target, proplist effect, int time)
{
	if (!race_speed) return inherited(target, effect, time, ...);

	// Slow the entire flight, including fuel consumption and the thrust every
	// ninth tick. Otherwise the native motor quickly erases the speed difference.
	var tick = time * race_speed / 900;
	var gravity = GetGravity() * 10;
	SetYDir(GetYDir(1000) - gravity + gravity * race_speed * race_speed / 810000, 1000);
	if (tick == (time - 1) * race_speed / 900) return FX_OK;

	if (fuel <= 0) return DoFireworks();
	// Use the Boompack motor in unscaled velocity units, with slime exhaust.
	if (!(tick % 9))
	{
		var angle = GetR() + RandomX(-dirdev, dirdev);
		var vx = GetXDir(1000) * 900 / race_speed / 100;
		var vy = GetYDir(1000) * 900 / race_speed / 100;
		SetXDir((3 * vx / 4 + Sin(angle, 24)) * 100 * race_speed / 900, 1000);
		SetYDir((3 * vy / 4 - Cos(angle, 24)) * 100 * race_speed / 900, 1000);
		SetR(angle);
	}
	var trail = { R = PV_Random(65, 175), G = 255, B = 35, Size = PV_Linear(8, 1), Alpha = PV_Linear(235, 0) };
	CreateParticle("SphereSpark", -Sin(GetR(), 10), Cos(GetR(), 10), PV_Random(-6, 6), PV_Random(-6, 6), PV_Random(9, 19), trail, 3);
	--fuel;
	return FX_OK;
}

// Terrain hits, projectile hits and spent fuel all end here.
func DoFireworks()
{
	if (!race_speed) return inherited(...);

	var splash = Particles_Splash(RGB(112, 255, 24));
	splash.Size = PV_Linear(25, 60);
	splash.Stretch = 1000;
	CreateParticle("RaindropSplash", 0, -4, 0, 0, 12, splash);
	var drops =
	{
		R = PV_Random(35, 180), G = PV_Random(205, 255), B = PV_Random(10, 55),
		Size = PV_Random(4, 12), Alpha = PV_KeyFrames(0, 0, 255, 650, 255, 1000, 0),
		ForceY = PV_Gravity(1000), DampingX = 965, DampingY = 975,
		CollisionVertex = 500, OnCollision = PC_Stop()
	};
	CreateParticle("SphereSpark", 0, 0, PV_Random(-52, 52), PV_Random(-54, 22), PV_Random(22, 42), drops, 65);
	Sound("Liquids::Splash*");
	Sound("Slime::SlimeHit*");
	ShakeViewport(30);

	// Keep the standard object damage and shockwave, without BlastFree or fire.
	var x = GetX(), y = GetY(), cause = GetController(), layer = GetObjectLayer();
	RemoveObject();
	// BlastObjects filters both damage and knockback by object layer.
	var guards = Boompack->FindObjects(Find_Property("race_ogre"), Find_Distance(30, x, y), Find_Layer(layer));
	for (var guard in guards) guard->SetObjectLayer(guard);
	Boompack->BlastObjects(x, y, 30, nil, cause, 30, layer);
	for (var guard in guards) if (guard) guard->SetObjectLayer(layer);
}

func Hit()
{
	if (race_speed && GetEffect("Flight", this))
	{
		// Only a contacting rocket vertex counts, never a nearby splash.
		for (var wall in FindObjects(Find_ID(RaceWall), Find_Distance(34), Sort_Distance()))
			if (wall->TouchesRocket(this))
			{
				wall->RocketHit();
				break;
			}
	}
	return inherited(...);
}
