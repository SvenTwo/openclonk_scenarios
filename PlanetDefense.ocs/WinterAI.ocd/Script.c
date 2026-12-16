// Based on Fight for Gidl's swordsman, bowman and club ogre.
#include AI

public func Launch(proplist info, int x, int y, int plr)
{
	var raider = CreateObjectAbove(Clonk, x, y, plr);
	raider->MakeCrewMember(plr);
	raider->SetController(plr);
	raider->SetSkin(info.Skin);
	if (info.Material) raider->SetMeshMaterial(info.Material);
	raider->RemoveBackpack();
	raider->SetName(info.Name);
	raider->SetColor(RGB(94, 245, 16));
	raider->SetClrModulation(RGB(92, 255, 82));
	raider->SetMeshTransformation(Trans_Scale(info.Scale, info.Scale, info.Scale), CLONK_MESH_TRANSFORM_SLOT_Scale);
	raider.MaxEnergy = info.Energy * 1000;
	raider->DoEnergy(info.Energy);
	var item = raider->CreateContents(info.Icon);
	if (info.Icon == Bow) item->CreateContents(Arrow)->SetInfiniteStackCount();
	var fx = this->AddAI(raider);
	fx.is_aggressive = true;
	this->SetGuardRange(raider, 0, 0, LandscapeWidth(), LandscapeHeight());
	this->SetMaxAggroDistance(raider, LandscapeWidth());
	return raider;
}

public func FindTarget(effect fx)
{
	var actor = fx.Target;
	var victim = actor->FindObject(Find_ID(Clonk), Find_OCF(OCF_Alive), Find_Not(Find_Property("MeteorRaider")), Sort_Distance());
	var goal = actor->RaidObjective();
	if (!goal || (victim && actor->ObjectDistance(victim) < actor->ObjectDistance(goal))) return victim;
	// Like Gidl, aim just outside the solid gate so melee AI can reach its target.
	if (!goal.RaidAim)
	{
		var offset = 0;
		if (goal->GetID() == StoneDoor) offset = -Sign(WorldDeltaX(goal->GetX(), 0)) * 8;
		goal.RaidAim = goal->CreateObject(RaidAim, offset, 8);
		goal.RaidAim.Objective = goal;
	}
	return goal.RaidAim;
}

public func IsWeaponForTarget(effect fx, object weapon, object target)
{
	target = target ?? fx.target;
	if (target && target->GetID() == RaidAim) return true;
	return inherited(fx, weapon, target, ...);
}

// A running Clonk can latch on to the gate as it brakes. Drop back to
// the ground on its own side so it can resume striking the door.
public func Execute(effect fx, int time)
{
	var actor = fx.Target;
	if (!fx.target || fx.target->GetID() != RaidAim || !fx.target.Objective) return inherited(fx, time, ...);
	var dx = WorldDeltaX(actor->GetX(), fx.target.Objective->GetX());
	if (actor->GetProcedure() == "SCALE")
	{
		actor->SetCommand("None");
		actor->SetComDir(COMD_Stop);
		actor->SetAction("Jump");
		actor->SetSpeed(-Sign(dx) * 12, 0);
		return true;
	}
	if (actor->GetProcedure() == "WALK")
	{
		if (dx < 0) actor->SetDir(DIR_Left);
		else actor->SetDir(DIR_Right);
	}
	return inherited(fx, time, ...);
}

// Do not dodge a stationary objective or jump up into the tower overhang.
public func ExecuteEvade(effect fx, int dx, int dy)
{
	if (fx.target && fx.target->GetID() == RaidAim) return false;
	return inherited(fx, dx, dy, ...);
}

public func ExecuteJump(effect fx)
{
	if (fx.target && fx.target->GetID() == RaidAim && fx.Target->ObjectDistance(fx.target) < 18) return false;
	return inherited(fx, ...);
}
