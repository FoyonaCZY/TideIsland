#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// Weekly chart, promotion, wholesale and the calendar.
namespace Harbor
{
bool CompanyCommand(AIslandCaptain& P,FName Id,int A,int B);
bool CompanyPages(AHarborHUD& UI,EPage Page);
}
