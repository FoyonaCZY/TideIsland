#include "IslandPerks.h"
#include "IslandSim.h"

namespace Tide
{
void Feat(FSim& G,int Id,int By)
{
    auto& F=G.S.Perks.Feats;F.SetNumZeroed(CountFeats);if(F.IsValidIndex(Id))F[Id]=FMath::Clamp(F[Id]+By,0,100000000);
}
}
