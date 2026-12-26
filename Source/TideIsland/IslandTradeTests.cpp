#include "IslandTestKit.h"
#include "IslandAbroad.h"
#include "IslandTrade.h"

// What goes over the quay: contracts, the daily rest, and the price of too much of one thing.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
namespace TideTrade
{
static FTIDeal Order(FSim& G,int Item,int Qty,int Price,int Country){FTIDeal D;D.Id=G.S.Next++;D.Country=Country;D.Item=Item;D.Qty=Qty;D.Price=Price;D.Due=G.S.Day+3;return D;}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideDealsTest,"TideIsland.Simulation.TradeContracts",TideKit::Flags)
bool FTideDealsTest::RunTest(const FString&)
{
    FSim Base;TideKit::Rich(Base,340);Base.S.Economy.Ships=true;SetSurrender(Base,0);Base.S.Abroad.NextVisit=9999;TideKit::Put(Base,Warehouse);TideKit::Put(Base,Warehouse);for(int I=0;I<CountItems;++I)Base.Here().Stocks[I]=0;
    {
        // Three at a time, and only what was offered.
        FSim G=Base;auto& Q=G.S.Trade;Q.Offers.Reset();for(int I=0;I<4;++I)Q.Offers.Add(TideTrade::Order(G,Cloth,50,40,I));TestFalse(TEXT("There is no fifth offer"),TakeDeal(G,4));
        const int Bond=BondWith(G,Jinsha);TestTrue(TEXT("Signed"),TakeDeal(G,0));TestEqual(TEXT("Two weeks from today"),Q.Deals[0].Due,G.S.Day+DealDays);TestEqual(TEXT("They are pleased"),BondWith(G,Jinsha),Bond+2);TestTrue(TEXT("Two more"),TakeDeal(G,0)&&TakeDeal(G,0));TestFalse(TEXT("Not a fourth"),TakeDeal(G,0));TestEqual(TEXT("That offer still lies there"),Q.Offers.Num(),1);
        TideKit::Until(G,Q.Offers[0].Due+1);TestFalse(TEXT("Until it is withdrawn"),Q.Offers.ContainsByPredicate([&](const auto& D){return D.Due<G.S.Day;}));TideKit::Sound(*this,G,TEXT("Signing"));
    }
    {
        // Kept: no more a day than the quay can handle, at the agreed price.
        FSim G=Base;auto& Q=G.S.Trade;auto& L=G.Here();const int Room=QuayRoom(G),Qty=Room*2+10;L.Stocks[Cloth]=Qty+25;Q.Offers={TideTrade::Order(G,Cloth,Qty,50,Norland)};TakeDeal(G,0);const int Bond=BondWith(G,Norland),Trust=G.S.Abroad.Trust;int Earned=0;
        for(int Night=0;Night<3;++Night){TideKit::Until(G,G.S.Day+1);Earned+=G.S.Treasury.Last[DollarExport];if(Night<2&&TestEqual(TEXT("Still open"),Q.Deals.Num(),1))TestEqual(TEXT("The quay is full every evening"),Q.Deals[0].Sent,Room*(Night+1));}
        TestTrue(TEXT("Delivered"),Q.Deals.IsEmpty()&&Q.Kept==1);TestEqual(TEXT("What was not ordered stays"),L.Stocks[Cloth],25);TestEqual(TEXT("At the price that was agreed on"),Earned,Qty*5);TestTrue(TEXT("They will come again"),BondWith(G,Norland)==Bond+7&&G.S.Abroad.Trust>=Trust+2);TideKit::Sound(*this,G,TEXT("Kept"));
    }
    {
        // Broken: half of it is there, the rest never comes.
        FSim G=Base;auto& Q=G.S.Trade;G.Here().Stocks[Cloth]=30;Q.Offers={TideTrade::Order(G,Cloth,60,50,Norland)};TakeDeal(G,0);const int Bond=BondWith(G,Norland),Due=Q.Deals[0].Due;
        TideKit::Until(G,Due,Dusk-1);if(!TestTrue(TEXT("On the last day it is still open"),Q.Deals.Num()==1&&Q.Deals[0].Sent==30))return false;const int Trust=G.S.Abroad.Trust,Goods0=G.S.Treasury.Flow[DollarGoods];G.Progress(1);
        TestTrue(TEXT("In the evening it is lost"),Q.Deals.IsEmpty()&&Q.Kept==0);TestTrue(FString::Printf(TEXT("The fine is three tenths of what is missing (%d)"),Goods0-G.S.Treasury.Last[DollarGoods]),Goods0-G.S.Treasury.Last[DollarGoods]>=45);
        TestEqual(TEXT("They remember it"),BondWith(G,Norland),Bond-10);TestTrue(TEXT("Others hear of it"),G.S.Abroad.Trust<=Trust-3);TideKit::Sound(*this,G,TEXT("Broken"));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideExportsTest,"TideIsland.Simulation.TradeExports",TideKit::Flags)
bool FTideExportsTest::RunTest(const FString&)
{
    FSim G;TideKit::Rich(G,341);SetSurrender(G,0);G.S.Abroad.NextVisit=9999;auto& Q=G.S.Trade;auto& L=G.Here();for(int I=0;I<CountItems;++I)L.Stocks[I]=0;
    // At once, at today's price
    L.Stocks[Honey]=100;const int Room=QuayRoom(G),Dollars=G.S.Treasury.Reserves,Due=FMath::RoundToInt32(WorldPrice(G,Honey)*20/10.);
    TestTrue(TEXT("Twenty jars go abroad"),SellAbroad(G,Honey,20));TestEqual(TEXT("For the price on the page"),G.S.Treasury.Reserves-Dollars,Due);TestEqual(TEXT("Out of the store"),L.Stocks[Honey],80);
    TestFalse(TEXT("Not more than there are"),SellAbroad(G,Honey,81));L.Stocks[Honey]=500;TestFalse(TEXT("Not more than the quay takes"),SellAbroad(G,Honey,Room-19));TestTrue(TEXT("But all it takes"),SellAbroad(G,Honey,Room-20));TestFalse(TEXT("Nobody buys our milk"),SellAbroad(G,Milk,1));TestFalse(TEXT("Less than one is nothing"),SellAbroad(G,Honey,0));
    // Every evening whatever lies above the mark
    TideKit::Until(G,2);for(int I=0;I<CountItems;++I)L.Stocks[I]=0;L.Stocks[Honey]=40;L.Stocks[Vanilla]=30;TestTrue(TEXT("Keep ten"),SetKeep(G,Honey,10));TestFalse(TEXT("There is no mark for what nobody buys"),SetKeep(G,Milk,10));
    TideKit::Until(G,3);TestEqual(TEXT("Ten are kept"),L.Stocks[Honey],10);TestEqual(TEXT("What has no mark stays"),L.Stocks[Vanilla],30);SetKeep(G,Honey,-1);L.Stocks[Honey]=40;TideKit::Until(G,4);TestEqual(TEXT("Without a mark nothing leaves"),L.Stocks[Honey],40);
    // Too much of one thing
    FSim Calm=G;SetKeep(G,Honey,0);for(int Day=0;Day<10;++Day){L.Stocks[Honey]=400;TideKit::Until(G,G.S.Day+1);TideKit::Until(Calm,Calm.S.Day+1);}
    TestTrue(FString::Printf(TEXT("Flooding the market spoils the price (%d%%, else %d%%)"),Q.Market[Honey],Calm.S.Trade.Market[Honey]),Q.Market[Honey]<Calm.S.Trade.Market[Honey]-15);
    SetKeep(G,Honey,-1);const int Low=Q.Market[Honey];for(int Day=0;Day<14;++Day)TideKit::Until(G,G.S.Day+1);TestTrue(FString::Printf(TEXT("Left alone it recovers (%d%% after %d%%)"),Q.Market[Honey],Low),Q.Market[Honey]>=Low+8);
    return TideKit::Sound(*this,G,TEXT("Exports"));
}
#endif
