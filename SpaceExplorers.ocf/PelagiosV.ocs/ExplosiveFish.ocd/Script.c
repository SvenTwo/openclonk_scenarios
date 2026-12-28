#include Library_CoralFeeding

local Name = "Explosive Fish";
local Description = "Chases divers and swells up just before it explodes.";
local size, blast, phase, target, next_scan, detonate, clip;

public func SetSize(int index)
{
	size = [550, 735, 920, 1120][index];
	// Firestone uses 18. A full box uses Sqrt(18**2 * 5).
	blast = [9, 18, 28, 40][index];
	Face(0);
}

func Initialize()
{
	heading = Random(2) * 2 - 1;
	phase = Random(360);
	next_scan = FrameCounter() + Random(12);
	SetSize(0);
	StopFeeding();
	SetAction("Swim");
	SetComDir(COMD_None);
	Animate("Swim", 48);
	AddTimer(this.Swim, 2);
}

private func Animate(string name, int duration)
{
	if (clip == name) return;
	clip = name;
	var mode = ANIM_Loop;
	if (name == "Inflate") mode = ANIM_Hold;
	PlayAnimation(name, 5, Anim_Linear(0, 0, GetAnimationLength(name), duration, mode));
}

private func Face(int pitch)
{
	var yaw = 0;
	if (heading < 0) yaw = 180;
	this.MeshTransformation = Trans_Mul(Trans_Rotate(pitch, 0, 0, 1), Trans_Rotate(yaw, 0, 1, 0), Trans_Scale(size));
}

private func Pursue(int now)
{
	var dx = WorldDeltaX(GetX(), target->GetX()), dy = target->GetY() - GetY();
	var distance = Distance(0, 0, dx, dy);
	if (!detonate)
	{
		if (distance <= 5 + size / 125 && PathFree(GetX(), GetY(), target->GetX(), target->GetY()))
		{
			detonate = now + 14;
			Sound("Pelagios::Inflate", {volume = 85, pitch = (850 - size) / 18});
			Animate("Inflate", 14);
		}
		else Animate("Pursuit", 10);
	}
	// Swim runs every two frames. Avoid overshooting the diver at close range.
	if (!distance) return SetSpeed(0, 0);
	if (dx) heading = BoundBy(dx, -1, 1);
	Face(heading * (Angle(0, 0, Abs(dx), dy) - 90));
	var speed = Min(24, distance * 5);
	SetSpeed(speed * dx / distance, speed * dy / distance);
}

private func Swim()
{
	var now = FrameCounter();
	if (detonate)
	{
		if (now >= detonate) return Explode(blast);
		// Keep chasing the original diver without restarting the fuse.
		if (target && !target->Contained() && GBackLiquid()) Pursue(now);
		return;
	}
	if (!GBackLiquid())
	{
		if (GetAction() == "Swim")
		{
			SetAction("Idle");
			target = nil;
			StopFeeding();
			Animate("Swim", 16);
		}
		if (GetContact(-1, CNAT_Bottom) && !Random(18)) SetSpeed(heading * 6, -12);
		return;
	}
	if (GetAction() != "Swim")
	{
		SetAction("Swim");
		SetComDir(COMD_None);
	}
	if (now >= next_scan)
	{
		next_scan = now + 12;
		var diver = FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Action("Swim"),
		                       Find_Distance(105), Find_PathFree(), Sort_Distance());
		if (diver && !target)
		{
			StopFeeding();
			Sound("Pelagios::Call", {volume = 67, pitch = (850 - size) / 9});
		}
		target = diver;
	}
	if (target && !target->Contained() && target->GBackLiquid()) return Pursue(now);
	Animate("Swim", 48);
	phase = (phase + 6) % 360;
	if (!Feed())
	{
		if (!GBackLiquid(heading * 13, 0) || !Random(150)) heading = -heading;
		var rise = Sin(phase, 3);
		if (!GBackLiquid(0, 13)) rise = -4;
		if (!GBackLiquid(0, -13)) rise = 4;
		SetSpeed(heading * 4, rise);
	}
	Face(Sin(phase, 6));
}

local ActMap = {
	Swim = {Prototype = Action, Name = "Swim", Procedure = DFA_SWIM, Speed = 300, Accel = 20, Decel = 20, Length = 1, Delay = 0, NextAction = "Swim"}
};
