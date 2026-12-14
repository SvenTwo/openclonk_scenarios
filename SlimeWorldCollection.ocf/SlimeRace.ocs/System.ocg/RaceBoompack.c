#appendto Boompack

local race_speed;

func FxFlightTimer(object target, proplist effect, int time)
{
	if (!race_speed || race_speed == 9) return inherited(target, effect, time, ...);

	// Slow the entire flight, including fuel consumption and the thrust every
	// ninth tick. Otherwise the native motor quickly erases the speed difference.
	var tick = time * race_speed / 9;
	var gravity = GetGravity() * 10;
	SetYDir(GetYDir(1000) - gravity + gravity * race_speed * race_speed / 81, 1000);
	if (tick == (time - 1) * race_speed / 9) return FX_OK;

	// Let the original motor work in its own velocity units on ignition ticks.
	if (tick % 9) return inherited(target, effect, tick, ...);
	SetXDir(GetXDir(1000) * 9 / race_speed, 1000);
	SetYDir(GetYDir(1000) * 9 / race_speed, 1000);
	var result = inherited(target, effect, tick, ...);
	if (target)
	{
		target->SetXDir(target->GetXDir(1000) * race_speed / 9, 1000);
		target->SetYDir(target->GetYDir(1000) * race_speed / 9, 1000);
	}
	return result;
}
