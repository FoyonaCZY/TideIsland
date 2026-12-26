#pragma once
#include "CoreMinimal.h"
#include "IslandModules.h"
#include "IslandRegulars.generated.h"

struct FTISession;
struct FTIGuest;
struct FTILand;

// Regulars: ten guests with a name and a face who keep coming back. They remember what was said and what was promised.
namespace Tide
{
struct FSim;
enum ERegular : int { RegTang, RegGu, RegPair, RegTeacher, RegAngler, RegAunt, RegSurfer, RegVlog, RegBusy, RegKid, CountRegulars };
// What somebody would like to find next time, in terms the island can check.
enum EWish : int { WishBuild /* Arg = building kind */, WishSell /* Arg = product */, WishCheap /* Arg = shop kind */, WishNoon, WishLate };
struct FRegularWish {int Kind=0,Arg=0;const TCHAR* Ask=nullptr;const TCHAR* Thanks=nullptr;const TCHAR* Sigh=nullptr;};
struct FRegularChoice {const TCHAR* Say=nullptr;const TCHAR* Answer=nullptr;int Bond=0,Yuan=0;};          // Yuan: what it costs the till, below nothing it comes in
struct FRegularVisit {int Size=1,Needs=-1;const TCHAR* Hello=nullptr;FRegularChoice A,B;};               // Needs: a building that has to stand, or the story waits
struct FRegularInfo
{
    const TCHAR* Name;
    const TCHAR* Tag;          // one line for the card
    int Type;                  // EGuest
    int Face,Second,Third;     // portrait numbers of the party
    int First,Every,Needs;     // earliest day, days between two visits, a building that brings them here
    int Love;                  // product they are treated to
    const TCHAR* Treat;        // what they say to that
    const TCHAR* Deal;         // the boss promised something
    const TCHAR* Honest;       // the boss said it cannot be done
    const TCHAR* When;         // asked when they come again
    int Teller;                // main villager who tells the chat they are here
    const TCHAR* Gossip;
    FRegularVisit Visits[4];
    FRegularWish Wishes[4];
    const TCHAR* Later[4];     // small talk once the story is told
    const TCHAR* Posts[2];     // reviews with four or five stars
    EBonus Bonus;double Value;const TCHAR* Perk;   // what an old friend does for the island
};
extern const FRegularInfo Regulars[CountRegulars];
constexpr int BondKnown=20,BondRegular=45,BondFriend=70;
const TCHAR* BondName(int Bond);

int RegularBy(const FTISession& S,int Guest);          // who that guest is, or -1
const FTIGuest* RegularGuest(const FSim& G,int Who);   // on the island right now, or null
bool RegularMet(const FTISession& S,int Who);          // we already talked today
bool WishGranted(const FSim& G,const FRegularWish& Wish);
int NextWish(const FSim& G,int Who);                   // what they would ask for now, or -1
FString RegularHello(const FSim& G,int Who,bool Again=false); // paragraphs, quotes are speech and the rest is told. Again: not the first word today
bool StoryPending(const FSim& G,int Who);              // the hello ends with a question to the boss
// Everything the boss does. Answers false when it is refused.
bool GreetRegular(FSim& G,int Who);                    // first word of the visit: promises are looked at here
bool AnswerRegular(FSim& G,int Who,int Choice,FString& Reply);
bool TreatRegular(FSim& G,int Who,FString& Reply);
FString TreatIssue(const FSim& G,int Who);             // empty when it can be done
bool PromiseRegular(FSim& G,int Who,int Wish);
FString RegularNext(const FSim& G,int Who);            // when they come again, in words
void CallOver(FSim& G,int Who);                        // stops and waits for the boss
bool InviteRegular(FSim& G,int Who);                   // makes them land right now. Tests and review pictures only
void RegularLeaves(FSim& G,const FTIGuest& Guest,int Stars);
const TCHAR* RegularPost(int Who,int Line);
}

USTRUCT()
struct FTIRegular
{
    GENERATED_BODY()
    UPROPERTY() int32 Visits=0;
    UPROPERTY() int32 Step=0;      // parts of their story told
    UPROPERTY() int32 Choices=0;   // bit per part: which answer the boss gave
    UPROPERTY() int32 Bond=0;
    UPROPERTY() int32 Next=0;      // day of the next visit
    UPROPERTY() int32 Guest=0;     // FTIGuest::Id while they are here
    UPROPERTY() int32 Greeted=0;   // day of the last word
    UPROPERTY() int32 Told=0;      // day the last part was told
    UPROPERTY() int32 Treated=0;   // day of the last treat
    UPROPERTY() int32 Wish=-1;     // promised, index into Wishes
    UPROPERTY() int32 Granted=0;   // bit per wish they have said thanks for
    UPROPERTY() int32 Broken=0;    // promises not kept, in a row
    UPROPERTY() int32 Kept=0;      // -1 broken, 1 kept: the last promise, looked at on this visit
    UPROPERTY() int32 KeptWish=-1;
    UPROPERTY() int32 Stars=0;     // their last review
    UPROPERTY() int32 Missed=0;    // visits nobody talked to them, in a row
    UPROPERTY() int32 Lives=0;     // person id once they have moved here
};
USTRUCT()
struct FTIRegulars
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<FTIRegular> All;
};
