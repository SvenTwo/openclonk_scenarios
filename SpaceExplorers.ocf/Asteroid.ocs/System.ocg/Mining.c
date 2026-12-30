#appendto Ruby

// Record the first ruby without ending the mining sandbox.
func Entrance(object container)
{
	if (container->GetOCF() & OCF_CrewMember)
		GainScenarioAccess("SpaceAsteroid");
	return _inherited(container, ...);
}
