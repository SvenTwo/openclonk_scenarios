local Name = "Cloud bank";
local drift, altitude, phase, density, tint, upper_layer;

// All heights here are landscape pixels above the ocean, independent of the ice caps.
local CloudBase = 90, LayerBoundary = 240;
local ClearAirBlend = 30;

public func SeaY() { return LandscapeHeight() - 66 * 4; }
public func UpperDepth() { return 2 * (LayerBoundary - CloudBase); }
public func CloudTop() { return LayerBoundary + UpperDepth(); }
public func EntryY() { return SeaY() - CloudTop() - 31; }

public func WindAt(int y)
{
	var wind = BoundBy(GetWind(0, 0, true), -32, 32);
	var height = SeaY() - y;
	if (height > CloudTop()) return 0;
	if (height > LayerBoundary) return wind / 2;
	return wind;
}

// Height above sea level, spacing, speed in hundredths of a pixel per frame,
// width, height, blue tint, opacity and drawing plane.
public func Cover(int sea)
{
	var bands = [
		[174, 152,  31, 465, 184, 0x335b95, 206,  30],
		[203, 199,  54, 398,  93, 0x93daf5, 138, 640],
		[163, 128,  86, 385, 117, 0x548ac9, 192, 650],
		[138, 156, 125, 330,  96, 0x4561a0, 179, 660],
		[117, 187, 164, 312,  54, 0x8acfee, 133, 670]
	];
	for (var upper in [false, true])
		for (var band in bands)
			MakeBand(sea, band, upper);
}

private func MakeBand(int sea, array band, bool upper)
{
	var height = band[0], stretch = 1;
	if (upper)
	{
		stretch = 2;
		height = LayerBoundary + stretch * (height - CloudBase);
	}
	// Even spacing across the last-to-first gap, then break up the silhouettes.
	var count = LandscapeWidth() / band[1];
	for (var i = 0; i < count; ++i)
	{
		var x = i * LandscapeWidth() / count + RandomX(-26, 26);
		var y = sea - height + stretch * RandomX(-9, 9);
		CreateObject(PelagoMist, x, y)->Configure(band, upper, stretch);
	}
}

private func Configure(array band, bool upper, int stretch)
{
	this.Plane = band[7];
	upper_layer = upper;
	drift = band[2] * 2;
	if (upper) drift = band[2];
	altitude = GetY();
	phase = Random(360);
	tint = band[5];
	density = band[6] + RandomX(-28, 28);
	var sx = band[3] * RandomX(850, 1190) / 362;
	var sy = stretch * band[4] * RandomX(810, 1160) / 120;
	if (Random(2)) sx = -sx;
	if (Random(2)) sy = -sy;
	SetObjDrawTransform(sx, RandomX(-240, 240), 0, RandomX(-35, 35), sy, 0);
	Drift();
	AddTimer(this.Drift, 1);
}

private func Drift()
{
	var angle = (FrameCounter() / 4 + phase) % 360;
	SetPosition(GetX(200) + drift, altitude * 200 + Sin(angle, 840), false, 200);
	// Keep clearings aligned within each deck. The upper deck moves at half speed.
	var travel = (FrameCounter() % 180) * 2;
	if (upper_layer) travel = FrameCounter() % 360;
	var gap = 5 * GetX() * 360 / LandscapeWidth() + travel + 180;
	var opacity = (density + Sin(angle * 2, 18)) * BoundBy(76 - Cos(gap, 102), 6, 100) / 100;
	if (upper_layer) opacity /= 2;
	SetClrModulation(tint | (opacity << 24));
}

// Ease between two altitudes, with zero zoom speed at both ends.
private func TransitionRange(int height, int bottom, int top, int below, int above)
{
	var angle = BoundBy(height - bottom, 0, top - bottom) * 180;
	return (below + above) / 2 - Cos(angle, (above - below) / 2, top - bottom);
}

public func TrackFlight(object craft, bool departing)
{
	var above_sea = SeaY() - craft->GetY();
	craft->CloudSound(above_sea >= CloudBase && above_sea <= CloudTop());
	if (departing)
	{
		if (!craft.orbit_start && above_sea >= CloudBase + 5) craft.orbit_start = FrameCounter();
		if (craft.orbit_start)
			MissionCamera->Orbit(craft, FrameCounter() - craft.orbit_start, 100);
		else
			MissionCamera->Flight(craft);
		return;
	}
	var range = MissionCamera.CloudRange;
	if (above_sea > CloudTop())
		range = TransitionRange(above_sea, CloudTop(), CloudTop() + ClearAirBlend, MissionCamera.UpperCloudRange, MissionCamera.ClearRange);
	else if (above_sea > LayerBoundary)
		range = TransitionRange(above_sea, LayerBoundary, CloudTop(), MissionCamera.CloudRange, MissionCamera.UpperCloudRange);
	else if (above_sea < CloudBase)
		range = TransitionRange(above_sea, CloudBase - ClearAirBlend, CloudBase, MissionCamera.ClearRange, MissionCamera.CloudRange);
	MissionCamera->Flight(craft, range);
}
