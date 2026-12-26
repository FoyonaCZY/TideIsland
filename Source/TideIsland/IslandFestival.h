#pragma once
#include "CoreMinimal.h"
#include "IslandFestival.generated.h"

namespace Tide
{
struct FSim;
// Two big dates per season. The value doubles as an index into the festival table.
enum EFestival : int { NoFestival=-1, MusicFest, MayDay, SurfCup, BeerFest, IslandRun, NationalDay, CanoeRace, NewYear, CountFestivals };
struct FFestival
{
    const TCHAR* Name;
    int From,Until;          // days of the 56-day year, both included
    double Pull;             // factor on the number of people who want to come
    const TCHAR* Info;       // one line for the calendar
    const TCHAR* Ready[3];   // what has to be in place
};
extern const FFestival Festivals[CountFestivals];
int FestivalOn(int Day);                    // EFestival for a calendar day, or NoFestival
bool WhaleSeason(int Day);                  // they pass by in the dry months
int NextFestival(int Day,int& Starts);      // the one running or coming up, and the day it starts
bool FestivalReady(const FSim& G,int Festival,int Item); // one of the three preparations
FIntPoint FestivalGround(const FSim& G);    // cell the crowd gathers around on the main island
bool FestivalOpen(const FSim& G);           // today is a festival and it is running right now
}

// Calendar, birthdays and seasonal festivals.
USTRUCT()
struct FTIFestivals
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> BestScore; // per festival: preparations in place the best time, 0 to 3
    UPROPERTY() int32 LastJoined=0;      // day
    UPROPERTY() int32 Held=0;            // festivals that went off well
    UPROPERTY() int32 PlayedDay=0;       // the boss joined in by hand on this day
    UPROPERTY() TArray<int32> BestStars; // per festival, the best game
};
