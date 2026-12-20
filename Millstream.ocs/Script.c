func InitializePlayer(int player)
{
	var clonk = GetCrew(player);
	if (!clonk) return;
	clonk->SetPosition(394 + 8 * (player % 4), 270);
	clonk->CreateContents(Shovel);
	clonk->CreateContents(Hammer);
	SetPlayerZoomByViewRange(player, LandscapeWidth(), LandscapeHeight(), PLRZOOM_Direct | PLRZOOM_Set);
}
