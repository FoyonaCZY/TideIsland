#pragma once
#include "CoreMinimal.h"

struct FTIPerson;
struct FTILand;
namespace Tide {struct FSim;}

// What somebody on the island says when the boss stands in front of them. Everything here is about something that is true
// right now: the mood, the empty pocket, tomorrow's weather, the shop with the queue. Only reads.
namespace Harbor
{
struct FComplaint {FString Label;int Why=-1,Value=0,Kind=-1;}; // Kind: the building that would settle it, -1 = none
FString TalkHello(const Tide::FSim& G,const FTILand& L,const FTIPerson& R);
FString TalkHow(const Tide::FSim& G,const FTILand& L,const FTIPerson& R,FComplaint& Worst);
FComplaint WorstOf(const Tide::FSim& G,const FTILand& L,const FTIPerson& R);
FString TalkWish(const Tide::FSim& G,const FTIPerson& R);
FString TalkNews(const Tide::FSim& G,const FTILand& L,const FTIPerson& R,int Round);
FString TalkThanks(const Tide::FSim& G,const FTIPerson& R);
FString TalkRaise(const Tide::FSim& G,const FTIPerson& R);
FString TalkRest(const Tide::FSim& G,const FTIPerson& R);
FString TalkHeard(const Tide::FSim& G,const FTIPerson& R,bool Wanted,bool Stays); // Wanted: they had said they would leave
const TCHAR* TalkPromise(int Kind);                                               // the boss: 我去盖净水站
}
