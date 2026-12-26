#include "IslandStorm.h"
#include "HarborWeather.h"
#include "IslandBuildKit.h"
#include "IslandBuildProps.h"
#include "HarborHUD.h"
#include "IslandCaptain.h"
#include "IslandFestival.h"
#include "IslandGroup.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandVisitors.h"

namespace Tide
{
const FGuard Guards[CountGuards]={
 {TEXT("停航"),TEXT("减少滞留游客"),int(Harbor::Boat)},
 {TEXT("门窗加固"),TEXT("损坏 −50%"),int(Harbor::Tools)},
 {TEXT("全面加固"),TEXT("损坏 −88%"),int(Harbor::Hammer)},
 {TEXT("储备物资"),TEXT("滞留满意度 +"),int(Harbor::Crate)},
 {TEXT("疏散游客"),TEXT("全额退票，减少滞留"),int(Harbor::Bed)}
};
static const TCHAR* const StormWords[]={TEXT("年糕"),TEXT("海带"),TEXT("电饭锅"),TEXT("汤圆"),TEXT("拖鞋"),TEXT("榴莲"),TEXT("花卷"),TEXT("抱枕"),TEXT("豆花"),TEXT("纸箱"),TEXT("泡芙"),TEXT("秋裤")};
const TCHAR* StormWord(const FTIStorm& Storm){return StormWords[FMath::Abs(Storm.Name)%UE_ARRAY_COUNT(StormWords)];}
FString StormName(const FTIStorm& Storm){return FString::Printf(TEXT("台风“%s”"),StormWord(Storm));}
static int Fate(const FSim& G,int Range,int Salt){uint32 X=uint32(G.S.WeatherSeed)*2654435761u+uint32(G.S.Day)*40503u+uint32(G.S.Minute)*97u+uint32(Salt)*7919u;X^=X>>15;X*=2246822519u;X^=X>>13;return int(X%uint32(FMath::Max(1,Range)));}

int StormWeather(const FTISession& S,int Day)
{
    const auto& X=S.Storm;
    if(X.Phase!=StormWatch&&X.Phase!=StormLanding)return -1;
    if(Day==X.Lands-1)return Cloudy;
    if(Day==X.Lands+1&&S.Day>=X.Lands)return X.Turn==TurnAway?-1:Cloudy;
    if(Day!=X.Lands)return -1;
    // Beforehand the forecast only knows the odds.
    if(S.Day<Day)return X.Odds>=50?Gale:Showers;
    return X.Turn==TurnHit?Gale:X.Turn==TurnBrush?Showers:Sunny;
}
bool BoatsHalted(const FTISession& S,int Day)
{
    const auto& X=S.Storm;
    if(X.Phase!=StormWatch&&X.Phase!=StormLanding)return false;
    if(Day==X.Lands&&X.Turn==TurnHit&&S.Day>=Day)return true;
    return (X.Guard&1<<GuardBoats)&&(Day==X.Lands-1||Day==X.Lands);
}
bool CutOff(const FSim& G,const FTILand& L)
{
    const auto& X=G.S.Storm;
    if((X.Phase==StormWatch||X.Phase==StormLanding)&&X.Lands==G.S.Day&&X.Turn==TurnHit)return true;
    return G.S.Weather==Gale&&!L.Built(Beacon);
}
bool StormEye(const FTISession& S){return S.Storm.Phase==StormLanding&&S.Minute>=EyeFrom&&S.Minute<EyeTo;}
bool StormIndoors(const FTISession& S){return S.Storm.Phase==StormLanding&&S.Minute>=StormFrom&&S.Minute<StormTo&&!StormEye(S);}
int Exposure(const FTIPlace& B)
{
    switch(B.Kind)
    {
    case Barbecue:case Camp:return 90;case Beach:case Cinema:return 80;case Greenhouse:case PhotoSign:return 70;case Pier:case Ferris:return 55;
    case Solar:case JuiceBar:case EbikeDock:return 45;case Wind:case SurfShop:return 38;case Kitchen:case Farm:case Orchard:return 32;
    case Field:case Garden:case Park:case Lamp:case Vending:return 0;
    default:return IsRoad(B.Kind)?0:IsHome(B.Kind)?12:Plans[B.Kind].Cost>=300?10:22;
    }
}
int LooseLeft(const FTIStorm& X){int N=0;for(const auto& Thing:X.Loose)N+=Thing.State==0;return N;}
FVector2D StormTrack(const FTIStorm& X,double Day)
{
    // Comes up from the south-east, slows down, and goes through, past, or away. T is 0 when it is closest.
    const double T=Day-X.Lands,Curl=(X.Bend%7-3)*.045;
    const double Miss=X.Turn==TurnHit?0.:X.Turn==TurnBrush?.24:.62,After=FMath::Max(0.,T+1.2);
    const FVector2D Way(-.27,-.235);
    FVector2D At=Way*T;
    At+=FVector2D(-Way.Y,Way.X).GetSafeNormal()*(Curl*FMath::Sin(T*1.5)+Miss*FMath::SmoothStep(0.,1.6,After));
    return At;
}
int GuardCost(const FSim& G,int Guard)
{
    const auto& S=G.S;const auto& L=S.Lands[0];int Houses=0,People=0,Beds=0;
    for(const auto& B:L.Places)Houses+=Exposure(B)>0&&B.Hours==0;
    for(const auto& Guest:S.VisitorBook.Guests)if(Guest.Island==0){People+=Guest.Size;if(Guest.Room)Beds+=Guest.Size;}
    switch(Guard)
    {
    case GuardBoards:return FMath::Max(40,Houses*5);
    case GuardFull:return FMath::Max(120,Houses*14);
    case GuardSupplies:return 60+People*3;
    case GuardRefund:return 20+Beds*12;
    default:return 0;
    }
}
bool SetGuard(FSim& G,int Guard)
{
    auto& S=G.S;auto& X=S.Storm;
    if(Guard<0||Guard>=CountGuards)return false;
    if(X.Phase!=StormWatch)return G.Fail(X.Phase==StormLanding?TEXT("台风已登陆"):TEXT("当前无台风"));
    if(Guard==GuardBoats)
    {
        X.Guard^=1<<GuardBoats;
        const bool Off=(X.Guard&1<<GuardBoats)!=0;
        if(Off&&S.Day==X.Lands-1)S.VisitorBook.Boats.RemoveAll([](const FTIBoat& Boat){return Boat.Island==0;});
        G.Report(Off?TEXT("已停航"):TEXT("已恢复航行"));++G.Revision;return true;
    }
    if(X.Guard&1<<Guard)return G.Fail(TEXT("已完成"));
    if(Guard==GuardBoards&&X.Guard&1<<GuardFull)return G.Fail(TEXT("已全面加固"));
    const int Cost=GuardCost(G,Guard);if(!G.CanPay(Cost))return false;
    G.Change(Events,-Cost);X.Guard|=1<<Guard;
    if(Guard==GuardRefund)
    {
        // Whoever has a bed takes the next boat. They tell people about it.
        for(auto& Guest:S.VisitorBook.Guests)if(Guest.Island==0&&Guest.LastDay>=S.Day){Guest.LastDay=S.Day;Guest.LeaveAt=FMath::Min(Guest.LeaveAt>0?Guest.LeaveAt:Dusk,FMath::Max(S.Minute+60,16*60));}
        G.Award(0,1);
    }
    static const TCHAR* Said[]={TEXT(""),TEXT("门窗已加固"),TEXT("已全面加固"),TEXT("物资已储备"),TEXT("游客已疏散")};
    G.Report(Said[Guard]);++G.Revision;return true;
}
static void Scatter(FSim& G);
void PlanStorm(FSim& G,int Lands,int Turn)
{
    auto& X=G.S.Storm;const int Known=X.Weathered;
    const int Before=X.Season;X=FTIStorm();X.Started=1;X.Season=Before;X.Weathered=Known;X.Phase=StormWatch;X.Lands=Lands;X.Turn=Turn;
    X.Name=Known*5+Fate(G,12,3);X.Bend=Fate(G,97,4);X.Number=7+Known%4*2+Fate(G,3,5);
    const int Away=Lands-G.S.Day;X.Odds=Away>=3?45:Away==2?60:80;
    if(Away==1)Scatter(G);
    if(Away==0&&Turn==TurnHit){X.Phase=StormLanding;G.S.Weather=Gale;}
}
// Wherever a wind can take hold of it: in front of the shops and along the beach.
static void Scatter(FSim& G)
{
    auto& X=G.S.Storm;auto& L=G.S.Lands[0];X.Loose.Reset();
    TArray<const FTIPlace*> Fronts;
    for(const auto& B:L.Places)if(B.Hours==0&&!B.Owner&&Sells(B.Kind)&&B.Kind!=Vending)Fronts.Add(&B);
    const int Offset=Fronts.Num()?Fate(G,Fronts.Num(),8):0;
    for(int I=0;I<FMath::Min(9,Fronts.Num());++I)
    {
        const auto& B=*Fronts[(I+Offset)%Fronts.Num()];
        const FVector Out=FRotator(0,B.Turn*90.,0).RotateVector(FVector(-.66,(I%2?.3:-.3)+(Fate(G,20,20+I)-10)*.01,0));
        const FVector2D At=Pt(B.Cell)+FVector2D(Out.X,Out.Y);
        if(!G.Maps[0].Stand(At))continue;
        auto& Thing=X.Loose.AddDefaulted_GetRef();Thing.Place=B.Id;Thing.At=At;
        Thing.Kind=B.Kind==SurfShop?LooseBoards:B.Kind==Beach?LooseLounger:B.Kind==Camp?LooseChair:(I+B.Id)%3==0?LooseParasol:(I+B.Id)%3==1?LooseSign:LooseBins;
    }
    // Loungers and parasols down at the water.
    const FVector2D From=Pt(L.Dock);int Placed=0;
    for(int I=0;I<80&&Placed<4;++I)
    {
        const double A=Fate(G,628,60+I)*.01,R=2.+Fate(G,60,200+I)*.1;const FVector2D At=From+FVector2D(FMath::Cos(A),FMath::Sin(A))*R;const double D=Coast(0,At);
        if(D<.35||D>1.1||L.At(Cell(At))||!G.Maps[0].Stand(At))continue;
        if(X.Loose.ContainsByPredicate([&](const auto& Other){return FVector2D::Distance(Other.At,At)<1.4;}))continue;
        auto& Thing=X.Loose.AddDefaulted_GetRef();Thing.At=At;Thing.Kind=Placed%2?LooseParasol:LooseLounger;++Placed;
    }
    ++G.Revision;
}
static void Strew(FSim& G,int Count)
{
    auto& X=G.S.Storm;auto& L=G.S.Lands[0];X.Loose.Reset();
    TArray<const FTIPlace*> Streets;for(const auto& B:L.Places)if(IsRoad(B.Kind)&&B.Hours==0)Streets.Add(&B);
    for(int I=0;I<Count*4&&X.Loose.Num()<Count&&Streets.Num();++I)
    {
        const auto& B=*Streets[Fate(G,Streets.Num(),300+I)];
        const FVector2D At=Pt(B.Cell)+FVector2D((Fate(G,60,400+I)-30)*.01,(Fate(G,60,500+I)-30)*.01);
        if(X.Loose.ContainsByPredicate([&](const auto& Other){return FVector2D::Distance(Other.At,At)<1.2;}))continue;
        auto& Thing=X.Loose.AddDefaulted_GetRef();Thing.At=At;Thing.Kind=I%4==3?LoosePlank:LooseBranch;
    }
    L.Waste+=X.Loose.Num()*2;L.Clean=FMath::Max(0,L.Clean-X.Loose.Num());++G.Revision;
}
static void Break(FSim& G,FTIPlace& B)
{
    auto& X=G.S.Storm;if(B.Hours||B.Owner)return;
    B.Repair=true;B.Upgrade=true;B.Hours=3+B.Level*2;B.Priority=2;B.Status=TEXT("维修中");
    X.Bill+=FMath::Clamp(Plans[B.Kind].Cost/12,6,60);++X.Hurt;
    G.Emit(EHappen::StormDamage,B.Kind,FMath::Clamp(Plans[B.Kind].Cost/12,6,60),B.Id,B.Cell,0);
    G.Log(FString(Plans[B.Kind].Label)+TEXT("受损，维修中"),true);
}
static void Gust(FSim& G,int Hour)
{
    auto& S=G.S;auto& X=S.Storm;auto& L=S.Lands[0];
    const double Shield=X.Guard&1<<GuardFull?.12:X.Guard&1<<GuardBoards?.5:1.;
    bool Changed=false;
    // What nobody carried in flies, and not everything lands in the sea.
    for(int I=0;I<X.Loose.Num();++I)
    {
        auto& Thing=X.Loose[I];if(Thing.State||Fate(G,100,Hour*31+I)>=58)continue;
        Thing.State=2;++X.Lost;X.Bill+=5;Changed=true;
        if(Fate(G,100,Hour*37+I)<34*Shield)
        {
            FTIPlace* Near=nullptr;double Best=5.;
            for(auto& B:L.Places)if(Exposure(B)>0&&B.Hours==0&&!B.Owner)if(const double D=FVector2D::Distance(Pt(B.Cell),Thing.At);D<Best&&B.Id!=Thing.Place){Best=D;Near=&B;}
            if(Near)Break(G,*Near);
        }
    }
    int Hits=0;
    for(auto& B:L.Places)
    {
        const int Risk=Exposure(B);if(!Risk||B.Hours||B.Owner||Hits>=3)continue;
        double Chance=Risk*.075*Shield;
        for(const auto& Tree:L.Places)if(Tree.Kind==Grove&&Tree.Ready()&&Range(Tree.Cell,B.Cell)<=3){Chance*=.6;break;}
        if(Fate(G,1000,Hour*41+B.Id)<Chance*10){Break(G,B);++Hits;Changed=true;}
    }
    for(auto& B:L.Places)if(B.Kind==Field&&B.Growth>0&&Fate(G,100,Hour*43+B.Id)<9){B.Growth=B.Growth*7/10;Changed=true;}
    if(Changed){G.Rebuild(L);G.Assign(L);G.Utilities(L);++G.Revision;}
}
// The people who could not leave: what they get decides what they write.
static void Care(FSim& G)
{
    auto& S=G.S;auto& X=S.Storm;const auto& L=S.Lands[0];
    const bool Fed=X.Guard&1<<GuardSupplies,Warm=G.HasCommunityProject(1),Dark=X.Dark>S.Minute;
    for(auto& Guest:S.VisitorBook.Guests)
    {
        if(Guest.Island!=0)continue;
        int Change=-3;Change+=Fed?9:0;Change+=Guest.Room&&L.ById(Guest.Room)?2:-3;Change+=Warm?3:0;Change-=Dark&&!Fed?4:0;
        Guest.Mood=FMath::Clamp(Guest.Mood+Change,0,100);
        for(int Need:{int(NeedEat),int(NeedDrink)})if(Fed&&Guest.Wants.IsValidIndex(Need))Guest.Wants[Need]=FMath::Max(0,Guest.Wants[Need]-30);
        if(Fed&&Guest.GoodWeight<15){Guest.Good=GoodStorm;Guest.GoodWeight=15;Guest.GoodPlace=0;Guest.GoodInfo=0;}
        if(!Fed&&Guest.BadWeight<13){Guest.Bad=BadStorm;Guest.BadWeight=13;Guest.BadPlace=0;Guest.BadInfo=0;}
    }
}
static void Finish(FSim& G)
{
    auto& S=G.S;auto& X=S.Storm;
    X.Stranded=X.Praised=0;
    for(const auto& Guest:S.VisitorBook.Guests)if(Guest.Island==0){X.Stranded+=Guest.Size;if(Guest.Mood>=74)X.Praised+=Guest.Size;}
    X.Fame=(X.Praised>=10?5:X.Praised>=4?3:0)+(X.Hurt==0?3:0)-(X.Hurt>=5?2:0)-(X.Stranded>6&&X.Praised*3<X.Stranded?3:0)+(X.Guard&1<<GuardRefund?1:0);
    G.Award(X.Praised>0?20:8,X.Fame);
    if(X.Bill)G.Change(Events,-X.Bill);
    X.Unread=true;++X.Weathered;X.Phase=StormAfter;
    Strew(G,FMath::Clamp(5+X.Hurt+S.Lands[0].Total(Grove)/2,6,12));
    G.Emit(EHappen::StormPassed,TurnHit,X.Hurt);
}
bool TakeIn(FSim& G,int Index)
{
    auto& S=G.S;auto& X=S.Storm;
    if(!X.Loose.IsValidIndex(Index)||X.Loose[Index].State)return false;
    if(StormIndoors(S))return G.Fail(TEXT("禁止外出"));
    if(S.Energy<2)return G.Fail(TEXT("体力不足"));
    auto& Thing=X.Loose[Index];Thing.State=1;S.Energy-=2;++G.Revision;
    auto& L=S.Lands[0];const int Left=LooseLeft(X);
    static const TCHAR* Called[CountLoose]={TEXT("遮阳伞"),TEXT("躺椅"),TEXT("招牌"),TEXT("垃圾桶"),TEXT("冲浪板"),TEXT("露营椅"),TEXT("树枝"),TEXT("碎木板")};
    if(Thing.Kind>=LooseBranch){L.Waste=FMath::Max(0,L.Waste-2);L.Clean=FMath::Min(100,L.Clean+1);++S.TotalClean;G.Award(2);G.Give(Timber,1);G.Report(FString(Called[Thing.Kind])+TEXT("已清理  ")+(Left?FString::Printf(TEXT("剩余 %d"),Left):FString(TEXT("全部完成"))));}
    else {G.Award(2);G.Report(FString(Called[Thing.Kind])+TEXT("已固定  ")+(Left?FString::Printf(TEXT("剩余 %d"),Left):FString(TEXT("全部完成"))));}
    G.Emit(EHappen::Cleaned,-1,1,0,Cell(Thing.At),0);
    return true;
}

struct FStormModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Storm");}
    void Begin(FSim& G)override{if(!G.S.Storm.Started)G.S.Storm.Started=FMath::Max(1,G.S.Day);}
    // One in the first summer for certain, later a few more. Never on a festival.
    static void Plan(FSim& G)
    {
        auto& S=G.S;auto& X=S.Storm;const int Term=(S.Day-1)/SeasonDays+1;
        if(X.Season==Term)return;
        X.Season=Term;X.Planned=0;
        const int Quarter=(Term-1)%4;if(Quarter<2)return;       // they come in the wet half of the year
        const bool First=X.Weathered==0&&Quarter==2;
        if(!First&&Fate(G,100,9)>=(Quarter==3?70:55))return;
        X.Planned=(Term-1)*SeasonDays+(First?10:Fate(G,2,10)?10:4);
    }
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& X=S.Storm;
        Plan(G);
        if(X.Phase==StormAfter&&S.Day>=X.Lands+3){X.Phase=StormNone;X.Loose.Reset();++G.Revision;}
        if(X.Phase==StormNone&&X.Planned>S.Day&&X.Planned-S.Day<=3)
        {
            const int Lands=X.Planned;X.Planned=0;
            const int Luck=Fate(G,100,11);const int Turn=X.Weathered==0||Luck<58?TurnHit:Luck<82?TurnBrush:TurnAway;
            PlanStorm(G,Lands,Turn);X.Planned=0;
            G.Emit(EHappen::StormNear,3,X.Odds);Talk(G,TopicStorm,0,StormWord(X));
            G.Log(StormName(X)+TEXT("3 天后可能登陆"),true);
            return;
        }
        if(X.Phase!=StormWatch)return;
        const int Away=X.Lands-S.Day;
        if(Away>0)
        {
            static const int Drift[3][3]={{88,64,45},{44,52,45},{16,40,45}}; // tomorrow, in two days, in three
            X.Odds=FMath::Clamp(Drift[FMath::Clamp(X.Turn,0,2)][FMath::Clamp(Away-1,0,2)]+Fate(G,11,12)-5,8,95);
            if(Away==1){Scatter(G);Talk(G,TopicStorm,1,StormWord(X));}
            G.Emit(EHappen::StormNear,Away,X.Odds);
            return;
        }
        if(X.Turn==TurnHit){X.Phase=StormLanding;Talk(G,TopicStorm,2,StormWord(X));G.Emit(EHappen::StormNear,0,100);return;}
        // It went somewhere else.
        const bool Brushed=X.Turn==TurnBrush;
        X.Unread=true;++X.Weathered;X.Loose.Reset();X.Fame=0;X.Phase=StormAfter;++G.Revision;
        if(X.Guard&1<<GuardSupplies)for(auto& R:S.Lands[0].People)R.Mood=FMath::Min(100,R.Mood+2); // everybody gets a box of noodles
        Talk(G,TopicStorm,Brushed?5:6,StormWord(X));
        G.Log(StormName(X)+(Brushed?TEXT("擦边而过"):TEXT("已转向")),true);
        G.Emit(EHappen::StormPassed,X.Turn,0);
    }
    void Hour(FSim& G,int Hour)override
    {
        auto& S=G.S;auto& X=S.Storm;auto& L=S.Lands[0];
        if(X.Phase==StormWatch&&S.Day==X.Lands-1&&Hour>=9&&Hour<=20)
        {
            // Once there is a plan, people help.
            int Hands=X.Guard&1<<GuardFull?2:X.Guard&1<<GuardBoards?1:Hour%3==0?1:0;
            for(int I=X.Loose.Num()-1;I>=0&&Hands>0;--I)if(!X.Loose[I].State){X.Loose[I].State=1;--Hands;++G.Revision;}
        }
        if(X.Phase==StormLanding)
        {
            if(Hour==10&&!(X.Guard&1<<GuardFull)&&Fate(G,100,13)<(X.Guard&1<<GuardBoards?45:80)){X.Dark=S.Minute+(X.Guard&1<<GuardBoards?180:330);G.Emit(EHappen::Shortage,1,12,0,L.Dock,0);}
            if(Hour==13){S.Weather=Cloudy;G.Utilities(L);Talk(G,TopicStorm,3,StormWord(X));G.Emit(EHappen::StormEye,1);}
            if(Hour==15){S.Weather=Gale;G.Utilities(L);G.Emit(EHappen::StormEye,0);}
            if(Hour==10||Hour==11||Hour==12||Hour==16||Hour==17||Hour==18)Gust(G,Hour);
            if(Hour==10||Hour==12||Hour==16||Hour==18)Care(G);
            if(Hour==19){S.Weather=Showers;G.Utilities(L);Finish(G);Talk(G,TopicStorm,4,StormWord(X));}
        }
        if(X.Phase==StormAfter&&S.Day>X.Lands&&Hour>=8&&Hour<=18)
        {
            for(int I=X.Loose.Num()-1;I>=0;--I)if(!X.Loose[I].State){X.Loose[I].State=1;L.Waste=FMath::Max(0,L.Waste-2);++G.Revision;break;}
        }
    }
    double Bonus(const FSim& G,EBonus Kind,int,int Island)const override
    {
        const auto& X=G.S.Storm;if(Island!=0)return 0;
        if(Kind==EBonus::WalkSpeed&&StormIndoors(G.S))return -.38;
        if(Kind==EBonus::Service&&X.Phase==StormLanding&&X.Dark>G.S.Minute)return -.5;
        if(Kind==EBonus::Demand)
        {
            if(X.Phase==StormWatch&&X.Odds>=55)return -.12*(4-FMath::Clamp(X.Lands-G.S.Day,1,3));
            if(X.Phase==StormAfter&&X.Turn==TurnHit)return X.Praised*2>=X.Stranded&&X.Stranded>0?.12:-.15;
        }
        return 0;
    }
    bool Valid(const FTISession& S)const override
    {
        const auto& X=S.Storm;
        if(X.Phase<StormNone||X.Phase>StormAfter||X.Turn<0||X.Turn>TurnAway||X.Loose.Num()>40||X.Guard<0||X.Guard>=1<<CountGuards||X.Bill<0||X.Odds<0||X.Odds>100)return false;
        for(const auto& Thing:X.Loose)if(Thing.Kind<0||Thing.Kind>=CountLoose||Thing.State<0||Thing.State>2)return false;
        return true;
    }
    void Nearest(const AIslandCaptain& P,FVector2D Where,FActionTile& Best,double& BestDistance)const override
    {
        const auto& X=P.Game.S.Storm;if(P.Game.S.Local!=0)return;
        for(int I=0;I<X.Loose.Num();++I)if(!X.Loose[I].State)OfferThing(*this,I,X.Loose[I].At,Where,Best,BestDistance);
    }
    FString Prompt(const AIslandCaptain& P,const FActionTile& Target)const override
    {
        const auto& X=P.Game.S.Storm;if(!X.Loose.IsValidIndex(Target.Thing))return FString();
        static const TCHAR* Text[CountLoose]={TEXT("固定"),TEXT("固定"),TEXT("固定"),TEXT("固定"),TEXT("固定"),TEXT("固定"),TEXT("清理"),TEXT("清理")};
        return Text[FMath::Clamp(X.Loose[Target.Thing].Kind,0,CountLoose-1)];
    }
    bool Execute(AIslandCaptain& P,const FActionTile& Target)override
    {
        if(!TakeIn(P.Game,Target.Thing))return false;
        P.ActionTime=.5;P.Sfx(P.Game.S.Storm.Loose[Target.Thing].Kind>=LooseBranch?3:2);return true;
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::WeatherCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::WeatherPages(UI,Page);}
    void Signs(AHarborHUD& UI)override{Harbor::StormSigns(UI);}
    bool Launcher(const FSim& G,FLauncher& Out)const override{return Harbor::WeatherLauncher(G,Out);}

    // World
    static void Thing(Clay::Batch& M,int Kind,int Seed,double Lean)
    {
        using namespace Clay;using namespace Clay::Kit;
        static const uint32 Tones[]={0xff6b5b,0x14b8a6,0xffc53d,0x3d8bff};const C K=Tones[Seed%4];
        const auto Frame=M.Frame;
        switch(Kind)
        {
        case LooseParasol:M.Local({0,0,0},FRotator(Lean,0,Lean*.6),1.);Kit::Parasol(M,V::ZeroVector,88,205,K,White,4);break;
        case LooseLounger:M.Local({0,0,0},FRotator(0,0,Lean*.4),1.);Kit::Lounger(M,V::ZeroVector,0,K);break;
        case LooseSign:M.Local({0,0,0},FRotator(Lean*.7,0,0),1.);Kit::ABoard(M,V::ZeroVector,180,K,0);break;
        case LooseBins:M.Local({0,0,0},FRotator(0,0,Lean*.3),1.);Kit::SortBins(M,V::ZeroVector,180,2);break;
        case LooseBoards:for(int I=0;I<3;++I)Kit::SurfBoard(M,V(0,I*26.-26,0),190,FRotator(0,0,7+Lean*.5),Tones[(Seed+I)%4],White);break;
        case LooseChair:M.Local({0,0,0},FRotator(0,0,Lean*.5),1.);Kit::CampChair(M,V::ZeroVector,180,K);break;
        case LooseBranch:
            M.Surf=ESurf::Wood;M.Tube({-74,-12,9},{46,14,13},8,5,0x8a6547,8,true);M.Tube({-8,2,12},{34,52,26},4.5,2,0x8a6547,6,true);M.Tube({-30,-4,11},{6,-46,20},4,2,0x7c5a3e,6,true);
            M.Surf=ESurf::Leaf;for(int I=0;I<9;++I){const double A=I*2.4+Seed;M.Oval({18+FMath::Cos(A)*34,20+FMath::Sin(A)*38,20+I%3*6.},{21,16,8},I%2?0x5aa84f:0x76bf55,7,4,.2);}break;
        default:
            M.Surf=ESurf::Wood;for(int I=0;I<4;++I)M.Box({I*9.-14,I*13.-20,4.+I*3},{96,15,4},I%2?0xc99a67:0xb98755,FRotator(0,I*31.+Seed*17,I*3.));break;
        }
        M.Frame=Frame;M.Surf=ESurf::Paint;
    }
    void Decorate(const FSim& G,Clay::Batch& M)override
    {
        using namespace Clay;
        const auto& S=G.S;const auto& X=S.Storm;if(S.Local!=0||X.Phase==StormNone)return;
        for(int I=0;I<X.Loose.Num();++I)
        {
            const auto& One=X.Loose[I];if(One.State)continue;
            const auto* B=S.Lands[0].ById(One.Place);
            M.Set(WorldAt(0,One.At,1),B?B->Turn*90.:I*71.+15);Thing(M,One.Kind,I+X.Name,0);
        }
        if(!(X.Guard&(1<<GuardBoards|1<<GuardFull))||X.Phase==StormAfter)return;
        // Sandbags at every door, tape on the glass, and the big signs tied down.
        for(const auto& B:S.Lands[0].Places)
        {
            const auto* Life=B.Hours||!Exposure(B)?nullptr:Kit::LifeOf(B);if(!Life)continue;
            M.Set(LotRoot(0,B).GetLocation()-FVector(0,0,2),B.Turn*90.);
            int Doors=0;
            for(const auto& Door:Life->Doors)
            {
                if(Door.Hatch||Doors++>=2)continue;
                const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Door.Out.Y,Door.Out.X));const V Side(-Door.Out.Y,Door.Out.X,0);
                const int Count=FMath::Clamp(int(Door.Wide/34),2,5);
                M.Surf=ESurf::Cloth;
                for(int Row=0;Row<2;++Row)for(int I=0;I<Count-Row;++I)M.Oval(Door.At+Door.Out*30+Side*((I-(Count-Row-1)*.5)*36)+V(0,0,8.+Row*13),{11,19,8},Row?0xd9c79c:0xcbb888,9,5);
                if(Door.Wide>50)
                {
                    // An X of tape across the pane
                    M.Surf=ESurf::Paint;const double High=FMath::Min(Door.Top-30,150.),Half=Door.Wide*.36;const V Pane=Door.At+Door.Out*3;
                    M.Beam(Pane+Side*Half+V(0,0,34),Pane-Side*Half+V(0,0,High),6,1.2,0xf6f1df);M.Beam(Pane-Side*Half+V(0,0,34),Pane+Side*Half+V(0,0,High),6,1.2,0xf6f1df);
                }
                (void)Yaw;
            }
        }
        M.Surf=ESurf::Paint;
    }
    void Animate(AIslandCaptain& P,Clay::Batch& M,double Time)override
    {
        using namespace Clay;
        const auto& S=P.Game.S;const auto& X=S.Storm;if(S.Local!=0||P.Subtle||!StormIndoors(S))return;
        // Whatever was left outside comes by once in a while.
        int Flying=0;
        for(int I=0;I<X.Loose.Num()&&Flying<3;++I)if(X.Loose[I].State==2&&X.Loose[I].Kind<LooseBranch)
        {
            const double Lap=11.+I%4*2.3,T=FMath::Frac(Time/Lap+I*.37),Beat=FMath::FloorToDouble(Time/Lap+I*.37);++Flying;
            const FVector2D From=S.Player+FVector2D(-15+FMath::Fmod(Beat*3.7,5.),9-FMath::Fmod(Beat*5.3+I*3,14.)),At=From+FVector2D(30,-9)*T;
            const double High=90+260*FMath::Abs(FMath::Sin(T*PI*(2.3+I%3)))+T*60;
            M.Set(WorldAt(0,At,High),T*840+I*50,.95);const auto Frame=M.Frame;
            M.Local({0,0,0},FRotator(T*1500+I*40,0,T*990),1.);Thing(M,X.Loose[I].Kind,I+X.Name,0);M.Frame=Frame;
        }
    }
};
FModule& StormModule()
{
    static FStormModule Module;
    return Module;
}
}
