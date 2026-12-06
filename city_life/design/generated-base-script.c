func Initialize()
{
    if (LandscapeWidth() != 12000 || LandscapeHeight() != 2400)
        FatalError("OCWORLD landscape dimensions mismatch");
    if (ObjectCount(Find_ID(Time)) < 1) FatalError("OCWORLD missing Time");
    if (GetMaterial(11118, 490) != Material("Tunnel")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(11870, 1054) != Material("Earth")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(7994, 1314) != Material("Rock")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(8238, 1642) != Material("Ore")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(11590, 1474) != Material("Gold")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(146, 1934) != Material("Sand")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(4306, 1742) != Material("Coal")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(3566, 2002) != Material("Granite")) FatalError("OCWORLD terrain material mismatch");

    Log("OCWORLD_TERRAIN_VERIFIED");
    Log("OCWORLD_WORLD_READY: 12000x2400");
    ScheduleCall(nil, Scenario.CheckWorldSurvival, 45, 1);
    return true;
}

func InitializePlayer(int plr)
{
    var crew = GetCrew(plr, 0);
    if (!crew) FatalError("OCWORLD requires a player crew");
    if (GBackSolid(1850, 1050)) FatalError("OCWORLD spawn is inside solid terrain");
    crew->SetPosition(1850, 1050);
    crew->CreateContents(Shovel);
    SetFoW(false, plr);
    SetPlayerZoomByViewRange(plr, 600, nil, PLRZOOM_Direct);
    Log("OCWORLD_PLAYER_READY: %d", plr);
    return true;
}

func CheckWorldSurvival()
{
    Log("OCWORLD_SURVIVORS: Time initial=1 actual=%d", ObjectCount(Find_ID(Time)));
    for (var record in g_ocworld_instances)
        if (record[2] && !record[1]) FatalError(Format("OCWORLD object did not survive: %s", record[0]));
    Log("OCWORLD_SURVIVAL_VERIFIED");
    return true;
}
