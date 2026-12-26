#pragma once
#include "CoreMinimal.h"

class AHarborHUD;
class AIslandCaptain;
enum class EPage : uint8;

// The market: who earns, who works, who rents, who owes. And the desk with what people propose.
namespace Harbor
{
bool EconomyPages(AHarborHUD& UI,EPage Page);
bool EconomyCommand(AIslandCaptain& P,FName Command,int A,int B);
void DeskRows(AHarborHUD& UI,double Right,double& Down);     // on the main screen
void MarketSigns(AHarborHUD& UI);                             // lots and empty shops waiting for somebody
}
