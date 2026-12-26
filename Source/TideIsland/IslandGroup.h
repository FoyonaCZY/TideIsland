#pragma once
#include "CoreMinimal.h"
#include "IslandGroup.generated.h"

namespace Tide
{
struct FSim;
// Voices in the chat of the cabinet. The members count down from FirstMember in the order of Tide::Cabinet.
enum ESpeaker : int { VillageHead=-1 /* the president */, SystemLine=-3, FirstMember=-10 };
struct FMember {const TCHAR* Name;const TCHAR* Office;int Face;};
enum EMember : int { Baker, FishMinister, SchoolMinister, WorksMinister, Banker, TourMinister, Pupil, Elder, ForeignMinister, OldPresident, CountMembers };
extern const FMember Cabinet[CountMembers];
enum ETopic : int
{
    TopicDawn, TopicChat, TopicRain, TopicGale, TopicHeat, TopicOpen, TopicCrowd, TopicBad, TopicGood, TopicWater, TopicPower, TopicWaste, TopicFood,
    TopicUp, TopicPassed, TopicDown, TopicTrend, TopicFee, TopicFestival, TopicNewcomer, TopicBaby, TopicCombo, TopicChapter, TopicPacket, TopicReply,
    TopicLeaving, TopicStays, TopicTrained, TopicRest /* key: days off a week */,
    TopicVote, TopicElected, TopicTax /* key 1 up, 0 down */, TopicPrint, TopicDevalue, TopicPoor, TopicEnvoy, TopicDeal, TopicRights, TopicPoacher, TopicCable, TopicRocket /* key 1 up, 0 down */, TopicRoute, TopicFire /* key 1 saved, 0 lost */, TopicFever, TopicFlood, TopicLevel, TopicMatch /* key 1 won, 0 lost */, TopicStamp /* key 2 upside down */,
    TopicStorm /* key 0 three days off, 1 tomorrow, 2 here, 3 the eye, 4 over, 5 brushed past, 6 turned away. {N} its name */,
    TopicFish /* key 0 the fish of 1.2 metres is out, 1 something rare {N} {M}, 2 the first one in the aquarium {N}, 3 fourteen kinds, 4 all of them, 5 slippers, 6 the big one moved in, 7 a puffer, 8 whose hooks */, CountTopics
};
// Any feature may post a single line. Speaker is FirstMember-EMember or an ESpeaker value.
void Say(FSim& G,int Speaker,const FString& Text);
// Starts a conversation about something. {N}, {M}, {R} in the texts are replaced.
bool Talk(FSim& G,int Topic,int Key=-1,const FString& N=FString(),const FString& M=FString(),const FString& R=FString());
void FlushChat(FSim& G);                // moves messages whose time has come into the chat
bool HurryChat(FSim& G);                // the next one right now, for somebody who is reading along
bool QuickReply(FSim& G,int Which);
extern const TCHAR* QuickReplies[4];
inline int MainVillager(const FSim&,int){return 0;}      // for modules of the resort that are no longer played
inline bool SendPacket(FSim&,int){return false;}
}

USTRUCT()
struct FTIGroupLine
{
    GENERATED_BODY()
    UPROPERTY() int32 Speaker=0;
    UPROPERTY() FString Name;   // kept, so history survives people leaving
    UPROPERTY() FString Text;
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Minute=0;
    UPROPERTY() int32 Kind=0;   // 0 text, 1 red packet: Text is "name=yuan;name=yuan"
    UPROPERTY() int32 Face=0;   // portrait
};
// The island group chat.
USTRUCT()
struct FTIGroup
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<FTIGroupLine> Lines; // newest last
    UPROPERTY() TArray<FTIGroupLine> Soon;  // people are still typing
    UPROPERTY() TArray<int32> Told;         // how often each conversation has been used
    UPROPERTY() int32 Unread=0;
    UPROPERTY() int32 Count=0;              // lines ever
    UPROPERTY() int32 PacketDay=0;
    UPROPERTY() int32 ReplyDay=0;
    UPROPERTY() int32 Today=0;              // conversations started today
    UPROPERTY() TArray<int32> Taxes;        // as they were when somebody last spoke about them
};
