#appendto Goal_Melee

public func IsFulfilled()
{
	// Allow a solo player to inspect the map in the editor before an opponent joins.
	if (!GameCall("RaceHasStarted"))
		return false;
	return _inherited(...);
}
