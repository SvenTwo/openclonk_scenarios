#include Library_Structure

local Name = "Mining ship";

public func IsContainer() { return true; }

protected func RejectCollect(id objid, object obj)
{
	return obj && !(obj->GetOCF() & OCF_Collectible);
}
