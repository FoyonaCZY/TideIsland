#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// Build mode: a shelf of buildings along the bottom, facts about the one in hand, and what the lot under the pointer is worth.
namespace Harbor
{
bool BuildCommand(AIslandCaptain& P,FName Id,int A,int B);
bool BuildPages(AHarborHUD& UI,EPage Page);
int ShelfOf(int Kind); // where a building is found in the menu
}
