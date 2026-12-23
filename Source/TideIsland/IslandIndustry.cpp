#include "IslandSim.h"
namespace Tide
{
static int Pending(const FTISession& S,int I)
{
    int N=0;
    for(auto& C:S.Cargo)if(C.To==I)N+=C.Qty;
    return N;
}
static bool Fuelled(const FTIPlace& B,const FTILand& L)
{
    return B.Ready() && (B.Jobs>0 || !Plans[B.Kind].Jobs) && (L.Demand<=L.Power || B.Priority>1 || Plans[B.Kind].Group!=3);
}
int FSim::BatchesFor(const FTIPlace& B)const
{
    for(int i=0;i<RecipeCount;++i)if(Recipes[i].Kind==B.Kind)
    {
        auto& R=Recipes[i];auto& Stock=Here().Stocks;
        return FMath::Min(Stock[R.A]/R.NA,R.B>=0?Stock[R.B]/R.NB:INT_MAX);
    }
    return 0;
}
void FSim::Produce(FTILand& L,int H)
{
    const int FreeAtOpen=L.StockCap()-L.StockTotal()-Pending(S,L.Id);
    int Space=FreeAtOpen;
    auto& G=Maps[L.Id];
    // Inbound goods are kept in transit until the cart arrives. Processing later
    // in a day can consume only shipments that have already been delivered.
    for(auto& B:L.Places)
    {
        int K=B.Kind;
        if(!B.Ready())continue;
        if(K==Field)
        {
            if(B.Crop>=0&&!B.Ripe())
            {
                int Rate=(S.Weather==Heat&&B.WaterDay!=S.Day)?1:2;
                if(S.Weather==Showers)B.WaterDay=S.Day;
                B.Growth+=Rate+int(B.Level==3);
                if(B.Ripe()||B.Growth%4<=1)++Revision;
            }
            continue;
        }
        bool Agro=K==Farm||K==Greenhouse||K==Orchard||K==Fishery||K==Hive;
        if(!Agro&&K!=Ranch&&K!=Coop&&Plans[K].Group!=3&&K!=Cafe)continue;
        const int RunTime=Agro?9:K==Mill||K==Coop||K==Ranch||K==Loom?12:K==Cafe?17:15;
        if(H!=RunTime)continue;
        B.Output=0;
        if(!B.Jobs){B.Status=TEXT("缺少工人");continue;}
        if(!Fuelled(B,L)||(L.Power<L.Demand&&K==Greenhouse)){B.Status=TEXT("供电不足");continue;}
        if(L.Thirst>4&&(K==Farm||K==Ranch||K==Greenhouse)&&S.Day%2==0){B.Status=TEXT("缺水停工");continue;}
        int I=-1,N=0,Qty=0,Fee=0,Recipe=-1;
        int Run=FMath::Min(B.Level,B.Jobs)+S.Machine/2;
        if(B.Route<0)Run=FMath::Max(1,Run/2);
        if(S.Machine==3&&B.Route>=0)++Run;
        if(K==Farm||K==Greenhouse)
        {
            I=FMath::Clamp(B.Crop,0,5);
            N=(K==Greenhouse?8:5)+int(L.Id==1)*2+int(FavoredSeason[I]==S.Season())*2;
            N=I==Grain?N+2:I>=Cotton?N-2:N;
            if(K==Farm&&(S.Weather==Heat||S.Season()==3)&&I!=Carrot)N=FMath::Max(2,N*2/3);
            Fee=Goods[GrainSeed+I].Price*2;
        }
        else if(K==Orchard)
        {
            I=Berry;N=4+int(L.Id==1)*2+int(S.Season()==2)*3;
            if(S.Season()==3)N=FMath::Max(2,N*2/3);
        }
        else if(K==Hive)
        {
            I=Honey;N=1;
            for(auto& Other:L.Places)if((Other.Kind==Garden||Other.Kind==Orchard)&&Other.Ready()&&Range(Other.Cell,B.Cell)<=3)N=FMath::Min(N+1,4);
        }
        else if(K==Fishery)
        {
            if(S.Weather==Gale&&!L.Built(Beacon)){B.Status=TEXT("大风停航");continue;}
            I=(L.Id==2&&S.Day%3==0)?Crab:Fish;N=3+(L.Id==2?2:0);
        }
        else
        {
            for(int j=0;j<RecipeCount;++j)if(Recipes[j].Kind==K){Recipe=j;break;}
            if(Recipe<0)continue;
            auto& R=Recipes[Recipe];
            I=R.Out;N=R.Qty;
            Run=FMath::Min(Run,L.Stocks[R.A]/R.NA);
            if(R.B>=0)Run=FMath::Min(Run,L.Stocks[R.B]/R.NB);
            if(!Run)
            {
                int Missing=L.Stocks[R.A]<R.NA?R.A:R.B;
                B.Status=FString(TEXT("缺少"))+Goods[Missing].Label;
                L.Pressure[Missing]=FMath::Min(40,L.Pressure[Missing]+4);
                continue;
            }
        }
        auto* Depot=L.ById(L.Nearest(Warehouse,B.Cell));
        if(!Depot)Depot=L.ById(L.Nearest(Hall,B.Cell));
        if(!Depot)continue;
        int Cost=0;
        FIntPoint Origin=G.Approach(B.Cell,Depot->Cell);
        FIntPoint End=G.Approach(Depot->Cell,B.Cell);
        auto RoutePath=G.Path(Origin,End,&Cost);
        if(Cost<0){B.Status=TEXT("仓库道路被堵");continue;}
        RoutePath.Insert(Origin,0);
        int Time=FMath::Clamp(1+Cost/(L.Built(Stop)?155:105),1,6);
        int Per=Recipe>=0?Recipes[Recipe].NA+Recipes[Recipe].NB:0;
        if(N>Per)Run=FMath::Min(Run,FMath::Max(0,Space)/(N-Per));
        if(Run<=0){B.Status=TEXT("仓库已满");continue;}
        Qty=Run*N;
        if(Recipe>=0)
        {
            auto& R=Recipes[Recipe];
            L.Stocks[R.A]-=R.NA*Run;
            if(R.B>=0)L.Stocks[R.B]-=R.NB*Run;
        }
        if(Fee)Change(Costs,-Fee*Run);
        Change(Freight,-(Time+(B.Route<0?4:0)));
        Space+=(Per-N)*Run;
        auto& C=S.Cargo.AddDefaulted_GetRef();
        C.From=C.To=L.Id;C.Depot=Depot->Id;C.Qty=Qty;C.Item=I;C.Tick=C.MaxTicks=Time;
        C.Path=MoveTemp(RoutePath);
        B.Output=Qty;L.LastProduced+=Qty;
        if(K==Farm||K==Greenhouse)CommissionProgress(ETICommissionKind::SeasonalHarvest,L.Id,Qty,I);
        B.Status=FString::Printf(TEXT("已发%s ×%d，路程 %d 小时"),Goods[I].Label,Qty,Time);
        if(I==Bread)S.TotalBaked+=Qty;
        S.TotalBatches+=Run;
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
            Log(FString::Printf(TEXT("货轮抵达%s，卸下%s ×%d。"),Isle[L.Id],Goods[C.Item].Label,C.Qty));
        }
        else
        {
            if(auto* B=L.ById(C.Depot))B->Delivered+=C.Qty;
            if(C.Item>=Flour&&C.Item<=Preserve)CommissionProgress(ETICommissionKind::FactoryDelivery,L.Id,C.Qty);
        }
        S.Cargo.RemoveAt(i);
    }
}
void FSim::Retail(FTILand& L)
{
    int RetailSlots=4+L.Total(Market)*14+L.Total(Bakery)*4+L.Total(Cafe)*3;
    for(auto& B:L.Places)if(B.Kind==Market||B.Kind==Bakery||B.Kind==Cafe)B.Customer=0;
    L.FoodSold=0;
    int Stock=L.People.Num();
    int Offset=Stock?S.Day%Stock:0;
    for(int n=0;n<Stock;++n)
    {
        auto& P=L.People[(n+Offset)%Stock];
        if(!P.Adult()||!P.Work)P.Balance+=P.Age<18?18:26;
        if(RetailSlots<=0||P.Hunger>=83)continue;
        int WishList[]={P.Wish,Bread,Carrot,Tomato,Fish,Egg,Milk,Grain,Berry,Melon,Juice,Stew};
        bool Served=false;
        for(int I:WishList)
        {
            if(I==Shell||I==Timber||I==Rock||L.Stocks[I]<=L.Reserve[I])continue;
            int Pay=FMath::Max(4,L.Prices[I]*3/4);
            if(P.Balance<Pay)continue;
            P.Balance-=Pay;P.Hunger=FMath::Min(100,P.Hunger+45);
            --L.Stocks[I];--RetailSlots;++L.FoodSold;
            Change(Sales,Pay);
            if(auto* M=L.ById(L.Nearest(Market,Cell(P.Position))))M->Customer++;
            Served=true;break;
        }
        if(!Served)L.Pressure[Bread]=FMath::Min(40,L.Pressure[Bread]+2);
        if(L.Stocks[Chair]>L.Reserve[Chair]&&P.Balance>235&&S.Day%5==0)
        {P.Balance-=L.Prices[Chair];--L.Stocks[Chair];Change(Sales,L.Prices[Chair]);P.Mood=FMath::Min(100,P.Mood+5);}
    }
    // Visitors really consume stock. Bedding and lunch quality change receipts.
    int Extra=0;
    for(int i=0;i<L.Visitors;i++)
    {
        const int List[]={Sandwich,Stew,Juice,Pie,Honey,Preserve,Bread};
        for(auto I:List) if(L.Stocks[I]>L.Reserve[I])
        {
            --L.Stocks[I];Extra+=L.Prices[I]*(L.Built(Cafe)?16:12)/10;break;
        }
    }
    if(L.Booking&&L.Stocks[Cloth]>L.Reserve[Cloth]){--L.Stocks[Cloth];Extra+=95;}
    if(Extra)Change(Guests,Extra);
    if(L.AutoSell>=0&&L.Built(Station))
    {
        int I=L.AutoSell, N=FMath::Clamp(L.Stocks[I]-FMath::Max(4,L.Reserve[I]),0,18);
        if(N>0){int Money=N*L.Prices[I];L.Stocks[I]-=N;Change(Export,Money);S.TotalSold+=Money;}
    }
}
void FSim::Tours(FTILand& L)
{
    int Beds=L.Total(Inn)*6+L.Total(Camp)*3;
    int Pull=L.Total(Beach)*(S.Season()==1?6:3)+L.Total(Museum)*4+L.Total(Beacon)*3+L.Total(Pier)+L.Total(Garden)/2+L.Total(Cafe)*2+L.Total(Park)+L.Total(Station)*2;
    for(auto& B:L.Places)if(B.Kind==Camp&&B.Ready())for(auto& A:L.Places)if(A.Ready()&&A.Kind==Grove&&Range(A.Cell,B.Cell)<4){Pull+=2;break;}
    if(L.Built(Museum)){int Known=0;for(int i=0;i<GrainSeed;i++)Known+=S.Discoveries[i];Pull+=Known/4;}
    Pull+=S.Fame/9+int(L.Id==2)*4+int(L.Policy==Tourist)*3+int(L.Promotion>0)*5;
    if(S.Weather==Gale)Pull/=4;
    if(S.Weather==Showers)Pull=Pull*2/3;
    if(S.Day%7==0)Pull+=6;
    L.Visitors=FMath::Clamp(Pull*FMath::Max(10,L.Clean)/100,0,FMath::Min(4+Beds+L.Total(Station)*6,L.VisitorLimit));
    L.Booking=FMath::Min(Beds,L.Visitors);
    if(L.Promotion>0)--L.Promotion;
    S.TotalVisitors+=L.Visitors;S.TotalGuests+=L.Booking;
    S.Today.Tourists+=L.Visitors;
}
void FSim::CostsToday(FTILand& L)
{
    int Maintenance=0,Wages=0,Rent=0,Activity=0;
    for(auto& B:L.Places)if(B.Ready())
    {
        Maintenance+=B.CostPerDay();
        if(B.Owner&&L.Person(B.Owner)&&!IsHome(B.Kind))
        {
            auto* R=L.Person(B.Owner);
            int Earnings=FMath::Max(0,B.Customer*4+B.Output*4+16-Plans[B.Kind].Upkeep);
            R->Balance+=Earnings;
            Rent+=Earnings*L.LandTax/100;
        }
        if(B.Kind==Inn||B.Kind==Camp)Activity+=B.Jobs;
    }
    for(auto& R:L.People)
    {
        int Gross=R.Work?R.Wage:0;
        if(Gross>0){Wages+=Gross;R.Balance+=Gross;}
        if(R.Age<18)continue;
        auto* H=L.ById(R.Home);
        int Due=R.Owner?2:H?FMath::Max(2,L.Value(H->Cell)*L.LandTax/120):0;
        int Charge=FMath::Min(Due,R.Balance);
        Rent+=Charge;R.Balance-=Charge;
    }
    if(L.Policy==Green)Maintenance+=22;
    if(L.Policy==Tourist)Maintenance+=30;
    if(L.Policy==Trade)Maintenance+=25;
    if(S.Difficulty==0)Maintenance=Maintenance*3/4;
    if(S.Difficulty==2)Maintenance=Maintenance*3/2;
    if(Maintenance)Change(Upkeep,-Maintenance);
    if(Wages)Change(Payroll,-Wages);
    if(Rent)Change(Lease,Rent);
    int Fees=L.Visitors*(8+S.Fame/20)+L.Booking*(Activity?32:13);
    if(Fees)Change(Guests,Fees);
    if(S.Weather==Gale&&S.Resilience==0)
    {
        int Bill=FMath::Max(0,50+L.People.Num()*2-20*L.Total(Grove)-30*L.Total(Beacon));
        if(Bill){Change(Events,-Bill);Log(FString::Printf(TEXT("%s风灾维修花费 %d 元。"),Isle[L.Id],Bill));}
    }
    if(L.Clean<30)Award(0,-2);
    else if(L.Happy()>=70&&L.Visitors>=4)Award(3,1);
    L.LastProduced=0;
}
int FSim::FreightFee(int Q)const{return 8+Q*2;}
int FSim::Permit(int I)const{return I==1?1200:I==2?1650:0;}
bool FSim::Travel(int Target)
{
    if(Target==S.Local||Target<0||Target>=Islands)return Fail(TEXT("请在航海图上选择另一座岛"));
    if(S.Insolvent)return Fail(TEXT("经营已暂停，先处理债务，再安排旅程"));
    if(S.Minute+TripMinutes>Dusk)return Fail(TEXT("客轮每程需要 30 分钟，今天来不及靠岸了，明早再出发吧"));
    if(!S.Lands[Target].Owned)
    {
        if(!S.Lands[0].Built(Station))return Fail(TEXT("先在主岛海岸建成渡轮站"));
        if(!CanPay(Permit(Target)))return false;
        Change(Construction,-Permit(Target));Setup(Target);Tours(S.Lands[Target]);
        Award(60,5);
        Log(FString(TEXT("客轮首次抵达"))+Isle[Target]+TEXT("。这里也有独立的市场与岛仓。"),true);
    }
    FishingPending=false;FishingIsland=-1;
    S.Local=Target;
    auto& L=Here();
    S.Player=Pt(Map().Approach(L.Dock,{0,0}));
    ++SceneRevision;
    Report(FString::Printf(TEXT("已靠岸  ·  %s  ·  航程 %d 分钟"),Isle[Target],TripMinutes));
    Progress(TripMinutes);
    return true;
}
bool FSim::Dispatch(int Source,int Target,int I,int N)
{
    if(!S.Lands.IsValidIndex(Source)||!S.Lands.IsValidIndex(Target)||Source==Target||I<0||I>=GrainSeed||N<1||N>120)return Fail(TEXT("航线参数无效"));
    auto& A=S.Lands[Source];auto& B=S.Lands[Target];
    if(!A.Owned||!B.Owned)return Fail(TEXT("请先开通两端港口"));
    if(!A.Built(Station))return Fail(TEXT("出发港需要渡轮站"));
    if(A.Stocks[I]<N)return Fail(TEXT("发货岛仓存量不足"));
    if(B.StockTotal()+Pending(S,Target)+N>B.StockCap())return Fail(TEXT("目的岛仓位已满，已计入在途商品"));
    int Fee=FreightFee(N);
    if(!CanPay(Fee))return false;
    A.Stocks[I]-=N;Change(Freight,-Fee);
    FTICargo& C=S.Cargo.AddDefaulted_GetRef();C.From=Source;C.To=Target;C.Item=I;C.Qty=N;
    C.Tick=C.MaxTicks=4+FMath::Abs(Source-Target)+N/18;
    C.Path={A.Dock,B.Dock};
    Report(FString::Printf(TEXT("货轮启程  ·  %d 小时后抵达%s"),C.Tick,Isle[Target]));return true;
}
bool FSim::Route(int Target,int I,int N)
{
    auto& L=Here();
    if(!N){L.ShipTo=-1;L.ShipBatch=0;Report(TEXT("已取消每日航线"));return true;}
    if(!S.Lands.IsValidIndex(Target)||!S.Lands[Target].Owned||Target==L.Id||I<0||I>=GrainSeed||N<0||N>120||!L.Built(Station))return Fail(TEXT("航线两端必须开通，出发地需渡轮站"));
    L.ShipTo=Target;L.ShipItem=I;L.ShipBatch=N;
    Report(TEXT("已预约每日 09:00 发船，优先保留安全库存"));return true;
}
}


