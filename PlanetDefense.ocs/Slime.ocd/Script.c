local MaxEnergy = 25000;
local spitter, rest, charge;

public func StartRaid(bool ranged)
{
	spitter = ranged;
	if (spitter) SetGraphics("Red");
	rest = charge = 0;
	AddTimer("Hunt", 2);
}

private func Hunt()
{
	var target = RaidObjective();
	if (!target) return;
	var dx = WorldDeltaX(GetX(), target->GetX());
	if (!spitter)
	{
		var victim = RaidVictim(Sign(dx) * 4, 6);
		if (victim)
		{
			SlimeStrike(victim, 22);
			SlimeSplat(0, 0);
			return RemoveObject();
		}
	}
	if (rest > 0)
	{
		rest -= 2;
		return;
	}
	if (!(GetContact(-1) & CNAT_Bottom)) return;
	if (spitter && Abs(dx) <= 56)
	{
		SetXDir(0);
		if (!charge) Sound("Liquids::Bubble?");
		charge += 2;
		DoCon(100 + charge / 2 + Sin(45 * charge, 4) - GetCon());
		if (charge < 48) return;
		var shot = CreateObject(SlimeShot, 0, -4);
		shot->Launch(target);
		Sound("Liquids::Waterdrop?");
		rest = 62;
	}
	else
	{
		SetSpeed(Sign(dx) * 9, -20);
		rest = 26;
	}
	if (charge) SetCon(100);
	charge = 0;
}

protected func Death(int killer)
{
	GameCall("RewardRaider", this);
	SlimeSplat(0, 0);
	RemoveObject();
}
