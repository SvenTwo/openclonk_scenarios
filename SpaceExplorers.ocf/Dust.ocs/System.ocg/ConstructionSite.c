#appendto ConstructionSite

public func Set(id def, int dir, object stick)
{
	var result = _inherited(def, dir, stick, ...);
	if (def == DustRocket) AddTimer(this.ReceiveParts, 11);
	return result;
}

// Take loose components, including the pushable hull, but leave inventories
// and parts buried on the other side of a dune alone.
private func ReceiveParts()
{
	for (var part in FindObjects(Find_NoContainer(), Find_Distance(48)))
	{
		if (is_constructing || full_material) return;
		if (RejectCollect(part->GetID(), part) || part->Stuck()) continue;
		if (PathFree(GetX(), GetY() - 8, part->GetX(), part->GetY()))
			part->Enter(this);
	}
}
