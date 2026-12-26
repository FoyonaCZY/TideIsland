#pragma once
#include "CoreMinimal.h"
#include "IslandTeam.generated.h"

// Seven citizens with a rugby ball.
USTRUCT()
struct FTIPlayer
{
    GENERATED_BODY()
    UPROPERTY() int32 Person=0;
    UPROPERTY() FString Name;
    UPROPERTY() int32 Face=0;
    UPROPERTY() int32 Power=400;          // tenths, 0 to 1000
    UPROPERTY() int32 Speed=400;
    UPROPERTY() int32 Touch=400;
    UPROPERTY() int32 Fresh=80;           // 0 to 100
    UPROPERTY() int32 Hurt=0;             // days on the bench
    UPROPERTY() int32 Caps=0;
    UPROPERTY() int32 Tries=0;
};
USTRUCT()
struct FTIScore
{
    GENERATED_BODY()
    UPROPERTY() int32 Minute=0;
    UPROPERTY() bool Ours=true;
    UPROPERTY() int32 Points=5;           // 5, or 7 when the kick went over as well
    UPROPERTY() int32 Who=0;              // index into the squad
};
USTRUCT()
struct FTIMatch
{
    GENERATED_BODY()
    UPROPERTY() int32 Day=0;              // 0 = none
    UPROPERTY() int32 Rival=0;            // Tide::ECountry
    UPROPERTY() int32 Half=0;             // halves that have been played
    UPROPERTY() TArray<int32> Ours;       // Tide::ETactic, one per half
    UPROPERTY() TArray<int32> Theirs;
    UPROPERTY() TArray<FTIScore> Scores;
    UPROPERTY() bool Final=false;
    UPROPERTY() bool Watched=false;       // the president was there
};
USTRUCT()
struct FTITeam
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Founded=0;
    UPROPERTY() int32 Budget=1;           // 0 to 3
    UPROPERTY() int32 Focus=0;            // 0 everything, then power, speed, touch
    UPROPERTY() bool Coach=false;         // from abroad, wants dollars
    UPROPERTY() TArray<FTIPlayer> Squad;
    UPROPERTY() TArray<int32> Benched;    // sent home by the president
    UPROPERTY() int32 Season=0;           // day of the first round
    UPROPERTY() int32 Round=0;            // the next one: 0 to 4 the league, 5 the final, 6 over
    UPROPERTY() TArray<int32> Points;     // one per country, ours last
    UPROPERTY() TArray<int32> Margin;
    UPROPERTY() int32 Seasons=0;
    UPROPERTY() int32 Cups=0;
    UPROPERTY() int32 Champion=-1;        // of the last cup, CountCountries = us
    UPROPERTY() int32 Won=0;
    UPROPERTY() int32 Lost=0;
    UPROPERTY() FTIMatch Match;           // the last one, or the one that is on
};
namespace Tide
{
struct FSim;
constexpr int SquadSize=7,CupRounds=6,SeasonLong=56,HalfLong=7;
enum ETactic : int { PlayCrash, PlaySpread, PlayKick, CountTactics };    // PlaySpread runs around PlayCrash, PlayCrash charges down PlayKick, PlayKick lands behind PlaySpread
extern const TCHAR* TacticNames[CountTactics];
extern const int RivalHabit[5][CountTactics];                // percent
extern const int TrainingCost[4];                            // tens of our money a day
constexpr int CoachCost=6;                                   // tens of dollars a day
int RivalLevel(const FSim& G,int Country);                   // 0 to 100
double TeamLevel(const FSim& G,int Tactic=-1);               // 0 to 100, -1 = all three in one
FString TeamIssue(const FSim& G);                            // why there cannot be a team yet
bool FoundTeam(FSim& G);
bool SwapPlayer(FSim& G,int Index);                          // the next best citizen takes the place
int MatchDayOf(const FSim& G,int Round);
int RivalOf(const FSim& G,int Round);                        // -1 = not settled or we are not in it
bool MatchToday(const FSim& G);                              // and not booked yet
bool PlayHalf(FSim& G,int Tactic,bool Watched);              // decides seven minutes. After the second one the match is booked
FIntPoint ScoreOf(const FTIMatch& Match,double Until=99);    // ours and theirs
TArray<int> CupTable(const FSim& G);                            // countries by rank, CountCountries = us
}
