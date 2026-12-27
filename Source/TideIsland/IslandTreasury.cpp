#include "IslandTreasury.h"
#include "IslandWorld.h"
#include "IslandEconomics.h"
#include "HarborTreasury.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandStaff.h"
#include "IslandTrade.h"

namespace Tide
{
const TCHAR* TaxNames[CountTaxes]={TEXT("所得税"),TEXT("企业税"),TEXT("关税"),TEXT("旅客税"),TEXT("房产税")};
const TCHAR* BudgetNames[CountBudgets]={TEXT("教育"),TEXT("医疗"),TEXT("治安"),TEXT("基建"),TEXT("福利"),TEXT("推广")};
const TCHAR* DollarNames[CountDollars]={TEXT("旅游"),TEXT("出口"),TEXT("过境"),TEXT("侨汇"),TEXT("援助"),TEXT("燃油"),TEXT("粮食"),TEXT("商品"),TEXT("建材"),TEXT("零件"),TEXT("外国专家"),TEXT("外债"),TEXT("资金外流"),TEXT("兑换"),TEXT("外来投资"),TEXT("利润汇出")};
const int TaxMost[CountTaxes]={40,40,50,100,20};
static const int FirstTaxes[CountTaxes]={10,15,10,20,8},FirstBudgets[CountBudgets]={100,100,100,100,50,50};

double AbroadShare(int K)
{
    switch(K)
    {
    case Road:case Garden:case Field:case Grove:case Fence:case Mangrove:case Park:case Court:case Pier:case Toilet:case Lamp:case FlagPole:case PhotoSign:case SeaWall:case Landfill:return 0.;
    case Wind:case Solar:case Diesel:case Desal:case Sewage:case CableStation:case Mast:case Airport:case ControlTower:case CargoPort:case CruisePier:case Hospital:case LaunchPad:case DataCentre:case Casino:return .6;
    default:break;
    }
    return IsHome(K)?.2:Plans[K].Group==2?.15:Plans[K].Group==3&&!Sells(K)?.5:.3;
}
FCost CostOf(const FSim& G,int Kind,int Tens)
{
    const double Share=AbroadShare(Kind);FCost Out;const int Plain=FMath::RoundToInt32(Tens*Share/8.);Out.Dollars=FMath::RoundToInt32(Plain*CargoFactor(G));
    Out.Yuan=FMath::RoundToInt32((Tens-Plain*8)*G.S.Treasury.Prices*.001);return Out;
}
double CourseOf(const FSim& G){return G.S.Treasury.Course*.01;}
int Foreign(const FSim& G,int Tens){return FMath::RoundToInt32(Tens/CourseOf(G));}
int AtHome(const FSim& G,int Dollars){return FMath::RoundToInt32(Dollars*CourseOf(G));}
void MoveDollars(FSim& G,int Why,int Dollars)
{
    if(!Dollars)return;
    auto& Q=G.S.Treasury;if(Q.Flow.Num()!=CountDollars)Q.Flow.SetNumZeroed(CountDollars);
    Q.Reserves=FMath::Clamp(Q.Reserves+Dollars,-99999999,99999999);Q.Flow[Why]+=Dollars;
    if(Why!=DollarSwap)(Dollars>0?G.S.Today.DollarsIn:G.S.Today.DollarsOut)+=FMath::Abs(Dollars);
}
int Across(FSim& G,int Ledger,int Tens)
{
    auto& Q=G.S.Treasury;double Share=0;int Why=DollarGoods;const double Kept=1.-Q.Surrender*.01;
    switch(Ledger)
    {
    case Guests:Share=Kept;Why=DollarGuests;break;
    case Export:Share=Kept;Why=DollarExport;break;
    case Royalty:case Online:case Transit:Share=Kept;Why=DollarTransit;break;
    case Aid:Share=1.;Why=DollarAid;break;
    case Costs:Share=.7;break;
    case Upkeep:Share=.3;Why=DollarKeep;break;
    default:return 0;
    }
    const int Out=FMath::RoundToInt32(Tens*Share);if(!Out)return 0;
    Q.Dust+=FMath::RoundToInt32(Out/CourseOf(G)*1000.);
    if(const int Whole=Q.Dust/1000;Whole){Q.Dust-=Whole*1000;MoveDollars(G,Why,Whole);}
    return Out;
}
void EarnDollars(FSim& G,int Ledger,int Why,int Dollars)
{
    if(Dollars<=0)return;
    const int Ours=FMath::RoundToInt32(Dollars*G.S.Treasury.Surrender*.01);
    G.S.Today.Made+=AtHome(G,Dollars);MoveDollars(G,Why,Dollars-Ours);if(Ours)G.Book(Ledger,AtHome(G,Ours));
}
bool SpendDollars(FSim& G,int Why,int Dollars)
{
    if(Dollars<=0)return true;
    if(G.S.Treasury.Reserves<Dollars)return G.Fail(TEXT("外汇不足"));
    MoveDollars(G,Why,-Dollars);return true;
}
int TaxOf(const FSim& G,int Tax){if(Tax==TaxCustoms&&LawOn(G,LawFreePort))return 0;const auto& T=G.S.Treasury.Taxes;return T.IsValidIndex(Tax)?T[Tax]:FirstTaxes[FMath::Clamp(Tax,0,CountTaxes-1)];}
int BudgetOf(const FSim& G,int Budget){const auto& B=G.S.Treasury.Budgets;return B.IsValidIndex(Budget)?B[Budget]:100;}
bool SetTax(FSim& G,int Tax,int Value)
{
    auto& T=G.S.Treasury.Taxes;if(!T.IsValidIndex(Tax))return false;
    Value=FMath::Clamp(Value,0,TaxMost[Tax]);if(Value==T[Tax])return true;
    if(Tax==TaxCustoms)
    {
        const int Before=G.S.Treasury.Prices;
        G.S.Treasury.Prices=FMath::Clamp(Before+(Value-T[Tax])*2,500,20000);
        if(G.S.Treasury.Prices!=Before)Blame(G,PushAbroad,double(G.S.Treasury.Prices-Before)/FMath::Max(1,Before)); // what comes over the quay costs more at once
    }
    T[Tax]=Value;if(Tax==TaxHouse)for(auto& L:G.S.Lands)L.LandTax=Value;
    G.Emit(EHappen::TaxSet,Tax,Value);++G.Revision;return true;
}
bool SetBudget(FSim& G,int Budget,int Percent)
{
    auto& B=G.S.Treasury.Budgets;if(!B.IsValidIndex(Budget))return false;
    B[Budget]=FMath::Clamp(Percent,50,150);++G.Revision;return true;
}
// How many tens of dollars move the course by a factor e. Buying and selling walk the same curve, so nobody gains by doing both.
static double DealSize(const FSim& G){return FMath::Max(2000.,G.S.Population()*60.);}
static void MoveCourse(FSim& G,int Dollars){auto& Q=G.S.Treasury;Q.Fair=FMath::Clamp(FMath::RoundToInt32(Q.Fair*FMath::Exp(Dollars/DealSize(G))),300,6000);if(!Q.Pegged)Q.Course=Q.Fair;}
int SellDollarsYield(const FSim& G,int Dollars)
{
    const auto& Q=G.S.Treasury;const double Size=DealSize(G),Market=Q.Fair*.01*Size*(1.-FMath::Exp(-FMath::Max(0,Dollars)/Size));
    return FMath::RoundToInt32(Q.Pegged?FMath::Min(Dollars*CourseOf(G),Market*1.03):Market); // at a peg the official course holds as long as the market nearly agrees
}
// Selling dollars fills the treasury, drains excess domestic liquidity, and defends or strengthens our own money.
bool SwapDollars(FSim& G,int Dollars)
{
    auto& Q=G.S.Treasury;if(Dollars<=0||Q.Reserves<Dollars)return G.Fail(TEXT("外汇不足"));
    const int YuanIn=SellDollarsYield(G,Dollars);
    MoveDollars(G,DollarSwap,-Dollars);G.Book(Swapped,YuanIn);
    const int Drawn=YuanIn*2/5,FromLoose=FMath::Min(Q.Loose,Drawn);Q.Loose-=FromLoose;Q.Sterilized=FMath::Min(25000,Q.Sterilized+(Drawn-FromLoose));
    MoveCourse(G,-Dollars);++G.Revision;return true;
}
static int MarketDepthDollars(const FSim& G)
{
    int Depth=180+G.S.Population()*4+(G.S.History.Num()?G.S.History[0].DollarsIn*3/4:120)+(HasCentralBank(G)?250:0);
    for(const auto& L:G.S.Lands)if(L.Owned)Depth+=L.Total(BankHouse)*120;
    return FMath::Max(100,Depth);
}
int BuyDollarsLimit(const FSim& G){return FMath::Max(0,MarketDepthDollars(G)-G.S.Treasury.BoughtToday);}
int BuyDollarsCost(const FSim& G,int Dollars)
{
    const auto& Q=G.S.Treasury;const int Depth=MarketDepthDollars(G);
    const double Spread=(HasCentralBank(G)?1.03:1.06)+.08*FMath::Clamp(double(Q.BoughtToday+FMath::Max(0,Dollars))/Depth,0.,1.5);
    const double Size=DealSize(G),Market=Q.Fair*.01*Size*(FMath::Exp(FMath::Max(0,Dollars)/Size)-1.);
    return FMath::Max(1,FMath::CeilToInt32(FMath::Max(Dollars*CourseOf(G),Market)*Spread));
}
// Buying dollars replenishes reserves, injects domestic currency into the market, and weakens the exchange rate.
bool BuyDollars(FSim& G,int Dollars)
{
    auto& Q=G.S.Treasury;if(Dollars<=0)return false;
    if(Dollars>BuyDollarsLimit(G))return G.Fail(TEXT("今日汇市额度不足"));
    const int Cost=BuyDollarsCost(G,Dollars);if(!G.CanPay(Cost))return false;
    G.Book(Swapped,-Cost);MoveDollars(G,DollarSwap,Dollars);Q.BoughtToday+=Dollars;
    const int Unwind=FMath::Min(Q.Sterilized,Cost*2/5);Q.Sterilized-=Unwind;Q.Loose+=FMath::Max(0,Cost/2-Unwind/2);
    MoveCourse(G,Dollars);
    G.Report(FString::Printf(TEXT("购汇 +$%s  −%s"),*Cash(Dollars*10),*Yuan(Cost)));
    ++G.Revision;return true;
}
bool SetSurrender(FSim& G,int Percent){G.S.Treasury.Surrender=FMath::Clamp(Percent,0,100);++G.Revision;return true;}
bool PrintMoney(FSim& G,int Tens)
{
    auto& Q=G.S.Treasury;if(Tens<=0)return false;
    G.Book(Swapped,Tens);Q.Printed+=Tens;Q.Loose+=Tens;
    G.Emit(EHappen::MoneyPrinted,-1,Tens);++G.Revision;return true;
}
bool SetPeg(FSim& G,bool On)
{
    auto& Q=G.S.Treasury;if(Q.Pegged==On)return true;
    if(On&&Q.Reserves<300)return G.Fail(TEXT("外汇不足 3,000"));
    Q.Pegged=On;if(!On)Q.Course=Q.Fair;++G.Revision;return true;
}
bool SetWage(FSim& G,int Tens)
{
    for(auto& L:G.S.Lands){const int Was=L.Salary;L.Salary=FMath::Clamp(Tens,8,60);if(L.Owned&&L.Salary!=Was)for(auto& R:L.People)if(R.Work)if(const auto* B=L.ById(R.Work);B&&B->Owner!=R.Id)R.Wage=PayOf(L,R);}
    ++G.Revision;return true;
}
bool SetInterest(FSim& G,int Rate){G.S.Treasury.Rate=FMath::Clamp(Rate,0,20);++G.Revision;return true;}
int DepartmentOf(int Kind)
{
    switch(Kind)
    {
    case School:case College:case NationalMuseum:return BudgetSchool;
    case Clinic:case Hospital:return BudgetHealth;
    case Police:case FireHouse:case Patrol:case Lamp:return BudgetSafety;
    case Road:case Stop:case Well:case Recycle:case Wind:case Solar:case Diesel:case Desal:case Sewage:case Mast:case CableStation:case Beacon:case Station:case CargoPort:case Airport:case ControlTower:return BudgetWorks;
    default:return -1;
    }
}
double BudgetFactor(const FSim& G,int Kind){const int D=DepartmentOf(Kind);return D<0?1.:BudgetOf(G,D)*.01*(D==BudgetSchool&&LawOn(G,LawBilingual)?1.2:1.);}
// What everybody else gets. Told in the money of the first day, the caller puts today's prices on top.
double WageAsked(const FSim& G){return G.S.Economy.Wage*.1*1000./FMath::Max(200,G.S.Treasury.Prices);}
double Inflation(const FSim& G,int Days){const auto& Log=G.S.Treasury.PriceLog;if(Log.Num()<2)return 0.;return double(Log[0])/FMath::Max(1,Log[FMath::Min(Days,Log.Num()-1)])-1.;}
double Overheat(const FSim& G)
{
    double Pay=0;int Heads=0;for(const auto& L:G.S.Lands){Heads+=L.People.Num();for(const auto& R:L.People)Pay+=R.Work?R.Wage:0;}
    const double Made=G.S.Today.Made;return Heads<40?0.:FMath::Clamp((Made+Pay)/Heads/42./(G.S.Treasury.Prices*.001)-1.,-.3,1.5);
}
double RealWage(const FSim& G,const FTILand& L){(void)L;return G.S.Economy.Wage/180.*1000./FMath::Max(200,G.S.Treasury.Prices)*(1.-(TaxOf(G,TaxIncome)-10)*.01);}
static bool Poor(const FTIPerson& R){return R.Balance<60||R.Age>=67;}
double CustomsKept(const FSim& G,int Tariff)
{
    const double Guard=.5+.5*Covered(G,ServSafety);
    return Tariff<=25?1.:FMath::Clamp(1.-.45*FMath::Square((Tariff-25)/25.)*(1.35-.55*Guard),.45,1.);
}
FLevies LeviesTonight(const FSim& G)
{
    FLevies E;const auto& S=G.S;int Needy=0,Plants=0,Power=0,Demand=0;
    for(const auto& L:S.Lands)if(L.Owned){Plants+=L.Total(Diesel);Power+=L.Power+(S.Treasury.Dry?L.Total(Diesel)*160:0);Demand+=L.Demand;}
    E.Fuel=Plants?FMath::CeilToInt32(Plants*8*FMath::Clamp(double(Demand)/FMath::Max(1,Power),.25,1.)):0; // barrels
    for(const auto& L:S.Lands)if(L.Owned)for(const auto& R:L.People)Needy+=Poor(R);
    const int Tariff=TaxOf(G,TaxCustoms);
    E.Customs=FMath::RoundToInt32(S.Treasury.Consumed*Tariff*CustomsKept(G,Tariff)/100.);
    E.Public=FMath::RoundToInt32((Needy*2.*BudgetOf(G,BudgetWelfare)*.01+(BudgetOf(G,BudgetTourism)-50)*.4)*S.Treasury.Prices*.001);
    for(int I=0;I<CountLaws;++I)if(LawOn(G,I))E.Laws+=LawCost(G,I);
    return E;
}
// The diesel plants burn eight barrels a day each when they are fully used. What is not in the store has to be bought, with dollars.
static void Burn(FSim& G,int Need)
{
    auto& S=G.S;auto& Q=S.Treasury;if(!Need){Q.Dry=false;return;}
    for(auto& L:S.Lands)if(L.Owned){const int Own=FMath::Min(Need,L.Stocks[Fuel]);L.Stocks[Fuel]-=Own;Need-=Own;}
    const bool Was=Q.Dry;Q.Dry=Need>0&&!SpendDollars(G,DollarFuel,FMath::Max(1,FMath::RoundToInt32(Need*WorldPrice(G,Fuel)/10.)));
    if(Need>0&&!Q.Dry)S.Trade.Came[Fuel]+=Need;
    if(Q.Dry!=Was){for(auto& L:S.Lands)if(L.Owned)G.Utilities(L);G.Log(Q.Dry?TEXT("外汇耗尽无法购油，电厂停机"):TEXT("燃油到港，电厂恢复供电"),true);G.Emit(Q.Dry?EHappen::BlackOut:EHappen::LightsBack);}
}
void CloseTreasuryEvening(FSim& G)
{
    auto& S=G.S;auto& Q=S.Treasury;
    const bool Credible=HasCentralBank(G);
    // Sovereign reserves held in US Treasury bills earn overnight interest when a staffed central bank manages them.
    Q.ReserveYield=Credible&&Q.Reserves>=400?FMath::Clamp(Q.Reserves/750,1,80):0;
    if(Q.ReserveYield>0)MoveDollars(G,DollarAid,Q.ReserveYield);
    // Excessive mandatory FX surrender (especially under an overvalued peg) induces private exporters to retain earnings offshore.
    Q.Leaked=0;
    if(Q.Surrender>=75&&S.Today.DollarsIn>0&&StateShare(G)<.92)
    {
        const double Over=FMath::Clamp(double(Q.Fair)/FMath::Max(100,Q.Course)-1.,0.,.5);
        const double Dodge=((Q.Surrender-70)*.0025+Over*.18)*(1.-StateShare(G))*(Credible?.75:1.);
        Q.Leaked=FMath::Clamp(FMath::RoundToInt32(S.Today.DollarsIn*Dodge),0,FMath::Max(0,Q.Reserves/8));
        if(Q.Leaked>0)MoveDollars(G,DollarFlight,-Q.Leaked);
    }
    // New money looks for goods: unsterilised printing and heavy FX surrender expand domestic liquidity, while bond/FX sterilisation drains it.
    int Pay=0;for(const auto& L:S.Lands)for(const auto& R:L.People)Pay+=R.Work?R.Wage:0;
    const double Size=FMath::Max(120.,double(S.Today.Made+Pay));
    const int Taken=Q.Loose>0?Q.Loose/7+1:0;Q.Loose-=Taken;
    const int Drain=Q.Sterilized>0?Q.Sterilized/9+1:0;Q.Sterilized-=Drain;
    const double FxMoney=FMath::Max(0,S.Today.DollarsIn)*CourseOf(G)*(Q.Surrender-55)*.0014;
    // The fair course follows prices at home, the full balance of payments, real interest differentials and reserve adequacy.
    const int Net=S.Today.DollarsIn-S.Today.DollarsOut,Gross=FMath::Max(1,S.Today.DollarsIn+S.Today.DollarsOut);
    const double WorldRate=TurnNow(G)&&S.World.Turn==TurnFedHike?8.:4.,RealDiff=(RealRate(G)-WorldRate)*.004;
    const double Scarcity=Q.Pegged&&Q.Reserves<180?(180-FMath::Max(0,Q.Reserves))/180.*.06:0.;
    const double SurrenderNudge=(Q.Surrender-60)*.0008;
    const double Anchor=800.*Q.Prices*.001*(1.-.18*FMath::Clamp(double(Net)/Gross,-1.,1.))*FMath::Clamp(1.-RealDiff+Scarcity-SurrenderNudge,.55,1.75)*DollarFactor(G);
    Q.Fair=FMath::Clamp(FMath::RoundToInt32(Q.Fair+(Anchor-Q.Fair)*.06),300,6000);
    if(!Q.Pegged)Q.Course=Q.Fair;
    else
    {
        const double Gap=double(Q.Fair)/Q.Course-1.,CarryOut=FMath::Max(0.,-RealDiff-.03)*(100-Q.Surrender)*.0025;
        if(Gap>.03||CarryOut>.005)
        {
            const int Flight=FMath::RoundToInt32((FMath::Max(0.,Gap)*.6+CarryOut)*Size/CourseOf(G)*(Credible?.75:1.));
            if(Flight>0)MoveDollars(G,DollarFlight,-Flight);
        }
        if(Q.Reserves<=0)
        {
            Q.Pegged=false;Q.Fair=Q.Course=FMath::Min(6000,FMath::Max(Q.Course,Q.Fair)*13/10);
            G.Emit(EHappen::Devalued,-1,Q.Course);G.Log(FString::Printf(TEXT("外汇耗尽，汇率下调至 %.1f"),Q.Course*.01),true);
        }
    }
    const double Up=PriceDrift(G,(Taken-Drain*.65+FxMoney)/(28.*Size));
    {const double Next=Q.Prices*(1.+Up)+Q.PriceDust*.000001;const int Whole=FMath::FloorToInt32(Next);Q.PriceDust=FMath::Clamp(FMath::RoundToInt32((Next-Whole)*1000000.),0,999999);Q.Prices=FMath::Clamp(Whole,500,20000);}
    Q.Crisis=Q.Reserves<=0?Q.Crisis+1:0;
    for(auto [List,Value]:{TPair<TArray<int32>*,int>(&Q.CourseLog,Q.Course),TPair<TArray<int32>*,int>(&Q.ReserveLog,Q.Reserves),TPair<TArray<int32>*,int>(&Q.PriceLog,Q.Prices)}){List->Insert(Value,0);if(List->Num()>56)List->SetNum(56);}
    Q.Last=Q.Flow;Q.Flow.Init(0,CountDollars);Q.BoughtToday=0;if(S.Day%SeasonDays==0)Q.Printed=0;
}
struct FTreasuryModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Treasury");}
    void Begin(FSim& G)override
    {
        auto& Q=G.S.Treasury;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);
        for(int I=Q.Taxes.Num();I<CountTaxes;++I)Q.Taxes.Add(FirstTaxes[I]);
        for(int I=Q.Budgets.Num();I<CountBudgets;++I)Q.Budgets.Add(FirstBudgets[I]);
        for(auto* List:{&Q.Flow,&Q.Last})List->SetNumZeroed(CountDollars);
        for(auto& L:G.S.Lands)L.LandTax=Q.Taxes[TaxHouse];
    }
    double Bonus(const FSim& G,EBonus Kind,int A,int)const override
    {
        const auto& Q=G.S.Treasury;
        if(Kind==EBonus::GuestMoney)return FMath::Clamp(Q.Course/800.-1.,-.5,1.5); // a cheap currency is a cheap holiday
        if(Kind==EBonus::Demand)return (BudgetOf(G,BudgetTourism)-50)*.0025-FMath::Max(0,TaxOf(G,TaxVisitor)-20)*.0022;
        // Private FX retention (low Surrender) cushions importers against FX friction; high Surrender adds conversion friction.
        if(Kind==EBonus::SupplyCost)return Q.Course/800.-1.+TaxOf(G,TaxCustoms)*.0045-.04+(Q.Surrender-50)*.0006;
        (void)A;return 0.;
    }
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Treasury;const auto E=LeviesTonight(G);
        for(auto& L:S.Lands)if(L.Owned)for(auto& R:L.People)if(Poor(R))R.Balance+=FMath::RoundToInt32(2.*BudgetOf(G,BudgetWelfare)*.01);
        if(E.Customs)G.Change(Taxes,E.Customs);
        Q.Consumed=0;
        // Whoever works abroad sends something home; when mandatory surrender is relaxed, families keep more purchasing power.
        if(const int Home=FMath::RoundToInt32(S.Nation.Overseas*.45);Home>0)
        {
            const int Official=FMath::Max(1,FMath::RoundToInt32(Home*(.35+.65*Q.Surrender*.01)));
            MoveDollars(G,DollarHome,Official);int Share=AtHome(G,Home);
            for(auto& L:S.Lands)for(auto& R:L.People)if(Share>0&&R.Adult()){const int Part=FMath::Min(Share,4);R.Balance+=Part;Share-=Part;}
        }
        Burn(G,E.Fuel);
        if(E.Public)G.Change(PublicSpend,-E.Public);
        if(Q.SwapDebt>0)
        {
            const int Slice=FMath::Min(Q.SwapDebt,45);
            if(SpendDollars(G,DollarDebt,Slice))Q.SwapDebt-=Slice;
            else S.Abroad.Trust=FMath::Max(0,S.Abroad.Trust-2);
        }
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::TreasuryCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::TreasuryPages(UI,Page);}
    bool Valid(const FTISession& S)const override
    {
        const auto& Q=S.Treasury;if(Q.Course<100||Q.Course>10000||Q.Prices<100||Q.Rate<0||Q.Rate>20||Q.Surrender<0||Q.Surrender>100||Q.Fair<100||Q.CourseLog.Num()>56)return false;
        if(Q.BoughtToday<0||Q.Sterilized<0||Q.ReserveYield<0||Q.Leaked<0||Q.SwapDebt<0)return false;
        for(int I=0;I<Q.Taxes.Num();++I)if(I>=CountTaxes||Q.Taxes[I]<0||Q.Taxes[I]>TaxMost[I])return false;
        for(int V:Q.Budgets)if(V<50||V>150)return false;
        return true;
    }
};
FModule& TreasuryModule(){static FTreasuryModule Module;return Module;}
}
