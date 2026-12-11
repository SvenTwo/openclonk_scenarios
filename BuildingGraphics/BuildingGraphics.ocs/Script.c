func Initialize()
{
	// Let native child objects finish initialization before applying either set.
	ScheduleCall(nil, Scenario.FinishCollage, 2, 1);
	return true;
}

func FinishCollage()
{
	for (var pair in collage_pairs)
		if (!pair[0] || !pair[1])
			FatalError("A building sample disappeared during initialization");

	var left = SCENPAR_LeftTextures;
	var right = SCENPAR_RightTextures;
	var left_changes = ApplyCollageVariant(left, collage_groups[0]);
	var right_changes = ApplyCollageVariant(right, collage_groups[1]);
	Log("Building graphics: left %d, right %d, %d pairs, %d left swaps, %d right swaps",
	    left, right, GetLength(collage_pairs), left_changes, right_changes);
}


func InitializePlayer(int player)
{
	var crew = GetCrew(player);
	SetPlrView(player, crew);
	SetPlayerZoomByViewRange(player, LandscapeWidth(), LandscapeHeight(), PLRZOOM_Direct);
	if (crew)
	{
		crew->SetPosition(LandscapeWidth() / 2, LandscapeHeight() / 2);
		crew.Visibility = VIS_None;
	}
	return true;
}
