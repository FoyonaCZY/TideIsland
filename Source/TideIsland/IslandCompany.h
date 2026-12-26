#pragma once
#include "CoreMinimal.h"
#include "IslandCompany.generated.h"

struct FTISession;

// Where we stand among the forty island nations of the world, going viral, and paid promotion.
namespace Tide
{
struct FSim;
constexpr int RivalCount=39;                // other destinations on the chart
constexpr int MajorRivals=5;                // the ones with a boss who talks back
const TCHAR* RivalName(int Index);
const TCHAR* RivalBoss(int Index);          // only for the major ones
int OwnScore(const FSim& G);                // what the chart would give us with this week's numbers
int RankOf(const FTISession& S,int Score);  // 1 = first
TArray<int> Chart(const FSim& G);           // rival indices best first, -1 where we stand
int LicenceFee(const FSim& G,int Quarter);   // tens of yuan, seasons counted from the start of the contract
int LicenceDay(const FSim& G);              // evening on which the next fee is collected
double CompanyPull(const FTISession& S);    // factor on the number of people who want to come
enum EPromo : int { PromoCoupon, PromoAds, PromoBlogger, CountPromos };
struct FPromo {const TCHAR* Label;const TCHAR* Info;int Cost;}; // tens of yuan
extern const FPromo Promos[CountPromos];
bool Promote(FSim& G,int Promo);
FString PromoState(const FTISession& S,int Promo); // empty when it can be bought now
}

USTRUCT()
struct FTICompany
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 LicencePaid=0;  // seasons settled
    UPROPERTY() int32 LicenceLate=0;  // days overdue
    UPROPERTY() int32 First=0;        // our score on the first day, the others are lined up around it
    UPROPERTY() int32 Rank=37;
    UPROPERTY() int32 LastRank=37;
    UPROPERTY() int32 BestRank=37;
    UPROPERTY() int32 WeekGuests=0;
    UPROPERTY() int32 LastWeek=0;     // guests in the week the chart was made from
    UPROPERTY() int32 BusiestDay=0;   // most guests ever on one day
    UPROPERTY() int32 Trend=0;        // days left of being all over the internet
    UPROPERTY() int32 Trended=0;
    UPROPERTY() int32 DawnFame=0;
    UPROPERTY() int32 Coupon=0;       // days left
    UPROPERTY() int32 Invite=0;       // a paid blogger is on the next boat
    UPROPERTY() int32 InviteDay=0;
    UPROPERTY() TArray<int32> Rivals; // scores this week
};
