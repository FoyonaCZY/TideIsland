#pragma once
#include "IslandData.h"

namespace Tide
{
constexpr int PortraitVariants=144;
struct FAvatar
{
    int Skin=0,Coat=0,Hair=0,Hat=0,Age=35;
};
inline int PortraitIndex(const FTIPerson& Person)
{
    return (Person.Age<18?48:Person.Age>65?96:0)+(FMath::Abs(Person.Color)%12)*4+FMath::Abs(Person.Trait)%4;
}
inline FAvatar Avatar(int Index)
{
    Index=FMath::Clamp(Index,0,PortraitVariants-1);
    const int Band=Index/48,N=Index%48;
    FAvatar Result;
    Result.Coat=N/4;Result.Hair=N%4;
    Result.Skin=(Result.Coat+Result.Hair*3)%6;
    Result.Hat=N%7==0?1:N%11==0?3:0;
    Result.Age=Band==1?13:Band==2?72:35;
    return Result;
}
}

