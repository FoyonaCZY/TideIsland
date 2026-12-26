#include "IslandTransit.h"
#include "HarborTransit.h"
#include "IslandAbroad.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
const TCHAR* SourceNames[CountSources]={TEXT("过境货轮"),TEXT("过境航班"),TEXT("海底电缆"),TEXT("国家域名"),TEXT("捕鱼权"),TEXT("方便旗"),TEXT("商业发射")};
const int ShipFees[4]={0,20,45,80},AirFees[4]={0,15,35,60};
static const double Stays[4]={1.,.86,.6,.3}; // how many still come this way when it costs something
static int All(const FSim& G,int Kind){int N=0;for(const auto& L:G.S.Lands)if(L.Owned)N+=L.Total(Kind);return N;}
static int Fixed(int Day,int Salt,int Range){uint32 X=uint32(Day)*2654435761u+uint32(Salt)*40503u;X^=X>>15;X*=2246822519u;X^=X>>13;return int(X%uint32(FMath::Max(1,Range)));}
int ShipsPerDay(const FSim& G,int Fee)
{
    // A light they can steer by and a quay to fill the tanks bring more of them past us.
    const double Traffic=7.+2.*FMath::Min(1,All(G,Beacon))+3.5*FMath::Min(3,All(G,CargoPort))+(LawOn(G,LawFreePort)?3.:0.);
    return FMath::Max(0,FMath::RoundToInt32(Traffic*Stays[FMath::Clamp(Fee,0,3)]));
}
int PlanesPerDay(const FSim& G,int Fee)
{
    const int Towers=FMath::Min(3,All(G,ControlTower));
    return Towers?FMath::Max(0,FMath::RoundToInt32((7.+4.*Towers)*Stays[FMath::Clamp(Fee,0,3)])):0;
}
static TArray<int> Spread(int Day,int Many,int Salt)
{
    TArray<int> Out;for(int I=0;I<Many;++I)Out.Add(6*60+20+int((I+.5)*(15.2*60.)/Many)+Fixed(Day*31+I,Salt,21)-10);
    Out.Sort();return Out;
}
TArray<int> PassingShips(const FSim& G,int Day){return G.S.Weather==Gale&&Day==G.S.Day?TArray<int>():Spread(Day,ShipsPerDay(G,G.S.Transit.ShipFee),3);}
TArray<int> PassingPlanes(const FSim& G,int Day){return Spread(Day,PlanesPerDay(G,G.S.Transit.AirFee),7);}
bool SetShipFee(FSim& G,int Fee){G.S.Transit.ShipFee=FMath::Clamp(Fee,0,3);++G.Revision;return true;}
bool SetAirFee(FSim& G,int Fee)
{
    if(!All(G,ControlTower))return G.Fail(TEXT("需要航管塔"));
    G.S.Transit.AirFee=FMath::Clamp(Fee,0,3);++G.Revision;return true;
}
// ---- fish
double CatchFactor(const FSim& G){return FMath::Clamp(.35+G.S.Transit.Stock*.0085,.4,1.15);}
TArray<FBid> Bids(const FSim& G)
{
    static const double Eager[CountCountries]={.86,1.12,.95,.7,.4};const int Quarter=(G.S.Day-1)/SeasonDays;
    TArray<FBid> Out;for(int C:{Donglan,Jinsha,Norland})if(BondWith(G,C)>-40)
        Out.Add({C,FMath::RoundToInt32(34.*Eager[C]*(.3+G.S.Transit.Stock*.0088)*(1.+BondWith(G,C)*.003)*(.88+Fixed(Quarter,C+11,25)*.01))});
    Out.Sort([](const FBid& A,const FBid& B){return A.Price>B.Price;});return Out;
}
int RightsLeft(const FSim& G){const auto& Q=G.S.Transit;return Q.RightsDay&&(Q.RightsDay-1)/SeasonDays==(G.S.Day-1)/SeasonDays?FMath::Max(0,MostRights-Q.RightsSold):MostRights;}
static void Take(FSim& G,int Source,int Dollars)
{
    auto& Q=G.S.Transit;if(Q.By.Num()!=CountSources)Q.By.SetNumZeroed(CountSources);
    Q.By[Source]+=Dollars;Q.Change+=Dollars;
    if(const int Tens=Q.Change/10;Tens>0){Q.Change-=Tens*10;EarnDollars(G,Transit,DollarTransit,Tens);}
}
bool SellRights(FSim& G,int Days)
{
    auto& Q=G.S.Transit;const auto All0=Bids(G);
    if(All0.IsEmpty())return G.Fail(TEXT("暂无国家出价"));
    if(Days<=0||Days>RightsLeft(G))return G.Fail(TEXT("本季配额已售罄"));
    if(!Q.RightsDay||(Q.RightsDay-1)/SeasonDays!=(G.S.Day-1)/SeasonDays)Q.RightsSold=0;
    const auto& Best=All0[0];Q.Rights+=Days;Q.RightsSold+=Days;Q.RightsDay=G.S.Day;Q.RightsPrice=Best.Price;Q.RightsBuyer=Best.Country;
    Take(G,FromRights,Days*Best.Price);
    Sway(G,Fishers,-FMath::DivideAndRoundUp(Days,14));Sway(G,Greens,-FMath::DivideAndRoundUp(Days,30));Warm(G,Best.Country,FMath::DivideAndRoundUp(Days,25));
    G.Emit(EHappen::RightsSold,Best.Country,Days);G.Report(FString::Printf(TEXT("%s买下 %d 天  +$%s"),CountryNames[Best.Country],Days,*FText::AsNumber(Days*Best.Price).ToString()));
    ++G.Revision;return true;
}
// ---- names, flags, the cable
bool SetNaming(FSim& G,bool On)
{
    if(On&&LevelOf(G,ServNet)<2)return G.Fail(TEXT("需要网络 2 级"));
    G.S.Transit.Naming=On;++G.Revision;return true;
}
bool SetRegistry(FSim& G,bool On)
{
    auto& Q=G.S.Transit;if(On==(Q.Registry>=0))return true;
    if(On&&!All(G,CargoPort))return G.Fail(TEXT("需要货运港"));
    Q.Registry=On?3:-1;G.S.Abroad.Trust=FMath::Clamp(G.S.Abroad.Trust-(On?4:0),0,100);++G.Revision;return true;
}
bool SetMercy(FSim& G,int How){G.S.Transit.Mercy=FMath::Clamp(How,0,2);++G.Revision;return true;}
int CableFee(const FSim&){return 800;}
bool MendCable(FSim& G)
{
    auto& Q=G.S.Transit;if(!Q.CableCut||Q.CableDays<=1)return false; // the ship is on its way already
    if(!SpendDollars(G,DollarKeep,CableFee(G)/10))return false;
    Q.CableDays=1;++G.Revision;return true;
}
void CutCable(FSim& G)
{
    auto& Q=G.S.Transit;if(Q.CableCut||!All(G,CableStation))return;
    Q.CableCut=true;Q.CableDays=6;G.Emit(EHappen::CableCut);G.Log(TEXT("海底电缆受损中断"),true);++G.Revision;
}
int TransitIncome(const FSim& G){return G.S.Transit.Earned;}
struct FTransitModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Transit");}
    void Begin(FSim& G)override
    {
        auto& Q=G.S.Transit;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);
        for(auto* List:{&Q.By,&Q.LastBy})List->SetNumZeroed(CountSources);
    }
    void Hour(FSim& G,int)override
    {
        // Whoever has gone by since the last full hour has paid.
        auto& Q=G.S.Transit;const int Now=G.S.Minute;
        for(;;){const auto Ships=PassingShips(G,G.S.Day);if(!Ships.IsValidIndex(Q.Ships)||Ships[Q.Ships]>Now)break;++Q.Ships;const int Pay=ShipFees[Q.ShipFee];if(Pay)Take(G,FromShips,Pay);G.Emit(EHappen::ShipPassed,Q.ShipFee,Pay);}
        for(;;){const auto Planes=PassingPlanes(G,G.S.Day);if(!Planes.IsValidIndex(Q.Planes)||Planes[Q.Planes]>Now)break;++Q.Planes;const int Pay=PactOn(G,MatterFuel)&&Q.Planes%3==0?0:AirFees[Q.AirFee];if(Pay)Take(G,FromPlanes,Pay);G.Emit(EHappen::PlanePassed,Q.AirFee,Pay);}
        if(Q.Launch==G.S.Day&&Now==10*60)Rocket(G);
    }
    static void Rocket(FSim& G)
    {
        auto& Q=G.S.Transit;const bool Good=G.Roll(100)<88;Q.Launch=G.S.Day+8+G.Roll(4);
        Take(G,FromRockets,Good?5200:2600);Sway(G,Greens,Good?-2:-7);Sway(G,Youth,Good?4:0);if(Good)G.Award(0,4);
        G.Emit(EHappen::RocketUp,Good?1:0);G.Log(Good?TEXT("火箭发射成功"):TEXT("火箭发射失利，残骸坠海"),true);if(!Good)G.S.Sea.Reef=FMath::Max(0,G.S.Sea.Reef-4);
    }
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Transit;
        // The sea. Fish come back by themselves as long as enough of them are left.
        const double Full=Q.Stock*.01;int Boats=0;for(const auto& L:S.Lands)if(L.Owned)for(const auto& B:L.Places)if(B.Kind==Fishery&&B.Jobs>0&&B.Ready())Boats+=B.Level;
        const int Used=Q.Rights>0?FMath::Min(Q.Rights,FMath::DivideAndRoundUp(Q.RightsSold,10)):0;Q.Rights-=Used;
        double Grow=5.2*Full*(1.05-Full)-Used*.15-Boats*.022;if(LawOn(G,LawReserve))Grow+=.35;
        // Boats that come at night without having paid.
        const bool Guarded=All(G,Patrol)>0;
        if(G.Roll(100)<(Guarded?6:17))
        {
            const int Who=G.Roll(3)==0?int(Jinsha):int(Donglan);Grow-=.9;
            if(Guarded&&G.Roll(100)<82)
            {
                ++Q.Poachers;static const int Fine[3]={0,300,1400},Cold[3]={2,-3,-11};
                if(Fine[Q.Mercy])Take(G,FromRights,Fine[Q.Mercy]);Warm(G,Who,Cold[Q.Mercy]);Sway(G,Fishers,Q.Mercy==0?-4:3);
                G.Emit(EHappen::PoacherCaught,Who,Fine[Q.Mercy]);G.Log(FString::Printf(TEXT("查获%s越境渔船%s"),CountryNames[Who],Q.Mercy==0?TEXT("，已驱离"):Q.Mercy==1?TEXT("，罚款 $300"):TEXT("，已扣押没收")),true);
            }
        }
        Q.StockDust+=FMath::RoundToInt32(Grow*100.);const int Whole=Q.StockDust/100;Q.StockDust-=Whole*100;Q.Stock=FMath::Clamp(Q.Stock+Whole,0,100);
        if(All(G,CableStation))
        {
            if(Q.CableCut){if(--Q.CableDays<=0){Q.CableCut=false;G.Log(TEXT("海底电缆修复通畅"),true);}}
            else {Take(G,FromCable,70);if(G.Roll(1000)<2+Used)CutCable(G);}
        }
        if(Q.Naming)
        {
            const int Net=LevelOf(G,ServNet);if(Net<2)Q.Naming=false;
            Q.Domain+=1+Net+G.Roll(3);
            if(G.Roll(100)<2){const int Rush=150+G.Roll(260);Q.Domain+=Rush;G.Log(FString::Printf(TEXT("国家域名走红，单日注册 %d 个"),Rush),true);G.Award(0,3);}
            Take(G,FromNames,FMath::RoundToInt32(Q.Domain*.22));
        }
        if(Q.Registry>=0)
        {
            if(Q.Registry<60&&G.Roll(100)<38)++Q.Registry;
            Take(G,FromFlag,Q.Registry*4);if(G.Roll(1000)<Q.Registry)S.Abroad.Trust=FMath::Max(0,S.Abroad.Trust-1);
            if(G.Roll(10000)<Q.Registry*2)
            {
                S.Sea.Reef=FMath::Max(0,S.Sea.Reef-13);S.Abroad.Trust=FMath::Max(0,S.Abroad.Trust-8);Sway(G,Greens,-14);Sway(G,Fishers,-8);
                SpendDollars(G,DollarKeep,FMath::Min(150,FMath::Max(0,S.Treasury.Reserves)));G.Log(TEXT("悬挂我国方便旗的油轮发生漏油事故"),true);G.Emit(EHappen::ReefChanged,-1,-13);
            }
        }
        if(All(G,LaunchPad)&&!Q.Launch){Q.Launch=S.Day+3;G.Log(TEXT("商业航天公司签约入驻发射场"),true);}
        if(!All(G,LaunchPad))Q.Launch=0;
        int Sum=0;for(int V:Q.By)Sum+=V;Q.Earned=Sum/10;Q.LastBy=Q.By;Q.By.Init(0,CountSources);Q.Past.Insert(Q.Earned,0);if(Q.Past.Num()>28)Q.Past.SetNum(28);
        Q.LastShips=Q.Ships;Q.LastPlanes=Q.Planes;Q.Ships=Q.Planes=0;
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::TransitCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::TransitPages(UI,Page);}
    bool Valid(const FTISession& S)const override
    {
        const auto& Q=S.Transit;
        return Q.ShipFee>=0&&Q.ShipFee<4&&Q.AirFee>=0&&Q.AirFee<4&&Q.Stock>=0&&Q.Stock<=100&&Q.Mercy>=0&&Q.Mercy<3&&Q.Rights>=0&&Q.Registry>=-1&&Q.Past.Num()<=28&&(Q.By.IsEmpty()||Q.By.Num()==CountSources);
    }
};
FModule& TransitModule(){static FTransitModule Module;return Module;}
}
