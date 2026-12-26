#pragma once
#include "CoreMinimal.h"

// What the ten goals ask for. The page, the card on the main screen and the reward all read this one list.
namespace Tide
{
struct FSim;
enum EAim : int { AimPeople, AimSupply, AimDollars, AimVisitors, AimTransit, AimRoutes, AimTerm, AimIslands, AimServices, AimRank };
struct FAim
{
    int What=AimPeople,Value=0,Target=1,Kind=-1;       // Kind: the building, or the service for AimSupply. Dollars in tens, services times ten
    bool Done()const{return What==AimRank?Value<=Target:Value>=Target;}
    double Share()const{return Done()?1.:What==AimRank?FMath::Clamp(1.-(Value-Target)/38.,0.,.98):FMath::Clamp(double(Value)/FMath::Max(1,Target),0.,.98);}
};
TArray<FAim> AimsOf(const FSim& G,int Goal);
}
