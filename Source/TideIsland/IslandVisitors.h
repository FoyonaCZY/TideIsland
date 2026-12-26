#pragma once
#include "CoreMinimal.h"
#include "IslandVisitors.generated.h"

struct FTISession;
struct FTILand;
struct FTIGuest;
struct FTIReview;

// The people who come over on the boat: who they are, what they want, where they go and what they write afterwards.
namespace Tide
{
struct FSim;
enum ELanding : int { ByFerry, ByPlane, ByCruise };
enum EGuest : int { GuestIdle, GuestWalking, GuestQueue, GuestInside, GuestLooking, GuestLeaving, GuestAsleep };
enum EGuestType : int { Couple, Family, Student, Worker, Retired6, Angler, Surfer, Blogger, Remote, CountGuestTypes };
// What sticks in somebody's mind. Complaints first, praise after Praise.
enum EMoment : int
{
    NoMoment, BadQueue, BadPrice, BadStock, BadClosed, BadUnmet, BadRoom, BadDirt, BadToilet, BadFar, BadNight, BadNoise, BadSignal, BadRain, BadStorm,
    Praise, GoodProduct, GoodView, GoodCheap, GoodRoom, GoodPlay, GoodClean, GoodStorm, CountMoments
};
struct FGuestType
{
    const TCHAR* Label;
    int Least,Most;        // people travelling together
    int Budget;            // yuan per person and day, without the bed
    int Bed;               // yuan per person they will pay for a night, 0 = never stays
    int Stay;              // percent who would like to stay
    int Patience;          // minutes in a queue
    int Share;             // how common, before season and shops
    int Want[7];           // per ENeed, percent of the usual pull
};
extern const FGuestType GuestTypes[CountGuestTypes];

constexpr int FirstTourists=4; // the day the first of them step off the ferry
int BoatSeats(const FTILand& L);              // people the ferries can bring in a day
double Attraction(const FSim& G,const FTILand& L);
double Demand(const FSim& G,const FTILand& L,int Day,int Weather); // people who would like to come
double WeekFactor(int Day);                   // quiet weekdays, busy weekends
const TCHAR* WeekdayName(int Day);
void PlanBoats(FSim& G,FTILand& L);           // each morning
void MoveGuests(FSim& G,FTILand& L,double Minutes);
void ThinkGuests(FSim& G,FTILand& L);         // every five minutes
void SettleGuests(FSim& G,FTILand& L);        // before the books close: beds, stranded guests
void Locals(FSim& G,FTILand& L,int Hour);     // residents eating and drinking out
FString GuestName(int Type,int Look);
FString ReviewText(const FSim& G,const FTIReview& Review);
int Stars(int Mood);
int LandGuest(FSim& G,FTILand& L,int Type,int Size); // one party in particular steps off the boat. Answers its id
int Expectation(const FTISession& S);         // points of mood that a good name costs with everybody who comes
constexpr int RatedPosts=80;                  // reviews that make the rating
constexpr int ClosedLate=100;                 // added to the need in a review about a closed door: it was in the evening
void PostReview(FSim& G,FTIReview Post);      // puts a review on the page and into the average
void AverageReviews(FTISession& S);
enum EReply : int { NoReply, ReplySorry, ReplyExplain, ReplyArgue };
bool ReplyTo(FSim& G,int Review,int How);     // answer a review as the boss. An apology refunds part of the money
int RefundFor(const FTIReview& Review);       // tens of yuan
FString ReplyText(const FTIReview& Review);
struct FGripe {int Moment=0,Info=-1,Place=0,Kind=-1,People=0,Island=0;};
TArray<FGripe> Gripes(const FTISession& S,int Days); // what guests complained about lately, most common first
double RatingFactor(const FTISession& S);
bool GuestVisible(const FSim& G,const FTIGuest& Guest);
FString GuestDoing(const FSim& G,const FTIGuest& Guest);
}

USTRUCT()
struct FTIGuest
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Island=0;
    UPROPERTY() int32 Type=0;
    UPROPERTY() int32 Size=1;
    UPROPERTY() int32 Look=0;
    UPROPERTY() int32 Expect=0;    // how much they had heard before they came. The better the name of the island, the pickier
    UPROPERTY() int32 Regular=0;   // ERegular + 1 for somebody with a name
    UPROPERTY() int32 By=0;        // Tide::ELanding, they leave the way they came
    UPROPERTY() int32 State=0;
    UPROPERTY() int32 Place=0;     // heading to, waiting at or inside
    UPROPERTY() int32 Need=-1;
    UPROPERTY() int32 Until=0;     // minute of the day the current thing ends
    UPROPERTY() int32 Waited=0;
    UPROPERTY() int32 Room=0;      // place id of the bed
    UPROPERTY() int32 LastDay=0;
    UPROPERTY() int32 LeaveAt=0;
    UPROPERTY() bool Invited=false; // a blogger we paid for
    UPROPERTY() bool Party=false;   // came with a company that booked the day
    UPROPERTY() int32 Budget=0;    // yuan left for the party today
    UPROPERTY() int32 Spent=0;
    UPROPERTY() int32 Mood=60;
    UPROPERTY() int32 Bad=0;       // EMoment and what it was about
    UPROPERTY() int32 BadPlace=0;
    UPROPERTY() int32 BadInfo=0;
    UPROPERTY() int32 BadWeight=0;
    UPROPERTY() int32 Good=0;
    UPROPERTY() int32 GoodPlace=0;
    UPROPERTY() int32 GoodInfo=0;
    UPROPERTY() int32 GoodWeight=0;
    UPROPERTY() FVector2D Position=FVector2D::ZeroVector;
    UPROPERTY() FVector2D Spot=FVector2D::ZeroVector;
    UPROPERTY() FIntPoint Goal=FIntPoint::ZeroValue;
    UPROPERTY() TArray<int32> Wants;
    UPROPERTY() TArray<int32> Seen; // place ids already visited
    int32 Note=-1,NoteAt=0;bool NoteBad=false; // icon over the head for a few minutes. Not saved
};
USTRUCT()
struct FTIReview
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Minute=0;
    UPROPERTY() int32 Island=0;
    UPROPERTY() int32 Type=0;
    UPROPERTY() int32 Look=0;
    UPROPERTY() int32 Stars=0;
    UPROPERTY() int32 Moment=0;
    UPROPERTY() int32 Info=0;      // product, need, minutes or people
    UPROPERTY() int32 Place=0;
    UPROPERTY() int32 Kind=-1;     // building kind, kept in case the place is gone later
    UPROPERTY() int32 Reply=0;     // 0 none, 1 apologised, 2 explained, 3 argued back
    UPROPERTY() int32 Gained=0;    // stars after our reply
    UPROPERTY() int32 Regular=0;   // ERegular + 1
    UPROPERTY() int32 Line=0;      // which wording, so the same complaint is not read twice in a row
};
USTRUCT()
struct FTIBoat
{
    GENERATED_BODY()
    UPROPERTY() int32 Island=0;
    UPROPERTY() int32 Minute=0;
    UPROPERTY() int32 People=0;
    UPROPERTY() int32 Type=-1; // all of one kind, or a booked group below that
    UPROPERTY() int32 By=0;    // Tide::ELanding
    UPROPERTY() bool Stay=false; // they have their furniture with them
};
USTRUCT()
struct FTIVisitorBook
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Rating=0;  // average of the latest fifty times ten, 0 = no reviews yet
    UPROPERTY() int32 Reviews=0; // number received
    UPROPERTY() int32 NextGuest=1;
    UPROPERTY() int32 Unread=0;
    UPROPERTY() int32 Buzz=0;    // reputation won or lost through reviews today
    UPROPERTY() TArray<int32> Told; // how often each EMoment has been written about
    UPROPERTY() TArray<FTIGuest> Guests;
    UPROPERTY() TArray<FTIReview> Posts; // newest first
    UPROPERTY() TArray<FTIBoat> Boats;   // still to come today
};
