#include Loam

protected func Construction()
{
	SetClrModulation(RGB(115, 255, 120));
}

protected func DugOut(object digger)
{
	if (digger && (digger->GetOCF() & OCF_CrewMember))
		digger->Collect(this, nil, nil, true);
}

// Reuse the loam bridge controls, shaping, and material consumption.
private func DrawMaterialQuad(string material, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4, int mode)
{
	return Global->DrawMaterialQuad("Slime-slime", x1, y1, x2, y2, x3, y3, x4, y4, mode);
}

local Name = "$Name$";
local Description = "$Description$";
