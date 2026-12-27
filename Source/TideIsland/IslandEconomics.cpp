#include "IslandEconomics.h"
#include "IslandHomes.h"
#include "IslandServices.h"
#include "HarborEconomy.h"
#include "IslandAbroad.h"
#include "IslandModules.h"
#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandStaff.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"
#include "IslandWorld.h"

// The part of the economy that nobody commands. People and companies open, hire, raise prices, borrow and fail on their own account.
namespace Tide
{
const TCHAR* PushNames[CountPushes]={TEXT("工资"),TEXT("房租"),TEXT("进口"),TEXT("印钞"),TEXT("需求"),TEXT("利率")};
FTIFirm* FirmAt(FTISession& S,int Place){return S.Economy.Firms.FindByPredicate([Place](const auto& F){return F.Place==Place;});}
const FTIFirm* FirmAt(const FTISession& S,int Place){return S.Economy.Firms.FindByPredicate([Place](const auto& F){return F.Place==Place;});}
bool Leasable(int K)
{
    if(K<0||K>=CountKinds||IsRoad(K))return false;
    switch(K){case Hall:case Capitol:case CentralBank:case Embassy:case Assembly:case Social:case Lamp:case Fence:case Garden:case Grove:case Field:case SeaWall:case Mangrove:case Landfill:case FlagPole:case Statue:return false;default:return true;}
}
double FirmProfit(const FTIFirm& F,int Days){double Sum=0;const int N=FMath::Min(Days,F.Past.Num());for(int I=0;I<N;++I)Sum+=F.Past[I];return N?Sum/N:0.;}
double Jobless(const FSim& G)
{
    int Hands=0,Idle=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& R:L.People)if(R.Adult()&&!R.Sick){++Hands;Idle+=!R.Work;}
    return Hands?double(Idle)/Hands:0.;
}
bool HasCentralBank(const FSim& G)
{
    for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)if(B.Kind==CentralBank&&B.Ready()&&B.Jobs>0)return true;
    return false;
}
double RealRate(const FSim& G)
{
    return G.S.Treasury.Rate-FMath::Clamp(Inflation(G,28)*100.,-8.,25.);
}
double FarmGate(const FSim& G,int Item)
{
    return Exports(Item)?WorldPrice(G,Item)*.1*CourseOf(G)*.82:Goods[FMath::Clamp(Item,0,CountItems-1)].Price*.85*G.S.Treasury.Prices*.001;
}
int BestCropFor(const FSim& G,const FTILand& L,int Kind,int Day,int Air)
{
    int Best=Grain;double Top=-1.e9;
    for(int C=0;C<6;++C)
    {
        int Need=0;for(const auto& U:UsersOf(G,L,C))if(U.Here&&(U.Who==EUser::Recipe||U.Who==EUser::Counter))Need+=U.Qty*2;
        const double ShortBonus=L.Stocks.IsValidIndex(C)&&L.Stocks[C]<Need?1.18:1.;
        const double Value=FarmYield(G,L,Kind,C,Day,Air)*FarmGate(G,C)*ShortBonus-Goods[GrainSeed+C].Price*2.*G.S.Treasury.Prices*.001;
        if(Value>Top){Top=Value;Best=C;}
    }
    return Best;
}
int StepCap(const FSim& G){return G.S.Economy.Cap==0?4:G.S.Economy.Cap==1?2:0;}
static int StaffedBanks(const FSim& G)
{
    int Sum=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)if(B.Kind==BankHouse&&B.Ready()&&B.Jobs>0)Sum+=B.Level;
    return Sum;
}
double LoanRate(const FSim& G)
{
    const double Spread=FMath::Max(1.0,2.5-.5*FMath::Min(3,StaffedBanks(G)));
    return (G.S.Treasury.Rate+Spread)/1400.;
}
int Deposits(const FSim& G)
{
    int Sum=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& R:L.People)Sum+=R.Balance;
    for(const auto& F:G.S.Economy.Firms)Sum+=FMath::Max(0,F.Cash);
    return Sum;
}
int Lent(const FSim& G){int Sum=0;for(const auto& F:G.S.Economy.Firms)Sum+=F.Loan;return Sum;}
int LendRoom(const FSim& G)
{
    const auto& Q=G.S.Economy;if(Q.Trust<40||Q.Shut>=G.S.Day)return 0;
    return FMath::Max(0,Deposits(G)*(100-Q.Hold)/100-Lent(G));
}
int GroundTax(const FSim& G,const FTILand& L,const FTIPlace& B)
{
    if(B.Owner==Vacant)return 0;
    const int Beds=IsHome(B.Kind)?FMath::Max(2,B.Capacity()):0;
    return FMath::RoundToInt32(L.Value(B.Cell)*TaxOf(G,TaxHouse)*(Beds?Beds*.0008:.0034*B.Level)*G.S.Treasury.Prices*.001);
}
double HomesTaken(const FTILand& L)
{
    int Beds=0,Free=0;for(const auto& B:L.Places)if(IsHome(B.Kind)&&B.Kind!=Social&&B.Ready()){Beds+=B.Capacity();Free+=OwnHome(L,B)?0:FMath::Max(0,B.Capacity()-L.Occupants(B.Id)-L.FamilyReservations(B.Id));} // a bed kept for a child is no empty bed
    return Beds?1.-double(Free)/Beds:1.;
}
static bool Business_(int K){return Plans[K].Jobs>0&&DepartmentOf(K)<0;}  // sells its work, half of it to foreigners
static int CostNow(const FSim& G,int Kind){const auto C=CostOf(G,Kind,Plans[Kind].Cost);return C.Yuan+AtHome(G,C.Dollars);}
static double KeepOf(const FSim& G,int Kind,int Level=1){return Plans[Kind].Upkeep*Level*G.S.Treasury.Prices*.001;}
static double Import(const FSim& G){return FMath::Clamp(1.+G.Bonus(EBonus::SupplyCost),.6,4.);}
FTakings TakingsOf(const FSim& G,const FTILand& L,int K,int Level,double Wages,bool Planned)
{
    // A tariff covers wages, upkeep and in two months the house itself, as long as people need what is on offer
    FTakings T;const auto& Q=G.S.Services;const double Keep=KeepOf(G,K,Level),Full=(Wages+Keep)*1.08+CostNow(G,K)*Level/60.;const int Serve=ServiceOf(K);
    if(K==Warehouse){T.State=Full;return T;}
    if(K==Offices)
    {
        const double Net=Planned?FMath::Max(.5,Covered(G,ServNet)):FMath::Max(.18,Covered(G,ServNet));
        T.Abroad=(Wages*1.32+Keep+18.*Level*G.S.Treasury.Prices*.001)*(.35+.85*Net)*DigitalFactor(G);
        T.Folk=Wages*.22;return T;
    }
    if(K==DataCentre)
    {
        const bool Powered=Planned||L.Power>=L.Demand,Online=Planned||(!G.S.Transit.CableCut&&Covered(G,ServNet)>.22);
        if(Powered&&Online)T.Abroad=(Full*1.12+28.*Level*G.S.Treasury.Prices*.001)*(.55+.55*FMath::Max(Planned?.6:0.,Covered(G,ServNet)))*DigitalFactor(G);
        return T;
    }
    if(K==Shipyard)
    {
        if(Planned||L.Power>=L.Demand)T.Abroad=Full*1.14*CargoFactor(G);
        return T;
    }
    if(K==BankHouse)
    {
        T.Folk=(Wages*1.12+Keep)*FMath::Clamp(.45+Lent(G)/1400.,.45,1.35);
        return T;
    }
    if(Serve>=0&&Serve!=ServHomes)
    {
        const bool Now=Serve==ServPower||Serve==ServWater;const double Need=Now?(Serve==ServPower?L.Demand:L.Used):Q.Demand.IsValidIndex(Serve)?Q.Demand[Serve]:0,Have=Now?(Serve==ServPower?L.Power:L.Capacity):Q.Supply.IsValidIndex(Serve)?Q.Supply[Serve]:0;
        const double Use=Need<=0?0.:FMath::Clamp((Planned?2.1:2.3)-Have/Need,0.,1.5); // dear while it is short, cheap when there is too much of it
        (Serve==ServPorts?T.Abroad:T.Folk)=Full*Use;return T;
    }
    if(K==ControlTower||K==LaunchPad){T.Abroad=Full;return T;}
    if(Business_(K)){T.Folk=T.Abroad=(Wages*1.45+Keep)*.5;return T;}
    // A gate with a ticket: guests come more readily than neighbours
    const double Folk=L.People.Num()*.05,Away=L.Visitors*.25,All=(Folk+Away)*1.2*G.S.Treasury.Prices*.001/(L.Built(K)+(Planned?1:0)<2?1.:double(L.Built(K)+(Planned?1:0))),Got=FMath::Min(All,Full*1.2);
    if(Folk+Away>0){T.Folk=Got*Folk/(Folk+Away);T.Abroad=Got-T.Folk;}
    return T;
}
FProspect Prospect(const FSim& G,const FTILand& L,int K,FIntPoint Cell)
{
    FProspect R;const auto& S=G.S;const double Level=S.Treasury.Prices*.001;R.Cost=FMath::Max(1,CostNow(G,K));
    const double Pay=Plans[K].Jobs*S.Economy.Wage*.1;
    if(IsHome(K))
    {
        FTIPlace B;B.Kind=K;B.Cell=Cell;FTIPerson Who;Who.Age=30;int Coming=0;for(const auto& O:L.Places)if(IsHome(O.Kind)&&O.Hours>0&&!O.Upgrade){auto Copy=O;Copy.Hours=0;Coming+=Copy.Capacity();}
        const double Taken=HomesTaken(L),Free=(1.-Taken)*L.People.Num()+Coming;
        R.Profit=B.Capacity()*(.82*RentFor(L,B)*FMath::Clamp(1.05-Free/FMath::Max(8.,L.People.Num()*.35),.15,.95))-KeepOf(G,K)-GroundTax(G,L,B);
        return R;
    }
    if(Sells(K))
    {
        // Whoever stands behind a counter of the same kind tells how it goes. Without one, count who is left hungry.
        double Sum=0;int N=0,Same=0;const int Need=Products[FMath::Max(0,ShopKindProducts(K,0))].Need;
        for(const auto& B:L.Places)if(Sells(B.Kind)&&B.Owner!=Vacant){Same+=Products[FMath::Max(0,ShopKindProducts(B.Kind,0))].Need==Need;}
        for(const auto& Shop:S.Market.Shops)if(Shop.Island==L.Id)if(const auto* B=L.ById(Shop.Place);B&&B->Kind==K&&B->Owner!=Vacant&&Shop.Past.Num())
        {
            double One=0,Lost=0;const int Days=FMath::Min(4,Shop.Past.Num());for(int I=0;I<Days;++I){One+=Shop.Past[I].Net()*.1;Lost+=Shop.Past[I].Lost.IsValidIndex(LossQueue)?Shop.Past[I].Lost[LossQueue]:0;}
            Sum+=(One+Lost*1.2)/Days;++N;
        }
        double Price=0,Buy=0;int P=0;for(int I=0;I<3;++I)if(const int Id=ShopKindProducts(K,I);Id>=0){Price+=Products[Id].Price;Buy+=Products[Id].BuyIn;++P;}
        Price*=Level/FMath::Max(1,P);Buy*=Import(G)/FMath::Max(1,P);
        static const double Here[CountNeeds]={1.1,.55,.18,.06,.07,0,0},Abroad[CountNeeds]={.9,.8,.6,.3,.45,.3,0};
        const auto* Last=S.Market.Last.IsValidIndex(L.Id)?&S.Market.Last[L.Id]:nullptr;
        double Crowd=(L.People.Num()*Here[Need]+L.Visitors*Abroad[Need])/(1.+Same)*(Price>150&&!Lodging(K)?.35:1.)+(Last&&Last->Unmet.IsValidIndex(Need)?Last->Unmet[Need]*.6:0);
        if(Lodging(K))Crowd=FMath::Min(double(K==Hotel?20:K==Overwater?4:6),Last?Last->NoRoom+L.Visitors*.08/(1+Same):0.);
        else Crowd=FMath::Min(Crowd,Plans[K].Jobs*34.);
        const double Guess=Crowd*(Price-Buy)*.1-Pay-KeepOf(G,K);
        R.Profit=N?FMath::Min(Sum/N*.85,Guess*1.6+20.)*(1.-.12*FMath::Min(4,Same-N)):Guess*.8;
    }
    else if(Makes(K))
    {
        FTIPlace B;B.Id=-1;B.Kind=K;B.Cell=Cell;B.Owner=-1;B.Jobs=Plans[K].Jobs;
        B.Crop=(K==Farm||K==Greenhouse)?BestCropFor(G,L,K,S.Day,S.Weather):Grain;
        const auto Run=PlanRun(G,L,B);
        if(Run.Hold!=EHold::None&&Run.Hold!=EHold::Wind&&Run.Hold!=EHold::Power)return R;
        double In=Run.Ordered>0?AtHome(G,Run.Ordered):0.;
        if(Run.Recipe>=0)
        {
            const auto& Q=Recipes[Run.Recipe];
            for(auto [Item,Each]:{TPair<int,int>(Q.A,Q.NA),TPair<int,int>(Q.B,Q.NB)})if(Item>=0)
                In+=FMath::Min(L.Stocks[Item],Each*Run.Runs)*FarmGate(G,Item);
        }
        const double FxFriction=Exports(Run.Item)&&S.Treasury.Surrender>75?1.-(S.Treasury.Surrender-75)*.004:1.;
        R.Profit=FMath::Max(1,Run.Runs)*Run.Each*FarmGate(G,Run.Item)*FxFriction-In-Run.Fee*Run.Runs-Pay-KeepOf(G,K);
    }
    else if(K==Offices||K==DataCentre||K==Shipyard||K==BankHouse)R.Profit=TakingsOf(G,L,K,1,Pay,true).Sum()-Pay-KeepOf(G,K);
    else if(Business_(K)&&ServiceOf(K)<0)R.Profit=Pay*.35-KeepOf(G,K);
    else R.Profit=TakingsOf(G,L,K,1,Pay,true).Sum()-Pay-KeepOf(G,K);
    R.Profit-=L.Value(Cell)*TaxOf(G,TaxHouse)*.0034*Level;
    // Nobody opens where there are no hands.
    int Free=0,Open=Plans[K].Jobs;for(const auto& Who:L.People)Free+=Who.Adult()&&!Who.Work;for(const auto& B:L.Places)Open+=B.Hours>0&&!B.Upgrade?Plans[B.Kind].Jobs:FMath::Max(0,B.JobSlots()-B.Jobs);
    if(const double Scarce=FMath::Clamp(double(Open-Free)/FMath::Max(5.,L.People.Num()*.1),0.,2.);Scarce>0)R.Profit-=Pay*Scarce+FMath::Max(0.,R.Profit)*Scarce*.4;
    R.Profit*=1.-TaxOf(G,TaxTrade)*.01;
    return R;
}
double Patience(const FSim& G,const FTILand& L,int Kind)
{
    const double RealBorrow=FMath::Clamp(RealRate(G),-4.,18.);
    return (Kind>=0&&IsHome(Kind)?1.7:1.)*FMath::Clamp(52.+(5.-G.S.Treasury.Rate)*3.2+(4.-RealBorrow)*1.1+(L.Happy()-60)*.4+FMath::Min(3,L.Total(BankHouse))*5.,8.,115.);
}
void Earn(FSim& G,int Place,int Tens){if(auto* F=FirmAt(G.S,Place))F->Sold+=Tens;}
void Spend(FSim& G,int Place,int Tens){if(auto* F=FirmAt(G.S,Place))F->Used+=Tens;}
void EarnAbroad(FSim& G,int Why,int Tens)
{
    auto& Q=G.S.Treasury;Q.Dust+=FMath::RoundToInt32(Tens/CourseOf(G)*1000.);
    if(const int Whole=Q.Dust/1000;Whole){Q.Dust-=Whole*1000;MoveDollars(G,Why,Whole);}
}
// A crate from a private farm is paid for by the bank as soon as it is in the store, and the bank gets its money back when a ship or a shop takes it.
void Consign(FSim& G,int Item,int Qty){auto& C=G.S.Economy.Consigned;if(C.Num()!=CountItems)C.SetNumZeroed(CountItems);if(C.IsValidIndex(Item))C[Item]+=Qty;}
static int Owned(FSim& G,int Item,int Qty){auto& C=G.S.Economy.Consigned;if(!C.IsValidIndex(Item)||C[Item]<=0)return 0;const int N=FMath::Min(C[Item],Qty);C[Item]-=N;return N;}
void Buyout(FSim& G,int Item,int Qty){if(const int N=Owned(G,Item,Qty))G.Change(Purchases,-FMath::RoundToInt32(FarmGate(G,Item)*N));}
void SoldAbroad(FSim& G,int Item,int Qty,int Dollars)
{
    const int N=Owned(G,Item,Qty),Theirs=Qty>0?Dollars*N/Qty:0;if(Dollars>Theirs)EarnDollars(G,Export,DollarExport,Dollars-Theirs);if(!Theirs)return;
    MoveDollars(G,DollarExport,Theirs);G.S.Today.Made+=AtHome(G,Theirs);G.Book(Export,FMath::RoundToInt32(AtHome(G,Theirs)*.18)); // the harbour's commission
}
// Builders, plumbers, the people who mow the lawn: what is spent in the country ends up in somebody's pocket.
void PayHands(FSim& G,FTILand& L,int Tens)
{
    TArray<FTIPerson*> Who;for(auto& R:L.People)if(R.Adult())Who.Add(&R);
    if(Tens<=0||Who.IsEmpty())return;
    const int Each=Tens/Who.Num(),Rest=Tens%Who.Num();for(int I=0;I<Who.Num();++I)Who[(I+G.S.Day)%Who.Num()]->Balance+=Each+int(I<Rest);
}
FTIFirm& Found(FSim& G,FTILand& L,FTIPlace& B,int Owner,int Cash,int Loan)
{
    B.Owner=Owner;B.Online=true;if(auto* R=L.Person(Owner);R&&!IsHome(B.Kind))R->Business=B.Id;
    if(auto* Known=FirmAt(G.S,B.Id)){Known->Cash=Cash;Known->Loan=Loan;return *Known;}
    auto& F=G.S.Economy.Firms.AddDefaulted_GetRef();F.Place=B.Id;F.Island=L.Id;F.Cash=Cash;F.Loan=Loan;F.Since=G.S.Day;F.Pay=G.S.Economy.Wage;return F;
}
void CloseDown(FSim& G,FTILand& L,int Place)
{
    auto& Q=G.S.Economy;auto* B=L.ById(Place);const int At=Q.Firms.IndexOfByPredicate([Place](const auto& F){return F.Place==Place;});if(!B||At==INDEX_NONE)return;
    const FTIFirm F=Q.Firms[At];const int Worth=IsHome(B->Kind)?F.Loan*7/10:F.Loan*55/100,Bad=F.Loan-Worth+FMath::Max(0,-F.Cash);
    if(F.Backed&&Bad){G.Change(PublicSpend,-Bad);Q.Capital+=0;}else Q.Capital-=Bad;
    if(auto* R=L.Person(B->Owner)){R->Business=0;R->Mood=FMath::Max(8,R->Mood-22);}
    ++Q.Failed;Q.Offers.RemoveAll([Place](const auto& O){return O.Place==Place;});
    G.Log(FString::Printf(TEXT("%s%s倒闭"),B->Owner>0?*(FString(OwnerName(G,L,*B))+TEXT("的")):TEXT(""),Plans[B->Kind].Label),true);
    G.Emit(EHappen::FirmClosed,B->Kind,Bad,B->Id,B->Cell,L.Id);
    if(IsHome(B->Kind)){Q.Firms.RemoveAt(At);Found(G,L,*B,-1,20,Worth);return;} // the bank sells the house, nobody has to move
    Q.Firms.RemoveAt(At);B->Owner=Vacant;B->Online=false;B->TargetJobs=9;B->Budget=1;
}
const TCHAR* OwnerName(const FSim& G,const FTILand& L,const FTIPlace& B)
{
    if(!B.Owner)return TEXT("国营");
    if(B.Owner==Vacant)return TEXT("空置");
    if(const auto* R=L.Person(B.Owner))return *R->Name;
    const auto* F=FirmAt(G.S,B.Id);return F&&F->Country>=0?CountryNames[F->Country]:TEXT("本地公司");
}
void StateRuns(FSim& G){for(auto& L:G.S.Lands){for(auto& B:L.Places)if(B.Owner){B.Owner=0;B.Online=true;}for(auto& R:L.People)R.Business=0;}G.S.Economy.Firms.Reset();if(G.S.Lands[0].Owned)G.Assign(G.S.Lands[0]);}
// The bill for private water, schools, tickets: by head, as far as the money goes. Who cannot pay goes without and is cross about it.
static int Collect(FTILand& L,int Tens)
{
    TArray<FTIPerson*> Who;for(auto& R:L.People)if(R.Adult())Who.Add(&R);if(Tens<=0||Who.IsEmpty())return 0;
    int Got=0;const int Each=Tens/Who.Num(),Rest=Tens%Who.Num();
    for(int I=0;I<Who.Num();++I){auto& R=*Who[I];const int Due=Each+int(I<Rest),Part=FMath::Clamp(R.Balance,0,Due);R.Balance-=Part;Got+=Part;if(Part<Due)R.Mood=FMath::Max(5,R.Mood-1);}
    return Got;
}
// Every business closes its books. Nothing here touches the treasury but the taxes.
void SettleFirms(FSim& G,FTILand& L,const FBill& E)
{
    auto& S=G.S;auto& Q=S.Economy;TArray<int> Gone;int Hands=0;
    for(auto& F:Q.Firms)
    {
        if(F.Island!=L.Id)continue;
        auto* B=L.ById(F.Place);if(!B||!B->Private()){F.Place=0;continue;}
        const int Fee=F.Loan>0?FMath::CeilToInt32(F.Loan*LoanRate(G)):0;Q.Capital+=Fee*6/10;
        if(B->Hours>0&&!B->Upgrade){F.Cash-=Fee;continue;}
        const bool House=IsHome(B->Kind),Plain=!House&&!Sells(B->Kind)&&!Makes(B->Kind);
        const int Paid=E.Paid.FindRef(B->Id),Keep=B->Hours>0?0:FMath::RoundToInt32(KeepOf(G,B->Kind,B->Level)),Ground=GroundTax(G,L,*B);
        if(Plain&&B->Ready())
        {
            const auto T=TakingsOf(G,L,B->Kind,B->Level,Paid,false);const int Folk=Collect(L,FMath::RoundToInt32(T.Folk)),Abroad=FMath::RoundToInt32(T.Abroad),Rent=FMath::RoundToInt32(T.State);
            F.Sold+=Folk+Abroad+Rent;if(ServiceOf(B->Kind)>=0)Q.Charged+=Folk;if(Abroad)EarnAbroad(G,DollarTransit,Abroad);if(Rent)G.Change(PublicSpend,-Rent);
        }
        const int In=F.Sold+E.Homes.FindRef(B->Id),Profit=In-F.Used-Paid-Keep-Ground-Fee,Levy=FMath::Max(0,Profit)*TaxOf(G,TaxTrade)/100;
        F.Cash+=Profit-Levy;F.Sold=F.Used=0;F.Past.Insert(Profit,0);if(F.Past.Num()>14)F.Past.SetNum(14);
        if(Ground)G.Change(Lease,Ground);if(Levy)G.Change(Taxes,Levy);
        if(Keep){Across(G,Upkeep,-Keep);Hands+=Keep/2;}
        Q.Output+=Paid+Profit+Ground;
        F.Red=Profit<0?F.Red+1:FMath::Max(0,F.Red-1);
        // Prices follow the queue: people waiting outside are money left on the street.
        if(auto* Shop=Sells(B->Kind)?ShopOf(S,*B):nullptr;Shop&&(S.Day+B->Id)%2==0)
        {
            const auto& T=Shop->Today;const int Wait=T.Lost.IsValidIndex(LossQueue)?T.Lost[LossQueue]:0,Dear=T.Lost.IsValidIndex(LossPrice)?T.Lost[LossPrice]:0,Shuts=T.Lost.IsValidIndex(LossClosed)?T.Lost[LossClosed]:0;
            if(Wait*6>T.Served+4&&Wait>Dear)Shop->Step=FMath::Min(4,Shop->Step+1);
            else if((Dear*5>T.Served+2||Profit<0&&T.Served<14)&&Shop->Step>0)--Shop->Step;
            else if(Shop->Step>2&&!Wait)--Shop->Step;
            Shop->Step=FMath::Min(Shop->Step,StepCap(G));
            if(!Lodging(B->Kind)&&Shuts*5>T.Served+6&&Profit>Paid/2)Shop->Shift=ShiftAll;
        }
        // Whoever stands in his own shop takes home what others get for the same work.
        if(auto* R=L.Person(B->Owner);R&&R->Work==B->Id&&F.Cash>10){const int Part=FMath::Min(F.Cash-10,Q.Wage/10);F.Cash-=Part;R->Balance+=Part;}
        const int Spare=40+(Paid+Keep+Fee)*6;
        if(F.Cash<0)
        {
            const int Need=-F.Cash+(Paid+Keep)*3,Worth=CostNow(G,B->Kind)*8/10-F.Loan;
            if(F.Red<8&&Worth>=Need&&LendRoom(G)>=Need){F.Loan+=Need;F.Cash+=Need;}
            else if(F.Cash<-(20+(Paid+Keep)*4)||F.Red>9)Gone.Add(B->Id);
        }
        else if(F.Cash>Spare&&F.Loan){const int Back=FMath::Min3(F.Loan,F.Cash-Spare,FMath::Max(2,F.Loan/12));F.Cash-=Back;F.Loan-=Back;}
        else if(F.Cash>Spare*2)
        {
            const int Part=(F.Cash-Spare)/3;F.Cash-=Part;
            if(auto* R=L.Person(B->Owner))R->Balance+=Part;
            else if(F.Country>=0){if(const int Out=FMath::Min(Foreign(G,Part),FMath::Max(0,S.Treasury.Reserves));Out>0)MoveDollars(G,DollarProfit,-Out);}
            else Hands+=Part;
        }
    }
    Q.Firms.RemoveAll([](const auto& F){return !F.Place;});
    PayHands(G,L,Hands);for(int Id:Gone)CloseDown(G,L,Id);
}
// ---- who opens what
static FTIPerson* Founder(FTILand& L,int Share){FTIPerson* Best=nullptr;for(auto& R:L.People)if(R.Adult()&&!R.Business&&!R.Owner&&R.Balance>=Share+25&&R.Mood>45&&(!Best||R.Balance+(R.Trait==5?150:0)>Best->Balance+(Best->Trait==5?150:0)))Best=&R;return Best;}
static bool Finance(FSim& G,FTILand& L,int Cost,int& Owner,int& Loan,int& Abroad)
{
    Abroad=-1;
    // A third of one's own, the rest from the bank. Neighbours may put their money together when nobody has enough alone.
    const int Room=LendRoom(G);
    for(double Own:{.34,.55,1.})
    {
        const int Share=FMath::CeilToInt32(Cost*Own)+15;Loan=Cost+15-Share;if(Loan<0)Loan=0;if(Loan>Room)continue;
        if(auto* R=Founder(L,Share)){R->Balance-=Share;Owner=R->Id;return true;}
        TArray<FTIPerson*> Rich;for(auto& P:L.People)if(P.Adult()&&P.Balance>170)Rich.Add(&P);
        int Pool=0;for(auto* P:Rich)Pool+=(P->Balance-120)/3;
        if(Rich.Num()>3&&Pool>=Share){int Left=Share;for(auto* P:Rich){const int Part=FMath::Min(Left,(P->Balance-120)/3);P->Balance-=Part;Left-=Part;}Owner=-1;return true;}
    }
    // Nobody here can. Somebody abroad may, and takes the profit home.
    if(TaxOf(G,TaxTrade)>30||G.Roll(100)>=45)return false;
    Abroad=G.Roll(CountCountries);if(BondWith(G,Abroad)<-20)return false;
    Owner=-1;Loan=0;MoveDollars(G,DollarInvest,Foreign(G,Cost));return true;
}
void Enterprise(FSim& G,FTILand& L)
{
    static const TArray<int> Lists[5]={
        {},
        {Home,Apt,Villa,HighRise},
        {CoconutGrove,Farm,CaneField,Orchard,VanillaFarm,Greenhouse,Coop,Ranch,Hive},
        {Market,Bazaar,Bakery,Cafe,JuiceBar,Kitchen,GiftShop,Barbecue,OilMill,Bottler,SugarMill,Workshop,Loom,Mill,Creamery,Cannery,ParcelStation,Offices,Mall,FishCannery},
        {Camp,Inn,JuiceBar,GiftShop,Barbecue,SurfShop,DiveShop,Beach,Cinema,Hotel}};
    struct FPlan {int Zone=-1,Place=0,Kind=0,Turn=0;FProspect P;};
    auto& S=G.S;if(S.Economy.Entry==EntryNone)return;TArray<FPlan> Plans_;const double Wait=Patience(G,L);TMap<int,FProspect> Known;const int Was=S.Local;S.Local=L.Id;
    for(const auto& B:L.Places)if(B.Owner==Vacant){FPlan N;N.Place=B.Id;N.Kind=B.Kind;N.P=Prospect(G,L,B.Kind,B.Cell);N.P.Cost=N.P.Cost*4/10;if(N.P.Days()<Wait)Plans_.Add(N);}
    for(int I=0;I<L.Zones.Num();++I)
    {
        auto& Z=L.Zones[I];const auto* Node=L.Node(Z.Cell);
        if(!Z.Kind||S.Economy.Entry==EntryLots&&Z.Want<0||L.At(Z.Cell)||(Node&&(Node->Kind==Vista||Node->Kind==Pool)&&Z.Want<0))continue;
        bool Linked=Z.Want>=0;for(const auto& O:Cardinal)Linked|=G.Maps[L.Id].Linked(Z.Cell+O);if(!Linked)continue;
        FPlan N;N.Zone=I;N.Kind=Z.Want;N.Turn=Z.Turn;
        if(Z.Want>=0)N.P=Prospect(G,L,Z.Want,Z.Cell);
        else for(int K:Lists[FMath::Clamp(Z.Kind,0,4)])if(!G.Locked(K))
        {
            int FitTurn=Z.Turn;
            if(Large(K))
            {
                bool FitsZone=false;
                for(int T=0;T<4&&!FitsZone;++T)
                {
                    FCells Lot;CellsOf(K,Z.Cell,T,Lot);bool AllZoned=true;
                    for(const FIntPoint& C:Lot)AllZoned&=L.Zones.ContainsByPredicate([&](const auto& Oz){return Oz.Cell==C&&Oz.Kind==Z.Kind&&Oz.Want<0;})&&!L.At(C);
                    if(AllZoned&&G.Quote(K,Z.Cell,true,T).Issue.IsEmpty()){FitTurn=T;FitsZone=true;}
                }
                if(!FitsZone)continue;
            }
            const auto& P=Known.Contains(K)?Known[K]:Known.Add(K,Prospect(G,L,K,Z.Cell));
            if(N.Kind<0||P.Days()<N.P.Days()){N.Kind=K;N.P=P;N.Turn=FitTurn;}
        }
        Z.Days=FMath::Clamp(FMath::RoundToInt32(N.P.Days()),0,999);if(N.Kind>=0&&N.P.Days()<Patience(G,L,N.Kind)*(Z.Want>=0?1.25:1.))Plans_.Add(N);
    }
    Plans_.Sort([](const FPlan& A,const FPlan& B){return A.P.Days()<B.P.Days();});
    int Left=1+L.People.Num()/25;TSet<int> Tried;TSet<FIntPoint> Used;
    for(const auto& N:Plans_)
    {
        if(Left<=0)break;if(Tried.Contains(N.Kind)||G.Roll(100)>=int(35+65*FMath::Clamp(1.-N.P.Days()/Patience(G,L,N.Kind),0.,1.)))continue;
        int Owner=0,Loan=0,Abroad=-1;
        if(N.Place)
        {
            if(!Finance(G,L,N.P.Cost,Owner,Loan,Abroad))continue;auto* B=L.ById(N.Place);
            Found(G,L,*B,Owner,15,Loan);S.Economy.Capital+=N.P.Cost/3;
        }
        else
        {
            const auto Z=L.Zones[N.Zone];if(Used.Contains(Z.Cell))continue;
            int Turn=N.Turn;
            if(Z.Want<0&&!Large(N.Kind))for(int T=0;T<4;++T)if(const auto* Next=L.At(Z.Cell+QuarterTurn({-1,0},T));Next&&IsRoad(Next->Kind)){Turn=T;break;}
            if(!G.Quote(N.Kind,Z.Cell,true,Turn).Issue.IsEmpty()||!Finance(G,L,N.P.Cost,Owner,Loan,Abroad))continue;
            const auto Bill=CostOf(G,N.Kind,Plans[N.Kind].Cost);if(Bill.Dollars)MoveDollars(G,DollarBuild,-Bill.Dollars);S.Economy.Works+=Bill.Yuan*7/10;
            auto* B=G.Raise(L,N.Kind,Z.Cell,Z.Style,Turn);
            if(B&&(B->Kind==Farm||B->Kind==Greenhouse))B->Crop=BestCropFor(G,L,B->Kind,S.Day,S.Weather);
            Found(G,L,*B,Owner,15,Loan);
            FCells Lot;CellsOf(N.Kind,Z.Cell,Turn,Lot);for(const FIntPoint& C:Lot)Used.Add(C);
        }
        auto& F=N.Place?*FirmAt(S,N.Place):S.Economy.Firms.Last();F.Country=Abroad;const auto* B=L.ById(F.Place);++S.Economy.Opened;--Left;if(!IsHome(N.Kind)||HomesTaken(L)<.95)Tried.Add(N.Kind);
        G.Log(FString::Printf(TEXT("%s投资  %s"),OwnerName(G,L,*B),Plans[N.Kind].Label),true);G.Emit(EHappen::FirmOpened,N.Kind,Loan,B->Id,B->Cell,L.Id);
    }
    L.Zones.RemoveAll([&](const auto& Z){return Used.Contains(Z.Cell)||Z.Want>=0&&L.At(Z.Cell);});S.Local=Was;
}
// ---- prices
constexpr int PushDays=29; // four weeks and the day that is being written
static void KeepWhy(FSim& G)
{
    auto& Why=G.S.Economy.Why;if(Why.Num()==PushDays*CountPushes)return;
    // Older saves kept one fading sum for each cause. It is spread over the days it came from.
    const TArray<int32> Old=Why;Why.Init(0,PushDays*CountPushes);if(Old.Num()!=CountPushes)return;
    const int Days=FMath::Clamp(G.S.Day-1,1,PushDays-1);const double Weight=28.*(1.-FMath::Pow(27./28.,double(Days)));
    for(int D=0;D<Days;++D)for(int I=0;I<CountPushes;++I)Why[(G.S.Day+PushDays-1-D)%PushDays*CountPushes+I]=FMath::RoundToInt32(Old[I]/Weight);
}
double PushOf(const FSim& G,int Push)
{
    const auto& Why=G.S.Economy.Why;double Sum=0;for(int I=Push;I<Why.Num();I+=CountPushes)Sum+=Why[I];return Sum*.000001;
}
void Blame(FSim& G,int Push,double Part){KeepWhy(G);G.S.Economy.Why[G.S.Day%PushDays*CountPushes+Push]+=FMath::RoundToInt32(Part*1000000.);}
double PriceDrift(FSim& G,double Money)
{
    auto& S=G.S;auto& Q=S.Economy;KeepWhy(G);
    const double Anchor=HasCentralBank(G)?.82:1.;
    // A dearer or cheaper dollar reaches the shelves within a week, whoever moved it: the market, a broken peg or the treasury selling dollars.
    const auto& Old=S.Treasury.CourseLog;const double Course=FMath::Clamp(double(S.Treasury.Course)/FMath::Max(1,Old.Num()>6?Old[6]:FTITreasury().Course)-1.,-.4,1.)/7.;
    auto Moved=[](const TArray<int32>& Log){return Log.Num()>7?FMath::Clamp(double(Log[0])/FMath::Max(1,Log[7])-1.,-.2,.4)/7.:0.;};
    int Steps=0,Shops=0;for(const auto& Shop:S.Market.Shops)if(const auto* B=S.Lands[Shop.Island].ById(Shop.Place);B&&B->Private()&&B->Ready()){Steps+=Shop.Step-2;++Shops;}
    const double RealOutput=FMath::Max(400.,double(FMath::Max(Q.Output,S.Today.Made/2))*20.);
    double Push[CountPushes]={};
    Push[PushWages]=Moved(Q.WageLog)*.34*Anchor;
    Push[PushRent]=Moved(Q.RentLog)*.12*Anchor;
    Push[PushMoney]=(Money+FMath::Clamp(Deposits(G)/RealOutput-1.,0.,3.)*.0008)*Anchor; // more money than there is to buy
    Push[PushAbroad]=Course*.3+(WorldFactor(G,Fuel)-1.)*.0014+(CargoFactor(G)-1.)*.0014;
    Push[PushDemand]=((Shops>2?double(Steps)/Shops*.0011:0.)+Overheat(G)*.0005)*Anchor;
    Push[PushRate]=((5-S.Treasury.Rate)*.00018+FMath::Clamp(-RealRate(G)-2.,0.,12.)*.00009)*Anchor;
    // Price control hides most of it, and it all comes back once the control is lifted
    if(double Up=0;[&]{for(double V:Push)Up+=V;return Q.Cap&&Up>0;}()){const double Held=Up*(Q.Cap==1?.55:.85);for(double& V:Push)V-=Held*V/Up;Q.Pent=FMath::Min(900000,Q.Pent+FMath::RoundToInt32(Held*1000000.));}
    else if(!Q.Cap&&Q.Pent>0){const int Out=FMath::Max(1,Q.Pent/8);Q.Pent-=Out;Push[PushDemand]+=Out*.000001;}
    const double Compound=FMath::Clamp(1.+.7*Inflation(G,28),.8,1.45);
    double Sum=0;for(int I=0;I<CountPushes;++I){Sum+=Push[I];Blame(G,I,Push[I]*Compound);Q.Why[(S.Day+1)%PushDays*CountPushes+I]=0;}
    return Sum;
}
// ---- how much of it all the state runs
double StateShare(const FSim& G)
{
    int All=0,Ours=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& R:L.People)if(const auto* B=R.Work?L.ById(R.Work):nullptr){++All;Ours+=!B->Private();}
    return All?double(Ours)/All:1.;
}
double Drive(const FSim& G)
{
    return 1.-.31*FMath::Clamp((StateShare(G)-.7)/.3,0.,1.); /* 31%: Design/EconomySources.md */
}
void SetEntry(FSim& G,int Entry){auto& Q=G.S.Economy;Q.Entry=FMath::Clamp(Entry,0,int(EntryNone));if(Q.Entry==EntryNone)Q.Offers.RemoveAll([](const auto& O){return O.Kind==OfferBuilder||O.Kind==OfferLoan||O.Kind==OfferBuyout;});++G.Revision;}
void SetCap(FSim& G,int Cap){G.S.Economy.Cap=FMath::Clamp(Cap,0,2);const int Most=StepCap(G);for(auto& Shop:G.S.Market.Shops)Shop.Step=FMath::Min(Shop.Step,Most);++G.Revision;}
void SetOnePay(FSim& G,bool On){G.S.Economy.OnePay=On;++G.Revision;}
static bool Taken(const FTIPlace& B){return B.Private();}
int TakeoverCost(const FSim& G,int Percent){int Sum=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)if(Taken(B))Sum+=G.PrivatePrice(B);return FMath::RoundToInt32(Sum*FMath::Clamp(Percent,0,100)*.01);}
bool TakeOver(FSim& G,int Percent)
{
    auto& S=G.S;auto& Q=S.Economy;Percent=FMath::Clamp(Percent,0,100);const int Cost=TakeoverCost(G,Percent);if(Cost&&!G.CanPay(Cost))return false;
    int Many=0;for(auto& L:S.Lands)if(L.Owned)
    {
        for(auto& B:L.Places)if(Taken(B))
        {
            const auto* F=FirmAt(S,B.Id);int Pay=FMath::RoundToInt32(G.PrivatePrice(B)*Percent*.01);++Many;
            // The bank comes first. What the owner cannot pay back any more is its loss
            if(F){const int Back=FMath::Min(F->Loan,Pay);Pay-=Back;Q.Capital-=(F->Loan-Back)*7/10;if(F->Country>=0){Warm(G,F->Country,-FMath::RoundToInt32((100-Percent)*.12)-1);S.Abroad.Trust=FMath::Max(0,S.Abroad.Trust-FMath::RoundToInt32((100-Percent)*.03));Pay=0;}}
            if(auto* R=L.Person(B.Owner)){R->Balance+=Pay;R->Business=0;R->Mood=FMath::Max(5,R->Mood-FMath::RoundToInt32((100-Percent)*.3));}
            for(auto& R:L.People)if(R.Home==B.Id)R.Owner=false;
            B.Owner=0;B.Online=true;B.TargetJobs=9;
        }
        L.Zones.RemoveAll([](const auto& Z){return Z.Want>=0;});
    }
    if(!Many)return G.Fail(TEXT("已全部国营"));
    Q.Firms.Reset();Q.Offers.RemoveAll([](const auto& O){return O.Kind!=OfferWorkers&&O.Kind!=OfferCharter&&O.Kind!=OfferStrike&&O.Kind!=OfferBank;});
    if(Cost)G.Change(Construction,-Cost);Sway(G,Merchants,-12-(100-Percent)*3/10);Sway(G,Elders,-(100-Percent)/12);Sway(G,Workers,6);
    for(auto& L:S.Lands)if(L.Owned)G.Assign(L);++G.Revision;G.Report(FString::Printf(TEXT("%d 处产业收归国有"),Many));return true;
}
static bool Sold(const FTIPlace& B){return !B.Owner&&B.Ready()&&Leasable(B.Kind);}
int SelloutGain(const FSim& G){int Sum=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)if(Sold(B))Sum+=G.PrivatePrice(B);return Sum*7/10;} // everything at once goes cheaply
bool SellOut(FSim& G)
{
    auto& S=G.S;const int Gain=SelloutGain(G);int Many=0;
    for(auto& L:S.Lands)if(L.Owned)for(auto& B:L.Places)if(Sold(B)){const int Price=G.PrivatePrice(B)*7/10;Found(G,L,B,-1,30+Price/10,FMath::Min(Price/3,LendRoom(G)));++Many;}
    if(!Many)return G.Fail(TEXT("没有可出售的产业"));
    G.Change(Construction,Gain);Sway(G,Merchants,9);Sway(G,Workers,-11);Sway(G,Elders,-7);
    for(auto& L:S.Lands)if(L.Owned)G.Assign(L);++G.Revision;G.Report(FString::Printf(TEXT("%d 处产业转为民营  +%s"),Many,*Yuan(Gain)));return true;
}
bool SetHold(FSim& G,int Percent){G.S.Economy.Hold=FMath::Clamp(Percent,5,60);++G.Revision;return true;}
// ---- the banks
static int Sound(const FSim& G){return FMath::Max(60,Lent(G)/7+Deposits(G)/50);} // what a bank of this size should own itself
static void Bank(FSim& G)
{
    auto& S=G.S;auto& Q=S.Economy;const int In=Deposits(G),Good=Sound(G),Branches=StaffedBanks(G);
    Q.Capital+=FMath::RoundToInt32(In*S.Treasury.Rate*.00006)+Branches*3;
    // When commercial banks operate and real interest rates are positive, savers earn modest deposit interest.
    if(Branches>0&&S.Treasury.Rate>=4&&Q.Shut<S.Day&&Q.Capital>Good&&S.Day%3==0)
    {
        int PaidOut=0;const int Cap=FMath::Max(0,(Q.Capital-Good)/2);
        for(auto& L:S.Lands)if(L.Owned)for(auto& R:L.People)if(R.Adult()&&R.Balance>=120&&PaidOut<Cap)
        {
            const int Yield=FMath::Clamp(FMath::RoundToInt32(R.Balance*S.Treasury.Rate*.0006),1,6);
            R.Balance+=Yield;PaidOut+=Yield;
        }
        Q.Capital-=PaidOut;
    }
    Q.Capital=FMath::Clamp(Q.Capital,-In,FMath::Max(200,Lent(G)/3+In/20+Branches*80));
    if(Q.Shut>=S.Day)return;
    const double Buffer=(Q.Hold-20)*.25+FMath::Min(3,Branches)*2.5+(HasCentralBank(G)?4.:0.);
    const double NegReal=FMath::Clamp(-RealRate(G)-3.,0.,12.)*1.2;
    const int Aim=FMath::Clamp(FMath::RoundToInt32(80.+Buffer-110.*FMath::Clamp(double(Good-Q.Capital)/Good-.55,0.,1.2)-FMath::Clamp(Inflation(G)-.08,0.,.5)*120.-NegReal),0,94),Was=Q.Trust;
    Q.Trust+=FMath::Clamp(Aim-Q.Trust,-6,5);
    if(Q.Trust<40&&Was>=40){G.Log(TEXT("储户排队提款，银行暂停放贷"),true);G.Emit(EHappen::BankRun,-1,Q.Trust);}
    if(Q.Trust>12)return;
    // It is over. What is not in the vault is gone.
    const int LossShare=FMath::Clamp(35-Q.Hold/2,12,35);
    int Lost=0;for(auto& L:S.Lands)for(auto& R:L.People){const int Cut=R.Balance*LossShare/100;R.Balance-=Cut;Lost+=Cut;R.Mood=FMath::Max(5,R.Mood-14);}
    for(auto& F:Q.Firms)if(F.Cash>0)F.Cash-=F.Cash*LossShare/100;
    Q.Shut=S.Day+7;Q.Trust=55;Q.Capital=Good/2;for(int I=0;I<CountFactions;++I)Sway(G,I,-9);
    G.Log(FString::Printf(TEXT("银行破产，国民存款损失 %s"),*Yuan(Lost)),true);G.Emit(EHappen::BankFailed,-1,Lost);
}
// ---- offers
static bool Unlocked(const FSim& G,int K){return !G.Locked(K);}
FString OfferTitle(const FTIOffer& Q)
{
    static const TCHAR* Titles[CountOffers]={TEXT("外资建设"),TEXT("担保贷款"),TEXT("收购国企"),TEXT("求助补贴"),TEXT("引进劳工"),TEXT("旅游包机"),TEXT("公务员罢工"),TEXT("银行求援"),TEXT("货币互换"),TEXT("关税磋商"),TEXT("技术合资")};
    return Titles[FMath::Clamp(Q.Kind,0,CountOffers-1)];
}
static void Propose(FSim& G)
{
    auto& S=G.S;auto& Q=S.Economy;auto& L=S.Lands[0];Q.Offers.RemoveAll([&](const auto& O){return O.Due<S.Day;});
    auto Open=[&](int Kind){return Q.Offers.ContainsByPredicate([Kind](const auto& O){return O.Kind==Kind;});};
    auto Put=[&](FTIOffer O,int Kind,int Days){O.Id=S.Next++;O.Kind=Kind;O.Due=S.Day+Days;Q.Offers.Add(O);G.Emit(EHappen::OfferCame,Kind,O.Money,O.Id);};
    // Urgent stabilization proposals do not wait their turn
    if(Q.Trust<40&&Q.Shut<S.Day&&!Open(OfferBank)){FTIOffer O;O.Money=FMath::Max(80,Sound(G)-Q.Capital);Put(O,OfferBank,2);}
    if(S.Day>5&&S.Treasury.Reserves<180&&S.Treasury.SwapDebt==0&&!Open(OfferSwap)&&Q.Offers.Num()<4)
    {
        int Partner=-1,Best=-10;for(int C=0;C<CountCountries;++C)if(BondWith(G,C)>Best){Best=BondWith(G,C);Partner=C;}
        if(Partner>=0){FTIOffer O;O.Country=Partner;O.Money=1200;O.Many=1320;Put(O,OfferSwap,2);}
    }
    const int Asked=FMath::RoundToInt32(Q.Wage*.1);
    if(S.Day>14&&L.Salary*100<Asked*78&&Q.Strike<S.Day&&!Open(OfferStrike)&&G.Roll(100)<30){FTIOffer O;O.Many=Asked;Put(O,OfferStrike,1);}
    if(S.Day<Q.NextOffer||Q.Offers.Num()>=3||S.Economy.Grant.Id)return;
    Q.NextOffer=S.Day+1+G.Roll(2);
    const int Free=L.ImmigrantVacancy();int Posts=0;for(const auto& B:L.Places)Posts+=FMath::Max(0,B.JobSlots()-B.Jobs);
    for(int Try=0;Try<18;++Try)
    {
        FTIOffer O;int Kind=G.Roll(CountOffers-2);if(Kind>=OfferStrike)Kind+=2;if(Open(Kind)||Q.Entry==EntryNone&&(Kind==OfferBuilder||Kind==OfferLoan||Kind==OfferBuyout))continue;
        if(Kind==OfferBuilder&&S.Day>4)
        {
            static const int Wish[]={Kitchen,Cafe,Inn,OilMill,GiftShop,Bottler,DiveShop,Hotel,Offices,FishCannery,Overwater,SugarMill,Mall,CementWorks,DataCentre,Shipyard};
            const int K=Wish[G.Roll(UE_ARRAY_COUNT(Wish))];if(!Unlocked(G,K)||TaxOf(G,TaxTrade)>30||L.Built(K)>2)continue;
            O.Building=K;O.Country=G.Roll(CountCountries);if(BondWith(G,O.Country)<-20)continue;
            O.Money=FMath::Max(10,Foreign(G,Plans[K].Cost)*(18+G.Roll(20))/100);O.Many=Plans[K].Jobs;Put(O,Kind,4);return;
        }
        if(Kind==OfferLoan)
        {
            static const int Wish[]={Bakery,Cafe,JuiceBar,Kitchen,GiftShop,Barbecue,Home,Inn,SurfShop};const int K=Wish[G.Roll(UE_ARRAY_COUNT(Wish))];if(!Unlocked(G,K))continue;
            FTIPerson* Who=nullptr;for(int I=0;I<12&&!Who&&L.People.Num();++I){auto& R=L.People[G.Roll(L.People.Num())];if(R.Adult()&&!R.Business&&!R.Owner&&R.Balance>40)Who=&R;}
            if(!Who)continue;O.Building=K;O.Person=Who->Id;O.Money=CostNow(G,K)*8/10;Put(O,Kind,4);return;
        }
        if(Kind==OfferBuyout&&S.Day>8)
        {
            const FTIPlace* Best=nullptr;for(const auto& B:L.Places)if(!B.Owner&&B.Ready()&&Business(B)&&Leasable(B.Kind)&&(!Best||G.Roll(3)==0))Best=&B;
            if(!Best)continue;O.Place=Best->Id;O.Building=Best->Kind;O.Money=G.PrivatePrice(*Best)*(100+G.Roll(45))/100;Put(O,Kind,3);return;
        }
        if(Kind==OfferRescue)
        {
            const FTIFirm* Worst=nullptr;for(const auto& F:Q.Firms)if(F.Red>=4&&F.Island==0&&(!Worst||F.Red>Worst->Red))if(const auto* B=L.ById(F.Place);B&&!IsHome(B->Kind))Worst=&F;
            if(!Worst)continue;O.Place=Worst->Place;O.Building=L.ById(O.Place)->Kind;O.Money=FMath::Max(40,-FMath::RoundToInt32(FirmProfit(*Worst)*12.));O.Many=L.ById(O.Place)->Jobs;Put(O,Kind,2);return;
        }
        if(Kind==OfferWorkers&&Posts>3&&Free>2){O.Many=FMath::Min3(Free,Posts,8+L.People.Num()/20);O.Country=G.Roll(CountCountries);Put(O,Kind,3);return;}
        if(Kind==OfferCharter&&S.TotalVisitors>0&&S.Day>10&&Q.Charter<S.Day){O.Country=G.Roll(CountCountries);O.Many=10+G.Roll(10)+L.People.Num()/8;O.Money=O.Many*(3+G.Roll(3));Put(O,Kind,3);return;}
        if(Kind==OfferSwap&&S.Day>8&&S.Treasury.Reserves<380&&S.Treasury.SwapDebt==0)
        {
            O.Country=G.Roll(CountCountries);if(BondWith(G,O.Country)<-5)continue;
            O.Money=1000;O.Many=1100;Put(O,Kind,3);return;
        }
        if(Kind==OfferTariff&&S.Day>8&&TaxOf(G,TaxCustoms)>=24&&!LawOn(G,LawFreePort))
        {
            O.Country=G.Roll(CountCountries);if(BondWith(G,O.Country)<-35)continue;
            int TopItem=Coconuts,TopStock=0;
            for(int I=0;I<CountItems;++I)if(Exports(I)&&L.Stocks[I]+S.Trade.Gone[I]>TopStock){TopStock=L.Stocks[I]+S.Trade.Gone[I];TopItem=I;}
            O.Place=TopItem;O.Many=FMath::Min(15,TaxOf(G,TaxCustoms)-10);O.Money=350+G.Roll(300);Put(O,Kind,3);return;
        }
        if(Kind==OfferUpgrade&&S.Day>12)
        {
            const FTIPlace* Target=nullptr;
            for(const auto& B:L.Places)if(B.Ready()&&B.Level<3&&(B.Kind==OilMill||B.Kind==SugarMill||B.Kind==FishCannery||B.Kind==Bottler||B.Kind==Workshop||B.Kind==Loom||B.Kind==Offices||B.Kind==Bakery)&&(!Target||G.Roll(3)==0))Target=&B;
            if(!Target)continue;
            O.Country=G.Roll(CountCountries);if(BondWith(G,O.Country)<-15)continue;
            O.Place=Target->Id;O.Building=Target->Kind;O.Money=240+G.Roll(220);Put(O,Kind,3);return;
        }
    }
}
bool Answer(FSim& G,int Id,bool Yes)
{
    auto& S=G.S;auto& Q=S.Economy;auto& L=S.Lands[0];const int At=Q.Offers.IndexOfByPredicate([Id](const auto& O){return O.Id==Id;});if(At==INDEX_NONE)return G.Fail(TEXT("已过期"));
    const FTIOffer O=Q.Offers[At];auto* B=L.ById(O.Place);
    if(!Yes)
    {
        Q.Offers.RemoveAt(At);
        if(O.Kind==OfferStrike){Q.Strike=S.Day+3;Sway(G,Workers,-6);G.Assign(L);G.Schedule(L);G.Log(TEXT("公务员罢工 3 天"),true);}
        if(O.Kind==OfferBank)Q.Trust=FMath::Max(5,Q.Trust-12);
        if(O.Kind==OfferRescue)Sway(G,Workers,-1);
        if(O.Kind==OfferTariff&&O.Country>=0)
        {
            Warm(G,O.Country,-8);
            if(S.Trade.Market.IsValidIndex(O.Place))S.Trade.Market[O.Place]=FMath::Max(40,S.Trade.Market[O.Place]-15);
            G.Log(FString::Printf(TEXT("%s对我国%s加征报复性关税"),CountryNames[O.Country],Goods[FMath::Clamp(O.Place,0,CountItems-1)].Label),true);
        }
        G.Report(TEXT("已驳回"));++G.Revision;return true;
    }
    switch(O.Kind)
    {
    case OfferBuilder:case OfferLoan:Q.Grant=O;break;
    case OfferBuyout:if(!B||B->Owner)return G.Fail(TEXT("无法出售"));Found(G,L,*B,-1,30,FMath::Min(O.Money/2,LendRoom(G)));G.Change(Construction,O.Money);Sway(G,Merchants,3);Sway(G,Workers,-2);break;
    case OfferRescue:{if(!G.CanPay(O.Money))return false;auto* F=FirmAt(S,O.Place);if(!F)return G.Fail(TEXT("已停业"));G.Change(PublicSpend,-O.Money);F->Cash+=O.Money;F->Red=0;Sway(G,Workers,2);break;}
    case OfferWorkers:{const int Came=Settle(G,L,O.Many);for(auto& F:Q.Firms)F.Pay=F.Pay*97/100;Sway(G,Workers,-4);Sway(G,Merchants,3);G.Log(FString::Printf(TEXT("%s劳工到岸 %d 人"),CountryNames[O.Country],Came),true);break;}
    case OfferCharter:EarnDollars(G,Guests,DollarGuests,O.Money);Q.Charter=S.Day+5;break;
    case OfferSwap:MoveDollars(G,DollarAid,O.Money);S.Treasury.SwapDebt+=O.Many;if(O.Country>=0)Warm(G,O.Country,4);G.Log(FString::Printf(TEXT("启用%s货币互换 +$%s"),CountryNames[FMath::Clamp(O.Country,0,CountCountries-1)],*Cash(O.Money*10)),true);break;
    case OfferTariff:SetTax(G,TaxCustoms,O.Many);EarnDollars(G,Export,DollarExport,O.Money);if(O.Country>=0)Warm(G,O.Country,6);Sway(G,Merchants,4);break;
    case OfferUpgrade:
        if(!B||B->Level>=3||!B->Ready())return G.Fail(TEXT("无法扩建"));
        MoveDollars(G,DollarInvest,O.Money);if(auto* F=FirmAt(S,B->Id))F->Cash+=AtHome(G,O.Money/2);else G.Book(Grants,AtHome(G,O.Money/2));
        B->Hours=FMath::Max(1,Plans[B->Kind].Hours/2);B->Upgrade=true;if(O.Country>=0)Warm(G,O.Country,5);Sway(G,Merchants,3);
        G.Log(FString::Printf(TEXT("%s合资升级%s"),CountryNames[FMath::Clamp(O.Country,0,CountCountries-1)],Plans[B->Kind].Label),true);break;
    case OfferStrike:SetWage(G,O.Many);Sway(G,Workers,3);break;
    case OfferBank:if(!G.CanPay(O.Money))return false;G.Change(PublicSpend,-O.Money);Q.Capital+=O.Money;Q.Trust=FMath::Max(Q.Trust,50);break;
    default:break;
    }
    if(O.Kind!=OfferBuilder&&O.Kind!=OfferLoan)G.Assign(L);
    Q.Offers.RemoveAll([Id](const auto& One){return One.Id==Id;});G.Report(TEXT("已批准"));++G.Revision;return true;
}
struct FEconomyModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Economy");}
    static void Write(TArray<int32>& Log,int Value){Log.Insert(Value,0);if(Log.Num()>56)Log.SetNum(56);}
    void Begin(FSim& G)override
    {
        auto& Q=G.S.Economy;KeepWhy(G);
        if(!Q.Started){Q.Started=FMath::Max(1,G.S.Day);Q.NextOffer=Q.Started+1;Q.Wage=G.S.Lands[0].Salary*10;Q.Capital=FMath::Max(120,Deposits(G)/8);}
        // On the day of independence the shop, the boat and the palms belong to the people who work there.
        if(Q.Started==1&&Q.Firms.IsEmpty()&&G.S.History.IsEmpty())for(auto& L:G.S.Lands)if(L.Owned)for(auto& B:L.Places)if(B.Kind==Market||B.Kind==Fishery||B.Kind==CoconutGrove||B.Kind==Farm)
            for(auto& R:L.People)if(R.Adult()&&!R.Business&&!B.Owner){B.Protected=false;Found(G,L,B,R.Id,110,0);break;}
        // Whatever is private already gets books of its own.
        for(auto& L:G.S.Lands)if(L.Owned)for(auto& B:L.Places)if(B.Private()&&B.Owner!=Vacant&&!FirmAt(G.S,B.Id)&&!(IsHome(B.Kind)&&B.Owner>0))Found(G,L,B,B.Owner,90,0);
    }
    void Evening(FSim& G)override{G.S.Economy.Output=G.S.Economy.Charged=0;}
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Economy;double Sum=0;int Heads=0;const double Idle=Jobless(G);
        for(auto& L:S.Lands)if(L.Owned)
        {
            PayHands(G,L,L.Id==0?Q.Works:0);if(L.Id==0)Q.Works=0;
            // A landlord asks for what people can pay, more when there is a queue and less when rooms stand empty.
            int Beds=0;for(const auto& B:L.Places)Beds+=IsHome(B.Kind)&&B.Ready()?B.Capacity():0;
            const double Aim=1000.*FMath::Pow(FMath::Max(.3,Q.Wage/180.),.85)*FMath::Clamp(1.+(HomesTaken(L)-.93+2./FMath::Max(12,Beds))*3.2,.6,1.5);
            if(Beds&&(!Q.Cap||Aim<L.Rents))L.Rents=FMath::Clamp(FMath::RoundToInt32(L.Rents+(Aim-L.Rents)*(Aim>L.Rents?.07:.04)),400,20000);
            for(const auto& R:L.People)if(const auto* B=R.Work?L.ById(R.Work):nullptr;B&&R.Wage){Sum+=B->Private()&&B->Pay?B->Pay:L.Salary*10;++Heads;}
        }
        const double Living=FMath::Clamp(Inflation(G,7),-.02,.2);
        for(auto& F:Q.Firms)
        {
            auto& L=S.Lands[F.Island];auto* B=L.ById(F.Place);if(!B||!B->Ready()||IsHome(B->Kind)||!Plans[B->Kind].Jobs)continue;
            if((B->Kind==Farm||B->Kind==Greenhouse)&&S.Day%4==0)B->Crop=BestCropFor(G,L,B->Kind,S.Day,S.Weather);
            const int Want=B->JobSlots(),Own=B->Owner>0?1:0;const double Gain=FirmProfit(F);F.Short=B->Jobs<Want?F.Short+1:0;
            if(F.Pay<=0)F.Pay=Q.Wage;
            if(F.Short&&(Gain>F.Pay*.04||F.Past.Num()<3))F.Pay+=Gain>F.Pay*.1*Want?FMath::Max(1,F.Pay/130):int((S.Day+F.Place)%3==0);
            else if(!F.Short&&Idle>.13&&(S.Day+F.Place)%4==0&&F.Pay>90)F.Pay-=FMath::Max(1,F.Pay/90);
            else if(Gain>F.Pay*.15*Want&&(S.Day+F.Place)%3==0)++F.Pay; // who earns well pays a little more, or somebody else gets the good people
            if(S.Day%7==0&&Living>0)F.Pay+=FMath::RoundToInt32(F.Pay*Living*.7);
            if(Q.OnePay)F.Pay=L.Salary*10;
            F.Pay=FMath::Clamp(F.Pay,80,2000);
            if(F.Red>=3&&Want>FMath::Max(1,Own))B->TargetJobs=Want-1;else if(!F.Red&&Gain>0&&B->TargetJobs<9)B->TargetJobs=9;
            // Business is good: a bigger house.
            const auto* Shop=Sells(B->Kind)?ShopOf(S,*B):nullptr;const auto Bill=G.UpgradeCost(*B);const int Cost=Bill.Yuan+AtHome(G,Bill.Dollars);
            if(Q.Entry!=EntryNone&&B->Level<3&&F.Past.Num()>=6&&!F.Red&&Idle>.02&&Gain*Patience(G,L)>Cost&&(!Shop||Shop->Past.Num()&&Shop->Past[0].Missed()*4>Shop->Past[0].Served)&&F.Cash+FMath::Min(LendRoom(G),Cost*7/10)>Cost+40)
            {
                const int Own2=FMath::Min(Cost,FMath::Max(0,F.Cash-40));F.Cash-=Own2;F.Loan+=Cost-Own2;Q.Works+=Bill.Yuan*7/10;if(Bill.Dollars)MoveDollars(G,DollarBuild,-Bill.Dollars);
                B->Hours=FMath::Max(1,Plans[B->Kind].Hours/2);B->Upgrade=true;G.Emit(EHappen::BuildStarted,B->Kind,Cost,B->Id,B->Cell,L.Id);G.Log(FString::Printf(TEXT("%s扩建  %s"),OwnerName(G,L,*B),Plans[B->Kind].Label));
            }
            B->Pay=F.Pay;
        }
        // From the third day on the quay looks after itself. Whoever wants to hold something back sets a mark on the trade page.
        if(!Q.Ships&&S.Day>=3){Q.Ships=true;for(int I=0;I<CountItems&&I<S.Trade.Keep.Num();++I)if(Exports(I)&&S.Trade.Keep[I]<0)S.Trade.Keep[I]=I==Fish||I==Coconuts?8:0;}
        if(Heads)Q.Wage=FMath::Max(60,FMath::RoundToInt32(Q.Wage*.6+Sum/Heads*.4));
        Bank(G);Propose(G);
        Write(Q.WageLog,Q.Wage);Write(Q.RentLog,S.Lands[0].Rents);Write(Q.IdleLog,FMath::RoundToInt32(Idle*1000));Write(Q.OutputLog,Q.Output);Write(Q.LoanLog,Lent(G));
    }
    double Bonus(const FSim& G,EBonus Kind,int,int)const override{return Kind==EBonus::Demand&&G.S.Economy.Charter>=G.S.Day?.45:0.;}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::EconomyCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::EconomyPages(UI,Page);}
    bool Valid(const FTISession& S)const override
    {
        const auto& Q=S.Economy;if(Q.Firms.Num()>4000||Q.Offers.Num()>12||Q.Trust<0||Q.Trust>100||Q.Hold<0||Q.Hold>100||Q.WageLog.Num()>56||Q.Entry<0||Q.Entry>EntryNone||Q.Cap<0||Q.Cap>2||Q.Pent<0||Q.Charged<0)return false;
        for(const auto& F:Q.Firms)if(!S.Lands.IsValidIndex(F.Island)||F.Loan<0||F.Past.Num()>14||F.Country>=CountCountries)return false;
        return true;
    }
};
FModule& EconomyModule(){static FEconomyModule Module;return Module;}
}
