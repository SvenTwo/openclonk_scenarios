#include LunarLander

local Name = "V1 escape rocket";
local Description = "Assemble one large hull section, three panels, four metal and three wood. Load two full powder kegs.";
local Components = {DustWreck = 1, DustPanel = 3, Metal = 4, Wood = 3};

public func IsHammerBuildable() { return true; }

protected func Construction()
{
	stance = 12;
	nozzle = 19;
	landed = true;
	return _inherited(...);
}

// Only lay the pad once all parts are in, so cancelling a site leaves no free basement.
public func GetBasementWidth() { return GetDefWidth(); }

public func DoConstructionEffects(object site)
{
	AddBasement();
	GetBasement()->SetClrModulation(RGB(210, 149, 83));
	return false; // Use the standard construction schedule.
}

private func Fuel()
{
	var fuel = [];
	for (var keg in FindObjects(Find_ID(PowderKeg), Find_Container(this)))
		if (keg->GetPowderCount() >= 12) PushBack(fuel, keg);
	return fuel;
}

public func IsInteractable(object crew)
{
	return GetCon() == 100 && !outbound && _inherited(crew, ...);
}

public func GetInteractionMetaInfo(object crew)
{
	if (GetLength(Fuel()) >= 2) return {Description = "Launch for home", IconID = Icon_Exit};
	return {Description = "Load fuel", IconID = PowderKeg};
}

public func Interact(object crew)
{
	if (!IsInteractable(crew)) return false;
	var fuel = Fuel();
	if (GetLength(fuel) < 2)
	{
		// Dropping a heavy keg at the rocket works as well as carrying it.
		for (var keg in FindObjects(Find_ID(PowderKeg), Find_Or(Find_Container(crew), Find_And(Find_NoContainer(), Find_Distance(42)))))
		{
			if (keg->GetPowderCount() < 12) continue;
			if (keg->Enter(this)) PushBack(fuel, keg);
			if (GetLength(fuel) >= 2) break;
		}
		Message(Format("%d/2 full kegs", GetLength(fuel)));
		if (GetLength(fuel) >= 2) Message("Ready! Gather the crew and launch.");
		return true;
	}
	for (var other in FindObjects(Find_OCF(OCF_CrewMember), Find_OCF(OCF_Alive)))
		if (other->Contained() || ObjectDistance(other) > 60) return Message("Gather everyone at the rocket.");
	if (!Board(crew)) return false;
	for (var other in FindObjects(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Distance(60))) Board(other);
	for (var i = 0; i < 2; ++i) fuel[i]->RemoveObject();
	landed = false;
	outbound = 1;
	Sound("Structures::DoorClose*");
	SetLightRange(220, 60);
	GameCall("Departing", this);
	AddTimer(this.Flight, 1);
	return true;
}
