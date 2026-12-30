#appendto ConstructionSite

local rocket_pad;

public func Set(id def, int dir, object stick)
{
	var result = _inherited(def, dir, stick, ...);
	if (def == DustRocket)
	{
		rocket_pad = CreateObject(Basement, 0, 4, GetOwner());
		rocket_pad->SetParent(this);
		rocket_pad->SetClrModulation(RGB(210, 149, 83));
		AddTimer(this.ReceiveParts, 11);
	}
	return result;
}

// Take loose components, including pushable wreckage, but leave inventories
// and parts buried on the other side of a dune alone.
private func ReceiveParts()
{
	for (var part in FindObjects(Find_NoContainer(), Find_Distance(48)))
	{
		if (is_constructing || full_material) return;
		// The center must reach the footprint, so at least half a hull piece overlaps.
		if (Abs(WorldDeltaX(GetX(), part->GetX())) > GetObjWidth() / 2) continue;
		if (RejectCollect(part->GetID(), part) || part->Stuck()) continue;
		if (PathFree(GetX(), GetY() - 8, part->GetX(), part->GetY()))
			part->Enter(this);
	}
}

// Both automatic pickup and manual transfers reach this callback.
public func Collection2(object item)
{
	if (definition == DustRocket) Sound("Objects::Clonk");
	return _inherited(item, ...);
}

public func TransferPad(object rocket)
{
	if (rocket_pad) rocket_pad->SetParent(rocket);
	rocket_pad = nil;
}

public func Destruction()
{
	if (rocket_pad) rocket_pad->RemoveObject();
	return _inherited(...);
}
