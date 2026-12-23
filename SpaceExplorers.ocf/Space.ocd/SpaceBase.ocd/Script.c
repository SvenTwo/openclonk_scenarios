#include Library_Structure

local Name = "Surface base";
local Description = "Pressurized habitat and expedition stores.";
local Plane = 190;

public func IsContainer() { return true; }

// Sample the actual pixel surface, including outcrops. Heights increase upward
// but landscape Y increases downward, so the upper fifth comes first.
public func Site(int x)
{
	var surface = [];
	for (var dx = -60; dx < 60; ++dx)
	{
		var y = LandscapeHeight() - 300;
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
	var offset = -8;
	if (crew->GetOwner() != GetPlayerByIndex(0)) offset = 8;
	crew->SetPosition(GetX() + offset, GetY() + 9);
	crew->SetXDir(0);
	crew->SetYDir(0);
	GetPlayer(crew->GetOwner())->ResetCursorView(true);
	var range = 460;
	if (FindObject(Find_ID(MiningShip))) range = 610; // Include the parked recovery shuttle.
	SetPlayerZoomByViewRange(crew->GetOwner(), range, 0, PLRZOOM_Direct | PLRZOOM_Set);
}
