#include ToolsWorkshop

local Name = "Orbital workshop";
local Description = "Makes tools, dynamite and powder kegs.";
local door, rotation;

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
	SetGraphics("Cog", VenosWorkshop, 11, GFXOV_MODE_Base);
	SetGraphics("Shutter", VenosWorkshop, 12, GFXOV_MODE_Base);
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
	var c = Cos(rotation, 340), sn = Sin(rotation, 340);
	SetObjDrawTransform(c, -sn, 21500 * GetCalcDir(), sn, c, 8200, 11);
	SetObjDrawTransform(355, 0, 0, 0, 470 - door * 43, 12900 - door * 1075, 12);
}

protected func FxWorkingTimer()
{
	if (hold_production) return FX_OK;
	rotation = (rotation + 4) % 360;
	door = Min(10, door + 1);
	MoveParts();
	if (!Random(3)) Smoke(-25 * GetCalcDir(), -24, 6);
	return FX_OK;
}

public func OnProductionFinish(id product)
{
	_inherited(product, ...);
	AddTimer(this.CloseDoor, 1);
}

private func CloseDoor()
{
	if (GetEffect("Working", this) || !door) return RemoveTimer(this.CloseDoor);
	--door;
	MoveParts();
}
