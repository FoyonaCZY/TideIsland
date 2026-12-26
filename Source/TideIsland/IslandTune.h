#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
namespace Tide
{
// The first start on a computer: the picture quality goes down one step at a time until the island runs smoothly, and stays there.
// Whoever picks a quality by hand is left alone.
void TuneQuality(AIslandCaptain& P);
// The engine quietly drops options for a file that does not exist yet, as on every new computer. Call this before writing.
void OpenOptions(const FString& File);
}
