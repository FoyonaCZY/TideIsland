#pragma once
#include "CoreMinimal.h"
#include "IslandStorm.generated.h"

struct FTISession;
struct FTILand;
struct FTIPlace;

// Something that lies about. Before the storm it wants to be carried in, afterwards it is a branch on the road.
USTRUCT()
struct FTILoose
{
    GENERATED_BODY()
    UPROPERTY() int32 Kind=0;    // Tide::ELoose
    UPROPERTY() int32 State=0;   // 0 lies there, 1 taken care of, 2 blown away
    UPROPERTY() int32 Place=0;   // the shop it belongs to
    UPROPERTY() FVector2D At=FVector2D::ZeroVector;
};
// The typhoon: three days of warning on a path that keeps bending, a day of landfall with a quiet hour in the middle, and the clearing up.
USTRUCT()
struct FTIStorm
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Phase=0;     // Tide::EStorm
    UPROPERTY() int32 Season=0;    // season of the contract that was last looked at, 1 = first
    UPROPERTY() int32 Planned=0;   // landfall day of the next one, 0 = none in sight
    UPROPERTY() int32 Lands=0;     // landfall day of this one
    UPROPERTY() int32 Turn=0;      // Tide::EStormTurn. Nobody knows before it is there
    UPROPERTY() int32 Name=0;
    UPROPERTY() int32 Number=0;    // of the year
    UPROPERTY() int32 Odds=0;      // percent, what the forecast says today
    UPROPERTY() int32 Guard=0;     // bit per Tide::EGuard
    UPROPERTY() int32 Bend=0;      // shape of the path
    UPROPERTY() TArray<FTILoose> Loose;
    UPROPERTY() int32 Dark=0;      // minute the power comes back
    UPROPERTY() int32 Lost=0;      // things blown away
    UPROPERTY() int32 Hurt=0;      // buildings damaged
    UPROPERTY() int32 Bill=0;      // tens of yuan
    UPROPERTY() int32 Stranded=0;  // people who could not leave
    UPROPERTY() int32 Praised=0;   // of them, how many will not forget it, in a good way
    UPROPERTY() int32 Fame=0;
    UPROPERTY() int32 Weathered=0; // storms so far
    UPROPERTY() bool Unread=false; // the summary is waiting
};
namespace Tide
{
struct FSim;
enum EStorm : int { StormNone, StormWatch, StormLanding, StormAfter };
enum EStormTurn : int { TurnHit, TurnBrush, TurnAway };
enum EGuard : int { GuardBoats, GuardBoards, GuardFull, GuardSupplies, GuardRefund, CountGuards };
enum ELoose : int { LooseParasol, LooseLounger, LooseSign, LooseBins, LooseBoards, LooseChair, LooseBranch, LoosePlank, CountLoose };
constexpr int EyeFrom=13*60,EyeTo=15*60,StormFrom=9*60,StormTo=19*60;
struct FGuard {const TCHAR* Label;const TCHAR* Info;int Icon;};
extern const FGuard Guards[CountGuards];
int GuardCost(const FSim& G,int Guard);                  // tens of yuan
bool SetGuard(FSim& G,int Guard);
FString StormName(const FTIStorm& Storm);                // 第 9 号台风“年糕”
const TCHAR* StormWord(const FTIStorm& Storm);           // 年糕
int StormWeather(const FTISession& S,int Day);           // -1 = the storm has no say in it
bool BoatsHalted(const FTISession& S,int Day);           // nobody arrives
bool CutOff(const FSim& G,const FTILand& L);             // nobody can leave today
bool StormIndoors(const FTISession& S);                  // everybody with any sense is inside
bool StormEye(const FTISession& S);
int Exposure(const FTIPlace& Place);                     // how much a building has to fear, 0 to 100
int LooseLeft(const FTIStorm& Storm);
bool TakeIn(FSim& G,int Index);                          // by hand
FVector2D StormTrack(const FTIStorm& Storm,double Day);  // where the eye is on the map, the island is 0,0, the map reaches from -1 to 1
void PlanStorm(FSim& G,int Lands,int Turn);              // tests and screenshots
}
