#include "IslandSim.h"

namespace Tide
{
void FMap::Rebuild(const FTILand& L, int Day, bool Fresh)
{
    if (Fresh || Land.Num()!=Size)
    {
        Land.Init(0,Size);
        for(int i=0;i<Size;++i) Land[i]=Inside(Coords(i)) && Coast(L.Id,Pt(Coords(i)))>0.40;
    }
    Solid.Init(0,Size);
    Cost.Init(24,Size);
    Distance.Init(-1,Size);
    Links.Init(0,Size);
    TArray<int> Queue;
    for (const auto& B:L.Places)
    {
        int i=Id(B.Cell);
        Solid[i]=!OpenTile(B.Kind);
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

void FSim::Rebuild(FTILand& L,bool Terrain)
{
    FMap& G=Maps[L.Id];
    G.Rebuild(L,S.Day,Terrain);
    for(auto& B:L.Places)
    {
        int Best=G.Linked(B.Cell)?G.Distance[FMap::Id(B.Cell)]:INT_MAX;
        for(auto d:Cardinal)
        {
            auto V=B.Cell+d;
            if(G.Linked(V))Best=FMath::Min(Best,G.Distance[FMap::Id(V)]);
        }
        B.Route=Best==INT_MAX?-1:Best;
    }
    ++Revision;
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
    return B;
}
void FSim::Setup(int Island)
{
    auto& L=S.Lands[Island];
    L=FTILand();
    L.Id=Island; L.Owned=true;
    L.Stocks.Init(0,CountItems);
    L.Pressure.Init(0,CountItems);
    L.Prices.Init(0,CountItems);
    L.Reserve.Init(0,CountItems);
    L.Stocks[Grain]=14; L.Stocks[Bread]=10; L.Stocks[Carrot]=6;L.Stocks[Fish]=4;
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
        Place(Pier,X,2);
        Place(Hall,2,1,0,4);
        Place(Home,1,-1,0,0);
        Place(Home,1,3,0,2);
        Place(Home,3,4,1,1);
        Place(Home,5,1,0,4);
        Place(Home,3,-2,2,3);
        Place(Market,1,1,0,4);
        Place(Warehouse,-1,3,2,1);
        Place(Farm,5,-3,0,1);
        Place(Orchard,4,-5,1);
        Place(Park,3,0,0,2);
        Place(Fountain,0,7);
        Place(Garden,2,-1);
        Place(Garden,-1,1);
        Place(Garden,3,3);
        Place(Lamp,-1,5);
        Place(Lamp,1,-4);
        Place(Lamp,4,6);
        Place(Well,5,4,0,0);
        Place(Fishery,X+1,3,0,0);
        for(int i=0;i<6;i++)
        {
            auto& B=Place(Field,-1-i/3,-1-i%3);
            if(i<3){B.Crop=i==2?1:0;B.Growth=i==0?12:(i==1?6:4);}
        }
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
        Place(Field,-1,-1);
        Place(Field,-1,-2);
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
    NodeAt(Fruit,{2,3},1);
    NodeAt(Boulder,{-3,-2},3);
    NodeAt(Litter,{-2,3},1);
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
    int population=Island?6:12;
    for(int i=0;i<population;i++)
    {
        for(auto& B:L.Places) if(IsHome(B.Kind)&&L.Occupants(B.Id)<B.Capacity())
        {
            AddImmigrant(L,B.Id,Island?20+Roll(29):(i==6?14:i==11?64:i==3?53:21+Roll(23)));
            break;
        }
    }
    if(!Island)
    {
        for(int Pioneer=0;Pioneer<6;++Pioneer)L.People[Pioneer].StoryArc=Pioneer;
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
        L.People[0].Wish=Bread; L.People[1].Wish=Fish; L.People[2].Wish=Berry;
    }
    Utilities(L);
    RefreshPrices(L);
    Assign(L);
    Schedule(L);
}

FQuote FSim::Quote(int K,FIntPoint P)const
{
    FQuote Q;
    const auto& L=Here();
    if(K<0||K>=CountKinds||K==Hall){Q.Issue=TEXT("请先选择图纸");return Q;}
    const auto& Plan=Plans[K];
    Q.Price=Plan.Cost;Q.Hours=Plan.Hours;
    Q.Zone=L.Zone(P);
    Q.Link=-1;
    if(!FMap::Inside(P)||Coast(L.Id,Pt(P))<0.65){Q.Issue=TEXT("潮线以内才能施工");return Q;}
    if(L.At(P)){Q.Issue=TEXT("这里已有设施");return Q;}
    if(auto* N=L.Node(P);N && (N->RestUntil<=S.Day||N->Kind==Vista||N->Kind==Pool||N->Kind==TidePool))
    {
        Q.Issue=N->Kind==Tree?TEXT("先来这里收集木料"):N->Kind==Boulder?TEXT("先清理这块岩石"):TEXT("这里有采集点或地标");
        return Q;
    }
    if(!OpenTile(K)&&Cell(S.Player)==P){Q.Issue=TEXT("请离开施工位置");return Q;}
    double D=Coast(L.Id,Pt(P));
    if((K==Station||K==Beach||K==Beacon||K==Fishery||K==Pier)&&D>3.55){Q.Issue=TEXT("这个设施需要靠近海岸");return Q;}
    for(auto Delta:Cardinal)
    {
        if(Map().Linked(P+Delta)) Q.Link=1;
        auto* B=L.At(P+Delta);
        if(B&&IsRoad(B->Kind)&&Q.Link<0)Q.Link=0;
    }
    if(Q.Link<0&&K!=Road&&K!=Field&&K!=Garden&&K!=Grove&&K!=Fence&&K!=Pier&&K!=Beach&&K!=Lamp)
    {
        int NearestRoad=99;
        for(auto& B:L.Places)if(IsRoad(B.Kind))NearestRoad=FMath::Min(NearestRoad,Range(P,B.Cell));
        if(NearestRoad>3){Q.Issue=TEXT("先铺路，或选离道路 3 格内的地块");return Q;}
        Q.Price+=Plan.Cost/10;
    }
    bool Match=(Q.Zone==Residential&&IsHome(K))||(Q.Zone==Agriculture&&Plan.Group==2)||(Q.Zone==District&&(Plan.Group==3||K==Market))||(Q.Zone==Resort&&Plan.Group==4);
    if(Match)Q.Price=Q.Price*85/100;
    Q.Wood=FMath::Min(S.Pack[Timber],Plan.Cost>=200?3:0);
    Q.Stone=FMath::Min(S.Pack[Rock],Plan.Cost>=200?2:K==Road?1:0);
    Q.Price=FMath::Max(1,Q.Price-12*Q.Wood-15*Q.Stone);
    Q.Expected=Plan.Upkeep+Plan.Jobs*L.Salary;
    if(S.Wallet<Q.Price)Q.Issue=TEXT("现金不足，可出售存货或贷款");
    return Q;
}
bool FSim::Build(int K,FIntPoint P,int Style,int Turn)
{
    FQuote Q=Quote(K,P);
    if(!Q.Valid())return Fail(Q.Issue);
    auto& L=Here();
    Change(Construction,-Q.Price);
    S.Pack[Timber]-=Q.Wood;S.Pack[Rock]-=Q.Stone;
    L.Nodes.RemoveAll([P](const auto& N){return N.Cell==P;});
    auto& B=Add(L,K,P,FMath::Clamp(Style,0,int(CountStyles)-1),Turn&3);
    B.Hours=Q.Hours;B.PricePaid=Q.Price;
    if(IsRoad(K))B.Priority=2;
    Rebuild(L);
    Report(FString::Printf(TEXT("%s已委托施工  ·  投资 %d  ·  需 %d 工时"),Plans[K].Label,Q.Price,Q.Hours));
    return true;
}
bool FSim::Paint(FIntPoint P,int Zone,int Style)
{
    auto& L=Here();
    if(Zone<0||Zone>4||!FMap::Inside(P)||Coast(L.Id,Pt(P))<.7)return Fail(TEXT("请在陆地上划区"));
    if(Zone!=0&&L.At(P))return Fail(TEXT("这块地已占用"));
    int i=L.Zones.IndexOfByPredicate([P](const auto& Z){return Z.Cell==P;});
    if(i>=0)L.Zones.RemoveAt(i);
    if(Zone)
    {
        FTIZoning& Z=L.Zones.AddDefaulted_GetRef();
        Z.Cell=P;Z.Kind=Zone;Z.Style=FMath::Clamp(Style,0,int(CountStyles)-1);
    }
    ++Revision;
    Report(Zone?FString(Zones[Zone])+TEXT("  ·  合规施工省 15%"):FString(TEXT("已撤销划区")));
    return true;
}
int FSim::Refund(const FTIPlace& B)const
{
    return B.Protected||B.Owner?0:B.PricePaid*(B.Hours&&!B.Upgrade?80:55)/100;
}
bool FSim::SellBuilding(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B)return Fail(TEXT("这里没有建筑"));
    if(B->Protected||B->Owner)return Fail(TEXT("村产和私人产业不能出售"));
    if(IsHome(B->Kind)&&L.Occupants(Id))return Fail(TEXT("屋内还有住户，不能直接拆除"));
    if(B->Kind==Warehouse)
    {
        int Reserved=0;
        for(const auto& Cargo:S.Cargo)if(Cargo.To==L.Id)Reserved+=Cargo.Qty;
        if(L.StockTotal()+Reserved>L.StockCap()-120*B->Level)return Fail(TEXT("库存和在途货物超出拆除后的仓容，请先转移货物"));
    }
    int Money=Refund(*B);
    Change(Construction,Money);
    L.Places.RemoveAll([Id](auto& P){return P.Id==Id;});
    Rebuild(L);Assign(L);Utilities(L);Schedule(L);
    Report(FString::Printf(TEXT("地块已归还  ·  回收 %d 元"),Money));return true;
}
bool FSim::Improve(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B||B->Kind==Hall||B->Owner)return Fail(TEXT("这处建筑无法改造"));
    if(!B->Ready())return Fail(TEXT("请等待完工，或先恢复营业"));
    if(B->Level>=3)return Fail(TEXT("设施已达到最高等级"));
    int Fee=Plans[B->Kind].Cost*(B->Level+1)/3;
    if(!CanPay(Fee))return false;
    Change(Construction,-Fee);B->PricePaid+=Fee;
    B->Hours=FMath::Max(1,Plans[B->Kind].Hours/2);B->Upgrade=true;
    Rebuild(L);Assign(L);Utilities(L);
    Report(FString::Printf(TEXT("已安排升级  ·  投资 %d 元"),Fee));return true;
}
bool FSim::Toggle(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B||B->Owner||B->Hours>0||B->Protected||IsHome(B->Kind)||IsRoad(B->Kind)||B->Kind==Warehouse)return Fail(TEXT("这项设施须保持开放"));
    B->Online=!B->Online;
    Rebuild(L);Assign(L);Utilities(L);Schedule(L);
    Report(B->Online?TEXT("恢复运营"):TEXT("已停业，暂停发薪和维护"));return true;
}
bool FSim::SetJobs(int Id,int Delta)
{
    auto& L=Here();auto* B=L.ById(Id);
    if(!B||!B->Ready()||B->Owner||Plans[B->Kind].Jobs==0)return Fail(TEXT("这里没有可调整的岗位"));
    int Max=Plans[B->Kind].Jobs+B->Level-1;
    B->TargetJobs=static_cast<int>(FMath::Clamp<int64>(int64(FMath::Min(B->TargetJobs,Max))+Delta,0,Max));
    Assign(L);Schedule(L);
    Report(FString::Printf(TEXT("岗位上限调整为 %d 人"),B->TargetJobs));return true;
}
void FSim::StartWork(FTILand& L)
{
    int n=2+FMath::Min(4,L.People.Num()/14);
    bool Changed=false;
    for(int Priority=2;Priority>=0;--Priority)
    for(auto& B:L.Places)
    {
        if(B.Hours<=0||B.Priority!=Priority||n<=0)continue;
        --n;
        if(--B.Hours==0)
        {
            const bool Up=B.Upgrade;
            if(Up){B.Upgrade=false;++B.Level;++S.TotalUpgrades;}
            else if(IsRoad(B.Kind))++S.TotalRoad;
            else ++S.TotalBuilt;
            if(!IsRoad(B.Kind)||Up)
            {
                FString M=FString(Plans[B.Kind].Label)+(Up?TEXT("已升级"):TEXT("竣工了"));
                Log(Isle[L.Id]+FString(TEXT("  ·  "))+M);
                if(L.Id==S.Local)Report(M);
                Award(9,B.Kind==Garden||B.Kind==Grove||Plans[B.Kind].Cost>=200?1:0);
            }
            if(B.Kind==Grove)++S.TotalTrees;
            Changed=true;
        }
    }
    if(Changed){Rebuild(L);Assign(L);Utilities(L);Schedule(L);}
}
}




