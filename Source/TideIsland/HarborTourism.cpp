#include "HarborTourism.h"
#include "HarborState.h"
#include "IslandAbroad.h"
#include "IslandAviation.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandFlag.h"
#include "IslandShops.h"
#include "IslandVisitors.h"

namespace Harbor
{
namespace
{
using namespace Tide;
constexpr int PickBase=100; // Pick on this page: PickBase + country while a new route is being chosen
void RoutesTab(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Aviation;const int Room=RouteRoom(G);
    if(!HasAirport(G))
    {
        UI.Card(X+24,Y+163,1168,518,20);UI.Drawing(Airport,X+608,Y+340,230);UI.Txt(TEXT("未建机场"),X+608,Y+480,24,Ink,1,0,1,true);
        const int Need=G.Locked(Airport);UI.Txt(Need?FString::Printf(TEXT("目标 %d 解锁"),Need):FString(TEXT("有机场后，可与外国开通航线")),X+608,Y+524,17,Muted,1);return;
    }
    for(int I=0;I<Q.Routes.Num()&&I<4;++I)
    {
        const auto& R=Q.Routes[I];const double U=Y+163+I*104,A=X+24;const int Need=RouteNeeds(R);const bool Bad=R.Filled<Need;
        UI.Card(A,U,860,96,18);DrawFlag(UI,A+20,U+27,63,42,ForeignFlag(R.Country),0);UI.Txt(CountryNames[R.Country],A+100,U+34,19,Ink,0,0,1,true);UI.Txt(PlaneNames[FMath::Clamp(R.Size,0,2)]+(TEXT("  ")+N(PlaneSeats[FMath::Clamp(R.Size,0,2)])+TEXT(" 座")),A+100,U+62,15,Muted);
        UI.Txt(TEXT("上座"),A+252,U+30,14.5,Muted);UI.Txt(N(R.Filled)+TEXT("%"),A+400,U+30,17,Bad?Brick:Ink,2,0,1,true);UI.Meter(A+252,U+52,148,12,R.Filled*.01,Bad?Coral:Sea,Soft);UI.Rect(A+252+1.48*Need,U+46,2,24,Ink);UI.Hit(A+246,U+18,160,60,NAME_None,0,0,TEXT("保底上座率 ")+N(Need)+TEXT("%"));
        UI.Txt(TEXT("每周"),A+434,U+30,14.5,Muted);UI.Stepper(A+430,U+44,128,N(R.Weekly)+TEXT(" 班"),TEXT("RouteWeekly"),I,1);
        UI.Txt(R.Fee<0?TEXT("补贴"):TEXT("起降费"),A+584,U+30,14.5,Muted);UI.Stepper(A+580,U+44,150,DollarSwing(R.Fee),TEXT("RouteFee"),I,1);
        UI.Button(A+762,U+30,80,38,TEXT("停飞"),TEXT("CloseRoute"),I,0,OnLight);
    }
    if(Q.Routes.Num()<4)
    {
        // A new one: from where, and in what
        const double U=Y+163+Q.Routes.Num()*104,A=X+24;const int Country=P.Pick>=PickBase&&P.Pick<PickBase+CountCountries?P.Pick-PickBase:int(Donglan);
        UI.Card(A,U,860,Q.Routes.Num()<3?200:96,18);if(Q.Routes.Num()<3)
        {
            UI.Txt(TEXT("新航线"),A+22,U+28,18,Ink,0,0,1,true);
            for(int C=0;C<CountCountries;++C){const double V=A+22+C*164;const double H=UI.Hover(V,U+48,154,58,TEXT("RouteFrom"),C);UI.Round(V,U+48,154,58,14,C==Country?Leaf:Soft);if(H>0)UI.Round(V,U+48,154,58,14,White,H*.4);DrawFlag(UI,V+12,U+63,42,28,ForeignFlag(C),0);UI.Txt(CountryNames[C],V+64,U+66,16,Ink,0,0,1,true);UI.Txt(N(FMath::RoundToInt32(RouteWish(G,C)))+TEXT(" 人/周"),V+64,U+90,13.5,Muted);}
            for(int Size=0;Size<3;++Size){const auto Why=RouteIssue(G,Country,Size);UI.Button(A+22+Size*274,U+124,262,54,PlaneNames[Size]+(TEXT("  ")+Dollars(RouteCost(Size))),TEXT("OpenRoute"),Country,Size,Primary,Plane,Why.IsEmpty(),Why);}
        }
        else UI.Txt(TEXT("航线已满，需先停飞"),A+430,U+48,17,Muted,1);
    }
    const double R=X+900;UI.Card(R,Y+163,292,150,20);UI.Icon(Plane,R+42,Y+203,48);UI.Txt(TEXT("今日航班"),R+76,Y+192,15,Muted);UI.Txt(N(FlightsOn(G,G.S.Day))+TEXT(" 班  ")+N(AirSeats(G,G.S.Day))+TEXT(" 座"),R+76,Y+216,19,Ink,0,0,1,true);UI.Txt(TEXT("航线 ")+Ratio(Q.Routes.Num(),Room),R+24,Y+268,16,Muted);UI.Txt(TEXT("机场 ")+N(AirportLevel(G))+TEXT(" 级"),R+268,Y+268,16,Muted,2);
    UI.Card(R,Y+327,292,150,20);UI.Icon(Ship,R+42,Y+367,48);UI.Txt(TEXT("邮轮"),R+76,Y+356,15,Muted);const int Wait=Q.Cruise-G.S.Day;UI.Txt(!Q.Cruise?FString(TEXT("未建码头")):Wait<=0?FString(TEXT("今日靠港")):N(Wait)+TEXT(" 天后"),R+76,Y+380,19,Ink,0,0,1,true);if(!Q.Cruise)UI.Txt(G.Locked(CruisePier)?FString::Printf(TEXT("目标 %d 解锁"),G.Locked(CruisePier)):TEXT("需要")+FString(Plans[CruisePier].Label),R+24,Y+436,15,Muted);else UI.Txt(TEXT("单次 ")+N(CruisePeople)+TEXT(" 人，停留 7 小时"),R+24,Y+436,15,Muted);
    UI.Card(R,Y+491,292,190,20);UI.Txt(TEXT("签证"),R+24,Y+518,17,Muted,0,0,1,true);UI.Segments(R+18,Y+538,256,44,{VisaNames[0],VisaNames[1],VisaNames[2]},Q.Visa,TEXT("Visa"),0,{TEXT("游客 +20%"),TEXT("无加成"),TEXT("游客 −40%")});
    UI.Txt(TEXT("信誉"),R+24,Y+616,16,Muted);UI.Meter(R+72,Y+609,150,12,G.S.Abroad.Trust*.01,G.S.Abroad.Trust<40?Coral:Sea,Soft);UI.Txt(N(G.S.Abroad.Trust),R+268,Y+616,17,Ink,2,0,1,true);
}
void GuestsTab(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& S=G.S;const auto& L=S.Lands[0];
    int Beds=0,Taken=0;for(const auto& B:L.Places)if(Lodging(B.Kind)&&B.Ready())Beds+=BedsIn(B);int ByWay[3]={};int Kinds[CountGuestTypes]={};
    for(const auto& Guest:S.VisitorBook.Guests)if(!Guest.Island){Taken+=Guest.Room?Guest.Size:0;ByWay[FMath::Clamp(Guest.By,0,2)]+=Guest.Size;Kinds[Guest.Type]+=Guest.Size;}
    const FTIMarketDay* Last=S.Market.Last.Num()?&S.Market.Last[0]:nullptr;
    Pocket(UI,X+24,Y+163,280,84,Ticket,TEXT("岛上游客"),N(ByWay[0]+ByWay[1]+ByWay[2]),FString(),0);
    Pocket(UI,X+320,Y+163,280,84,Bed,TEXT("床位"),Ratio(Taken,Beds),Last&&Last->NoRoom?TEXT("−")+N(Last->NoRoom):FString(),-1);
    Pocket(UI,X+616,Y+163,280,84,Boat,TEXT("渡轮座位"),N(BoatSeats(L)),Last&&Last->NoSeat?TEXT("−")+N(Last->NoSeat):FString(),-1);
    Pocket(UI,X+912,Y+163,280,84,Star,TEXT("评分"),S.VisitorBook.Rating?FString::Printf(TEXT("%.1f"),S.VisitorBook.Rating*.1):FString(TEXT("–")),FString(),0);
    // What they were looking for and did not find, with the house that would have had it
    UI.Card(X+24,Y+261,580,420,20);UI.Txt(TEXT("缺口"),X+48,Y+290,18,Ink,0,0,1,true);int Row=0;static const int Wish[CountNeeds]={Cutlery,Tea,Swim,Eye,Bag,Bed,Tissue};
    TArray<int> Needs;if(Last&&Last->Unmet.Num()==CountNeeds)for(int I=0;I<CountNeeds;++I)if(I==NeedSleep?Last->NoRoom>0:Last->Unmet[I]>0)Needs.Add(I);auto Asked=[&](int I){return I==NeedSleep?Last->NoRoom:Last->Unmet[I];};Needs.Sort([&](int A,int B){return Asked(A)>Asked(B);});
    for(int Need:Needs)
    {
        if(Row>=6)break;const double U=Y+314+Row++*60;UI.Icon(Wish[Need],X+66,U+26,36);UI.Txt(NeedNames[Need],X+94,U+26,17.5,Ink,0,0,1,true);UI.Round(X+164,U+19,FMath::Max(6.,190.*Asked(Need)/FMath::Max(1,Asked(Needs[0]))*UI.Fade),14,5,Coral);UI.Txt(N(Asked(Need)),X+392,U+26,17,Ink,2,0,1,true);
    }
    if(!Row)UI.Txt(TEXT("暂无缺口"),X+314,Y+470,19,Muted,1);
    UI.Card(X+620,Y+261,572,420,20);UI.Txt(TEXT("客源"),X+644,Y+290,18,Ink,0,0,1,true);const TCHAR* Ways[3]={TEXT("渡轮"),TEXT("飞机"),TEXT("邮轮")};for(int I=0;I<3;++I)UI.Txt(Ways[I]+(TEXT(" ")+N(ByWay[I])),X+1168-I*90,Y+290,15,Muted,2);
    TArray<int> Types;int Most=1;for(int I=0;I<CountGuestTypes;++I){Types.Add(I);Most=FMath::Max(Most,Kinds[I]);}Types.Sort([&](int A,int B){return Kinds[A]>Kinds[B];});
    for(int I=0;I<8;++I){const int T=Types[I];const double U=Y+314+I*39;UI.Txt(GuestTypes[T].Label,X+644,U+16,16,Kinds[T]?Ink:Ghost);UI.Round(X+740,U+9,FMath::Max(4.,340.*Kinds[T]/Most*UI.Fade),14,5,Kinds[T]?Sea:Rule);UI.Txt(N(Kinds[T]),X+1168,U+16,16,Kinds[T]?Ink:Ghost,2,0,1,true);}
    UI.PageButton(X+1030,Y+632,138,38,TEXT("点评"),EPage::Reviews,Star,OnLight);
}
}
bool TourismPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Tourism)return false;
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("旅游"),Plane);WorldChip(UI,X+1128,Y+46,{Tide::TurnFilm,Tide::TurnSlump});UI.Tabs(X+24,Y+106,1168,{TEXT("游客"),TEXT("航线")});
    if(UI.Captain->Tab==1)RoutesTab(UI,X,Y);else GuestsTab(UI,X,Y);return true;
}
bool TourismCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    auto& G=P.Game;const auto& R=G.S.Aviation.Routes;
    if(Command==TEXT("RouteFrom")){P.Pick=PickBase+A;return true;}
    if(Command==TEXT("OpenRoute"))return OpenRoute(G,A,B),true;if(Command==TEXT("CloseRoute"))return CloseRoute(G,A),true;if(Command==TEXT("Visa"))return SetVisa(G,B),true;
    if(Command==TEXT("RouteWeekly"))return R.IsValidIndex(A)&&ChangeRoute(G,A,R[A].Weekly+B,R[A].Fee),true;if(Command==TEXT("RouteFee"))return R.IsValidIndex(A)&&ChangeRoute(G,A,R[A].Weekly,R[A].Fee+B),true;
    return false;
}
}
