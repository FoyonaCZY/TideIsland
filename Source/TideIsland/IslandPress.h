#pragma once
#include "CoreMinimal.h"
#include "IslandPress.generated.h"

// The daily paper of a country with one printing machine.
USTRUCT()
struct FTIStory
{
    GENERATED_BODY()
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Icon=0;             // Harbor::EIcon
    UPROPERTY() int32 Weight=0;           // the heaviest one leads
    UPROPERTY() FString Text;
    UPROPERTY() bool Good=true;
};
USTRUCT()
struct FTIPress
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<FTIStory> Stories; // newest first
    UPROPERTY() TArray<int32> Odd;        // notes that have been printed lately
    UPROPERTY() int32 Read=0;             // the last day the president has seen
    UPROPERTY() int32 Crowd=0;            // the last round number of citizens that was worth a headline
};
namespace Tide
{
struct FSim;
void Print(FSim& G,int Icon,int Weight,const FString& Text,bool Good=true);
TArray<const FTIStory*> PaperOf(const FSim& G,int Day);      // the heaviest first
int Unread(const FSim& G);                                   // stories since the president last looked
}
