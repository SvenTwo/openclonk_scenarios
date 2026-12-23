local Name = "Glass coral";
local lights;
local cycle = 2160; // One minute at 36 frames per second.

public func Grow(int variant)
{
	SetAction("Branch");
	SetPhase(variant);
	SetClrModulation(RGBa(146, 222, 255, 124));
	var facing = Random(2) * 2 - 1;
	SetObjDrawTransform(facing * 1000, 0, 0, 0, 1000, 0);

	// Tip centers in each 32 by 64 frame, relative to the plant center.
	var tips = [
		[[-12,-16], [-6,-22], [2,-28], [7,-22], [13,-14]],
		[[-11,-17], [-5,-26], [8,-26], [6,-13], [11,-8]],
		[[-13,-20], [-4,-28], [5,-24], [7,-15], [12,-8]]
	];
	var colors = [[45,235,255], [255,93,183], [160,103,255], [63,255,139], [255,173,52]];
	lights = [];
	for (var tip in tips[variant])
	{
		var color = colors[Random(GetLength(colors))];
		var start = Random(360);
		PushBack(lights, [facing * tip[0], tip[1], color, start]);
	}
	Bloom();
	AddTimer(this.Bloom, cycle);
}

// Let the particle system animate a full minute without per-frame script calls.
private func Bloom()
{
	for (var light in lights)
	{
		var x = light[0], y = light[1], color = light[2], start = light[3];
		var angle = PV_Linear(start, start + 360);
		var glow = {R = color[0], G = color[1], B = color[2], BlitMode = GFX_BLIT_Additive,
		            Size = PV_Sin(angle, 5, 9), Alpha = PV_Sin(angle, 92, 110)};
		CreateParticle("Magic", x, y, 0, 0, cycle, glow);
		CreateParticle("Magic", x, y, 0, 0, cycle, {Prototype = glow, Size = 4, Alpha = PV_Sin(angle, 95, 155)});
	}
}

local ActMap = {
	Branch = {Prototype = Action, Name = "Branch", Procedure = DFA_NONE, Length = 3, Delay = 0, Wdt = 32, Hgt = 64}
};
