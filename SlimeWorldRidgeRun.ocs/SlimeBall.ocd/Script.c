local next_rebound;

protected func Initialize()
{
	SetClrModulation(RGB(115, 255, 90));
	ScheduleCall(this, "RemoveObject", 288, 1);
}

public func Launch(int xdir, int ydir, object source)
{
	SetXDir(xdir, 100);
	SetYDir(ydir, 100);
	AddEffect("HitCheck", this, 1, 1, nil, nil, source);
}

public func HitObject(object target)
{
	if (!target || !target->GetAlive() || FrameCounter() < next_rebound) return;
	if (target->IsRidgeSpawnProtected()) return;
	next_rebound = FrameCounter() + 6;
	var xdir = GetXDir(100), ydir = GetYDir(100);
	target->Fling(xdir * 3 / 5, Min(ydir * 3 / 5, -240), 100);
	SetXDir(-xdir * 3 / 4, 100);
	SetYDir(-ydir * 3 / 4, 100);
	Sound("Slime::SlimeBounce24");
}

protected func Hit(int xdir, int ydir)
{
	var x = GetX() + 2 * Sign(xdir), y = GetY() + 2 * Sign(ydir);
	var radius = 8;
	for (var row = -radius; row < radius; ++row)
	{
		var width = Sqrt(radius * radius - row * row);
		if (!width) continue;
		var top = y + row;
		DrawMaterialQuad("Slime-slime", x - width, top, x + width, top,
		                 x + width, top + 1, x - width, top + 1, DMQ_Bridge);
	}
	Sound("Liquids::Splash?");
	RemoveObject();
}

local Name = "$Name$";
local Description = "$Description$";
