#pragma once
#include "CoreMinimal.h"
#include "IslandAffairs.generated.h"

// Matters that land on the president's desk: somebody stands there and wants an answer by tomorrow.
USTRUCT()
struct FTIAffairs
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Next=8;             // the day the next one may come up
    UPROPERTY() int32 Until=0;            // the day the one on the desk goes away by itself
    UPROPERTY() TArray<int32> Seen;       // the day each of them was last on the desk
    UPROPERTY() int32 Answered=-1;        // the option taken, until the outcome has been read
    UPROPERTY() bool Lucky=true;
    UPROPERTY() int32 Settled=0;          // so far
};
namespace Tide
{
struct FSim;
enum EGain : int { GainYuan, GainDollars, GainMood, GainFame, GainFaction, GainBond, GainTrust, GainReef, GainFish, GainPeople, GainGoods, CountGains };
struct FAffairGain {int What=GainYuan,N=0,A=0;};               // money in tens. A: faction, country or item
struct FAffairAnswer
{
    const TCHAR* Text=nullptr;
    TArray<FAffairGain> Gains;
    int Odds=100;                                         // percent that it goes well
    TArray<FAffairGain> Otherwise;                             // and if it does not
    const TCHAR* Well=nullptr;const TCHAR* Badly=nullptr; // how it turned out, in a sentence
};
struct FAffair
{
    const TCHAR* Title;
    const TCHAR* Who;
    int Face;
    int Picture;                                          // Harbor::EIcon
    const TCHAR* Speech;
    TArray<FAffairAnswer> Answers;
    int From=0;                                           // goals done before it can happen
    int Needs=-1;                                         // a building that has to stand
};
const TArray<FAffair>& Affairs();
const FAffair* AffairNow(const FSim& G);
FString AffairIssue(const FSim& G,int Answer);            // why this answer is out of reach, empty = fine
bool Decide(FSim& G,int Answer);
FString GainText(const FAffairGain& Gain);                     // 心情 +4
int GainIcon(const FAffairGain& Gain);
bool GainGood(const FAffairGain& Gain);
}
