#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
namespace Tide
{
// Somebody who presses anything, in any order: -TideVerify -TideMonkey=7. Looks for crashes, rules that end up invalid,
// buttons nobody answers and pages without a way out. True while it is in charge of the run.
bool RunMonkey(AIslandCaptain& P);
}
