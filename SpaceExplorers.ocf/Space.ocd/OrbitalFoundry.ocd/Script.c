#include Foundry

local Name = "Orbital foundry";
local Description = "Smelts ore into metal and gold nuggets into bars. Requires fuel.";

public func Definition(proplist def)
{
	_inherited(def, ...);
	def.PictureTransformation = nil;
}

public func OnProductEjection(object product)
{
	_inherited(product, ...);
	if (product && !product->Contained())
		product->SetPosition(GetX() + 13 * GetCalcDir(), GetY() + 20);
}

// The orbital mesh has a central furnace and twin stacks. The standard
// foundry changes a second mesh material to pour metal, so animate the
// stream at this model's spout with particles instead.
public func FxSmeltingTimer(object target, proplist effect, int time)
{
	if (time == 1)
	{
		SetMeshMaterial("ExplorerFoundryHot", 0);
		SetLightColor(FIRE_LIGHT_COLOR);
		SetLightRange(45, 30);
	}
	var dir = GetCalcDir();
	CreateParticle("Fire", RandomX(-2, 2) - dir, 19, PV_Random(-1, 1), -4, 9, Particles_Fire(), 2);
	if (!(time % 3))
	{
		Smoke(10 * dir, -26, 5);
		Smoke(-10 * dir, -26, 4);
	}
	if (time == 30) Sound("Structures::Furnace::Loop", {loop_count = 1});
	if (time == 256) Sound("Liquids::Sizzle");
	if (Inside(time, 244, 290))
		CreateParticle("SphereSpark", 13 * dir, 21, dir * RandomX(3, 9), RandomX(-4, 2),
		               12, Particles_Material(RGB(255, 192, 46)), 3);
	return FX_OK;
}

public func FxSmeltingStop(object target, proplist effect, int reason, bool temporary)
{
	if (temporary) return;
	SetMeshMaterial("ExplorerFoundry", 0);
	SetLightRange(0, 0);
	Sound("Structures::Furnace::Loop", {loop_count = -1});
	Sound("Structures::Furnace::Stop");
}
