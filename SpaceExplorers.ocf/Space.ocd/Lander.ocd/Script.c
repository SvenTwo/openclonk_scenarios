#include Library_Structure
#include Library_FlightAudio

local Name = "Lunar lander";
local Description = "Hold Up for both engines, Left for the right engine or Right for the left. Release to cut thrust. Land slowly and upright.";
local pilot, landed, outbound, pad_x, pad_y, ocean;
local px, py, vx, vy, tilt, spin, hold_left, hold_right, hold_up;

public func IsContainer() { return true; }
protected func RejectCollect(id type, object obj)
{
	return obj && !(obj->GetOCF() & (OCF_Collectible | OCF_CrewMember));
}

local stance = 34, nozzle = 25;
public func UseV1()
{
	SetGraphics("V1");
	stance = 12;
	nozzle = 19;
	SetVertex(0, VTX_X, -stance, VTX_SetPermanent);
	SetVertex(1, VTX_X, stance, VTX_SetPermanent);
}

public func BeginApproach(int x, int y, bool water)
{
	SetLightRange(245, 65);
	pad_x = x;
	pad_y = y;
	ocean = water;
	Approach();
}

public func StartFlight()
{
	MissionCamera->Flight(this);
	AddTimer(this.Flight, 1);
}

private func ApproachLead() { return 190; }
private func ApproachY() { return pad_y - 247; }
private func FlightWind() { return BoundBy(GetWind(), -32, 32); }

// Position and velocity use thousandths of a pixel. Angles use thousandths
// of a degree. Preserve the subpixel remainder when crossing the seam.
private func Approach()
{
	px = NormalizeX(pad_x - ApproachLead()) * 1000;
	py = ApproachY() * 1000;
	vx = 1450;
	vy = 350;
	tilt = spin = 0;
	SetPosition(px / 1000, py / 1000);
	this.MeshTransformation = nil;
}

public func Board(object crew)
{
	if (!crew->Enter(this)) return false;
	if (!pilot) SetPilot(crew);
	GetPlayer(crew->GetOwner())->SetViewTarget(this, true);
	return true;
}

private func SetPilot(object crew)
{
	pilot = crew;
	hold_left = hold_right = hold_up = false;
	if (crew) SetColor(GetPlayer(crew->GetOwner())->GetColor());
}

// Track each control separately so releasing Up preserves any held turn.
private func SetThrust(object crew, int ctrl, bool held)
{
	if (crew != pilot || outbound || landed) return true;
	if (ctrl == CON_Left) hold_left = held;
	if (ctrl == CON_Right) hold_right = held;
	if (ctrl == CON_Up) hold_up = held;
	return true;
}

public func ContainedLeft(object crew) { return SetThrust(crew, CON_Left, true); }
public func ContainedRight(object crew) { return SetThrust(crew, CON_Right, true); }
public func ContainedUp(object crew) { return SetThrust(crew, CON_Up, true); }
public func ContainedStop(object crew, int ctrl) { return SetThrust(crew, ctrl, false); }

public func ContainedDown(object crew)
{
	if (landed)
	{
		Message("");
		if (pilot == crew) pilot = nil;
		GetPlayer(crew->GetOwner())->ResetCursorView(true);
		Sound("Library_FlightAudio::Airlock", {volume = 60});
		return crew->Exit(0, 18);
	}
	return true;
}

private func Jet(int side)
{
	var a = tilt / 1000;
	var x = Cos(a, side * 8) - Sin(a, nozzle);
	var y = Cos(a, nozzle) + Sin(a, side * 8);
	CreateParticle("Magic", x, y, -Sin(a, 46) + RandomX(-4, 4), Cos(a, 46), 8,
		{R = 255, G = PV_Linear(242, 69), B = PV_Linear(144, 8), Alpha = PV_Linear(255, 0),
		 Size = PV_Linear(9, 2), BlitMode = GFX_BLIT_Additive}, 2);
}

private func Atmosphere()
{
	// Drag tends toward the moving air's speed, including at zero thrust.
	var wind = FlightWind();
	vx += (wind * 25 - vx) / 170;
	vy -= vy / 340;
	if (wind)
		CreateParticle("Magic", RandomX(-240, 240), RandomX(-110, 100),
		               wind, RandomX(-2, 2), 32,
		               {R = 166, G = 224, B = 255, Size = PV_Linear(3, 1), Stretch = 6000,
		                Rotation = PV_Direction(), Alpha = PV_Linear(215, 0)});
}

private func Flight()
{
	if (!pilot || pilot->Contained() != this) SetPilot(FindObject(Find_Container(this), Find_OCF(OCF_CrewMember)));
	if (!pilot) return StopFlightSound(false);
	SetSpeed(0, 0);
	var tone = -12;
	if (stance == 12) tone = 16;
	if (outbound)
	{
		EngineSound(100, tone);
		Jet(-1); Jet(1);
		SetPosition(GetX(), GetY() - Min(6, ++outbound / 12));
		if (outbound >= 150)
		{
			RemoveTimer(this.Flight);
			StopFlightSound(false);
			// Hold orbit after scripted thrust stops.
			SetSpeed(0, 0);
			SetCategory(C4D_StaticBack);
			GameCall("Recovered");
		}
		return;
	}

	// A single nozzle gives half thrust and a moment about the cabin.
	var thrust = 0;
	spin = spin * 9 / 10;
	if (hold_up || hold_right) { spin += 95; thrust += 21; Jet(-1); }
	if (hold_up || hold_left) { spin -= 95; thrust += 21; Jet(1); }
	if (thrust == 21 && hold_left) tone += 12;
	EngineSound(thrust * 100 / 42, tone);
	tilt = BoundBy(tilt + spin, -65000, 65000);
	this.MeshTransformation = Trans_Rotate(tilt / 1000, 0, 0, 1);
	vx += Sin(tilt, thrust, 1000);
	vy += 18 - Cos(tilt, thrust, 1000);
	if (ocean) Atmosphere();
	vx = BoundBy(vx, -5000, 5000);
	vy = BoundBy(vy, -5000, 5000);
	px = (px + vx + LandscapeWidth() * 1000) % (LandscapeWidth() * 1000);
	py = Max(50000, py + vy);
	if (py == 50000) vy = Max(0, vy);
	SetPosition(px / 1000, py / 1000);
	if (!(FrameCounter() % 8))
	{
		var target = WorldDeltaX(GetX(), pad_x);
		if (ocean && Abs(target) > LandscapeWidth() / 4) target = WorldDeltaX(GetX(), 3 * pad_x);
		if (!(FrameCounter() % 32) && pad_y - GetY() < 78 && vy > 0 && !SafeSpeed())
			Sound("UI::Tick", {volume = 55, pitch = 32, player = pilot->GetOwner()});
		var color = "ffb25a";
		if (SafeSpeed()) color = "8df5b3";
		Message("Pad %d px|<c %s>Tilt %d   Drift %d   Fall %d</c>", target, color, tilt / 1000, vx / 100, vy / 100);
	}

	for (var x in [-stance, 0, stance])
	{
		var foot = Cos(tilt, 31, 1000) + Sin(tilt, x, 1000);
		x = Cos(tilt, x, 1000) - Sin(tilt, 31, 1000);
		if (GBackLiquid(x, foot)) return Retry("Open water");
		if (!GBackSolid(x, foot)) continue;
		if (!SafeSpeed()) return Retry("Too fast or tilted");
		for (var leg in [-stance, stance])
		{
			if (!GBackSolid(leg, 36) || GBackSolid(leg, 24)) return Retry("Uneven surface");
			if (ocean && GetMaterial(leg, 36) != Material("Ice")) return Retry("Find the ice cap");
		}
		return TouchDown();
	}
}

private func SafeSpeed()
{
	return Abs(tilt) <= 11000 && Abs(vx) <= 850 && Abs(vy) <= 1050;
}

private func Retry(string reason)
{
	StopFlightSound(false);
	if (reason == "Open water") Sound("Liquids::Splash*");
	else Sound("Hits::Materials::Metal::DullMetalHit*");
	for (var crew in FindObjects(Find_Container(this), Find_OCF(OCF_CrewMember)))
		CustomMessage(Format("%s. Retry! Keep tilt within 11 degrees, drift below 9 and fall below 11.", reason), nil, crew->GetOwner());
	Approach();
}

private func TouchDown()
{
	RemoveTimer(this.Flight);
	SetLightRange(34, 16);
	StopFlightSound(true);
	landed = true;
	MissionCamera->TouchDown(this);
	hold_left = hold_right = hold_up = false;
	tilt = spin = 0;
	this.MeshTransformation = nil;
	var y = 20;
	while (y < 36 && !GBackSolid(0, y)) ++y;
	SetPosition(GetX(), GetY() + y - 31);
	Message("");
	Sound("Structures::DoorOpen*");
	for (var crew in FindObjects(Find_Container(this), Find_OCF(OCF_CrewMember)))
	{
		CustomMessage("", nil, crew->GetOwner());
		crew->Exit(0, 18);
		GetPlayer(crew->GetOwner())->ResetCursorView(true);
	}
	pilot = nil;
	if (ocean) GameCall("OnIce");
}

public func IsInteractable(object crew)
{
	return landed && crew && !crew->Contained();
}

public func GetInteractionMetaInfo(object crew)
{
	if (ocean)
	{
		if (GameCall("CanDepart", crew, this)) return {Description = "Return home with specimen", IconID = Icon_Exit};
		return {Description = "Enter lander", IconID = Icon_Exit};
	}
	return {Description = "Board and lift off", IconID = Boompack};
}

public func Interact(object crew)
{
	if (!IsInteractable(crew) || !Board(crew)) return false;
	Sound("Structures::DoorClose*");
	if (ocean && !GameCall("CanDepart", crew, this))
	{
		Message("Down to exit. Bring a Mysterious Fish to launch.");
		return true;
	}
	SetLightRange(245, 65);
	landed = false;
	if (ocean)
	{
		for (var other in FindObjects(Find_OCF(OCF_CrewMember), Find_NoContainer())) Board(other);
		outbound = 1;
		GameCall("Departing");
	}
	else
	{
		px = GetX() * 1000;
		py = GetY() * 1000;
		vx = 0; vy = -850;
		MissionCamera->Flight(this);
	}
	AddTimer(this.Flight, 1);
	return true;
}
