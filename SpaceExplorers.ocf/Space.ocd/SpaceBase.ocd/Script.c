#include Library_Structure

local Name = "Surface base";
local Description = "Pressurized habitat and expedition stores.";
local Plane = 190;

public func IsContainer() { return true; }

// Sample the actual pixel surface, including outcrops. Heights increase upward
// but landscape Y increases downward, so the upper fifth comes first.
public func Site(int x, int scan_height)
{
	if (!scan_height) scan_height = 300;
	var surface = [];
	for (var dx = -60; dx < 60; ++dx)
	{
		var y = LandscapeHeight() - scan_height;
		while (y < LandscapeHeight() && !GBackSolid(x + dx, y)) ++y;
		PushBack(surface, y);
	}
	var left = surface[0], right = surface[119];
	SortArray(surface);
	var level = surface[24];
	return {x = x, level = level, high = surface[0], low = surface[119],
	        access = Min(Abs(left - level), Abs(right - level))};
}

public func Deploy(proplist site)
{
	var x = site.x, y = site.level;
	if (site.high < y) ClearFreeRect(x - 60, site.high, 120, y - site.high);
	// Bury the last row. Only the thin deck is solid, so tunnels stay open.
	for (var top = y + 5; top < site.low + 6; top += 32)
		CreateObject(SpaceFoundation, x, top)->MakeTruss();
	CreateObject(SpaceFoundation, x, y)->MakeDeck();
	var base = CreateObject(SpaceBase, x, y - 22);
	base->SetLightRange(130, 45);
	return base;
}

public func Board(object crew)
{
	Sound("Library_FlightAudio::Generator", {loop_count = 1, volume = 16, custom_falloff_distance = 145});
	var offset = -8;
	if (crew->GetOwner() != GetPlayerByIndex(0)) offset = 8;
	crew->SetPosition(GetX() + offset, GetY() + 9);
	crew->SetXDir(0);
	crew->SetYDir(0);
	MissionCamera->Surface(crew->GetOwner());
	GetPlayer(crew->GetOwner())->ResetCursorView(true);
}
