#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Harbor
{
bool AbroadPages(AHarborHUD& UI,EPage Page);
bool AbroadCommand(AIslandCaptain& P,FName Command,int A,int B);
}
