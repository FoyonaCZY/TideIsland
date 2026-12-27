#include "IslandSim.h"
#include "HarborState.h"
#include "IslandEconomics.h"
#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandPress.h"
#include "IslandServices.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"
#include "IslandWorld.h"
namespace Tide
{
static int Pending(const FTISession& S,int I)
{
    int N=0;
    for(auto& C:S.Cargo)if(C.To==I)N+=C.Qty;
    return N;
}
static int Book1(const FTISession& S,int Island){return S.Market.Today.IsValidIndex(Island)?S.Market.Today[Island].Arrived:0;}
int FSim::BatchesFor(const FTIPlace& B)const
{
    for(int i=0;i<RecipeCount;++i)if(Recipes[i].Kind==B.Kind)
    {
        auto& R=Recipes[i];auto& Stock=Here().Stocks;
        return FMath::Min(Stock[R.A]/R.NA,R.B>=0?Stock[R.B]/R.NB:INT_MAX);
    }
    return 0;
}
// Places that need no ingredients: what comes out of them in a day, for every level.
FYield YieldOf(int Kind)
{
    switch(Kind)
    {
    case CoconutGrove:return {Coconuts,8};case VanillaFarm:return {Vanilla,1};case PearlFarm:return {Pearl,1};case CaneField:return {Cane,10};
    case Bottler:return {BottledWater,14};case Phosphate:return {Ore,16};
    default:return {};
    }
}
void FSim::Produce(FTILand& L,int H)
{
    auto& G=Maps[L.Id];
    // High-value service and maritime industries earn foreign exchange during working hours.
    for(auto& B:L.Places)if(B.Ready()&&(B.Kind==Offices||B.Kind==DataCentre||B.Kind==Shipyard))
    {
        if((B.Kind==Offices||B.Kind==DataCentre)&&H==16)
        {
            if(!B.Jobs){B.Status=TEXT("缺人");continue;}
            if(B.Kind==DataCentre&&L.Power<L.Demand){B.Status=TEXT("缺电");continue;}
            if(B.Kind==DataCentre&&S.Transit.CableCut){B.Status=TEXT("光缆中断");continue;}
            const double Net=Covered(*this,ServNet);
            if(Net<(B.Kind==DataCentre?.22:.12)){B.Status=TEXT("缺网络");continue;}
            if(!B.Private())
            {
                int Pay=0;for(const auto& R:L.People)if(R.Work==B.Id)Pay+=R.Wage;
                const auto T=TakingsOf(*this,L,B.Kind,B.Level,Pay,false);
                const int Dollars=FMath::Max(1,Foreign(*this,FMath::RoundToInt32(T.Abroad*Drive(*this))));
                EarnDollars(*this,Export,DollarExport,Dollars);
                if(T.Folk>=1.)Change(Sales,FMath::RoundToInt32(T.Folk*Drive(*this)));
                B.Output=Dollars;
                B.Status=FString::Printf(TEXT("创汇 +$%s"),*Cash(Dollars*10));
            }
            else B.Status=TEXT("跨国服务中");
        }
        else if(B.Kind==Shipyard&&H==15)
        {
            if(!B.Jobs){B.Status=TEXT("缺人");continue;}
            if(L.Power<L.Demand){B.Status=TEXT("缺电");continue;}
            if(!B.Private())
            {
                const int NeedSteel=2*B.Level,NeedParts=B.Level;
                const int OwnSteel=FMath::Min(NeedSteel,L.Stocks[SteelSheet]),OwnParts=FMath::Min(NeedParts,L.Stocks[MachineParts]);
                const int ImportBill=FMath::CeilToInt32(((NeedSteel-OwnSteel)*WorldPrice(*this,SteelSheet)+(NeedParts-OwnParts)*WorldPrice(*this,MachineParts))/10.);
                if(ImportBill>0&&!SpendDollars(*this,DollarGoods,ImportBill)){B.Status=TEXT("缺钢材零件");continue;}
                L.Stocks[SteelSheet]-=OwnSteel;L.Stocks[MachineParts]-=OwnParts;
                S.Trade.Came[SteelSheet]+=NeedSteel-OwnSteel;S.Trade.Came[MachineParts]+=NeedParts-OwnParts;
                Buyout(*this,SteelSheet,OwnSteel);Buyout(*this,MachineParts,OwnParts);
                int Pay=0;for(const auto& R:L.People)if(R.Work==B.Id)Pay+=R.Wage;
                const auto T=TakingsOf(*this,L,Shipyard,B.Level,Pay,false);
                const int GrossDollars=FMath::Max(ImportBill+4,Foreign(*this,FMath::RoundToInt32(T.Abroad*Drive(*this)))+ImportBill/2);
                EarnDollars(*this,Export,DollarExport,GrossDollars);
                B.Output=GrossDollars;
                B.Status=FString::Printf(TEXT("交船创汇 +$%s"),*Cash(GrossDollars*10));
            }
            else B.Status=TEXT("船坞作业中");
        }
    }
    for(auto& B:L.Places)if(B.Kind==Phosphate&&B.Online&&B.Hours<=0&&B.Delivered>=420*B.Level){B.Online=false;B.Jobs=0;B.Status=TEXT("矿脉已采空");} // whoever buys it finds it empty
    // What is made travels to the warehouse first. A works that runs later in the day can only use what has arrived.
    for(auto& B:L.Places)
    {
        if(!B.Ready()||!Makes(B.Kind)||H!=RunHour(B.Kind))continue;
        const auto R=PlanRun(*this,L,B,true);B.Output=0;
        switch(R.Hold)
        {
        case EHold::None:break;
        case EHold::Staff:B.Status=TEXT("缺人");continue;
        case EHold::Power:B.Status=TEXT("缺电");continue;
        case EHold::Water:B.Status=TEXT("缺水");continue;
        case EHold::Wind:B.Status=TEXT("大风停航");continue;
        case EHold::Dirty:B.Status=TEXT("水质过差");continue;
        case EHold::Road:B.Status=TEXT("道路不通");continue;
        case EHold::Room:B.Status=FString(Goods[R.Item].Label)+TEXT("已满仓");continue;
        case EHold::Stock:
            B.Status=FString(TEXT("缺"))+Goods[R.Lack].Label;L.Pressure[R.Lack]=FMath::Min(40,L.Pressure[R.Lack]+4);
            Emit(EHappen::ProductionStuck,R.Lack,0,B.Id,B.Cell,L.Id);continue;
        default:continue;
        }
        const auto* Depot=L.ById(R.Depot);if(!Depot)continue;
        const FIntPoint Origin=G.Approach(B.Cell,Depot->Cell);auto Way=G.Path(Origin,G.Approach(Depot->Cell,B.Cell));Way.Insert(Origin,0);
        const int Qty=R.Qty();
        if(R.Recipe>=0)
        {
            const auto& Q=Recipes[R.Recipe];if(R.Ordered){SpendDollars(*this,DollarGoods,R.Ordered);if(B.Private())Spend(*this,B.Id,AtHome(*this,R.Ordered));}double From=0;
            for(auto [Item,Each]:{TPair<int,int>(Q.A,Q.NA),TPair<int,int>(Q.B,Q.NB)})if(Item>=0){const int Used=Each*R.Runs,Own=FMath::Min(Used,L.Stocks[Item]);L.Stocks[Item]-=Own;S.Trade.Came[Item]+=Used-Own;From+=Own*FarmGate(*this,Item);Buyout(*this,Item,Own);}
            if(const int Fee=FMath::RoundToInt32(From);Fee&&B.Private()){Spend(*this,B.Id,Fee);Change(Sales,Fee);}
        }
        // The state's store buys whatever a private place turns out and sees to it that a ship takes it.
        if(B.Private()){const int Worth=FMath::RoundToInt32(FarmGate(*this,R.Item)*Qty);Spend(*this,B.Id,R.Fee*R.Runs+R.Travel);Earn(*this,B.Id,Worth);Consign(*this,R.Item,Qty);}
        else{if(R.Fee)Change(Costs,-R.Fee*R.Runs);Change(Freight,-(R.Travel+(B.Route<0?4:0)));}
        auto& C=S.Cargo.AddDefaulted_GetRef();
        C.From=C.To=L.Id;C.Depot=Depot->Id;C.Qty=Qty;C.Item=R.Item;C.Tick=C.MaxTicks=R.Travel;C.Path=MoveTemp(Way);
        B.Output=Qty;L.LastProduced+=Qty;
        B.Status=FString::Printf(TEXT("%s ×%d  %d 小时后入库"),Goods[R.Item].Label,Qty,R.Travel);
        S.TotalBatches+=R.Runs;
        Emit(EHappen::ProductionDone,R.Item,Qty,B.Id,B.Cell,L.Id);
        // Phosphate deposits are finite: once mined out, the pit closes and leaves barren rock behind.
        if(B.Kind==Phosphate)
        {
            B.Delivered+=Qty;
            if(B.Delivered>=420*B.Level)
            {
                ForCells(B,[&](FIntPoint Cell0){L.Spoiled.AddUnique(Cell0);});
                B.Online=false;B.Jobs=0;B.Status=TEXT("矿脉已采空");
                Log(FString::Printf(TEXT("%s磷矿采空荒废"),Isle[L.Id]),true);
                Print(*this,Harbor::Warn,72,FString::Printf(TEXT("%s一处磷矿矿脉枯竭关停，采空区无法再行耕种。"),Isle[L.Id]),false);
                Assign(L);Schedule(L);
            }
        }
    }
}
void FSim::ProcessCargo()
{
    for(int i=S.Cargo.Num()-1;i>=0;--i)
    {
        auto& C=S.Cargo[i];
        const bool BySea=C.From!=C.To;
        auto& L=S.Lands[C.To];
        if(BySea&&S.Weather==Gale&&S.Lands[C.From].Built(Beacon)==0&&S.Resilience==0)continue;
        if(C.Tick>1){--C.Tick;continue;}
        if(L.StockTotal()+C.Qty>L.StockCap())continue;
        L.Stocks[C.Item]+=C.Qty;
        S.Discoveries[C.Item]=1;
        if(BySea)
        {
            S.TotalShipped+=C.Qty;
            CommissionProgress(ETICommissionKind::SeaLogistics,L.Id,C.Qty);
            RecordCommunityUse(ECommunityUse::SeaArrival,L.Id,C.Qty,C.Item);
            Log(FString::Printf(TEXT("%s到货  %s ×%d"),Isle[L.Id],Goods[C.Item].Label,C.Qty));
        }
        else
        {
            if(auto* B=L.ById(C.Depot))B->Delivered+=C.Qty;
            if(C.Item>=Flour&&C.Item<=Preserve)CommissionProgress(ETICommissionKind::FactoryDelivery,L.Id,C.Qty);
            if(C.Item>=Flour&&C.Item<=Preserve)RecordCommunityUse(ECommunityUse::FactoryDelivery,L.Id,C.Qty,C.Item);
        }
        const int Item=C.Item,Quantity=C.Qty,Port=L.Id;
        S.Cargo.RemoveAt(i);
        Emit(BySea?EHappen::ShipArrived:EHappen::CargoArrived,Item,Quantity,0,L.Dock,Port);
    }
}
// What people eat at home. First what the country makes itself, a crate feeds four. The rest comes by ship and is paid in dollars.
void FSim::Retail(FTILand& L)
{
    // The table follows the store: whatever lies there in piles gets eaten first, three things at a time.
    TArray<int> Larder;for(int I:{Fish,CannedFish,Coconuts,Carrot,Tomato,Egg,Milk,Crab,Melon,Berry,Pumpkin,Grain,Flour,Cheese,Preserve})if(L.Stocks[I]>L.Reserve[I])Larder.Add(I);
    Larder.StableSort([&](int A,int B){return L.Stocks[A]-L.Reserve[A]>L.Stocks[B]-L.Reserve[B];});
    int Slots=10+L.Total(Market)*18+L.Total(Bazaar)*60+L.Total(Mall)*70+L.Total(Bakery)*8,Left[CountItems]={};
    for(auto& B:L.Places)if(B.Kind==Bakery||B.Kind==Cafe||B.Kind==Bazaar)B.Customer=0;
    L.FoodSold=0;auto& Q=S.Treasury;const double Level=Q.Prices*.001;
    const int Many=L.People.Num(),Offset=Many?S.Day%Many:0,Tariff=TaxOf(*this,TaxCustoms);
    const double AbroadEach=.4*WorldPrice(*this,Grain)/FMath::Max(1.,Goods[Grain].Price*1.25); // tens of dollars for a day's food
    const int MealHere=FMath::Max(1,FMath::RoundToInt32(4*Level)),MealAbroad=FMath::Max(1,FMath::RoundToInt32(3.4*Level*(1.+Tariff*.01)*Q.Course/800.*WorldFactor(*this,Grain)));
    // Cheap duty-free imports under a strong currency compete directly with domestic farms; tariffs and depreciation shield local produce.
    const int ImportPull=MealAbroad<MealHere?FMath::Clamp((MealHere-MealAbroad)*100/FMath::Max(1,MealHere),0,50):0;
    int Own=0,Shipped=0;
    for(int N=0;N<Many;++N)
    {
        auto& P=L.People[(N+Offset)%Many];
        if(P.Hunger>=72)continue;                      // has eaten out
        if(Slots<=0)break;
        const bool PreferImport=ImportPull>0&&((N*13+S.Day*7)%100)<ImportPull&&(Shipped+1)*AbroadEach+150.<=Q.Reserves;
        int Item=-1;
        if(!PreferImport)for(int K=0;K<Larder.Num()&&Item<0;++K){const int I=Larder[(K+(K<3?N%FMath::Min(3,Larder.Num()):0))%Larder.Num()];if(Left[I]>0||L.Stocks[I]>L.Reserve[I])Item=I;}
        int Pay=MealHere;
        if(Item>=0){if(!Left[Item]){--L.Stocks[Item];Left[Item]=4;Buyout(*this,Item,1);}--Left[Item];++Own;}
        else if((Shipped+1)*AbroadEach<=Q.Reserves){++Shipped;Pay=MealAbroad;}
        else if(PreferImport)
        {
            for(int K=0;K<Larder.Num()&&Item<0;++K){const int I=Larder[(K+(K<3?N%FMath::Min(3,Larder.Num()):0))%Larder.Num()];if(Left[I]>0||L.Stocks[I]>L.Reserve[I])Item=I;}
            if(Item>=0){if(!Left[Item]){--L.Stocks[Item];Left[Item]=4;Buyout(*this,Item,1);}--Left[Item];++Own;}
            else {L.Pressure[Bread]=FMath::Min(40,L.Pressure[Bread]+2);continue;}
        }
        else {L.Pressure[Bread]=FMath::Min(40,L.Pressure[Bread]+2);continue;}
        // Children and whoever has nothing left eat at the cost of the family, or of nobody.
        FTIPerson* Purse=&P;if(P.Age<18)if(auto* Parent=L.Person(P.Parent))Purse=Parent;
        const int Paid=FMath::Min(Purse->Balance,Pay);Purse->Balance-=Paid;Change(Sales,Paid);
        P.Hunger=FMath::Min(100,P.Hunger+46);--Slots;++L.FoodSold;
        if(auto* M=L.ById(L.Nearest(Market,Cell(P.Position))))M->Customer++;
    }
    if(Shipped)
    {
        const int Dollars=FMath::Max(1,FMath::RoundToInt32(Shipped*AbroadEach));SpendDollars(*this,DollarFood,Dollars);
        Q.Consumed+=Shipped*3;S.Trade.Came[Grain]+=FMath::DivideAndRoundUp(Shipped,4);
    }
    S.Trade.OwnMeals+=Own;S.Trade.ShippedMeals+=Shipped;
    // Phones, shoes, rice cookers: higher interest rates and tariffs encourage saving over imported splurges.
    const double Propensity=FMath::Clamp(1.-(Q.Rate-5)*.026-(Tariff-10)*.005,.52,1.18);
    int Shelf=6+L.Total(Market)*14+L.Total(Bazaar)*12+L.Total(Mall)*120,Spent=0;const int Most=FMath::Max(2,FMath::RoundToInt32(16*Level*Propensity));
    for(int N=0;N<Many&&Shelf>0;++N)
    {
        auto& P=L.People[(N*7+Offset)%Many];if(!P.Adult()||P.Balance<70)continue;
        const int Buy=FMath::RoundToInt32(FMath::Min(Most+P.Balance/22,(P.Balance-50)/9)*Propensity);if(Buy<2)continue;
        P.Balance-=Buy;P.Mood=FMath::Min(100,P.Mood+1);Spent+=Buy;--Shelf;
    }
    if(const int Dollars=FMath::Min(FMath::Max(0,Q.Reserves),FMath::RoundToInt32(Spent*.6/CourseOf(*this)));Spent)
    {
        int Heads=0,Own1=0;for(const auto& B:L.Places)if((B.Kind==Market||B.Kind==Bazaar||B.Kind==Mall)&&B.Ready()){++Heads;Own1+=B.Private();}
        const int Private=Heads?Spent*Own1/Heads:0;if(Private)for(const auto& B:L.Places)if((B.Kind==Market||B.Kind==Bazaar||B.Kind==Mall)&&B.Ready()&&B.Private()){Earn(*this,B.Id,Private/Own1);Spend(*this,B.Id,Private/Own1*6/10);}
        S.Today.Made+=Private;if(Spent>Private)Change(Sales,Spent-Private);SpendDollars(*this,DollarGoods,Dollars);Q.Consumed+=Spent*6/10;
    }
}
void FSim::Tours(FTILand& L){PlanBoats(*this,L);}
// What an evening costs and brings on one island. The forecast on the budget page and the books both read this.
FBill BillOf(const FSim& G,const FTILand& L)
{
    FBill E;const auto& S=G.S;double Keep=0;
    for(int Id=0;Id<CommunityProjectCount;++Id)if(G.HasCommunityProject(Id)&&CommunityProjectDefinition(Id)->Island==L.Id)Keep+=CommunityProjectDefinition(Id)->Maintenance;
    static const double Purse[3]={.75,1.,1.35};
    for(const auto& B:L.Places)if(B.Ready())
    {
        Keep+=B.CostPerDay()*BudgetFactor(G,B.Kind)*Purse[FMath::Clamp(B.Budget,0,2)];
        E.Experts+=B.Experts;
    }
    if(L.Policy==Green)Keep+=22;
    if(L.Policy==Tourist)Keep+=30;
    if(L.Policy==Trade)Keep+=25;
    Keep*=S.Difficulty==0?.75:S.Difficulty==2?1.4:1.;
    E.Upkeep=FMath::RoundToInt32(Keep*S.Treasury.Prices*.001*FMath::Clamp(1.-G.Bonus(EBonus::UpkeepCut,-1,L.Id),.3,1.));
    for(const auto& F:S.Economy.Firms)if(F.Island==L.Id)if(const auto* B=L.ById(F.Place);B&&B->Hours==0){E.Ground+=GroundTax(G,L,*B);E.Trade+=F.Past.Num()?FMath::Max(0,F.Past[0])*TaxOf(G,TaxTrade)/100:0;}
    for(const auto& R:L.People)
    {
        const auto* Job=R.Work?L.ById(R.Work):nullptr;int Gross=Job?R.Wage:0;
        if(Gross&&Sells(Job->Kind)&&!Lodging(Job->Kind))if(const auto* Shop=ShopOf(S,*Job);Shop&&Shop->Shift==ShiftAll)Gross=Gross*3/2;
        if(Gross>0){if(Job->Private())E.Paid.FindOrAdd(Job->Id)+=Gross;else E.Wages+=Gross;}
        const int Levy=Gross*TaxOf(G,TaxIncome)/100;E.Income+=Levy;
        const int Rent=FMath::Clamp(R.Balance+Gross-Levy,0,RentOf(L,R));const auto* House=R.Owner?nullptr:L.ById(R.Home);
        if(House&&House->Private())E.Homes.FindOrAdd(House->Id)+=Rent;else E.Rent+=Rent;
        E.People.Add({Gross-Levy-Rent});
    }
    return E;
}
void FSim::CostsToday(FTILand& L)
{
    const auto E=BillOf(*this,L);
    RecordCommunityUse(ECommunityUse::GuestNights,L.Id,L.Booking);
    for(int I=0;I<L.People.Num();++I)L.People[I].Balance=FMath::Max(0,L.People[I].Balance+E.People[I]);
    if(E.Upkeep)Change(Upkeep,-E.Upkeep);
    if(E.Wages)Change(Payroll,-E.Wages);
    if(E.Rent)Change(Lease,E.Rent);
    if(E.Income)Change(Taxes,E.Income);
    S.Economy.Output+=E.Wages+E.Rent;
    if(L.Id==0)
    {
        const auto& F=S.Today.Flow;
        const int StateSurplus=FMath::Max(0,(F[Sales]+F[Guests]+F[Export]+F[Transit]+F[Online]+F[Royalty]+F[Costs]+F[Purchases])/2);
        S.Economy.Output+=StateSurplus;
    }
    S.Economy.Works+=E.Upkeep/3;SettleFirms(*this,L,E);
    if(E.Experts)SpendDollars(*this,DollarExperts,E.Experts*8);
    // Our share of the tickets, and what everybody pays who comes ashore.
    const int Fees=TicketsTonight(*this,L.Id);
    if(Fees)Change(Guests,Fees);
    if(S.Weather==Gale&&S.Resilience==0&&!(L.Id==0&&S.Storm.Phase!=StormNone&&S.Storm.Lands==S.Day)) // a typhoon keeps its own books
    {
        int Bill=FMath::Max(0,50+L.People.Num()*2-20*L.Total(Grove)-30*L.Total(Beacon));
        if(Bill)Emit(EHappen::StormDamage,-1,Bill,0,FIntPoint(-99,-99),L.Id);
        if(Bill){Change(Events,-Bill);Log(FString::Printf(TEXT("%s大风维修  −%s"),Isle[L.Id],*Tide::Yuan(Bill)));}
    }
    if(L.Clean<30)Award(0,-2);
    else if(L.Happy()>=70&&L.Visitors>=4)Award(3);
    L.LastProduced=0;
}
int TicketsTonight(const FSim& G,int Island){return FMath::RoundToInt32(Book1(G.S,Island)*(2.+TaxOf(G,TaxVisitor)*.1)*FMath::Clamp(1.+G.Bonus(EBonus::VisitorSpend,-1,Island),.5,2.));}
int FSim::FreightFee(int Q)const{return FreightFee(Q,S.Local);}
int FSim::FreightFee(int Q,int Source)const
{
    int Base=8+Q*2;
    bool HasYard=false;for(const auto& L:S.Lands)if(L.Owned)for(const auto& B:L.Places)if(B.Kind==Shipyard&&B.Ready()&&B.Jobs>0)HasYard=true;
    if(HasYard)Base=FMath::Max(6,Base*85/100);
    return Source==2&&HasCommunityProject(4)?FMath::Max(6,Base*80/100):Base;
}
int FSim::Permit(int I)const{return I==1?3000:I==2?6000:0;}
bool FSim::Travel(int Target)
{
    if(Target==S.Local||Target<0||Target>=Islands)return Fail(TEXT("已在当前岛屿"));
    if(S.Insolvent)return Fail(TEXT("资金不足"));
    if(!S.Lands[Target].Owned)
    {
        if(!S.Lands[0].Built(Station))return Fail(TEXT("需轮渡码头"));
        if(!CanPay(Permit(Target)))return false;
        Change(Construction,-Permit(Target));Setup(Target);Tours(S.Lands[Target]);
        Award(60,5);
        Log(FString(TEXT("开发"))+Isle[Target],true);
    }
    FishingPending=false;FishingIsland=-1;
    S.Local=Target;
    auto& L=Here();
    S.Player=Pt(Map().Approach(L.Dock,{0,0}));
    ++SceneRevision;
    Report(FString(Isle[Target]));
    Emit(EHappen::Travelled,Target,0);
    return true;
}
bool FSim::Dispatch(int Source,int Target,int I,int N)
{
    if(!S.Lands.IsValidIndex(Source)||!S.Lands.IsValidIndex(Target)||Source==Target||!Storable(I)||N<1||N>120)return Fail(TEXT("无法发货"));
    auto& A=S.Lands[Source];auto& B=S.Lands[Target];
    if(!A.Owned||!B.Owned)return Fail(TEXT("未开发"));
    if(!A.Built(Station))return Fail(TEXT("需轮渡码头"));
    if(A.Stocks[I]<N)return Fail(TEXT("库存不足"));
    if(B.StockTotal()+Pending(S,Target)+N>B.StockCap())return Fail(TEXT("对方仓库已满"));
    int Fee=FreightFee(N,Source);
    if(!CanPay(Fee))return false;
    A.Stocks[I]-=N;Change(Freight,-Fee);
    FTICargo& C=S.Cargo.AddDefaulted_GetRef();C.From=Source;C.To=Target;C.Item=I;C.Qty=N;
    C.Tick=C.MaxTicks=4+FMath::Abs(Source-Target)+N/18;
    C.Path={A.Dock,B.Dock};
    Emit(EHappen::ShipLeft,I,N,Target,A.Dock,Source);
    Report(FString::Printf(TEXT("%d 小时后到达%s"),C.Tick,Isle[Target]));return true;
}
bool FSim::Route(int Target,int I,int N)
{
    auto& L=Here();
    if(!N){L.ShipTo=-1;L.ShipBatch=0;Report(TEXT("航线已取消"));return true;}
    if(!S.Lands.IsValidIndex(Target)||!S.Lands[Target].Owned||Target==L.Id||!Storable(I)||N<0||N>120||!L.Built(Station))return Fail(TEXT("需轮渡码头"));
    L.ShipTo=Target;L.ShipItem=I;L.ShipBatch=N;
    Report(TEXT("航线已设定"));return true;
}
}


