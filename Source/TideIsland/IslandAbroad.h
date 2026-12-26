#pragma once
#include "CoreMinimal.h"
#include "IslandAbroad.generated.h"

// Something that was agreed on and runs for a while.
USTRUCT()
struct FTIPact
{
    GENERATED_BODY()
    UPROPERTY() int32 Matter=0;           // Tide::EMatter
    UPROPERTY() int32 Since=0;
    UPROPERTY() int32 Until=0;
    UPROPERTY() int32 Left=0;             // tens of dollars still to be paid back, for loans
};
// The five other countries. All of them are invented.
USTRUCT()
struct FTIAbroad
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Bond;       // one per Tide::ECountry, -100 to 100
    UPROPERTY() int32 Trust=60;           // our name with banks and airlines, 0 to 100
    UPROPERTY() int32 Visit=0;            // country whose ambassador is waiting plus one, 0 = nobody
    UPROPERTY() int32 VisitKind=0;        // what they came for, Tide::EMatter
    UPROPERTY() int32 VisitUntil=0;       // they leave after this day
    UPROPERTY() int32 NextVisit=7;
    UPROPERTY() int32 NextCouncil=28;     // the yearly meeting of all countries
    UPROPERTY() bool Council=false;       // it is on, somebody has to say something
    UPROPERTY() int32 Vote=-1;            // country we promised our vote to
    UPROPERTY() TArray<FTIPact> Pacts;
    UPROPERTY() TArray<int32> Asked;      // the day every matter last came up
};
namespace Tide
{
struct FSim;
enum ECountry : int { Jinsha, Donglan, Norland, Balon, Moru, CountCountries };
enum EMatter : int { MatterFountain, MatterPortLoan, MatterStadium, MatterClimate, MatterRetired, MatterFuel, MatterGrain, MatterFerry, MatterBeach, MatterStorm, MatterMatch, MatterDepot, MatterRubbish, MatterCrabs, CountMatters };
struct FMatter
{
    int Country;
    const TCHAR* Name;
    const TCHAR* Speech;     // what the ambassador says
    const TCHAR* Give;       // what we get
    const TCHAR* Want;       // and what it costs
    int Days;                // how long it runs, 0 = done at once
};
extern const FMatter Matters[CountMatters];
extern const TCHAR* CountryNames[CountCountries];
extern const TCHAR* CouncilWords[3];
extern const TCHAR* CouncilGains[3];
int BondWith(const FSim& G,int Country);
void Warm(FSim& G,int Country,int Points);                   // or cool, below zero
bool PactOn(const FSim& G,int Matter);
FString MatterIssue(const FSim& G,int Matter);               // why we cannot say yes, empty = we can
bool AnswerEnvoy(FSim& G,bool Yes);
bool SpeakAtCouncil(FSim& G,int What);                       // 0 about the climate, 1 with the promised vote or Donglan, 2 nothing
}
