// Render through the mist, separately from the hull and engine trails.
local Name = "Navigation lights";
local Plane = 750;
local ship;
// White with zero alpha is the engine sentinel for an unmodulated overlay.
local off = 0x00010101;

public func Follow(object craft)
{
	ship = craft;
	ship.flight_lights = this;
	for (var i = 1; i <= 10; ++i)
	{
		SetGraphics(nil, GlassCoralGlow, i, GFXOV_MODE_Base, nil, GFX_BLIT_Additive);
		SetClrModulation(off, i);
	}
	Track();
	AddTimer(this.Track, 1);
}

private func Spot(int layer, int x, int y, int size, int color)
{
	var factor = size * 1000 / 32;
	SetObjDrawTransform(factor, 0, x * 1000, 0, factor, y * 1000, layer);
	SetClrModulation(color, layer);
}

private func Lamp(int i, int x, int y, int angle, int color)
{
	var rx = Cos(angle, x) - Sin(angle, y);
	var ry = Sin(angle, x) + Cos(angle, y);
	Spot(i, rx, ry, 25, 0x99000000 | color);
	Spot(i + 1, rx, ry, 6, 0xff000000 | color);
}

private func Track()
{
	if (!ship) return RemoveObject();
	SetPosition(ship->GetX(), ship->GetY());
	if (ship->GetID() == LunarLander)
	{
		var angle = ship.tilt / 1000;
		Lamp(1, -ship.stance, 26, angle, 0xff5340);
		Lamp(3, ship.stance, 26, angle, 0x55ffce);
		Lamp(5, 0, -23, angle, 0xfff6c2);
	}
	else
	{
		Lamp(1, -44, -13, 0, 0xff5340);
		Lamp(3, 48, 10, 0, 0x55ffce);
		Lamp(5, 7, -22, 0, 0xfff6c2);
	}
}

public func Flare(int side, int x, int y, int power)
{
	var layer = 7;
	if (side > 0) layer = 9;
	Spot(layer, x, y, 78, RGBa(255, 126, 36, power * 5 / 4));
	Spot(layer + 1, x, y, 21, RGBa(255, 208, 90, power * 2));
}

public func ClearFlares()
{
	for (var i = 7; i <= 10; ++i) SetClrModulation(off, i);
}
