#include "IslandServices.h"
#include "HarborNation.h"
#include "IslandAviation.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandSim.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"
#include "IslandVisitors.h"

namespace Tide
{
const TCHAR* ServiceNames[CountServices]={TEXT("电力"),TEXT("供水"),TEXT("环卫"),TEXT("道路"),TEXT("网络"),TEXT("住房"),TEXT("医疗"),TEXT("教育"),TEXT("治安"),TEXT("港口航空")};
// What there has to be for levels 2 to 5.
static const int Steps[CountServices][4]={{30,90,240,600},{40,110,280,650},{60,150,350,800},{120,240,420,700},{100,300,600,1000},{36,90,220,480},{60,150,350,700},{40,110,240,420},{60,180,380,700},{60,160,360,720}};
struct FAmount {int Supply=0,Demand=0,Quality=100;};
// A place counts as far as somebody works in it.
static double Manned(const FTIPlace& B){const int Slots=B.JobSlots();return !B.Ready()?0.:Slots?double(B.Jobs)/Slots:1.;}
static double Sum(const FSim& G,std::initializer_list<TPair<int,int>> List)
{
    double Out=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)for(const auto& One:List)if(B.Kind==One.Key)Out+=One.Value*B.Level*Manned(B);
    return Out;
}
static FAmount Measure(const FSim& G,int Service)
{
    const auto& S=G.S;FAmount A;int People=0,Visitors=0,Works=0;
    for(const auto& L:S.Lands)if(L.Owned){People+=L.People.Num();Visitors+=L.Visitors;for(const auto& B:L.Places)Works+=B.Ready()&&Plans[B.Kind].Group==3;}
    A.Quality=BudgetOf(G,Service==ServHealth?BudgetHealth:Service==ServSchool?BudgetSchool:Service==ServSafety?BudgetSafety:BudgetWorks);
    switch(Service)
    {
    case ServPower:for(const auto& L:S.Lands)if(L.Owned){A.Supply+=L.Power;A.Demand+=L.Demand;}break;
    case ServWater:for(const auto& L:S.Lands)if(L.Owned){A.Supply+=L.Capacity;A.Demand+=L.Used;}break;
    case ServWaste:A.Supply=60+int(Sum(G,{{Recycle,84},{Sewage,360}})*BudgetOf(G,BudgetWorks)*.01);A.Demand=(People+Visitors*3/2+Works*12)*(LawOn(G,LawPlastic)?3:4)/4;break;
    case ServRoads:A.Supply=int(Sum(G,{{Road,3},{Lamp,3},{Stop,40},{GasStation,60},{EbikeDock,15}}));A.Demand=People+Visitors/2+Works*8;break;
    case ServNet:A.Supply=20+int(Sum(G,{{Mast,120},{CableStation,G.S.Transit.CableCut?0:420}}));A.Demand=People+Visitors;break;
    case ServHomes:for(const auto& L:S.Lands)if(L.Owned)A.Supply+=L.Housing();A.Demand=People;A.Quality=100;break;
    case ServHealth:A.Supply=int(Sum(G,{{Clinic,60},{Hospital,260}})*(LawOn(G,LawCare)?1.3:1.));A.Demand=People+Visitors/3;break;
    case ServSchool:A.Supply=int(Sum(G,{{School,40},{College,150}}));A.Demand=FMath::Max(1,People*7/20);break;
    case ServSafety:A.Supply=int(Sum(G,{{Police,120},{FireHouse,60},{Patrol,60},{Lamp,2}}));A.Demand=People+Visitors;break;
    default:for(const auto& L:S.Lands)if(L.Owned)A.Supply+=BoatSeats(L);A.Supply+=AirSeats(G,S.Day)+QuayRoom(G);A.Demand=FMath::Max(12,Visitors+People/6);break;
    }
    return A;
}
static int LevelFor(int Service,const FAmount& A)
{
    int Level=1;for(int I=0;I<4;++I)if(A.Supply>=Steps[Service][I])Level=I+2;
    if(A.Supply<A.Demand*.85)--Level;if(A.Supply<A.Demand*.5)--Level;if(A.Quality<70)--Level;
    return FMath::Clamp(Level,1,5);
}
int LevelOf(const FSim& G,int Service){const auto& L=G.S.Services.Level;return L.IsValidIndex(Service)?L[Service]:1;}
double Covered(const FSim& G,int Service)
{
    const auto& Q=G.S.Services;if(!Q.Supply.IsValidIndex(Service)||!Q.Demand.IsValidIndex(Service))return 0.;
    return Q.Demand[Service]<=0?1.:FMath::Clamp(double(Q.Supply[Service])/Q.Demand[Service],0.,1.);
}
double CoveredAt(const FSim& G,const FTILand& L,int Service,FIntPoint At)
{
    double Best=0;
    for(const auto& B:L.Places)
    {
        const int Reach=Service==ServHealth?(B.Kind==Hospital?16:B.Kind==Clinic?8:0):Service==ServSafety?(B.Kind==Police?9:B.Kind==FireHouse?8:0):Service==ServSchool?(B.Kind==School?10:B.Kind==College?18:0):0;
        if(!Reach||!B.Ready())continue;
        Best=FMath::Max(Best,Manned(B)*FMath::Clamp(1.35-double(Range(B.Cell,At))/(Reach+2*(B.Level-1)),0.,1.));
    }
    return Best*FMath::Clamp(BudgetOf(G,Service==ServHealth?BudgetHealth:Service==ServSchool?BudgetSchool:BudgetSafety)*.01,.5,1.2);
}
int ServiceOf(int Kind)
{
    switch(Kind)
    {
    case Wind:case Solar:case Diesel:return ServPower;case Well:case Desal:return ServWater;case Recycle:case Sewage:return ServWaste;case Stop:case GasStation:case EbikeDock:return ServRoads;case Mast:case CableStation:return ServNet;
    case Clinic:case Hospital:return ServHealth;case School:case College:return ServSchool;case Police:case FireHouse:case Patrol:return ServSafety;case Station:case Airport:case CargoPort:case CruisePier:case BoxYard:return ServPorts;default:return -1;
    }
}
int ServiceWorth(const FSim& G,int Kind,int Level)
{
    (void)G;static const TPair<int,int> Table[]={{Recycle,84},{Sewage,360},{Stop,40},{GasStation,60},{EbikeDock,15},{Mast,120},{CableStation,420},{Clinic,60},{Hospital,260},{School,40},{College,150},{Police,120},{FireHouse,60},{Patrol,60},{CargoPort,160},{BoxYard,40}};
    for(const auto& One:Table)if(One.Key==Kind)return One.Value*Level;return 0;
}
double ServiceMean(const FSim& G){double Sum0=0;for(int I=0;I<CountServices;++I)Sum0+=LevelOf(G,I);return Sum0/double(CountServices);}
int ServiceKind(const FSim& G,int Service)
{
    // The first of the list that may be built. Big ones first once the small ones are no longer enough.
    static const TArray<int> Lists[CountServices]={{Diesel,Solar,Wind},{Desal,Well},{Sewage,Recycle},{GasStation,Stop,Road},{CableStation,Mast},{HighRise,Apt,Social,Home},{Hospital,Clinic},{College,School},{Police,FireHouse,Lamp},{Airport,CargoPort,Station}};
    int Out=-1;for(int Kind:Lists[FMath::Clamp(Service,0,CountServices-1)])if(!G.Locked(Kind)){Out=Kind;if(Plans[Kind].Cost<=G.S.Wallet)return Kind;}
    return Out;
}
// Some people fall ill. Clean water, tidy streets and doctors decide how many, and for how long.
static void Health(FSim& G)
{
    const double Care=FMath::Clamp(Covered(G,ServHealth)*BudgetOf(G,BudgetHealth)*.01,0.,1.3);int Ill=0;
    for(auto& L:G.S.Lands)if(L.Owned)
    {
        const double Risk=.005+(L.Thirst>0?.014:0.)+FMath::Max(0,L.Waste-35)*.0004+(G.S.Weather==Heat?.004:0.);
        for(auto& R:L.People)
        {
            if(R.Sick>0){R.Sick=FMath::Max(0,R.Sick-(Care>.75?2:1));Ill+=R.Sick>0;if(!R.Sick)R.Mood=FMath::Min(100,R.Mood+4);continue;}
            if(G.Roll(10000)<int(Risk*10000*(R.Age>=60?2.2:R.Age<8?1.5:1.))){R.Sick=3+G.Roll(4);R.Mood=FMath::Max(5,R.Mood-8);++Ill;}
        }
    }
    // One box of medicine for four people in bed, paid in dollars unless the store has some.
    auto& Store=G.S.Lands[0].Stocks[Medicine];int Boxes=Ill/4;const int Own=FMath::Min(Boxes,Store);Store-=Own;Boxes-=Own;
    if(Boxes>0){SpendDollars(G,DollarGoods,FMath::Max(1,FMath::RoundToInt32(Boxes*WorldPrice(G,Medicine)/10.)));G.S.Trade.Came[Medicine]+=Boxes;}
}
// A seat at school for six days, a seat at the college for twelve. Grown-ups go there as well.
static void Learning(FSim& G)
{
    const double Purse=BudgetOf(G,BudgetSchool)*.01*(LawOn(G,LawLunch)?1.25:1.);
    for(auto& L:G.S.Lands)if(L.Owned)
    {
        double First=0,Second=0;for(const auto& B:L.Places){if(B.Kind==School)First+=16*B.Level*Manned(B)*Purse;if(B.Kind==College)Second+=22*B.Level*Manned(B)*Purse;}
        for(int Round=0;Round<2;++Round)for(auto& R:L.People)
        {
            const bool Young=R.Age<25;if(Young!=(Round==0)||R.Sick)continue;
            if(R.Learning==0&&R.Age>=6&&First>=1){--First;if(++R.Studied>=6){R.Learning=1;R.Studied=0;G.S.Services.Schooled++;}}
            else if(R.Learning==1&&R.Age>=17&&R.Age<46&&Second>=1){--Second;if(++R.Studied>=12){R.Learning=2;R.Studied=0;G.S.Services.Graduates++;}}
        }
    }
}
struct FServiceModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Services");}
    static void Survey(FSim& G,bool First)
    {
        auto& Q=G.S.Services;for(auto* List:{&Q.Level,&Q.Best,&Q.Supply,&Q.Demand,&Q.Quality})if(List->Num()!=CountServices)List->Init(List==&Q.Level||List==&Q.Best?1:0,CountServices);
        for(int I=0;I<CountServices;++I)
        {
            const auto A=Measure(G,I);Q.Supply[I]=A.Supply;Q.Demand[I]=A.Demand;Q.Quality[I]=A.Quality;Q.Level[I]=LevelFor(I,A);
            if(Q.Level[I]<=Q.Best[I])continue;
            Q.Best[I]=Q.Level[I];if(First)continue;
            G.Award(12,2);G.Emit(EHappen::LevelRaised,I,Q.Level[I]);G.Log(FString::Printf(TEXT("%s %d 级"),ServiceNames[I],Q.Level[I]),true);
        }
    }
    void Begin(FSim& G)override{const bool First=!G.S.Services.Started;if(First)G.S.Services.Started=FMath::Max(1,G.S.Day);if(First||G.S.Services.Level.Num()!=CountServices)Survey(G,First);} // no second look after loading, it could hand out a reward
    void Hour(FSim& G,int)override{Survey(G,false);}
    void Evening(FSim& G)override{Learning(G);Health(G);}
    double Bonus(const FSim& G,EBonus Kind,int,int)const override{return Kind==EBonus::Demand?(LevelOf(G,ServPorts)-1)*.04+(LevelOf(G,ServRoads)>=4?.05:0.):0.;}
};
FModule& ServiceModule(){static FServiceModule Module;return Module;}
}
