#appendto LunarLander

local flight_lights;

// Allow for the additional drift before reaching the original cloud deck.
private func ApproachLead() { return 280; }
private func ApproachY() { return PelagoMist->EntryY(); }
private func FlightWind() { return PelagoMist->WindAt(GetY()); }

private func Flight()
{
	if (flight_lights) flight_lights->ClearFlares();
	_inherited(...);
	if (!landed) PelagoMist->TrackFlight(this, !!outbound);
}

private func Jet(int side)
{
	var a = tilt / 1000;
	if (flight_lights)
		flight_lights->Flare(side, Cos(a, side * 8) - Sin(a, nozzle), Cos(a, nozzle) + Sin(a, side * 8), 100);
	return _inherited(side, ...);
}

private func TouchDown()
{
	if (flight_lights) flight_lights->ClearFlares();
	return _inherited(...);
}
