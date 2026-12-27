#appendto SpaceBase

// The habitat shelters the carrier without ending the recovery mission.
public func IsInteractable(object crew)
{
	return crew && (!crew->Contained() || crew->Contained() == this);
}

public func GetInteractionMetaInfo(object crew)
{
	if (crew->Contained() == this) return {Description = "Leave habitat", IconID = Icon_Exit};
	if (crew->FindContents(Veilfin)) return {Description = "Deliver Mysterious Fish", IconID = Veilfin};
	return {Description = "Enter habitat", IconID = Icon_Exit};
}

public func Interact(object crew)
{
	if (!IsInteractable(crew)) return false;
	if (crew->Contained() == this) return ContainedDown(crew);
	if (crew->FindContents(Veilfin)) return GameCall("DeliverToHabitat", crew);
	return crew->Enter(this);
}

public func ContainedDown(object crew)
{
	return crew->Exit(0, 9);
}
