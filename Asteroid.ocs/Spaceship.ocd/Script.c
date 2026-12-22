#include Library_Structure

local Name = "Mining ship";

public func IsContainer() { return true; }

protected func RejectCollect(id objid, object obj)
{
	return obj && !(obj->GetOCF() & OCF_Collectible);
}

local hatch_open = false;
local gear_stowed = false;

private func MovePanel(string clip, int slot, bool forward, int duration)
{
	var length = GetAnimationLength(clip);
	if (!length) return;
	var pos = 0, end = length;
	if (!forward) { pos = length; end = 0; }
	var previous = GetRootAnimation(slot);
	if (previous != nil) pos = GetAnimationPosition(previous);
	if (pos == end)
	{
		PlayAnimation(clip, slot, Anim_Const(end));
		return;
	}
	PlayAnimation(clip, slot, Anim_Linear(pos, pos, end, Max(1, duration * Abs(end - pos) / length), ANIM_Hold));
}

public func SetHatchOpen(bool open)
{
	if (open == hatch_open || (open && GetEffect("ShuttleFlight", this))) return;
	hatch_open = open;
	MovePanel("OpenHatch", 5, open, 34);
	if (open) Sound("Structures::DoorOpen*");
	else Sound("Structures::DoorClose*");
}

public func SetGearStowed(bool stow)
{
	if (stow == gear_stowed) return;
	gear_stowed = stow;
	MovePanel("StowGear", 6, stow, 42);
	Sound("Structures::Elevator::Start");
}

public func OnShownInInteractionMenuStart(bool first)
{
	if (first) SetHatchOpen(true);
}

public func OnShownInInteractionMenuStop(bool last)
{
	if (last) SetHatchOpen(false);
}

public func IsInteractable(object clonk)
{
	return !GetEffect("ShuttleFlight", this);
}

public func GetInteractionMetaInfo(object clonk)
{
	return { Description = "$TestFlight$", IconID = Boompack };
}

public func Interact(object clonk)
{
	return StartTestFlight(clonk);
}

// Fly one lap, returning the supply ship to its original pad.
public func StartTestFlight(object observer)
{
	if (GetEffect("ShuttleFlight", this)) return false;
	SetHatchOpen(false);
	var fx = AddEffect("ShuttleFlight", this, 1, 1, this);
	fx.pad_x = GetX();
	fx.pad_y = GetY();
	fx.observer = observer;
	if (observer) SetPlrView(observer->GetOwner(), this);
	return true;
}

private func Exhaust(int x, int y, int dx, int dy, int power)
{
	if (power <= 0) return;
	var size = 3 + power / 12;
	var plume = {
		Attach = ATTACH_MoveRelative, BlitMode = GFX_BLIT_Additive, Alpha = PV_Linear(144, 0),
		Size = PV_Linear(size, 2), Rotation = PV_Random(0, 360),
		R = PV_Linear(60, 25), G = PV_Linear(220, 54), B = 255
	};
	var vx = dx * power / 100, vy = dy * power / 100;
	for (var step = 0; step < 3; ++step)
		CreateParticle("Magic", x + vx * step / 30, y + vy * step / 30,
		               PV_Random(vx - 4, vx + 4), PV_Random(vy - 4, vy + 4), RandomX(8, 13), plume);
	CreateParticle("Flash", x, y, 0, 0, 4, { Prototype = plume, Size = size * 2 });
}

private func LandingJets(int power, int height)
{
	for (var side in [-1, 1])
	{
		Exhaust(side * 23, 26, side * 7, 38, power);
		if (height < 23 && power > 15)
			CreateParticle("Smoke", side * 23, 36 + height, side * RandomX(6, 24), -RandomX(1, 7), 22,
			               { Prototype = Particles_Dust(), Size = PV_Linear(5, 23), R = 160, G = 139, B = 120 }, 2);
	}
}

public func FireBoosters(int power)
{
	power = BoundBy(power, 0, 100);
	for (var y in [-3, 14])
		Exhaust(-56, y, -58, 0, power);
}

private func FxShuttleFlightTimer(object target, proplist fx, int time)
{
	// Allow the airlock to seal before ignition. Lift clear before stowing.
	var t = time - 36;
	if (t < 0) return FX_OK;
	if (t == 0 || t == 134) Sound("Objects::Boompack::Launch");
	if (t == 56) SetGearStowed(true);
	if (t == 332) SetGearStowed(false);

	// Ease into and out of the orbit without jumping at the horizontal seam.
	// Rise 156 pixels to clear the tallest ridges. Positions use tenths of a pixel.
	var lift = BoundBy(Min(t - 12, 426 - t), 0, 90);
	var height = 780 - Cos(2 * lift, 780);
	var travel = BoundBy(t - 146, 0, 176);
	var distance = LandscapeWidth() * (10000 - Cos(18000 * travel / 176, 10000, 100)) / 2000;
	SetPosition(10 * NormalizeX(fx.pad_x + distance / 10) + distance % 10, 10 * fx.pad_y - height, false, 10);
	// The regular following camera falls behind at orbital speed.
	if (fx.observer && GetPlrView(fx.observer->GetOwner()) == this)
		SetPlrView(fx.observer->GetOwner(), this, true);
	LandingJets(BoundBy(Min(t, 440 - t) * 6, 0, Max(0, 100 - height / 13)), height / 10);
	FireBoosters(BoundBy(Min((t - 132) * 5, (302 - t) * 4), 0, 100));
	if (t >= 440) return FX_Execute_Kill;
	return FX_OK;
}

private func FxShuttleFlightStop(object target, proplist fx, int reason, bool temp)
{
	if (temp) return;
	SetPosition(fx.pad_x, fx.pad_y);
	SetGearStowed(false);
	if (fx.observer && GetPlrView(fx.observer->GetOwner()) == this)
		ResetCursorView(fx.observer->GetOwner());
}
