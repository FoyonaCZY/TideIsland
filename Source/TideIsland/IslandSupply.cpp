#include "IslandSupply.h"
#include "IslandCaptain.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandSim.h"

namespace Tide
{
int WholesalePrice(const FSim& G,int Item,bool Drone)
{
    if(!Storable(Item))return 0;
    const double Rate=(Drone?1.6:1.2)*FMath::Clamp(1.-G.Bonus(EBonus::BuyDiscount,Item),.5,1.2)*FMath::Clamp(1.+G.Bonus(EBonus::SupplyCost),.5,2.);
    return FMath::Max(1,FMath::CeilToInt(G.Here().Prices[Item]*Rate));
}
int OnTheWay(const FSim& G,int Island,int Item)
{
    int Units=0;for(const auto& Load:G.S.Supply.Coming)if(Load.Island==Island&&Load.Item==Item)Units+=Load.Qty;
    return Units;
}
int FloorOf(const FSim& G,int Island,int Item)
{
    const int Index=Island*CountItems+Item;
    return G.S.Supply.Floor.IsValidIndex(Index)?G.S.Supply.Floor[Index]:0;
}
bool SetFloor(FSim& G,int Item,int Qty)
{
    if(!Storable(Item)||Item==Pearl)return G.Fail(TEXT("无法进货"));
    G.S.Supply.Floor.SetNumZeroed(Islands*CountItems);
    G.S.Supply.Floor[G.S.Local*CountItems+Item]=FMath::Clamp(Qty,0,60);
    G.Report(Qty>0?FString::Printf(TEXT("%s低于 %d 自动补货"),Goods[Item].Label,FMath::Min(60,Qty)):FString(Goods[Item].Label)+TEXT("  自动补货已关闭"));
    ++G.Revision;return true;
}
bool Wholesale(FSim& G,int Item,int Qty,bool Drone)
{
    auto& S=G.S;auto& Supply=S.Supply;
    if(!Storable(Item)||Qty<1)return false;
    if(Item==Pearl)return G.Fail(TEXT("无法进货"));
    Qty=FMath::Min(Qty,99);
    if(Drone&&S.Weather==Gale)return G.Fail(TEXT("大风停飞"));
    if(Drone&&S.Minute>=21*60)return G.Fail(TEXT("21:00 后停飞"));
    if(Drone&&Supply.Flown+Qty>DroneLimit)return G.Fail(FString::Printf(TEXT("无人机今日剩余 %d"),DroneLimit-Supply.Flown));
    const int Cost=WholesalePrice(G,Item,Drone)*Qty;
    if(!G.CanPay(Cost))return false;
    G.Change(Costs,-Cost);
    auto& Load=Supply.Coming.AddDefaulted_GetRef();
    Load.Item=Item;Load.Qty=Qty;Load.Island=S.Local;Load.Drone=Drone;
    Load.Day=Drone?S.Day:S.Day+1;Load.Minute=Drone?FMath::Min(S.Minute+60,Dusk-10):8*60;
    if(Drone)Supply.Flown+=Qty;
    G.Report(FString::Printf(TEXT("%s ×%d"),Goods[Item].Label,Qty)+(Drone?TEXT("  1 小时后到货"):TEXT("  明早 8 点到货")));
    ++G.Revision;return true;
}
double OnlineDemand(const FSim& G,const FTILand& L,const FTIShop& Shop)
{
    const auto& S=G.S;
    double Pull=0;for(int Product:Shop.Menu)if(CanServe(L,Shop,Product))Pull+=.5+Products[Product].Appeal*.18;
    static const double Seasons[4]={1.,.9,1.05,1.45},Steps[5]={1.5,1.2,1.,.75,.4};
    return (3.+S.Fame*.32+FMath::Min(14.,S.Supply.Parcels/90.))*FMath::Min(1.7,Pull*.55)*Seasons[S.Season()]*Steps[FMath::Clamp(Shop.Step,0,4)]*(Shop.Cut?1.3:1.)*RatingFactor(S)*(L.Built(Mast)?1.25:1.)*(1.+G.Bonus(EBonus::OnlinePull,-1,L.Id));
}
struct FSupplyModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Supply");}
    void Begin(FSim& G)override
    {
        auto& Supply=G.S.Supply;Supply.Floor.SetNumZeroed(Islands*CountItems);
        if(!Supply.Started)Supply.Started=G.S.Day;
    }
    static void Unload(FSim& G)
    {
        auto& S=G.S;TArray<FTIRestock> Later;TMap<int,int> Arrived;int Lost=0;
        for(auto& Load:S.Supply.Coming)
        {
            if(Load.Day>S.Day||(Load.Day==S.Day&&Load.Minute>S.Minute)){Later.Add(Load);continue;}
            auto& L=S.Lands[Load.Island];
            const int Room=FMath::Max(0,L.StockCap()-L.StockTotal()),Fits=FMath::Min(Room,Load.Qty);
            L.Stocks[Load.Item]+=Fits;
            if(Fits<Load.Qty)Lost+=Load.Qty-Fits;
            if(Load.Island==S.Local&&Fits)Arrived.FindOrAdd(Load.Item)+=Fits;
            G.Emit(EHappen::CargoArrived,Load.Item,Fits,0,L.Dock,L.Id);
        }
        S.Supply.Coming=MoveTemp(Later);
        if(Arrived.Num())
        {
            FString List;int Shown=0;
            for(const auto& Pair:Arrived)if(++Shown<=3)List+=(List.IsEmpty()?TEXT(""):TEXT("，"))+FString::Printf(TEXT("%s ×%d"),Goods[Pair.Key].Label,Pair.Value);
            G.Report(TEXT("到货  ")+List+(Shown>3?TEXT("…"):TEXT("")));++G.Revision;
        }
        if(Lost)G.Log(FString::Printf(TEXT("仓库已满，%d 份退回"),Lost),true);
    }
    static void Pack(FSim& G,int Hour)
    {
        auto& S=G.S;
        for(auto& Shop:S.Market.Shops)
        {
            auto& L=S.Lands[Shop.Island];auto* Place=L.ById(Shop.Place);
            if(!Place||Place->Kind!=ParcelStation||!Place->Ready())continue;
            Shop.Basket.SetNumZeroed(Shop.Menu.Num());
            if(Shop.Menu.IsEmpty())continue;
            // Orders trickle in all day and peak after dinner.
            const double Share=Hour>=19&&Hour<22?.14:Hour>=11&&Hour<14?.09:.05;
            const double Wish=OnlineDemand(G,L,Shop)*Share;
            int New=int(Wish)+int(G.Roll(1000)<int((Wish-int(Wish))*1000));
            while(New-->0)
            {
                double Total=0;for(int Product:Shop.Menu)Total+=CanServe(L,Shop,Product)?Products[Product].Appeal*(Shop.Special==Product?1.8:1.)*FMath::Clamp(90./Products[Product].Price,.12,1.6):0.;
                if(Total<=0)break;
                double Dice=G.Roll(10000)*Total/10000.;
                for(int I=0;I<Shop.Menu.Num();++I)
                {
                    if(!CanServe(L,Shop,Shop.Menu[I]))continue;
                    Dice-=Products[Shop.Menu[I]].Appeal*(Shop.Special==Shop.Menu[I]?1.8:1.)*FMath::Clamp(90./Products[Shop.Menu[I]].Price,.12,1.6);
                    if(Dice<0){++Shop.Basket[I];break;}
                }
            }
            if(!Place->Jobs||!OnShift(S,*Place,Hour))continue;
            int Hands=FMath::RoundToInt(ServiceRate(G,L,*Place));
            for(int I=0;I<Shop.Menu.Num()&&Hands>0;++I)while(Shop.Basket[I]>0&&Hands>0)
            {
                const int Product=Shop.Menu[I];
                if(!CanServe(L,Shop,Product))break;
                Ingredients(G,L,Shop,Product,1);
                Ring(G,L,Shop,Product,1,FMath::Max(1,PriceOf(Shop,Product)-6)); // postage comes off the top
                --Shop.Basket[I];--Hands;++S.Supply.Parcels;
            }
        }
    }
    void Hour(FSim& G,int Hour)override{Unload(G);Pack(G,Hour);}
    // The drone is on time to the minute, so it does not have to wait over the yard for the clock to strike.
    void Tick(AIslandCaptain& P,float)override
    {
        const auto& S=P.Game.S;if(!P.IsPlaying||P.Page!=EPage::Play)return;
        if(S.Supply.Coming.ContainsByPredicate([&](const auto& Load){return Load.Drone&&Load.Day==S.Day&&Load.Minute<=S.Minute;}))Unload(P.Game);
    }
    void Evening(FSim& G)override
    {
        auto& S=G.S;
        // Whoever has waited too long asks for the money back.
        for(auto& Shop:S.Market.Shops)
        {
            const auto* Place=S.Lands[Shop.Island].ById(Shop.Place);
            if(!Place||Place->Kind!=ParcelStation)continue;
            int Waiting=0;for(int Count:Shop.Basket)Waiting+=Count;
            const int Patient=FMath::Max(12,FMath::RoundToInt(ServiceRate(G,S.Lands[Shop.Island],*Place)*10));
            for(int I=0;I<Shop.Basket.Num()&&Waiting>Patient;++I)while(Shop.Basket[I]>0&&Waiting>Patient){--Shop.Basket[I];--Waiting;Lose(G,S.Lands[Shop.Island],Shop,LossQueue);}
        }
        // Standing orders
        const int Was=S.Local;int Spent=0,Kinds=0;
        for(int Island=0;Island<Islands;++Island)if(S.Lands[Island].Owned)
        {
            S.Local=Island;auto& L=S.Lands[Island];
            for(int Item=0;Item<CountItems;++Item)if(Storable(Item))
            {
                const int Short=FloorOf(G,Island,Item)-L.Stocks[Item]-OnTheWay(G,Island,Item);
                if(Short<=0||Item==Pearl)continue;
                const int Cost=WholesalePrice(G,Item,false)*Short;
                if(S.Wallet<Cost)continue;
                G.Change(Costs,-Cost);Spent+=Cost;++Kinds;
                auto& Load=S.Supply.Coming.AddDefaulted_GetRef();Load.Item=Item;Load.Qty=Short;Load.Island=Island;Load.Day=S.Day+1;
            }
        }
        S.Local=Was;
        if(Kinds)G.Log(FString::Printf(TEXT("自动补货  −%s"),*Yuan(Spent)));
    }
    void Morning(FSim& G)override{G.S.Supply.Flown=0;}
    bool Valid(const FTISession& S)const override
    {
        if(S.Supply.Coming.Num()>400||(S.Supply.Floor.Num()&&S.Supply.Floor.Num()!=Islands*CountItems))return false;
        for(const auto& Load:S.Supply.Coming)if(Load.Item<0||Load.Item>=GrainSeed||Load.Qty<1||Load.Qty>200||!S.Lands.IsValidIndex(Load.Island))return false;
        for(int Floor:S.Supply.Floor)if(Floor<0||Floor>60)return false;
        return true;
    }
};
FModule& SupplyModule()
{
    static FSupplyModule Module;
    return Module;
}
}
