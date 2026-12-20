local hits = 0;

func RocketHit()
{
	if (++hits >= 3)
	{
		Sound("Hits::Materials::Rock::RockHit?");
		RemoveObject();
		return;
	}
	if (hits == 1) SetClrModulation(RGB(255, 190, 95));
	else SetClrModulation(RGB(255, 90, 65));
}

// Hit runs after movement stops, just outside the solid mask. Allow one
// pixel for contact and rounding when projecting onto the rotated wall.
func TouchesRocket(object rocket)
{
	for (var i = 0; i < rocket->GetVertexNum(); ++i)
	{
		var x = rocket->GetX() + rocket->GetVertex(i, VTX_X) - GetX();
		var y = rocket->GetY() + rocket->GetVertex(i, VTX_Y) - GetY();
		if (Abs(Cos(GetR(), x) + Sin(GetR(), y)) <= 21 &&
		    Abs(Cos(GetR(), y) - Sin(GetR(), x)) <= 4) return true;
	}
	return false;
}
