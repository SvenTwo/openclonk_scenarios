#appendto Basement

// A provisional pad belongs to the site. Set recreates it on scenario load,
// and cancelling the site must not provide a free rock.
private func IsSitePad()
{
	return GetParent() && GetParent()->GetID() == ConstructionSite;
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
