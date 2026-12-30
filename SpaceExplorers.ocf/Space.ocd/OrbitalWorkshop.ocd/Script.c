#include ToolsWorkshop

local Name = "Orbital workshop";
local Description = "Makes tools, dynamite and powder kegs.";
local rotation;

public func IsProduct(id product)
{
	return product == PowderKeg || product == Dynamite || _inherited(product, ...);
}

func Definition(proplist def)
{
	_inherited(def, ...);
	def.PictureTransformation = nil;
}

public func Initialize()
{
	_inherited(...);
	for (var layer = 11; layer <= 14; ++layer)
		SetGraphics("Belt", VenosWorkshop, layer, GFXOV_MODE_Base);
	for (var layer = 15; layer <= 17; ++layer)
		SetGraphics("Cog", VenosWorkshop, layer, GFXOV_MODE_Base);
	MoveParts();
}

public func SetDir(int dir)
{
	var result = _inherited(dir, ...);
	MoveParts();
	return result;
}

private func MoveParts()
{
	// Two parallel belt runs with a travelling brass splice on each.
	for (var side in [-1, 1])
	{
		var y = 9700 + side * 6200;
		SetObjDrawTransform(800, 0, 0, 0, 52, y, 11 + (side + 1) / 2);
		SetClrModulation(RGB(255, 170, 70), 13 + (side + 1) / 2);
		SetObjDrawTransform(70, 0, side * (16000 - rotation * 32000 / 360), 0, 52, y, 13 + (side + 1) / 2);
	}
	var c = Cos(rotation, 320), sn = Sin(rotation, 320);
	for (var side in [-1, 1])
		SetObjDrawTransform(c, -sn, side * 16000, sn, c, 9700, 15 + (side + 1) / 2);
	SetObjDrawTransform(c, sn, 0, -sn, c, 9700, 17);
}

protected func FxWorkingTimer()
{
	if (hold_production) return FX_OK;
	rotation = (rotation + 4) % 360;
	MoveParts();
	if (!Random(3)) Smoke(-32 * GetCalcDir(), -25, 6);
	return FX_OK;
}
