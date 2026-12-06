func Initialize()
{
	if (LandscapeWidth() != 480 || LandscapeHeight() != 320)
		FatalError("Starter landscape must be 480x320 pixels");
	if (!FindObject(Find_ID(Chest))) FatalError("Starter chest was not initialized");
	Log("SCENARIO_WORLD_READY");
	return true;
}

func InitializePlayer(int plr)
{
	var crew = GetCrew(plr, 0);
	if (!crew) FatalError("Starter scenario requires a Clonk crew member");
	crew->SetPosition(80, 140);
	crew->CreateContents(Shovel);
	SetFoW(false, plr);
	SetPlayerZoomByViewRange(plr, 400, nil, PLRZOOM_Direct);
	Log("SCENARIO_PLAYER_READY: %d", plr);
	return true;
}
