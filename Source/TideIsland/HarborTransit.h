#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Harbor
{
bool TransitPages(AHarborHUD& UI,EPage Page);
bool TransitCommand(AIslandCaptain& P,FName Command,int A,int B);
}
