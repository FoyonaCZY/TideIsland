#include "IslandEconomics.h"
#include "IslandSim.h"
#include "IslandPolitics.h"
#include "IslandTreasury.h"
#include "IslandPerks.h"

namespace Tide
{
void FMap::Rebuild(const FTILand& L, int Day, bool Fresh)
{
    if (Fresh || Shore.Num()!=Size || Shaped!=LandStamp(L.Id))
    {
        Shaped=LandStamp(L.Id);Shore.Init(0,Size);
        for(int i=0;i<Size;++i) Shore[i]=Inside(Coords(i)) && Coast(L.Id,Pt(Coords(i)))>0.40;
    }
    Land=Shore;static uint32 Draws=0;Drawn=++Draws;
    Flows.Reset();
    Solid.Init(0,Size);
    Cost.Init(24,Size);
    Distance.Init(-1,Size);
    Links.Init(0,Size);
    TArray<int> Queue;
    for (const auto& B:L.Places)
    {
        if(!Inside(B.Cell))continue;
        int i=Id(B.Cell);
        ForCells(B,[&](FIntPoint C){if(Inside(C))Solid[Id(C)]=!OpenTile(B.Kind);});
        if(B.Kind==Pier&&B.Ready())Land[i]=1;
        if(IsRoad(B.Kind)&&B.Ready())
        {
            Cost[i]=B.Level>=2?6:9;
            if(B.Protected)
            {
                Links[i]=1;
                Distance[i]=0;
                Queue.Add(i);
            }
        }
    }
    for(auto& N:L.Nodes) if(N.RestUntil<=Day&&(N.Kind==Tree||N.Kind==Boulder||N.Kind==Vista)) Solid[Id(N.Cell)]=1;
    for(int j=0;j<Queue.Num();++j)
    {
        int i=Queue[j];
        for(auto delta:Cardinal)
        {
            const FIntPoint Neighbour=Coords(i)+delta;
            if(!Inside(Neighbour))continue;
            int n=Id(Neighbour);
            if(!Links[n]&&Cost[n]<=9){Links[n]=1;Distance[n]=Distance[i]+1;Queue.Add(n);}
        }
    }
    Components.Init(-1,Size);
    int Component=0;
    for(int Start=0;Start<Size;++Start)
    {
        if(Components[Start]>=0||!Walk(Coords(Start)))continue;
        Queue.Reset();Queue.Add(Start);Components[Start]=Component;
        for(int Head=0;Head<Queue.Num();++Head)for(auto Delta:Cardinal)
        {
            const FIntPoint Neighbour=Coords(Queue[Head])+Delta;
            if(!Walk(Neighbour))continue;
            const int Index=Id(Neighbour);
            if(Components[Index]>=0)continue;
            Components[Index]=Component;Queue.Add(Index);
        }
        ++Component;
    }
}
const TArray<uint16>& FMap::Flow(FIntPoint Goal)const
{
    const int Key=Inside(Goal)?Id(Goal):Id({0,0});
    if(const auto* Known=Flows.Find(Key))return **Known;
    auto Field=MakeShared<TArray<uint16>>();Field->Init(MAX_uint16,Size);
    struct FNode {int G,Key;bool operator<(const FNode& O)const{return G==O.G?Key<O.Key:G<O.G;}};
    TArray<FNode> Open;(*Field)[Key]=0;Open.HeapPush({0,Key});
    while(!Open.IsEmpty())
    {
        FNode Node;Open.HeapPop(Node,EAllowShrinking::No);
        if(Node.G!=(*Field)[Node.Key])continue;
        const int Next=Node.G+Cost[Node.Key];
        for(const auto& Step:Cardinal)
        {
            const FIntPoint P=Coords(Node.Key)+Step;
            if(!Walk(P)||Next>=(*Field)[Id(P)])continue;
            (*Field)[Id(P)]=uint16(FMath::Min(Next,60000));Open.HeapPush({FMath::Min(Next,60000),Id(P)});
        }
    }
    Flows.Add(Key,Field);
    return *Flows.FindChecked(Key);
}
FIntPoint FMap::Approach(FIntPoint Target,FIntPoint Origin) const
{
    if(!Inside(Target))return Origin;
    if(Walk(Target))return Target;
    if(!Inside(Origin))Origin=FIntPoint::ZeroValue;
    TSet<int32> Reachable;
    const bool HasComponents=Components.Num()==Size;
    if(HasComponents)
    {
        if(Walk(Origin))Reachable.Add(Components[Id(Origin)]);
        else for(int X=-3;X<=3;++X)for(int Y=-3;Y<=3;++Y)
        {
            const FIntPoint Neighbour=Origin+FIntPoint(X,Y);
            if(Walk(Neighbour))Reachable.Add(Components[Id(Neighbour)]);
        }
        if(Reachable.IsEmpty())return Origin;
    }
    FIntPoint Best=Origin;
    int Min=INT_MAX;
    for(int r=1;r<=3&&Min==INT_MAX;r++)
    {
        for(int dx=-r;dx<=r;dx++)for(int dy=-r;dy<=r;dy++)
        {
            FIntPoint P=Target+FIntPoint(dx,dy);
            if(!Walk(P))continue;
            if(HasComponents&&!Reachable.Contains(Components[Id(P)]))continue;
            int n=Range(P,Target)*60+Cost[Id(P)]+Range(P,Origin)*2;
            if(n<Min){Min=n;Best=P;}
        }
    }
    return Best;
}
bool FMap::Stand(FVector2D P)const
{
    FIntPoint C=Cell(P);
    if(!Inside(C)||!Land[Id(C)])return false;
    if(!Solid[Id(C)])return true;
    FVector2D Rel=P-Pt(C);
    return FMath::Max(FMath::Abs(Rel.X),FMath::Abs(Rel.Y))>.46;
}
TArray<FIntPoint> FMap::Path(FIntPoint A,FIntPoint B,int* OutCost) const
{
    TArray<FIntPoint> Result;
    if(OutCost)*OutCost=-1;
    if(!Inside(A)||!Inside(B)||!Land[Id(A)])return Result;
    const FIntPoint Requested=B;
    B=Approach(B,A);
    // Approach keeps the origin as its fallback. That fallback is not an
    // arrival when the requested shore or building has no nearby land.
    if(!Walk(B)||FMath::Max(FMath::Abs(B.X-Requested.X),FMath::Abs(B.Y-Requested.Y))>3)return Result;
    if(A==B){if(OutCost)*OutCost=0;return Result;}
    struct FCandidate { int Key,F,G; bool operator<(const FCandidate& R) const {return F==R.F?Key<R.Key:F<R.F;} };
    TArray<FCandidate> Open;
    int Best[Size],Prev[Size];
    FMemory::Memset(Best,0x3f,sizeof(Best));
    int StartIndex=Id(A);
    int End=Id(B);
    Best[StartIndex]=0;
    Open.HeapPush(FCandidate{Id(A),0,0});
    while(!Open.IsEmpty())
    {
        FCandidate Cur;
        Open.HeapPop(Cur,EAllowShrinking::No);
        if(Cur.G!=Best[Cur.Key])continue;
        if(Cur.Key==End)
        {
            if(OutCost)*OutCost=Cur.G;
            for(int t=End;t!=StartIndex;t=Prev[t])Result.Add(Coords(t));
            for(int i=0;i<Result.Num()/2;++i)Result.Swap(i,Result.Num()-1-i);
            break;
        }
        for(auto delta:Cardinal)
        {
            FIntPoint P=Coords(Cur.Key)+delta;
            if(!Walk(P))continue;
            int i=Id(P);
            int New=Cur.G+Cost[i];
            if(New>=Best[i])continue;
            Best[i]=New;
            Prev[i]=Cur.Key;
            Open.HeapPush(FCandidate{i,New+Range(P,B)*6,New});
        }
    }
    return Result;
}

// Everything that changes the ground of an island: filled sea, level lots for large buildings, decks above the water.
static void Shape(const FTILand& L)
{
    TArray<FEarthwork> Works;const FVector2D Half(.5,.5);
    for(const FIntPoint& P:L.Filled)Works.Add({Pt(P)-Half,Pt(P)+Half,EWork::Fill,0});
    for(const auto& B:L.Places)
    {
        const int Site=Plans[B.Kind].Site;
        if(B.Kind==Pier||Site==OnWater){if(B.Kind!=Landfill&&B.Kind!=Mangrove)Works.Add({Pt(B.Cell)-Half,Pt(B.Cell)+Half,EWork::Deck,DeckZ});continue;}
        if(!Large(B.Kind))continue;
        FBox2D Dry(ForceInit),All(ForceInit);
        ForCells(B,[&](FIntPoint P){All+=Pt(P)-Half;All+=Pt(P)+Half;if(!B.Wet.Contains(P)){Dry+=Pt(P)-Half;Dry+=Pt(P)+Half;}});
        if(Site==OnAny)for(const FIntPoint& P:B.Wet)Works.Add({Pt(P)-Half,Pt(P)+Half,EWork::Fill,0});
        const FBox2D& Flat=Site==OnQuay&&Dry.bIsValid?Dry:All;Works.Add({Flat.Min,Flat.Max,EWork::Level,double(B.Height)});
    }
    ShapeLand(L.Id,MoveTemp(Works));
}
void FSim::Rebuild(FTILand& L,bool Terrain)
{
    Shape(L);
    FMap& G=Maps[L.Id];
    G.Rebuild(L,S.Day,Terrain);
    for(auto& B:L.Places)
    {
        int Best=INT_MAX;
        ForCells(B,[&](FIntPoint P)
        {
            if(G.Linked(P))Best=FMath::Min(Best,G.Distance[FMap::Id(P)]);
            for(auto d:Cardinal)if(G.Linked(P+d))Best=FMath::Min(Best,G.Distance[FMap::Id(P+d)]);
        });
        B.Route=Best==INT_MAX?-1:Best;
    }
    ++Revision;
}
void FSim::SetDown(const FTILand& L,FTIPlace& B)
{
    // Which of its cells were sea, and how high it stands, is decided once. Afterwards the land around it follows.
    B.Wet.Reset();B.Height=int(DeckZ);if(!Large(B.Kind))return;
    double Sum=0;int Count=0;
    ForCells(B,[&](FIntPoint P){if(Coast(L.Id,Pt(P))<.65)B.Wet.Add(P);else{Sum+=Ground(L.Id,Pt(P));++Count;}});
    if(Plans[B.Kind].Site!=OnQuay)B.Height=FMath::RoundToInt32(FMath::Clamp(Count?Sum/Count:78.,72.,420.));
}
FTIPlace& FSim::Add(FTILand& L,int K,FIntPoint P,int Style,int Turn,bool BuiltIn)
{
    auto& B=L.Places.AddDefaulted_GetRef();
    B.Id=S.Next++;
    B.Kind=K;
    B.Cell=P;
    B.Turn=Turn;
    B.Style=Style;
    B.Protected=BuiltIn;
    B.PricePaid=BuiltIn?0:Plans[K].Cost;
    B.BuyDay=S.Day;
    if(K==Farm||K==Greenhouse)B.Crop=S.SelectedSeed;
    SetDown(L,B);
    return B;
}
void FSim::Setup(int Island)
{
    auto& L=S.Lands[Island];
    L=FTILand();
    L.Id=Island; L.Owned=true;
    L.ProjectStorageBonus=CommunityStorage(Island);
    L.Stocks.Init(0,CountItems);
    L.Pressure.Init(0,CountItems);
    L.Prices.Init(0,CountItems);
    L.Reserve.Init(0,CountItems);
    L.Stocks[Grain]=14;L.Stocks[Coconuts]=42;L.Stocks[Carrot]=6;L.Stocks[Fish]=4;
    L.Reserve[Grain]=3;
    auto Place=[&](int K,int X,int Y,int Turn=0,int Style=0)->FTIPlace&
    {
        return Add(L,K,{X,Y},Style,Turn,true);
    };
    int X=-1;
    while(Coast(Island,Pt({X-1,2}))>0.62)--X;
    L.Dock=FIntPoint(X,2);
    for(int n=X+1;n<=6;n++)Place(Road,n,2);
    for(int n=-5;n<=6;n++) if(n!=2) Place(Road,0,n);
    for(int n=-4;n<=5;n++) if(n!=2) Place(Road,4,n);
    for(int n=1;n<=3;n++)Place(Road,n,-3);
    for(int n=1;n<=3;n++)Place(Road,n,5);
    if(Island==0)
    {
        // A country of eight houses: one street, the government in a bungalow, a shop, a boat, and empty lots all the way up from the pier.
        Place(Pier,X,2);
        Place(Hall,2,1,0,4);
        Place(Market,1,1,0,4);
        Place(Home,1,-1,0,0);
        Place(Home,1,6,0,2);
        Place(Home,3,4,1,1);
        Place(Home,5,-2,0,4);
        Place(Home,3,-2,2,3);
        Place(Home,5,1,0,1);
        Place(Home,-1,-2,2,0);
        Place(Home,1,4,2,3);
        Place(Warehouse,-3,3,2,1);
        Place(Fishery,X+1,3,0,0);
        Place(Park,3,0,0,2);
        Place(Fountain,0,7);
        Place(Garden,2,-1);
        Place(FlagPole,3,1);
        Place(Lamp,-1,5);
        Place(Lamp,1,-4);
        Place(Lamp,4,6);
        Place(Well,5,4,0,0);
        Place(CoconutGrove,-1,3,3,0);
        Place(CoconutGrove,-2,3,3,0);
        Place(Farm,5,-4,0,1);
    }
    else
    {
        Place(Station,X,2,0,Island);
        Place(Hall,2,1,0,Island);
        Place(Market,1,1,0,Island);
        Place(Home,1,-2,0,Island);
        Place(Home,3,3,1,Island);
        Place(Home,5,1,0,Island);
        Place(Warehouse,1,3,0,Island);
        Place(Island==1?Farm:Fishery,Island==1?5:X+1,Island==1?-3:3,0,Island);
        Place(Island==1?Orchard:Camp,3,-2,0,Island);
    }
    auto NodeAt=[&](int K,FIntPoint P,int V)
    {
        if(L.At(P)||L.Node(P)||Coast(Island,Pt(P))<.55||P==FIntPoint(0,0))return;
        auto& N=L.Nodes.AddDefaulted_GetRef();
        N.Kind=K;N.Cell=P;N.Variant=V;
    };
    NodeAt(Pool,{X,1},1);
    NodeAt(TidePool,{X-1,0},0);
    NodeAt(TidePool,{X,-1},1);
    NodeAt(Tree,{-2,0},4);
    NodeAt(Tree,{1,-5},1);
    NodeAt(Tree,{-2,4},2);
    NodeAt(Boulder,{-3,-2},3);
    NodeAt(Litter,{-2,7},1);
    NodeAt(Vista,{10,2},0);
    NodeAt(Vista,{6,-12},1);
    NodeAt(Vista,{5,11},2);
    FRandomStream R(812+Island*119);
    for(int i=-10;i<=26;i++)for(int j=-21;j<=21;j++)
    {
        FIntPoint P(i,j);
        double D=Coast(Island,Pt(P));
        if(D<.55 || (i>=-3&&i<=5&&j>=-5&&j<=6))continue;
        int n=R.RandRange(0,99);
        if(D<1.36)
        {
            if(n<15)NodeAt(Pool,P,n%5);
            else if(n<36)NodeAt(TidePool,P,n%4);
            else if(n<44)NodeAt(Litter,P,n%4);
        }
        else if(n<12+(i>10?11:0))NodeAt(Tree,P,R.RandRange(0,6));
        else if(n>=35&&n<41)NodeAt(Boulder,P,n%4);
        else if(n>=43&&n<47)NodeAt(Fruit,P,n%5);
        else if(n>96)NodeAt(Wildflower,P,n%3);
    }
    Rebuild(L,true);
    int population=Island?6:24;
    for(int i=0;i<population;i++)
    {
        for(auto& B:L.Places) if(IsHome(B.Kind)&&L.Occupants(B.Id)<B.Capacity())
        {
            AddImmigrant(L,B.Id,Island?20+Roll(29):(i==6||i==13?14:i==11||i==20?64:i==3?53:i==17?9:21+Roll(23)));
            break;
        }
    }
    if(!Island)
    {
        L.People[0].Partner=L.People[1].Id;
        L.People[1].Partner=L.People[0].Id;
        L.People[6].Parent=L.People[0].Id;
        for(int ParentIndex=0;ParentIndex<2;++ParentIndex)
        {
            auto& Parent=L.People[ParentIndex];
            const int BirthdayOffset=(S.Day-Parent.Born)%(SeasonDays*4);
            Parent.Age=ParentIndex==0?36:34;
            Parent.Born=S.Day-Parent.Age*SeasonDays*4-BirthdayOffset;
        }
        Swap(L.People[2].Home,L.People[6].Home);
        Swap(L.People[2].Position,L.People[6].Position);
        L.People[2].Destination=L.People[2].Home;
        L.People[6].Destination=L.People[6].Home;
        L.People[0].Wish=Coconuts; L.People[1].Wish=Fish; L.People[2].Wish=Berry;
    }
    Utilities(L);
    RefreshPrices(L);
    Assign(L);
    Schedule(L);
}

// Chapters done before a building can be put up. Everything not listed is there from the first day.
int OpensAfter(int Kind)
{
    switch(Kind)
    {
    case Farm:case Apt:case Clinic:case Recycle:case Park:case Solar:case OilMill:case Market:case Warehouse:case Coop:case Toilet:case Court:case School:return 1;
    case Inn:case Camp:case Beach:case Pier:case Kitchen:case Cafe:case JuiceBar:case GiftShop:case Bakery:case Station:case CaneField:case SugarMill:case Stop:case GasStation:case PhotoSign:case Orchard:case Hive:return 2;
    case Police:case FireHouse:case Assembly:case BankHouse:case Villa:case Hotel:case Barbecue:case SurfShop:case DiveShop:case Overwater:case Vending:case Mast:case Ranch:case Greenhouse:case PostOffice:case SeaWall:case Mangrove:case EbikeDock:case Beacon:return 3;
    case CargoPort:case FishCannery:case Bottler:case BoxYard:case Patrol:case Loom:case Workshop:case Mill:case Creamery:case Cannery:case ParcelStation:case Fountain:case Cinema:return 4;
    case Airport:case ControlTower:case HighRise:case Offices:case CableStation:case Desal:case Sewage:case CementWorks:case Embassy:case CentralBank:case Landfill:case Museum:return 5;
    case College:case Hospital:case CruisePier:case VanillaFarm:case PearlFarm:case Mall:case Casino:case TvStation:case Stadium:case Duck:return 6;
    case Capitol:case NationalMuseum:case Statue:case Shipyard:case DataCentre:return 7;
    case Phosphate:case LaunchPad:return 8;
    case Ferris:return 9;
    default:return 0; // the first morning: streets, homes, a well, something to sell
    }
}
int FSim::Locked(int Kind)const{return OpenAll||S.Chapter>=OpensAfter(Kind)?0:OpensAfter(Kind);}
constexpr int FillCost=90; // tens for a cell of sea under an airport
FQuote FSim::Quote(int K,FIntPoint P,bool Move,int Turn,int Self)const
{
    FQuote Q;
    const auto& L=Here();
    if(K<0||K>=CountKinds||K==Hall){Q.Issue=TEXT("请选择建筑");return Q;}
    const auto& Plan=Plans[K];
    if(const int Need=Move?0:Locked(K)){Q.Issue=FString::Printf(TEXT("目标 %d 解锁"),Need);return Q;}
    if(!Move&&K==Casino&&!LawOn(*this,LawCasino)){Q.Issue=TEXT("需颁布《赌场合法》");return Q;}
    if(!Move&&K==HighRise&&LawOn(*this,LawSkyline)){Q.Issue=TEXT("限高令禁止");return Q;}
    Q.Price=Plan.Cost;Q.Hours=Plan.Hours;
    Q.Zone=L.Zone(P);
    Q.Link=-1;
    FCells Lot;CellsOf(K,P,Turn,Lot);
    // Land that is promised to somebody is taken, for everything but what it was promised for.
    for(const auto& Z:L.Zones)if(Z.Want>=0&&!(Z.Want==K&&Z.Cell==P)&&Range(Z.Cell,P)<14)
    {
        FCells Theirs;CellsOf(Z.Want,Z.Cell,Z.Turn,Theirs);for(const auto& C:Theirs)if(Lot.Contains(C)){Q.Issue=TEXT("已划为招商用地");return Q;}
    }
    double Near=99,High=-1.e5,Low=1.e5;int Deep=0,Front=0;
    for(int I=0;I<Lot.Num();++I)
    {
        const FIntPoint& C=Lot[I];
        if(!FMap::Inside(C)){Q.Issue=TEXT("超出范围");return Q;}
        const double D=Coast(L.Id,Pt(C));Near=FMath::Min(Near,D);Deep+=D<-6.5;
        if(D<.65){++Q.Wet;Front+=I<Plan.Wide&&D<-.25;}
        else {const double Z=Ground(L.Id,Pt(C));High=FMath::Max(High,Z);Low=FMath::Min(Low,Z);}
    }
    switch(Plan.Site)
    {
    case OnLand:if(Q.Wet){Q.Issue=TEXT("离海过近");return Q;}break;
    case OnShore:if(Q.Wet){Q.Issue=TEXT("离海过近");return Q;}if(Near>3.55){Q.Issue=TEXT("需靠海");return Q;}break;
    case OnQuay:
    {
        // A ship has to be able to lie at the back
        bool Afloat=!Front&&Q.Wet>0;for(int I=0;I<Plan.Wide&&Afloat;++I){const FIntPoint Out=P+QuarterTurn({Plan.Deep,I-(Plan.Wide-1)/2},Turn);Afloat=FMap::Inside(Out)&&Coast(L.Id,Pt(Out))<(I==Plan.Wide/2?-.75:-.35);}
        if(!Afloat){Q.Issue=TEXT("需正面靠岸、背面临海");return Q;}break;
    }
    case OnWater:if(Q.Wet<Lot.Num()&&K!=Pier){Q.Issue=TEXT("需建在海面");return Q;}break;
    default:break;
    }
    if(Deep){Q.Issue=TEXT("水深过深");return Q;}
    if(High-Low>230){Q.Issue=TEXT("坡度过陡");return Q;}
    for(const FIntPoint& C:Lot)
    {
        if(const auto* B=L.At(C);B&&(!Self||B->Id!=Self)){Q.Issue=TEXT("已有建筑");return Q;}
        if(const auto* N=L.Node(C))
        {
            if(N->Kind==Vista||(N->Kind==Pool&&!Large(K))){Q.Issue=TEXT("无法建造");return Q;}
            Q.Trees+=N->RestUntil<=S.Day&&(N->Kind==Tree||N->Kind==Boulder);
        }
        if(L.Spoiled.Contains(C)&&(Plan.Group==2||K==Park||K==Garden||K==Grove)){Q.Issue=TEXT("矿渣地无法耕种");return Q;}
    }
    const bool Decked=K==Overwater||K==PearlFarm;
    if((K==Station||K==Beach||K==Beacon||K==Fishery||K==Pier)&&Near>3.55){Q.Issue=TEXT("需靠海");return Q;}
    bool Ashore=false;
    for(const FIntPoint& C:Lot)for(auto Delta:Cardinal)
    {
        if(Map().Linked(C+Delta)) Q.Link=1;
        auto* B=L.At(C+Delta);
        if(B&&IsRoad(B->Kind)&&Q.Link<0)Q.Link=0;
        Ashore|=(B&&B->Kind==Pier)||Coast(L.Id,Pt(C+Delta))>=.65;
    }
    if((Decked||K==Pier)&&Q.Wet&&!Ashore){Q.Issue=TEXT("需连接岸边或栈道");return Q;}
    if(K==Landfill&&!Ashore){Q.Issue=TEXT("需从岸边向外填海");return Q;}
    if(Q.Link<0&&K!=Road&&K!=Field&&K!=Garden&&K!=Grove&&K!=Fence&&K!=Pier&&K!=Beach&&K!=Lamp&&K!=SeaWall&&K!=FlagPole&&Plan.Site!=OnWater)
    {
        int NearestRoad=99;
        for(auto& B:L.Places)if(IsRoad(B.Kind))for(const FIntPoint& C:Lot)NearestRoad=FMath::Min(NearestRoad,Range(C,B.Cell));
        if(NearestRoad>3){Q.Issue=TEXT("距离道路过远");return Q;}
        Q.Price+=Plan.Cost/10;
    }
    bool Match=(Q.Zone==Residential&&IsHome(K))||(Q.Zone==Agriculture&&Plan.Group==2)||(Q.Zone==District&&(Plan.Group==3||K==Market))||(Q.Zone==Resort&&Plan.Group==4);
    if(Match)Q.Price=Q.Price*85/100;
    if(Plan.Site==OnAny)Q.Price+=Q.Wet*FillCost;
    Q.Price+=Q.Trees*2;
    Q.Price=FMath::RoundToInt(Q.Price*FMath::Clamp(1.-Bonus(EBonus::BuildDiscount,K),.4,1.));
    {const auto Bill=CostOf(*this,K,FMath::Max(1,Q.Price));Q.Price=Bill.Yuan;Q.Dollars=Bill.Dollars;}
    Q.Expected=Plan.Upkeep+Plan.Jobs*L.Salary;
    if(!Move&&S.Wallet<Q.Price)Q.Issue=TEXT("还差 ")+Tide::Yuan(Q.Price-S.Wallet);
    else if(!Move&&S.Treasury.Reserves<Q.Dollars)Q.Issue=TEXT("还差 $")+Tide::Yuan(Q.Dollars-S.Treasury.Reserves);
    return Q;
}
// Trees and rocks give way, and what they are made of is not wasted.
static void Clear(FSim& G,FTILand& L,int K,FIntPoint P,int Turn)
{
    FCells Lot;CellsOf(K,P,Turn,Lot);
    for(const auto& N:L.Nodes)if(N.RestUntil<=G.S.Day&&(N.Kind==Tree||N.Kind==Boulder)&&Lot.Contains(N.Cell)&&L.StockTotal()+2<=L.StockCap())L.Stocks[N.Kind==Tree?Timber:Rock]+=2;
    L.Nodes.RemoveAll([&](const auto& N){return Lot.Contains(N.Cell);});
}
FTIPlace* FSim::Raise(FTILand& L,int K,FIntPoint P,int Style,int Turn)
{
    Clear(*this,L,K,P,Turn&3);Add(L,K,P,FMath::Clamp(Style,0,int(CountStyles)-1),Turn&3);const int Id=L.Places.Last().Id;L.Places.Last().Hours=Plans[K].Hours;
    Rebuild(L);auto* B=L.ById(Id);Emit(EHappen::BuildStarted,K,0,Id,P,L.Id);return B;
}
static int ZoneOf(int K){return IsHome(K)?int(Residential):Plans[K].Group==2?int(Agriculture):Plans[K].Group==4?int(Resort):int(District);}
bool FSim::LetLot(int K,FIntPoint P,int Style,int Turn)
{
    if(K<0||K>=CountKinds||!Leasable(K))return Fail(TEXT("仅限国营"));
    if(const int Need=Locked(K))return Fail(FString::Printf(TEXT("目标 %d 解锁"),Need));
    const auto Q=Quote(K,P,true,Turn&3);if(!Q.Issue.IsEmpty())return Fail(Q.Issue);
    auto& L=Here();L.Zones.RemoveAll([P](const auto& Z){return Z.Cell==P;});
    auto& Z=L.Zones.AddDefaulted_GetRef();Z.Cell=P;Z.Kind=ZoneOf(K);Z.Style=FMath::Clamp(Style,0,int(CountStyles)-1);Z.Want=K;Z.Turn=Turn&3;Z.Days=FMath::Clamp(FMath::RoundToInt32(Prospect(*this,L,K,P).Days()),0,999);
    ++Revision;Report(FString(Plans[K].Label)+TEXT("用地招商中"));return true;
}
// Somebody else pays for it: a foreign company, or a citizen the state vouches for.
static bool Granted(FSim& G,int K,FIntPoint P,int Style,int Turn)
{
    auto& S=G.S;auto& Q=S.Economy;const FTIOffer O=Q.Grant;const auto Plan=G.Quote(K,P,true,Turn&3);if(!Plan.Issue.IsEmpty())return G.Fail(Plan.Issue);
    auto& L=G.Here();const auto Bill=CostOf(G,K,Plans[K].Cost);auto* B=G.Raise(L,K,P,Style,Turn);Q.Works+=Bill.Yuan*7/10;Q.Grant=FTIOffer();
    if(O.Kind==OfferBuilder){MoveDollars(G,DollarInvest,Foreign(G,Bill.Yuan));EarnDollars(G,Lease,DollarInvest,O.Money);Found(G,L,*B,-1,120,0).Country=O.Country;Sway(G,Merchants,1);}
    else {auto* R=L.Person(O.Person);if(R)R->Balance-=FMath::Min(R->Balance,O.Money/5);if(Bill.Dollars)MoveDollars(G,DollarBuild,-Bill.Dollars);Found(G,L,*B,R?R->Id:-1,30,O.Money).Backed=true;}
    ++Q.Opened;G.History.Reset();G.Report(FString(Plans[K].Label)+TEXT("开工"));return true;
}
bool FSim::Build(int K,FIntPoint P,int Style,int Turn)
{
    if(S.Economy.Grant.Id&&S.Economy.Grant.Building==K)return Granted(*this,K,P,Style,Turn);
    FQuote Q=Quote(K,P,false,Turn&3);
    if(!Q.Valid())return Fail(Q.Issue);
    auto& L=Here();
    Change(Construction,-Q.Price);MoveDollars(*this,DollarBuild,-Q.Dollars);S.Economy.Works+=Q.Price*6/10; // wages of the builders
    Clear(*this,L,K,P,Turn&3);
    auto& B=Add(L,K,P,FMath::Clamp(Style,0,int(CountStyles)-1),Turn&3);
    B.Hours=Q.Hours;B.PricePaid=Q.Price;
    if(IsRoad(K))B.Priority=2;
    Rebuild(L);
    Report(FString::Printf(TEXT("%s  %d 小时后完工"),Plans[K].Label,Q.Hours));
    if(History.Num()&&(History.Last().Day!=S.Day||History.Last().Minute!=S.Minute))History.Reset();
    History.Add({L.Places.Last().Id,Q.Price,Q.Dollars,S.Day,S.Minute});
    Emit(EHappen::BuildStarted,K,Q.Price,L.Places.Last().Id,P);
    return true;
}
int FSim::Undoable()const
{
    int Count=0;
    for(int I=History.Num()-1;I>=0&&History[I].Day==S.Day&&History[I].Minute==S.Minute&&Here().ById(History[I].Id);--I)++Count;
    return Count;
}
bool FSim::Undo()
{
    if(!Undoable())return Fail(TEXT("无可撤销操作"));
    const FBuilt Last=History.Pop();Feat(*this,FeatUndo);
    auto& L=Here();auto* B=L.ById(Last.Id);
    Change(Construction,Last.Price);S.Economy.Works=FMath::Max(0,S.Economy.Works-Last.Price*6/10);
    if(Last.Dollars){MoveDollars(*this,DollarBuild,Last.Dollars);S.Today.DollarsIn-=Last.Dollars;S.Today.DollarsOut-=Last.Dollars;}
    if(Last.From!=FIntPoint(-99,-99))
    {
        B->Cell=Last.From;B->Turn=Last.Turn;SetDown(L,*B);
        Rebuild(L);Assign(L);Utilities(L);Schedule(L);
        Emit(EHappen::Demolished,B->Kind,0,Last.Id,B->Cell);
        Report(TEXT("已撤销"));return true;
    }
    const FIntPoint At=B->Cell;const int Kind=B->Kind;
    L.Places.RemoveAll([&](const auto& Place){return Place.Id==Last.Id;});
    Rebuild(L);Assign(L);Utilities(L);
    Emit(EHappen::Demolished,Kind,0,Last.Id,At);
    Report(FString::Printf(TEXT("已撤销  +%s"),*Tide::Yuan(Last.Price)));return true;
}
FCost FSim::UpgradeCost(const FTIPlace& B)const{return CostOf(*this,B.Kind,Plans[B.Kind].Cost*(B.Level+1)/3);}
int FSim::MovingFee(const FTIPlace& B)const{return FMath::Max(1,FMath::RoundToInt(Plans[B.Kind].Cost*(B.Level+1)/20*FMath::Clamp(1.-Bonus(EBonus::MovingCut),.2,1.)));}
bool FSim::Relocate(int Id,FIntPoint To,int Turn)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B||B->Kind==Hall||B->Owner||IsRoad(B->Kind))return Fail(TEXT("无法搬迁"));
    if(B->Hours)return Fail(TEXT("施工中"));
    if(B->Wet.Num())return Fail(TEXT("填海建筑无法搬迁"));
    const FIntPoint From=B->Cell;
    if(From==To&&B->Turn==(Turn&3))return Fail(TEXT("位置未变"));
    const int Fee=MovingFee(*B);
    if(!CanPay(Fee))return false;
    if(From!=To||Large(B->Kind))
    {
        const FQuote Q=Quote(B->Kind,To,true,Turn&3,Id); // every rule a new building has to pass, apart from the price
        if(!Q.Valid())return Fail(Q.Issue);
    }
    Change(Construction,-Fee);
    if(History.Num()&&(History.Last().Day!=S.Day||History.Last().Minute!=S.Minute))History.Reset();
    History.Add({Id,Fee,0,S.Day,S.Minute,B->Turn,From});
    Clear(*this,L,B->Kind,To,Turn&3);
    B->Cell=To;B->Turn=Turn&3;SetDown(L,*B);
    for(auto& Person:L.People)Person.Path.Reset();
    for(auto& Guest:S.VisitorBook.Guests)if(Guest.Island==L.Id&&Guest.Place==Id&&Guest.State!=GuestLeaving){Guest.State=GuestIdle;Guest.Place=0;Guest.Until=S.Minute;}
    Rebuild(L);Assign(L);Utilities(L);Schedule(L);
    Emit(EHappen::Demolished,B->Kind,0,Id,From);
    Report(FString::Printf(TEXT("%s已搬迁  −%s"),Plans[B->Kind].Label,*Tide::Yuan(Fee)));return true;
}
bool FSim::Paint(FIntPoint P,int Zone,int Style)
{
    auto& L=Here();
    if(Zone<0||Zone>4||!FMap::Inside(P)||Coast(L.Id,Pt(P))<.7)return Fail(TEXT("无法分区"));
    if(Zone!=0&&L.At(P))return Fail(TEXT("已有建筑"));
    int i=L.Zones.IndexOfByPredicate([P](const auto& Z){return Z.Cell==P;});
    if(i>=0)L.Zones.RemoveAt(i);
    if(Zone)
    {
        FTIZoning& Z=L.Zones.AddDefaulted_GetRef();
        Z.Cell=P;Z.Kind=Zone;Z.Style=FMath::Clamp(Style,0,int(CountStyles)-1);
    }
    ++Revision;
    Report(Zone?FString(Zones[Zone])+TEXT(""):FString(TEXT("已取消分区")));
    return true;
}
int FSim::Refund(const FTIPlace& B)const
{
    return B.Protected||B.Owner&&B.Owner!=Vacant?0:B.Owner==Vacant?-10:B.PricePaid*(B.Hours&&!B.Upgrade?80:55)/100;
}
bool FSim::SellBuilding(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B)return Fail(TEXT("未选中建筑"));
    if(B->Protected||B->Owner&&B->Owner!=Vacant)return Fail(TEXT("无法拆除"));
    if(IsHome(B->Kind)&&L.Occupants(Id))return Fail(TEXT("有人居住"));
    if(B->Kind==Warehouse)
    {
        int Reserved=0;
        for(const auto& Cargo:S.Cargo)if(Cargo.To==L.Id)Reserved+=Cargo.Qty;
        if(L.StockTotal()+Reserved>L.StockCap()-StoreRoom*B->Level)return Fail(TEXT("剩余仓容不足"));
    }
    int Money=Refund(*B);
    Change(Construction,Money);
    const FIntPoint Where=B->Cell;const int Kind=B->Kind;
    L.Places.RemoveAll([Id](auto& P){return P.Id==Id;});
    Emit(EHappen::Demolished,Kind,Money,Id,Where);
    Rebuild(L);Assign(L);Utilities(L);Schedule(L);
    Report(FString::Printf(TEXT("已拆除  +%s"),*Tide::Yuan(Money)));return true;
}
bool FSim::Improve(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B||B->Kind==Hall||B->Owner)return Fail(TEXT("无法升级"));
    if(!B->Ready())return Fail(TEXT("施工中或已停业"));
    if(B->Level>=3)return Fail(TEXT("已满级"));
    const auto Bill=UpgradeCost(*B);const int Fee=Bill.Yuan;
    if(!CanPay(Fee,Bill.Dollars))return false;
    Change(Construction,-Fee);MoveDollars(*this,DollarBuild,-Bill.Dollars);B->PricePaid+=Fee;
    B->Hours=FMath::Max(1,Plans[B->Kind].Hours/2);B->Upgrade=true;
    Emit(EHappen::BuildStarted,B->Kind,Fee,B->Id,B->Cell);
    Rebuild(L);Assign(L);Utilities(L);
    Report(FString::Printf(TEXT("开始升级  −%s"),*Tide::Yuan(Fee)));return true;
}
bool FSim::Toggle(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B||B->Owner||B->Hours>0||B->Protected||IsHome(B->Kind)||IsRoad(B->Kind)||B->Kind==Warehouse)return Fail(TEXT("无法停业"));
    if(B->Kind==Phosphate&&!B->Online&&B->Delivered>=420*B->Level)return Fail(TEXT("矿脉已采空"));
    B->Online=!B->Online;
    Rebuild(L);Assign(L);Utilities(L);Schedule(L);
    Report(B->Online?TEXT("已开业"):TEXT("已停业"));return true;
}
bool FSim::SetJobs(int Id,int Delta)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B||!B->Ready()||B->Owner||Plans[B->Kind].Jobs==0)return Fail(TEXT("无需员工"));
    int Max=Plans[B->Kind].Jobs+B->Level-1;
    B->TargetJobs=static_cast<int>(FMath::Clamp<int64>(int64(FMath::Min(B->TargetJobs,Max))+Delta,0,Max));
    Assign(L);Schedule(L);
    Report(FString::Printf(TEXT("员工上限 %d"),B->TargetJobs));return true;
}
void FSim::StartWork(FTILand& L)
{
    int n=2+FMath::Min(4,L.People.Num()/14)+int(Bonus(EBonus::CrewHands,-1,L.Id));
    bool Changed=false;
    for(int Priority=2;Priority>=0;--Priority)
    for(auto& B:L.Places)
    {
        if(B.Hours<=0||B.Priority!=Priority||n<=0)continue;
        --n;
        if(--B.Hours==0)
        {
            const bool Fixed=B.Repair;if(Fixed){B.Repair=B.Upgrade=false;B.Priority=1;B.Status=FString();Log(FString(Plans[B.Kind].Label)+TEXT("已修复"));if(L.Id==S.Local)Report(FString(Plans[B.Kind].Label)+TEXT("已修复"));Emit(EHappen::BuildDone,-1,B.Level,B.Id,B.Cell,L.Id);Changed=true;continue;}
            const bool Up=B.Upgrade;
            if(Up){B.Upgrade=false;++B.Level;++S.TotalUpgrades;}
            else if(IsRoad(B.Kind))++S.TotalRoad;
            else ++S.TotalBuilt;
            if(!IsRoad(B.Kind)||Up)
            {
                FString M=FString(Plans[B.Kind].Label)+(Up?TEXT("升级完成"):TEXT("建成"));
                Log(FString(Isle[L.Id])+TEXT("的")+M);
                if(L.Id==S.Local)Report(M);
                Award(9,B.Kind==Garden||B.Kind==Grove||Plans[B.Kind].Cost>=200?1:0);
            }
            if(B.Kind==Grove)++S.TotalTrees;
            Emit(Up?EHappen::Upgraded:IsRoad(B.Kind)?EHappen::RoadDone:EHappen::BuildDone,B.Kind,B.Level,B.Id,B.Cell,L.Id);
            Changed=true;
        }
    }
    AdvanceCommunityWorks(L,n);
    // Filled sea is no building any more once it is dry: it becomes land.
    for(int I=L.Places.Num()-1;I>=0;--I)if(L.Places[I].Kind==Landfill&&L.Places[I].Hours<=0){L.Filled.AddUnique(L.Places[I].Cell);L.Places.RemoveAt(I);Changed=true;}
    if(Changed){Rebuild(L);Assign(L);Utilities(L);Schedule(L);}
}
}




