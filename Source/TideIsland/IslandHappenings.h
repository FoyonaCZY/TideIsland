#pragma once
#include "CoreMinimal.h"
#include "IslandHappenings.generated.h"

// Kept because it is part of every saved game. What came up in the resort is gone, see IslandAffairs.h.
USTRUCT()
struct FTILater
{
    GENERATED_BODY()
    UPROPERTY() int32 Deal=0;
    UPROPERTY() int32 Choice=0;
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Ref=0;
    UPROPERTY() int32 Value=0;
};
USTRUCT()
struct FTISway
{
    GENERATED_BODY()
    UPROPERTY() int32 Kind=0;    // 0 guests who want to come, 1 wholesale prices, 2 speed at the counters
    UPROPERTY() int32 Percent=0;
    UPROPERTY() int32 Until=0;   // last day
    UPROPERTY() int32 From=0;    // minutes of the day, 0 to 0 = all day
    UPROPERTY() int32 To=0;
};
// Things that come up: people at the door, what they want, and what it leads to days later.
USTRUCT()
struct FTIHappenings
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Next=-1;          // what is going to come up today
    UPROPERTY() int32 At=0;             // and when
    UPROPERTY() int32 Subject=0;        // the person, shop or review it is about
    UPROPERTY() TArray<int32> Seen;     // times per deal
    UPROPERTY() TArray<FTILater> Later;
    UPROPERTY() TArray<FTISway> Sways;
    UPROPERTY() FString Answer;         // how the last one turned out, until it has been read
    UPROPERTY() int32 Answered=-1;      // which deal that was
    UPROPERTY() int32 GainMoney=0;
    UPROPERTY() int32 GainFame=0;
    UPROPERTY() int32 GainMood=0;
    UPROPERTY() int32 Party=0;          // people of a booked group who have gone home
    UPROPERTY() int32 PartyMood=0;
    UPROPERTY() int32 PartySize=0;
    UPROPERTY() int32 PartyDay=0;
    UPROPERTY() bool Cat=false;         // the cat stayed
    UPROPERTY() bool Badge=false;       // and has a staff badge
    UPROPERTY() bool Bike=false;        // the scooter in the sea is a sight now
};
