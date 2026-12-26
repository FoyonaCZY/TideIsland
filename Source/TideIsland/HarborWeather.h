#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Tide {struct FSim;struct FLauncher;}

// The weather app: the week ahead, the tide of the day, and the map with the typhoon on it.
namespace Harbor
{
bool WeatherCommand(AIslandCaptain& P,FName Id,int A,int B);
bool WeatherPages(AHarborHUD& UI,EPage Page);
bool WeatherLauncher(const Tide::FSim& G,Tide::FLauncher& Out);
void StormSigns(AHarborHUD& UI); // marks what still lies about
}
