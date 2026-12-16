#include Library_Goal

public func IsFulfilled() { return won; }

local won = false;
local Name = "$Name$";
local Description = "$Description$";

public func InitializeScriptPlayer(int plr)
{
	for (var user in GetPlayers(C4PT_User)) SetHostility(plr, user, true, true);
}
