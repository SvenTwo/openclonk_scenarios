#include Library_Plant
#include Library_Tree

local Name = "Ember willow";
local Touchable = 0;

// The dead wood neither grows nor spreads. Library_Tree randomizes yaw.
public func IsBurnedTree() { return true; }

public func ChopDown()
{
	Sound("Environment::Tree::Crack");
	for (var i = 0; i < 4; ++i)
	{
		var log = CreateObject(Wood, 0, 10 - i * 5);
		log->SetClrModulation(RGB(145, 100, 83));
		log->SetXDir(RandomX(-12, 12));
		log->SetRDir(RandomX(-8, 8));
	}
	RemoveObject();
}
