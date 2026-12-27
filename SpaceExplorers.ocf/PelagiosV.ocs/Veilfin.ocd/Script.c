#include Library_CarryHeavy

local Name = "Mysterious Fish";
local Description = "Use under a trench roof to discharge through the ice.";
local heading, phase, flee, swim, beached, recharge;
local next_flop;
local depth, change_course, partner, part_at, resting;

public func SetPattern(int pattern)
{
	SetMeshMaterial(["PelagosVeilfin", "PelagosLightning", "PelagosRed", "PelagosDark"][pattern]);
}

func Definition(proplist def)
{
	def.PictureTransformation = Trans_Scale(600);
}

func Initialize()
{
	heading = Random(2) * 2 - 1;
	phase = Random(360);
	swim = PlayAnimation("Swim", 5, Anim_Linear(0, 0, GetAnimationLength("Swim"), 74, ANIM_Loop));
	SetAction("Swim");
	SetComDir(COMD_None);
	Roam();
	AddTimer(this.Swim, 2);
}

private func JoltLight(object source)
{
	source->CreateLight(0, 0, 88, Fx_Light.LGT_Temp, NO_OWNER, 34, 14)->SetLightColor(RGB(85, 190, 255));
}

private func Discharge(object diver)
{
	var dx = WorldDeltaX(GetX(), diver->GetX()), dy = diver->GetY() - GetY();
	heading = 1;
	if (dx >= 0) heading = -1;
	recharge = 50;
	JoltLight(this);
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

private func Roam()
{
	partner = nil;
	resting = false;
	depth = LandscapeHeight() - RandomX(75, 205);
	change_course = FrameCounter() + RandomX(110, 290);
}

private func Separate()
{
	if (!partner) return;
	var other = partner;
	heading = 1;
	if (WorldDeltaX(GetX(), other->GetX()) > 0) heading = -1;
	other.heading = -heading;
	other->Roam();
	Roam();
}

private func ChooseCourse()
{
	Roam();
	if (Random(2))
	{
		heading = Random(2) * 2 - 1;
		return;
	}
	for (var fish in FindObjects(Find_ID(Veilfin), Find_Exclude(this), Find_NoContainer(), Find_Distance(245), Find_PathFree(), Sort_Distance()))
	{
		if (fish.partner || fish.beached || fish.flee) continue;
		partner = fish;
		fish.partner = this;
		// Give the pair time to meet, but abandon a blocked approach.
		part_at = fish.part_at = FrameCounter() + 360;
		return;
	}
}

private func Cruise()
{
	if (partner && FrameCounter() >= part_at) Separate();
	if (!partner && FrameCounter() >= change_course) ChooseCourse();
	if (!partner) return 4;

	var dx = WorldDeltaX(GetX(), partner->GetX());
	depth = partner->GetY();
	if (!resting && ObjectDistance(partner) <= 32)
	{
		resting = partner.resting = true;
		part_at = partner.part_at = FrameCounter() + RandomX(90, 180);
	}
	if (!dx) return 0;
	if (Abs(dx) > 2)
	{
		heading = 1;
		if (dx < 0) heading = -1;
	}
	// Back off without flipping the mesh on every small correction.
	if (resting && Abs(dx) < 19) return -1;
	if (resting) return 1;
	if (Abs(dx) < 20) return 0;
	return 5;
}

private func TailBeat(int duration)
{
	SetAnimationPosition(swim, Anim_Linear(GetAnimationPosition(swim), 0, GetAnimationLength("Swim"), duration, ANIM_Loop));
}

// Probe both banks only when preparing a hop. Landscape queries wrap at the seam.
private func TowardWater()
{
	for (var distance = 6; distance <= 96; distance += 6)
		for (var side in [heading, -heading])
		{
			var dx = side * distance;
			if (GBackLiquid(dx, 0)) return side;
			// Look over ledges without targeting water underneath solid ice.
			if (!GBackSolid(dx, 4) && (GBackLiquid(dx, 8) || GBackLiquid(dx, 32))) return side;
		}
	if (GBackSolid(heading * 10, 0) || !Random(4)) return -heading;
	return heading;
}

private func Flop()
{
	if (!beached)
	{
		Separate();
		beached = true;
		flee = recharge = 0;
		SetAction("Idle");
		SetClrModulation(0xffffffff);
		TailBeat(16);
		next_flop = FrameCounter() + 24;
	}
	// Stay catchable between contacts, including the short hops.
	if (GetContact(-1, CNAT_Bottom) && !GBackLiquid(0, 4))
	{
		this.Collectible = true;
		if (FrameCounter() >= next_flop)
		{
			heading = TowardWater();
			SetXDir(heading * RandomX(5, 9));
			SetYDir(-RandomX(11, 16));
			next_flop = FrameCounter() + RandomX(32, 58);
		}
	}
	phase = (phase + 45) % 360;
	var turn = 0;
	if (heading < 0) turn = 180;
	var tilt = Sin(phase, 14) - BoundBy(GetYDir() * 2, -30, 30);
	this.MeshTransformation = Trans_Mul(Trans_Rotate(heading * tilt, 0, 0, 1), Trans_Rotate(turn, 0, 1, 0), Trans_Rotate(64, 1, 0, 0));
}

private func Swim()
{
	if (Contained()) return;
	if (!GBackLiquid())
		return Flop();
	this.Collectible = false;
	if (beached || GetAction() != "Swim")
	{
		beached = false;
		TailBeat(74);
		SetAction("Swim");
		SetComDir(COMD_None);
	}
	phase = (phase + 8) % 360;
	if (recharge) --recharge;
	if (flee) --flee;
	var diver = FindObject(Find_OCF(OCF_CrewMember), Find_NoContainer(), Find_Distance(80), Find_Action("Swim"), Find_PathFree(), Sort_Distance());
	if (diver)
	{
		Separate();
		var dx = WorldDeltaX(GetX(), diver->GetX());
		if (Abs(dx) > 4)
		{
			heading = 1;
			if (dx > 0) heading = -1;
		}
		flee = 40;
		if (!recharge && ObjectDistance(diver) <= 40) Discharge(diver);
	}

	var speed = 8, dy = 14;
	if (!flee)
	{
		speed = Cruise();
		dy = BoundBy((depth - GetY()) / 4, -5, 5) + Sin(phase, 2);
	}
	else if (flee == 1) Roam();

	// Follow the floor when diving and stay below ice or open air.
	if (!GBackLiquid(heading * 12, 0))
	{
		heading = -heading;
		if (flee) speed = 3;
	}
	if (dy > 0 && !GBackLiquid(0, 10)) dy = -2;
	if (dy < 0 && !GBackLiquid(0, -10)) dy = 3;
	SetXDir(heading * speed);
	SetYDir(dy);
	var turn = 0;
	if (heading < 0) turn = 180;
	this.MeshTransformation = Trans_Mul(Trans_Rotate(Sin(phase, 7), 0, 0, 1), Trans_Rotate(turn, 0, 1, 0));
	var alpha = 62 + Sin(phase, 20);
	if (recharge > 42) alpha = 222;
	SetClrModulation(RGBa(255, 255, 255, alpha));
	if (recharge == 50) TailBeat(23);
	if (recharge == 1) TailBeat(74);
}

public func GetCarryBone() { return "Spine"; }
public func GetCarryPhase() { return 900; }

public func GetCarryTransform(object crew)
{
	if (GetCarrySpecial(crew)) return Trans_Translate(1000, 6500, 0);
	return Trans_Mul(Trans_Translate(1500, 0, -1500), Trans_Rotate(90, 0, 0, 1), Trans_Scale(780));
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
		JoltLight(crew);
		crew->Sound("Animals::Zap::Zap*");
		DigFree(crew->GetX(), crew->GetY() - h, 14);
		return true;
	}
	crew->Message("Stand beneath the ice panel.");
	return true;
}

public func RejectEntrance(object container) { return !this.Collectible || (!Contained() && GBackLiquid()); }

func Entrance(object container)
{
	SetClrModulation(0xffffffff);
	beached = false;
	this.MeshTransformation = Trans_Identity();
	TailBeat(48);
	GameCall("SampleSecured");
}

local ActMap = {
	Swim = {Prototype = Action, Name = "Swim", Procedure = DFA_SWIM, Speed = 180, Accel = 16, Decel = 16, Length = 1, Delay = 0, NextAction = "Swim"}
};
