local Name = "Hull section";
local Description = "Dig it free and push it to the V1 construction site.";
local Touchable = 1;

public func Board(object crew)
{
	GameCall("AtCrash", crew);
}

// The menu can force collection even for non-collectible vehicles.
public func RejectEntrance(object container)
{
	return container->GetID() != ConstructionSite || container.definition != DustRocket;
}

public func QueryRejectDeparture(object container)
{
	return true; // Cancelling the site still releases the wreckage onto the ground.
}
