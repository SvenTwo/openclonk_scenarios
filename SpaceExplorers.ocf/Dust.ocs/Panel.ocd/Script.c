local Name = "Hull panel";
local Description = "A heat shield from the wreck. Three panels will cover the return rocket.";
local Collectible = true;
local Plane = 470;
func Construction()
{
	SetShape(-7, -7, 15, 14);
	SetObjDrawTransform(156, 0, 0, 0, 146, 0);
}
