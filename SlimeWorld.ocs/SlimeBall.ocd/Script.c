protected func Construction()
{
	SetGraphics(nil, Coconut);
	SetClrModulation(RGB(80, 255, 75));
	SetObjDrawTransform(1050, 0, 0, 0, 1000, 0);
}

protected func Initialize()
{
	AddEffect("SlimeFall", this, 1, 1, this);
}

protected func Hit()
{
	SplashSlime();
}

public func FxSlimeFallStart(object target, proplist fx, int temp)
{
	if (temp) return FX_OK;
	fx.x = GetX();
	fx.y = GetY();
	return FX_OK;
}

public func FxSlimeFallTimer(object target, proplist fx, int time)
{
	var crew = FindObject(Find_OCF(OCF_CrewMember), Find_Not(Find_Owner(NO_OWNER)),
	                      Find_NoContainer(), Find_Layer(GetObjectLayer()), Find_PathFree(this),
	                      Find_Or(Find_Distance(8), Find_OnLine(fx.x - GetX(), fx.y - GetY(), 0, 0)));
	if (crew || GBackLiquid())
	{
		SplashSlime();
		return FX_Execute_Kill;
	}
	if (time >= 140)
	{
		RemoveObject();
		return FX_Execute_Kill;
	}
	fx.x = GetX();
	fx.y = GetY();

	if (!(time % 2))
		CreateParticle("SphereSpark", 0, -3, 0, -1, 14,
		               { R = 130, G = 255, B = 48, Alpha = PV_Linear(185, 0), Size = PV_Linear(4, 1) }, 2);
	return FX_OK;
}

private func SplashSlime()
{
	var droplets = {
		R = PV_Random(60, 150), G = PV_Random(195, 255), B = PV_Random(25, 80),
		Alpha = PV_Linear(235, 0), Size = PV_Linear(PV_Random(3, 7), 1),
		ForceY = PV_Gravity(75), OnCollision = PC_Die(), CollisionVertex = 400
	};
	CreateParticle("SphereSpark", 0, -4, PV_Random(-7, 7), PV_Random(-9, -2), PV_Random(18, 34), droplets, 32);
	CreateParticle("Flash", 0, -2, 0, 0, 9,
	               { R = 129, G = 255, B = 48, Alpha = PV_Linear(135, 0), Size = PV_Linear(11, 25) });
	SoundAt("Liquids::Splash?", 0, 0, { volume = 75, pitch = -23, custom_falloff_distance = 260 });

	for (var crew in FindObjects(Find_OCF(OCF_CrewMember), Find_Not(Find_Owner(NO_OWNER)),
	                             Find_NoContainer(), Find_Layer(GetObjectLayer()),
	                             Find_Distance(18), Find_PathFree(this)))
		crew->DoEnergy(-4, false, FX_Call_EngObjHit, NO_OWNER);
	RemoveObject();
}

local Name = "$Name$";
local Description = "$Description$";
local Plane = 480;
