#include "IslandHarbour.h"
#include "IslandRoads.h"
#include "IslandSim.h"
#include "Misc/AutomationTest.h"

// Streets, trodden paths and the harbour have to fit whatever the player builds, on every island.
#if WITH_DEV_AUTOMATION_TESTS
namespace TideShore
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;
using namespace Tide;
using Clay::P;
static bool Put(FSim& G,int Kind,FIntPoint Near,int Turn=0)
{
    FIntPoint Best(-99,-99);int Far=MAX_int32;
    for(int X=-16;X<=28;++X)for(int Y=-22;Y<=22;++Y){const FIntPoint At(X,Y);if(!G.Quote(Kind,At,true).Valid())continue;const int D=Range(At,Near);if(D<Far){Far=D;Best=At;}}
    if(Best.X<-90||!G.Build(Kind,Best,0,Turn))return false;
    for(auto& B:G.Here().Places)B.Hours=0;
    G.Rebuild(G.Here());return true;
}
static void Open(FSim& G,int Island,int Seed)
{
    G.StartGame(1,Seed,0);G.OpenAll=true;G.Change(Grants,200000);G.S.Chapter=StoryCount;G.S.Fame=80;
    if(!G.S.Lands[Island].Owned)G.Setup(Island);
    G.S.Lands[Island].Owned=true;G.S.Local=Island;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideStreetFormsTest,"TideIsland.World.StreetForms",TideShore::Flags)
bool FTideStreetFormsTest::RunTest(const FString&)
{
    using namespace Tide::Clay::Roads;
    // Turning the canonical shape by Turn quarter circles has to give the arms of the tile back.
    const int Canonical[]={0,1,5,3,7,15};
    for(int Mask=0;Mask<16;++Mask)
    {
        const FForm Form=FormOf(Mask);int Turned=0;for(int I=0;I<4;++I)if(Canonical[int(Form.Kind)]>>I&1)Turned|=1<<((I+Form.Turn)&3);
        TestEqual(FString::Printf(TEXT("Mask %d is drawn with its own arms"),Mask),Turned,Mask);
        TestEqual(FString::Printf(TEXT("Mask %d is a junction only with three arms or more"),Mask),Junction(Mask),Form.Kind==EForm::Tee||Form.Kind==EForm::Cross);
    }
    for(const TCHAR* C=TEXT("潮汐岛公交慢码头30");*C;++C)TestTrue(FString::Printf(TEXT("%c can be painted"),*C),Glyph(*C).Num()>0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideWornPathsTest,"TideIsland.World.WornPathsStayShort",TideShore::Flags)
bool FTideWornPathsTest::RunTest(const FString&)
{
    using namespace Tide;
    // One street along Y, one shop at a growing distance in front of it.
    for(int Away=1;Away<=8;++Away)
    {
        FTILand L;L.Id=0;int Id=1;auto Add=[&](int Kind,FIntPoint Cell,int Turn){auto& B=L.Places.AddDefaulted_GetRef();B.Id=Id++;B.Kind=Kind;B.Cell=Cell;B.Turn=Turn;B.Hours=0;};
        for(int Y=-6;Y<=6;++Y)Add(Road,FIntPoint(4,Y),0);
        const FIntPoint Shop(4+Away,0);Add(Cafe,Shop,0);           // its door looks at the street
        auto At=[&](FIntPoint T)->const FTIPlace*{return L.Places.FindByPredicate([&](const FTIPlace& B){return B.Cell==T;});};
        TArray<Clay::Roads::FTread> Dabs;Clay::Roads::Treads(L,At,Dabs);
        if(Away==1)TestEqual(TEXT("No path when the lot touches the street"),Dabs.Num(),0);
        if(Away==3)TestTrue(TEXT("A short way across the lawn is worn"),Dabs.Num()>0);
        if(Away>=6)TestEqual(FString::Printf(TEXT("No path %d tiles through the grass"),Away),Dabs.Num(),0);
        for(const auto& X:Dabs)
        {
            const FVector2D At0=Pt(X.Cell)+X.At/Unit;
            if(!TestTrue(FString::Printf(TEXT("A shop %d tiles away: the path stays between door and street, %.2f %.2f"),Away,At0.X,At0.Y),At0.X>4.&&At0.X<Shop.X+.5&&FMath::Abs(At0.Y)<.9))break;
        }
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideHarbourFitsTest,"TideIsland.World.HarbourFitsEveryShore",TideShore::Flags)
bool FTideHarbourFitsTest::RunTest(const FString&)
{
    using namespace Tide;using namespace Tide::Clay::Harbour;using TideShore::Put;
    for(int Island=0;Island<3;++Island)for(int Port=0;Port<2;++Port)
    {
        FSim G;TideShore::Open(G,Island,71+Island);auto& L=G.Here();const FString Where=FString::Printf(TEXT("Island %d %s"),Island,Port?TEXT("with a terminal"):TEXT("without a terminal"));
        if(Port&&!TestTrue(Where+TEXT(": the terminal finds a lot"),Put(G,Station,L.Dock)))continue;
        const FLayout Plan=Layout(L,Island);
        TestEqual(Where+TEXT(": the terminal is known"),Plan.Terminal,L.Built(Station)>0);
        // The ferry needs water under her whole length, here and where she turns in.
        for(double Y:{-650.,0.,590.})TestTrue(FString::Printf(TEXT("%s: water below the ferry at %.0f"),*Where,Y),Coast(Island,Plan.Berth.Tile(BerthX,Y*Plan.Side))<-.75);
        for(double Run=500;Run<9000;Run+=500){const auto Way=Approach(Plan.Side,Run);if(!TestTrue(FString::Printf(TEXT("%s: water %.0f cm before the pier"),*Where,Run),Coast(Island,Plan.Berth.Tile(Way.At.X,Way.At.Y))<-1.))break;}
        TestTrue(Where+TEXT(": the gangway ends on dry sand or in the terminal"),Plan.Indoors||Coast(Island,Plan.Berth.Tile(262,0))>.2);
        {const auto* On=L.At(Cell(Plan.Berth.Tile(Plan.Gate-12,0)));TestTrue(Where+TEXT(": the bridge stops at the wall"),!On||IsRoad(On->Kind)||On->Kind==Pier);}
        TestTrue(Where+TEXT(": ships reach the quay"),Coast(Island,Plan.Quay.Tile(-1140,250*Plan.Side))<-1.);
        TestTrue(Where+TEXT(": the breakwater keeps out of the ferry's way"),FMath::Abs(Plan.Quay.Frame().InverseTransformPosition(FVector(Plan.Berth.At*Unit,0)).Y)>1500);
        for(const auto& B:L.Places)
        {
            const FVector Q=Plan.Quay.Frame().InverseTransformPosition(FVector(Pt(B.Cell)*Unit,0));
            if(Q.X<250)TestTrue(FString::Printf(TEXT("%s: no lot of kind %d under the quay"),*Where,B.Kind),FMath::Abs(Q.Y-170*Plan.Side)>620);
        }
        TArray<FPlank> Lay;Boards(L,Island,Lay);TestTrue(Where+TEXT(": there is a boardwalk"),Lay.Num()>60);
        for(const auto& X:Lay)if(const auto* On=L.At(Cell(X.At));On&&!IsRoad(On->Kind)&&On->Kind!=Station){AddError(FString::Printf(TEXT("%s: boards run across a lot of kind %d"),*Where,On->Kind));break;}
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideTyphoonShoreTest,"TideIsland.World.TyphoonClosesTheShore",TideShore::Flags)
bool FTideTyphoonShoreTest::RunTest(const FString&)
{
    using namespace Tide;using Clay::Harbour::Rough;using Clay::Harbour::Shut;
    FSim G;TideShore::Open(G,0,9);
    G.S.Weather=Sunny;TestFalse(TEXT("A fine day at the beach"),Rough(G.S)||Shut(G.S));
    G.S.Weather=Gale;TestTrue(TEXT("Nobody bathes in a gale"),Rough(G.S)&&Shut(G.S));G.S.Weather=Sunny;
    PlanStorm(G,G.S.Day+2,TurnHit);TestFalse(TEXT("Two days before it the beach is open"),Shut(G.S));
    G.Progress(24*60);TestTrue(TEXT("The day before: cleared, but boats still go out"),Shut(G.S)&&!Rough(G.S));
    G.Progress(24*60);TestEqual(TEXT("It is here"),G.S.Storm.Phase,int(StormLanding));
    G.Progress(14*60-G.S.Minute);TestTrue(TEXT("In the eye the weather is quiet"),StormEye(G.S)&&G.S.Weather!=Gale);TestTrue(TEXT("But nobody goes out"),Rough(G.S)&&Shut(G.S));
    G.Progress(20*60-G.S.Minute);TestTrue(TEXT("In the evening boats can go, the beach stays cleared"),!Rough(G.S)&&Shut(G.S));
    G.Progress(24*60);G.S.Weather=Sunny;TestFalse(TEXT("With fine weather the next day it opens again"),Shut(G.S));   // the roll for that day may well be an ordinary gale
    return true;
}
#endif
