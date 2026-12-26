#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Harbor
{
bool NationPages(AHarborHUD& UI,EPage Page);
bool NationCommand(AIslandCaptain& P,FName Command,int A,int B);
}
