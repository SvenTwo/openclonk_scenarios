#appendto Rule_Relaunch

public func OnClonkDeath(object clonk, int killer)
{
	// Check the death position too, in case entry and death occur in the same frame.
	if (clonk && clonk->GetOwner() != NO_OWNER && GameCall("RaceCheckArenaEntry", clonk))
		return EliminatePlayer(clonk->GetOwner());
	return _inherited(clonk, killer, ...);
}
