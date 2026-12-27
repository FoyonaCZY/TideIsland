#include "IslandTrade.h"
#include "IslandOutlook.h"
#include "HarborTrade.h"
#include "IslandAbroad.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandSim.h"
#include "IslandTreasury.h"
#include "IslandEconomics.h"

namespace Tide
{
// What the world buys from a small island, and what it has to buy from the world.
bool Exports(int Item)
{
    switch(Item){case Fish:case Crab:case Pearl:case Honey:case Cloth:case Chair:case Preserve:case Coconuts:case CoconutOil:case Sugar:case Vanilla:case CannedFish:case BottledWater:case Ore:case Cement:return true;default:return false;}
}
bool Imports(int Item){switch(Item){case Grain:case Flour:case Milk:case Fuel:case SteelSheet:case MachineParts:case Medicine:case Cement:return true;default:return false;}}
double WorldPrice(const FSim& G,int Item)
{
    if(Item<0||Item>=CountItems)return 0.;
    const auto& M=G.S.Trade.Market;return Goods[Item].Price*10./8.*(Item<Flour||Item==Coconuts||Item==Cane?.55:.8)*(M.IsValidIndex(Item)?M[Item]:100)*.01*(Item==Fuel&&PactOn(G,MatterFuel)?.55:Item==Grain&&PactOn(G,MatterGrain)?.6:1.)*WorldFactor(G,Item); // raw goods fetch little
}
int QuayRoom(const FSim& G)
{
    int Room=60;for(const auto& L:G.S.Lands)if(L.Owned)Room+=L.Total(Station)*30+L.Total(CargoPort)*160+L.Total(BoxYard)*40+L.Total(Shipyard)*35;
    return PactOn(G,MatterPortLoan)?Room*4/5:Room;
}
bool SetKeep(FSim& G,int Item,int Keep)
{
    if(!Exports(Item))return false;
    auto& K=G.S.Trade.Keep;K.SetNum(CountItems);K[Item]=FMath::Max(-1,Keep);++G.Revision;return true;
}
bool SellAbroad(FSim& G,int Item,int Qty)
{
    auto& L=G.Here();
    if(!Exports(Item)||Qty<=0||!L.Stocks.IsValidIndex(Item)||L.Stocks[Item]<Qty)return G.Fail(TEXT("库存不足"));
    if(G.S.Trade.Handled+Qty>QuayRoom(G))return G.Fail(TEXT("装卸运力已满"));
    const int Dollars=FMath::Max(1,FMath::RoundToInt32(WorldPrice(G,Item)*Qty/10.));
    L.Stocks[Item]-=Qty;G.S.Trade.Handled+=Qty;G.S.Trade.Earned+=Dollars;SoldAbroad(G,Item,Qty,Dollars);
    G.Emit(EHappen::ExportSold,Item,Dollars,0,L.Dock,L.Id);++G.Revision;return true;
}
bool TakeDeal(FSim& G,int Index)
{
    auto& Q=G.S.Trade;if(!Q.Offers.IsValidIndex(Index))return false;
    if(Q.Deals.Num()>=3)return G.Fail(TEXT("长单已达上限"));
    auto D=Q.Offers[Index];Q.Offers.RemoveAt(Index);D.Due=G.S.Day+DealDays;Q.Deals.Add(D);Warm(G,D.Country,2);G.Log(FString::Printf(TEXT("签下%s长单  %s ×%d"),CountryNames[D.Country],Goods[D.Item].Label,D.Qty),true);++G.Revision;return true;
}
// Crates for a contract go first, at the price that was agreed on.
static void Fulfil(FSim& G)
{
    auto& S=G.S;auto& Q=S.Trade;
    for(int I=Q.Deals.Num()-1;I>=0;--I)
    {
        auto& D=Q.Deals[I];
        for(auto& L:S.Lands)if(L.Owned&&D.Sent<D.Qty)
        {
            const int Send=FMath::Min3(D.Qty-D.Sent,L.Stocks[D.Item],QuayRoom(G)-Q.Handled);if(Send<=0)continue;
            const int Dollars=FMath::RoundToInt32(Send*D.Price/10.);L.Stocks[D.Item]-=Send;D.Sent+=Send;Q.Handled+=Send;Q.Gone[D.Item]+=Send;Q.Earned+=Dollars;SoldAbroad(G,D.Item,Send,Dollars);G.Emit(EHappen::ExportSold,D.Item,Dollars,0,L.Dock,L.Id);
        }
        const int Who=D.Country,Item=D.Item;
        if(D.Sent>=D.Qty){++Q.Kept;Warm(G,Who,7);S.Abroad.Trust=FMath::Min(100,S.Abroad.Trust+2);Q.Deals.RemoveAt(I);G.Award(20,1);G.Emit(EHappen::DealKept,Item,Who);G.Log(FString(CountryNames[Who])+TEXT("长单已完成"),true);}
        else if(S.Day>=D.Due)
        {
            const int Fine=FMath::Min(FMath::Max(0,S.Treasury.Reserves),FMath::RoundToInt32((D.Qty-D.Sent)*D.Price*.03));SpendDollars(G,DollarGoods,Fine);
            Warm(G,Who,-10);S.Abroad.Trust=FMath::Max(0,S.Abroad.Trust-4);Q.Deals.RemoveAt(I);G.Emit(EHappen::DealLost,Item,Who);G.Log(FString::Printf(TEXT("%s长单违约，赔付 $%s"),CountryNames[Who],*Yuan(Fine)),true);
        }
    }
}
static void Offer(FSim& G)
{
    auto& S=G.S;auto& Q=S.Trade;Q.Offers.RemoveAll([&](const auto& D){return S.Day>D.Due;});
    const int Tariff=TaxOf(G,TaxCustoms);
    // High tariff walls deter foreign buyers, while a competitive currency attracts orders.
    const int Chance=FMath::Clamp(34-FMath::Max(0,Tariff-20)/2+FMath::RoundToInt32((S.Treasury.Course/800.-1.)*12.),14,52);
    if(S.Day<6||Q.Offers.Num()>=2||G.Roll(100)>=Chance)return;
    // They ask for what we are known for, or for what we could be known for.
    TArray<int> May;for(int I=0;I<CountItems;++I)if(Exports(I)){int Made=0;for(const auto& L:S.Lands)if(L.Owned)Made+=L.Stocks[I];Made+=Q.Gone[I];if(Made>0)May.Add(I);}
    if(May.IsEmpty())return;
    FTIDeal D;D.Id=S.Next++;D.Item=May[G.Roll(May.Num())];D.Country=G.Roll(CountCountries);if(BondWith(G,D.Country)<-30)return;
    int Base=0;for(const auto& L:S.Lands)if(L.Owned)Base+=L.Stocks[D.Item];
    const double Retaliation=FMath::Max(0,Tariff-22)*.004;
    D.Qty=FMath::Clamp((Base+Q.Gone[D.Item]*9)*(70+G.Roll(80))/100/10*10,20,600);
    D.Price=FMath::Max(1,FMath::RoundToInt32(WorldPrice(G,D.Item)*FMath::Max(.85,1.18+G.Roll(20)*.01+BondWith(G,D.Country)*.001-Retaliation)));
    D.Due=S.Day+3;Q.Offers.Add(D);
    G.Log(FString::Printf(TEXT("%s发来长单：%s ×%d"),CountryNames[D.Country],Goods[D.Item].Label,D.Qty),true);++G.Revision;
}
double SelfFed(const FSim& G){return G.S.Trade.Fed*.01;}
double SelfPowered(const FSim& G)
{
    double Own=0,All=0;for(const auto& L:G.S.Lands)if(L.Owned){const int Oil=G.S.Treasury.Dry?0:L.Total(Diesel)*160;All+=L.Power;Own+=FMath::Max(0,L.Power-Oil-14);}
    return All>0?Own/All:0.;
}
// Between our own islands the boats bring what is short on one and lies about on another.
static void Share(FSim& G)
{
    auto& S=G.S;auto& Q=S.Trade;Q.Shared=0;int Room=0;for(const auto& L:S.Lands)if(L.Owned&&L.Id)Room+=L.Total(Station)*60;if(!Room||!S.Lands[0].Built(Station)||S.Weather==Gale)return;
    for(int Item=0;Item<CountItems;++Item)for(auto& To:S.Lands)
    {
        if(!To.Owned||!To.Built(Station))continue;
        int Need=0;for(const auto& U:UsersOf(G,To,Item))if(U.Here&&(U.Who==EUser::Recipe||U.Who==EUser::Counter))Need+=U.Qty*3;Need=FMath::Min(Need-To.Stocks[Item],To.StockCap()-To.StockTotal());
        for(auto& From:S.Lands)if(From.Owned&&From.Id!=To.Id&&From.Built(Station)&&(From.Id==0||To.Id==0))
        {
            const int Qty=FMath::Min3(Need,From.Stocks[Item]-KeepBack(G,From,Item),Room-Q.Shared);if(Qty<=0)continue;From.Stocks[Item]-=Qty;To.Stocks[Item]+=Qty;Need-=Qty;Q.Shared+=Qty;
        }
    }
    if(Q.Shared)G.Change(Freight,-FMath::Max(1,Q.Shared/6));
}
struct FTradeModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Trade");}
    void Begin(FSim& G)override
    {
        auto& Q=G.S.Trade;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);
        for(int I=Q.Market.Num();I<CountItems;++I)Q.Market.Add(100);
        for(int I=Q.Keep.Num();I<CountItems;++I)Q.Keep.Add(-1);
        for(auto* List:{&Q.Drift,&Q.Gone,&Q.Came})List->SetNumZeroed(CountItems);
    }
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Trade;
        Fulfil(G);
        // What lies above the mark goes on the next ship, as much as the quay can handle.
        // The crates that are worth most go aboard first.
        TArray<int> Queue;for(int Item=0;Item<CountItems;++Item)if(Q.Keep[Item]>=0&&Exports(Item))Queue.Add(Item);
        Queue.StableSort([&](int A,int B){return WorldPrice(G,A)>WorldPrice(G,B);});
        for(int Item:Queue)for(auto& L:S.Lands)if(L.Owned)
        {
            const int Qty=FMath::Min(L.Stocks[Item]-Q.Keep[Item],QuayRoom(G)-Q.Handled);if(Qty<=0)continue;
            const int Dollars=FMath::RoundToInt32(WorldPrice(G,Item)*Qty/10.);if(Dollars<=0)continue;
            L.Stocks[Item]-=Qty;Q.Handled+=Qty;Q.Gone[Item]+=Qty;Q.Earned+=Dollars;SoldAbroad(G,Item,Qty,Dollars);G.Emit(EHappen::ExportSold,Item,Dollars,0,L.Dock,L.Id);
        }
        Q.Load=100*Q.Handled/FMath::Max(1,QuayRoom(G));
        // Too much of one thing spoils its price, and sustained tariff barriers invite mild counter-tariffs on our exports.
        const int TariffDrag=TaxOf(G,TaxCustoms)>=35?1:0;
        if(TariffDrag&&S.Day%7==0)for(int C=0;C<CountCountries;++C)if(BondWith(G,C)>-40)Warm(G,C,-1);
        for(int Item=0;Item<CountItems;++Item)if(Exports(Item))
        {
            const int Calm=100+int(FMath::Sin(G.S.Day*.23+Item*1.7)*14.);
            const int Drop=FMath::Min(9,FMath::RoundToInt32(Q.Gone[Item]*Goods[Item].Price/900.))+(Q.Gone[Item]>0?TariffDrag:0);
            Q.Market[Item]=FMath::Clamp(Q.Market[Item]+(Calm-Q.Market[Item])/8-Drop,35,180);
        }
        if(const int Meals=Q.OwnMeals+Q.ShippedMeals)Q.Fed=FMath::RoundToInt32(Q.Fed*.7+30.*Q.OwnMeals/Meals);
        Q.OwnMeals=Q.ShippedMeals=0;
    }
    void Morning(FSim& G)override{auto& Q=G.S.Trade;Q.Handled=0;Offer(G);Share(G);Q.Gone.Init(0,CountItems);Q.Came.Init(0,CountItems);}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::TradeCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::TradePages(UI,Page);}
};
FModule& TradeModule(){static FTradeModule Module;return Module;}
}
