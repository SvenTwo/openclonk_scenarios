#include LunarLander

local Name = "V1 return rocket";
local Description = "Load five gold bars and a powder keg. Interact again to lift off.";
local Components = {Metal = 5, Wood = 3};

public func IsHammerBuildable() { return true; }

protected func Construction()
{
	stance = 12;
	nozzle = 19;
	landed = true;
	return _inherited(...);
}

public func GetInteractionMetaInfo(object crew)
{
	if (Ready()) return {Description = "Launch for home", IconID = Icon_Exit};
	return {Description = "Load gold and fuel", IconID = GoldBar};
}

private func Fuel()
{
	for (var keg in FindObjects(Find_ID(PowderKeg), Find_Container(this)))
		if (keg->GetPowderCount() > 0) return keg;
}

private func Ready() { return ContentsCount(GoldBar) >= 5 && Fuel(); }

public func IsInteractable(object crew)
{
	return GetCon() == 100 && _inherited(crew, ...);
}

public func Interact(object crew)
{
	if (!IsInteractable(crew)) return false;
	if (!Ready())
	{
		for (var item in FindObjects(Find_Container(crew), Find_Or(Find_ID(GoldBar), Find_ID(PowderKeg))))
		{
			if (item->GetID() == GoldBar && ContentsCount(GoldBar) < 5) item->Enter(this);
			if (item->GetID() == PowderKeg && !Fuel() && item->GetPowderCount()) item->Enter(this);
		}
		var fuel = "Need powder keg";
		if (Fuel()) fuel = "Fueled";
		Message(Format("%d/5 gold bars | %s", ContentsCount(GoldBar), fuel));
		if (Ready()) Message("Ready! Interact again to launch.");
		return true;
	}
	if (!Board(crew)) return false;
	Fuel()->RemoveObject();
	Message("");
	for (var other in FindObjects(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Distance(60))) Board(other);
	landed = false;
	outbound = 1;
	Sound("Structures::DoorClose*");
	SetLightRange(220, 60);
	GameCall("Departing", this);
	AddTimer(this.Flight, 1);
	return true;
}
