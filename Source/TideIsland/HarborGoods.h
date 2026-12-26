#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// Everything you own, in one place: what is in the backpack and the warehouse, what it is good for, what it fetches.
// And the kitchen table: what can be made right now, what is missing, several at once.
namespace Harbor
{
bool GoodsPages(AHarborHUD& UI,EPage Page);
bool GoodsCommand(AIslandCaptain& P,FName Id,int A,int B);
void GoodsTick(AIslandCaptain& P);
}
