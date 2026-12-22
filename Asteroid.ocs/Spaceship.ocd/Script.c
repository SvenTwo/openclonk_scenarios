#include Library_Structure

local Name = "Mining ship";

public func IsContainer() { return true; }

protected func RejectCollect(id objid, object obj)
{
	return obj && !(obj->GetOCF() & (OCF_Collectible | OCF_CrewMember));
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
	if (last && !GetEffect("BoardShuttle", this)) SetHatchOpen(false);
}

public func IsInteractable(object clonk)
{
	return (!pilot || pilot == clonk) && !GetEffect("BoardShuttle", this) && !GetEffect("ShuttleFlight", this);
}

public func GetInteractionMetaInfo(object clonk)
{
	if (pilot) return { Description = "$LeaveShip$", IconID = Icon_Exit };
	return { Description = "$TestFlight$", IconID = Boompack };
}

local pilot, pilot_mesh, pilot_pose;

public func GetPilot() { return pilot; }

private func Board(object clonk)
{
	if (!clonk || pilot || clonk->Contained() || !clonk->GetAlive()) return false;
	if (!clonk->Enter(this)) return false;
	pilot = clonk;
	clonk->SetCommand("None");
	clonk->SetAction("Walk");
	clonk->SetDir(DIR_Right);
	pilot_pose = clonk->PlayAnimation("Drive", 15, Anim_Const(10), Anim_Const(1000));
	var seat = Trans_Mul(Trans_Translate(-1800, -550, 0), Trans_Rotate(140, 0, 1, 0),
	                     Trans_Rotate(-90, 0, 0, 1), Trans_Scale(890));
	pilot_mesh = AttachMesh(clonk, "Pilot", "skeleton_body", seat, AM_DrawBefore);
	return true;
}

public func Ejection(object obj)
{
	if (obj == pilot)
	{
		DetachMesh(pilot_mesh);
		obj->StopAnimation(pilot_pose);
		pilot = pilot_mesh = pilot_pose = nil;
	}
	return _inherited(obj, ...);
}

public func ContainedDown(object clonk)
{
	if (clonk != pilot || GetEffect("ShuttleFlight", this)) return false;
	SetHatchOpen(true);
	ScheduleCall(this, "SetHatchOpen", 60, 1, false);
	return clonk->Exit(10, 24);
}

public func Interact(object clonk)
{
	if (!clonk || !IsInteractable(clonk)) return false;
	if (pilot) return ContainedDown(clonk);
	if (clonk->Contained() || !clonk->GetAlive()) return false;
	SetHatchOpen(true);
	var fx = AddEffect("BoardShuttle", this, 1, 1, this);
	fx.crew = clonk;
	clonk->SetCommand("MoveTo", nil, NormalizeX(GetX() + 13), GetY() + 23);
	return true;
}

private func FxBoardShuttleTimer(object target, proplist fx, int time)
{
	var crew = fx.crew;
	if (!crew || !crew->GetAlive() || crew->Contained() || time > 150) return FX_Execute_Kill;
	if (!fx.step)
	{
		if (Abs(WorldDeltaX(GetX() + 13, crew->GetX())) > 6 || Abs(crew->GetY() - GetY() - 23) > 12)
			return FX_OK;
		crew->SetCommand("None");
		crew->SetComDir(COMD_Stop);
		crew->SetSpeed(0, 0);
		if (time < 34) return FX_OK;
		crew->SetDir(DIR_Left);
		fx.walk = crew->PlayAnimation("Walk", 15, Anim_Linear(0, 0, crew->GetAnimationLength("Walk"), 15, ANIM_Loop), Anim_Const(1000));
		fx.start_x = WorldDeltaX(GetX(), crew->GetX());
		fx.start_y = crew->GetY() - GetY();
	}
	// Keep the feet on the steps while approaching the recessed airlock.
	var step = ++fx.step;
	crew->SetSpeed(0, 0);
	var x = fx.start_x + (9 - fx.start_x) * step / 26;
	var y = fx.start_y - (fx.start_y - 8) * step / 26;
	crew->SetPosition(NormalizeX(GetX() + x), GetY() + y);
	if (step < 26) return FX_OK;
	crew->StopAnimation(fx.walk);
	fx.walk = nil;
	if (Board(crew)) StartTestFlight(crew);
	return FX_Execute_Kill;
}

private func FxBoardShuttleStop(object target, proplist fx, int reason, bool temp)
{
	if (temp) return;
	if (fx.walk && fx.crew) fx.crew->StopAnimation(fx.walk);
	SetHatchOpen(false);
}

// Fly three laps, returning the supply ship to its original pad.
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

// The core follows the nozzle, while the fading wake stays at the longitude
// where it was emitted. The planet renderer bends that trail with the world.
private func Exhaust(int x, int y, int dx, int dy, int power)
{
	if (power <= 0) return;
	var size = 3 + power / 10;
	var plume = {
		Attach = ATTACH_MoveRelative | ATTACH_Back, BlitMode = GFX_BLIT_Additive,
		Alpha = PV_Linear(156, 0), Size = PV_Linear(size, 3),
		R = 255, G = PV_KeyFrames(0, 0, 217, 320, 99, 1000, 8),
		B = PV_Linear(36, 0)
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
		// Start inside the lift nozzle so the hull occludes the engine core.
		Exhaust(side * 23, 27, side * 5, 44, power);
		if (height < 23 && power > 15)
			CreateParticle("Smoke", side * 23, 36 + height, side * RandomX(6, 24), -RandomX(1, 7), 22,
			               { Prototype = Particles_Dust(), Size = PV_Linear(5, 23), R = 160, G = 139, B = 120 }, 2);
	}
}

public func FireBoosters(int power, int speed)
{
	power = BoundBy(power, 0, 100);
	if (!power) return;
	var wake = {
		Size = PV_KeyFrames(0, 0, 16, 300, 24, 1000, 5),
		R = 255, G = PV_KeyFrames(0, 0, 175, 220, 82, 650, 16, 1000, 0), B = 3,
		Alpha = PV_KeyFrames(0, 0, 230, 400, 165, 1000, 0),
		Rotation = PV_Random(0, 360)
	};
	for (var y in [-3, 14])
	{
		Exhaust(-56, y, -58, 0, power);
		// Fill the gaps between ticks, even at maximum orbital speed.
		for (var x = 0; x < speed; x += 4)
		{
			CreateParticle("Magic", -56 - x, y, -12, PV_Random(-2, 2), 26, wake);
			CreateParticle("Magic", -56 - x, y, -12, 0, 17, { Prototype = wake, Size = 12, BlitMode = GFX_BLIT_Additive });
		}
	}
}

private func FxShuttleFlightTimer(object target, proplist fx, int time)
{
	// Allow the airlock to seal before ignition. Lift clear before stowing.
	var t = time - 36;
	if (t < 0) return FX_OK;
	if (t == 0 || t == 134) Sound("Objects::Boompack::Launch");
	if (t == 56) SetGearStowed(true);
	if (t == 426) SetGearStowed(false);

	// Ease into and out of the orbit without jumping at the horizontal seam.
	// Rise 156 pixels to clear the tallest ridges. Positions use tenths of a pixel.
	var lift = BoundBy(Min(t - 12, 520 - t), 0, 90);
	var height = 780 - Cos(2 * lift, 780);
	var travel = BoundBy(t - 146, 0, 270);
	var distance = LandscapeWidth() * 3 * (10000 - Cos(18000 * travel / 270, 10000, 100)) / 2000;
	var prev_x = GetX();
	SetPosition(10 * NormalizeX(fx.pad_x + distance / 10) + distance % 10, 10 * fx.pad_y - height, false, 10);
	// The regular following camera falls behind at orbital speed.
	if (fx.observer && GetPlrView(fx.observer->GetOwner()) == this)
		SetPlrView(fx.observer->GetOwner(), this, true);
	LandingJets(BoundBy(Min(t, 534 - t) * 6, 0, Max(0, 100 - height / 13)), height / 10);
	FireBoosters(BoundBy(Min((t - 132) * 5, (415 - t) * 4), 0, 100), WorldDeltaX(prev_x, GetX()));
	if (t >= 534) return FX_Execute_Kill;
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
