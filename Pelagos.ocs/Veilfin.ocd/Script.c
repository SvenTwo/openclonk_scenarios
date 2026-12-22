local Name = "Electric veilfin";
local Description = "Use under a trench roof to discharge through the ice.";
local heading, phase, flee, swim, beached;

func Initialize()
{
	heading = Random(2) * 2 - 1;
	phase = Random(360);
	swim = PlayAnimation("Swim", 5, Anim_Linear(0, 0, GetAnimationLength("Swim"), 74, ANIM_Loop));
	SetAction("Swim");
	SetComDir(COMD_None);
	SetLightRange(23, 12);
	SetLightColor(RGB(49, 142, 188));
	AddTimer(this.SwimDeep, 2);
}

private func Discharge(object diver)
{
	var dx = WorldDeltaX(GetX(), diver->GetX()), dy = diver->GetY() - GetY();
	heading = 1;
	if (dx >= 0) heading = -1;
	flee = 50;
	// Trace a bright, broken arc before recoil separates the two swimmers.
	var arc = {Prototype = Particles_Magic(), R = 130, G = 222, B = 255, Size = PV_Linear(4, 1), BlitMode = GFX_BLIT_Additive};
	for (var i = 0; i <= 48; ++i)
	{
		var bend = Sin(i * 45, 2);
		CreateParticle("Magic", dx * i / 48 + bend, dy * i / 48 - bend, 0, 0, 10, arc);
	}
	CreateParticle("ElectroSpark", dx, dy, PV_Random(-14, 14), PV_Random(-14, 14), 12, Particles_ElectroSpark1(), 8);
	CreateParticle("Flash", 0, 0, 0, 0, 8, Particles_Flash(48));
	Sound("Animals::Zap::Zap*");
	diver->DoEnergy(-6);
	diver->SetXDir(-heading * 26);
	diver->SetYDir(-14);
	GameCall("LifeDetected");
}

private func SwimDeep()
{
	if (Contained()) return;
	if (!GBackLiquid())
	{
		if (!beached)
		{
			beached = true;
			SetAction("Idle");
			SetClrModulation(0xffffffff);
		}
		this.Collectible = !!GetContact(-1, CNAT_Bottom) && !GBackLiquid(0, 4);
		return;
	}
	this.Collectible = false;
	if (beached || GetAction() != "Swim")
	{
		beached = false;
		SetAction("Swim");
		SetComDir(COMD_None);
	}
	phase = (phase + 8) % 360;
	if (flee) --flee;
	else
	{
		var diver = FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Distance(40), Find_Action("Swim"), Find_PathFree(), Sort_Distance());
		if (diver) Discharge(diver);
	}
	var speed = 4, duration = 74;
	if (flee > 1) { speed = 16; duration = 23; }
	if (!GBackLiquid(heading * 12, 0) || GetContact(-1, CNAT_Left | CNAT_Right)) heading = -heading;
	var dy = Sin(phase, 3);
	if (!GBackLiquid(0, 9)) dy = -5;
	else if (GBackLiquid(0, 21) && GBackLiquid(0, 11)) dy = 4;
	SetXDir(heading * speed);
	SetYDir(dy);
	var turn = 0;
	if (heading < 0) turn = 180;
	this.MeshTransformation = Trans_Mul(Trans_Rotate(Sin(phase, 7), 0, 0, 1), Trans_Rotate(turn, 0, 1, 0));
	var alpha = 62 + Sin(phase, 20);
	if (flee > 42) alpha = 222;
	SetClrModulation(RGBa(255, 255, 255, alpha));
	if (flee == 50 || flee == 1)
		SetAnimationPosition(swim, Anim_Linear(GetAnimationPosition(swim), 0, GetAnimationLength("Swim"), duration, ANIM_Loop));
}

// A diver on the pit floor cannot reach the ceiling with a pickaxe.
public func ControlUse(object crew, int x, int y)
{
	for (var h = 1; h <= 80; ++h)
	{
		if (!crew->GBackSolid(0, -h)) continue;
		if (crew->GetY() - h < LandscapeHeight() - 120 || crew->GetMaterial(0, -h) != Material("Ice")) break;
		for (var i = 0; i < h; i += 2)
			crew->CreateParticle("ElectroSpark", 0, -i, 0, 0, 12, Particles_ElectroSpark1());
		crew->Sound("Animals::Zap::Zap*");
		DigFree(crew->GetX(), crew->GetY() - h, 14);
		return true;
	}
	crew->Message("Stand beneath the ice panel.");
	return true;
}

public func RejectEntrance(object container) { return !this.Collectible; }

func Entrance(object container)
{
	SetLightRange(0);
	SetClrModulation(0xffffffff);
	GameCall("SampleSecured");
}

func Departure(object container)
{
	SetLightRange(23, 12);
}

local ActMap = {
	Swim = {Prototype = Action, Name = "Swim", Procedure = DFA_SWIM, Speed = 180, Accel = 16, Decel = 16, Length = 1, Delay = 0, NextAction = "Swim"}
};
