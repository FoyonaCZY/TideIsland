#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
struct FTIPerson;
struct FTILand;
namespace Tide {struct FSim;struct FLauncher;}

namespace Harbor
{
bool StaffCommand(AIslandCaptain& P,FName Id,int A,int B);
bool StaffPages(AHarborHUD& UI,EPage Page);
bool StaffLauncher(const Tide::FSim& G,Tide::FLauncher& Out);
FString StaffQuote(const Tide::FSim& G,const FTILand& L,const FTIPerson& R); // what they would say right now
}
