local Name = "Rescue radio";
local Description = "Call the fleet from open sky.";
public func ControlUse(object crew, int x, int y)
{
	Sound("Structures::SwitchFlip");
	GameCall("Transmit", crew);
	return true;
}
local Collectible = true;
