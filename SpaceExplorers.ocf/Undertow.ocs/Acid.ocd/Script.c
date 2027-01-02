local Name = "Acid glob";
local cinematic, last_x, last_y;

public func Launch(int vx, int vy, bool scripted)
{
	cinematic = scripted;
	if (scripted) SetCategory(C4D_StaticBack);
	else SetSpeed(vx,vy);
	last_x = GetX();
	last_y = GetY();
	AddTimer("Trail", 2);
}

func Trail()
{
	CreateParticle("Smoke",0,0,PV_Random(-3,3),PV_Random(-3,3),14,
		{Prototype=Particles_Smoke(),R=167,G=230,B=45,Size=PV_Linear(12,2)},2);
	if (cinematic) return;
	// A geyser can move farther than a Clonk's height between samples.
	var crew = FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(),
		Find_Or(Find_Distance(14), Find_OnLine(last_x-GetX(),last_y-GetY(),0,0)));
	last_x = GetX();
	last_y = GetY();
	if (crew)
	{
		SetPosition(crew->GetX(),crew->GetY());
		crew->DoEnergy(-12);
		if (crew) crew->Fling(BoundBy(GetXDir(),-8,8),-7);
		Hit();
	}
}

func Hit()
{
	Sound("Fire::BlastLiquid*", {volume=45});
	CastPXS("Acid",7,17,0,-2);
	RemoveObject();
}
