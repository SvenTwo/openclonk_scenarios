#appendto LavaChunk

local erupting;

public func Eject()
{
	erupting = true;
	SetCon(140);
	SetSpeed(RandomX(-22, 22), -RandomX(38, 62));
	SetRDir(RandomX(-18, 18));
	Sound("Liquids::Bubble*", {volume = 55});
	AddTimer(this.Scorch, 2);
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

protected func Hit()
{
	if (erupting)
	{
		for (var i = 0; i < 4; ++i)
		{
			var chip = CreateObject(LavaChunk, 0, -3);
			chip->SetCon(32);
			chip->SetSpeed(RandomX(-24, 24), RandomX(-30, -10));
		}
		Sound("Hits::Materials::Rock::RockHit*");
		return RemoveObject();
	}
	// Cool the small splashes without steadily adding material to the ocean.
	CreateParticle("Fire", 0, 0, PV_Random(-12, 12), PV_Random(-15, -2), 14, Particles_Fire(), 6);
	RemoveObject();
}
