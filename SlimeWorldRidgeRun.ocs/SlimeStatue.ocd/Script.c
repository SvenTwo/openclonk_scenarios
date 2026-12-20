local next_shot;

protected func Initialize()
{
	SetClrModulation(RGB(105, 255, 110));
	AddTimer("LookForRacer", 4);
}

private func LookForRacer()
{
	if (FrameCounter() < next_shot) return;
	var racer = FindObject(Find_Distance(144), Find_OCF(OCF_Alive), Find_OCF(OCF_CrewMember),
	                       Find_NoContainer(), Find_Layer(GetObjectLayer()),
	                       Find_PathFree(this), Find_Not(Find_Func("IsRidgeSpawnProtected")),
	                       Sort_Distance());
	if (!racer) return;

	var frames = Max(0, Distance(GetX(), GetY() - 8, racer->GetX(), racer->GetY() - 8) - 18) / 7;
	var drop = GetGravity() * frames * frames / 200;
	var aim = Angle(GetX(), GetY() - 8, racer->GetX(), racer->GetY() - 8 - drop);
	var ball = CreateObject(SlimeBall, Sin(aim, 18), -8 - Cos(aim, 18), NO_OWNER);
	if (!ball) return;
	ball->Launch(Sin(aim, 700), -Cos(aim, 700), this);
	next_shot = FrameCounter() + 36;
	Sound("Objects::Arrow::Shoot?");
}

public func IsProjectileTarget(object weapon, object shooter)
{
	return weapon && (weapon->GetID() == Sword || weapon->~IsArrow());
}

public func OnProjectileHit(object projectile)
{
	if (projectile && projectile->~IsArrow()) Burst();
}

protected func Damage(int change, int cause, int player)
{
	if (change > 0 && cause == FX_Call_EngGetPunched) Burst();
}

private func Burst()
{
	Sound("Hits::Materials::Rock::RockHit?");
	for (var i = 0; i < 12; ++i)
	{
		var angle = -78 + i * 14 + RandomX(-5, 5);
		var speed = RandomX(325, 585);
		var ball = CreateObject(SlimeBall, RandomX(-8, 8), RandomX(-20, 3), NO_OWNER);
		if (ball) ball->Launch(Sin(angle, speed), -Cos(angle, speed), this);
	}
	RemoveObject();
}

local Name = "$Name$";
local Description = "$Description$";
