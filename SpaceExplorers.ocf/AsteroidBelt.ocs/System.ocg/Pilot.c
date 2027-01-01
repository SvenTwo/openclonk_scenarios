#appendto Clonk

// A seated pilot controls only the shuttle. Keep independent held keys for diagonals.
public func FxBeltControlControl(object crew, proplist fx, int ctrl, int x, int y, int strength, bool repeat, int status)
{
	var ship = Contained();
	if (!ship) return false;
	if (status == CONS_Moved) return true;
	var held = status != CONS_Up;
	if (ctrl == CON_Left) ship.left = held;
	if (ctrl == CON_Right) ship.right = held;
	if (ctrl == CON_Up) ship.up = held;
	if (ctrl == CON_Down) ship.down = held;
	if (ctrl == CON_Use) ship.fire = held;
	if (ctrl == CON_Interact && status == CONS_Down && !repeat) GameCall("UseBomb", ship);
	if (ctrl == CON_UseAlt) ship.alt_fire = held;
	return true;
}
