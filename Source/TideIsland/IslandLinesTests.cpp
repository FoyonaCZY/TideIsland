#include "IslandLines.h"
#include "IslandCraft.h"
#include "IslandData.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
using namespace Tide::Clay;

// The simulation says when wheels touch the ground. Everything else about a day at the airport is made up in IslandLines and has to fit.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideTimetable,"TideIsland.World.Timetable",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTideTimetable::RunTest(const FString&)
{
    for(int Level=1;Level<=3;++Level)for(double Side:{1.,-1.})for(int N=1;N<=Level*4+4;++N)
    {
        TArray<Lines::FWish> Wanted;for(int I=0;I<N;++I)Wanted.Add({I%Level,I%5,double(8*60+35+int((I+.5)*660/N))});
        Lines::FGlide Way;Way.Side=Side;TArray<Lines::FVisit> Day;Lines::Timetable(Level,Way,Wanted,Day);const FString What=FString::Printf(TEXT("level %d, side %.0f, %d flights"),Level,Side,N);
        if(!TestEqual(What+TEXT(": everybody lands"),Day.Num(),N))continue;
        for(int I=0;I<N;++I)
        {
            const auto& A=Day[I];const double In=Lines::Inbound(Level,A),Off=Lines::Outbound(Level,A);
            TestEqual(What+TEXT(": lands when the simulation says so"),A.Land,Wanted[I].Land);TestTrue(What+TEXT(": stand"),A.Stand>=0&&A.Stand<Craft::Stands(Level));
            TestTrue(What+TEXT(": time to get off and on"),A.Leave-A.Land-In>=24);
            const auto Down=Lines::Where(Level,A,A.Land+1.e-4),Parked=Lines::Where(Level,A,A.Land+In+.5);TestTrue(What+TEXT(": wheels on the ground"),FMath::Abs(Down.At.Z)<2&&FMath::Abs(Down.At.X-Craft::RunX)<1);TestTrue(What+TEXT(": on its stand"),FMath::Abs(Parked.At.X-Craft::StandX)<2&&FMath::Abs(Parked.At.Y-Craft::StandY(Level,A.Stand))<2);
            // No jumps on the way.
            for(double T=A.Land-45/A.Hurry;T<FMath::Min(A.Leave+Off,double(Dusk))-1;T+=.25){const double Gone=FVector::Dist(Lines::Where(Level,A,T).At,Lines::Where(Level,A,T+.25).At);if(Gone>150*A.Hurry){AddError(FString::Printf(TEXT("%s: flight %d jumps %.0f cm at %.1f"),*What,I,Gone,T-A.Land));break;}}
            // Two at a time never come close to each other.
            for(int J=0;J<I;++J)
            {
                const auto& B=Day[J];double Near=1.e9,At=0;
                for(double T=A.Land-8;T<FMath::Min(double(Dusk),A.Leave+Off);T+=.5){const auto P0=Lines::Where(Level,A,T),P1=Lines::Where(Level,B,T);if(!P0.Seen||!P1.Seen||P0.At.Z>400||P1.At.Z>400)continue;const double D=FVector::Dist(P0.At,P1.At);if(D<Near){Near=D;At=T;}}
                TestTrue(FString::Printf(TEXT("%s: %d and %d keep apart, %.0f cm at %d:%02d"),*What,J,I,Near,int(At)/60,int(At)%60),Near>520);
            }
        }
    }
    return true;
}
#endif
