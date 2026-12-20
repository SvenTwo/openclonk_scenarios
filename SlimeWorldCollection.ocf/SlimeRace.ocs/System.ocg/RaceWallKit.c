#appendto WallKit

private func CreateBridge(object clonk, int x, int y)
{
	var c = Offset2BridgeCoords(clonk, x, y);
	var wall = clonk->CreateObject(RaceWall, (c.x1 + c.x2) / 2, (c.y1 + c.y2) / 2, clonk->GetOwner());
	wall->SetR(Angle(c.x1, c.y1, c.x2, c.y2) - 90);
	// Keep the original kit's protection against walling in a runner.
	var nearby = wall->FindObjects(Find_OCF(OCF_Alive), Find_NoContainer(), Find_Distance(32), Find_Not(Find_Func("Stuck")));
	wall->SetSolidMask(0, 0, 40, BridgeThickness, 0, 2);
	for (var obj in nearby) obj->Unstick(14);
	clonk->Sound("Objects::WallKit::Lock");
	return true;
}
