#include "HarborAtlas.h"
#include "HarborFreight.h"
#include "HarborGoods.h"
#include "HarborManual.h"
#include "HarborPeople.h"
#include "HarborPlace.h"
#include "HarborRest.h"
#include "HarborTasks.h"
#include "HarborWorks.h"
#include "IslandCaptain.h"
#include "IslandModules.h"

// Interface pages that need commands and a hand in the world, but no state in a save.
namespace Tide
{
struct FPageModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Pages");}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override
    {
        return Harbor::PlaceCommand(P,Command,A,B)||Harbor::PeopleCommand(P,Command,A,B)||
            Harbor::GoodsCommand(P,Command,A,B)||Harbor::FreightCommand(P,Command,A,B)||
            Harbor::AtlasCommand(P,Command,A,B)||Harbor::RestCommand(P,Command,A,B);
    }
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::PeopleTick(P);Harbor::GoodsTick(P);Harbor::AtlasTick(P,Dt);}
    bool Screen(AHarborHUD& UI,EPage Page)override
    {
        return Harbor::PlacePages(UI,Page)||Harbor::PeoplePages(UI,Page)||Harbor::GoodsPages(UI,Page)||
            Harbor::FreightPages(UI,Page)||Harbor::TaskPages(UI,Page)||Harbor::AtlasPages(UI,Page)||Harbor::RestPages(UI,Page)||
            Harbor::WorkPages(UI,Page)||Harbor::ManualPages(UI,Page);
    }
};
FModule& PageModule()
{
    static FPageModule Module;
    return Module;
}
}
