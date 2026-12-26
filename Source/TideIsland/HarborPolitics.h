#pragma once
#include "CoreMinimal.h"
#include "HarborShops.h"

class AIslandCaptain;
class AHarborHUD;
struct FTIDemand;
enum class EPage : uint8;
namespace Harbor
{
bool PoliticsPages(AHarborHUD& UI,EPage Page);
bool PoliticsCommand(AIslandCaptain& P,FName Command,int A,int B);
FString DemandText(const FTIDemand& D);   // 渔船码头 ×2
FFix DemandFix(const FTIDemand& D);       // where it is put right
}
