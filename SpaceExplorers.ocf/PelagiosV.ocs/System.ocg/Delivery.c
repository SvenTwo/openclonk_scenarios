#appendto Clonk

// Use the same reach and availability checks as the HUD. At a destination,
// offer the delivery interaction instead of also offering to drop the fish.
public func GetInteractableObjects(array sort)
{
	var actions = _inherited(sort, ...);
	var fish = GetCarryHeavy();
	if (!fish || fish->GetID() != Veilfin) return actions;

	var drop, destination;
	for (var action in actions)
	{
		if (action.extra_data && action.extra_data.Fn == "DropCarryHeavy") drop = action;
		var destination_id = action.interaction_object->GetID();
		if (destination_id == MiningShip || destination_id == LunarLander || destination_id == SpaceBase) destination = true;
	}
	if (drop && destination) RemoveArrayValue(actions, drop);
	return actions;
}

private func SuitBreathing()
{
	if (!GetAlive() || Contained() || !GBackLiquid(0, -6)) return;
	var low = GetBreath() < 36 * 25;
	if (!low && (FrameCounter() / 54) % 2) return;
	var volume = 16;
	if (low) volume = 36;
	Sound("Clonk::Action::Breathing", {player = GetOwner(), volume = volume});
}
