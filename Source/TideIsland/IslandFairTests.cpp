#include "IslandFestival.h"
#include "IslandFestivalSite.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandVisitors.h"
#include "Misc/AutomationTest.h"

// The festivals have to find room in every town, and no shop may lose a customer because of them.
#if WITH_DEV_AUTOMATION_TESTS
namespace TideFair
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;
using namespace Tide;
// Size: how many buildings somebody has put next to each other around the first street.
static void Town(FSim& G,int Seed,int Size)
{
    G.StartGame(1,Seed,0);G.OpenAll=true;G.Change(Grants,400000);G.S.Chapter=StoryCount;G.S.Fame=70;auto& L=G.Here();
    static const int Kinds[]={Kitchen,Station,Inn,Cafe,Well,Wind,Home,JuiceBar,Toilet,Apt,Bakery,Fountain,GiftShop,Hotel,Recycle,Garden,Barbecue,Beach,ParcelStation,Well,Wind,Home,Apt,PhotoSign};
    for(int I=0;I<Size;++I)
    {
        const int Kind=Kinds[I%int(UE_ARRAY_COUNT(Kinds))];FIntPoint Best(-99,-99);int Far=MAX_int32;
        for(int X=-10;X<=22;++X)for(int Y=-18;Y<=18;++Y){const FIntPoint At(X,Y);if(!G.Quote(Kind,At,true).Valid())continue;const int D=Range(At,FIntPoint(2,0));if(D<Far){Far=D;Best=At;}}
        if(Best.X>-90)G.Build(Kind,Best,0,I%4);
    }
    for(auto& B:L.Places)B.Hours=0;
    G.Rebuild(L);G.Assign(L);G.Utilities(L);
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFestivalDaysTest,"TideIsland.World.FestivalDays",TideFair::Flags)
bool FTideFestivalDaysTest::RunTest(const FString&)
{
    using namespace Tide;using namespace Tide::Fest;
    for(int F=0;F<CountFestivals;++F)for(int Year=0;Year<3;++Year)
    {
        const int From=Festivals[F].From+Year*SeasonDays*4,Until=Festivals[F].Until+Year*SeasonDays*4;const FString Name=FString::Printf(TEXT("%s, year %d: "),Festivals[F].Name,Year+1);
        if(From>1)
        {
            TestEqual(Name+TEXT("nobody sets anything up before three"),When(From-1,SetUpFrom-1).Phase==SetUp,false);
            const auto Eve=When(From-1,SetUpFrom);TestTrue(Name+TEXT("they set it up the evening before"),Eve.Festival==F&&Eve.Phase==SetUp&&Eve.Nth==0);
        }
        for(int Day=From;Day<=Until;++Day)for(int Minute:{360,720,1300})
        {
            const auto Now=When(Day,Minute);TestTrue(Name+TEXT("it is on"),Now.Festival==F&&Now.Phase==Open);
            TestEqual(Name+TEXT("the days are counted"),Now.Nth,Day-From+1);TestEqual(Name+TEXT("the last day is the last"),Now.Last(),Day==Until);
        }
        const auto After=When(Until+1,OverUntil-1);TestTrue(Name+TEXT("somebody sweeps up the morning after"),After.Festival==F&&After.Phase==Over);
        TestTrue(Name+TEXT("and then it is gone"),When(Until+1,OverUntil).Phase==Quiet);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFestivalGroundTest,"TideIsland.World.FestivalGround",TideFair::Flags)
bool FTideFestivalGroundTest::RunTest(const FString&)
{
    using namespace Tide;using namespace Tide::Fest;
    for(int Seed:{487,41,77})for(int Size:{0,14,60})
    {
        FSim G;TideFair::Town(G,Seed,Size);const auto& L=G.S.Lands[0];
        for(int F=0;F<CountFestivals;++F)
        {
            const FString Name=FString::Printf(TEXT("%s, town %d with %d buildings: "),Festivals[F].Name,Seed,Size);
            if(OnBeach(F))
            {
                const auto& Sea=Waterside(G,F);
                for(double X:{-1.,1.})for(double Y:{-.4,.4}){const FVector Q=Sea.Stage(FVector2D(X,Y));TestTrue(Name+TEXT("the stage is on the water"),Coast(0,FVector2D(Q.X,Q.Y)/Unit)<0);}
                for(double Y:{-400.,0.,400.})TestTrue(Name+TEXT("the audience is on dry land"),Coast(0,Sea.Shore.Tile(300,Y))>0);
                for(const auto& B:L.Places)TestTrue(Name+TEXT("nobody dances in a building"),FVector2D::Distance(Pt(B.Cell),Sea.Shore.Tile(300,0))>1.2);
                const auto Path=Trail(G,F);for(const auto& Q:Path)TestTrue(Name+TEXT("the way there runs over grass"),Clear(G,Q,.02,false));
            }
            if(OnLawn(F))
            {
                const auto& Green=Lawn(G,F);if(!Green.Wide)continue;
                for(double X=-Green.Deep*250.+20;X<Green.Deep*250.;X+=60)for(double Y=-Green.Wide*250.+20;Y<Green.Wide*250.;Y+=60)
                    if(const auto* B=L.At(Cell(Green.Tile(X,Y)))){AddError(Name+FString::Printf(TEXT("a %s stands on the lawn"),Plans[B->Kind].Label));break;}
            }
        }
    }
    // The survey is expensive. The dice roll all day long and must not start it again.
    FSim A,B;TideFair::Town(A,487,0);TideFair::Town(B,487,40);
    const FVector2D SeaA=Waterside(A,MusicFest).Shore.At,GreenA=Lawn(A,BeerFest).Mid,SeaB=Waterside(B,MusicFest).Shore.At,GreenB=Lawn(B,BeerFest).Mid;
    Waterside(A,MusicFest);const int Before=Surveys;for(int I=0;I<200;++I){A.Roll(10);Waterside(A,MusicFest);FVector2D Spot;Stroll(A,I,FIntPoint(2,1),200,Spot);}
    TestEqual(TEXT("Rolling the dice does not survey the town again"),Surveys,Before);
    for(int I=0;I<3;++I)
    {
        TestTrue(TEXT("Two towns do not mix up their beaches"),Waterside(A,MusicFest).Shore.At.Equals(SeaA)&&Waterside(B,MusicFest).Shore.At.Equals(SeaB));
        TestTrue(TEXT("Two towns do not mix up their lawns"),Lawn(A,BeerFest).Mid.Equals(GreenA)&&Lawn(B,BeerFest).Mid.Equals(GreenB));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFestivalWalkTest,"TideIsland.Simulation.FestivalWalk",TideFair::Flags)
bool FTideFestivalWalkTest::RunTest(const FString&)
{
    using namespace Tide;using namespace Tide::Fest;
    FSim G;TideFair::Town(G,487,24);const auto& M=G.Maps[0];
    const FIntPoint Street=M.Approach(FestivalGround(G),FIntPoint(2,1));
    for(const auto& Q:{TPair<int,int>(MusicFest,19*60),TPair<int,int>(BeerFest,13*60)})
    {
        G.S.Day=Festivals[Q.Key].From;G.S.Minute=Q.Value;G.S.Weather=Sunny;int Went=0;FVector2D Spot;const FString Name=FString(Festivals[Q.Key].Name)+TEXT(": ");
        for(int Who=1;Who<=60;++Who)
        {
            TestFalse(Name+TEXT("nobody who is getting hungry walks off"),Stroll(G,Who,Street,0,Spot));
            if(!Stroll(G,Who,Street,200,Spot))continue;
            const FIntPoint To=Cell(Spot);TestTrue(Name+TEXT("there is a way there"),M.Walk(To)&&M.Flow(To)[FMap::Id(Street)]!=MAX_uint16);
            const auto* Lot=G.S.Lands[0].At(To);TestTrue(Name+TEXT("nobody stands on a lot"),!Lot||IsRoad(Lot->Kind));
            Went+=FVector2D::Distance(Spot,Pt(Street))>1.;
            // Time is up: they are next to a street already, or they walk towards one.
            auto Away=[&](FVector2D Q){double Near=1e9;for(const auto& B:G.S.Lands[0].Places)if(IsRoad(B.Kind))Near=FMath::Min(Near,FVector2D::Distance(Q,Pt(B.Cell)));return Near;};
            FVector2D Home;const bool Turned=Stroll(G,Who,To,0,Home);
            TestTrue(Name+TEXT("whoever is far from the street turns back in time"),Turned||Away(Pt(To))<2.8);if(Turned)TestTrue(Name+TEXT("and walks towards it"),Away(Home)<Away(Pt(To)));
        }
        TestTrue(Name+TEXT("people with time walk over"),Went>30);
        G.S.Weather=Gale;TestFalse(Name+TEXT("nobody goes in a gale"),Stroll(G,3,Street,200,Spot));G.S.Weather=Sunny;
        G.S.Day=Festivals[Q.Key].Until+1;TestFalse(Name+TEXT("nobody goes when it is over"),Stroll(G,3,Street,200,Spot));
    }
    // The same days with and without the walk. One guest here or there is chance, a trend is not.
    double Served=0,Mood=0;int Pairs=0;
    for(int Seed=0;Seed<16;++Seed)
    {
        double Count[2]={},Sum[2]={},Heads[2]={};
        for(int On=0;On<2;++On)
        {
            Strolling=On==1;FSim R;TideFair::Town(R,500+Seed,24);R.S.Day=Festivals[BeerFest].From-1;R.S.Today.Day=R.S.Day;R.Progress(24*60);
            for(int Day=0;Day<3;++Day)
            {
                R.Progress(18*60-R.S.Minute);for(const auto& Q:R.S.VisitorBook.Guests){Sum[On]+=Q.Mood*Q.Size;Heads[On]+=Q.Size;}
                R.Progress(24*60);for(const auto& Shop:R.S.Market.Shops)if(Shop.Past.Num())Count[On]+=Shop.Past[0].Served;
            }
        }
        if(Count[0]<20||Heads[0]<1||Heads[1]<1)continue;
        Served+=Count[1]/Count[0]-1;Mood+=Sum[1]/Heads[1]-Sum[0]/Heads[0];++Pairs;
    }
    Strolling=true;
    if(TestTrue(TEXT("There was something to compare"),Pairs>8))
    {
        AddInfo(FString::Printf(TEXT("Festival walk: served %+.2f%%, mood %+.2f over %d pairs"),Served*100/Pairs,Mood/Pairs,Pairs));
        TestTrue(TEXT("The walk costs no sales"),FMath::Abs(Served/Pairs)<.03);TestTrue(TEXT("The walk changes no moods"),FMath::Abs(Mood/Pairs)<1.2);
    }
    return true;
}
#endif
