local Name = "Glass coral";
local lights, scale, facing, phase, amplitude;
local root = 30; // Height of the root below the sprite center.

public func Grow(int variant)
{
	SetAction("Branch");
	SetPhase(variant);
	SetClrModulation(RGBa(146, 222, 255, 124));
	facing = Random(2) * 2 - 1;
	scale = RandomX(875, 1125);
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
	Sway();
	AddTimer(this.Sway, 1);
}

private func Sway()
{
	var time = FrameCounter();
	var shear = Sin(phase - (time % 432) * 3600 / 432, amplitude, 10);
	// Translate back to the root after scaling and shearing around it.
	SetObjDrawTransform(facing * scale, shear, -root * shear, 0, scale, root * (1000 - scale));
	var pulse = (time % 2160) * 3600 / 2160;
	for (var tip in lights)
	{
		var x = (tip.x * scale + tip.y * shear) / 16;
		var y = root * 1000 + tip.y * scale / 16;
		var strength = Sin(tip.start + pulse, 100, 10);
		var halo = scale * (900 + 5 * strength) / 3200;
		var core = scale / 8;
		var rgb = tip.color;
		SetObjDrawTransform(halo, 0, x, 0, halo, y, tip.layer);
		SetObjDrawTransform(core, 0, x, 0, core, y, tip.layer + 1);
		SetClrModulation(RGBa(rgb[0], rgb[1], rgb[2], 110 + strength), tip.layer);
		SetClrModulation(RGBa(rgb[0], rgb[1], rgb[2], 155 + strength), tip.layer + 1);
	}
}

local ActMap = {
	Branch = {Prototype = Action, Name = "Branch", Procedure = DFA_NONE, Length = 3, Delay = 0, Wdt = 32, Hgt = 64}
};
