local Name = "Cave weaver";

local MaxEnergy = 27000;
local ActMap = {
	Cling = {Prototype=Action, Name="Cling", Procedure=DFA_FLOAT, Directions=1, Length=1, Delay=1, NextAction="Cling"}
};
local returning, home, silk, nest_x, nest_y, prey, venom, legs, feet, stride, attack, cooldown, dying, facing, airborne;

public func Nest(object web,int size,bool acid)
{
	home=web; silk=web;
	nest_x=GetX(); nest_y=GetY();
	venom=acid;
	facing=1;
	legs=[]; feet=[];
	SetAction("Cling");
	SetCon(size);
	var color=RGB(65,43,57);
	if (acid)
	{
		SetName("Vitriol weaver");
		SetClrModulation(RGB(124,255,69));
		color=RGB(82,121,29);
	}
	else if (size>110) SetClrModulation(RGB(255,155,128));
	for (var i=0;i<16;++i)
	{
		var part=CreateObject(SilkLine);
		part->SetClrModulation(color);
		PushBack(legs,part);
	}
	Pose(0);
}

public func IsProjectileTarget() { return GetAlive(); }

public func CheckSupport()
{
	if (!GetAlive() || prey) return;
	if (home && home->OnWeb(GetX(),GetY())) return;
	RemoveTimer("Hunt");
	AddTimer("Hunt",2);
}

public func Wake(object crew)
{
	if (!prey && GetAlive())
	{
		prey=crew;
		returning=false;
		RemoveTimer("Hunt");
		AddTimer("Hunt",2);
	}
}

func CatchBlow(int damage, object source)
{
	if (!source) return;
	var plr=GetPlayer(source->GetController());
	if (plr) Wake(plr->GetCursor());
}

func EnergyChange(int change, int cause, int by)
{
	if (change<0 && by!=NO_OWNER && GetPlayer(by)) Wake(GetPlayer(by)->GetCursor());
}

func Death()
{
	RemoveTimer("Hunt");
	Sound("Animals::Chippie::Bite*", {pitch=-45});
	dying=0;
	SetAction("Idle");
	SetYDir(-5);
	AddTimer("Curl",1);
}

func Curl()
{
	++dying;
	Pose(0);
	if (dying>=25) RemoveObject();
}

func Destruction()
{
	if (legs) for (var leg in legs) if (leg) leg->RemoveObject();
}

// Each bank of four legs shares a planted foot. Replant alternate banks
// when the body stretches away, preferring nearby silk over the floor.
private func Foot(int index,int side,int unit)
{
	var x=GetX()+side*unit, y=GetY()+unit/2;
	if (dying) return [GetX()+side*unit/3,GetY()-dying/2];
	var old=feet[index];
	if (old && Distance(old[0],old[1],x,y)<unit && (stride/3)%2!=index) return old;
	var p;
	if (silk) p=silk->NearestThread(x,y);
	if (p && p.dist<=unit) { x=p.x; y=p.y; }
	else
	{
		y=GetY();
		while (y<GetY()+unit && !GBackSolid(x-GetX(),y-GetY())) ++y;
	}
	feet[index]=[x,y];
	return feet[index];
}

private func Pose(int push)
{
	var unit=17*GetCon()/100;
	var stretch=1000+push*45;
	this.MeshTransformation=Trans_Mul(Trans_Translate(facing*push*1000,0,0),Trans_Rotate(dying*7,0,0,1),
		Trans_Scale(stretch,1000-push*18,1000),Trans_Rotate(facing*25,0,1,0));
	for (var i=0;i<2;++i)
	{
		var side=2*i-1, foot=Foot(i,side,unit);
		for (var j=0;j<4;++j)
		{
			var x=GetX()+push*facing, y=GetY();
			var tx=foot[0]+side*(j-1)*3, ty=foot[1]-j;
			var dx=tx-x, dy=ty-y, len=Max(1,Distance(x,y,tx,ty));
			// Isosceles triangle: offset the knee perpendicular to its chord.
			var bone=unit*3/4+j;
			var lift=Sqrt(Max(0,bone*bone-len*len/4));
			var kx=(x+tx)/2+side*dy*lift/len;
			var ky=(y+ty)/2-side*dx*lift/len;
			var first=i*8+2*j;
			legs[first]->Stretch(x,y,kx,ky,1250);
			legs[first+1]->Stretch(kx,ky,tx,ty,750);
		}
	}
}

private func MoveToward(int x,int y)
{
	++stride;
	var dx=x-GetX(), dy=y-GetY();
	if (dx) facing=Sign(dx);
	// Cross a gap on foot or in a ballistic jump. Reattach on contact.
	if (silk && silk->OnWeb(GetX(),GetY()) && airborne<=0)
	{
		var d=Max(1,Distance(0,0,dx,dy));
		var nx=dx*Min(5,d)/d, ny=dy*Min(5,d)/d;
		if (silk->OnWeb(GetX()+nx,GetY()+ny) && !GBackSolid(nx,ny))
		{
			SetAction("Cling");
			SetSpeed(0,0);
			SetPosition(GetX()+nx,GetY()+ny);
			return;
		}
		airborne=8;
		SetSpeed(facing*20,-14);
	}
	SetAction("Idle");
	if (airborne>0) --airborne;
	if (airborne<=0)
		for (var nearby in FindObjects(Find_ID(WeaverWeb),Find_Distance(154)))
			if (nearby->OnWeb(GetX(),GetY()))
			{
				silk=nearby;
				SetAction("Cling");
				SetSpeed(0,0);
				return;
			}
	if (GBackSolid(0,9) || GetContact(-1)&CNAT_Bottom)
	{
		SetXDir(BoundBy(dx,-14,14));
		if (GBackSolid(facing*7,3) || dy < -22) SetYDir(-19);
	}
}

func Hunt()
{
	if (cooldown>0) --cooldown;
	if (prey && (!prey->GetAlive() || prey->Contained() || Distance(nest_x,nest_y,prey->GetX(),prey->GetY())>380))
	{
		prey=nil;
		returning=true;
	}
	if (!prey)
	{
		attack=0;
		if (home && !home->OnWeb(nest_x,nest_y))
		{
			// Re-home on a surviving strand if the original perch was cut.
			var anchor=home->NearestThread(nest_x,nest_y);
			if (anchor) { nest_x=anchor.x; nest_y=anchor.y; }
		}
		if (home && Distance(GetX(),GetY(),nest_x,nest_y)<6 && home->OnWeb(GetX(),GetY()))
		{
			silk=home;
			SetAction("Cling");
			SetSpeed(0,0);
			Pose(0);
			RemoveTimer("Hunt");
			return;
		}
		if (!home && Abs(GetX()-nest_x)<6)
		{
			SetAction("Idle");
			SetXDir(0);
			Pose(0);
			if (GBackSolid(0,9)) RemoveTimer("Hunt");
			return;
		}
		if (home && ObjectDistance(home)<=6) returning=false;
		if (home && returning)
			MoveToward(home->GetX(),home->GetY());
		else MoveToward(nest_x,nest_y);
		Pose(0);
		return;
	}
	var dx=prey->GetX()-GetX(),dy=prey->GetY()-GetY();
	if (dx) facing=Sign(dx);
	var reach=16+GetCon()/10;
	if (!attack && !cooldown && (venom || ObjectDistance(prey)<reach) && PathFree(GetX(),GetY(),prey->GetX(),prey->GetY()))
		attack=1;
	if (attack)
	{
		Pose(Sin(attack*18,9));
		if (attack==5)
		{
			Sound("Animals::Chippie::Bite*");
			Sound("Animals::Mooq::Munch*", {pitch=-20});
			if (venom)
			{
				var d=Max(1,ObjectDistance(prey));
				CreateObject(AcidGlob)->Launch(55*dx/d,55*dy/d-d/10);
			}
			else if (ObjectDistance(prey)<reach+6)
			{
				prey->DoEnergy(-11*GetCon()/100);
				if (prey) prey->Fling(facing*4,-3);
			}
		}
		if (++attack>10) { attack=0; cooldown=19; }
		return;
	}
	if (!venom && ObjectDistance(prey)>reach-6) MoveToward(prey->GetX(),prey->GetY());
	Pose(0);
}
