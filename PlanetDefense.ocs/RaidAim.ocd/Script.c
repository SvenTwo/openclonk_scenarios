local Objective;

protected func Initialize() { AddTimer("CheckObjective", 5); }

private func CheckObjective()
{
	if (!Objective || Objective->~IsOpen()) RemoveObject();
}

public func IsProjectileTarget(object projectile, object shooter)
{
	// HitCheck replaces the shooter with the projectile once it is in flight.
	return (shooter && shooter.MeteorRaider) || (projectile && projectile->GetController() == GetPlayerByIndex(0, C4PT_Script));
}

protected func Damage(int amount)
{
	if (Objective && amount > 0) Objective->DoDamage(amount);
}
