#include "IslandTestKit.h"
#include "IslandAlarms.h"
#include "IslandServices.h"

// Fires, with and without somebody who puts them out, and dengue, with and without spraying.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
namespace TideAlarm
{
static void Light(FSim& G,int Place){FTIFire F;F.Place=Place;G.S.Alarms.Fires.Add(F);}
static bool Hour(FSim& G){G.S.Weather=Sunny;return TideKit::Until(G,G.S.Day,(G.S.Minute/60+1)*60);}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFiresTest,"TideIsland.Simulation.AlarmsFire",TideKit::Flags)
bool FTideFiresTest::RunTest(const FString&)
{
    FSim Base;TideKit::Rich(Base,204);const int Shop=TideKit::Put(Base,Kitchen,{4,0});if(!TestTrue(TEXT("There is something that can burn"),Shop>0))return false;Base.Here().ById(Shop)->Level=2;
    {
        // Nobody comes: four hours, then it has to be built again from the ground.
        FSim G=Base;auto* B=G.Here().ById(Shop);TestNull(TEXT("There is no engine"),EngineFor(G,0,B->Cell));TideAlarm::Light(G,Shop);TestTrue(TEXT("It burns"),Burning(G,*B));
        for(int H=0;H<3;++H){TideAlarm::Hour(G);TestTrue(TEXT("It goes on burning"),Burning(G,*G.Here().ById(Shop)));}
        const int Booked=G.S.Today.Flow[Events];TideAlarm::Hour(G);B=G.Here().ById(Shop);
        TestTrue(TEXT("Burnt down after four hours"),!Burning(G,*B)&&G.S.Alarms.Burnt==1&&B->Level==1&&B->Hours>=4&&!B->Repair);TestTrue(TEXT("Which costs"),G.S.Today.Flow[Events]<=Booked-Plans[Kitchen].Cost*2/5);
        TideKit::Until(G,6);TestTrue(TEXT("And stands again some days later"),G.Here().ById(Shop)&&G.Here().ById(Shop)->Hours==0);TideKit::Sound(*this,G,TEXT("Burnt down"));
    }
    {
        // A staffed fire station near by: out after two hours, a repair instead of a ruin.
        FSim G=Base;const int House=TideKit::Put(G,FireHouse,{4,2});auto* Station=G.Here().ById(House);if(!TestTrue(TEXT("There is a fire station"),Station!=nullptr))return false;Station->Jobs=FMath::Max(1,Station->Jobs);
        const auto* B=G.Here().ById(Shop);TestTrue(TEXT("It is near enough"),EngineFor(G,0,B->Cell)==Station);TideAlarm::Light(G,Shop);
        TideAlarm::Hour(G);TestTrue(TEXT("They are there within the hour"),G.S.Alarms.Fires.Num()==1&&G.S.Alarms.Fires[0].Engine);TideAlarm::Hour(G);B=G.Here().ById(Shop);
        TestTrue(TEXT("Out after two"),!Burning(G,*B)&&G.S.Alarms.Burnt==0&&B->Level==2&&B->Repair&&B->Hours>0);TideKit::Until(G,3);TestTrue(TEXT("Open again soon"),G.Here().ById(Shop)->Ready());TideKit::Sound(*this,G,TEXT("Put out"));
        // Without people, or too far away, it might as well not be there.
        Station=G.Here().ById(House);const int Crew=Station->Jobs;Station->Jobs=0;TestNull(TEXT("Nobody on duty, nobody comes"),EngineFor(G,0,Station->Cell));Station->Jobs=FMath::Max(1,Crew);
        TestNotNull(TEXT("Eight blocks are fine"),EngineFor(G,0,Station->Cell+FIntPoint(8,0)));TestNull(TEXT("Nine are too many"),EngineFor(G,0,Station->Cell+FIntPoint(9,0)));Station->Level=2;TestNotNull(TEXT("A bigger one gets further"),EngineFor(G,0,Station->Cell+FIntPoint(10,0)));
    }
    {FSim G=Base;TideAlarm::Light(G,Shop);for(int H=0;H<2;++H){G.S.Weather=Showers;TideKit::Until(G,G.S.Day,(G.S.Minute/60+1)*60);}TestTrue(TEXT("Rain does it too"),G.S.Alarms.Fires.IsEmpty()&&G.S.Alarms.Burnt==0);}
    // Fire jumps to the house next door, but not when somebody holds a hose. Thirty tries each.
    int Jumped[2]={};
    for(int Way=0;Way<2;++Way)
    {
        FSim Row=Base;const FIntPoint At=Row.Here().ById(Shop)->Cell;for(const auto& Step:Cardinal)if(Row.Quote(Home,At+Step).Issue.IsEmpty())Row.Build(Home,At+Step,0,0);if(Way)TideKit::Put(Row,FireHouse,At+FIntPoint(0,3));TideKit::Finish(Row);
        for(auto& B:Row.Here().Places)if(B.Kind==FireHouse)B.Jobs=FMath::Max(1,B.Jobs);
        for(int Try=0;Try<30;++Try){FSim G=Row;G.S.Seed+=Try*7919;TideAlarm::Light(G,Shop);for(int H=0;H<3;++H){TideAlarm::Hour(G);Jumped[Way]+=G.S.Alarms.Fires.ContainsByPredicate([&](const auto& F){return F.Place!=Shop&&F.Hours==0;});}}
    }
    TestTrue(FString::Printf(TEXT("It jumped %d times without help and %d times with"),Jumped[0],Jumped[1]),Jumped[0]>=3&&Jumped[1]==0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideDengueTest,"TideIsland.Simulation.AlarmsDengue",TideKit::Flags)
bool FTideDengueTest::RunTest(const FString&)
{
    FSim G;TideKit::Rich(G,415);auto& Q=G.S.Alarms;TestFalse(TEXT("Nobody sprays against nothing"),Spray(G));
    Q.Fever=8;G.S.Treasury.Reserves=SprayCost-1;TestFalse(TEXT("Nor without dollars"),Spray(G));TestTrue(TEXT("Nothing has changed"),Q.Fever==8&&!Q.Sprayed&&G.S.Treasury.Reserves==SprayCost-1);
    G.S.Treasury.Reserves=1000;TestTrue(TEXT("The lorries go round"),Spray(G));TestEqual(TEXT("For their price"),G.S.Treasury.Reserves,1000-SprayCost);TestEqual(TEXT("Four days less"),Q.Fever,4);TestFalse(TEXT("Once is enough"),Spray(G));
    // Twelve towns, each with and without
    int Ill[2]={},Days[2]={};
    for(int Town=0;Town<12;++Town)for(int Way=0;Way<2;++Way)
    {
        FSim One;TideKit::Rich(One,415+Town*31);One.S.Alarms.Fever=8;if(Way)Spray(One);
        while(One.S.Alarms.Fever&&Days[Way]<999){if(!TideKit::Until(One,One.S.Day+1))break;++Days[Way];}Ill[Way]+=One.S.Alarms.FeverHit;if(!Town)TideKit::Sound(*this,One,TEXT("After the dengue"));
    }
    TestTrue(FString::Printf(TEXT("Over sooner: %d days, else %d"),Days[1],Days[0]),Days[0]==96&&Days[1]==48);TestTrue(FString::Printf(TEXT("Fewer are ill: %d, else %d"),Ill[1],Ill[0]),Ill[0]>30&&Ill[1]*3<Ill[0]);
    // The ill stay at home and get well again.
    G.StartGame(1,415,0);auto& L=G.Here();const int Id=L.People[0].Id;L.People[0].Sick=2;for(int Day=2;Day<=7;++Day)TideKit::Until(G,Day);TestTrue(TEXT("Everybody gets well"),!L.Person(Id)||L.Person(Id)->Sick==0);
    return true;
}
#endif
