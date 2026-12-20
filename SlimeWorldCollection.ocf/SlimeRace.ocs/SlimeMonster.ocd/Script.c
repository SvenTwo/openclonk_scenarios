#include Wipf

public func Initialize()
{
	SetGraphics(nil, Wipf);
	SetCon(200, 100, true);
	SetClrModulation(RGB(65, 255, 105));
	AddTimer("BounceContacts", 1);
	return _inherited(...);
}

protected func ContactBottom()
{
	if (GetYDir(100) > 150 && this.last_landing != FrameCounter())
	{
		this.last_landing = FrameCounter();
		Sound("Slime::SlimeHit*", {volume = 36});
	}
	return false;
}

public func FxIntActivityTimer(object target, proplist effect, int time)
{
	if (!GetAlive() || Contained() || !(IsWalking() || IsStanding())) return FX_OK;
	var dir = GetDir() * 2 - 1;
	var runner = FindObject(Find_OCF(OCF_CrewMember), Find_Not(Find_Property("race_ogre")), Find_NoContainer(), Find_Distance(105), Sort_Distance());
	if (runner && Abs(runner->GetX() - GetX()) > 8)
		dir = Sign(runner->GetX() - GetX());
	// A walking Wipf can cover 20 pixels between activity checks.
	if (!GBackSolid(dir * 26, 23) || GetX() + dir * 26 < 0 || GetX() + dir * 26 >= LandscapeWidth())
		dir = -dir;
	if (IsStanding()) SetAction("Walk");
	SetDir((dir + 1) / 2);
	if (dir < 0) SetComDir(COMD_Left);
	else SetComDir(COMD_Right);
	if (GBackSolid(dir * 12, 0) || (effect.last_x != nil && Abs(GetX() - effect.last_x) < 3))
		Jump();
	effect.last_x = GetX();
	return FX_OK;
}

// The running body spans about 28 by 14 pixels. Ignore ears and trailing feet.
private func TouchesBody(object obj, int dx, int dy)
{
	// Two matching ellipses touch at twice their individual radii.
	if (obj->GetID() == SlimeMonster)
		return dx * dx + 4 * dy * dy <= 28 * 28;

	// Test the nearest point of the other shape against the body ellipse.
	var x = Max(0, Abs(dx) - obj->GetObjWidth() / 2);
	var y = Max(0, Abs(dy) - obj->GetObjHeight() / 2);
	return x * x + 4 * y * y <= 14 * 14;
}

private func BounceContacts()
{
	if (!GetAlive() || Contained() || Stuck()) return;
	for (var obj in FindObjects(Find_AtRect(-15, -8, 31, 17), Find_NoContainer(), Find_Exclude(this),
	                           Find_Category(C4D_Living | C4D_Object | C4D_Vehicle)))
	{
		if (obj.race_ogre || obj->Stuck() || obj.race_rebound_until > FrameCounter()) continue;
		var dx = obj->GetX() - GetX(), dy = obj->GetY() - GetY();
		var crew = obj->GetOCF() & OCF_CrewMember;
		if (!TouchesBody(obj, dx, dy)) continue;
		if (obj->GetID() == SlimeMonster && obj->ObjectNumber() < ObjectNumber()) continue;
		var vx = GetXDir(100), vy = GetYDir(100);
		var ox = obj->GetXDir(100), oy = obj->GetYDir(100);
		if (dy > 6 && dy >= Abs(dx))
		{
			if (vy < oy) continue;
			SetAction("Jump");
			SetYDir(-BoundBy(vy - oy, 240, 550), 100);
			if (!obj->GetContact(-1, CNAT_Bottom)) obj->SetYDir(Max(vy, 180), 100);
		}
		else if (dy < -6 && -dy >= Abs(dx))
		{
			if (oy < vy) continue;
			var speed = BoundBy(oy - vy, 410, 550);
			if (crew && GetPlayerControlState(obj->GetController(), CON_Up)) speed = 700;
			if (crew || obj->GetID() == SlimeMonster) obj->SetAction("Jump");
			obj->SetYDir(-speed, 100);
			obj->SetXDir(ox + vx / 3, 100);
			if (!GetContact(-1, CNAT_Bottom)) SetYDir(Max(oy, 180), 100);
		}
		else
		{
			var side = Sign(dx);
			if (!side) side = 1;
			if ((vx - ox) * side < 0) continue;
			// Exchange incoming speed and add a small separating impulse.
			SetAction("Jump");
			SetComDir(COMD_Stop);
			SetXDir(-side * BoundBy(130 - side * ox, 160, 650), 100);
			SetYDir(-190, 100);
			if (crew || obj->GetID() == SlimeMonster) obj->SetAction("Jump");
			obj->SetXDir(side * BoundBy(130 + side * vx, 160, 950), 100);
			obj->SetYDir(Min(oy, -240), 100);
		}
		obj.race_rebound_until = FrameCounter() + 6;
		Sound("Slime::SlimeBounce24", {volume = 52});
	}
}

local MaxEnergy = 100000;
local Name = "$Name$";
local Description = "$Description$";
local Collectible = false;
