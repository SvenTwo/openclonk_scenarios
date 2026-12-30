local Name = "Crashed lander";
local Plane = 180;

func Initialize()
{
	SetGraphics("V1", LunarLander);
	SetR(64);
	SetClrModulation(RGB(190, 142, 94));
}

public func Board(object crew)
{
	var plr = crew->GetOwner();
	crew->SetPosition(GetX() + 42 + 14 * (plr != GetPlayerByIndex(0)), GetY() - 18);
	crew->SetSpeed(0, 0);
	MissionCamera->Surface(plr);
	GetPlayer(plr)->ResetCursorView(true);
}
