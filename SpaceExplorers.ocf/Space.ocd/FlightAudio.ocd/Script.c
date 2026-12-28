// One engine loop per vehicle. Sound updates the existing instance when power changes.
local engine_power, engine_pitch, in_cloud, next_ignition;

private func EngineSound(int power, int pitch)
{
	power = BoundBy(power, 0, 100);
	if (power == engine_power && (!power || pitch == engine_pitch)) return;
	if (!power)
	{
		Sound("Library_FlightAudio::Thrust", {loop_count = -1});
		Sound("Library_FlightAudio::Cutoff", {volume = 28, pitch = engine_pitch});
	}
	else
	{
		// Rapid steering corrections should not stack ignition transients.
		if (!engine_power && FrameCounter() >= next_ignition)
		{
			Sound("Library_FlightAudio::Ignite", {volume = 12 + power / 4, pitch = pitch});
			next_ignition = FrameCounter() + 22;
		}
		Sound("Library_FlightAudio::Thrust", {loop_count = 1, volume = 13 + power / 2, pitch = pitch + power / 4});
	}
	engine_power = power;
	engine_pitch = pitch;
}

public func CloudSound(bool active)
{
	if (in_cloud == active) return;
	in_cloud = active;
	if (active) Sound("Environment::WindLoop", {loop_count = 1, volume = 32});
	else Sound("Environment::WindLoop", {loop_count = -1});
}

private func StopFlightSound(bool touchdown)
{
	EngineSound(0);
	CloudSound(false);
	if (touchdown) Sound("Hits::Materials::Metal::DullMetalHit*", {volume = 75, pitch = -24});
}
