#include Library_Structure
#include Library_FlightAudio

local Name = "Mining ship";

protected func Initialize()
{
	// A parked shuttle at the base may have no pilot until the return trip.
	if (GetOwner() == NO_OWNER && GetPlayerCount())
		SetColor(GetPlayer(GetPlayerByIndex(0))->GetColor());
	return _inherited(...);
}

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

public func SetGearStowed(bool stow, bool silent, bool instant)
{
	if (stow == gear_stowed) return;
	gear_stowed = stow;
	if (instant) PlayAnimation("StowGear", 6, Anim_Const(GetAnimationLength("StowGear") * stow), Anim_Const(1000));
	else MovePanel("StowGear", 6, stow, 42);
	if (!silent) Sound("Structures::Elevator::Start");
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

public func Board(object clonk)
{
	if (pilot && clonk && !clonk->Contained())
	{
		if (!clonk->Enter(this)) return false;
		GetPlayer(clonk->GetOwner())->SetViewTarget(this, true);
		return true;
	}
	if (!clonk || pilot || clonk->Contained() || !clonk->GetAlive()) return false;
	if (!clonk->Enter(this)) return false;
	SeatPilot(clonk);
	return true;
}

private func SeatPilot(object clonk)
{
	if (!clonk) return;
	pilot = clonk;
	SetColor(GetPlayer(clonk->GetOwner())->GetColor());
	clonk->SetCommand("None");
	clonk->SetAction("Walk");
	clonk->SetDir(DIR_Right);
	pilot_pose = clonk->PlayAnimation("Drive", 15, Anim_Const(10), Anim_Const(1000));
	var seat = Trans_Mul(Trans_Translate(-1800, -550, 0), Trans_Rotate(140, 0, 1, 0),
	                     Trans_Rotate(-90, 0, 0, 1), Trans_Scale(890));
	pilot_mesh = AttachMesh(clonk, "Pilot", "skeleton_body", seat, AM_DrawBefore);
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

private func PilotControl(object clonk, int ctrl, bool held)
{
	if (clonk != pilot) return false;
	var fx = GetEffect("ShuttleFlight", this);
	if (!fx || !fx.manual) return false;
	if (ctrl == CON_Left) fx.left = held;
	if (ctrl == CON_Right) fx.right = held;
	if (ctrl == CON_Up) fx.boost = held;
	if (ctrl == CON_Down && held) fx.returning = true;
	return true;
}

public func ContainedLeft(object clonk) { return PilotControl(clonk, CON_Left, true); }
public func ContainedRight(object clonk) { return PilotControl(clonk, CON_Right, true); }
public func ContainedUp(object clonk) { return PilotControl(clonk, CON_Up, true); }
public func ContainedStop(object clonk, int ctrl) { return PilotControl(clonk, ctrl, false); }

public func ContainedDown(object clonk)
{
	if (clonk != pilot) return false;
	if (GetEffect("ShuttleFlight", this)) return PilotControl(clonk, CON_Down, true);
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
	if (Board(crew)) Launch(crew, true);
	return FX_Execute_Kill;
}

private func FxBoardShuttleStop(object target, proplist fx, int reason, bool temp)
{
	if (temp) return;
	if (fx.walk && fx.crew) fx.crew->StopAnimation(fx.walk);
	SetHatchOpen(false);
}

// Fly three laps, returning the supply ship to its original pad.
public func StartTestFlight(object observer) { return Launch(observer, false); }

public func Launch(object observer, bool manual)
{
	if (GetEffect("ShuttleFlight", this)) return false;
	SetHatchOpen(false);
	MissionCamera->Flight(this);
	var fx = AddEffect("ShuttleFlight", this, 1, 1, this);
	fx.pad_x = GetX();
	fx.pad_y = GetY();
	fx.observer = observer;
	fx.manual = manual;
	fx.speed = 0;
	fx.climb = 0;
	if (manual)
	{
		var plr = observer->GetOwner();
		PlayerMessage(plr, "$Controls$", GetPlayer(plr)->GetControlAssignment(CON_Left, true, true),
		              GetPlayer(plr)->GetControlAssignment(CON_Right, true, true),
		              GetPlayer(plr)->GetControlAssignment(CON_Up, true, true),
		              GetPlayer(plr)->GetControlAssignment(CON_Down, true, true));
	}
	if (observer) GetPlayer(observer->GetOwner())->SetViewTarget(this);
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

public func FireBoosters(int power, int speed, int facing)
{
	if (!facing) facing = 1;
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
		Exhaust(-56 * facing, y, -58 * facing, 0, power);
		// Fill the gaps between ticks, even at maximum orbital speed.
		for (var x = 0; x < speed; x += 4)
		{
			CreateParticle("Magic", (-56 - x) * facing, y, -12 * facing, PV_Random(-2, 2), 26, wake);
			CreateParticle("Magic", (-56 - x) * facing, y, -12 * facing, 0, 17, { Prototype = wake, Size = 12, BlitMode = GFX_BLIT_Additive });
		}
	}
}

// Keep the pilot above the ridges. The landing approach uses
// the shortest route to the pad, including across the wrap seam.
private func PilotOrbit(proplist fx)
{
	// The structure still receives gravity between script ticks.
	SetSpeed(0, 0);
	var direction = 0;
	if (fx.left) --direction;
	if (fx.right) ++direction;
	// Up alone climbs. With a horizontal direction it still boosts.
	// Keep the ship clear of the sky boundary and return to cruise
	// altitude before the scripted landing approach starts.
	var cruise_y = fx.pad_y - 156;
	if (fx.returning)
		fx.climb = Max(0, fx.climb - 12);
	else if (fx.boost && !direction && fx.climb < cruise_y - 128)
	{
		fx.climb = Min(cruise_y - 128, fx.climb + 8);
		LandingJets(80, 156 + fx.climb);
	}
	var desired = direction * 9;
	if (fx.boost) desired = direction * 36;
	var home = WorldDeltaX(GetX(), fx.pad_x);
	if (fx.returning)
	{
		// Brake at one pixel per tick per tick before reaching the pad.
		var limit = Min(36, Sqrt(2 * Abs(home)));
		desired = BoundBy(home, -limit, limit);
		if (!home && !fx.speed && !fx.climb)
		{
			SetPosition(fx.pad_x, cruise_y);
			fx.landing = true;
			SetObjDrawTransform(1000, 0, 0, 0, 1000, 0);
			return;
		}
	}
	fx.speed += BoundBy(desired - fx.speed, -1, 1);
	SetPosition(NormalizeX(GetX() + fx.speed), cruise_y - fx.climb);
	if (fx.speed) EngineSound(28 + Abs(fx.speed) * 2, -27);
	else if (fx.boost && !direction && !fx.returning) EngineSound(80, -27);
	else EngineSound(0);
	if (!fx.speed) return;
	var facing = fx.speed / Abs(fx.speed);
	SetObjDrawTransform(facing * 1000, 0, 0, 0, 1000, 0);
	FireBoosters(Min(100, 28 + Abs(fx.speed) * 2), Abs(fx.speed), facing);
}

private func FxShuttleFlightTimer(object target, proplist fx, int time)
{
	// Allow the airlock to seal before ignition. Lift clear before stowing.
	var t = time - 36;
	if (t < 0) return FX_OK;
	if (fx.manual && t >= 146 && !fx.landing)
	{
		if (!pilot) fx.returning = true;
		PilotOrbit(fx);
		if (fx.landing) fx.approach_start = time;
		if (pilot && GetPlayer(pilot->GetOwner())->GetViewTarget() == this)
			GetPlayer(pilot->GetOwner())->SetViewTarget(this, true);
		return FX_OK;
	}
	if (fx.landing) t = 415 + time - fx.approach_start;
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
	if (fx.observer && GetPlayer(fx.observer->GetOwner())->GetViewTarget() == this)
		GetPlayer(fx.observer->GetOwner())->SetViewTarget(this, true);
	var lift_power = BoundBy(Min(t, 534 - t) * 6, 0, Max(0, 100 - height / 13));
	var boost_power = 0;
	if (!fx.manual) boost_power = BoundBy(Min((t - 132) * 5, (415 - t) * 4), 0, 100);
	LandingJets(lift_power, height / 10);
	if (boost_power) FireBoosters(boost_power, WorldDeltaX(prev_x, GetX()));
	EngineSound(Max(lift_power, boost_power), -27);
	if (t >= 534) return FX_Execute_Kill;
	return FX_OK;
}

private func FxShuttleFlightStop(object target, proplist fx, int reason, bool temp)
{
	if (temp) return;
	StopFlightSound(true);
	MissionCamera->TouchDown(this);
	SetPosition(fx.pad_x, fx.pad_y);
	for (var crew in FindObjects(Find_Container(this), Find_OCF(OCF_CrewMember)))
		if (crew != pilot)
		{
			crew->Exit(-10, 24);
			GetPlayer(crew->GetOwner())->ResetCursorView();
		}
	SetGearStowed(false);
	if (fx.observer && GetPlayer(fx.observer->GetOwner())->GetViewTarget() == this)
		GetPlayer(fx.observer->GetOwner())->ResetCursorView();
}
