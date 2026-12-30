#appendto ConstructionSite

// A hull section is too large for the inventory. Accept it at the foot
// of the scaffold and let the normal component checks handle completion.
public func Set(id def, int dir, object stick)
{
	var result = _inherited(def, dir, stick, ...);
	if (def == DustRocket) AddTimer(this.ReceiveHull, 6);
	return result;
}

private func ReceiveHull()
{
	if (ContentsCount(DustWreck)) return;
	for (var part in FindObjects(Find_ID(DustWreck), Find_NoContainer(), Find_Distance(27)))
		if (!part->Stuck() && part->Enter(this)) return;
}
