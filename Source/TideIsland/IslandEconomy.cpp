#include "IslandSim.h"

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
    check(S.Today.Flow.IsValidIndex(Category));
    const int Bounded=static_cast<int>(FMath::Clamp<int64>(int64(S.Wallet)+Amount,-999999999,999999999));
    S.Today.Flow[Category]+=Bounded-S.Wallet;
    S.Wallet=Bounded;
}
bool FSim::CanPay(int Value)
{
    return Value<=S.Wallet||Value<=0||Fail(FString::Printf(TEXT("还差 %d 元，可卖出一批货或申请周转贷款"),Value-S.Wallet));
}
int FSim::InterestDue()const{return S.Grace?0:(S.Debt*(1+S.Difficulty)+99)/100;}
int FSim::Limit()const{return 1200+S.Fame*33+S.Level*120+S.Owned()*350;}
bool FSim::Bank(int Action)
{
    if(Action==0)
    {
        int N=FMath::Min(600,Limit()-S.Debt);
        if(N<=0)return Fail(TEXT("已达信用上限，提升声望可提高额度"));
        S.Debt+=N;Change(DebtIn,N);
        Report(FString::Printf(TEXT("借入 %d 元  ·  每日利息 %d 元"),N,InterestDue()));
    }
    else if(Action==1||Action==3)
    {
        int N=FMath::Min3(S.Wallet,S.Debt,Action==1?600:INT_MAX);
        if(N<=0)return Fail(TEXT("当前没有可偿还的贷款或现金"));
        S.Debt-=N;Change(DebtOut,-N);
        Report(FString::Printf(TEXT("偿还 %d 元本金  ·  余款 %d 元"),N,S.Debt));
    }
    else if(Action==2)
    {
        if(S.Restructure||(!S.Negative&&!S.Insolvent&&S.Wallet>=0))return Fail(TEXT("仅在出现赤字时可重组一次"));
        int N=FMath::Max(800,500-S.Wallet);
        S.Debt+=N;Change(DebtIn,N);
        S.Grace=4;S.Restructure=1;S.Negative=0;S.Insolvent=0;
        Award(0,-8);
        Log(TEXT("债务重组，银行发放应急贷款，接下来四天免息。"),true);
        Report(TEXT("重组完成。暂停低效产业，在免息期把现金流转正吧。"));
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
    if(T>=3)return Fail(TEXT("技术已达到最高等级"));
    const int Prices[]={140,150,130,180,250,580};
    int Fee=Prices[Which]*(1+T);
    if(!CanPay(Fee))return false;
    Change(Construction,-Fee);
    ++T;
    Award(6);
    Report(FString::Printf(TEXT("升级完成  ·  等级 %d  ·  支出 %d 元"),T,Fee));
    return true;
}
void FSim::PriceEffects(FTILand& L)
{
    for(int& N:L.Pressure)N=FMath::Clamp(N*3/5,-28,32);
    if(S.Day%7==0)
    {
        int I=Roll(GrainSeed);
        L.Pressure[I]=30;
        Log(FString::Printf(TEXT("%s商会追加采购，明天%s价格将上涨。"),Isle[L.Id],Goods[I].Label));
    }
}
void FSim::RefreshPrices(FTILand& L)
{
    FRandomStream DayRng(int32(uint32(S.WeatherSeed)+uint32(S.Day)*1231u+L.Id*77u));
    for(int i=0;i<CountItems;++i)
    {
        int Percent=100+DayRng.RandRange(-10,10)+L.Pressure[i]-FMath::Clamp(L.Stocks[i]-6,-5,22);
        if(i<6&&S.Season()==FavoredSeason[i])Percent-=8;
        if(i==Juice&&S.Season()==1)Percent+=24;
        if(i==Pie&&S.Season()==2)Percent+=21;
        if(L.Id==2&&(i==Fish||i==Crab||i==Pearl))Percent-=14;
        if(L.Id==1&&i<6)Percent-=13;
        if(S.Weather==Gale&&(i==Fish||i==Crab))Percent+=22;
        if(L.Policy==Trade)Percent+=9;
        L.Prices[i]=i>=GrainSeed?Goods[i].Price:FMath::Max(2,Goods[i].Price*FMath::Clamp(Percent,55,166)/100);
    }
}
int FSim::Price(int I)const{return Here().Prices.IsValidIndex(I)?Here().Prices[I]:0;}
int FSim::Ask(int I)const{return I<0||I>=CountItems?0:I>=GrainSeed?Price(I):FMath::Max(Price(I)*15/10+1,Goods[I].Price*13/10);}
bool FSim::CanHold(int I,int N)const
{
    return I>=0&&I<CountItems&&N>0&&N<=10000&&(I>=GrainSeed?S.Pack[I]+N<=999:S.BagSize()+N<=S.StockMax());
}
bool FSim::Give(int I,int N)
{
    if(!CanHold(I,N))return Fail(TEXT("背包已满，先把货物存进岛仓"));
    S.Pack[I]+=N;S.Discoveries[I]=1;return true;
}
bool FSim::Has(int I,int N)const{return S.Pack.IsValidIndex(I)&&N>0&&S.Pack[I]>=N;}
bool FSim::Use(int I,int N){if(!Has(I,N))return false;S.Pack[I]-=N;return true;}
void FSim::Pickup(int I,int N,FTILand& L)
{
    if(!CanHold(I,N)&&L.StockTotal()+IncomingStock(S,L.Id)+N<=L.StockCap())
    {
        L.Stocks[I]+=N;S.Discoveries[I]=1;Report(TEXT("背包已满，礼物送到了岛仓"));
    }
    else if(!Give(I,N)) Change(Grants,N*L.Prices[I]);
}
bool FSim::Buy(int I,int Qty)
{
    if(!CanHold(I,Qty))return Fail(TEXT("背包空间不足或采购数量超出限制"));
    if(I==Pearl)return Fail(TEXT("珍珠需要亲自去海湾寻找"));
    int Total=Ask(I)*Qty;
    if(!CanPay(Total))return false;
    Change(Costs,-Total);Give(I,Qty);
    Report(FString::Printf(TEXT("买入%s ×%d  ·  花费 %d 元"),Goods[I].Label,Qty,Total));return true;
}
bool FSim::Sell(int I,int Qty,bool FromStore)
{
    auto& L=Here();
    if(I<0||I>=GrainSeed||Qty<=0||Qty>(FromStore?L.Stocks[I]:S.Pack[I]))return Fail(TEXT("没有足够的可售货物"));
    int Pay=L.Prices[I]*Qty;
    if(FromStore)L.Stocks[I]-=Qty;
    else S.Pack[I]-=Qty;
    Change(Sales,Pay);S.TotalSold+=Pay;
    L.Pressure[I]=FMath::Max(-32,L.Pressure[I]-Qty);
    Award(FMath::Min(18,Qty));
    Report(FString::Printf(TEXT("卖出%s ×%d  ·  收入 %d 元"),Goods[I].Label,Qty,Pay));
    if(S.Wallet>=0)S.Insolvent=0;
    return true;
}
bool FSim::Transfer(int I,int N,bool Deposit)
{
    if(I<0||I>=GrainSeed||N<=0)return Fail(TEXT("种子和鱼饵随身携带"));
    auto& L=Here();
    if(Deposit)
    {
        if(!Has(I,N))return Fail(TEXT("随身携带的数量不足"));
        if(L.StockTotal()+IncomingStock(S,L.Id)+N>L.StockCap())return Fail(TEXT("岛仓空间不足，已为在途货物预留仓位"));
        Use(I,N);L.Stocks[I]+=N;
    }
    else
    {
        if(L.Stocks[I]<N)return Fail(TEXT("岛仓库存不够"));
        if(!Give(I,N))return false;
        L.Stocks[I]-=N;
    }
    Report(FString::Printf(TEXT("%s%s ×%d"),Deposit?TEXT("存入岛仓  "):TEXT("取入背包  "),Goods[I].Label,N));
    return true;
}
void FSim::RefreshOrders()
{
    int Expired=S.Orders.RemoveAll([this](const auto& O){return O.Due<S.Day;});
    if(Expired)Log(FString::Printf(TEXT("商会撤回 %d 份到期货单，今日已补单。"),Expired));
    if(S.Day==1&&S.Orders.IsEmpty())
    {
        for(int I:{Grain,Fish,Timber})
        {
            auto& O=S.Orders.AddDefaulted_GetRef();O.Good=I;O.Qty=I==Fish?2:4;
            O.Due=4;O.Who=I==Grain?TEXT("林小满"):I==Fish?TEXT("海港食堂"):TEXT("周木匠");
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
            O.Good=Demand[S.Season()][Roll(6)];
        }
        if(O.Good==Pearl&&S.Level<5)O.Good=Shell;
        O.Qty=Seasonal?(Goods[O.Good].Price>60?3+Roll(4):8+Roll(9)):(Goods[O.Good].Price>60?1+Roll(2):3+Roll(5));
        O.Who=Names[Roll(32)];
        O.Due=S.Day+(Seasonal?3:2)+Roll(4);
        O.Pay=Goods[O.Good].Price*O.Qty*(142+Roll(34))/100;
    }
}
bool FSim::Deliver(int Index)
{
    if(!S.Orders.IsValidIndex(Index))return Fail(TEXT("订单已更新"));
    auto O=S.Orders[Index]; int FromBag=FMath::Min(S.Pack[O.Good],O.Qty);
    int Left=O.Qty-FromBag;
    if(Here().Stocks[O.Good]<Left)return Fail(FString::Printf(TEXT("还差 %s ×%d"),Goods[O.Good].Label,Left-Here().Stocks[O.Good]));
    S.Pack[O.Good]-=FromBag;Here().Stocks[O.Good]-=Left;
    Change(Export,O.Pay);S.TotalSold+=O.Pay;S.Orders.RemoveAt(Index);
    ++S.Completed;Award(26,2);
    FString Line=FString::Printf(TEXT("交给%s  %s ×%d  ·  到账 %d 元"),*O.Who,Goods[O.Good].Label,O.Qty,O.Pay);
    Report(Line);Log(Line);return true;
}
}


