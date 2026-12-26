#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "IslandClimate.h"
#include "IslandSim.h"
#include "IslandStorm.h"

namespace TideOccasion
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter;
}
// Two dry quarters and two wet ones, and never any snow this close to the equator. The sky, the word for it and the ground have to fit together.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideClimateTest,"TideIsland.Simulation.Climate",TideOccasion::Flags)
bool FTideClimateTest::RunTest(const FString&)
{
    using namespace Tide;
    for(int Day=1;Day<=SeasonDays*4*4;++Day)for(int Sky0=int(Sunny);Sky0<=int(Gale);++Sky0)
    {
        const int Term=((Day-1)/SeasonDays)%4;const EFall What=Falls(Day,Sky0);const FString Name=FString::Printf(TEXT("day %d, %s: "),Day,Sky[Sky0]);const int Hi=Degrees(Day,Sky0,true),Lo=Degrees(Day,Sky0,false);
        TestTrue(Name+TEXT("nights are colder than days"),Lo<Hi);
        TestTrue(Name+TEXT("it is warm all year round"),Lo>=15&&Hi<=40);TestTrue(Name+TEXT("it never snows"),What!=EFall::Snow);
        TestEqual(Name+TEXT("something falls exactly when the weather says so"),What!=EFall::Dry,Sky0==Showers||Sky0==Gale);
        if(Sky0==Showers){TestEqual(Name+TEXT("the word fits"),FString(SkyName(Day,Sky0)),FString(TEXT("下雨")));TestEqual(Name+TEXT("and so does the picture"),SkyIcon(Day,Sky0),Sky0);}
        else {TestEqual(Name+TEXT("every other weather keeps its name"),FString(SkyName(Day,Sky0)),FString(Sky[Sky0]));TestEqual(Name+TEXT("and its picture"),SkyIcon(Day,Sky0),Sky0);}
    }
    for(int Term=0;Term<4;++Term)TestFalse(TEXT("No quarter is white"),SnowLies(Term));
    // The wet half of the year brings clearly more rain than the dry one.
    int Rain[4]={};for(int Seed:{1,58,487,991}){FSim G;G.StartGame(1,Seed,0);for(int Day=1;Day<=SeasonDays*4*8;++Day)Rain[((Day-1)/SeasonDays)%4]+=G.Forecast(Day)==Showers;}
    TestTrue(FString::Printf(TEXT("Dry %d %d, wet %d %d"),Rain[0],Rain[1],Rain[2],Rain[3]),FMath::Min(Rain[2],Rain[3])*2>FMath::Max(Rain[0],Rain[1])*3);
    return true;
}
// Parasols and awnings are folded before the wind is there and open again after it, each house in its own time.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideShadesTest,"TideIsland.Simulation.Shades",TideOccasion::Flags)
bool FTideShadesTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim G;G.StartGame(1,487,0);auto& S=G.S;constexpr int Houses=60;
    auto Count=[&](int Island){int N=0;for(int I=1;I<=Houses;++I)N+=Furled(G,Island,uint32(I*37));return N;};
    int Windy=0,Quiet=0;
    for(int Day=3;Day<SeasonDays*12&&(Windy<4||Quiet<12);++Day)
    {
        const bool Now=G.Forecast(Day)==Gale,Before=G.Forecast(Day-1)==Gale,After=G.Forecast(Day+1)==Gale;if(Now||Before)continue;S.Day=Day;S.Weather=G.Forecast(Day);
        if(!After){if(Quiet++<12)for(int Minute:{360,900,1300}){S.Minute=Minute;TestEqual(TEXT("On a quiet day everything is open"),Count(0),0);TestEqual(TEXT("and nobody has to look again"),FurlTurn(G,0),0);}continue;}
        ++Windy;S.Minute=16*60;TestEqual(TEXT("In the afternoon before a gale everything is still open"),Count(0),0);
        int Last=0,Steps=0,Turn=FurlTurn(G,0);for(S.Minute=16*60;S.Minute<22*60;++S.Minute){const int N=Count(0);TestTrue(TEXT("Nobody opens again on the eve"),N>=Last);if(N!=Last){Steps++;TestTrue(TEXT("Not all at once"),N-Last<12);}Last=N;}
        TestEqual(TEXT("On the evening before the gale everything is folded"),Last,Houses);TestTrue(TEXT("one after the other"),Steps>20);TestTrue(TEXT("and the picture heard of it"),FurlTurn(G,0)!=Turn);
        ++S.Day;S.Weather=G.Forecast(S.Day);for(int Minute:{360,900,1300}){S.Minute=Minute;TestEqual(TEXT("In the gale everything stays folded"),Count(0),Houses);TestFalse(TEXT("but nobody carries it indoors, it is no typhoon"),CarriedIn(G,0,5));}
        ++S.Day;S.Weather=G.Forecast(S.Day);if(S.Weather==Gale||G.Forecast(S.Day+1)==Gale)continue;S.Minute=360;TestEqual(TEXT("At dawn it is still folded"),Count(0),Houses);S.Minute=12*60;TestEqual(TEXT("At noon everything is open again"),Count(0),0);
    }
    TestTrue(TEXT("There were gales to look at"),Windy>=4);
    // The typhoon: folded on the eve whether it comes or not, carried in, back when it is over. The other islands only look at the wind.
    for(int Turn:{int(TurnHit),int(TurnBrush),int(TurnAway)})
    {
        S.Day=24;S.Minute=360;S.Weather=Cloudy;PlanStorm(G,25,Turn);TestEqual(TEXT("On the morning of the eve everything is open"),Count(0),0);S.Minute=18*60;TestEqual(TEXT("By six everything is folded"),Count(0),Houses);
        int Gone=0;S.Minute=19*60+10;for(int I=1;I<=Houses;++I)Gone+=CarriedIn(G,0,uint32(I*37));TestEqual(TEXT("What is light is indoors in the evening"),Gone,Houses);
    }
    return true;
}
#endif
