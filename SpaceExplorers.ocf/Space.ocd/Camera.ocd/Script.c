// Ranges are landscape pixels. Lock both limits during flight and cinematics.
local ClearRange = 800;
local UpperCloudRange = 700;
local CloudRange = 400;

public func Lock(int player, int width, int height)
{
	SetPlayerZoomByViewRange(player, width, height, PLRZOOM_Set | PLRZOOM_Direct | PLRZOOM_LimitMin | PLRZOOM_LimitMax);
}

public func Surface(int player)
{
	SetPlayerZoomByViewRange(player, 0, 0, PLRZOOM_LimitMin);
	SetPlayerZoomByViewRange(player, 1000, 0, PLRZOOM_LimitMax);
	SetPlayerZoomByViewRange(player, ClearRange, 0, PLRZOOM_Set | PLRZOOM_Direct);
}

// At orbit fit the globe on the shorter screen axis, including split screens.
// Fade out the height constraint as we approach the horizontal flight range.
public func Orbit(object craft, int step, int duration)
{
	var wide = LandscapeWidth() * 2 / 5;
	var blend = 500 - Cos(180 * BoundBy(step, 0, duration), 500, duration);
	Lock(NO_OWNER, ClearRange + (wide - ClearRange) * blend / 1000, wide * blend / 1000);
	// A direct zoom moves the viewport corner. Recenter before the next draw.
	for (var i = 0; i < GetPlayerCount(); ++i)
		GetPlayer(GetPlayerByIndex(i))->SetViewTarget(craft, true);
}

public func Flight(object craft, int range)
{
	if (!range) range = ClearRange;
	// Keep the ship centered even at cruise speed in the narrow cloud view.
	for (var i = 0; i < GetPlayerCount(); ++i)
	{
		var player = GetPlayer(GetPlayerByIndex(i));
		var crew = player->GetCrew(0);
		if (!crew || crew->Contained() != craft) continue;
		if (craft.camera_range != range) Lock(crew->GetOwner(), range, 0);
		player->SetViewTarget(craft, true);
	}
	craft.camera_range = range;
}

public func TouchDown(object craft)
{
	craft.camera_range = nil;
	for (var crew in FindObjects(Find_Container(craft), Find_OCF(OCF_CrewMember)))
		Surface(crew->GetOwner());
}
