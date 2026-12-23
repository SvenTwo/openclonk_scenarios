local Name = "Steel foundation";

public func MakeDeck()
{
	SetAction("Deck");
	SetSolidMask(0, 0, 120, 5);
}

public func MakeTruss()
{
	SetCategory(C4D_StaticBack | C4D_Background);
	this.Plane = -2;
	SetShape(-60, 0, 120, 32);
	SetAction("Truss");
}

// The top strip of the same illustration is the walkable deck.
local ActMap = {
	Deck = {Prototype = Action, Name = "Deck", Procedure = DFA_NONE, Length = 1, Delay = 0, X = 0, Y = 2, Wdt = 120, Hgt = 5},
	Truss = {Prototype = Action, Name = "Truss", Procedure = DFA_NONE, Length = 1, Delay = 0, X = 0, Y = 6, Wdt = 120, Hgt = 32}
};
