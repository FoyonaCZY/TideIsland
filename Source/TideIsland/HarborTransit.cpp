#include "HarborTransit.h"
#include "HarborState.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "IslandFlag.h"
#include "IslandServices.h"
#include "IslandTransit.h"

namespace Harbor
{
namespace
{
using namespace Tide;
bool Have(const FSim& G,int Kind){for(const auto& L:G.S.Lands)if(L.Owned&&L.Built(Kind))return true;return false;}
void Head(AHarborHUD& UI,double A,double U,double W,int Icon,const TCHAR* Name,int Dollars0){UI.Icon(Icon,A+42,U+40,48);UI.Txt(Name,A+74,U+40,20,Ink,0,0,1,true);if(Dollars0>=0)UI.Txt(TEXT("+$")+N(Dollars0),A+W-22,U+40,20,Dollars0?Pine:Ghost,2,0,1,true);}
void Missing(AHarborHUD& UI,double A,double U,double W,double H,int Kind){UI.Drawing(Kind,A+W*.5,U+H-72,104,.55);if(const int Need=UI.Captain->Game.Locked(Kind))UI.Txt(FString::Printf(TEXT("目标 %d 解锁"),Need),A+W-24,U+88,15,Muted,2);}
}
bool TransitPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Transit)return false;
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Transit;double X,Y;UI.Frame(X,Y,1216,708,TEXT("过境"),Ship);UI.Icon(Dollar,X+190,Y+46,30);UI.Txt(TEXT("昨日 ")+Dollars(Q.Earned),X+212,Y+47,18,Muted,0,0,1,true);
    const auto By=[&](int I){return Q.LastBy.IsValidIndex(I)?Q.LastBy[I]:0;};const TArray<FString> Fees={TEXT("免费"),TEXT("低"),TEXT("中"),TEXT("高")};
    // ---- ships and planes that only pass
    for(int Side=0;Side<2;++Side)
    {
        const double A=X+24+Side*394,U=Y+110,W=380,H=232;UI.Card(A,U,W,H,20);Head(UI,A,U,W,Side?Plane:Ship,Side?TEXT("过境航班"):TEXT("过境货轮"),By(Side?FromPlanes:FromShips));
        if(Side&&!Have(G,ControlTower)){UI.Txt(TEXT("需要航管塔"),A+24,U+88,16,Muted);Missing(UI,A,U,W,H,ControlTower);continue;}
        const int Fee=Side?Q.AirFee:Q.ShipFee;TArray<FString> Help;for(int I=0;I<4;++I)Help.Add(N(Side?PlanesPerDay(G,I):ShipsPerDay(G,I))+(Side?TEXT(" 架"):TEXT(" 艘"))+TEXT(" ×$")+N(Side?AirFees[I]:ShipFees[I]));
        UI.Segments(A+22,U+82,W-44,46,Fees,Fee,Side?TEXT("AirFee"):TEXT("ShipFee"),0,Help);
        const int Many=Side?PlanesPerDay(G,Fee):ShipsPerDay(G,Fee),Each=Side?AirFees[Fee]:ShipFees[Fee];
        UI.Txt(N(Many),A+70,U+168,30,Ink,1,0,1,true);UI.Txt(Side?TEXT("架 / 天"):TEXT("艘 / 天"),A+70,U+200,14.5,Muted,1);UI.Txt(TEXT("×"),A+138,U+170,20,Ghost,1);UI.Txt(TEXT("$")+N(Each),A+200,U+168,30,Ink,1,0,1,true);UI.Txt(TEXT("="),A+258,U+170,20,Ghost,1);UI.Txt(TEXT("$")+N(Many*Each),A+318,U+168,30,Pine,1,0,1,true);
    }
    {
        // Two weeks of it
        const double A=X+812,U=Y+110;UI.Card(A,U,380,232,20);UI.Txt(TEXT("每日收入"),A+24,U+30,16,Muted,0,0,1,true);Trail(UI,A+24,U+58,332,146,Q.Past,Sea,10,TEXT(" $"));
    }
    // ---- fish
    {
        const double A=X+24,U=Y+356,W=574,H=328;UI.Card(A,U,W,H,20);Head(UI,A,U,W,Harbor::Fish,TEXT("渔权"),By(FromRights));
        UI.Txt(TEXT("鱼群"),A+24,U+84,16,Muted);UI.Meter(A+70,U+77,300,14,Q.Stock*.01,Q.Stock<50?Coral:Sea,Soft);UI.Txt(N(Q.Stock)+TEXT("%"),A+384,U+84,18,Q.Stock<50?Brick:Ink,0,0,1,true);UI.Txt(TEXT("产量 ")+N(FMath::RoundToInt32(CatchFactor(G)*100))+TEXT("%"),A+W-24,U+84,15,Muted,2);
        const auto Offers=Bids(G);for(int I=0;I<Offers.Num();++I){const double V=A+24+I*178;UI.Round(V,U+104,166,58,14,I?Soft:Leaf);DrawFlag(UI,V+12,U+118,42,28,ForeignFlag(Offers[I].Country),0);UI.Txt(CountryNames[Offers[I].Country],V+64,U+122,14.5,Muted);UI.Txt(TEXT("$")+N(Offers[I].Price)+TEXT(" / 天"),V+64,U+144,17,I?Ink:Pine,0,0,1,true);}
        const int Left=RightsLeft(G),Price=Offers.Num()?Offers[0].Price:0;static const int Sales_[3]={20,40,80};
        for(int I=0;I<3;++I)UI.Button(A+24+I*178,U+176,166,48,N(Sales_[I])+TEXT(" 天  $")+N(Sales_[I]*Price),TEXT("SellRights"),Sales_[I],0,Neutral,-1,Left>=Sales_[I]&&Price>0,TEXT("本季可售 ")+N(Left)+TEXT(" 天"));
        UI.Txt(TEXT("本季可售 ")+N(Left)+TEXT(" 天"),A+24,U+246,15,Muted);UI.Txt(TEXT("渔民好感 −"),A+W-24,U+246,15,Brick,2);
        UI.Rect(A+24,U+266,W-48,1,Rule);UI.Txt(TEXT("越境渔船"),A+24,U+295,16.5,Ink);UI.Segments(A+230,U+275,W-254,40,{TEXT("驱离"),TEXT("罚款 $300"),TEXT("扣船")},Q.Mercy,TEXT("Mercy"),0);
    }
    // ---- small country business
    const double A=X+612,U=Y+356,W=580;UI.Card(A,U,W,328,20);
    for(int I=0;I<4;++I)
    {
        const double V=U+8+I*79;if(I)UI.Rect(A+22,V,W-44,1,Rule);static const int Icons[4]={Wifi,Globe2,Oil,Rocket};static const TCHAR* Labels_[4]={TEXT("海底电缆"),TEXT("国家域名"),TEXT("方便旗"),TEXT("火箭发射")};static const int Kind[4]={CableStation,Mast,CargoPort,LaunchPad};static const int From[4]={FromCable,FromNames,FromFlag,FromRockets};
        UI.Icon(Icons[I],A+44,V+40,42);UI.Txt(Labels_[I],A+76,V+28,18,Ink,0,0,1,true);const bool Ready=I==1?LevelOf(G,ServNet)>=2:Have(G,Kind[I]);
        FString State;if(!Ready)State=I==1?FString(TEXT("需要网络 2 级")):FString(TEXT("需要"))+Plans[Kind[I]].Label;
        else if(I==0)State=Q.CableCut?FString(TEXT("中断，"))+N(Q.CableDays)+TEXT(" 天修复"):FString(TEXT("每日 +$70"));else if(I==1)State=N(Q.Domain)+TEXT(" 个域名");else if(I==2)State=Q.Registry<0?FString(TEXT("开放外轮船籍登记")):TEXT("已登记 ")+N(Q.Registry)+TEXT(" 艘");else State=Q.Launch?TEXT("第 ")+N(Q.Launch)+TEXT(" 天 10:00"):FString(TEXT("等待发射排期"));
        UI.Txt(State,A+76,V+53,15,Q.CableCut&&I==0?Brick:Muted,0,250);if(By(From[I]))UI.Txt(TEXT("+$")+N(By(From[I])),A+W-110,V+40,18,Pine,2,0,1,true);
        if(I==1||I==2){const bool On=I==1?Q.Naming:Q.Registry>=0;if(Ready||On)UI.Switch(A+W-74,V+26,On,I==1?TEXT("Naming"):TEXT("Registry"),On?0:1,0,I==2?TEXT("信誉 −，有漏油风险"):FString());}
        else if(!Ready){if(const int Need=G.Locked(Kind[I]))UI.Txt(FString::Printf(TEXT("目标 %d 解锁"),Need),A+W-24,V+40,14.5,Ghost,2);}
        else if(I==0&&Q.CableCut&&Q.CableDays>1)UI.Button(A+W-126,V+21,104,38,TEXT("抢修 $")+N(CableFee(G)),TEXT("MendCable"),0,0,Primary);
    }
    return true;
}
bool TransitCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    auto& G=P.Game;
    if(Command==TEXT("ShipFee"))return SetShipFee(G,B),true;if(Command==TEXT("AirFee"))return SetAirFee(G,B),true;
    if(Command==TEXT("SellRights"))return SellRights(G,A),true;if(Command==TEXT("Mercy"))return SetMercy(G,B),true;
    if(Command==TEXT("Naming"))return SetNaming(G,A!=0),true;if(Command==TEXT("Registry"))return SetRegistry(G,A!=0),true;
    if(Command==TEXT("MendCable"))return MendCable(G),true;
    return false;
}
}
