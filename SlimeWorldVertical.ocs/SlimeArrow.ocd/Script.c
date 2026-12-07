#include Arrow

public func InitialStackCount() { return 5; }

protected func Construction()
{
	SetClrModulation(RGB(115, 255, 120));
	return inherited(...);
}

public func Launch(int angle, int strength, object shooter, object weapon)
{
	inherited(angle, strength, shooter, weapon, ...);
	RemoveEffect("SlimeTrail", this);
	var trail = AddEffect("SlimeTrail", this, 1, 1, this);
	if (trail) trail.positions = [];
}

public func FxSlimeTrailTimer(object target, proplist trail, int time)
{
	if (!GetEffect("InFlight", this) || time > 16) return FX_Execute_Kill;

	// Leave two frames of clearance between the solid trail and the arrow.
	var positions = trail.positions;
	positions[time] = [GetX(), GetY()];
	if (time < 4) return FX_OK;
	var start = positions[time - 3], end = positions[time - 2];
	if (start[0] == end[0] && start[1] == end[1]) return FX_OK;

	// Avoid enclosing a Clonk who crosses the arrow's path.
	var x = Min(start[0], end[0]) - GetX() - 9;
	var y = Min(start[1], end[1]) - GetY() - 12;
	if (FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(),
	               Find_InRect(x, y, Abs(end[0] - start[0]) + 19, Abs(end[1] - start[1]) + 25)))
		return FX_OK;

	var angle = Angle(start[0], start[1], end[0], end[1]);
	var dx = Cos(angle, 3), dy = Sin(angle, 3);
	DrawMaterialQuad("Slime-slime", start[0] + dx, start[1] + dy, end[0] + dx, end[1] + dy,
	                 end[0] - dx, end[1] - dy, start[0] - dx, start[1] - dy, DMQ_Bridge);
	return FX_OK;
}

local Name = "$Name$";
local Description = "$Description$";
