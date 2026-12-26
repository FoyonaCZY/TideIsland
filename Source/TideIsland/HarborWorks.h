#pragma once
#include "CoreMinimal.h"

class AHarborHUD;
enum class EPage : uint8;

// The six big projects: what they turn into step by step, what the next step costs, and what it brings in the end.
namespace Harbor
{
bool WorkPages(AHarborHUD& UI,EPage Page);
}
