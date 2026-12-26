#include "IslandClimate.h"
#include "IslandSim.h"
#include "IslandStorm.h"

namespace Tide
{
// The tropics: two dry quarters, two wet ones, and hardly a degree between them. Snow stays in the code for photographs of other places.
static constexpr int ClimateNoon[4]={29,30,31,30},ClimateNight[4]={6,6,5,5};     // a plain day at its warmest, and how much colder the night is
static constexpr int SnowBelow=2;                                    // mean of the day
int Degrees(int Day,int Weather,bool High)
{
    const int Term=((FMath::Max(1,Day)-1)/SeasonDays)%4,Wave=int((uint32(Day)*2654435761u>>20)%4)-1;
    const int T=ClimateNoon[Term]+Wave+(Weather==Heat?4:Weather==Sunny?1:Weather==Showers?-3:Weather==Gale?-4:-1);
    return High?T:T-ClimateNight[Term];
}
int DegreesNow(const FTISession& S)
{
    const int Hi=Degrees(S.Day,S.Weather,true),Lo=Degrees(S.Day,S.Weather,false);
    return FMath::RoundToInt(FMath::Lerp(double(Lo),double(Hi),FMath::Clamp(FMath::Sin((S.Minute/60.-6.5)/15.*PI)*1.1,0.,1.)));
}
EFall Falls(int Day,int Weather)
{
    if(Weather!=Showers&&Weather!=Gale)return EFall::Dry;
    return (Degrees(Day,Weather,true)+Degrees(Day,Weather,false))*.5<SnowBelow?EFall::Snow:EFall::Rain;
}
FShower ShowerAt(const FTISession& S,double Minute)
{
    FShower Q;if(S.Weather!=Showers)return Q;
    const int Term=((FMath::Max(1,S.Day)-1)/SeasonDays)%4;if(Term<2){Q.Rain=.52;Q.Cloud=Q.Wet=1;return Q;}
    auto Luck=[&](int I){uint32 A=uint32(S.Day)*2654435761u+uint32(I)*40503u;A^=A>>15;A*=0x2c1b3c6du;A^=A>>12;return (A&4095u)/4096.;};
    const double Shut=Luck(1)<.45?.34:1.;                            // sun while it rains
    for(int I=0;I<5;++I)
    {
        if(I==4&&Luck(9)<.5)break;
        const double From=378.+I*196.+Luck(20+I)*52.,To=From+48.+Luck(30+I)*34.,Before=From-Minute,After=Minute-To;
        Q.Cloud=FMath::Max(Q.Cloud,Shut*(1.-FMath::SmoothStep(0.,22.,Before))*(1.-FMath::SmoothStep(2.,20.,After)));
        Q.Rain=FMath::Max(Q.Rain,FMath::SmoothStep(-1.,5.,-Before)*(1.-FMath::SmoothStep(-6.,4.,After)));
        if(Before>0)continue;
        Q.Wet=FMath::Max(Q.Wet,FMath::SmoothStep(0.,7.,-Before)*(1.-FMath::SmoothStep(18.,88.,After)));
        const double High=FMath::SmoothStep(6.6*60,7.6*60,Minute)*(1.-FMath::SmoothStep(16.9*60,17.7*60,Minute));     // the sun stands high enough
        Q.Bow=FMath::Max(Q.Bow,High*FMath::SmoothStep(-6.,10.,After)*(1.-FMath::SmoothStep(34.,58.,After)));
        Q.Steam=FMath::Max(Q.Steam,High*FMath::SmoothStep(6.,20.,After)*(1.-FMath::SmoothStep(34.,72.,After)));
    }
    return Q;
}
static bool ClimateBrings(const FTISession& S,EFall What){return !(S.Local==0&&StormEye(S))&&Falls(S.Day,S.Weather)==What;}
bool Raining(const FTISession& S){return ClimateBrings(S,EFall::Rain)&&(S.Weather!=Showers||ShowerAt(S,S.Minute).Rain>.3);}
bool Snowing(const FTISession& S){return ClimateBrings(S,EFall::Snow);}
bool SnowLies(int SeasonId){const int Term=FMath::Clamp(SeasonId,0,3);return ClimateNoon[Term]-ClimateNight[Term]*.5<SnowBelow;}
const TCHAR* SkyName(int Day,int Weather)
{
    const int What=FMath::Clamp(Weather,int(Sunny),int(Gale));return What==Showers&&Falls(Day,What)==EFall::Snow?TEXT("下雪"):Sky[What];
}
int SkyIcon(int Day,int Weather)
{
    constexpr int Flakes=96;                                         // the first five cells are the five kinds of weather, snow came last
    const int What=FMath::Clamp(Weather,int(Sunny),int(Gale));return What==Showers&&Falls(Day,What)==EFall::Snow?Flakes:What;
}

// ---------------------------------------------------------------- shades
namespace
{
enum class EClimateWind : uint8 {Still,Blows,Comes,Went};
EClimateWind ClimateWind(const FSim& G,int Island,bool& Typhoon)
{
    const auto& S=G.S;const auto& X=S.Storm;const bool Hit=X.Turn==TurnHit;Typhoon=Island==0;
    if(Typhoon&&(X.Phase==StormLanding||((X.Phase==StormWatch||X.Phase==StormAfter)&&S.Day==X.Lands&&Hit)))return EClimateWind::Blows;
    if(S.Weather==Gale){Typhoon=false;return EClimateWind::Blows;}
    // Nobody knows the day before whether it really comes. They all fold.
    if(Typhoon&&X.Phase==StormWatch&&S.Day==X.Lands-1)return EClimateWind::Comes;
    if(Typhoon&&X.Phase==StormAfter&&S.Day==X.Lands+int(Hit))return EClimateWind::Went;
    Typhoon=false;
    if(G.Forecast(S.Day+1)==Gale)return EClimateWind::Comes;
    if(S.Day>1&&G.Forecast(S.Day-1)==Gale)return EClimateWind::Went;
    return EClimateWind::Still;
}
struct FClimateSpan {int From,Long;};
constexpr FClimateSpan ClimateFolds[]={{17*60+5,140},{13*60+30,210}},ClimateOpens[]={{7*60,110},{8*60,180}};      // in a gale, before and after a typhoon
}
bool Furled(const FSim& G,int Island,uint32 House)
{
    bool Typhoon=false;const auto Wind=ClimateWind(G,Island,Typhoon);if(Wind==EClimateWind::Still)return false;if(Wind==EClimateWind::Blows)return true;
    const auto& Span=Wind==EClimateWind::Comes?ClimateFolds[Typhoon]:ClimateOpens[Typhoon];const uint32 Mix=House*2654435761u;const int Mine=Span.From+int((uint64(Mix)*uint64(Span.Long))>>32);
    return Wind==EClimateWind::Comes?G.S.Minute>=Mine:G.S.Minute<Mine;
}
bool CarriedIn(const FSim& G,int Island,uint32 House)
{
    bool Typhoon=false;const auto Wind=ClimateWind(G,Island,Typhoon);if(!Typhoon||Wind==EClimateWind::Still)return false;if(Wind==EClimateWind::Blows)return true;
    const int Mine=int((uint64(House*2654435761u)*90ull)>>32);return Wind==EClimateWind::Comes?G.S.Minute>=17*60+30+Mine:G.S.Minute<7*60+Mine;
}
int FurlTurn(const FSim& G,int Island)
{
    bool Typhoon=false;const auto Wind=ClimateWind(G,Island,Typhoon);if(Wind==EClimateWind::Still)return 0;if(Wind==EClimateWind::Blows)return 1;
    auto Span=Wind==EClimateWind::Comes?ClimateFolds[Typhoon]:ClimateOpens[Typhoon];if(Typhoon){if(Wind==EClimateWind::Comes)Span.Long=330;else Span={7*60,240};}   // what is carried takes longer
    const int Gone=G.S.Minute-Span.From;
    if(Gone<0)return Wind==EClimateWind::Comes?0:1;if(Gone>=Span.Long)return Wind==EClimateWind::Comes?1:0;
    return 2+Gone/3;                                                 // looks again every three minutes
}
}
