#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Harbor
{
bool StampPages(AHarborHUD& UI,EPage Page);
bool StampCommand(AIslandCaptain& P,FName Command,int A,int B);
}
