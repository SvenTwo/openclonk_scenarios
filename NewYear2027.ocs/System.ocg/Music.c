#appendto Ambience

// Mission phases select the score. Keep the environmental sounds and reverb.
func InitializeEnvironments()
{
	_inherited(...);
	for (var env in all_environments) env.music = nil;
}
