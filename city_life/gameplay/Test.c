// Added only to an isolated copy by test_gameplay.py.
func CityTest(int plr)
{
    var crew=GetCrew(plr);
    if(GetLength(city_plots)!=4 || GetLength(city_castles)!=12) FatalError("City layout mismatch");
    for(var item in FindObjects(Find_Container(crew))) item->RemoveObject();
    crew->SetPosition(city_merchant->GetX(),city_merchant->GetY());
    for(var def in [Ruby,Amethyst,Ore,Nugget,Coal]) crew->CreateContents(def);
    if(CitySell(crew)!=30 || CitySell(crew)!=0) FatalError("Sale totals or repeat sale incorrect");
    var coins=FindObjects(Find_ID(Nugget)); var count=0;
    for(var coin in coins) if(coin.city_currency) {++count;coin->Enter(crew);}
    if(count!=30 || GetWealth(plr)!=30) FatalError("Currency collection incorrect");
    var castle=city_castles[0];
    for(var guard in city_guards) if(guard.city_castle==castle) guard->DoEnergy(-10000);
    if(!castle.cleared || castle.remaining!=0) FatalError("Castle death callback failed");
    count=0;for(var coin in FindObjects(Find_ID(Nugget))) if(coin.city_currency) ++count;
    if(count!=20) FatalError("Castle payout incorrect");
    var defs=[WoodenCabin,Windmill,ToolsWorkshop];
    for(var i=0;i<3;++i)
    {
        var plot=city_plots[i];
        var building=CreateObjectAbove(defs[i],plot.x+110,plot.y,plr);
        if(!OnConstructionFinished(building,plr)) FatalError("Construction callback rejected");
        if(OnConstructionFinished(building,plr)) FatalError("Repeated construction accepted");
    }
    ScheduleCall(nil,Scenario.CityTestFinish,60,1);
    Log("CITY_TEST_TRANSACTIONS_PASSED");
}
func CityTestFinish()
{
    for(var i=0;i<3;++i) if(!city_plots[i].sold) { for(var buyer in FindObjects(Find_ID(Clonk))) if(GetEffect("CityBuyer",buyer)) Log("BUYER_POS %d %d",buyer->GetX(),buyer->GetY()); FatalError(Format("Buyer %d did not arrive or pay",i)); }
    Log("CITY_TEST_ALL_PASSED");
}
