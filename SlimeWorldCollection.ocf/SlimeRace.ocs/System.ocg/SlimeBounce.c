global func SlimeWorldOnImpact(object obj, int material, int vertex, int x, int y, int direction, int xdir, int ydir)
{
	if (!(direction & CNAT_Bottom) || ydir < 150 || obj.race_bounce == FrameCounter()) return;
	if (!(obj->GetCategory() & (C4D_Object | C4D_Living)) || obj->~IsExplosive() || obj->GetProcedure() == "DIG") return;
	var speed = BoundBy(ydir * 3 / 4, 340, 530);
	if (obj->GetOCF() & OCF_CrewMember)
	{
		if (!obj->SetAction("Jump")) return;
		if (GetPlayerControlState(obj->GetController(), CON_Up)) speed = 690;
	}
	obj.race_bounce = FrameCounter();
	obj->SetYDir(-speed, 100);
	obj->Sound("Slime::SlimeBounce24", {volume = 55});
}
