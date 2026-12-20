#appendto Clonk

local race_ogre;

public func GuardRaceGap()
{
	race_ogre = true;
	SetSkin(CSKIN_Alchemist);
	SetMeshMaterial("Clonk_Ogre");
	RemoveBackpack();
	SetName("$Ogre$");
	SetColor(RGB(94, 245, 16));
	SetClrModulation(RGB(92, 255, 82));
	SetMeshTransformation(Trans_Scale(1630, 1630, 1630), CLONK_MESH_TRANSFORM_SLOT_Scale);
	this.MaxEnergy = 90000;
	DoEnergy(90);
	SetDir(DIR_Left);
	CreateContents(Club);
	AddTimer("WatchLanding", 3);
}

public func IsProjectileTarget(object projectile, object shooter)
{
	if (race_ogre && projectile && projectile.race_speed) return false;
	return GetOCF() & OCF_Alive;
}

private func WatchLanding()
{
	if (!GetAlive()) return RemoveTimer("WatchLanding");
	var club = FindContents(Club);
	if (!club || club->RejectUse(this)) return;
	var runner = FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Not(Find_Property("race_ogre")),
	                        Find_Distance(45), Find_PathFree(), Sort_Distance());
	if (!runner) return;
	var dx = runner->GetX() - GetX();
	if (dx < 0) SetDir(DIR_Left);
	else SetDir(DIR_Right);
	if (ObjectDistance(runner) > 20) return;
	club->ControlUseStart(this, dx, -6);
	club->ControlUseHolding(this, dx, -6);
	club->ControlUseStop(this, dx, -6);
}
