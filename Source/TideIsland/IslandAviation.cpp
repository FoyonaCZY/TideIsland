#include "IslandAviation.h"
#include "HarborTourism.h"
#include "IslandAbroad.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandSim.h"
#include "IslandTreasury.h"
#include "IslandVisitors.h"

namespace Tide
{
const TCHAR* PlaneNames[3]={TEXT("支线客机"),TEXT("中型客机"),TEXT("宽体客机")};
const TCHAR* VisaNames[3]={TEXT("免签"),TEXT("落地签"),TEXT("严格审批")};
bool HasAirport(const FSim& G){for(const auto& L:G.S.Lands)if(L.Owned&&L.Built(Airport))return true;return false;}
int AirportLevel(const FSim& G){int Top=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)if(B.Kind==Airport&&B.Ready())Top=FMath::Max(Top,B.Level);return Top;}
int RouteRoom(const FSim& G){const int Level=AirportLevel(G);if(!Level)return 0;int Towers=0;for(const auto& L:G.S.Lands)if(L.Owned)Towers+=L.Built(ControlTower);return Level*2+FMath::Min(2,Towers);}
TArray<FFlight> Flights(const FSim& G,int Day)
{
    TArray<FFlight> Out;if(!HasAirport(G))return Out;
    const auto& Routes=G.S.Aviation.Routes;
    for(int R=0;R<Routes.Num();++R)for(int I=0;I<Routes[R].Weekly;++I)if((Day+Routes[R].Country)%7==I*7/FMath::Max(1,Routes[R].Weekly))Out.Add({R,0});
    for(int I=0;I<Out.Num();++I)Out[I].Minute=8*60+35+int((I+.5)*(11.*60.)/Out.Num());
    return Out;
}
int FlightsOn(const FSim& G,int Day){return Flights(G,Day).Num();}
int AirSeats(const FSim& G,int Day){int N=0;for(const auto& One:Flights(G,Day))N+=PlaneSeats[FMath::Clamp(G.S.Aviation.Routes[One.Route].Size,0,2)];return N;}
double RouteWish(const FSim& G,int Country)
{
    static const double Homes[CountCountries]={70,190,130,80,16},Visas[3]={1.2,1.,.6};
    const auto& S=G.S;const auto& L=S.Lands[0];
    return Homes[FMath::Clamp(Country,0,CountCountries-1)]*(Country==Norland&&PactOn(G,MatterRetired)?1.6:1.)*(.3+S.Fame*.011)*FMath::Clamp(.35+Attraction(G,L)/70.,.35,1.7)*RatingFactor(S)*(1.+BondWith(G,Country)*.005)
        *Visas[FMath::Clamp(S.Aviation.Visa,0,2)]*FMath::Clamp(1.+G.Bonus(EBonus::GuestMoney,-1,0)*.8,.6,1.5)*FMath::Clamp(.45+L.Clean*.006,.45,1.05)*FMath::Max(.2,1.+G.Bonus(EBonus::Demand,-1,0));
}
int RouteFill(const FSim& G,const FTIRoute& Route)
{
    // Two planes from the same country share the same passengers.
    int Seats=0;for(const auto& R:G.S.Aviation.Routes)if(R.Country==Route.Country)Seats+=R.Weekly*PlaneSeats[FMath::Clamp(R.Size,0,2)];
    return FMath::Clamp(FMath::RoundToInt32(100.*RouteWish(G,Route.Country)/FMath::Max(1,Seats)),0,100);
}
int RouteNeeds(const FTIRoute& Route){static const int Least[3]={42,50,58};return FMath::Clamp(Least[FMath::Clamp(Route.Size,0,2)]+Route.Fee*2,5,95);}
int RouteCost(int Size){static const int Cost[3]={40,120,320};return Cost[FMath::Clamp(Size,0,2)];}
FString RouteIssue(const FSim& G,int Country,int Size)
{
    if(!HasAirport(G))return TEXT("需要机场");
    if(AirportLevel(G)<Size+1)return FString::Printf(TEXT("机场 %d 级"),Size+1);
    if(G.S.Aviation.Routes.Num()>=RouteRoom(G))return TEXT("航线已满");
    if(BondWith(G,Country)<-25)return TEXT("外交关系过低");
    if(G.S.Abroad.Trust<25)return TEXT("国际信誉过低");
    if(G.S.Treasury.Reserves<RouteCost(Size))return TEXT("外汇不足");
    return FString();
}
bool OpenRoute(FSim& G,int Country,int Size)
{
    if(Country<0||Country>=CountCountries||Size<0||Size>2)return false;
    if(const auto Why=RouteIssue(G,Country,Size);!Why.IsEmpty())return G.Fail(Why);
    SpendDollars(G,DollarBuild,RouteCost(Size));
    FTIRoute R;R.Country=Country;R.Size=Size;R.Weekly=2;R.Since=G.S.Day;G.S.Aviation.Routes.Add(R);
    Warm(G,Country,4);Sway(G,Merchants,4);G.Emit(EHappen::RouteOpened,Country,Size);G.Log(FString::Printf(TEXT("%s航线开通"),CountryNames[Country]),true);++G.Revision;return true;
}
bool ChangeRoute(FSim& G,int Index,int Weekly,int Fee)
{
    auto& R=G.S.Aviation.Routes;if(!R.IsValidIndex(Index))return false;
    R[Index].Weekly=FMath::Clamp(Weekly,1,14);R[Index].Fee=FMath::Clamp(Fee,-20,20);++G.Revision;return true;
}
bool CloseRoute(FSim& G,int Index)
{
    auto& R=G.S.Aviation.Routes;if(!R.IsValidIndex(Index))return false;
    Warm(G,R[Index].Country,-5);R.RemoveAt(Index);++G.Revision;return true;
}
bool SetVisa(FSim& G,int Visa){G.S.Aviation.Visa=FMath::Clamp(Visa,0,2);++G.Revision;return true;}
struct FAviationModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Aviation");}
    void Begin(FSim& G)override{auto& Q=G.S.Aviation;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);}
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Aviation;int Fees=0;
        for(const auto& One:Flights(G,S.Day))if(S.Weather!=Gale){Fees+=Q.Routes[One.Route].Fee;++Q.Landed;}
        if(Fees>0)EarnDollars(G,Guests,DollarGuests,Fees);else if(Fees<0)SpendDollars(G,DollarGoods,FMath::Min(-Fees,FMath::Max(0,S.Treasury.Reserves)));
        for(int I=Q.Routes.Num()-1;I>=0;--I)
        {
            auto& R=Q.Routes[I];R.Filled=(R.Filled*5+RouteFill(G,R))/6;
            R.Losing=R.Filled<RouteNeeds(R)&&S.Day-R.Since>5?R.Losing+1:FMath::Max(0,R.Losing-1);
            if(R.Losing==6)G.Log(FString::Printf(TEXT("%s航线客座率低迷，面临停飞"),CountryNames[R.Country]),true);
            if(R.Losing>=14){G.Log(FString::Printf(TEXT("%s航线停飞"),CountryNames[R.Country]),true);Q.Routes.RemoveAt(I);}
        }
        bool Pier=false;for(const auto& L:S.Lands)Pier|=L.Owned&&L.Id==0&&L.Built(CruisePier)>0;
        if(Pier&&S.Day==Q.Cruise)
        {
            ++Q.Cruises;EarnDollars(G,Guests,DollarGuests,60);S.Lands[0].Waste=FMath::Min(100,S.Lands[0].Waste+7);Sway(G,Greens,-2);
            S.Sea.Reef=FMath::Max(0,S.Sea.Reef-1);
        }
        if(!Pier)Q.Cruise=0;else if(Q.Cruise<=S.Day)Q.Cruise=S.Day+4+G.Roll(5);
    }
    double Bonus(const FSim& G,EBonus Kind,int,int Island)const override{return Kind==EBonus::Demand&&Island<=0?(G.S.Aviation.Visa==0?.12:G.S.Aviation.Visa==2?-.3:0.):0.;}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::TourismCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::TourismPages(UI,Page);}
    bool Valid(const FTISession& S)const override
    {
        const auto& Q=S.Aviation;if(Q.Visa<0||Q.Visa>2||Q.Routes.Num()>16)return false;
        for(const auto& R:Q.Routes)if(R.Country<0||R.Country>=CountCountries||R.Size<0||R.Size>2||R.Weekly<1||R.Weekly>14||R.Fee<-20||R.Fee>20)return false;
        return true;
    }
};
FModule& AviationModule(){static FAviationModule Module;return Module;}
}
