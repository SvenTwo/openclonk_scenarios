// Fixed world placements, in landscape pixels (map pixels * MapZoom).
func InitializeObjects()
{
	var chest = CreateObjectAbove(Chest, 240, 160, NO_OWNER);
	chest->CreateContents(Shovel);
	return true;
}
