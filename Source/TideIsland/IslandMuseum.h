#pragma once
#include "CoreMinimal.h"
#include "IslandMuseum.generated.h"

struct FTIPlace;
namespace Tide
{
struct FSim;
// The aquarium shows what the boss has given: one of each kind, always the longest one so far.
constexpr int KindsPerStep=3;                                     // this many new kinds make every ticket 10 yuan dearer
const FTIPlace* Aquarium(const FSim& G,int* Island=nullptr);      // a finished one, on this island first
int TankKinds(const FSim& G);
bool CanDonate(const FSim& G,int Species,int Length,FString* Why=nullptr);
bool DonateFish(FSim& G,int Species,int Length);
int TicketExtra(int Kinds);                                       // yuan on top of every ticket
double TankPull(int Kinds);                                       // share of extra guests on an island with an aquarium
}
// Fish that live in the aquarium.
USTRUCT()
struct FTIMuseum
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Tank;   // millimetres per species, 0 = not here
    UPROPERTY() TArray<int32> Since;  // day it moved in
};
