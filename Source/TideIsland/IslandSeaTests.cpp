#include "IslandTestKit.h"
#include "IslandSea.h"

// Every two weeks the highest tide comes over the low streets, unless something stands in its way.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideKingTideTest,"TideIsland.Simulation.SeaKingTide",TideKit::Flags)
bool FTideKingTideTest::RunTest(const FString&)
{
    FSim Base;TideKit::Rich(Base,828);Base.S.Sea.Rise=300;auto& There=Base.Here();
    for(int Day=1;Day<=60;++Day){TestEqual(TEXT("Every fourteenth day"),KingTide(Day),Day%14==0);TestEqual(TEXT("Only then the water comes"),FloodLevel(Base,Day)>0,Day%14==0);TestTrue(TEXT("The next one is announced"),NextKingTide(Day)>=Day&&NextKingTide(Day)<Day+14&&KingTide(NextKingTide(Day)));}
    TestTrue(TEXT("Every one a little higher"),FloodLevel(Base,28)>FloodLevel(Base,14));{FSim Late=Base;Late.S.Sea.Rise=9000;TestTrue(TEXT("But the island does not go under"),FloodLevel(Late,14)<=76.);}
    // A low lot by the shore that gets wet
    const double Level=FloodLevel(Base,14);FIntPoint Low(-99,-99);double Depth=0;
    for(int I=0;I<FMap::Size;++I){const FIntPoint C=FMap::Coords(I);if(!Floods(Base,There,C,Level)||!Base.Quote(Home,C).Issue.IsEmpty())continue;const double D=Level-Ground(0,Pt(C));if(D>Depth&&D<20){Depth=D;Low=C;}}
    if(!TestTrue(TEXT("There is low land where one may build"),Low.X>-90))return false;
    TestTrue(TEXT("The house is built"),Base.Build(Home,Low,0,0));const int House=There.Places.Last().Id;TideKit::Finish(Base);
    auto Tide=[&](FSim& G){if(!TideKit::Until(G,14))AddError(TEXT("The clock stands still"));return G.Here().ById(House)&&G.Here().ById(House)->Soaked;};
    {
        FSim G=Base;TideKit::Until(G,13,Dusk-1);TestFalse(TEXT("Dry the day before"),G.Here().ById(House)->Soaked);TestTrue(TEXT("Under water in the morning"),Tide(G));
        TestTrue(FString::Printf(TEXT("%d cells and %d buildings are wet"),G.S.Sea.Wet,G.S.Sea.WetPlaces),G.S.Sea.Wet>0&&G.S.Sea.WetPlaces>=1&&G.S.Sea.WetDay==14);TestTrue(TEXT("Somebody pays for the pumps"),G.S.Today.Flow[Events]<0);
        TideKit::Until(G,15);TestFalse(TEXT("Dry again the day after"),G.Here().Places.ContainsByPredicate([](const auto& B){return B.Soaked;}));TideKit::Sound(*this,G,TEXT("After the tide"));
    }
    {
        // A wall within two blocks keeps the lot dry, and only what lies behind it.
        FSim G=Base;const int Wall=TideKit::Put(G,SeaWall,Low);if(!TestTrue(TEXT("There is room for a wall"),Wall>0))return false;const FIntPoint At=G.Here().ById(Wall)->Cell;TestTrue(TEXT("Close to the house"),Range(At,Low)<=2);
        TestFalse(TEXT("The lot is safe"),Floods(G,G.Here(),Low,Level));TestFalse(TEXT("The house stays dry"),Tide(G));
        int Dry=0;for(int I=0;I<FMap::Size;++I){const FIntPoint C=FMap::Coords(I);if(Floods(Base,There,C,Level)==Floods(G,G.Here(),C,Level))continue;++Dry;TestTrue(TEXT("It protects two blocks around"),Range(C,At)<=2);}TestTrue(TEXT("The house is not the only thing behind it"),Dry>=1);
    }
    {
        // Mangroves take five centimetres each, twenty at the most.
        FSim G=Base;for(int I=0;I<4;++I)TideKit::Put(G,Mangrove,Low);int Trees=0;for(const auto& B:G.Here().Places)Trees+=B.Kind==Mangrove&&Range(B.Cell,Low)<=4;
        TestEqual(FString::Printf(TEXT("%d mangroves against %.1f centimetres"),Trees,Depth),Floods(G,G.Here(),Low,Level),Trees*5.<Depth);if(Trees*5.>=Depth)TestFalse(TEXT("Dry behind the trees"),Tide(G));
    }
    return true;
}
#endif
