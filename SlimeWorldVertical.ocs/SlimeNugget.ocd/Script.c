protected func Construction()
{
	SetGraphics(nil, Rock);
	SetClrModulation(RGB(80, 255, 40));
	SetObjDrawTransform(1250, 0, 0, 0, 1250, 0);
	return true;
}

protected func Hit(int xdir, int ydir)
{
	if (ydir > 100)
	{
		SetYDir(-Min(ydir * 3 / 4, 500), 100);
		SetXDir(xdir * 3 / 4, 100);
	}
	return true;
}

local Collectible = true;
local Name = "$Name$";
local Description = "$Description$";
local Plane = 470;
