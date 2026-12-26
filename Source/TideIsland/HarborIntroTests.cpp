#include "IslandCompany.h"
#include "IslandRival.h"
#include "IslandSim.h"
#include "Misc/AutomationTest.h"

// What the opening film says has to be true, and the resort across the water has to stand on its own ground.
#if WITH_DEV_AUTOMATION_TESTS
namespace TideFilm {constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFilmTruthTest,"TideIsland.Simulation.FilmTellsTheTruth",TideFilm::Flags)
bool FTideFilmTruthTest::RunTest(const FString&)
{
    using namespace Tide;
    for(int Seed=1;Seed<4;++Seed)
    {
        FSim G;G.StartGame(1,Seed,0);
        TestEqual(TEXT("Twenty-four citizens on the first day"),G.Here().People.Num(),24);
        TestEqual(TEXT("Nobody visits yet"),G.S.VisitorBook.Guests.Num(),0);
        TestEqual(TEXT("The film shows the first morning"),G.S.Minute,7*60);
        const TArray<int> Order=Chart(G);
        TestEqual(TEXT("Every place is on the chart"),Order.Num(),RivalCount+1);
        TestEqual(TEXT("The country across the water leads"),FString(RivalName(Order[0])),FString(TEXT("金沙国")));
        TestEqual(TEXT("We start far down"),Order.IndexOfByKey(-1)+1,int(G.S.Company.Rank));
        TestTrue(TEXT("Far enough down for a goal"),G.S.Company.Rank>=30);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideRivalGroundTest,"TideIsland.World.RivalResort",TideFilm::Flags)
bool FTideRivalGroundTest::RunTest(const FString&)
{
    using namespace Tide::Clay;using namespace Tide::Clay::GoldBay;
    // Geometry: whole, finite, and not more of it than a horizon may cost.
    int64 Faces=0;
    auto Check=[&](const TCHAR* Name,TFunctionRef<void(Batch&)> Draw,int Count=1)
    {
        Batch M;M.Plain=true;Draw(M);const int N=M.Pos.Num();TestTrue(FString::Printf(TEXT("%s has whole triangles and every vertex its normal, place and colour"),Name),N>2&&M.Ind.Num()>2&&M.Ind.Num()%3==0&&M.Nrm.Num()==N&&M.UV.Num()==N&&M.Col.Num()==N);
        int Broken=0,Stray=0;double Far=0;for(const V& Q:M.Pos)if(Q.ContainsNaN())++Broken;else Far=FMath::Max(Far,Q.GetAbsMax());for(int I:M.Ind)Stray+=!M.Pos.IsValidIndex(I);
        TestEqual(FString::Printf(TEXT("%s has no broken vertices"),Name),Broken,0);TestEqual(FString::Printf(TEXT("%s has no stray corners"),Name),Stray,0);
        TestTrue(FString::Printf(TEXT("%s stays together, the farthest corner is %.0f cm out"),Name,Far),Far<40000);Faces+=int64(M.Ind.Num()/3)*Count;
    };
    const auto& All=Spread();
    for(int Term=0;Term<4;++Term)Check(TEXT("Land"),[&](Batch& M){Land(M,Term);},Term==0);
    Check(TEXT("City"),&City);Check(TEXT("Hotels"),&Hotels);Check(TEXT("Sights"),&Sights);Check(TEXT("Shades"),&Shades);Check(TEXT("Rim"),&Rim);Check(TEXT("Bay"),&Bay);
    for(int I=0;I<Palms;++I)Check(TEXT("Palm"),[&](Batch& M){GoldBay::Palm(M,I);},All.Palms[I].Num());for(int I=0;I<Trees;++I)Check(TEXT("Tree"),[&](Batch& M){GoldBay::Tree(M,I);},All.Trees[I].Num());
    TestTrue(FString::Printf(TEXT("%lld triangles on the horizon are few enough"),Faces),Faces<600000);
    Faces=0;for(int I=0;I<Beds;++I)Check(TEXT("Bed"),[&](Batch& M){Bed(M,I);},All.Beds[I].Num());for(int I=0;I<Bathers;++I)Check(TEXT("Bather"),[&](Batch& M){Bather(M,I);},All.Bathers[I].Num());for(int I=0;I<Swimmers;++I)Check(TEXT("Swimmer"),[&](Batch& M){Swimmer(M,I);},All.Swimmers[I].Num());
    TestTrue(FString::Printf(TEXT("%lld triangles on the beach are few enough"),Faces),Faces<2900000);
    // Boats stay in the water: off the beach with its swimmers, off the pier, off the mole of the marina.
    for(const auto& X:Rounds())
    {
        static constexpr double Half[]={170,130,190,420,1650},Shy[]={900,900,900,1500,3000};const FRotator Lie(0,X.Yaw,0);
        for(int I=0;I<96;++I)
        {
            const double A=I*2*PI/96;const V At=X.Mid+Lie.RotateVector(V(FMath::Cos(A)*X.A,FMath::Sin(A)*X.B,0));
            TestTrue(FString::Printf(TEXT("Boat %d at %.0f %.0f keeps off the beach"),X.Kind,At.X,At.Y),At.X+Half[X.Kind]<Edge(At.Y)-FMath::Min(Shy[X.Kind],1200.));
            const double DX=FMath::Max3(-7200.-At.X,0.,At.X-1e6),DY=FMath::Max(0.,FMath::Abs(At.Y-5300)-(At.X<-5100?1010.:380.));TestTrue(FString::Printf(TEXT("Boat %d at %.0f %.0f keeps off the pier"),X.Kind,At.X,At.Y),FMath::Sqrt(DX*DX+DY*DY)>Half[X.Kind]*.6);
            TestFalse(FString::Printf(TEXT("Boat %d at %.0f %.0f keeps off the mole"),X.Kind,At.X,At.Y),At.X>-7000-Half[X.Kind]*.5&&At.Y<-12850);
        }
    }
    // Rides come back to where they began, and nobody stands under the wheel or on the lanes.
    for(const auto* Ride:{&Coaster(),&Ropeway()})
    {
        TestTrue(TEXT("The track is closed"),V::Dist(Ride->At[0],Ride->At.Last())<260);TestTrue(TEXT("The track is long enough"),Ride->Long>5000);
        for(int I=0;I<200;++I){V At,Ahead,Up;Ride->Place(I*Ride->Long/200.,At,Ahead,Up);TestFalse(TEXT("Cars stay on it"),At.ContainsNaN()||Ahead.ContainsNaN()||Up.ContainsNaN()||At.Z<20);}
    }
    int People=0;for(const auto& X:All.Bathers)People+=X.Num();for(const auto& X:All.Beds)People+=X.Num();TestTrue(FString::Printf(TEXT("%d on the beach is a crowd"),People),People>900);
    return true;
}
#endif
