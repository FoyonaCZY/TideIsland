#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Harbor
{
bool TreasuryPages(AHarborHUD& UI,EPage Page);
bool TreasuryCommand(AIslandCaptain& P,FName Command,int A,int B);
}
