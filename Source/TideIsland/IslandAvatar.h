#pragma once
#include "IslandData.h"

namespace Tide
{
// The portrait sheet holds 144 people. The first eight are the ones with a name everybody knows, the rest are
// 40 women, 40 men, 14 girls, 14 boys, 14 grandmothers and 14 grandfathers. The same index dresses the figure on the island.
constexpr int PortraitVariants=144;
constexpr int NamedFaces=8;
// People from outside who write, call or turn up. Their numbers are fixed in the texts and never go to a resident.
enum EOutsider : int { StudentSong=9, ShyGuest=18, BuyerChen=22, BossQiao=30, CoffeeGao=37, AgentKen=46, OfficeMeng=51, InspectorZheng=64, SupplierDu=77, ProducerXu=85, OldFan=101 };
bool Outsider(int Index);
struct FFaceBand {int First,Count;bool Woman;int Age;}; // Age: 0 child, 1 adult, 2 old
constexpr FFaceBand FaceBands[]={{8,40,true,1},{48,40,false,1},{88,14,true,0},{102,14,false,0},{116,14,true,2},{130,14,false,2}};
bool Womanly(const FString& Name);              // guessed from the characters people use for daughters
int PortraitIndex(const FTIPerson& Person);
}
