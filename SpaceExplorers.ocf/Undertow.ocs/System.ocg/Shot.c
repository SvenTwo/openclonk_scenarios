#appendto LeadBullet

public func HitObject(object target)
{
	if (target->GetID()==CaveWeaver && WeaponCanHit(target))
		WeaponDamage(target,24,FX_Call_EngObjHit,false);
	return _inherited(target,...);
}
