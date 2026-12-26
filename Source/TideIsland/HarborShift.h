#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// The counter game on screen: orders over the heads, rings on the burners, the shop itself behind it.
namespace Harbor
{
bool ShiftCommand(AIslandCaptain& P,FName Id,int A,int B);
bool ShiftPages(AHarborHUD& UI,EPage Page);
void ShiftTick(AIslandCaptain& P,float Dt);
void ShiftCast(AIslandCaptain& P,double Time); // guests at the counter and the boss behind it
}
