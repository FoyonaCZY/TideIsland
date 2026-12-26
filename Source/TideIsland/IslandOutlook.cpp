#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandTrade.h"
#include "IslandTransit.h"
#include "IslandTreasury.h"
#include "IslandEconomics.h"
#include "IslandShops.h"

namespace Tide
{
static int RecipeOf(int K){for(int I=0;I<RecipeCount;++I)if(Recipes[I].Kind==K)return I;return -1;}
static bool Grows(int K){return K==Farm||K==Greenhouse||K==Orchard||K==Fishery||K==Hive||YieldOf(K).Item>=0;}
bool Makes(int K){return Grows(K)||(RecipeOf(K)>=0&&!Sells(K));}
int RunHour(int K){return Grows(K)?9:K==Mill||K==Coop||K==Ranch||K==Loom?12:K==Cafe?17:15;}
int FarmYield(const FSim& G,const FTILand& L,int Kind,int Crop,int Day,int Air)
{
    const int I=FMath::Clamp(Crop,0,5),Term0=((Day-1)/SeasonDays)%4,Quarter=Term0==3?1:Term0;
    int N=(Kind==Greenhouse?8:5)+int(L.Id==1)*2+int(FavoredSeason[I]==Quarter)*2;
    N=I==Grain?N+2:I>=Cotton?N-2:N;
    if(Kind==Farm&&(Air==Heat||Quarter==3)&&I!=Carrot)
    {
        const bool Irrigated=Air==Heat&&Quarter!=3&&L.Id==1&&G.HasCommunityProject(3)&&L.Thirst==0;
        N=FMath::Max(2,Irrigated?N*5/6:N*2/3);
    }
    return N;
}
FRunPlan PlanRun(const FSim& G,const FTILand& L,const FTIPlace& B,bool Now)
{
    FRunPlan R;const auto& S=G.S;const int K=B.Kind;
    if(!Makes(K))return R;
    const FYield Plain=YieldOf(K);
    R.Hour=RunHour(K);R.Today=Now||S.Minute<R.Hour*60;
    const int Day=S.Day+int(!R.Today),Air=R.Today?S.Weather:G.Forecast(Day),Term0=((Day-1)/SeasonDays)%4,Quarter=Term0==3?1:Term0;
    if(K==Farm||K==Greenhouse){R.Item=FMath::Clamp(B.Crop,0,5);R.Each=FarmYield(G,L,K,B.Crop,Day,Air);R.Fee=Goods[GrainSeed+R.Item].Price*2;}
    else if(K==Orchard){R.Item=Berry;R.Each=4+int(L.Id==1)*2+int(Quarter==2)*3;if(Quarter==3)R.Each=FMath::Max(2,R.Each*2/3);}
    else if(K==Hive)
    {
        R.Item=Honey;R.Each=1;
        for(const auto& Other:L.Places)if((Other.Kind==Garden||Other.Kind==Orchard)&&Other.Ready()&&Range(Other.Cell,B.Cell)<=3)R.Each=FMath::Min(R.Each+1,4);
    }
    else if(K==Fishery){R.Item=(L.Id==2&&Day%3==0)?Crab:Fish;R.Each=FMath::Max(1,FMath::RoundToInt32((3.6+(L.Id==2?2.:0.))*CatchFactor(G)*(LawOn(G,LawReserve)?.8:1.)));}
    else if(Plain.Item>=0){R.Item=Plain.Item;R.Each=Plain.Qty+int(L.Id==1&&Plans[K].Group==2)*Plain.Qty/4;}
    else {R.Recipe=RecipeOf(K);R.Item=Recipes[R.Recipe].Out;R.Each=Recipes[R.Recipe].Qty;}
    R.Each+=int(G.Bonus(EBonus::ProductionExtra,B.Id,L.Id))+int(S.Machine>0&&R.Recipe>=0);
    if(!B.Owner)if(const double D=Drive(G);D<1.)R.Each=FMath::Max(1,FMath::RoundToInt32(R.Each*D));
    // A works runs two batches for every pair of hands. A field or a boat gives what it gives, less when hands are missing.
    const bool Works=Plans[K].Group==3&&!Sells(K)&&Plain.Item<0;const int Crew=FMath::Max(1,Plans[K].Jobs);
    auto Batches=[&](int Hands)
    {
        int Run=Works?Hands*2:FMath::Min(B.Level,FMath::DivideAndRoundUp(Hands,Crew));
        if(Works&&B.Budget!=1&&Run>0)Run=B.Budget?Run+FMath::Max(1,Run/4):FMath::Max(1,Run*3/4);
        return Run;
    };
    R.Most=Batches(Crew*B.Level);
    if(!Works&&!Sells(K))
    {
        const int Runs=Batches(B.Jobs);if(Runs&&B.Jobs<Runs*Crew)R.Each=FMath::Max(1,R.Each*B.Jobs/(Runs*Crew));
        if(B.Budget!=1)R.Each=FMath::Max(1,FMath::RoundToInt32(R.Each*(B.Budget?1.25:.75)));
    }
    if(B.Hours>0){R.Hold=EHold::Works;return R;}
    if(!B.Online||B.Soaked||Burning(G,B)){R.Hold=EHold::Closed;return R;}
    if(!B.Jobs){R.Hold=EHold::Staff;return R;}
    if((L.Demand>L.Power&&B.Priority<=1&&Plans[K].Group==3)||(L.Power<L.Demand&&K==Greenhouse)){R.Hold=EHold::Power;return R;}
    if(L.Thirst>4&&(K==Farm||K==Ranch||K==Greenhouse)&&Day%2==0){R.Hold=EHold::Water;return R;}
    if(K==Bottler&&L.Thirst>0){R.Hold=EHold::Water;return R;}
    if(K==PearlFarm&&S.Sea.Reef<40){R.Hold=EHold::Dirty;return R;}
    if(K==Fishery&&Air==Gale&&!L.Built(Beacon)){R.Hold=EHold::Wind;return R;}
    R.Runs=Batches(B.Jobs);
    int Per=0;
    if(R.Recipe>=0)
    {
        const auto& Q=Recipes[R.Recipe];Per=Q.NA+Q.NB;
        // Steel, timber or oil come by ship when the store has none, as long as there are dollars.
        auto Has=[&](int I){return L.Stocks[I]+(Fetched(I)?FMath::Min(9999,FMath::FloorToInt32(FMath::Max(0,S.Treasury.Reserves)*9./FMath::Max(1.,WorldPrice(G,I)))):0);};
        R.Runs=FMath::Min(R.Runs,Has(Q.A)/Q.NA);
        if(Q.B>=0)R.Runs=FMath::Min(R.Runs,Has(Q.B)/Q.NB);
        if(!R.Runs){R.Lack=Has(Q.A)<Q.NA?Q.A:Q.B;R.Hold=EHold::Stock;return R;}
    }
    const auto* Depot=L.ById(L.Nearest(Warehouse,B.Cell));
    if(!Depot)Depot=L.ById(L.Nearest(Hall,B.Cell));
    if(!Depot){R.Runs=0;R.Hold=EHold::Road;return R;}
    const auto& M=G.Maps[L.Id];int Cost=0;
    M.Path(M.Approach(B.Cell,Depot->Cell),M.Approach(Depot->Cell,B.Cell),&Cost);
    if(Cost<0){R.Runs=0;R.Hold=EHold::Road;return R;}
    R.Travel=FMath::Clamp(1+Cost/(L.Built(Stop)?155:105),1,6);
    if(L.Id==1&&G.HasCommunityProject(2))R.Travel=FMath::Max(1,R.Travel-1);
    int Coming=0,Same=0;for(const auto& C:S.Cargo)if(C.To==L.Id){Coming+=C.Qty;Same+=C.Item==R.Item?C.Qty:0;}
    if(R.Each>Per)R.Runs=FMath::Min(R.Runs,FMath::Max(0,L.StockCap()-L.StockTotal()-Coming)/(R.Each-Per));
    R.Runs=FMath::Min(R.Runs,FMath::Max(0,L.PileCap()-L.Stocks[R.Item]-Same)/R.Each);R.Depot=Depot->Id;
    if(R.Runs<=0){R.Runs=0;R.Hold=EHold::Room;}
    if(R.Recipe>=0)for(auto [Item,Each]:{TPair<int,int>(Recipes[R.Recipe].A,Recipes[R.Recipe].NA),TPair<int,int>(Recipes[R.Recipe].B,Recipes[R.Recipe].NB)})if(Item>=0)
        if(const int Short0=Each*R.Runs-L.Stocks[Item];Short0>0)R.Ordered+=FMath::Max(1,FMath::CeilToInt32(Short0*WorldPrice(G,Item)/10.));
    return R;
}
int Crews(const FSim& G,const FTILand& L){return 2+FMath::Min(4,L.People.Num()/14)+int(G.Bonus(EBonus::CrewHands,-1,L.Id));}
FSiteEnd DoneAt(const FSim& G,const FTILand& L,int Place)
{
    struct FSite {int Id,Hours;};
    TArray<FSite> Sites;
    for(int Priority=2;Priority>=0;--Priority)for(const auto& B:L.Places)if(B.Hours>0&&B.Priority==Priority)Sites.Add({B.Id,B.Hours});
    FSiteEnd End;End.Ahead=Sites.IndexOfByPredicate([&](const FSite& Site){return Site.Id==Place;});
    if(End.Ahead<0){End.Ahead=0;return End;}
    const int Hands=Crews(G,L);int Day=G.S.Day,Hour=G.S.Minute/60;
    // The crews move once an hour, from seven in the morning to eight in the evening.
    for(int Turn=0;Turn<20000;++Turn)
    {
        if(++Hour>Dusk/60){Hour=DayStart/60;++Day;continue;}
        if(Hour>20)continue;
        int Left=Hands;
        for(auto& Site:Sites)
        {
            if(Site.Hours<=0||Left<=0)continue;
            --Left;if(--Site.Hours==0&&Site.Id==Place){End.Day=Day;End.Hour=Hour;return End;}
        }
    }
    return End;
}
int RentOf(const FTILand& L,const FTIPerson& R)
{
    if(R.Age<18)return 0;
    const auto* H=L.ById(R.Home);
    if(R.Owner)return FMath::DivideAndRoundUp(L.LandTax,4);
    return H?FMath::Max(1,FMath::RoundToInt32(RentFor(L,*H))):0;
}
double RentFor(const FTILand& L,const FTIPlace& H)
{
    const double Class=H.Kind==Social?.4:H.Kind==Villa?3.:H.Kind==HighRise?1.1:H.Kind==Home?1.15:1.;
    return L.Value(H.Cell)*.032*Class*(H.Kind==Social?1.:L.Rents*.001);
}
int Nudge(int Kind)
{
    switch(Kind)
    {
    case Park:case Clinic:case School:case Fountain:return 16;
    case Recycle:case Workshop:case Cannery:return -28;
    case Garden:case Lamp:case Grove:return 5;
    case Market:case Stop:return 9;
    default:return 0;
    }
}
int WaterUse(const FSim& G,const FTIPlace& B)
{
    if(!B.Ready())return 0;
    int Use=0;const int K=B.Kind;
    if(K==Farm||K==Greenhouse||K==Ranch||K==Inn||K==Fountain)Use+=B.Level*2;
    if(K==Hotel||K==Hospital||K==Mall)Use+=B.Level*8;
    if(K==Bottler)Use+=B.Level*12;
    if(K==Overwater||K==SugarMill||K==CementWorks||K==FishCannery)Use+=B.Level*4;
    if(K==Greenhouse&&G.S.Season()==1)Use+=B.Level*2;
    return Use;
}
FEvening Tonight(const FSim& G)
{
    FEvening E;const auto& S=G.S;const auto Levy=LeviesTonight(G);
    for(const auto& L:S.Lands)if(L.Owned)
    {
        const auto Bill=BillOf(G,L);const int Parts=FMath::RoundToInt32(Bill.Upkeep*.3),Fees=TicketsTonight(G,L.Id),Kept=FMath::RoundToInt32(Fees*(100-S.Treasury.Surrender)*.01);
        E.Upkeep+=Bill.Upkeep-Parts;E.Wages+=Bill.Wages;E.Rent+=Bill.Rent+Bill.Income+Bill.Trade+Bill.Ground;E.Tickets+=Fees-Kept;E.Dollars+=Bill.Experts*8+Foreign(G,Parts-Kept);
    }
    E.Rent+=Levy.Customs;E.Upkeep+=Levy.Public+Levy.Laws;E.Dollars+=FMath::RoundToInt32(Levy.Fuel*WorldPrice(G,Fuel)/10.);
    if(S.Debt>0&&!S.Grace)E.Interest=G.InterestDue();
    return E;
}
TArray<FUser> UsersOf(const FSim& G,const FTILand& L,int Item)
{
    TArray<FUser> Out;const auto& S=G.S;
    auto Add=[&](EUser Who,int Kind,int Made,int Qty,int Id,bool Here){FUser U;U.Who=Who;U.Kind=Kind;U.Out=Made;U.Qty=Qty;U.Id=Id;U.Here=Here;Out.Add(U);};
    if(L.Id==S.Local)for(int I=0;I<S.Orders.Num();++I)if(S.Orders[I].Good==Item)Add(EUser::Order,-1,-1,S.Orders[I].Qty,I,true);
    for(const auto& R:L.People)if(R.ActiveStoryId>0)if(const auto* Story=PersonalStoryFor(R);Story&&Story->Id==R.ActiveStoryId&&Story->Item==Item)Add(EUser::Favour,-1,-1,Story->Quantity,R.Id,true);
    for(const auto& Project:S.CommunityProjects)
    {
        const auto* Definition=CommunityProjectDefinition(Project.Id);const auto* Phase=CommunityProjectPhase(Project);
        if(!Definition||!Phase||Definition->Island!=L.Id||G.CommunityProjectState(Project.Id)!=ECommunityProjectState::Supplies)continue;
        const int Qty=(Phase->ItemA==Item?Phase->QuantityA:0)+(Phase->ItemB==Item?Phase->QuantityB:0);if(Qty)Add(EUser::Project,-1,-1,Qty,Project.Id,true);
    }
    for(int I=0;I<RecipeCount;++I)
    {
        const auto& R=Recipes[I];const int Each=(R.A==Item?R.NA:0)+(R.B==Item?R.NB:0);if(!Each)continue;
        // A building makes the first thing on its list, the others are for cooking by hand.
        bool First=true;for(int K=0;K<I;++K)First&=Recipes[K].Kind!=R.Kind;if(!First)continue;
        int Runs=0;bool Stands=false;for(const auto& B:L.Places)if(B.Kind==R.Kind&&B.Ready()){Stands=true;if(B.Online)Runs+=PlanRun(G,L,B).Most;}
        Add(EUser::Recipe,R.Kind,R.Out,Runs*Each,0,Stands);
    }
    for(int P=0;P<ProductCount;++P)
    {
        const auto& Q=Products[P];const int Per=Q.ItemA==Item?Q.PerA:Q.ItemB==Item?Q.PerB:0;if(Per<=0)continue;
        bool Listed=false;int Sold=0;
        for(const auto& Shop:S.Market.Shops)if(Shop.Island==L.Id&&L.ById(Shop.Place))if(const int At=Shop.Menu.IndexOfByKey(P);At!=INDEX_NONE){Listed=true;Sold+=Shop.Sold.IsValidIndex(At)?Shop.Sold[At]:0;}
        Add(EUser::Counter,Q.Kind,P,Listed?FMath::Max(1,FMath::DivideAndRoundUp(Sold,Per)):0,0,Listed);
    }
    if(Item==Timber||Item==Rock)Add(EUser::Site,-1,-1,Item==Timber?20:12,0,true);
    for(const auto& R:L.People)if(R.Wish==Item&&R.GiftDay!=S.Day)Add(EUser::Wish,-1,-1,1,R.Id,true);
    return Out;
}
int KeepBack(const FSim& G,const FTILand& L,int Item)
{
    int Keep=L.Reserve.IsValidIndex(Item)?L.Reserve[Item]:0,Wishes=0;
    for(const auto& U:UsersOf(G,L,Item))
        if(U.Who==EUser::Wish)++Wishes;else if(U.Who==EUser::Recipe)Keep+=U.Here?U.Qty*3:0;else if(U.Who==EUser::Counter)Keep+=U.Here?U.Qty*3+2:0;else Keep+=U.Qty;
    return Keep+FMath::Min(3,Wishes);
}
FRubbish RubbishToday(const FSim& G,const FTILand& L)
{
    FRubbish R;R.Residents=L.People.Num();R.Guests=L.Visitors*3/2;R.Taken=60;
    for(const auto& B:L.Places)if(B.Ready())
    {
        R.Works+=Plans[B.Kind].Group==3?12:0;
        const int Slots=B.JobSlots();const double Hands=Slots?double(B.Jobs)/Slots:1.;R.Taken+=FMath::RoundToInt32((B.Kind==Recycle?84:B.Kind==Sewage?360:0)*B.Level*Hands*BudgetOf(G,BudgetWorks)*.01);
    }
    R.Made=(R.Residents+R.Guests+R.Works)*(LawOn(G,LawPlastic)?3:4)/4;return R;
}
}
