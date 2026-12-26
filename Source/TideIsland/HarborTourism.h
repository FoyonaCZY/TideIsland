#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Harbor
{
bool TourismPages(AHarborHUD& UI,EPage Page);
bool TourismCommand(AIslandCaptain& P,FName Command,int A,int B);
}
