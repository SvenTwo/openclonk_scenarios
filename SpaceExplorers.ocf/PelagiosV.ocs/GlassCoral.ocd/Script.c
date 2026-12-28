local Name = "Glass coral";
local lights, scale, facing, phase, amplitude;
local height = 1000, offset, waterline;
local root = 30; // Height of the root below the sprite center.

public func Grow(int variant)
{
	SetAction("Branch");
	SetPhase(variant);
	SetClrModulation(RGBa(146, 222, 255, 124));
	facing = Random(2) * 2 - 1;
	scale = RandomX(875, 1125);
	// Fixed centerline at 80% of the full 60 px stem. Shrinking must not move the probe.
	waterline = root - 48 * scale / 1000;
	amplitude = RandomX(65, 95) * scale / 1000;
	// Three complete waves around the equator, in tenths of a degree.
	phase = 10800 * GetX() / LandscapeWidth() + RandomX(-80, 80);

	// Pearl centers on the original 16x sprite sheet, relative to each frame.
	var tips = [
		[[64,252], [156,157], [286,72], [375,162], [460,288]],
		[[75,246], [172,89], [386,103], [353,308], [434,392]],
		[[51,197], [198,71], [333,135], [364,278], [446,382]]
	];
	var colors = [[45,235,255], [255,93,183], [160,103,255], [63,255,139], [255,173,52]];
	lights = [];
	for (var tip in tips[variant])
	{
		var layer = 1 + 2 * GetLength(lights);
		// Two additive layers use the standard Magic particle sprite. Unlike
		// free particles, overlays can track subpixel positions on every frame.
		SetGraphics(nil, GlassCoralGlow, layer, GFXOV_MODE_Base, nil, GFX_BLIT_Additive);
		SetGraphics(nil, GlassCoralGlow, layer + 1, GFXOV_MODE_Base, nil, GFX_BLIT_Additive);
		PushBack(lights, {x = facing * (tip[0] - 256), y = tip[1] - 512 - 16 * root,
		                  color = colors[Random(GetLength(colors))], start = Random(3600), layer = layer});
	}
	offset = ObjectNumber() % 12;
	Sway(true);
	AddTimer(this.Sway, 1);
}

private func Darken(proplist tip)
{
	// Zero modulation would reset the overlay. Keep one invisible color bit.
	SetClrModulation(0x00000001, tip.layer);
	SetClrModulation(0x00000001, tip.layer + 1);
	tip.halo = 0;
}

public func EatSeed(proplist tip)
{
	if (!tip.halo || !GBackLiquid(tip.dx, tip.dy)) return false;
	Darken(tip);
	Sound("Liquids::Bubble*", {volume = 29, custom_falloff_distance = 140});
	tip.regrow = FrameCounter() + 36 * 60;
	return true;
}

private func Crumble()
{
	Sound("Hits::Materials::Glass::GlassBreak", {volume = 24, pitch = 25});
	var fragments = {
		Prototype = Particles_Material(RGB(146, 222, 255)),
		Alpha = PV_Linear(190, 0), Size = PV_Linear(3, 0),
		ForceY = PV_Gravity(14), OnCollision = nil
	};
	CreateParticle("Dust", PV_Random(-10, 10), root - 12, PV_Random(-10, 10), PV_Random(-13, -4), PV_Random(22, 50), fragments, 24);
	RemoveObject();
}

private func Sway(bool initial)
{
	var time = FrameCounter();
	// Stagger plants. Move every third frame and sample water and brightness every twelfth.
	var tick = (time + offset) % 12;
	if (!initial && tick % 3) return;
	var sample = initial || !tick;
	if (sample)
	{
		if (!GBackLiquid(0, waterline)) height -= 12;
		else if (height < 1000 && GBackLiquid(0, waterline - 5)) height = Min(1000, height + 24);
		if (height <= 240) return Crumble();
	}
	var vertical = scale * height / 1000;
	var shear = Sin(phase - (time % 432) * 3600 / 432, amplitude * height / 1000, 10);
	// Translate back to the root after scaling and shearing around it.
	SetObjDrawTransform(facing * scale, shear, -root * shear, 0, vertical, root * (1000 - vertical));
	var pulse = (time % 2160) * 3600 / 2160;
	for (var tip in lights)
	{
		var x = (tip.x * scale + tip.y * shear) / 16;
		var y = root * 1000 + tip.y * vertical / 16;
		tip.dx = x / 1000;
		tip.dy = y / 1000;
		if (sample)
		{
			if (time >= (tip.regrow ?? 0) && GBackLiquid(tip.dx, tip.dy))
			{
				var strength = Sin(tip.start + pulse, 100, 10);
				tip.halo = scale * (900 + 5 * strength) / 3200;
				var rgb = tip.color;
				SetClrModulation(RGBa(rgb[0], rgb[1], rgb[2], 110 + strength), tip.layer);
				SetClrModulation(RGBa(rgb[0], rgb[1], rgb[2], 155 + strength), tip.layer + 1);
			}
			else if (initial || tip.halo) Darken(tip);
		}
		if (!tip.halo) continue;
		SetObjDrawTransform(tip.halo, 0, x, 0, tip.halo, y, tip.layer);
		SetObjDrawTransform(scale / 8, 0, x, 0, scale / 8, y, tip.layer + 1);
	}
}

local ActMap = {
	Branch = {Prototype = Action, Name = "Branch", Procedure = DFA_NONE, Length = 3, Delay = 0, Wdt = 32, Hgt = 64}
};
