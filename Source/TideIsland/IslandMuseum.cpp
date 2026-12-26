#include "IslandMuseum.h"
#include "HarborFishing.h"
#include "IslandCaptain.h"
#include "IslandFishModels.h"
#include "IslandFishing.h"
#include "IslandGroup.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandSim.h"

namespace Tide
{
const FTIPlace* Aquarium(const FSim& G,int* Island)
{
    for(int I=0;I<=Islands;++I)
    {
        const int Which=I?I-1:G.S.Local;if(I&&Which==G.S.Local)continue;
        if(G.S.Lands.IsValidIndex(Which))for(const auto& B:G.S.Lands[Which].Places)if(B.Kind==Museum&&B.Ready()){if(Island)*Island=Which;return &B;}
    }
    return nullptr;
}
int TankKinds(const FSim& G){int N=0;for(int V:G.S.Museum.Tank)N+=V>0;return N;}
int TicketExtra(int Kinds){return Kinds/KindsPerStep*10;}
double TankPull(int Kinds){return FMath::Min(Kinds,RealFish)*.004;}
bool CanDonate(const FSim& G,int Species,int Length,FString* Why)
{
    auto No=[&](const TCHAR* Text){if(Why)*Why=Text;return false;};
    if(Species<0||IsRubbish(Species))return No(TEXT("不可捐赠杂物"));
    if(!Aquarium(G))return No(TEXT("需先建海洋馆"));
    if(G.S.Museum.Tank.IsValidIndex(Species)&&G.S.Museum.Tank[Species]>=Length)return No(TEXT("馆内已有更大个体"));
    return true;
}
static void PriceTickets(FSim& G){const int Extra=TicketExtra(TankKinds(G));for(auto& Shop:G.S.Market.Shops)if(G.S.Lands.IsValidIndex(Shop.Island)){const auto* B=G.S.Lands[Shop.Island].ById(Shop.Place);Shop.Extra=B&&B->Kind==Museum?Extra:0;}}
bool DonateFish(FSim& G,int Species,int Length)
{
    FString Why;if(!CanDonate(G,Species,Length,&Why))return G.Fail(Why);
    auto& M=G.S.Museum;const auto& F=FishInfo(Species);const int Before=TicketExtra(TankKinds(G)),Old=M.Tank[Species];
    M.Tank[Species]=Length;if(!Old)M.Since[Species]=G.S.Day;
    const int Kinds=TankKinds(G),Extra=TicketExtra(Kinds);
    if(!Old)
    {
        G.Award(14+F.Rarity*8,F.Rarity>=2?1:0);
        G.Report(Extra>Before?FString::Printf(TEXT("%s已入馆，门票 +%d"),F.Name,Extra):FString::Printf(TEXT("%s已入馆（共 %d 种）"),F.Name,Kinds));
        if(Species==BigOne)Talk(G,TopicFish,6);
        else if(Kinds==1)Talk(G,TopicFish,2,F.Name);
        else if(Kinds==RealFish/2)Talk(G,TopicFish,3);
        else if(Kinds==RealFish)Talk(G,TopicFish,4);
    }
    else {G.Award(6);G.Report(FString::Printf(TEXT("已刷新馆藏尺寸  %s"),*FishSize(Length)));}
    PriceTickets(G);++G.Revision;++G.SceneRevision;return true;
}
struct FMuseumModule final:FModule
{
    int Last=-1;
    const TCHAR* Id()const override{return TEXT("Museum");}
    void Begin(FSim& G)override
    {
        auto& M=G.S.Museum;for(auto* List:{&M.Tank,&M.Since})if(List->Num()<FishKinds())List->SetNumZeroed(FishKinds());
        if(!M.Started)M.Started=G.S.Day;
    }
    void Hour(FSim& G,int Island)override{(void)Island;PriceTickets(G);}
    void Cast(AIslandCaptain& P,double Time)override
    {
        Harbor::TankCast(P,Time);
        auto& Show=Clay::FishExhibit();const auto& Tank=P.Game.S.Museum.Tank;if(Show.Num()==TankKinds(P.Game)&&int(Time)==Last)return;
        Last=int(Time);Show.Reset();for(int I=0;I<Tank.Num();++I)if(Tank[I]>0)Show.Add({I,Tank[I]});
    }
    double Bonus(const FSim& G,EBonus Kind,int A,int Island)const override
    {
        if(Kind!=EBonus::Demand||!G.S.Lands.IsValidIndex(Island))return 0;
        const int Kinds=TankKinds(G);if(!Kinds)return 0;
        for(const auto& B:G.S.Lands[Island].Places)if(B.Kind==Museum&&B.Ready())return TankPull(Kinds);
        return 0;
    }
    bool Valid(const FTISession& S)const override
    {
        for(const auto* List:{&S.Museum.Tank,&S.Museum.Since}){if(List->Num()>FishKinds())return false;for(int V:*List)if(V<0||V>100000)return false;}
        return true;
    }
};
FModule& MuseumModule()
{
    static FMuseumModule Module;
    return Module;
}
}
