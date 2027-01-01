#appendto Clonk

// Let the regular crew selection choose the skin, voice and owner color first.
protected func Recruitment(int player)
{
	var result = _inherited(player, ...);
	RemoveBackpack();
	SetGraphics("Suit", SpaceSuit);
	var head = [SpaceHeadClonk, SpaceHeadSteampunk, SpaceHeadAlchemist, SpaceHeadFarmer][GetSkin()];
	AttachMesh(head, "skeleton_head", "skeleton_head", nil, AM_MatchSkeleton);
	AttachMesh(SpaceSuit, "skeleton_head", "skeleton_head", nil, AM_MatchSkeleton);

	// Restart the current animation on the suit's skeleton.
	var action = GetAction();
	SetAction("Idle");
	SetAction(action);
	return result;
}
