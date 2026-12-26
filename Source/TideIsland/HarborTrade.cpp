#include "HarborTrade.h"
#include "HarborTerms.h"
#include "HarborState.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "IslandFlag.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"

namespace Harbor
{
namespace
{
using namespace Tide;
int StockOf(const FSim& G,int Item){int N=0;for(const auto& L:G.S.Lands)if(L.Owned)N+=L.Stocks[Item];return N;}
void ExportTab(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Trade;
    // What there is comes first, then what could be
    TArray<int> Items;for(int I=0;I<CountItems;++I)if(Exports(I))Items.Add(I);
    Items.StableSort([&](int A,int B){const bool U=StockOf(G,A)>0||Q.Gone[A]>0||Q.Keep[A]>=0,V=StockOf(G,B)>0||Q.Gone[B]>0||Q.Keep[B]>=0;return U!=V?U:false;});
    UI.Card(X+24,Y+163,860,518,20);constexpr int Per=8;P.Scroll=FMath::Clamp(P.Scroll,0,(Items.Num()-1)/Per);
    UI.Txt(TEXT("价格"),X+262,Y+184,14.5,Muted,1);UI.Txt(TEXT("库存"),X+372,Y+184,14.5,Muted,1);UI.Txt(TEXT("自动出口"),X+468,Y+184,14.5,Muted,1);UI.Txt(TEXT("保留"),X+594,Y+184,14.5,Muted,1);
    for(int I=0;I<Per&&P.Scroll*Per+I<Items.Num();++I)
    {
        const int Item=Items[P.Scroll*Per+I],Stock=StockOf(G,Item),Here=G.Here().Stocks[Item],Keep=Q.Keep[Item],Trend=Q.Market[Item]-100;const double U=Y+199+I*54;const bool Auto=Keep>=0;
        if(I)UI.Rect(X+44,U,820,1,Rule);UI.Good(Item,X+66,U+27,44,Stock||Auto?1:.55);UI.Txt(Goods[Item].Label,X+98,U+27,18,Stock||Auto?Ink:Muted,0,110,1,true);
        UI.Txt(FString::Printf(TEXT("$%.0f"),WorldPrice(G,Item)),X+250,U+27,18,Ink,1,0,1,true);if(FMath::Abs(Trend)>3)UI.Txt(FString::Printf(TEXT("%+d%%"),Trend),X+302,U+27,14,GoodBad(Trend),1,0,1,true);
        UI.Txt(N(Stock),X+372,U+27,18,Stock?Ink:Ghost,1,0,1,true);
        UI.Switch(X+443,U+13,Auto,TEXT("KeepGood"),Item,Auto?-1:Item==Fish||Item==Coconuts?10:0);
        if(Auto)UI.Stepper(X+534,U+9,120,N(Keep),TEXT("KeepMore"),Item,10);else UI.Txt(TEXT("–"),X+594,U+27,17,Ghost,1);
        const int Sell=FMath::Min(Here,FMath::Max(0,QuayRoom(G)-Q.Handled));UI.Button(X+680,U+8,184,38,Sell?TEXT("出售 ")+N(Sell)+TEXT("  +$")+N(FMath::RoundToInt32(WorldPrice(G,Item)*Sell)):FString(TEXT("出售")),TEXT("SellGood"),Item,Sell,Sell?Primary:OnLight,-1,Sell>0,Here?TEXT("今日装卸已满"):TEXT("库存不足"));
    }
    UI.Paging(X+320,Y+640,268,Items.Num(),Per);
    // The quay, and how much of our own life we make ourselves
    const double R=X+900;UI.Card(R,Y+163,292,136,20);UI.Icon(Container,R+42,Y+201,46);UI.Txt(TEXT("码头"),R+72,Y+192,18,Ink,0,0,1,true);UI.Txt(TEXT("昨日负荷 ")+N(Q.Load)+TEXT("%"),R+72,Y+216,14.5,Q.Load>90?Brick:Muted);
    UI.Meter(R+24,Y+246,244,12,Q.Load*.01,Q.Load>90?Coral:Sea,Soft);UI.Txt(TEXT("日运力 ")+N(QuayRoom(G))+TEXT(" 箱"),R+24,Y+276,15,Muted);
    const double Own[2]={SelfFed(G),SelfPowered(G)};const TCHAR* Labels_[2]={TEXT("粮食自给"),TEXT("能源自给")};const int Icons[2]={Loaf,Bolt};
    for(int I=0;I<2;++I){const double A=R+I*150;UI.Card(A,Y+313,142,170,20);Ring(UI,A+71,Y+380,42,9,Own[I]*UI.Fade,Own[I]<.4?Coral:Sea,Soft);UI.Icon(Icons[I],A+71,Y+380,38);UI.Txt(N(FMath::RoundToInt32(Own[I]*100))+TEXT("%"),A+71,Y+440,19,Ink,1,0,1,true);UI.Txt(Labels_[I],A+71,Y+463,14,Muted,1);}
    UI.Card(R,Y+497,292,184,20);UI.Txt(TEXT("进口"),R+24,Y+521,17,Muted,0,0,1,true);const auto& F=G.S.Treasury.Last;int Row=0;
    for(int Why:{int(DollarFuel),int(DollarFood),int(DollarGoods),int(DollarKeep)})if(F.IsValidIndex(Why)){const double U=Y+536+Row++*34;UI.Icon(Why==DollarFuel?Oil:Why==DollarFood?Loaf:Why==DollarGoods?Bag:Tools,R+38,U+16,26);UI.Txt(DollarNames[Why],R+58,U+16,16,Ink);UI.Txt(Dollars(FMath::Abs(F[Why])),R+268,U+16,16,Ink,2,0,1,true);}
}
void DealTab(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& Q=G.S.Trade;int At=0;
    auto Slot=[&](double& A,double& U){A=X+24+(At%3)*394;U=Y+163+(At/3)*262;++At;};
    for(int Side=0;Side<2;++Side)
    {
        const auto& List=Side?Q.Offers:Q.Deals;
        for(int I=0;I<List.Num();++I)
        {
            const auto& D=List[I];double A,U;Slot(A,U);if(At>6)return;UI.Card(A,U,380,248,20);if(At==1)Explain(UI,TEXT("DealCard"),A,U,380,248);DrawFlag(UI,A+22,U+20,54,36,ForeignFlag(D.Country),0);UI.Txt(CountryNames[D.Country],A+90,U+38,19,Ink,0,0,1,true);
            UI.Txt(Side?N(D.Due-G.S.Day+1)+TEXT(" 天内答复"):TEXT("剩余 ")+N(D.Due-G.S.Day)+TEXT(" 天"),A+358,U+38,15,D.Due-G.S.Day<4?Brick:Muted,2,0,1,true);
            UI.Good(D.Item,A+58,U+110,74);UI.Txt(FString(Goods[D.Item].Label)+TEXT(" ×")+N(D.Qty),A+106,U+98,21,Ink,0,250,1,true);UI.Txt(TEXT("单价 $")+N(D.Price)+TEXT("   市价 $")+N(FMath::RoundToInt32(WorldPrice(G,D.Item))),A+106,U+126,15.5,Muted,0,260);
            if(Side)UI.Button(A+22,U+176,336,50,TEXT("签约  +$")+N(D.Qty*D.Price),TEXT("TakeDeal"),I,0,Primary,Handshake,Q.Deals.Num()<3,TEXT("最多三份长单"));
            else {UI.Meter(A+22,U+176,336,14,double(D.Sent)/D.Qty,Sea,Soft);UI.Txt(TEXT("已交付 ")+Ratio(D.Sent,D.Qty),A+22,U+210,16,Muted);const int Have=StockOf(G,D.Item);UI.Txt(TEXT("库存 ")+N(Have),A+358,U+210,16,Have?Ink:Brick,2,0,1,true);}
        }
    }
    if(!At){UI.Card(X+24,Y+163,1168,518,20);UI.Icon(Handshake,X+608,Y+380,96);UI.Txt(TEXT("暂无外贸长单"),X+608,Y+450,20,Muted,1);}
}
}
bool TradePages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Trade)return false;
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("贸易"),Container);const auto& Q=UI.Captain->Game.S.Trade;UI.Icon(Dollar,X+190,Y+46,30);UI.Txt(TEXT("累计 $")+N(Q.Earned*10),X+212,Y+47,18,Muted,0,0,1,true);WorldChip(UI,X+1128,Y+46);
    UI.Tabs(X+24,Y+106,1168,{TEXT("出口"),Q.Offers.Num()?FString(TEXT("长单  "))+N(Q.Offers.Num()):FString(TEXT("长单"))});
    if(UI.Captain->Tab==1)DealTab(UI,X,Y);else ExportTab(UI,X,Y);return true;
}
bool TradeCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    auto& G=P.Game;
    if(Command==TEXT("KeepGood"))return SetKeep(G,A,B),true;
    if(Command==TEXT("KeepMore"))return SetKeep(G,A,FMath::Max(0,G.S.Trade.Keep[A]+B)),true;
    if(Command==TEXT("SellGood"))return SellAbroad(G,A,B),true;
    if(Command==TEXT("TakeDeal"))return TakeDeal(G,A),true;
    return false;
}
}
