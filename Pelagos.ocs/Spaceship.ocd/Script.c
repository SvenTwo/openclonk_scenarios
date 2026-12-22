#include Library_Structure

local Name = "Survey shuttle";

public func IsContainer() { return true; }

protected func RejectCollect(id objid, object obj)
{
	if (obj && (obj->GetOCF() & OCF_CrewMember)) return false;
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
	if (open == hatch_open || (open && !landed)) return;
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
	if (first && landed) SetHatchOpen(true);
}

public func OnShownInInteractionMenuStop(bool last)
{
	if (last) SetHatchOpen(false);
}


local pilot_mesh, pilot_pose;
local landed, pilot, sea_y, speed, destination, descent, depart;

public func BeginApproach(int sea)
{
	sea_y = sea;
	speed = 3;
	SetGearStowed(true);
	AddTimer(this.Flight, 1);
}

public func Board(object crew)
{
	if (!crew->Enter(this)) return false;
	if (!pilot) SeatPilot(crew);
	GetPlayer(crew->GetOwner())->SetViewTarget(this, true);
	return true;
}

private func SeatPilot(object clonk)
{
	if (!clonk) return;
	pilot = clonk;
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

public func ContainedLeft(object crew) { if (crew == pilot) speed = -4; return true; }
public func ContainedRight(object crew) { if (crew == pilot) speed = 4; return true; }
public func ContainedUp(object crew) { if (crew == pilot) speed = 0; return true; }
public func ContainedStop(object crew, int control) { return true; }

private func NearestPole()
{
	var north = LandscapeWidth() / 4;
	if (Abs(WorldDeltaX(GetX(), north)) < north) return north;
	return 3 * north;
}

public func ContainedDown(object crew)
{
	if (landed) return crew->Exit(10, 17);
	if (depart || descent || crew != pilot) return true;
	var pole = NearestPole();
	if (Abs(WorldDeltaX(GetX(), pole)) > 115)
	{
		Message("Open water! Fly over the ice.");
		return true;
	}
	// Guide the last few metres onto the flat part of the chosen shelf.
	destination = pole;
	descent = 1;
	SetGearStowed(false);
	Sound("Structures::Elevator::Start");
	return true;
}

private func Flight()
{
	if (depart)
	{
		++depart;
		if (depart == 48) SetGearStowed(true);
		if (depart > 30)
		{
			var dx = BoundBy((depart - 75) / 4, 0, 15);
			SetPosition(NormalizeX(GetX() + dx), GetY() - Min(5, (depart - 24) / 10));
			LandingJets(Max(0, 100 - dx * 10), depart);
			FireBoosters(Min(dx * 10, 100), dx);
		}
		if (depart == 155)
		{
			RemoveTimer(this.Flight);
			GameCall("Recovered");
		}
		return;
	}
	if (descent)
	{
		var delta = WorldDeltaX(GetX(), destination);
		var floor = sea_y - 64;
		while (!GBackSolid(destination, floor) && floor < sea_y) ++floor;
		var remaining = floor - 36 - GetY();
		SetPosition(GetX() + BoundBy(delta, -3, 3), GetY() + BoundBy(remaining, 0, 2));
		LandingJets(64, remaining);
		if (remaining <= 0 && !delta)
		{
			landed = true;
			RemoveTimer(this.Flight);
			SetHatchOpen(true);
			Sound("Structures::Elevator::Stop");
			for (var crew in FindObjects(Find_Container(this), Find_OCF(OCF_CrewMember)))
			{
				crew->Exit(10, 15);
				GetPlayer(crew->GetOwner())->ResetCursorView(true);
			}
			pilot = nil;
			Message("");
			GameCall("OnIce");
		}
		return;
	}
	if (!pilot) SeatPilot(FindObject(Find_Container(this), Find_OCF(OCF_CrewMember)));
	SetPosition(NormalizeX(GetX() + speed), sea_y - 152 + Sin(FrameCounter() * 3, 3));
	if (speed > 0) FireBoosters(80, speed);
	else LandingJets(25, 100);
	if (!(FrameCounter() % 12))
	{
		var dx = WorldDeltaX(GetX(), NearestPole());
		if (Abs(dx) <= 115) Message("Ice in range|Down to land");
		else Message("Polar cap: %d px|%s", Abs(dx), DirectionText(dx));
	}
}

private func DirectionText(int dx)
{
	if (dx < 0) return "Left";
	return "Right";
}

public func IsInteractable(object crew)
{
	return landed && !depart && crew && (crew->FindContents(Veilfin) || FindContents(Veilfin));
}

public func GetInteractionMetaInfo(object crew)
{
	return {Description = "$Return$", IconID = Veilfin};
}

public func Interact(object crew)
{
	if (!IsInteractable(crew)) return false;
	SetHatchOpen(false);
	landed = false;
	depart = 1;
	for (var astronaut in FindObjects(Find_OCF(OCF_CrewMember), Find_NoContainer())) Board(astronaut);
	GameCall("Departing");
	AddTimer(this.Flight, 1);
	return true;
}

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
			               { Prototype = Particles_Dust(), Size = PV_Linear(5, 23), R = 187, G = 217, B = 243 }, 2);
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
