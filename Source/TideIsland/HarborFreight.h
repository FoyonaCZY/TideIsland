#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// The three islands on a small sea: what each has too much of, what it lacks, the boats in between.
namespace Harbor
{
bool FreightPages(AHarborHUD& UI,EPage Page);
bool FreightCommand(AIslandCaptain& P,FName Id,int A,int B);
}
