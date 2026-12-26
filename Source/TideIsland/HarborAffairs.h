#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Harbor
{
bool AffairPages(AHarborHUD& UI,EPage Page);
bool AffairCommand(AIslandCaptain& P,FName Command,int A,int B);
}
