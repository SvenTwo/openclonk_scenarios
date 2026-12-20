static const RACE_SURFACE_Y = 132;
static const RACE_GAP = 144;
static const RACE_ARENA_HALF = 144;
static race_started;

func Initialize()
{
	GetRelaunchRule()->SetDefaultRelaunchCount(nil)->SetRespawnDelay(2);
	AddEffect("RaceArena", nil, 1, 1);
}

func RaceSideX(int left_x, int team)
{
	if (team == 2) return LandscapeWidth() - 1 - left_x;
	return left_x;
}

func InitializePlayer(int plr)
{
	SetFoW(false, plr);
	ScheduleCall(nil, Scenario.ShowRaceBriefing, 80, 1, plr);
}

func ShowRaceBriefing(int plr)
{
	if (!GetPlayerName(plr)) return;
	SetPlayerZoomByViewRange(plr, 560, 360, PLRZOOM_Direct);
	CustomMessage("Dig around the rock shelves to find buried loam. Climb or dig back up, then bridge to the arena.", nil, plr);
}

func RelaunchPosition(int plr, int team)
{
	return [RaceSideX(83, team), RACE_SURFACE_Y];
}

func OnClonkLeftRelaunch(object clonk, int plr)
{
	clonk->CreateContents(Shovel);
	clonk->CreateContents(Pickaxe);
	if (GetPlayerTeam(plr) == 2)
		clonk->SetDir(DIR_Left);
	else
		clonk->SetDir(DIR_Right);
}

func RaceHasStarted()
{
	return race_started;
}

func RaceIsInArena(object clonk)
{
	var left = LandscapeWidth() / 2 - RACE_ARENA_HALF;
	return Inside(clonk->GetX(), left, left + 2 * RACE_ARENA_HALF - 1)
	    && clonk->GetY() <= RACE_SURFACE_Y;
}

func RaceCheckArenaEntry(object clonk)
{
	if (!clonk.race_arena_entered && RaceIsInArena(clonk))
	{
		clonk.race_arena_entered = true;
		if (clonk->GetAlive())
			CustomMessage("You entered the arena. This is your last life!", nil, clonk->GetOwner());
	}
	return clonk.race_arena_entered;
}

global func FxRaceArenaTimer(object target, proplist effect, int time)
{
	if (!race_started)
	{
		var blue = false, red = false;
		for (var plr in GetPlayers())
		{
			blue = blue || GetPlayerTeam(plr) == 1;
			red = red || GetPlayerTeam(plr) == 2;
		}
		race_started = blue && red;
	}

	for (var clonk in FindObjects(Find_OCF(OCF_CrewMember), Find_OCF(OCF_Alive), Find_NoContainer()))
	{
		Scenario->RaceCheckArenaEntry(clonk);
		if (clonk->GetY() >= LandscapeHeight() - 12)
			clonk->Kill();
	}
	for (var guard in FindObjects(Find_Property("race_arena_guard"), Find_OCF(OCF_Alive)))
	{
		var ai = AI->GetAI(guard);
		if (ai && ai.target && !Scenario->RaceIsInArena(ai.target))
		{
			ai.target = nil;
			guard->SetCommand("None");
			guard->SetComDir(COMD_Stop);
		}
	}
	return FX_OK;
}
