// Shared by ramming, bursting and projectile impacts.
global func SlimeSplat(int x, int y)
{
	Sound("Liquids::Splash?", false, 65);
	CreateParticle("RaindropSplash", x, y, 0, 0, 12, Particles_Splash(RGB(134, 251, 38)), 1);
	CreateParticle("Sphere", x, y, PV_Random(-24, 24), PV_Random(-31, 0), PV_Random(12, 27),
		{R = PV_Random(74, 158), G = 246, B = 28, Size = PV_Linear(5, 1), Alpha = PV_Linear(255, 0),
		 ForceY = PV_Gravity(100), OnCollision = PC_Die(), CollisionVertex = 0}, 19);
}

global func RaidObjective()
{
	return FindObject(Find_Or(Find_And(Find_ID(StoneDoor), Find_Not(Find_Func("IsOpen"))), Find_ID(Idol)), Sort_Distance());
}

global func RaidVictim(int dx, int radius)
{
	return FindObject(Find_AtRect(dx - radius, -radius, radius * 2 + 1, radius * 2 + 1), Find_NoContainer(),
		Find_Or(Find_And(Find_ID(Clonk), Find_OCF(OCF_Alive), Find_Not(Find_Property("MeteorRaider"))),
		        Find_ID(Cannon), Find_ID(Catapult), Find_ID(StoneDoor), Find_ID(Idol)), Sort_Distance());
}

global func SlimeStrike(object target, int damage)
{
	if (!target) return;
	if (target->GetAlive()) target->DoEnergy(-damage);
	else target->DoDamage(damage);
}
