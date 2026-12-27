#include "HarborTreasury.h"
#include "HarborState.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"
#include "IslandEconomics.h"

namespace Harbor
{
namespace
{
using namespace Tide;
// The forecast is asked for by several blocks of one frame.
const FEvening& Late(const AIslandCaptain& P)
{
    static FEvening Value;static int64 Key=-1;const auto& S=P.Game.S;const int64 Now=(int64(P.Epoch)*4096+P.Game.Revision)*2000+S.Minute;
    if(Now!=Key){Key=Now;Value=Tonight(P.Game);}return Value;
}
int TaxYield(const FSim& G,int Tax)
{
    int Sum=0;const auto& S=G.S;
    for(const auto& L:S.Lands)if(L.Owned)
    {
        if(Tax==TaxVisitor)Sum+=FMath::RoundToInt32(L.Visitors*TaxOf(G,TaxVisitor)*.1);
        else if(Tax!=TaxCustoms){const auto Bill=BillOf(G,L);Sum+=Tax==TaxIncome?Bill.Income:Tax==TaxTrade?Bill.Trade:Bill.Ground;}
    }
    if(Tax==TaxCustoms)
    {
        if(S.Treasury.Consumed>0)return LeviesTonight(G).Customs;
        const int Rate=TaxOf(G,TaxCustoms),Over=FMath::Max(0,Rate-25);
        const double Keep=Over?FMath::Clamp(1.-Over*(.018-.0025*LevelOf(G,ServSafety)),.35,1.):1.;
        Sum=FMath::RoundToInt32((S.History.Num()?S.History[0].Flow[Tide::Sales]/5:0)*Rate*.01*Keep);
    }
    return Sum;
}
void BalanceTab(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S;const auto& E=Late(P);
    const TArray<FTIDay>& Past=S.History;const int Before=Past.Num()?Past[0].Net():0,DollarsNow=S.Today.DollarsIn-S.Today.DollarsOut-E.Dollars;
    // ---- what comes in
    UI.Card(X+24,Y+163,572,346,20);
    static const int TaxIcons[CountTaxes]={Receipt,Shopfront,Container,Ticket,Cottage};
    static const int TaxStep[CountTaxes]={2,2,5,5,1};
    for(int I=0;I<CountTaxes;++I)
    {
        const double U=Y+175+I*66;const int Value=TaxOf(G,I);
        UI.Icon(TaxIcons[I],X+56,U+29,36);UI.Txt(TaxNames[I],X+84,U+16,17.5,Ink,0,0,1,true);
        UI.Txt(I==TaxVisitor?N(Value):N(Value)+TEXT("%"),X+84,U+41,16,Muted,0,0,1,true);
        Notches(UI,X+170,U+15,300,0,TaxMost[I],TaxStep[I],Value,TEXT("SetTax"),I,Value*2>TaxMost[I]?Coral:Sea,!(I==TaxCustoms&&LawOn(G,LawFreePort)));
        UI.Txt(TEXT("+")+Tens(TaxYield(G,I)),X+578,U+28,18,Pine,2,110,1,true);
        if(I<CountTaxes-1)UI.Rect(X+84,U+62,494,1,Rule);
    }
    // ---- what goes out
    UI.Card(X+612,Y+163,580,346,20);
    static const int BudgetIcons[CountBudgets]={SchoolCap,HospitalIcon,PoliceIcon,Hammer,Heart,Megaphone};
    int Spent[CountBudgets]={};for(const auto& L:S.Lands)if(L.Owned)for(const auto& B:L.Places)if(B.Ready())if(const int D=DepartmentOf(B.Kind);D>=0)Spent[D]+=FMath::RoundToInt32(B.CostPerDay()*BudgetFactor(G,B.Kind));
    {int Needy=0;for(const auto& L:S.Lands)if(L.Owned)for(const auto& R:L.People)Needy+=R.Balance<60||R.Age>=67;Spent[BudgetWelfare]=FMath::RoundToInt32(Needy*2.*BudgetOf(G,BudgetWelfare)*.01);Spent[BudgetTourism]=FMath::RoundToInt32((BudgetOf(G,BudgetTourism)-50)*.4);}
    for(int I=0;I<CountBudgets;++I)
    {
        const double U=Y+171+I*47;UI.Icon(BudgetIcons[I],X+642,U+24,32);UI.Txt(BudgetNames[I],X+668,U+24,17,Ink,0,0,1,true);
        Notches(UI,X+730,U+11,250,50,150,10,BudgetOf(G,I),TEXT("SetBudget"),I);UI.Txt(N(BudgetOf(G,I))+TEXT("%"),X+1040,U+24,16,Muted,2,0,1,true);
        UI.Txt(Tens(-Spent[I]),X+1174,U+24,17,Spent[I]?Brick:Ghost,2,110,1,true);
    }
    {
        const double U=Y+171+6*47;const auto& L=S.Lands[0];const int Asked=FMath::RoundToInt32(WageAsked(G)*S.Treasury.Prices*.001);UI.Rect(X+642,U+1,532,1,Rule);
        UI.Icon(Friends,X+642,U+27,32);UI.Txt(TEXT("公务员"),X+668,U+27,17,Ink,0,0,1,true);
        Notches(UI,X+730,U+14,250,10,50,2,L.Salary,TEXT("SetWage"),0,L.Salary<Asked?Coral:Sea);UI.Txt(Tens(L.Salary),X+1040,U+27,16,L.Salary<Asked?Brick:Muted,2,0,1,true);UI.Txt(Tens(-E.Wages),X+1174,U+27,17,Brick,2,110,1,true);
        if(L.Salary<Asked)UI.Hit(X+990,U+8,60,36,NAME_None,0,0,TEXT("期望薪资 ")+Tens(Asked));
    }
    // ---- what is left, and what six groups make of it
    const int Net=S.Today.Net()+E.Net();
    Pocket(UI,X+24,Y+523,280,72,Coin,TEXT("预计结余"),Swing(Net),Past.Num()?Swing(Net-Before):FString(),Net-Before);
    Pocket(UI,X+24,Y+609,280,72,Dollar,TEXT("今日外汇"),DollarSwing(DollarsNow),FString(),0);
    UI.Card(X+320,Y+523,872,158,20);
    // Where yesterday's money came from and where it went, the largest sums first
    const bool Old=Past.Num()>0;const auto& Flow=Old?Past[0].Flow:S.Today.Flow;TArray<int> In,Out;for(int I=0;I<CountLedger&&I<Flow.Num();++I)if(Flow[I])(Flow[I]>0?In:Out).Add(I);
    for(auto* Side:{&In,&Out})Side->Sort([&](int A,int B){return FMath::Abs(Flow[A])>FMath::Abs(Flow[B]);});
    UI.Txt(Old?TEXT("昨日"):TEXT("今日"),X+344,Y+547,15.5,Muted,0,0,1,true);UI.Txt(Swing(Old?Past[0].Net():S.Today.Net()),X+344,Y+574,20,GoodBad(Old?Past[0].Net():S.Today.Net()),0,0,1,true);
    for(int Side=0;Side<2;++Side)
    {
        const auto& Rows=Side?Out:In;const double A=X+460+Side*366,W=342;
        for(int I=0;I<FMath::Min(5,Rows.Num());++I){const double U=Y+533+I*28;UI.Txt(Accounts[Rows[I]],A,U+14,16,Ink,0,120);const double Long=(W-220)*FMath::Abs(double(Flow[Rows[I]]))/FMath::Max(1,FMath::Abs(Flow[Rows[0]]));UI.Round(A+112,U+8,FMath::Max(4.,Long*UI.Fade),12,5,Side?Coral:Sea);UI.Txt(Swing(Flow[Rows[I]]),A+W-6,U+14,16,Side?Brick:Pine,2,0,1,true);}
        if(Rows.IsEmpty())UI.Txt(TEXT("暂无"),A+W*.5,Y+602,16,Ghost,1);
    }
}
void BankTab(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S;const auto& Q=S.Treasury;
    UI.Card(X+24,Y+163,572,250,20);
    UI.Txt(TEXT("汇率"),X+48,Y+190,17,Muted,0,0,1,true);UI.Txt(FString::Printf(TEXT("%.2f"),Q.Course*.01),X+48,Y+222,34,Ink,0,0,1,true);
    if(Q.Pegged&&FMath::Abs(Q.Fair-Q.Course)>Q.Course*3/100)UI.Chip(X+150,Y+208,UI.Len(TEXT("市价 8.88"),15,0,true)+22,FString::Printf(TEXT("市价 %.2f"),Q.Fair*.01),Q.Fair>Q.Course?Blush:Leaf,Q.Fair>Q.Course?Brick:Pine,28);
    UI.Segments(X+366,Y+182,208,40,{TEXT("固定汇率"),TEXT("浮动汇率")},Q.Pegged?0:1,TEXT("SetPeg"),0,{TEXT("消耗外汇维持汇率"),TEXT("随供求自由浮动")});
    Trail(UI,X+48,Y+258,524,126,Q.CourseLog,Sea,.01,TEXT(""),2);
    UI.Card(X+612,Y+163,580,250,20);
    UI.Txt(TEXT("物价"),X+636,Y+190,17,Muted,0,0,1,true);UI.Txt(FString::Printf(TEXT("%.1f%%"),Q.Prices*.1),X+636,Y+222,34,Q.Prices>1150?Brick:Ink,0,0,1,true);
    UI.Txt(TEXT("利率"),X+868,Y+202,17,Muted,2,0,1,true);UI.Txt(N(Q.Rate)+TEXT("%"),X+1168,Y+202,20,Ink,2,0,1,true);Notches(UI,X+876,Y+190,236,0,20,1,Q.Rate,TEXT("SetRate"),0,Q.Rate>12?Coral:Sea);
    Trail(UI,X+636,Y+258,532,126,Q.PriceLog,Coral,.1,TEXT("%"),1);
    // How much of every dollar becomes our money
    UI.Card(X+24,Y+427,572,120,20);
    UI.Icon(Dollar,X+60,Y+487,42);UI.Txt(TEXT("结汇"),X+90,Y+475,18,Ink,0,0,1,true);UI.Txt(N(Q.Surrender)+TEXT("%"),X+90,Y+499,16,Muted,0,0,1,true);
    Notches(UI,X+170,Y+474,300,0,100,10,Q.Surrender,TEXT("SetSurrender"),0);
    UI.Icon(Coin,X+498,Y+487,28);UI.Txt(N(Q.Surrender),X+516,Y+487,17,Ink,0,0,1,true);UI.Txt(TEXT(":"),X+546,Y+486,17,Muted);UI.Txt(N(100-Q.Surrender),X+556,Y+487,17,Ink,0,0,1,true);
    if(Q.Leaked>0)UI.Txt(TEXT("昨日离岸滞留 ")+Dollars(Q.Leaked),X+174,Y+525,13.5,Brick);
    else if(Q.Surrender<=40)UI.Txt(TEXT("民间留汇充足，企业进口成本下降"),X+174,Y+525,13.5,Pine);
    else if(Q.Surrender>=80)UI.Txt(TEXT("高比例结汇正投放大量贝元"),X+174,Y+525,13.5,Muted);
    UI.Card(X+24,Y+561,572,120,20);
    UI.Icon(Arrows,X+60,Y+612,38);UI.Txt(TEXT("兑换"),X+90,Y+598,18,Ink,0,0,1,true);UI.Txt(Dollars(Q.Reserves),X+90,Y+622,15.5,Q.Reserves<100?Brick:Muted,0,0,1,true);
    if(Q.ReserveYield>0)UI.Txt(TEXT("生息 +")+Dollars(Q.ReserveYield),X+90,Y+645,13.5,Pine,0,0,1,true);
    static const int Swaps[3]={100,500,2000};const int BuyMax=BuyDollarsLimit(G);
    for(int I=0;I<3;++I)
    {
        const double A=X+214+I*122;
        UI.Button(A,Y+573,114,43,TEXT("卖 ")+Dollars(Swaps[I]),TEXT("SwapDollars"),Swaps[I],0,Neutral,-1,Q.Reserves>=Swaps[I],TEXT("回笼 ")+Tens(AtHome(G,Swaps[I])));
        const int Cost=BuyDollarsCost(G,Swaps[I]);const bool Able=Swaps[I]<=BuyMax&&S.Wallet>=Cost;
        UI.Button(A,Y+625,114,43,TEXT("买 ")+Dollars(Swaps[I]),TEXT("BuyDollars"),Swaps[I],0,Neutral,-1,Able,Swaps[I]>BuyMax?TEXT("今日市面可购 ")+Dollars(BuyMax):TEXT("支出 ")+Tens(Cost));
    }
    UI.Card(X+612,Y+427,580,254,20);
    UI.Icon(Harbor::Bank,X+660,Y+474,50);UI.Txt(TEXT("印钞"),X+696,Y+462,20,Ink,0,0,1,true);UI.Txt(TEXT("本季已印 ")+Tens(Q.Printed),X+696,Y+488,15.5,Q.Printed?Brick:Muted);
    // What it will do to prices, said before it is done
    const double Size=FMath::Max(120.,double((S.History.Num()?S.History[0].Made:120)+S.Lands[0].Salary*S.Lands[0].Jobs()));
    static const int Prints[3]={1000,3000,10000};
    for(int I=0;I<3;++I)
    {
        const double A=X+636+I*180;UI.Button(A,Y+530,168,56,Tens(Prints[I]),TEXT("PrintMoney"),Prints[I],0,Neutral,Coin,true);
        UI.Txt(FString::Printf(TEXT("物价 +%.1f%%"),100.*Prints[I]/(28.*Size)),A+84,Y+612,16,Brick,1,0,1,true);
    }
}
void LoanTab(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S;
    UI.Card(X+24,Y+163,572,300,20);UI.Icon(Receipt,X+70,Y+214,56);UI.Txt(TEXT("国债"),X+112,Y+214,21,Ink,0,0,1,true);
    double U=Y+262;U+=Fact(UI,X+48,U,524,-1,TEXT("待还本金"),Tens(S.Debt));U+=Fact(UI,X+48,U,524,-1,TEXT("每日利息"),Tens(G.InterestDue()),G.InterestDue()?Brick:Ink);U+=Fact(UI,X+48,U,524,-1,TEXT("借贷上限"),Tens(G.Limit()));
    const int More=FMath::Max(0,FMath::Min(600,G.Limit()-S.Debt)),Pay=FMath::Min3(600,S.Debt,FMath::Max(0,S.Wallet));
    UI.Button(X+48,Y+388,254,52,TEXT("借款 ")+Tens(More),TEXT("Bank"),0,0,Neutral,-1,More>0,TEXT("已达上限"));UI.Button(X+318,Y+388,254,52,TEXT("还款 ")+Tens(Pay),TEXT("Bank"),1,0,Primary,-1,Pay>0);
    UI.Card(X+612,Y+163,580,300,20);UI.Icon(Globe,X+660,Y+214,56);UI.Txt(TEXT("外债"),X+702,Y+202,21,Ink,0,0,1,true);
    double V=Y+262;int Owed=0;for(const auto& Pact:S.Abroad.Pacts)if(Pact.Left>0){Owed+=Pact.Left;V+=Fact(UI,X+636,V,532,-1,FString(CountryNames[Matters[Pact.Matter].Country])+TEXT("  ")+Matters[Pact.Matter].Name,Dollars(Pact.Left));}
    if(S.Treasury.SwapDebt>0){Owed+=S.Treasury.SwapDebt;V+=Fact(UI,X+636,V,532,-1,TEXT("央行货币互换"),Dollars(S.Treasury.SwapDebt));}
    UI.Txt(!Owed?TEXT("无外债"):S.Treasury.SwapDebt&&Owed==S.Treasury.SwapDebt?TEXT("每日偿还 $800"):S.Treasury.SwapDebt?TEXT("每日分期偿还"):TEXT("每日偿还 $500"),X+702,Y+228,15,Muted);
    UI.Card(X+24,Y+477,1168,204,20);UI.Txt(TEXT("外汇"),X+48,Y+504,17,Muted,0,0,1,true);UI.Txt(Dollars(S.Treasury.Reserves),X+48,Y+536,32,S.Treasury.Reserves<100?Brick:Ink,0,0,1,true);
    const int Out=S.History.Num()?S.History[0].DollarsOut:0;if(Out>0)UI.Txt(TEXT("可维持 ")+N(S.Treasury.Reserves/Out)+TEXT(" 天进口"),X+48,Y+572,16,S.Treasury.Reserves<Out*7?Brick:Muted);
    Trail(UI,X+300,Y+506,860,146,S.Treasury.ReserveLog,Blue,10,TEXT(""));
}
// Where yesterday's dollars came from and went to.
void DollarTab(AHarborHUD& UI,double X,double Y)
{
    const auto& S=UI.Captain->Game.S;const auto& Q=S.Treasury;const bool Today=Q.Last.Num()!=CountDollars||S.History.IsEmpty();const auto& F=Today?Q.Flow:Q.Last;
    for(int Side=0;Side<2;++Side)
    {
        const double A=X+24+Side*588,W=Side?580:572;UI.Card(A,Y+163,W,518,20);int Sum=0;TArray<int> Rows;
        for(int I=0;I<CountDollars;++I)if(F.IsValidIndex(I)&&(Side?F[I]<0:F[I]>0)){Rows.Add(I);Sum+=F[I];}
        Rows.Sort([&](int L,int R){return FMath::Abs(F[L])>FMath::Abs(F[R]);});
        UI.Icon(Dollar,A+44,Y+202,44);UI.Txt(Side?TEXT("支出"):TEXT("收入"),A+76,Y+202,20,Ink,0,0,1,true);UI.Txt(DollarSwing(Sum),A+W-24,Y+202,24,GoodBad(Sum),2,0,1,true);
        for(int I=0;I<FMath::Min(10,Rows.Num());++I){const double U=Y+238+I*42,Share=FMath::Abs(double(F[Rows[I]]))/FMath::Max(1,FMath::Abs(F[Rows[0]]));UI.Txt(DollarNames[Rows[I]],A+28,U+15,17,Ink,0,110);UI.Round(A+140,U+8,FMath::Max(5.,(W-300)*Share*UI.Fade),14,5,Side?Coral:Sea);UI.Txt(Dollars(FMath::Abs(F[Rows[I]])),A+W-24,U+15,17,Ink,2,120,1,true);}
        if(Rows.IsEmpty())UI.Txt(TEXT("暂无"),A+W*.5,Y+420,18,Ghost,1);
    }
}
}
bool TreasuryPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Treasury)return false;
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("财政"),Coin);WorldChip(UI,X+1128,Y+46);const auto& S=UI.Captain->Game.S;
    UI.Icon(Coin,X+190,Y+46,30);const double Long=UI.Txt(Tens(S.Wallet),X+210,Y+47,20,S.Wallet<0?Red:Ink,0,0,1,true);UI.Icon(Dollar,X+246+Long,Y+46,30);UI.Txt(N(S.Treasury.Reserves*10),X+266+Long,Y+47,20,S.Treasury.Reserves<0?Red:Ink,0,0,1,true);
    UI.Tabs(X+24,Y+106,1168,{TEXT("收支"),TEXT("外汇"),TEXT("央行"),TEXT("债务")});
    switch(UI.Captain->Tab){case 1:DollarTab(UI,X,Y);break;case 2:BankTab(UI,X,Y);break;case 3:LoanTab(UI,X,Y);break;default:BalanceTab(UI,X,Y);break;}
    return true;
}
bool TreasuryCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    auto& G=P.Game;
    if(Command==TEXT("SetTax"))return SetTax(G,A,B),true;
    if(Command==TEXT("SetBudget"))return SetBudget(G,A,B),true;
    if(Command==TEXT("SetWage"))return SetWage(G,B),true;
    if(Command==TEXT("SetSurrender"))return SetSurrender(G,B),true;
    if(Command==TEXT("SetPeg"))return SetPeg(G,B==0),true;
    if(Command==TEXT("SetRate"))return SetInterest(G,B),true;
    if(Command==TEXT("PrintMoney"))return PrintMoney(G,A),true;
    if(Command==TEXT("SwapDollars"))return SwapDollars(G,A),true;
    if(Command==TEXT("BuyDollars"))return BuyDollars(G,A),true;
    return false;
}
}
