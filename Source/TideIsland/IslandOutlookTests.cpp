#include "IslandEconomics.h"
#include "IslandOutlook.h"
#include "IslandModules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace TideOutlook
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;
// A town that makes nearly everything, with goods in the warehouse and nobody short of work.
static void Works(Tide::FSim& G,int Seed)
{
    using namespace Tide;
    G.StartGame(1,Seed,0);G.OpenAll=true;G.Change(Grants,40000);G.S.Chapter=StoryCount;
    auto& L=G.Here();
    for(int Kind:{Apt,Apt,Home,Well,Well,Wind,Wind,Warehouse,Mill,Coop,Ranch,Creamery,Loom,Workshop,Greenhouse,Hive,Farm})
    {
        FIntPoint Best(-99,-99);int Far=MAX_int32;
        for(int X=-10;X<=20;++X)for(int Y=-16;Y<=16;++Y){const FIntPoint At(X,Y);if(!G.Quote(Kind,At,true).Valid())continue;const int D=Range(At,FIntPoint(2,0));if(D<Far){Far=D;Best=At;}}
        if(Best.X>-90)G.Build(Kind,Best,0,0);
    }
    for(auto& B:L.Places)B.Hours=0;
    G.Rebuild(L);
    for(int I=0;I<14;++I)for(const auto& B:L.Places)if(IsHome(B.Kind)&&L.Occupants(B.Id)<B.Capacity()){G.AddImmigrant(L,B.Id,24+I);break;}
    G.Assign(L);G.Utilities(L);
    for(int I:{Grain,Milk,Cotton,Timber,Flour})L.Stocks[I]=20;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideOutlookRunsTest,"TideIsland.Simulation.OutlookBatches",TideOutlook::Flags)
bool FTideOutlookRunsTest::RunTest(const FString&)
{
    using namespace Tide;
    int Checked=0,Held=0;
    for(int Seed:{41,77})
    {
        FSim G;TideOutlook::Works(G,Seed);
        for(int Step=0;Step<6*16;++Step)
        {
            const int Next=G.S.Minute/60+1;
            // Now and then the store is empty and there are no dollars to order from abroad, so that some of them stand still.
            if(Step%7==0){const bool Bare=Step%2!=0;for(int I:{Grain,Milk,Cotton,Timber})G.Here().Stocks[I]=Bare?0:20;G.S.Treasury.Reserves=Bare?0:4000;}
            TMap<int,FRunPlan> Said;
            for(const auto& B:G.Here().Places)if(Makes(B.Kind))if(const auto Plan=PlanRun(G,G.Here(),B);Plan.Today&&Plan.Hour==Next)Said.Add(B.Id,Plan);
            G.Progress(60-G.S.Minute%60);G.S.Event=-1;
            for(const auto& Pair:Said)
            {
                const auto* B=G.Here().ById(Pair.Key);if(!B)continue;
                TestEqual(FString::Printf(TEXT("%s on day %d does what the panel says"),Plans[B->Kind].Label,G.S.Day),B->Output,Pair.Value.Qty());
                ++Checked;Held+=Pair.Value.Hold!=EHold::None;
            }
        }
    }
    TestTrue(TEXT("Plenty of batches were compared"),Checked>60);
    TestTrue(TEXT("Some of them had a reason not to run"),Held>0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideOutlookSitesTest,"TideIsland.Simulation.OutlookBuildingSites",TideOutlook::Flags)
bool FTideOutlookSitesTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim G;G.StartGame(1,19,0);G.OpenAll=true;G.Change(Grants,40000);
    TArray<int> Sites;int Priority=0;
    for(int Kind:{Apt,Mill,Bakery,Well,Home,Garden})
        for(int X=6;X<=18;++X)
        {
            bool Put=false;
            for(int Y=-14;Y<=14&&!Put;++Y)if(G.Quote(Kind,{X,Y}).Valid()&&G.Build(Kind,{X,Y},0,0)){auto& B=G.Here().Places.Last();B.Priority=Priority++%3;Sites.Add(B.Id);Put=true;}
            if(Put)break;
        }
    if(Sites.Num()<4)for(int Kind:{Home,Garden,Lamp,Home,Well})for(int I=0;I<FMap::Size;++I)if(G.Quote(Kind,FMap::Coords(I)).Valid()&&G.Build(Kind,FMap::Coords(I),0,0)){Sites.Add(G.Here().Places.Last().Id);break;}
    TestTrue(TEXT("Several sites compete for the crews"),Sites.Num()>Crews(G,G.Here()));
    TMap<int,FSiteEnd> Said;for(int Id:Sites)Said.Add(Id,DoneAt(G,G.Here(),Id));
    for(int Step=0;Step<200;++Step)
    {
        const int Day=G.S.Day,Hour=G.S.Minute/60+1;
        G.Progress(60);G.S.Event=-1;
        for(int I=Sites.Num()-1;I>=0;--I)if(const auto* B=G.Here().ById(Sites[I]);B&&!B->Hours)
        {
            const auto& End=Said[Sites[I]];
            TestEqual(FString::Printf(TEXT("%s is finished on the day it was promised"),Plans[B->Kind].Label),End.Day,Day);
            TestEqual(FString::Printf(TEXT("%s is finished at the hour it was promised"),Plans[B->Kind].Label),End.Hour,Hour);
            Sites.RemoveAt(I);
        }
        if(Sites.IsEmpty())break;
    }
    TestEqual(TEXT("Every site was finished"),Sites.Num(),0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideOutlookMoneyTest,"TideIsland.Simulation.OutlookRentWaterRubbish",TideOutlook::Flags)
bool FTideOutlookMoneyTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim G;TideOutlook::Works(G,63);StateRuns(G);auto& L=G.Here();
    for(int Day=0;Day<3;++Day)
    {
        G.Progress(Dusk-G.S.Minute-1);G.S.Event=-1;
        int Rent=0;for(auto& R:L.People){R.Balance=FMath::Max(R.Balance,200);Rent+=RentOf(L,R);}
        G.Utilities(L);
        int Water=L.People.Num()+L.Visitors;for(const auto& B:L.Places)Water+=WaterUse(G,B);
        TestEqual(TEXT("Water adds up"),Water,L.Used);
        const auto Dirt=RubbishToday(G,L);const int Before=L.Waste;G.S.Debt=1500;const auto Late=Tonight(G);const auto Soon=G.S.Today.Flow; // what the day has brought before the books close
        G.Progress(1);
        const auto& Books=G.S.History[0].Flow;
        TestEqual(TEXT("Wages are paid as announced"),Soon[Payroll]-Books[Payroll],Late.Wages);TestEqual(TEXT("Upkeep is paid as announced"),Soon[Upkeep]-Books[Upkeep],Late.Upkeep);
        TestEqual(TEXT("Interest is charged as announced"),-Books[Interest],Late.Interest);TestEqual(TEXT("Our share of the tickets"),Books[Guests]-Soon[Guests],Late.Tickets);TestEqual(TEXT("Rent and taxes as announced"),Books[Lease]-Soon[Lease]+Books[Taxes]-Soon[Taxes],Late.Rent);
        TestEqual(TEXT("The rent comes in as promised"),Books[Lease]-Soon[Lease],Rent);
        TestEqual(TEXT("The rubbish adds up"),L.Waste,FMath::Clamp(Before+Dirt.Piles(),0,100));
    }
    // The panel of the waterworks names everybody who drinks, whatever is built.
    for(int Kind=0;Kind<CountKinds;++Kind)if(Kind!=Hall)
    {
        FSim One=G;auto& There=One.Here();const int Id=One.Add(There,Kind,{2,-2}).Id;One.Rebuild(There);There.ById(Id)->Hours=0;One.Utilities(There);
        int Sum=There.People.Num()+There.Visitors;for(const auto& B:There.Places)Sum+=WaterUse(One,B);TestEqual(FString(TEXT("Water adds up with "))+Plans[Kind].Label,Sum,There.Used);
    }
    // A building that is good or bad for the street moves the price of the lots around it by what the panel says.
    for(int Kind=0;Kind<CountKinds;++Kind)if(Kind!=Hall)
    {
        const auto* Home_=L.Places.FindByPredicate([](const auto& B){return B.Kind==Tide::Home;});if(!Home_)break;
        FTILand Copy=L;Copy.Clean=60;Copy.Places.RemoveAll([&](const auto& B){return B.Id!=Home_->Id;});const FIntPoint At=Home_->Cell;const int Plain=Copy.Value(At);
        auto& B=Copy.Places.AddDefaulted_GetRef();B.Id=9999;B.Kind=Kind;B.Cell=At+FIntPoint(1,1);
        TestEqual(FString::Printf(TEXT("%s next door"),Plans[Kind].Label),Copy.Value(At)-Plain,Nudge(Kind));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideOutlookSpareTest,"TideIsland.Simulation.OutlookSpareGoods",TideOutlook::Flags)
bool FTideOutlookSpareTest::RunTest(const FString&)
{
    // Selling what nobody needs must not stop a factory.
    using namespace Tide;
    FSim G;TideOutlook::Works(G,87);G.Progress(24*60);G.S.Event=-1;auto& L=G.Here();
    for(int I=0;I<GrainSeed;++I)L.Stocks[I]=0;
    for(int I:{Grain,Milk,Cotton,Timber})L.Stocks[I]=60;
    L.Stocks[Cloth]=20;L.Stocks[Shell]=9;
    int Sold=0;
    for(int I=0;I<GrainSeed;++I){const int Spare=L.Stocks[I]-KeepBack(G,L,I);if(Spare>0){TestTrue(TEXT("The spare goods can be sold"),G.Sell(I,Spare,true));++Sold;}}
    TestTrue(TEXT("There was something to spare"),Sold>=3);
    for(const auto& B:L.Places)if(Makes(B.Kind)&&B.Jobs)if(const auto Plan=PlanRun(G,L,B);Plan.Recipe>=0&&Recipes[Plan.Recipe].A!=Flour&&L.Stocks[Recipes[Plan.Recipe].A]>0)
        TestTrue(FString::Printf(TEXT("%s has enough for three full days"),Plans[B.Kind].Label),L.Stocks[Recipes[Plan.Recipe].A]>=FMath::Min(60,Recipes[Plan.Recipe].NA*Plan.Most*3));
    return true;
}
#endif
