local Name = "Cloud bank";
local drift, altitude, phase, density, tint;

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
	for (var band in bands)
	{
		// Even spacing across the last-to-first gap, then break up the silhouettes.
		var count = LandscapeWidth() / band[1];
		for (var i = 0; i < count; ++i)
		{
			var x = i * LandscapeWidth() / count + RandomX(-26, 26);
			var y = sea - band[0] + RandomX(-9, 9);
			CreateObject(PelagoMist, x, y)->Configure(band);
		}
	}
}

private func Configure(array band)
{
	this.Plane = band[7];
	drift = band[2];
	altitude = GetY();
	phase = Random(360);
	tint = band[5];
	density = band[6] + RandomX(-28, 28);
	var sx = band[3] * RandomX(850, 1190) / 362;
	var sy = band[4] * RandomX(810, 1160) / 120;
	if (Random(2)) sx = -sx;
	if (Random(2)) sy = -sy;
	SetObjDrawTransform(sx, RandomX(-240, 240), 0, RandomX(-35, 35), sy, 0);
	Drift();
	AddTimer(this.Drift, 1);
}

private func Drift()
{
	var angle = (FrameCounter() / 4 + phase) % 360;
	SetPosition(GetX(100) + drift, altitude * 100 + Sin(angle, 420), false, 100);
	// Clearings travel through the different winds. Use the same longitude
	// and time for every layer so gaps occasionally line up all the way through.
	var gap = 5 * GetX() * 360 / LandscapeWidth() + (FrameCounter() % 180) * 2 + 180;
	var opacity = (density + Sin(angle * 2, 18)) * BoundBy(76 - Cos(gap, 102), 6, 100) / 100;
	SetClrModulation(tint | (opacity << 24));
}

// The foreground mist occupies roughly 90 to 240 pixels above the sea.
// Ease through its edges so crossing a boundary does not snap the camera.
public func TrackFlight(object craft, bool departing)
{
	var above_sea = LandscapeHeight() - 66 * 4 - craft->GetY();
	craft->CloudSound(above_sea >= 90 && above_sea <= 240);
	if (departing)
	{
		if (!craft.orbit_start && above_sea >= 95) craft.orbit_start = FrameCounter();
		if (craft.orbit_start)
			MissionCamera->Orbit(craft, FrameCounter() - craft.orbit_start, 72);
		else
			MissionCamera->Flight(craft);
		return;
	}
	var edge = BoundBy(Min(above_sea - 75, 255 - above_sea), 0, 30);
	var half_range = (MissionCamera.ClearRange - MissionCamera.CloudRange) / 2;
	MissionCamera->Flight(craft, MissionCamera.CloudRange + half_range + Cos(edge * 6, half_range));
}
