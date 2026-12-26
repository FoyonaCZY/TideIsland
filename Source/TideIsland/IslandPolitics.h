#pragma once
#include "CoreMinimal.h"
#include "IslandPolitics.generated.h"

struct FTIPerson;

// Something one of the six groups wants, and until when.
USTRUCT()
struct FTIDemand
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Faction=0;
    UPROPERTY() int32 Kind=0;             // Tide::EDemand
    UPROPERTY() int32 Target=0;           // building, tax, law or measure, depending on the kind
    UPROPERTY() int32 Many=1;             // buildings that have to stand, percent the tax may be, value of the measure
    UPROPERTY() int32 Line=0;             // what they say, an index into Tide::Pleas
    UPROPERTY() int32 Since=0;
    UPROPERTY() int32 Due=0;
    UPROPERTY() bool Promised=false;      // from the campaign, it counts double
};
USTRUCT()
struct FTIPolitics
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Faith;      // one per Tide::EFaction, 0 to 100
    UPROPERTY() int32 Support=60;         // the whole country, 0 to 100
    UPROPERTY() TArray<int32> Log;        // support of the last 56 days, newest first
    UPROPERTY() int32 Laws=0;             // a bit per Tide::ELaw
    UPROPERTY() TArray<int32> LawDay;     // when each was last switched
    UPROPERTY() TArray<FTIDemand> Demands;
    UPROPERTY() int32 NextDemand=5;
    UPROPERTY() int32 LastWant=-1;
    UPROPERTY() int32 NextVote=56;
    UPROPERTY() int32 Terms=0;            // elections won
    UPROPERTY() int32 Met=0;
    UPROPERTY() int32 Broken=0;
    UPROPERTY() TArray<FTIDemand> Offers; // what one could promise in this campaign
    UPROPERTY() int32 Chosen=0;           // a bit per offer
    UPROPERTY() int32 Vote=0;             // percent of the last count
    UPROPERTY() int32 VoteDay=0;
    UPROPERTY() bool Lost=false;          // voted out, the game stands still
};
namespace Tide
{
struct FSim;
enum EFaction : int { Fishers, Workers, Merchants, Greens, Youth, Elders, CountFactions };
enum ELaw : int { LawExperts, LawSkilled, LawClosed, LawReserve, LawLunch, LawWage, LawPlastic, LawCurfew, LawCasino, LawBilingual, LawSunday, LawOffshore, LawPassport, LawFreePort, LawSunny, LawChild, LawCare, LawSkyline, CountLaws };
enum EDemand : int { DemandBuild, DemandTax, DemandLaw, DemandNumber, CountDemands };
enum EMeasure : int { MeasureFish, MeasureReef, MeasureJobless, MeasureSchooled, CountMeasures }; // for DemandNumber
struct FLaw
{
    const TCHAR* Name;
    const TCHAR* Info;       // the effect in a few words
    int Likes[CountFactions];
    int Daily;               // tens of our money for every ten people and day
    int From;                // stage of the country
};
extern const FLaw Laws[CountLaws];
struct FWant {int Faction,Kind,Target,Many;const TCHAR* Line;};
extern const FWant Pleas[];
extern const int PleaCount;
struct FFaithPart {int Value=0;const TCHAR* Label=nullptr;};
constexpr int CampaignDays=3;                                // before the vote
constexpr int MostPromises=3;
extern const TCHAR* FactionNames[CountFactions];
int FactionOf(const FSim& G,const FTIPerson& R);             // who somebody votes with
int FactionSize(const FSim& G,int Faction);                  // grown-ups
int FaithOf(const FSim& G,int Faction);
int FaithGoal(const FSim& G,int Faction,TArray<FFaithPart>* Parts=nullptr); // where it is heading, and why
int SupportOf(const FSim& G);                                // 0 to 100
void Sway(FSim& G,int Faction,int Points);                   // somebody liked or disliked something
bool LawOn(const FSim& G,int Law);
int LawRoom(const FSim& G);                                  // laws that can be in force at the same time
int LawCost(const FSim& G,int Law);                          // tens of our money a day
FString LawIssue(const FSim& G,int Law);                     // why it cannot be switched now, empty = fine
bool SetLaw(FSim& G,int Law,bool On);
int DemandNow(const FSim& G,const FTIDemand& D);             // where it stands, compare with Many
bool DemandDone(const FSim& G,const FTIDemand& D);
bool Campaigning(const FSim& G);
bool Promise(FSim& G,int Offer,bool On);
}
