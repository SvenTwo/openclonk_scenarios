#appendto Basement

// A provisional pad belongs to the site. Set recreates it on scenario load,
// and cancelling the site must not provide a free rock.
private func IsSitePad()
{
	return GetParent() && GetParent()->GetID() == ConstructionSite;
}

public func GetInteractionPriority(object target)
{
	if (IsSitePad()) return -1;
	return _inherited(target, ...);
}

public func SetParent(object parent_object)
{
	var result = _inherited(parent_object, ...);
	// Initialize cleared the default 40 px mask. SetParent widens it to the site.
	if (IsSitePad()) MoveOutOfSolidMask();
	return result;
}

public func SaveScenarioObject(props)
{
	if (IsSitePad()) return false;
	return _inherited(props, ...);
}

func Destruction()
{
	if (IsSitePad()) return;
	return _inherited(...);
}
