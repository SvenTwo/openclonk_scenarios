static shuttle, impact, wreck, rescue, radio, elapsed, hinted;

func Initialize()
{
	SetSkyParallax(0,10,10);
	rescue = CreateObject(Goal_Script);
	rescue->SetMissionAccess("SpaceUndertow");
	rescue->SetName("Call for reinforcements");
	rescue->SetOverlayPicture(RescueRadio);
	rescue.Description = "Get the radio to open sky. Follow the passages past both crossings of the acid shaft. Cut silk with a sword or burn it away.";
	Cache(162,354,[Sword,Sword,Shovel,Shovel,Pickaxe,Club]);
	Cache(34,355,[Blunderbuss,LeadBullet,LeadBullet,LeadBullet,LeadBullet,Bread]);
	Cache(284,323,[Bread,Bow,Arrow,Arrow,Pickaxe]);
	Cache(178,249,[GrappleBow,GrappleBow,Bread,Loam,Loam]);
	Cache(43,224,[Sword,Bread,Firestone,Firestone,Loam]);
	Cache(153,173,[Bread,Bow,Arrow,Arrow,Dynamite]);
	Cache(343,134,[Loam,Loam,Loam,Loam,GrappleBow]);
	for (var nest in [[242,334,92,false],[321,310,104,false],[280,266,90,true],[216,254,120,false],[54,226,95,true],[64,190,110,false],[193,166,105,true],[277,149,130,false],[326,140,95,true]])
		CreateObject(WeaverWeb,nest[0]*8,nest[1]*8)->Spin(nest[2],nest[3]);
	ScheduleCall(nil, Scenario.Mist, 6, 0x7fffffff);
}

private func FloorAt(int x, int y)
{
	while (GBackSolid(x,y) && y>0) --y;
	while (!GBackSolid(x,y+1) && y<3199) ++y;
	return y;
}

private func Cache(int mx, int my, array items)
{
	var chest = CreateObjectAbove(Chest,mx*8,FloorAt(mx*8,my*8));
	for (var item in items) chest->CreateContents(item);
}

func InitializePlayer(int plr)
{
	var crew = GetPlayer(plr)->GetCrew(0);
	if (!crew) return;
	if (!radio)
	{
		radio=CreateObject(RescueRadio);
		crew->Collect(radio,true,crew.MaxContentsCount-1);
	}
	if (wreck) return Disembark(crew);
	if (!shuttle)
	{
		shuttle=CreateObject(MiningShip,2000,220,plr);
		shuttle->SetObjDrawTransform(-1000,0,0,0,1000,0);
		shuttle->SetGearStowed(true,true);
		shuttle->Sound("Library_FlightAudio::Thrust",{loop_count=1,volume=45});
		elapsed=0;
		ScheduleCall(nil,Scenario.Approach,1,250);
	}
	crew->Enter(shuttle);
	crew->SetCrewEnabled(false);
	MissionCamera->Lock(plr,790,0);
	GetPlayer(plr)->SetViewTarget(shuttle,true);
}

func Approach()
{
	// Frames 1-120: approach and impact. The left wall deflects the hull
	// at frame 205. The final 11 frames carry it into the ash pocket.
	var t=++elapsed;
	var x,y,roll;
	if (t<=120)
	{
		x=2000-10*t; y=220+3*t;
		if (t==92)
		{
			impact=CreateObject(AcidGlob,800,1140);
			impact->Launch(0,0,true);
			impact->SetObjDrawTransform(2600,0,0,0,2600);
		}
		if (impact) impact->SetPosition(800,1140-(t-92)*20);
		if (t==120)
		{
			impact->RemoveObject();
			shuttle->Sound("Library_FlightAudio::Thrust",{loop_count=-1});
			shuttle->Sound("Fire::BlastMetal");
			shuttle->CreateParticle("Smoke",0,0,PV_Random(-30,30),PV_Random(-30,30),40,
				{Prototype=Particles_Smoke(),R=155,G=230,B=30,Size=PV_Linear(18,62)},55);
		}
	}
	else
	{
		var f=t-120;
		x=800-180*Min(f,85)/85;
		y=580+f*f*2100/10000;
		roll=-f*6;
		if (f>=85)
		{
			if (f==85)
			{
				shuttle->Sound("Objects::Plane::PlaneCrash");
				shuttle->CreateParticle("Dust",-40,4,PV_Random(5,25),PV_Random(-15,15),32,
					{Prototype=Particles_Dust(),Size=PV_Linear(6,24)},28);
			}
			x=620+(f-85)*200/34;
			y=2097+(f-85)*187/10;
			roll=-510+(f-85)*11;
			if (f>119) x=820+(f-119)*28;
		}
		shuttle->CreateParticle("Smoke",25,0,PV_Random(-5,5),-10,34,Particles_Smoke(),6);
	}
	shuttle->SetSpeed(0,0);
	shuttle->SetPosition(x,y);
	if (t<120) shuttle->FireBoosters(65,10,-1);
	for (var i=0; i<GetPlayerCount(); ++i) GetPlayer(GetPlayerByIndex(i))->SetViewTarget(shuttle,true);
	shuttle.MeshTransformation=Trans_Rotate(roll,0,0,1);
	if (t<250) return;
	wreck=CreateObject(ShuttleWreck,1130,FloorAt(1130,2800)-20);
	wreck->Sound("Objects::Plane::PlaneCrash");
	wreck->CreateParticle("Smoke",0,15,PV_Random(-35,35),PV_Random(-25,-3),60,Particles_Smoke(),60);
	for (var item in [Bread,Bread,Bread,Bread,Dynamite,Dynamite,DynamiteBox]) wreck->CreateContents(item);
	for (var crew in FindObjects(Find_Container(shuttle),Find_OCF(OCF_CrewMember))) Disembark(crew);
	shuttle->RemoveObject();
	ScheduleCall(nil,Scenario.Geyser,113,0x7fffffff);
	ScheduleCall(nil,Scenario.FirstCall,94);
}

private func Disembark(object crew)
{
	if (crew->Contained()) crew->Exit();
	crew->SetPosition(1180+18*crew->GetOwner(),wreck->GetY());
	crew->SetCrewEnabled(true);
	var plr=crew->GetOwner();
	GetPlayer(plr)->SetCursor(crew);
	GetPlayer(plr)->SetViewTarget(crew,true);
	MissionCamera->Surface(plr);
	SetPlayerZoomByViewRange(plr,500,0,PLRZOOM_Set | PLRZOOM_Direct);
	if (radio && radio->Contained()==crew)
		crew->Message("We're stranded! Radio the fleet for reinforcements.");
}

func FirstCall()
{
	if (radio && radio->Contained() && radio->Contained()->GetAlive()) radio->ControlUse(radio->Contained(),0,0);
}

func Transmit(object crew)
{
	if (!GBackSky(crew->GetX(),crew->GetY()))
		return crew->Message("No signal down here. We need to get higher!");
	crew->Message("Fleet, do you copy? ... Rescue ship inbound!");
	rescue->Fulfill();
}

func Geyser()
{
	var glob=CreateObject(AcidGlob,RandomX(760,840),3000);
	glob->Sound("Fire::BlastLiquid*");
	glob->Launch(0,-RandomX(264,285));
}

func Mist()
{
	for (var band in [[1600,740,1600,77],[800,1690,205,64],[800,1200,205,65]])
	{
		var x=band[0],y=band[1],w=band[2],h=band[3];
		CreateParticle("Smoke",PV_Random(x-w,x+w),PV_Random(y-h,y+h),PV_Random(-6,6),PV_Random(-2,2),110,
			{Prototype=Particles_Smoke(),R=132,G=166,B=81,Alpha=PV_KeyFrames(0,0,0,200,195,750,190,1000,0),Size=PV_Random(85,165)},w/22);
		for (var crew in FindObjects(Find_OCF(OCF_CrewMember),Find_NoContainer(),Find_InRect(x-w,y-h,2*w,2*h)))
			crew->DoEnergy(-6);
	}
	if (!wreck || hinted) return;
	for (var crew in FindObjects(Find_OCF(OCF_CrewMember),Find_NoContainer(),Find_InRect(2650,780,550,190)))
		if (GBackSky(crew->GetX(),crew->GetY()))
		{
			hinted=true;
			CustomMessage("Open sky! Use the rescue radio now.",crew);
			break;
		}
}
