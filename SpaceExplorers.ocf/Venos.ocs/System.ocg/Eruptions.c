#appendto LavaChunk

local erupting;

public func Eject()
{
	erupting = true;
	SetCon(140);
	SetSpeed(RandomX(-22, 22), -RandomX(38, 62));
	SetRDir(RandomX(-18, 18));
	Sound("Fire::Fireball", {volume = 80, pitch = RandomX(-62, -51)});
	Sound("Objects::Boompack::Launch", {volume = 42, pitch = -64});
	Sound("Liquids::Bubble*", {volume = 28, pitch = -55});
	AddTimer(this.Scorch, 2);
}

// Keep the normal evaporation timer and lifetime, even under the surface.
private func Smoke(int x, int y, int level, ...)
{
	// Random(7) can yield zero. A zero lifetime makes invisible smoke permanent.
	if (level <= 0 || GBackLiquid()) return;
	if (!erupting) return inherited(x, y, level, ...);

	// Double the puff size without increasing the trail lifetime or density.
	var puff = Particles_Smoke();
	puff.Size = PV_Linear(PV_Random(level, 2 * level), PV_Random(4 * level, 6 * level));
	CreateParticle("Smoke", x, y, PV_Random(-level/3, level/3), PV_Random(-level/2, -level/3),
	               PV_Random(level * 2, level * 10), puff, 3);
}

private func Scorch()
{
	CreateParticle("Fire", 0, 0, 0, -3, 12, Particles_Fire(), 2);
	var crew = FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Distance(15));
	if (crew)
	{
		crew->DoEnergy(-12);
		crew->Fling(Sign(WorldDeltaX(GetX(), crew->GetX())) * 3, -4);
		return Hit();
	}
	if (GetYDir() >= 0 && GBackLiquid(0, 5)) Hit();
}

protected func Hit(int vx, int vy)
{
	if (erupting)
	{
		// Hit receives pre-impact speed in hundredths. Timer and liquid
		// contacts call us directly while the chunk is still moving.
		vx = vx ?? GetXDir(100);
		vy = vy ?? GetYDir(100);
		var angle = Random(90);
		for (var pair = 0; pair < 2; ++pair)
		{
			var speed = RandomX(120, 230);
			var dx = Cos(angle, speed), dy = Sin(angle, speed);
			for (var side in [-1, 1])
			{
				var chip = CreateObject(LavaChunk, 0, -3);
				chip->SetCon(64);
				chip->SetSpeed(vx + side * dx, vy + side * dy, 100);
			}
			angle += 90;
		}
		Sound("Hits::Materials::Rock::RockHit*");
		return RemoveObject();
	}
	// Cool the small splashes without steadily adding material to the ocean.
	CreateParticle("Fire", 0, 0, PV_Random(-12, 12), PV_Random(-15, -2), 14, Particles_Fire(), 6);
	RemoveObject();
}
