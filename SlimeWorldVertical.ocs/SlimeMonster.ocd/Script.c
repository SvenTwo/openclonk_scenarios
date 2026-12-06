#include Wipf

public func Initialize()
{
	SetGraphics(nil, Wipf);
	SetClrModulation(RGB(65, 255, 105));
	return _inherited(...);
}

local last_landing_sound_frame;

protected func ContactBottom()
{
	if (GetProcedure() == "FLIGHT" && GetYDir(100) > 0 && last_landing_sound_frame != FrameCounter())
	{
		// Movement can probe the ground more than once in the same frame.
		last_landing_sound_frame = FrameCounter();
		Sound("Slime::SlimeHit*");
	}
	return false;
}

public func FxIntActivityTimer(object target, proplist effect, int time)
{
	// Keep the normal Wipf behavior when burrowing, swimming, or looking for a target.
	if (Contained() || Stuck() || IsDigging() || IsSwimming())
		return _inherited(target, effect, time, ...);

	var victim = FindObject(Find_OCF(OCF_CrewMember), Find_Not(Find_Owner(NO_OWNER)),
	                        Find_NoContainer(), Find_Layer(GetObjectLayer()), Find_Distance(110),
	                        Find_PathFree(this), Sort_Distance());
	if (!victim)
		return _inherited(target, effect, time, ...);

	var dx = victim->GetX() - GetX();
	var dy = victim->GetY() - GetY();
	if (Distance(dx, dy) <= 14 && (!effect.next_bite || time >= effect.next_bite))
	{
		effect.next_bite = time + 30;
		victim->DoEnergy(-3, false, FX_Call_EngObjHit, NO_OWNER);
		Sound("Liquids::Bubble?", { volume = 57 });
	}
	if (!(IsStanding() || IsWalking()))
		return FX_OK;

	if (Abs(dx) <= 5 && Abs(dy) <= 10)
	{
		if (IsWalking()) SetAction("Stand");
		return FX_OK;
	}
	if (IsStanding()) SetAction("Walk");
	var facing = Sign(dx);
	if (!facing) facing = GetDir() * 2 - 1;
	if (facing < 0)
	{
		SetDir(DIR_Left);
		SetComDir(COMD_Left);
	}
	else
	{
		SetDir(DIR_Right);
		SetComDir(COMD_Right);
	}
	if ((GetContact(-1, CNAT_Bottom) & CNAT_Bottom) &&
	    (dy < -12 || GBackSolid(facing * 8, 1)))
		Jump();
	return FX_OK;
}

local Name = "$Name$";
local Description = "$Description$";
local Collectible = false;
