#pragma once
#include "CoreMinimal.h"

struct FTIPerson;
struct FTILand;
namespace Tide
{
struct FSim;
// What somebody has to say when the president stops by: their own trouble first, then the country's, then small talk.
FString CitizenSays(const FSim& G,const FTILand& L,const FTIPerson& R);
}
