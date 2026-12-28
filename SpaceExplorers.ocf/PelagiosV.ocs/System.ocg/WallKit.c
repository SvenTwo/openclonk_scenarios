#appendto WallKit

// One panel spans the two lips of a trench.
local BridgeLength = 56;

local BridgeMaterial = "Ice-ice";
local Name = "Ice wall kit";
local Description = "Builds a wide ice panel. Aim straight up inside a trench to seal it.";

private func CreateBridge(object clonk, int x, int y)
{
	if (!_inherited(clonk, x, y, ...)) return false;
	clonk->Sound("Hits::IceHit*", {volume = 55});
	return true;
}
