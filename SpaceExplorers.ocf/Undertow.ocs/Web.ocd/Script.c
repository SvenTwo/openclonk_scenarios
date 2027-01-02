local Name = "Anchor silk";
local threads, resident;

// All thread endpoints and queries use landscape coordinates. Each spoke is
// anchored to the actual zoomed terrain, including irregular rock overhangs.
public func Spin(int size, bool acid)
{
	this.Visibility = VIS_None;
	threads = [];
	var anchors = [];
	for (var side in [-1,1])
		for (var i=0; i<5; ++i)
		{
			var x=(i-2)*34*side, y=0;
			while (!GBackSolid(x,y) && Abs(y)<130) y+=side;
			PushBack(anchors,[GetX()+x,GetY()+y]);
		}
	var center=[GetX(),GetY()];
	for (var i=0; i<10; ++i)
	{
		var a=anchors[i], b=anchors[(i+1)%10];
		Thread(center,a);
		for (var k in [35,68])
			Thread(PointAlong(a,k),PointAlong(b,k));
	}
	var start=PointAlong(anchors[0],65);
	for (var f=65;f>=0;f-=5)
	{
		start=PointAlong(anchors[0],f);
		var sx=start[0]-GetX(), sy=start[1]-GetY();
		if (!GBackSolid(sx,sy) && !GBackSolid(sx,sy+10) && !GBackSolid(sx,sy-10)) break;
	}
	resident=CreateObject(CaveWeaver,start[0]-GetX(),start[1]-GetY());
	resident->SetPosition(start[0],start[1]);
	resident->Nest(this,size,acid);
	AddTimer("Monitor",3);
}

private func PointAlong(array end, int percent)
{
	return [GetX()+(end[0]-GetX())*percent/100,GetY()+(end[1]-GetY())*percent/100];
}

private func Thread(array a,array b)
{
	var strand=CreateObject(SilkLine);
	strand->Stretch(a[0],a[1],b[0],b[1],580);
	strand->SetClrModulation(RGBa(219,239,249,168));
	PushBack(threads,{a=a,b=b,line=strand,hits=0});
}

// Project onto the finite segment, clamping at the two knots.
public func NearestThread(int x,int y)
{
	var nearest;
	for (var t in threads)
	{
		var dx=t.b[0]-t.a[0],dy=t.b[1]-t.a[1];
		var dot=(x-t.a[0])*dx+(y-t.a[1])*dy;
		var f=BoundBy(dot*1000/Max(1,dx*dx+dy*dy),0,1000);
		var px=t.a[0]+dx*f/1000,py=t.a[1]+dy*f/1000;
		var d=Distance(x,y,px,py);
		if (!nearest || d<nearest.dist) nearest={x=px,y=py,dist=d,thread=t};
	}
	return nearest;
}

public func OnWeb(int x,int y)
{
	var p=NearestThread(x,y);
	return p && p.dist<=7;
}

private func Sever(proplist t)
{
	t.line->RemoveObject();
	RemoveArrayValue(threads,t);
	if (resident) resident->CheckSupport();
	if (!GetLength(threads)) RemoveObject();
}

public func Slash(object crew,object sword,int swing)
{
	var dir=1;
	if (!crew->GetDir()) dir=-1;
	var hit=NearestThread(crew->GetX()+dir*10,crew->GetY());
	if (!hit || hit.dist>15) return;
	var t=hit.thread;
	if (t.sword==sword && t.swing==swing) return;
	t.sword=sword;
	t.swing=swing;
	if (resident) resident->Wake(crew);
	if (++t.hits>=2) Sever(t);
	else t.line->SetClrModulation(RGBa(230,184,146,110));
}

func Monitor()
{
	for (var crew in FindObjects(Find_OCF(OCF_CrewMember),Find_NoContainer(),Find_InRect(-85,-140,170,280)))
	{
		if (!OnWeb(crew->GetX(),crew->GetY())) continue;
		if (resident) resident->Wake(crew);
		if (crew.slash_until>FrameCounter()) continue;
		crew->SetXDir(crew->GetXDir(100)/3,100);
		if (crew->GetAction()=="Jump") crew->SetYDir(-1);
	}
	for (var flame in FindObjects(Find_OCF(OCF_OnFire),Find_InRect(-85,-140,170,280)))
	{
		var p=NearestThread(flame->GetX(),flame->GetY());
		if (p && p.dist<16) { Sever(p.thread); return; }
	}
}

func Destruction()
{
	for (var t in threads) if (t.line) t.line->RemoveObject();
}
