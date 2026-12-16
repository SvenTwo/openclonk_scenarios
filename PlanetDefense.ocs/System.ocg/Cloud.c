#appendto Cloud

// Keep snow falling even between the usual rain cycles. Clouds move through
// the X seam using the engine's wrapping, independent of local gusts.
protected func FxProcessCloudTimer(object target, proplist fx, int time)
{
	SetXDir(120, 1000);
	SetYDir(0);
	ShadeCloud();
	var flakes = Particles_Snow(RGB(235, 246, 255));
	flakes.Size = PV_Random(1, 3);
	CreateParticle("RaindropSnow", PV_Random(-55, 55), 7, PV_Random(-2, 3), 9, 280, flakes, 5);
	if (time % 25 == 0) CastPXS("Snow", 1, 0, RandomX(-55, 55), 7);
}
