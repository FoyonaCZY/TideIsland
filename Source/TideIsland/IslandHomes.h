#pragma once
#include "IslandData.h"

namespace Tide
{
// Its owner lives there. A house that somebody put up to let is open to everyone, whoever it belongs to.
inline bool OwnHome(const FTILand& L,const FTIPlace& B)
{
    if(B.Owner<=0)return false;
    const auto* Owner=L.Person(B.Owner);return Owner&&Owner->Home==B.Id;
}
// An ordinary address: the middle one of all homes by the value of the ground
inline FIntPoint UsualLot(const FTILand& L)
{
    TArray<TPair<int,FIntPoint>> All;for(const auto& B:L.Places)if(IsHome(B.Kind))All.Emplace(int(L.Value(B.Cell)),B.Cell);
    if(All.IsEmpty())return L.Dock+FIntPoint(6,0);
    All.StableSort([](const auto& A,const auto& B){return A.Key<B.Key;});return All[All.Num()/2].Value;
}
}
