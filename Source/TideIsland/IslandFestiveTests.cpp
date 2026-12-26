#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandSights.h"
#include "IslandSim.h"
#include "Misc/AutomationTest.h"

// The canoes and the whales need water, wherever the ships lie.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
using V=Clay::V;using P=Clay::P;
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideCanoeCourse,"TideIsland.World.CanoeCourse",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTideCanoeCourse::RunTest(const FString&)
{
    // Moorings all round the island, one at a time, some of them a long way out.
    constexpr double Half=1.4;
    for(int Case=0;Case<24;++Case)
    {
        const double A=Case*2*PI/24;const P D(FMath::Cos(A),FMath::Sin(A)),Mid(8,0);double R=8;while(Coast(0,Mid+D*R)>0)R+=.1;TArray<V> Lie;for(int I=0;I<5;++I){const P T=Mid+D*(R+1+I*1.1);Lie.Add(V(T.X*Unit,T.Y*Unit,350));}
        Fest::FRoute Way;if(!TestTrue(TEXT("There is a way"),Fest::CanoeCourse(Mid-D*20,Lie,Half,Way)))return false;
        TestTrue(TEXT("It ends where it began"),V::Dist2D(Way.Way[0],Way.Way.Last())<1);TestTrue(TEXT("Once round, no more"),Way.Long()>45000&&Way.Long()<130000);
        double Dry=-9,Near=1e9,Sharp=0;for(int I=0;I+1<Way.Way.Num();++I)
        {
            const P T(Way.Way[I].X/Unit,Way.Way[I].Y/Unit);const V F=(Way.Way[I+1]-Way.Way[I]).GetSafeNormal2D(),B=I?(Way.Way[I]-Way.Way[I-1]).GetSafeNormal2D():F;for(double E:{-Half,0.,Half})Dry=FMath::Max(Dry,Coast(0,T+P(F.Y,-F.X)*E));
            for(const auto& X:Lie)Near=FMath::Min(Near,V::Dist2D(X,Way.Way[I])-X.Z);Sharp=FMath::Max(Sharp,FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(V::DotProduct(F,B),-1.,1.))));
        }
        TestTrue(FString::Printf(TEXT("Case %d: water everywhere, %.2f"),Case,Dry),Dry<-.8);TestTrue(FString::Printf(TEXT("Case %d: clear of what lies there, %.0f cm"),Case,Near),Near>0);TestTrue(FString::Printf(TEXT("Case %d: no sharp corners, %.1f degrees"),Case,Sharp),Sharp<14);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideWhaleWater,"TideIsland.World.WhaleWater",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTideWhaleWater::RunTest(const FString&)
{
    // One lane straight out to sea at every angle, and one along the west.
    for(int Case=0;Case<24;++Case)
    {
        const double A=Case*2*PI/24;const P D(FMath::Cos(A),FMath::Sin(A)),Mid(8,0);TArray<V> Lie,Ways;for(double R=12;R<60;R+=.8){const P T=Mid+D*R;Ways.Add(V(T.X*Unit,T.Y*Unit,560));}for(double Y=-60;Y<60;Y+=.8)Ways.Add(V(-39*Unit,Y*Unit,700));Lie.Add(V((Mid+D*17).X*Unit,(Mid+D*17).Y*Unit,800));
        Fest::FRoute Way;if(!TestTrue(TEXT("There is a place for them"),Sight::WhaleWater(Lie,Ways,P(3,0),Way)))return false;
        double Dry=-99,Near=1e9;for(const auto& Q:Way.Way){Dry=FMath::Max(Dry,Coast(0,P(Q.X,Q.Y)/Unit));for(const auto& X:Ways)Near=FMath::Min(Near,V::Dist2D(X,Q)-X.Z);}
        TestTrue(FString::Printf(TEXT("Case %d: far from the beach, %.1f tiles"),Case,-Dry),Dry<-4.5);TestTrue(FString::Printf(TEXT("Case %d: no ship passes there, %.0f cm"),Case,Near),Near>=850);TestTrue(TEXT("Room for one round"),Way.Long()>5500);
    }
    return true;
}
#endif
