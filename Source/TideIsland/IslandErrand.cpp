#include "IslandErrand.h"
#include "HarborErrand.h"
#include "IslandFestival.h"
#include "IslandFestivalSite.h"
#include "IslandModules.h"
#include "IslandParty.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandStorm.h"

namespace Tide
{
static int Chance(const FSim& G,int Range,int Salt){uint32 X=uint32(G.S.WeatherSeed)*2654435761u+uint32(G.S.Day)*92821u+uint32(G.S.Minute)*131u+uint32(Salt)*7919u;X^=X>>15;X*=2246822519u;X^=X>>13;return int(X%uint32(FMath::Max(1,Range)));}
int FErrand::Rank()const{int N=1;for(const auto& One:Field)N+=Home>0?One.Home>0&&One.Home<Home:One.Home>0||One.Way>Mine;return N;}
int FErrand::Stars()const
{
    if(Mode==Race){const int R=Rank();return Home<=0?0:R==1?3:R<=3?2:1;}
    const int All=FMath::Max(1,Drops.Num()),Done=Made();
    return Done==All?(Bumps<=2&&Left()>Limit*.15?3:2):Done*2>=All?1:0;
}
int FErrand::Nearest()const
{
    int Best=-1;double Close=1.e9;
    for(int I=0;I<Drops.Num();++I)if(!Drops[I].Done)if(const double D=FVector2D::Distance(At,Drops[I].At);D<Close){Close=D;Best=I;}
    return Best;
}
FVector2D FErrand::Along(double Tiles)const
{
    if(Course.Num()<2)return Course.Num()?Course[0]:FVector2D::ZeroVector;
    for(int I=1;I<Course.Num();++I)if(Tiles<=Far[I]||I==Course.Num()-1)
    {
        const double Long=FMath::Max(1.e-3,Far[I]-Far[I-1]);return FMath::Lerp(Course[I-1],Course[I],FMath::Clamp((Tiles-Far[I-1])/Long,0.,1.));
    }
    return Course.Last();
}
void FErrand::Tick(const FSim& G,FVector2D Steer,bool Fast,double Dt)
{
    Shake=FMath::Max(0.,Shake-Dt*3.);
    if(Stage==1){Clock+=Dt;if(Clock>=CountIn){Clock=0;Stage=2;}return;}
    if(Stage!=2)return;
    Clock+=Dt;
    const auto& M=G.Maps[G.S.Local];const int Isle_=G.S.Local;
    Paved=M.Linked(Cell(At));
    const bool Ride=Mode!=Race,Push=!Steer.IsNearlyZero();
    Boost=Fast&&Push&&Battery>.01;
    Battery=FMath::Clamp(Battery+(Boost?(Ride?-.30:-.16):(Ride?.10:.055))*Dt,0.,1.);
    const double Top=(Ride?(Paved?4.3:2.3):(Paved?2.55:1.9))*(Boost?1.42:1.);
    double Pace=Way.Size();
    const double Before=Yaw;
    if(Push)
    {
        // The bars turn to where the stick points, more slowly the faster it goes. A sharp corner costs speed.
        const double Off=FMath::FindDeltaAngleDegrees(Yaw,FMath::RadiansToDegrees(FMath::Atan2(Steer.Y,Steer.X)));
        const double Rate=Ride?FMath::Lerp(460.,215.,FMath::Clamp(Pace/6.,0.,1.)):620.;
        Yaw=FRotator::NormalizeAxis(Yaw+FMath::Clamp(Off,-Rate*Dt,Rate*Dt));
        const double Want=Top*FMath::Max(.3,FMath::Cos(FMath::DegreesToRadians(FMath::Min(90.,FMath::Abs(Off)))));
        Pace+=(Want-Pace)*FMath::Min(1.,Dt*(Want>Pace?(Ride?2.7:5.):4.2));
    }
    else Pace*=FMath::Exp(-Dt*(Ride?2.1:6.));
    const double Turned=Dt>1.e-5?FMath::FindDeltaAngleDegrees(Before,Yaw)/Dt:0;
    Lean+=(FMath::Clamp(Turned*Pace*.022,-26.,26.)-Lean)*FMath::Min(1.,Dt*8.);
    const FVector2D Ahead(FMath::Cos(FMath::DegreesToRadians(Yaw)),FMath::Sin(FMath::DegreesToRadians(Yaw)));
    Way+=(Ahead*Pace-Way)*(1.-FMath::Exp(-Dt*(Ride?(Paved?8.5:4.):14.)));
    // Walls, water and planters. Slides along what it can.
    auto Free=[&](FVector2D P){return M.Stand(P)&&Coast(Isle_,P)>.24;};
    const FVector2D Step=Way*Dt;
    if(Free(At+Step))At+=Step;
    else
    {
        const bool X=Free(At+FVector2D(Step.X,0)),Y=Free(At+FVector2D(0,Step.Y));
        const double Hit=Way.Size();
        if(X){At.X+=Step.X;Way.Y*=-.15;}else if(Y){At.Y+=Step.Y;Way.X*=-.15;}else Way*=-.28;
        if(Ride&&Hit>2.4&&Shake<.35){++Bumps;Hard=false;Shake=1;Way*=.55;}
    }
    // Cars do not give way to somebody who rides into them.
    if(Ride)for(const auto& Car:Cars)
    {
        const FVector2D Near=FMath::ClosestPointOnSegment2D(At,Car.At-Car.Along*Car.Half,Car.At+Car.Along*Car.Half);FVector2D Off=At-Near;const double Away=Off.Size(),Keep=Car.Wide+.075;
        if(Away>=Keep)continue;
        Off=Away>1.e-4?Off/Away:FVector2D(-Car.Along.Y,Car.Along.X);const FVector2D Out=Near+Off*Keep;if(Free(Out))At=Out;
        const double Into=-FVector2D::DotProduct(Way,Off);if(Into>0)Way+=Off*Into*1.35;
        if(Into>1.1&&Shake<.35){++Bumps;++Knocks;Hard=true;Shake=1;Way*=.6;}
    }
    if(Ride)
    {
        for(int I=0;I<Drops.Num();++I)if(auto& Drop=Drops[I];!Drop.Done&&FVector2D::Distance(At,Drop.At)<.82)
        {
            Drop.Done=true;Drop.Took=Clock;Last=I;Ring=Clock;Battery=FMath::Min(1.,Battery+.3);
            Drop.Tip=20+FMath::RoundToInt(50.*FMath::Clamp(Left()/Limit,0.,1.))+FMath::Max(0,10-Bumps*3);
        }
        if(Nearest()<0||Clock>=Limit)Stage=3;
        return;
    }
    // The run: everybody keeps to the course, the player has to pass it in order.
    if(Home<=0)
    {
        while(Mine<Far.Last()-.01&&FVector2D::Distance(At,Along(Mine))<1.15)Mine+=.2;
        if(Mine>=Far.Last()-.21){Home=Clock;Ring=Clock;}
    }
    for(auto& One:Field)if(One.Home<=0)
    {
        // Nobody runs evenly, and those behind try a little harder.
        const double Mood_=1.+.07*FMath::Sin(Clock*.35+One.Sway)+(One.Way<Mine-6?.05:One.Way>Mine+9?-.05:0.);
        One.Way+=One.Pace*Mood_*Dt;if(One.Way>=Far.Last())One.Home=Clock;
    }
    if(Clock>=Limit||(Home>0&&Clock>Home+2.2))Stage=3;
}
static FVector2D FrontOf(const FTIPlace& B,double Out)
{
    const FVector Local=FRotator(0,B.Turn*90.,0).RotateVector(FVector(-Out,0,0));return Pt(B.Cell)+FVector2D(Local.X,Local.Y);
}
FString ErrandIssue(const FSim& G,int Id)
{
    const auto* Place=G.Here().ById(Id);const auto& S=G.S;
    if(!Place||Place->Kind!=ParcelStation)return TEXT("需快递驿站");
    if(!Place->Ready())return TEXT("驿站已停业");
    if(StormIndoors(S)||S.Weather==Gale)return TEXT("大风暂停配送");
    if(S.Minute>=20*60)return TEXT("20:00 后停止配送");
    if(S.Energy<12)return TEXT("体力不足");
    if(const auto* Shop=ShopOf(S,*Place);Shop&&Shop->Cover>S.Minute)return TEXT("休息中");
    return FString();
}
bool OpenErrand(FSim& G,int Id,FErrand& R)
{
    if(const FString Issue=ErrandIssue(G,Id);!Issue.IsEmpty())return G.Fail(Issue);
    const auto& L=G.Here();const auto& M=G.Maps[L.Id];const auto* Home=L.ById(Id);
    R=FErrand();R.Mode=FErrand::Parcels;R.Place=Id;
    // Start on the street in front of the station.
    R.At=Pt(M.Approach(Home->Cell,Cell(FrontOf(*Home,1.))));if(!M.Stand(R.At))R.At=G.S.Player;
    struct FDoor {int Place;FVector2D At;double Yaw;};TArray<FDoor> Doors;
    const int Area=M.Components.Num()==FMap::Size&&FMap::Inside(Cell(R.At))?M.Components[FMap::Id(Cell(R.At))]:-1;
    for(const auto& B:L.Places)
    {
        if(B.Id==Id||B.Hours||!(IsHome(B.Kind)||(Sells(B.Kind)&&Plans[B.Kind].Jobs)))continue;
        FVector2D At=FrontOf(B,.68);if(!M.Stand(At))At=Pt(M.Approach(B.Cell,Cell(R.At)));
        if(!M.Stand(At)||FVector2D::Distance(At,Pt(B.Cell))>1.6||FVector2D::Distance(At,R.At)<3.)continue;
        if(Area>=0&&M.Components[FMap::Id(Cell(At))]!=Area)continue;
        const FVector2D In=Pt(B.Cell)-At;Doors.Add({B.Id,At,FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X))});
    }
    if(Doors.Num()<2)return G.Fail(TEXT("暂无快件"));
    // The first at random, the others as far from each other as the town allows, but no further than a battery lasts.
    const int Wanted=FMath::Clamp(3+Doors.Num()/6,3,5);
    int First=Chance(G,Doors.Num(),1);
    TArray<int> Chosen;Chosen.Add(First);
    while(Chosen.Num()<FMath::Min(Wanted,Doors.Num()))
    {
        int Best=-1;double Score=-1;
        for(int I=0;I<Doors.Num();++I)
        {
            if(Chosen.Contains(I))continue;
            double Close=1.e9;for(int K:Chosen)Close=FMath::Min(Close,FVector2D::Distance(Doors[I].At,Doors[K].At));
            const double V=FMath::Min(Close,9.)+Chance(G,30,20+I+Chosen.Num()*40)*.1-FMath::Max(0.,FVector2D::Distance(Doors[I].At,R.At)-16.)*.7;
            if(V>Score){Score=V;Best=I;}
        }
        if(Best<0)break;Chosen.Add(Best);
    }
    for(int I:Chosen)
    {
        auto& Drop=R.Drops.AddDefaulted_GetRef();Drop.Place=Doors[I].Place;Drop.At=Doors[I].At;Drop.Yaw=Doors[I].Yaw;
        for(const auto& P:L.People)if(P.Home==Drop.Place||P.Work==Drop.Place){Drop.Person=P.Id;if(P.Home==Drop.Place)break;}
    }
    // Time: a round trip by the shortest hops, with something to spare.
    double Long=0;FVector2D From=R.At;TArray<int> Open;for(int I=0;I<R.Drops.Num();++I)Open.Add(I);
    while(Open.Num())
    {
        int Pick=0;for(int I=1;I<Open.Num();++I)if(FVector2D::Distance(From,R.Drops[Open[I]].At)<FVector2D::Distance(From,R.Drops[Open[Pick]].At))Pick=I;
        const auto& Next=R.Drops[Open[Pick]];const int Steps=M.Path(Cell(From),Cell(Next.At)).Num();
        Long+=FMath::Max(double(Steps),FVector2D::Distance(From,Next.At));From=Next.At;Open.RemoveAt(Pick);
    }
    R.Limit=FMath::Clamp(FMath::CeilToDouble((Long/2.6+16.)/5.)*5.,40.,120.);
    const FVector2D Look=R.Drops[R.Nearest()].At-R.At;R.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Look.Y,Look.X));
    R.Stage=1;return true;
}
static const FTIPlace* IceHouse(const FSim& G){for(const auto& B:G.S.Lands[0].Places)if(B.Kind==Warehouse&&B.Ready())return &B;return nullptr;}
static bool WantsIce(const FTIPlace& B){return !B.Hours&&!B.Owner&&Plans[B.Kind].Jobs&&Sells(B.Kind)&&(B.Kind==JuiceBar||B.Kind==Cafe||B.Kind==Kitchen||B.Kind==Barbecue||B.Kind==Market||B.Kind==Bakery);}
FString RestockIssue(const FSim& G)
{
    const auto& S=G.S;if(FestivalOn(S.Day)!=MayDay)return TEXT("美食周期间开放");
    if(S.Local!=0)return TEXT("仅限潮汐岛");if(PartyPlayed(G))return TEXT("今日已完成");
    if(StormIndoors(S)||S.Weather==Gale)return TEXT("大风暂停配送");
    if(!IceHouse(G))return TEXT("需仓库");
    int Shops=0;for(const auto& B:S.Lands[0].Places)Shops+=WantsIce(B);if(Shops<2)return TEXT("店铺不足 2 家");
    if(S.Minute<9*60||S.Minute>=19*60)return TEXT("9:00–19:00");
    return S.Energy<15?FString(TEXT("体力不足")):FString();
}
bool OpenRestock(FSim& G,FErrand& R)
{
    if(const FString Issue=RestockIssue(G);!Issue.IsEmpty())return G.Fail(Issue);
    const auto& L=G.S.Lands[0];const auto& M=G.Maps[0];const auto* Home=IceHouse(G);
    R=FErrand();R.Mode=FErrand::Ice;R.Place=Home->Id;R.At=Pt(M.Approach(Home->Cell,Cell(FrontOf(*Home,1.))));if(!M.Stand(R.At))R.At=G.S.Player;
    struct FDoor {int Place;FVector2D At;double Yaw,Far;};TArray<FDoor> Doors;
    const int Area=M.Components.Num()==FMap::Size&&FMap::Inside(Cell(R.At))?M.Components[FMap::Id(Cell(R.At))]:-1;
    for(const auto& B:L.Places)if(WantsIce(B))
    {
        FVector2D At=FrontOf(B,.68);if(!M.Stand(At))At=Pt(M.Approach(B.Cell,Cell(R.At)));
        if(!M.Stand(At)||FVector2D::Distance(At,Pt(B.Cell))>1.6||(Area>=0&&M.Components[FMap::Id(Cell(At))]!=Area))continue;
        const FVector2D In=Pt(B.Cell)-At;Doors.Add({B.Id,At,FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X)),FVector2D::Distance(At,R.At)});
    }
    if(Doors.Num()<2)return G.Fail(TEXT("店铺不足 2 家"));
    Doors.Sort([](const FDoor& A,const FDoor& B){return A.Far<B.Far;});
    double Long=0;FVector2D From=R.At;
    for(int I=0;I<FMath::Min(5,Doors.Num());++I)
    {
        auto& Drop=R.Drops.AddDefaulted_GetRef();Drop.Place=Doors[I].Place;Drop.At=Doors[I].At;Drop.Yaw=Doors[I].Yaw;for(const auto& P:L.People)if(P.Work==Drop.Place){Drop.Person=P.Id;break;}
        Long+=FMath::Max(double(M.Path(Cell(From),Cell(Drop.At)).Num()),FVector2D::Distance(From,Drop.At));From=Drop.At;
    }
    R.Limit=FMath::Clamp(FMath::CeilToDouble((Long/2.6+15.)/5.)*5.,40.,120.);
    const FVector2D Look=R.Drops[R.Nearest()].At-R.At;R.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Look.Y,Look.X));R.Stage=1;return true;
}
FString RaceIssue(const FSim& G)
{
    const auto& S=G.S;
    if(FestivalOn(S.Day)!=IslandRun)return TEXT("环岛跑未开始");
    if(S.Local!=0)return TEXT("仅限潮汐岛");
    if(S.Perks.Feats.IsValidIndex(FeatRaceDay)&&S.Perks.Feats[FeatRaceDay]==S.Day)return TEXT("今日已完成");
    if(S.Minute<9*60||S.Minute>=19*60)return TEXT("9:00–19:00");
    if(S.Weather==Gale)return TEXT("大风延期");
    if(S.Energy<20)return TEXT("体力不足");
    return FString();
}
TArray<FVector2D> RaceCourse(const FSim& G,FString* Why)
{
    TArray<FVector2D> Lap;auto No=[&](const TCHAR* Text){if(Why)*Why=Text;return TArray<FVector2D>();};const auto& L=G.S.Lands[0];const auto& M=G.Maps[0];
    // A loop along the roads: the outermost bit of street in each direction, joined up.
    FVector2D Middle=FVector2D::ZeroVector;TArray<FIntPoint> Roads_;
    const FIntPoint Start=M.Approach(FestivalGround(G),Cell(G.S.Player));const bool Known=M.Components.Num()==FMap::Size;
    for(const auto& B:L.Places)if(IsRoad(B.Kind)&&M.Walk(B.Cell)&&(!Known||M.Components[FMap::Id(B.Cell)]==M.Components[FMap::Id(Start)])){Roads_.Add(B.Cell);Middle+=Pt(B.Cell);}
    if(Roads_.Num()<14)return No(TEXT("道路过短"));
    Middle/=Roads_.Num();
    TArray<FIntPoint> Posts;constexpr int Sectors=6;
    for(int K=0;K<Sectors;++K)
    {
        const double A=2*PI*K/Sectors;const FVector2D Way(FMath::Cos(A),FMath::Sin(A));int Best=-1;double Out=1.5;
        for(int I=0;I<Roads_.Num();++I){const FVector2D D=Pt(Roads_[I])-Middle;const double Along_=FVector2D::DotProduct(D,Way),Off=FMath::Abs(FVector2D::CrossProduct(D,Way));if(Along_-Off*.8>Out&&Along_<15.){Out=Along_-Off*.8;Best=I;}}
        if(Best>=0)Posts.AddUnique(Roads_[Best]);
    }
    if(Posts.Num()<2)return No(TEXT("道路过短"));
    TArray<FIntPoint> Way;Way.Add(Posts[0]);
    for(int I=0;I<Posts.Num();++I)for(const auto& Step:M.Path(Posts[I],Posts[(I+1)%Posts.Num()]))if(Way.Last()!=Step)Way.Add(Step);
    // Everybody starts and comes home under one arch: on a straight street without a junction, near the lawn where the crowd is, with grass beside it.
    const int N=Way.Num()-1;if(N<8)return No(TEXT("道路过短"));
    const auto& Green=Fest::Lawn(G,IslandRun);const FVector2D Goal=Green.Wide?Green.Tile(-Green.Deep*250.,0):Pt(FestivalGround(G));int First=0;double Least=1e9;
    auto Plain=[&](FIntPoint C,FIntPoint Along_){int Streets=0;for(const auto& D:Cardinal){const auto* B=L.At(C+D);Streets+=B&&IsRoad(B->Kind);}return Streets==2&&L.At(C+Along_)&&L.At(C-Along_)&&IsRoad(L.At(C+Along_)->Kind)&&IsRoad(L.At(C-Along_)->Kind);};
    for(int I=0;I<N;++I)
    {
        const FIntPoint A=Way[I],B=Way[(I+1)%N],D=B-A;if(FMath::Abs(D.X)+FMath::Abs(D.Y)!=1||!Plain(A,D)||!Plain(B,D))continue;
        const FIntPoint Side(-D.Y,D.X);int Twice=0,Built=0;for(int J=0;J<N;++J)Twice+=Way[J]==A;for(int S:{-1,1})for(const FIntPoint& C:{A,B})if(const auto* X=L.At(C+Side*S))Built+=!IsRoad(X->Kind);
        const double Cost=FVector2D::Distance(Pt(A),Goal)+(Twice-1)*5.+Built*1.3;if(Cost<Least){Least=Cost;First=I;}
    }
    if(Least<1e9){Lap.Add((Pt(Way[First])+Pt(Way[(First+1)%N]))*.5);for(int I=1;I<=N;++I)Lap.Add(Pt(Way[(First+I)%N]));Lap.Add(FVector2D(Lap[0]));}
    else for(const auto& Step:Way)Lap.Add(Pt(Step));
    return Lap;
}
bool OpenRace(FSim& G,FErrand& R)
{
    if(const FString Issue=RaceIssue(G);!Issue.IsEmpty())return G.Fail(Issue);
    FString Why;auto Course=RaceCourse(G,&Why);if(Course.IsEmpty())return G.Fail(Why);
    R=FErrand();R.Mode=FErrand::Race;R.Place=0;R.Course=MoveTemp(Course);
    // Short islands run it twice.
    auto Measure=[&]{R.Far.Reset();double Sum=0;for(int I=0;I<R.Course.Num();++I){if(I)Sum+=FVector2D::Distance(R.Course[I-1],R.Course[I]);R.Far.Add(Sum);}return Sum;};
    double Long=Measure();if(Long<8.)return G.Fail(TEXT("道路过短"));
    if(Long<60.){const auto Once=R.Course;for(int I=1;I<Once.Num();++I)R.Course.Add(Once[I]);Long=Measure();}
    R.At=R.Course[0];const FVector2D Look=R.Along(1.5)-R.At;R.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Look.Y,Look.X));
    static const double Paces[]={2.86,2.72,2.56,2.42,2.25};
    for(int I=0;I<5;++I){FRunner One;One.Pace=Paces[I]+Chance(G,10,50+I)*.006;One.Sway=I*1.7;One.Look=Chance(G,99999,60+I);One.Way=-.35*I;R.Field.Add(One);}
    R.Limit=FMath::Clamp(Long/1.7,40.,240.);R.Stage=1;return true;
}
FErrandPay CloseErrand(FSim& G,FErrand& R)
{
    FErrandPay Pay;auto& S=G.S;auto& L=G.Here();
    if(R.Stage!=3){R.Stage=0;return Pay;}
    const int Stars=R.Stars();
    if(R.Mode==FErrand::Ice)
    {
        // Cold drinks again: the shops that got some are quicker for three hours, and people notice.
        for(const auto& Drop:R.Drops)if(Drop.Done)if(const auto* Place=L.ById(Drop.Place)){auto& Shop=OpenShop(G,0,*Place);Shop.Cover=FMath::Max(Shop.Cover,S.Minute+180);Shop.Help=12;RateShop(Shop,4.8);}
        const auto Got=PartyReward(G,MayDay,Stars,R.Tips());Pay.Yuan=Got.Yuan;Pay.Fame=Got.Fame;R.Stage=0;++G.Revision;return Pay;
    }
    if(R.Mode==FErrand::Parcels)
    {
        Pay.Yuan=R.Tips();
        if(auto* Place=L.ById(R.Place))
        {
            auto& Shop=OpenShop(G,L.Id,*Place);
            Shop.Till+=Pay.Yuan;Shop.Today.Revenue+=Pay.Yuan;Shop.Today.Served+=R.Made();Shop.Cover=S.Minute+90;Shop.Help=0;
            for(int I=0;I<2;++I)RateShop(Shop,2.4+Stars*.85);
        }
        for(const auto& Drop:R.Drops)if(auto* P=L.Person(Drop.Person)){P->Mood=FMath::Clamp(P->Mood+(Drop.Done?4:-2),1,100);if(Drop.Done)P->Affinity=FMath::Min(100,P->Affinity+2);}
        S.Energy=FMath::Max(0,S.Energy-12);G.Award(4+Stars*4,Stars==3?1:0);
        G.Emit(EHappen::ErrandDone,Stars,R.Made(),R.Place);
    }
    else
    {
        const int Rank=R.Home>0?R.Rank():6;static const int Prize[]={0,100,60,40,20,10,5}; // tens of yuan
        static const int Fame[]={0,4,3,2,1,1,0};
        Pay.Yuan=Prize[FMath::Clamp(Rank,1,6)]*10;Pay.Fame=Fame[FMath::Clamp(Rank,1,6)];
        G.Change(Events,Pay.Yuan/10);S.Energy=FMath::Max(0,S.Energy-20);G.Award(10+Stars*8,Pay.Fame);
        S.Perks.Feats.SetNumZeroed(CountFeats);S.Perks.Feats[FeatRaceDay]=S.Day;
        G.Emit(EHappen::ErrandDone,10+Rank,Stars,0);
        S.Festivals.PlayedDay=S.Day;S.Festivals.BestStars.SetNumZeroed(CountFestivals);S.Festivals.BestStars[IslandRun]=FMath::Max(S.Festivals.BestStars[IslandRun],Stars);
    }
    R.Stage=0;++G.Revision;return Pay;
}
struct FErrandModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Errand");}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::ErrandCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::ErrandPages(UI,Page);}
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::ErrandTick(P,Dt);}
    void Cast(AIslandCaptain& P,double Time)override{Harbor::ErrandCast(P,Time);}
    void Animate(AIslandCaptain& P,Clay::Batch& M,double Time)override{Harbor::ErrandProps(P,M,Time);}
};
FModule& ErrandModule()
{
    static FErrandModule Module;
    return Module;
}
}
