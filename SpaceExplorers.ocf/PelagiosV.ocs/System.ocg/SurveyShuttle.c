#appendto MiningShip

local Name = "Survey shuttle";
local flight_lights;
local landed, sea_y, speed, destination, descent, depart;

public func BeginApproach(int sea)
{
	sea_y = sea;
	speed = 3;
	SetGearStowed(true, true);
}

public func StartFlight()
{
	MissionCamera->Flight(this);
	AddTimer(this.Flight, 1);
}

public func Board(object crew)
{
	if (!crew->Enter(this)) return false;
	if (!pilot) SeatPilot(crew);
	GetPlayer(crew->GetOwner())->SetViewTarget(this, true);
	return true;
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
		Sound("UI::Error", {player = crew->GetOwner()});
		Message("Open water! Fly over the ice.");
		return true;
	}
	// Guide the last few metres onto the flat part of the chosen shelf.
	destination = pole;
	descent = 1;
	SetGearStowed(false);
	return true;
}

private func Exhaust(int x, int y, int dx, int dy, int power)
{
	var side = x;
	if (!dy) side = y; // Rear boosters are stacked vertically.
	if (flight_lights) flight_lights->Flare(side, x, y, power);
	return _inherited(x, y, dx, dy, power, ...);
}

private func Flight()
{
	// Scripted motion controls both axes, including the climb back to orbit.
	SetSpeed(0, 0);
	MoveShuttle();
	if (!landed) PelagoMist->TrackFlight(this, !!depart);
}

private func MoveShuttle()
{
	if (flight_lights) flight_lights->ClearFlares();
	if (depart)
	{
		++depart;
		if (depart == 48) SetGearStowed(true);
		if (depart > 30)
		{
			var dx = BoundBy((depart - 75) / 4, 0, 15);
			SetPosition(NormalizeX(GetX() + dx), GetY() - Min(5, (depart - 24) / 10));
			EngineSound(100, -27);
			LandingJets(Max(0, 100 - dx * 10), depart);
			FireBoosters(Min(dx * 10, 100), dx);
		}
		if (depart == 155)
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
	if (descent)
	{
		var delta = WorldDeltaX(GetX(), destination);
		var floor = sea_y - 64;
		while (!GBackSolid(destination, floor) && floor < sea_y) ++floor;
		var remaining = floor - 36 - GetY();
		SetPosition(GetX() + BoundBy(delta, -3, 3), GetY() + BoundBy(remaining, 0, 2));
		EngineSound(64, -27);
		LandingJets(64, remaining);
		if (remaining <= 0 && !delta)
		{
			StopFlightSound(true);
			landed = true;
			MissionCamera->TouchDown(this);
			if (flight_lights) flight_lights->ClearFlares();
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
	// Enter from clear air and settle into the middle of the cloud deck.
	var cruise = sea_y - 152 + Sin(FrameCounter() * 3, 3);
	SetPosition(NormalizeX(GetX() + speed), Min(GetY() + 2, cruise));
	if (speed)
	{
		var pitch = -27;
		if (speed < 0) pitch = -15;
		EngineSound(80, pitch);
		if (speed > 0) FireBoosters(80, speed);
		else LandingJets(25, 100);
	}
	else
	{
		EngineSound(25, -27);
		LandingJets(25, 100);
	}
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
	return landed && !depart && crew && GameCall("CanDepart", crew, this);
}

public func GetInteractionMetaInfo(object crew)
{
	return {Description = "Return home with specimen", IconID = Veilfin};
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
