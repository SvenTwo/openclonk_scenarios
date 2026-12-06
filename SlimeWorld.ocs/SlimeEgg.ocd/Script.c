local has_hatched;

protected func Construction()
{
	SetGraphics(nil, Coconut);
	SetClrModulation(RGB(130, 255, 60));
	SetObjDrawTransform(1450, 0, 0, 0, 1750, 0);
	return true;
}

protected func Hit(int xdir, int ydir)
{
	if (has_hatched || ydir <= 50) return true;
	has_hatched = true;

	var monster = CreateObject(SlimeMonster, 0, 0, NO_OWNER);
	if (monster)
	{
		monster->SetAction("Jump");
		monster->SetXDir(xdir / 2, 100);
		monster->SetYDir(-275, 100);
	}
	RemoveObject();
	return true;
}

local Name = "$Name$";
local Description = "$Description$";
