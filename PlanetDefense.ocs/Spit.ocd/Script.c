public func Launch(object target)
{
	var angle = Angle(0, 0, WorldDeltaX(GetX(), target->GetX()), target->GetY() - GetY());
	SetAction("Fly");
	SetComDir(COMD_None);
	SetSpeed(Sin(angle, 24), -Cos(angle, 24));
	AddTimer("Travel", 1);
	ScheduleCall(this, "RemoveObject", 75);
}

private func Travel()
{
	CreateParticle("Sphere", 0, 0, 0, 0, 9, {Size = PV_Linear(3, 0), R = 104, G = 255, B = 42, Alpha = PV_Linear(230, 0)}, 1);
	var victim = RaidVictim(0, 4);
	if (!victim) return;
	SlimeStrike(victim, 14);
	Hit();
}

protected func Hit()
{
	SlimeSplat(0, 0);
	RemoveObject();
}

local ActMap = {
	Fly = {Prototype = Action, Name = "Fly", Procedure = DFA_FLOAT, Speed = 300, Accel = 0, Decel = 0, Length = 1, Delay = 0, Wdt = 7, Hgt = 7, NextAction = "Fly"}
};
