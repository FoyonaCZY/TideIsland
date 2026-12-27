#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
static int IncomingStock(const FTISession& State,int Island)
{
    int Quantity=0;
    for(const auto& Cargo:State.Cargo)if(Cargo.To==Island)Quantity+=Cargo.Qty;
    return Quantity;
}
void FSim::Change(int Category,int Amount)
{
    if(Amount>0&&(Category==Sales||Category==Guests||Category==Export||Category==Transit||Category==Royalty||Category==Online))S.Today.Made+=Amount;
    Book(Category,Amount-Across(*this,Category,Amount));
}
void FSim::Book(int Category,int Amount)
{
    check(S.Today.Flow.IsValidIndex(Category));
    const int Bounded=static_cast<int>(FMath::Clamp<int64>(int64(S.Wallet)+Amount,-999999999,999999999));
    S.Today.Flow[Category]+=Bounded-S.Wallet;S.Wallet=Bounded;
}
bool FSim::CanPay(int Value,int Dollars)
{
    if(Value>S.Wallet&&Value>0)return Fail(TEXT("还差 ")+Tide::Yuan(Value-S.Wallet));
    return Dollars<=S.Treasury.Reserves||Dollars<=0||Fail(TEXT("还差 $")+Tide::Yuan(Dollars-S.Treasury.Reserves));
}
int FSim::InterestDue()const
{
    if(S.Grace||S.Debt<=0)return 0;
    const double Risk=FMath::Clamp(double(S.Debt)/FMath::Max(600,Limit()),0.,1.5);
    const double Daily=(.004+S.Treasury.Rate*.0014+.006*Risk)*(.75+.25*S.Difficulty);
    return FMath::CeilToInt(S.Debt*Daily*FMath::Clamp(1.-Bonus(EBonus::InterestCut),0.,1.));
}
int FSim::Limit()const{return 1200+S.Fame*33+S.Level*120+S.Owned()*350;}
bool FSim::Bank(int Action)
{
    if(Action==0)
    {
        int N=FMath::Min(600,Limit()-S.Debt);
        if(N<=0)return Fail(TEXT("已达贷款上限"));
        S.Debt+=N;Change(DebtIn,N);
        const int Soaked=FMath::Min(S.Treasury.Loose,N*2/5);S.Treasury.Loose-=Soaked;S.Treasury.Sterilized=FMath::Min(25000,S.Treasury.Sterilized+(N/2-Soaked));
        Emit(EHappen::Borrowed,-1,N);
        Report(FString::Printf(TEXT("借款 %s  日息 %s"),*Tide::Yuan(N),*Tide::Yuan(InterestDue())));
    }
    else if(Action==1||Action==3)
    {
        int N=FMath::Min3(S.Wallet,S.Debt,Action==1?600:INT_MAX);
        if(N<=0)return Fail(TEXT("无法还款"));
        S.Debt-=N;Change(DebtOut,-N);
        const int Released=FMath::Min(S.Treasury.Sterilized,N/2);S.Treasury.Sterilized-=Released;S.Treasury.Loose+=N/4;
        Emit(EHappen::Repaid,-1,N);
        Report(FString::Printf(TEXT("还款 %s  剩余 %s"),*Tide::Yuan(N),*Tide::Yuan(S.Debt)));
    }
    else if(Action==2)
    {
        if(S.Restructure||(!S.Negative&&!S.Insolvent&&S.Wallet>=0))return Fail(TEXT("无法延期"));
        int N=FMath::Max(800,500-S.Wallet);
        S.Debt+=N;Change(DebtIn,N);
        S.Grace=4;S.Restructure=1;S.Negative=0;S.Insolvent=0;
        Award(0,-8);
        Log(TEXT("贷款延期，免息 4 天"),true);
        Report(TEXT("已延期，免息 4 天"));
    }
    else return false;
    if(S.Wallet>=0)S.Insolvent=S.Negative=0;
    return true;
}
bool FSim::PurchaseTool(int Which)
{
    if(Which<0||Which>5)return false;
    int* Fields[]={&S.Rod,&S.Hoe,&S.Boots,&S.Lot,&S.Equipment,&S.Machine};
    int& T=*Fields[Which];
    if(T>=3)return Fail(TEXT("已满级"));
    const int Prices[]={140,150,130,180,250,580};
    int Fee=Prices[Which]*(1+T);
    if(!CanPay(Fee))return false;
    Change(Construction,-Fee);
    ++T;
    Award(6);
    Report(FString::Printf(TEXT("装备升至 %d 级"),T));
    return true;
}
void FSim::PriceEffects(FTILand& L)
{
    for(int& N:L.Pressure)N=FMath::Clamp(N*3/5,-28,32);
    if(S.Day%7==0)
    {
        int I=Roll(GrainSeed);
        if(!Storable(I))I=Coconuts+(I%10);
        L.Pressure[I]=30;
        Log(FString::Printf(TEXT("%s%s明日看涨"),Isle[L.Id],Goods[I].Label));
    }
}
void FSim::RefreshPrices(FTILand& L)
{
    FRandomStream DayRng(int32(uint32(S.WeatherSeed)+uint32(S.Day)*1231u+L.Id*77u));
    const int ImportPush=FMath::Clamp(FMath::RoundToInt32((S.Treasury.Course/800.-1.)*35.+(TaxOf(*this,TaxCustoms)-10)*.4),-18,38);
    for(int i=0;i<CountItems;++i)
    {
        int Percent=100+DayRng.RandRange(-10,10)+L.Pressure[i]-FMath::Clamp(L.Stocks[i]-6,-5,22);
        if(Imports(i))Percent+=ImportPush;
        if(Exports(i))Percent+=FMath::Clamp((S.Trade.Market.IsValidIndex(i)?S.Trade.Market[i]-100:0)/3,-15,20);
        if(i<6&&S.Crops()==FavoredSeason[i])Percent-=8;
        if(i==Juice&&S.Season()==1)Percent+=24;
        if(i==Pie&&S.Crops()==2)Percent+=21;
        if(L.Id==2&&(i==Fish||i==Crab||i==Pearl))Percent-=14;
        if(L.Id==1&&(i<6||i==Coconuts||i==Cane||i==Vanilla))Percent-=12;
        if(S.Weather==Gale&&(i==Fish||i==Crab))Percent+=22;
        if(L.Policy==Trade)Percent+=9;
        L.Prices[i]=!Storable(i)?Goods[i].Price:FMath::Max(2,Goods[i].Price*FMath::Clamp(Percent,50,185)/100);
    }
}
// Dealers pay a bit less than half of what a crate is worth. Shops, orders and parcels are the better way out.
int FSim::Price(int I)const{return !Here().Prices.IsValidIndex(I)?0:!Storable(I)?Here().Prices[I]:FMath::Max(1,Here().Prices[I]*9/20);}
int FSim::Ask(int I)const{return I<0||I>=CountItems?0:!Storable(I)?Price(I):FMath::Max(Here().Prices[I]*13/10+1,Goods[I].Price*12/10);}
bool FSim::CanHold(int I,int N)const
{
    return I>=0&&I<CountItems&&N>0&&N<=10000&&(!Storable(I)?S.Pack[I]+N<=999:S.BagSize()+N<=BagRoom());
}
bool FSim::Give(int I,int N)
{
    if(!CanHold(I,N))return Fail(TEXT("背包已满"));
    S.Pack[I]+=N;S.Discoveries[I]=1;return true;
}
bool FSim::Has(int I,int N)const{return S.Pack.IsValidIndex(I)&&N>0&&S.Pack[I]>=N;}
bool FSim::Use(int I,int N){if(!Has(I,N))return false;S.Pack[I]-=N;return true;}
void FSim::Pickup(int I,int N,FTILand& L)
{
    if(!CanHold(I,N)&&L.StockTotal()+IncomingStock(S,L.Id)+N<=L.StockCap())
    {
        L.Stocks[I]+=N;S.Discoveries[I]=1;Report(TEXT("背包已满，已存入仓库"));
    }
    else if(!Give(I,N)) Change(Grants,N*L.Prices[I]);
}
bool FSim::Buy(int I,int Qty)
{
    if(!CanHold(I,Qty))return Fail(TEXT("背包已满"));
    if(I==Pearl)return Fail(TEXT("无法购买"));
    int Total=FMath::Max(1,FMath::RoundToInt(Ask(I)*Qty*FMath::Clamp(1.-Bonus(EBonus::BuyDiscount,I),.4,1.)));
    if(!CanPay(Total))return false;
    Change(Costs,-Total);Give(I,Qty);Emit(EHappen::Bought,I,Qty);
    Report(FString::Printf(TEXT("购买%s ×%d  −%s"),Goods[I].Label,Qty,*Tide::Yuan(Total)));return true;
}
bool FSim::Sell(int I,int Qty,bool FromStore)
{
    auto& L=Here();
    if(!Storable(I)||Qty<=0||Qty>(FromStore?L.Stocks[I]:S.Pack[I]))return Fail(TEXT("数量不足"));
    int Pay=FMath::RoundToInt(Price(I)*Qty*FMath::Clamp(1.+Bonus(EBonus::SellPrice,I),.5,2.));
    if(FromStore)L.Stocks[I]-=Qty;
    else S.Pack[I]-=Qty;
    Change(Sales,Pay);S.TotalSold+=Pay;
    L.Pressure[I]=FMath::Max(-32,L.Pressure[I]-Qty);
    Award(FMath::Min(18,Qty));Emit(EHappen::Sold,I,Qty);
    Report(FString::Printf(TEXT("出售%s ×%d  +%s"),Goods[I].Label,Qty,*Tide::Yuan(Pay)));
    if(S.Wallet>=0)S.Insolvent=0;
    return true;
}
bool FSim::Transfer(int I,int N,bool Deposit)
{
    if(!Storable(I)||N<=0)return Fail(TEXT("种子与鱼饵不可入库"));
    auto& L=Here();
    if(Deposit)
    {
        if(!Has(I,N))return Fail(TEXT("数量不足"));
        if(L.StockTotal()+IncomingStock(S,L.Id)+N>L.StockCap())return Fail(TEXT("仓库已满"));
        Use(I,N);L.Stocks[I]+=N;
    }
    else
    {
        if(L.Stocks[I]<N)return Fail(TEXT("数量不足"));
        if(!Give(I,N))return false;
        L.Stocks[I]-=N;
    }
    Report(FString::Printf(TEXT("%s%s ×%d"),Deposit?TEXT("存入 "):TEXT("取出 "),Goods[I].Label,N));
    return true;
}
void FSim::RefreshOrders()
{
    S.Orders.Reset();if(S.Day>0)return; // contracts with other countries took their place, see IslandTrade.cpp
    int Expired=S.Orders.RemoveAll([this](const auto& O){return O.Due<S.Day;});
    if(Expired)Log(FString::Printf(TEXT("%d 笔订单超时"),Expired));
    if(S.Day==1&&S.Orders.IsEmpty())
    {
        for(int I:{Grain,Fish,Timber})
        {
            auto& O=S.Orders.AddDefaulted_GetRef();O.Good=I;O.Qty=I==Fish?2:4;
            O.Due=4;O.Who=I==Grain?TEXT("港口餐厅"):I==Fish?TEXT("对岸超市"):TEXT("轮渡茶餐厅");
            O.Pay=Goods[I].Price*O.Qty*16/10;
        }
    }
    while(S.Orders.Num()<4)
    {
        auto& O=S.Orders.AddDefaulted_GetRef();
        static const int Basics[]={Bread,Carrot,Tomato,Rock,Berry,Shell,Grain,Timber,Fish,Juice};
        O.Good=S.Day<6?Basics[Roll(10)]:Roll(GrainSeed);
        const bool Seasonal=S.Day>=15&&Roll(100)<65;
        if(Seasonal)
        {
            static const int Demand[4][6]={{Grain,Carrot,Honey,Cloth,Bread,Egg},{Tomato,Melon,Juice,Fish,Sandwich,Cheese},{Pumpkin,Pie,Preserve,Berry,Cloth,Honey},{Bread,Stew,Cheese,Cloth,Preserve,Honey}};
            O.Good=Demand[S.Crops()][Roll(6)];
        }
        if(O.Good==Pearl&&S.Level<5)O.Good=Shell;
        O.Qty=Seasonal?(Goods[O.Good].Price>60?3+Roll(4):8+Roll(9)):(Goods[O.Good].Price>60?1+Roll(2):3+Roll(5));
        static const TCHAR* Clients[]={TEXT("港口餐厅"),TEXT("对岸超市"),TEXT("轮渡茶餐厅"),TEXT("蓝天幼儿园"),TEXT("老街海鲜馆"),TEXT("外岛采购团"),TEXT("海景酒店"),TEXT("写字楼咖啡角"),TEXT("旅行社"),TEXT("婚庆礼仪社"),TEXT("健身馆"),TEXT("机场便利店")};
        O.Who=Clients[Roll(UE_ARRAY_COUNT(Clients))];
        O.Due=S.Day+(Seasonal?3:2)+Roll(4);
        O.Pay=Goods[O.Good].Price*O.Qty*(142+Roll(34))/100;
    }
}
bool FSim::Deliver(int Index)
{
    if(!S.Orders.IsValidIndex(Index))return Fail(TEXT("订单已取消"));
    auto O=S.Orders[Index]; int FromBag=FMath::Min(S.Pack[O.Good],O.Qty);
    int Left=O.Qty-FromBag;
    if(Here().Stocks[O.Good]<Left)return Fail(FString::Printf(TEXT("还差%s ×%d"),Goods[O.Good].Label,Left-Here().Stocks[O.Good]));
    S.Pack[O.Good]-=FromBag;Here().Stocks[O.Good]-=Left;
    Change(Export,O.Pay);S.TotalSold+=O.Pay;S.Orders.RemoveAt(Index);
    ++S.Completed;Award(26,1);Emit(EHappen::OrderDone,O.Good,O.Qty,O.Pay);
    FString Line=FString::Printf(TEXT("%s订单完成  +%s"),*O.Who,*Tide::Yuan(O.Pay));
    Report(Line);Log(Line);return true;
}
}


