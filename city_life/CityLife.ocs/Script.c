func Initialize()
{
    CityInit();
    if (LandscapeWidth() != 12000 || LandscapeHeight() != 2400)
        FatalError("OCWORLD landscape dimensions mismatch");
    if (ObjectCount(Find_ID(Time)) < 1) FatalError("OCWORLD missing Time");
    if (GetMaterial(11118, 490) != Material("Tunnel")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(11870, 1054) != Material("Earth")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(7994, 1314) != Material("Rock")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(8238, 1642) != Material("Ore")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(11590, 1474) != Material("Gold")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(146, 1934) != Material("Sand")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(4306, 1742) != Material("Coal")) FatalError("OCWORLD terrain material mismatch");
    if (GetMaterial(3566, 2002) != Material("Granite")) FatalError("OCWORLD terrain material mismatch");

    Log("OCWORLD_TERRAIN_VERIFIED");
    Log("OCWORLD_WORLD_READY: 12000x2400");
    ScheduleCall(nil, Scenario.CheckWorldSurvival, 45, 1);
    return true;
}

func InitializePlayer(int plr)
{
    var crew = GetCrew(plr, 0);
    if (!crew) FatalError("OCWORLD requires a player crew");
    if (GBackSolid(1850, 1050)) FatalError("OCWORLD spawn is inside solid terrain");
    crew->SetPosition(1850, 1050);
    crew->CreateContents(Shovel);
    CityPlayer(plr,crew);
    SetFoW(false, plr);
    SetPlayerZoomByViewRange(plr, 600, nil, PLRZOOM_Direct);
    Log("OCWORLD_PLAYER_READY: %d", plr);
    return true;
}

func CheckWorldSurvival()
{
    Log("OCWORLD_SURVIVORS: Time initial=1 actual=%d", ObjectCount(Find_ID(Time)));
    for (var record in g_ocworld_instances)
        if (record[2] && !record[1]) FatalError(Format("OCWORLD object did not survive: %s", record[0]));
    Log("OCWORLD_SURVIVAL_VERIFIED");
    return true;
}

static city_merchant, city_plots, city_castles, city_guards;

func CityFloor(int x, int start)
{
    var y=Max(0,start);
    while(y<LandscapeHeight()-4 && !GBackSolid(x,y)) ++y;
    return y;
}

func CityInit()
{
    city_plots=CityPlotData(); city_castles=CityCastleData(); city_guards=[];
    city_merchant=CreateObjectAbove(Clonk,1870,CityFloor(1870,1000),NO_OWNER);
    city_merchant->SetName("Businessman - ore buyer");
    city_merchant->SetColor(RGB(40,80,110));
    city_merchant->MakeInvincible();
    city_merchant->SetDialogue("CityMerchant",true);
    for(var plot in city_plots)
    {
        var chest=CreateObjectAbove(Chest,plot.x+30,CityFloor(plot.x+30,plot.y-80),NO_OWNER);
        chest->SetName("Building supplies - hammer, wood, rock and metal");
        chest->CreateContents(Hammer);chest->CreateContents(Wood,80);chest->CreateContents(Rock,60);chest->CreateContents(Metal,40);
        plot.chest=chest;plot.sold=false;
    }
    for(var castle in city_castles)
    {
        var count=castle.reward/10;
        castle.remaining=count;castle.cleared=false;
        for(var i=0;i<count;++i)
        {
            var x=castle.x+castle.w/2+(i-count/2)*24;
            var guard=CreateObjectAbove(Clonk,x,castle.floor-12,NO_OWNER);
            guard->SetName(Format("%s guard",castle.name));guard->SetColor(RGB(170,50,40));
            guard->CreateContents(Sword);guard->CreateContents(Shield);
            guard.city_reward=castle.reward/count;guard.city_castle=castle;guard.city_paid=false;
            AI->AddAI(guard);AI->SetHome(guard,x,castle.floor-20,DIR_Left);
            AI->SetGuardRange(guard,castle.x-100,castle.floor-160,castle.w+200,220);
            AI->SetMaxAggroDistance(guard,450);
            PushBack(city_guards,guard);
        }
    }
    GUI_Controller->ShowWealth();
    Log("CITY_JOBS_READY: plots=%d castles=%d guards=%d",GetLength(city_plots),GetLength(city_castles),GetLength(city_guards));
    return true;
}

func CityPlayer(int plr, object crew)
{
    crew->CreateContents(Pickaxe);crew->CreateContents(Hammer);crew->CreateContents(Sword);crew->CreateContents(GrappleBow);
    for(var plan in [WoodenCabin,Windmill,ToolsWorkshop]) SetPlrKnowledge(plr,plan);
    CustomMessage("City Life: mine with the pickaxe; sell carried resources to the businessman near the coast. Build on the four open plots with a hammer. Cabin: 20 pieces / 10 gold; windmill: 50 / 40; workshop: 70 / 60. Red castle guards drop gold.",crew,plr);
}

func CityPrice(object item)
{
    if(!item || item.city_currency)return 0;
    var def=item->GetID();
    if(def==Ruby || def==Amethyst)return 10;
    if(def==Ore)return 3;
    if(def==Nugget)return 5;
    if(def==Coal)return 2;
    return 0;
}

func CityDropGold(int amount,int x,int y,int recipient)
{
    for(var i=0;i<amount;++i)
    {
        var coin=CreateObject(Nugget,x+RandomX(-8,8),y-14,NO_OWNER);
        coin.city_currency=1;coin.city_recipient=recipient;coin->SetName("Gold coin (1)");
        coin->SetXDir(RandomX(-8,8));coin->SetYDir(RandomX(-12,-5));
    }
    return amount;
}

func CitySell(object crew)
{
    if(!crew || !crew->GetAlive() || !city_merchant || Distance(crew->GetX(),crew->GetY(),city_merchant->GetX(),city_merchant->GetY())>100)return 0;
    var amount=0;
    for(var item in FindObjects(Find_Container(crew)))
    {
        var price=CityPrice(item);
        if(price){amount+=price;item->RemoveObject();}
    }
    if(amount)CityDropGold(amount,city_merchant->GetX(),city_merchant->GetY(),crew->GetOwner());
    return amount;
}

func OnClonkDeath(object clonk,int killer)
{
    if(!clonk || !clonk.city_castle || clonk.city_paid)return;
    clonk.city_paid=true;
    CityDropGold(clonk.city_reward,clonk->GetX(),clonk->GetY(),killer);
    var castle=clonk.city_castle;
    --castle.remaining;
    if(!castle.remaining){castle.cleared=true;Log("CITY_CASTLE_CLEARED: %s total=%d",castle.name,castle.reward);}
}

func OnConstructionFinished(object building,int plr)
{
    if(!building || building.city_sale_pending || building.city_sold || building->GetCon()<100)return false;
    var def=building->GetID(),pieces=0,reward=0;
    if(def==WoodenCabin){pieces=20;reward=10;}
    if(def==Windmill){pieces=50;reward=40;}
    if(def==ToolsWorkshop){pieces=70;reward=60;}
    if(!reward || plr==NO_OWNER)return false;
    for(var plot in city_plots)
    {
        if(plot.sold || plot.pending || building->GetX()-building->GetDefWidth()/2<plot.x || building->GetX()+building->GetDefWidth()/2>plot.x+plot.w || Abs(building->GetY()-plot.y)>160)continue;
        building.city_sale_pending=true;plot.pending=true;
        var arrival_x=Min(plot.x+plot.w-12,building->GetX()+building->GetDefWidth()/2+100);
        var buyer=CreateObjectAbove(Clonk,arrival_x,CityFloor(arrival_x,plot.y-80),NO_OWNER);
        buyer->SetName(Format("Building buyer - %d gold",reward));buyer->SetColor(RGB(70,145,75));buyer->MakeInvincible();
        var fx=AddEffect("CityBuyer",buyer,100,10);
        fx.building=building;fx.plot=plot;fx.reward=reward;fx.player=plr;fx.pieces=pieces;
        buyer->SetCommand("MoveTo",nil,building->GetX()+building->GetDefWidth()/2+20,plot.y-10);
        return true;
    }
    return false;
}

global func FxCityBuyerTimer(object buyer,proplist fx,int time)
{
    return GameCall("CityBuyerTick",buyer,fx,time);
}

func CityBuyerTick(object buyer,proplist fx,int time)
{
    if(!fx.building){fx.plot.pending=false;buyer->RemoveObject();return FX_Execute_Kill;}
    if(Abs(buyer->GetX()-fx.building->GetX())>fx.building->GetDefWidth()/2+50 || Abs(buyer->GetY()-fx.plot.y)>80)return FX_OK;
    if(fx.plot.sold || fx.building.city_sold)return FX_Execute_Kill;
    fx.plot.sold=true;fx.plot.pending=false;fx.building.city_sold=true;fx.building.city_sale_pending=false;
    CityDropGold(fx.reward,buyer->GetX(),buyer->GetY(),fx.player);
    buyer->SetName("Happy homeowner - paid");
    Log("CITY_BUILDING_SOLD: pieces=%d reward=%d",fx.pieces,fx.reward);
    return FX_Execute_Kill;
}

func CityPlotData() { return [{x=3390,y=1278,w=440},{x=5510,y=1219,w=430},{x=7900,y=1140,w=500},{x=9210,y=1092,w=560}]; }
func CityCastleData() { return [{x=2100,floor=1310,w=200,name="C01 / Small castle",reward=20},{x=2540,floor=1304,w=280,name="C02 / Small castle",reward=20},{x=2940,floor=1293,w=310,name="C03 / Medium castle",reward=30},{x=3920,floor=1270,w=520,name="C05 / Large castle",reward=50},{x=4660,floor=1258,w=240,name="C06 / Small castle",reward=20},{x=5050,floor=1238,w=400,name="C07 / Medium castle",reward=30},{x=6020,floor=1209,w=600,name="C09 / Large castle",reward=50},{x=6870,floor=1186,w=240,name="C10 / Small castle",reward=20},{x=7310,floor=1159,w=420,name="C11 / Medium castle",reward=30},{x=8470,floor=1125,w=650,name="C13 / Large castle",reward=50},{x=9850,floor=1080,w=500,name="C15 / Medium castle",reward=30},{x=11000,floor=1033,w=820,name="C16 / Grand citadel",reward=50}]; }
