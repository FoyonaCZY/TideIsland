#pragma once
#include "HarborShops.h"

class AHarborHUD;
enum class EPage : uint8;
namespace Tide {struct FSim;}

// What there is to do: the way to the top of the chart, orders with a deadline that runs, the jobs of the week, what has been
// found so far, medals, and what happened lately.
namespace Harbor
{
struct FGoal
{
    FString Label;int Value,Target,Icon,Kind=-1;FFix Fix;  // Kind: a building to draw instead of the icon
    bool Rank=false,Stars=false,Percent=false;
    bool Done()const{return Rank?Value<=Target:Value>=Target;}
    double Share()const{return Rank?(Done()?1.:FMath::Clamp(1.-(Value-Target)/38.,.03,1.)):FMath::Clamp(double(Value)/FMath::Max(1,Target),0.,1.);}
    FString Count()const; // 3 / 10
};
TArray<FGoal> GoalsNow(const Tide::FSim& G);
bool TaskPages(AHarborHUD& UI,EPage Page);
}
