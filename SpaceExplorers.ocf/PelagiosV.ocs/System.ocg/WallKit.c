#appendto WallKit

local BridgeMaterial = "Ice-ice";
local Name = "Ice wall kit";
local Description = "Builds an ice panel. Overlap panels to seal a trench.";

private func CreateBridge(object clonk, int x, int y)
{
	if (!_inherited(clonk, x, y, ...)) return false;
	clonk->Sound("Hits::IceHit*", {volume = 55});
	return true;
}
