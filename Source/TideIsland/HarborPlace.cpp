#include "HarborPlace.h"
#include "IslandEconomics.h"
#include "HarborState.h"
#include "IslandTreasury.h"
#include "IslandServices.h"
#include "IslandClimate.h"
#include "HarborKit.h"
#include "CoastalScene.h"
#include "IslandAvatar.h"
#include "IslandOutlook.h"
#include "IslandShops.h"
#include "IslandStaff.h"
#include "IslandTown.h"
#include "IslandVisitors.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr double Pad=18;
struct FPlaceView
{
    int Armed=0;double ArmedAt=-9;                              // the second press on 拆
    int Shown=0;double Since=0;                                 // the one framed in the street
    int Id=0,Revision=-1,Minute=-1;Tide::FRunPlan Plan;         // worked out again only when something changed
    Tide::FSiteEnd End;
} Look;
bool Dull(int K){return Tide::IsRoad(K)||K==Tide::Fence||K==Tide::Garden||K==Tide::Grove;}
bool Painted(int K){return !Tide::OpenTile(K)&&K!=Tide::Grove&&K!=Tide::Fence&&K!=Tide::Wind&&K!=Tide::Solar;}
int FreeHands(const FTILand& L){int Count=0;for(const auto& R:L.People)Count+=R.Adult()&&!R.Work&&!R.AwayFor;return Count;}
TArray<const FTIPerson*> Workers(const FTILand& L,int Place){TArray<const FTIPerson*> Out;for(const auto& R:L.People)if(R.Work==Place)Out.Add(&R);return Out;}
// The page with the figures behind a shortage. What to do about it is up to the president
FFix Figures(const FSim&,int Kind,int,const TCHAR* =nullptr){return Tide::ServiceOf(Kind)>=0||Kind==Tide::Road||Kind==Tide::Lamp?FFix{TEXT("公共服务"),TEXT("Page"),int(EPage::Nation),0}:FFix{};}
// ---- one more level, as numbers
struct FGain {const TCHAR* Label;FString Now,Next;bool Cost=false;};
TArray<FGain> Gains(const FSim& G,const FTILand& L,const FTIPlace& B)
{
    using namespace Tide;
    TArray<FGain> Out;const int K=B.Kind,V=B.Level;
    auto Add=[&](const TCHAR* Label,int Now,int Next,const TCHAR* Unit_){Out.Add({Label,N(Now)+Unit_,N(Next)+Unit_});};
    if(K==Home||K==Apt)Add(TEXT("容量"),(K==Home?3:8)*V,(K==Home?3:8)*(V+1),TEXT(" 人"));
    else if(Lodging(K))Add(TEXT("床位"),BedsIn(B),BedsIn(B)/V*(V+1),TEXT(" 个"));
    else if(K==Well)Add(TEXT("供水"),24*V,24*(V+1),TEXT(""));
    else if(K==Wind)Add(TEXT("发电"),24*V,24*(V+1),TEXT(""));
    else if(K==Solar)Add(TEXT("晴天发电"),16*V,16*(V+1),TEXT(""));
    else if(K==Recycle)Add(TEXT("清运"),14*V,14*(V+1),TEXT(""));
    else if(K==Warehouse)Add(TEXT("容量"),120*V,120*(V+1),TEXT(""));
    else if(K==Station)Add(TEXT("运力"),V==1?60:100,V==1?100:160,TEXT(" 人"));
    else if(K==Field)Out.Add(V==1?FGain{TEXT("收获"),TEXT("–"),TEXT("+1")}:FGain{TEXT("生长"),TEXT("–"),TEXT("+50%")});
    else if(K==Road||K==Stop||K==Lamp){if(V<2)Out.Add({TEXT("速度"),TEXT("–"),TEXT("+30%")});}
    else if(Makes(K)&&!Sells(K)){const auto R=PlanRun(G,L,B);if(R.Each)Add(TEXT("日产量"),R.Each*R.Most,R.Each*(R.Most+1),TEXT(""));}
    else if(K==Grove)Out.Add({TEXT("环境"),TEXT("+")+N(4*V),TEXT("+")+N(4*(V+1))});
    if(Sells(K)&&!Lodging(K)&&Plans[K].Jobs){const int Now=MenuSlots(B);FTIPlace Next=B;++Next.Level;if(MenuSlots(Next)>Now)Add(TEXT("菜单"),Now,MenuSlots(Next),TEXT(""));}
    if(Plans[K].Jobs)Add(TEXT("员工"),Plans[K].Jobs+V-1,Plans[K].Jobs+V,TEXT(" 人"));
    if(K==PhotoSign||K==Duck||K==Fountain||K==Pier||K==Park||K==Garden||K==Beacon)Out.Add({TEXT("吸引力"),V==1?TEXT("–"):TEXT("+25%"),V==1?TEXT("+25%"):TEXT("+50%")});
    if(Plans[K].Upkeep&&K!=Field){FGain Pay{TEXT("维护费"),Tens(Plans[K].Upkeep*V),Tens(Plans[K].Upkeep*(V+1)),true};Out.Add(Pay);}
    return Out;
}
// ---- what stands around it
struct FNear {const FTIPlace* Place;int Worth;};
TArray<FNear> Around(const FTILand& L,FIntPoint At,int Reach=3)
{
    TArray<FNear> Out;
    for(const auto& B:L.Places)if(B.Cell!=At&&B.Ready()&&Tide::Range(B.Cell,At)<=Reach)if(const int Worth=Tide::Nudge(B.Kind))Out.Add({&B,Worth});
    Out.StableSort([](const FNear& A,const FNear& C){return FMath::Abs(A.Worth)>FMath::Abs(C.Worth);});
    return Out;
}
TArray<const FTIPlace*> HomesNear(const FTILand& L,FIntPoint At)
{
    TArray<const FTIPlace*> Out;for(const auto& B:L.Places)if(Tide::IsHome(B.Kind)&&B.Ready()&&Tide::Range(B.Cell,At)<=3)Out.Add(&B);return Out;
}
// Little marks over the neighbours, so that the list in the panel can be found in the street.
void Mark(AHarborHUD& UI,const FTILand& L,const FTIPlace& B,int Picture,uint32 Skin,double Age)
{
    FVector2D V;const double High=Tide::IsRoad(B.Kind)?230:Tide::OpenTile(B.Kind)||B.Kind==Tide::Grove?190:B.Kind==Tide::Apt?560:320;
    if(!ToScreen(UI,L.Id,Tide::Pt(B.Cell),High,V)||V.X<30||V.X>UI.W-PanelWide-50||V.Y<96||V.Y>UI.H-30)return;
    const double In=UI.Captain->Subtle?1.:Ease(Age*3.4),R=16*In;if(In<.03)return;
    const double Y=V.Y+(UI.Captain->Subtle?0.:FMath::Sin(UI.Captain->T*2.4+B.Id)*2.5);
    UI.Shade(V.X-R,Y-R,R*2,R*2,R,.22*In);UI.Dot(V.X,Y+R*1.05,3.5*In,Skin);UI.Dot(V.X,Y,R,Skin);UI.Dot(V.X,Y,R-2.2,Fresh);UI.Icon(Picture,V.X,Y,R*1.45);
}
void Thumbs(AHarborHUD& UI,double X,double Y,double Size,const TArray<const FTIPlace*>& Places,double Width)
{
    // The same kind once, with a number.
    TArray<TPair<const FTIPlace*,int>> Kinds;
    for(const auto* B:Places){auto* Known=Kinds.FindByPredicate([&](const auto& Pair){return Pair.Key->Kind==B->Kind;});if(Known)++Known->Value;else Kinds.Emplace(B,1);}
    const int Fit=FMath::Min(Kinds.Num(),int((Width+8)/(Size+8)));
    for(int I=0;I<Fit;++I)
    {
        const auto& B=*Kinds[I].Key;const double A=X+I*(Size+8);
        const FString Name=FString(Tide::Plans[B.Kind].Label)+(Kinds[I].Value>1?TEXT(" ")+N(Kinds[I].Value)+TEXT(" 个"):TEXT(""));
        const double Over=UI.Hover(A,Y,Size,Size,TEXT("Inspect"),B.Id,1,Name);
        UI.Round(A,Y-Over*2,Size,Size,13,Over>0?Leaf:Soft);UI.Drawing(B.Kind,A+Size*.5,Y+Size*.5-Over*3,Size-2+Over*4,1,B.Level);
        if(Kinds[I].Value>1){const FString Many=TEXT("×")+N(Kinds[I].Value);const double W=UI.Len(Many,11.5,0,true)+10;UI.Round(A+Size-W+3,Y-4,W,17,8.5,Sea);UI.Txt(Many,A+Size-W*.5+3,Y+4.8,11.5,White,1,0,1,true);}
    }
}
// ---- the head of the panel
struct FNow {FString Text;uint32 Back=Soft,Fore=Muted;};
FNow StateOf(const FSim& G,const FTILand& L,const FTIPlace& B,const Tide::FRunPlan& Plan)
{
    using namespace Tide;
    if(B.Hours>0)return {FString(B.Repair?TEXT("维修中 "):B.Upgrade?TEXT("升级中 "):TEXT("施工中 "))+N(B.Hours)+TEXT(" 小时"),Butter,Umber};
    if(!B.Online)return {TEXT("已关闭"),Soft,Muted};
    if(Plans[B.Kind].Jobs&&!B.Jobs&&!Sells(B.Kind)){bool Off=false;for(const auto& R:L.People)Off|=R.Work==B.Id&&R.Resting;return {Off?TEXT("休息日"):TEXT("缺人"),Blush,Brick};}
    if(IsHome(B.Kind)){const int Free=B.Capacity()-L.Occupants(B.Id);return Free>0?FNow{TEXT("空床 ")+N(Free),Butter,Umber}:FNow{TEXT("已满"),Leaf,Pine};}
    if(B.Kind==Field)return B.Crop<0?FNow{TEXT("空地"),Butter,Umber}:B.Ripe()?FNow{TEXT("可收获"),Leaf,Pine}:FNow{TEXT("生长中"),Leaf,Pine};
    if(B.Kind==Phosphate&&B.Delivered>=420*B.Level)return {TEXT("矿脉已采空"),Blush,Brick};
    if((B.Kind==Offices||B.Kind==DataCentre||B.Kind==Shipyard)&&!B.Status.IsEmpty())
    {
        const bool Bad=B.Status.StartsWith(TEXT("缺"));
        return {B.Status,Bad?Blush:Leaf,Bad?Brick:Pine};
    }
    if(Makes(B.Kind)&&!Sells(B.Kind)&&Plan.Item>=0)
    {
        switch(Plan.Hold)
        {
        case EHold::Power:return {TEXT("缺电"),Blush,Brick};
        case EHold::Water:return {TEXT("缺水"),Blush,Brick};
        case EHold::Stock:return {TEXT("缺")+FString(Goods[Plan.Lack].Label),Blush,Brick};
        case EHold::Room:return {TEXT("仓库已满"),Blush,Brick};
        case EHold::Road:return {TEXT("道路不通"),Blush,Brick};
        default:break;
        }
        return Plan.Today?FNow{N(Plan.Hour)+TEXT(" 点开工"),Leaf,Pine}:B.Output?FNow{TEXT("今日产量 ")+N(B.Output),Leaf,Pine}:FNow{TEXT("明天 ")+N(Plan.Hour)+TEXT(" 点开工"),Leaf,Pine};
    }
    if(B.Kind==Well)return L.Used>L.Capacity?FNow{TEXT("缺水"),Blush,Brick}:FNow{TEXT("正常"),Leaf,Pine};
    if(B.Kind==Wind||B.Kind==Solar)return L.Demand>L.Power?FNow{TEXT("缺电"),Blush,Brick}:FNow{TEXT("正常"),Leaf,Pine};
    if(B.Kind==Recycle){const auto Dirt=RubbishToday(G,L);return L.Waste>=30?FNow{TEXT("垃圾过多"),Blush,Brick}:Dirt.Made>Dirt.Taken?FNow{TEXT("超负荷"),Blush,Brick}:FNow{TEXT("正常"),Leaf,Pine};}
    if(Sells(B.Kind)&&!B.Owner)return Plans[B.Kind].Jobs&&!B.Jobs?FNow{TEXT("缺人"),Blush,Brick}:Lodging(B.Kind)?FNow{TEXT("营业中"),Leaf,Pine}:FNow{TEXT("营业中"),Leaf,Pine};
    if(B.Kind==Warehouse)return L.StockTotal()>=L.StockCap()?FNow{TEXT("已满"),Blush,Brick}:FNow{TEXT("剩余 ")+N(L.StockCap()-L.StockTotal()),Leaf,Pine};
    return {};
}
double Head(AHarborHUD& UI,const FPanel& S,const FSim& G,const FTILand& L,const FTIPlace& B,const Tide::FRunPlan& Plan)
{
    auto& P=*UI.Captain;const auto& Info=Tide::Plans[B.Kind];
    const double X=S.X+Pad,Y=S.Y+Pad,A=X+118;
    UI.Round(X,Y,102,102,20,Ice);UI.Drawing(B.Kind,X+51,Y+51,108,1,B.Level);
    const double Name=UI.Txt(Info.Label,A,Y+17,24,Ink,0,S.W-Pad*2-118-52-44,1,true);
    if(B.Kind!=Tide::Hall&&!B.Owner&&!Dull(B.Kind))
    {
        for(int I=0;I<3;++I)UI.Dot(A+Name+15+I*12,Y+18,4.2,I<B.Level?Sea:Rule);
        UI.Hit(A+Name+6,Y+8,44,20,NAME_None,0,0,TEXT("等级 ")+N(B.Level));
    }
    const auto State=StateOf(G,L,B,Plan);
    double Down=Y+36;
    if(!State.Text.IsEmpty()){UI.Chip(A,Down,FMath::Min(262.,UI.Len(State.Text,16,0,true)+26),State.Text,State.Back,State.Fore,28);Down+=36;}
    if(const auto* Boss=B.Owner?L.Person(B.Owner):nullptr)
    {
        FaceDot(UI,*Boss,A+13,Y+88,26,TEXT("Resident"),Boss->Id);UI.Txt(Boss->Name,A+33,Y+88,14.5,Muted,0,200);
    }
    else if(Painted(B.Kind)&&!B.Hours&&B.Kind!=Tide::Hall)
    {
        // Five coats of paint. The house next to the panel changes at once.
        static const uint32 Walls[]={0xfbfbf8,0xff9d86,0xb5bcc0,0xc99a68,0xb65a48};
        for(int I=0;I<Tide::CountStyles;++I)
        {
            const double C=A+13+I*29,Over=UI.Hover(C-14,Y+76,28,28,TEXT("LookTo"),B.Id,I,Tide::Styles[I]);const bool On=B.Style==I;
            UI.Dot(C,Y+90,12.5+Over,On?Sea:Rule);UI.Dot(C,Y+90,10.2+Over,Fresh);UI.Dot(C,Y+90,8.4+Over,Walls[I]);
        }
    }
    // The others of its kind
    int Same=0,At=0;for(const auto& Other:L.Places)if(Other.Kind==B.Kind){if(Other.Id<B.Id)++At;++Same;}
    if(Same>1&&Same<100&&!Tide::IsRoad(B.Kind)&&B.Kind!=Tide::Fence)
    {
        const double R=S.X+S.W-Pad,Cy=Y+88;
        for(int Way:{-1,1}){const double C=Way<0?R-68:R-13,Over=UI.Hover(C-14,Cy-14,28,28,TEXT("Flip"),Way,0,Way<0?TEXT("上一个"):TEXT("下一个"));UI.Dot(C,Cy,13,Soft,.6+.4*Over);Arrow(UI,C,Cy,4.6,2.3,Over>.3?Sea:Muted,Way);}
        UI.Txt(N(At+1)+TEXT("/")+N(Same),R-40.5,Cy+.5,13.5,Muted,1,30,1,true);
    }
    PanelClose(UI,S);(void)P;
    return Y+114;
}
// ---- people
double Crew(AHarborHUD& UI,double X,double Y,double W,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    const auto& Plan=Tide::Plans[B.Kind];const auto Staff=Workers(L,B.Id);
    const int Most=Plan.Jobs+B.Level-1,Target=FMath::Min(B.TargetJobs,Most);
    Heading(UI,X,Y+12,TEXT("员工"));
    const bool Mine=!B.Owner&&B.Ready();
    if(Mine)UI.Button(X+W-108,Y-3,30,30,TEXT("−"),TEXT("Jobs"),B.Id,-1,OnLight,-1,Mine&&Target>0);
    UI.Txt(N(Staff.Num())+TEXT(" / ")+N(Target),X+W-54,Y+12.5,16,Ink,1,44,1,true);
    if(Mine)UI.Button(X+W-30,Y-3,30,30,TEXT("+"),TEXT("Jobs"),B.Id,1,OnLight,-1,Mine&&Target<Most);
    const int Seats=FMath::Max(Target,Staff.Num());const double Cell=FMath::Min(78.,(W-96)/FMath::Max(1,Seats));const bool Tight=Cell<52;
    for(int I=0;I<Seats;++I)
    {
        const double C=X+Cell*(I+.5),Cy=Y+59;
        if(I<Staff.Num())
        {
            const auto& R=*Staff[I];
            FaceDot(UI,R,C,Tight?Cy+(I%2?13:-9):Cy,Tight?38:46,TEXT("Resident"),R.Id,0,R.Name+TEXT("  心情 ")+N(R.Mood)+(R.Resting?TEXT("  休息"):TEXT("")));
            if(R.Resting){UI.Dot(C+17,Cy-15,10,Fresh);UI.Icon(Sleepy,C+17,Cy-15,18);}
            if(!Tight)UI.Txt(R.Name,C,Cy+33,13,Ink,1,Cell-4,1,true);
            if(!Tight)for(int Q=0;Q<Tide::StarsOf(R);++Q)UI.Icon(Star,C+(Q-(Tide::StarsOf(R)-1)*.5)*10.5,Cy+47,11);
        }
        else {const double Dy=Tight?(I%2?13:-9):0;Dashed(UI,C,Cy+Dy,Tight?17:21,Ghost);UI.Txt(TEXT("?"),C,Cy+Dy,20,Ghost,1,0,1,true);if(!Tight)UI.Txt(TEXT("缺人"),C,Cy+33,13,Brick,1,Cell-4,1,true);}
    }
    // Who gets hands and power first
    if(Mine)
    {
        const TCHAR* Words[]={TEXT("低"),TEXT("中"),TEXT("高")};const double Over=UI.Hover(X+W-88,Y+38,88,58,TEXT("Priority"),B.Id,0,TEXT("优先级"));
        UI.Round(X+W-88,Y+38,88,58,14,B.Priority==2?Butter:Soft,.7+.3*Over);
        UI.Icon(B.Priority==2?Crown:B.Priority?Friends:Sleepy,X+W-44,Y+56,24+Over*2);UI.Txt(Words[FMath::Clamp(B.Priority,0,2)],X+W-44,Y+82,14.5,B.Priority==2?Umber:Ink,1,80,1,true);
    }
    return Y+112;
}
// ---- homes
struct FGrumble {int Icon=0;FString Text,Why;FFix Fix;int Weight=0;bool Bad=true;};
TArray<FGrumble> Grumbles(const FSim& G,const FTILand& L,const FTIPlace& B,const TArray<const FTIPerson*>& Who)
{
    using namespace Tide;
    TArray<FGrumble> Out;
    // What the people in here say themselves, counted once each
    TMap<FString,FIntPoint> Said;
    for(const auto* R:Who){TArray<FMoodPart> Parts;MoodGoal(G,L,*R,&Parts);for(const auto& Part:Parts)if(Part.Value<=-2&&Part.Label!=TEXT("住房差")){auto& Sum=Said.FindOrAdd(Part.Label.StartsWith(Reason::Streak)?FString(TEXT("连续工作")):Part.Label);++Sum.X;Sum.Y+=Part.Value;}}
    for(const auto& Pair:Said)
    {
        const FString& T=Pair.Key;FGrumble One;One.Text=T;One.Weight=-Pair.Value.Y*3/FMath::Max(1,Who.Num())+Pair.Value.X;
        One.Why=Who.Num()>1?N(Pair.Value.X)+TEXT(" 人"):FString();
        auto Set=[&](int Icon,const FFix& Fix){One.Icon=Icon;One.Fix=Fix;};
        if(T==Reason::Dirty)Set(Bin,Figures(G,Recycle,B.Id,TEXT("建造环卫站")));
        else if(T==Reason::NoWater)Set(Drop,Figures(G,Well,B.Id));
        else if(T==Reason::NoPower)Set(Bolt,Figures(G,Wind,B.Id,TEXT("建造发电机")));
        else if(T==Reason::NoFood)Set(Cutlery,Figures(G,L.Built(Market)?int(Kitchen):int(Market),B.Id));
        else if(T==Reason::HighRent)Set(Coin,{TEXT("房产税"),TEXT("Page"),int(EPage::Treasury),0});
        else if(T==Reason::Jobless)Set(Recruit,{TEXT("安排工作"),TEXT("Page"),int(EPage::Staff),2});
        else if(T==Reason::FarWork)Set(Harbor::Pin,L.Built(Stop)?FFix{TEXT("调岗"),TEXT("Page"),int(EPage::Staff),0}:Figures(G,Stop,B.Id));
        else if(T==Reason::LowPay||T==Reason::Broke)Set(Coin,{TEXT("工资"),TEXT("Page"),int(EPage::Treasury),0});
        else if(T==Reason::NoOff||T==Reason::AllDay||T.StartsWith(Reason::Streak))Set(Sleepy,{TEXT("排班"),TEXT("Page"),int(EPage::Staff),0});
        else Set(Flat,{});
        Out.Add(One);
    }
    // The street
    bool Lit=false,Shop=false,Seat=false;
    for(const auto& Near:Around(L,B.Cell))
    {
        Lit|=Near.Place->Kind==Lamp;Shop|=Near.Place->Kind==Market;Seat|=Near.Place->Kind==Park||Near.Place->Kind==Fountain;
        if(Near.Worth<0)Out.Add({Megaphone,FString(Plans[Near.Place->Kind].Label)+(Near.Place->Kind==Recycle?TEXT("异味"):TEXT("噪音")),FString(),{TEXT("搬迁"),TEXT("Inspect"),Near.Place->Id,1},40});
    }
    auto Missing=[&](bool Have,int Kind,int Icon,const TCHAR* Text,const TCHAR* Why,const TCHAR* Label,int Weight){if(!Have&&!G.Locked(Kind))Out.Add({Icon,Text,Why,Figures(G,Kind,B.Id,Label),Weight,false});};
    Missing(Lit,Lamp,Lantern,TEXT("缺少路灯"),TEXT(""),TEXT("建造路灯"),9);
    Missing(Seat,Park,Bench,TEXT("缺少公园"),TEXT(""),TEXT("建造公园"),8);
    Missing(Shop,Market,Basket,TEXT("缺少便利店"),TEXT(""),TEXT("建造便利店"),7);
    Out.StableSort([](const FGrumble& A,const FGrumble& C){return A.Weight>C.Weight;});
    return Out;
}
double HomeBody(AHarborHUD& UI,const FPanel& S,double Y,double Bottom,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    const double X=S.X+Pad,W=S.W-Pad*2;
    TArray<const FTIPerson*> Who;for(const auto& R:L.People)if(R.Home==B.Id)Who.Add(&R);
    const int Beds=B.Capacity(),Show=FMath::Max(Beds,Who.Num()),Per=Show>12?8:6;const double Cell=W/Per,Size=Per==6?48:38,Row=Per==6?70:46;
    {
        FArrive In(UI,1,S.Since);
        Heading(UI,X,Y+12,TEXT("住户"),Ratio(Who.Num(),Beds),W);
        for(int I=0;I<Show;++I)
        {
            const double Cx=X+Cell*(I%Per+.5),Cy=Y+30+Size*.5+(I/Per)*Row;
            if(I<Who.Num())
            {
                const auto& R=*Who[I];const auto* Job=L.ById(R.Work);
                FaceDot(UI,R,Cx,Cy,Size,TEXT("Resident"),R.Id,0,R.Name+TEXT("  心情 ")+N(R.Mood)+(Job?TEXT("  ")+FString(Tide::Plans[Job->Kind].Label):TEXT("")));
                if(R.Notice){UI.Dot(Cx+Size*.36,Cy-Size*.34,9,Fresh);UI.Icon(Warn,Cx+Size*.36,Cy-Size*.34,15);}
                if(Per==6)UI.Txt(R.Name,Cx,Cy+34,13,Ink,1,Cell-4);
            }
            else {Dashed(UI,Cx,Cy,Size*.5-2,Ghost);UI.Icon(Bed,Cx,Cy,Size*.48,.35);}
        }
        Y+=30+FMath::DivideAndRoundUp(FMath::Max(1,Show),Per)*Row+6;
        if(Who.Num()<Beds)
        {
            const TCHAR* Why=L.Happy()<=58?TEXT("国民心情低"):L.Clean<=39?TEXT("环境差"):L.Thirst>=10?TEXT("停水"):TEXT("");
            if(*Why){UI.Chip(X,Y-4,UI.Len(Why,14.5,0,true)+24,Why,Blush,Brick,27);Y+=30;}
        }
    }
    {
        FArrive In(UI,2,S.Since);
        int Rent=0,Mood=0;for(const auto* R:Who){Rent+=Tide::RentOf(L,*R);Mood+=R->Mood;}
        if(Who.Num())Mood/=Who.Num();
        const double Cw=(W-16)/3;
        auto Tile=[&](int I,const TCHAR* Label){UI.Round(X+I*(Cw+8),Y,Cw,62,15,Soft,.75);UI.Txt(Label,X+I*(Cw+8)+13,Y+17,13.5,Muted,0,Cw-20);};
        Tile(0,TEXT("房租"));UI.Txt(B.Owner?FString(TEXT("–")):RollMoney(UI,B.Id*8+1,Rent),X+13,Y+41,18.5,Amber,0,Cw-20,1,true);
        Tile(1,TEXT("心情"));UI.Txt(Who.Num()?RollCount(UI,B.Id*8+2,Mood):FString(TEXT("–")),X+Cw+21,Y+41,18.5,Mood<45&&Who.Num()?Red:Ink,0,50,1,true);if(Who.Num())UI.Icon(MoodIcon(Mood),X+Cw*2-14,Y+38,30);
        Tile(2,TEXT("地段"));const int Value=L.Value(B.Cell);UI.Rating(X+Cw*2+28,Y+41,17.5,FMath::Clamp(1.+(Value-60)/30.,1.,5.));
        Y+=74;
    }
    const auto All=Grumbles(G,L,B,Who);
    {
        FArrive In(UI,3,S.Since);
        const int Fit=FMath::Clamp(int((Bottom-Y-28-76)/60),1,3),Rows=FMath::Min(Fit,All.Num());
        Heading(UI,X,Y+12,!Rows?TEXT("问题"):All[0].Bad?TEXT("问题"):TEXT("建议"));Y+=28;
        for(int I=0;I<Rows;++I){Trouble(UI,X,Y,W,54,All[I].Icon,All[I].Text,All[I].Why,All[I].Fix,All[I].Bad,I==0&&All[I].Bad);Y+=60;}
        if(!Rows){UI.Round(X,Y,W,54,16,Leaf);UI.Icon(Love,X+W*.5,Y+27,38);Y+=60;}
        Y+=4;
    }
    TArray<const FTIPlace*> Likes;for(const auto& Near:Around(L,B.Cell))if(Near.Worth>0)Likes.Add(Near.Place);
    if(Likes.Num()&&Y+76<Bottom)
    {
        FArrive In(UI,4,S.Since);
        Heading(UI,X,Y+12,TEXT("周边"));Thumbs(UI,X,Y+28,46,Likes,W);Y+=84;
    }
    return Y;
}
// ---- farms and factories
struct FHoldText {int Icon=0;FString Text,Why;FFix Fix;};
FHoldText HoldText(const FSim& G,const FTILand& L,const FTIPlace& B,const Tide::FRunPlan& Plan)
{
    using namespace Tide;
    switch(Plan.Hold)
    {
    case EHold::Closed:return {Padlock,TEXT("已关闭"),FString(),{TEXT("开业"),TEXT("Toggle"),B.Id,0}};
    case EHold::Staff:
    {
        bool Off=false;for(const auto& R:L.People)Off|=R.Work==B.Id&&R.Resting;
        const int Free=FreeHands(L);
        if(Off)return {Sleepy,TEXT("休息日"),FString(),Free?FFix{TEXT("调人"),TEXT("Hire"),B.Id,0}:FFix{}};
        if(Free)return {Recruit,TEXT("缺人"),FString::Printf(TEXT("空闲 %d 人"),Free),{TEXT("调人"),TEXT("Hire"),B.Id,0}};
        return {Recruit,TEXT("缺人"),L.People.Num()+1>=L.Housing()?TEXT("住房已满"):TEXT("暂无空闲人力"),Figures(G,G.Locked(Apt)?int(Home):int(Apt),B.Id)};
    }
    case EHold::Power:return {Bolt,TEXT("缺电"),TEXT("−")+N(L.Demand-L.Power),Figures(G,Wind,B.Id,TEXT("建造发电机"))};
    case EHold::Water:return {Drop,TEXT("缺水"),TEXT("−")+N(L.Used-L.Capacity),Figures(G,Well,B.Id)};
    case EHold::Stock:
    {
        const auto& Q=Recipes[Plan.Recipe];const int Need=Plan.Lack==Q.A?Q.NA:Q.NB;
        return {Crate,TEXT("缺")+FString(Goods[Plan.Lack].Label),Ratio(L.Stocks[Plan.Lack],Need),{TEXT("进货"),TEXT("Restock"),Plan.Lack,0}};
    }
    case EHold::Room:return {Crate,TEXT("仓库已满"),FString(),Figures(G,Warehouse,B.Id)};
    case EHold::Road:return {Harbor::Pin,TEXT("道路不通"),FString(),Figures(G,Road,B.Id,TEXT("修路"))};
    case EHold::Dirty:return {Bin,TEXT("海水太脏"),FString(),Figures(G,G.Locked(Sewage)?int(Recycle):int(Sewage),B.Id)};
    case EHold::Wind:return {Harbor::Storm,TEXT("大风停船"),FString(),Figures(G,Beacon,B.Id)};
    default:break;
    }
    if(B.Route<0)return {Harbor::Pin,TEXT("未接道路"),TEXT("产量 −50%"),Figures(G,Road,B.Id,TEXT("修路"))};
    return {};
}
void GoodsTile(AHarborHUD& UI,double Cx,double Y,int Item,int Count,int Stock,bool Short,const FString& Help)
{
    const double Over=UI.Hover(Cx-40,Y,80,112,TEXT("Restock"),Item,0,Help);
    UI.Good(Item,Cx,Y+38-Over*2,60+Over*3,Short?.55:1.);
    UI.Txt(N(Count)+TEXT(" ")+Tide::Goods[Item].Label,Cx,Y+78,16,Ink,1,92,1,true);
    {const FString Text=N(Stock);const double Wd=UI.Len(Text,13.5,0,true)+19;UI.Icon(Crate,Cx-Wd*.5+8,Y+97,17);UI.Txt(Text,Cx-Wd*.5+18,Y+98,13.5,Short?Red:Muted,0,0,1,true);}
}
double MakerBody(AHarborHUD& UI,const FPanel& S,double Y,double Bottom,const FSim& G,const FTILand& L,const FTIPlace& B,const Tide::FRunPlan& Plan)
{
    using namespace Tide;
    auto& P=*UI.Captain;const double X=S.X+Pad,W=S.W-Pad*2;
    const bool Runs=Plan.Hold==EHold::None&&Plan.Runs>0;
    {
        // The chain as pictures
        FArrive In(UI,1,S.Since);
        Heading(UI,X,Y+12,TEXT("产量"),Runs?FString::Printf(TEXT("%s ×%d"),Plan.Today?TEXT("今天"):TEXT("明天"),Plan.Runs):FString(),W,Pine);
        Y+=28;UI.Round(X,Y,W,116,18,Soft,.75);
        const double Out=X+W-62;double From=X+62;
        if(Plan.Recipe>=0)
        {
            const auto& Q=Recipes[Plan.Recipe];
            GoodsTile(UI,From,Y,Q.A,Q.NA,L.Stocks[Q.A],L.Stocks[Q.A]<Q.NA,TEXT("进货"));
            if(Q.B>=0){UI.Txt(TEXT("+"),From+50,Y+38,22,Ghost,1,0,1,true);From+=100;GoodsTile(UI,From,Y,Q.B,Q.NB,L.Stocks[Q.B],L.Stocks[Q.B]<Q.NB,TEXT("进货"));}
        }
        else if(B.Kind==Farm||B.Kind==Greenhouse){UI.Good(GrainSeed+Plan.Item,From,Y+38,58);UI.Txt(TEXT("种子"),From,Y+78,16,Ink,1,92,1,true);UI.Txt(Tens(Plan.Fee),From,Y+98,13.5,Muted,1,112,1,true);}
        else {UI.Icon(B.Kind==Fishery?Boat:B.Kind==Hive?Leaflet:Harbor::Shoot,From,Y+40,54);}
        // Goods walk along the arrow while it works
        const double A=From+50,Z=Out-48,Cy=Y+38;
        UI.Round(A,Cy-2.5,Z-A-6,5,2.5,Runs?Mint:Rule);UI.Stroke(Z-14,Cy-8,Z-4,Cy,4.5,Runs?Jade:Ghost);UI.Stroke(Z-4,Cy,Z-14,Cy+8,4.5,Runs?Jade:Ghost);
        if(Runs&&!P.Subtle)for(int I=0;I<2;++I){const double T=FMath::Frac(P.T*.42+I*.5);UI.Dot(A+(Z-A-16)*T,Cy,5.2*FMath::Sin(T*PI)+.6,Sea);}
        UI.Txt(N(Plan.Hour)+TEXT(":00"),(A+Z)*.5-2,Cy+22,13.5,Muted,1,Z-A+10,1,true);
        UI.Good(Plan.Item,Out,Cy,62,Runs?1.:.6);UI.Txt(N(Plan.Each)+TEXT(" ")+Goods[Plan.Item].Label,Out,Y+78,16,Ink,1,112,1,true);{const FString Text=N(L.Stocks[Plan.Item]);const double Wd=UI.Len(Text,13.5,0,true)+19;UI.Icon(Crate,Out-Wd*.5+8,Y+97,17);UI.Txt(Text,Out-Wd*.5+18,Y+98,13.5,Muted,0,0,1,true);}
        Y+=126;
    }
    {
        // The day: when it starts, when the goods arrive
        FArrive In(UI,2,S.Since);
        const double Now=FMath::Clamp((G.S.Minute-DayStart)/double(Dusk-DayStart),0.,1.),T0=(Plan.Hour*60-DayStart)/double(Dusk-DayStart),T1=FMath::Min(1.,T0+Plan.Travel*60./(Dusk-DayStart));
        UI.Round(X,Y+4,W,10,5,Rule);
        if(Plan.Travel)UI.Round(X+W*T0,Y+4,FMath::Max(12.,W*(T1-T0)),10,5,Runs||B.Output?Jade:Ghost);
        UI.Dot(X+W*Now,Y+9,8.5,Fresh);UI.Dot(X+W*Now,Y+9,6,Coral);
        FString Text;
        const FTICargo* Load=B.Output?G.S.Cargo.FindByPredicate([&](const auto& C){return C.From==C.To&&C.To==L.Id&&C.Item==Plan.Item&&C.Qty==B.Output;}):nullptr;
        if(!Plan.Today&&Load)Text=FString::Printf(TEXT("今天 %d   %d 小时后入库"),B.Output,Load->Tick);
        else if(!Plan.Today&&B.Output)Text=FString::Printf(TEXT("今天 %d   已入库"),B.Output);
        else if(Plan.Today&&Runs)Text=FString::Printf(TEXT("%d:00 入库"),FMath::Min(22,Plan.Hour+Plan.Travel));
        else Text=TEXT("今日停工");
        const double Used=Runs?UI.Txt(Swing(Plan.Qty()*G.Price(Plan.Item)),X+W,Y+32,15.5,Amber,2,120,1,true):0;
        UI.Txt(Text,X,Y+32,14.5,Runs||B.Output?Muted:Brick,0,W-Used-10);
        Y+=50;
    }
    if(const auto Hold=HoldText(G,L,B,Plan);!Hold.Text.IsEmpty()){FArrive In(UI,2,S.Since);Trouble(UI,X,Y,W,58,Hold.Icon,Hold.Text,Hold.Why,Hold.Fix);Y+=68;}
    if(B.Kind==Phosphate)
    {
        FArrive In(UI,3,S.Since);const int Cap=420*B.Level,Left=FMath::Max(0,Cap-B.Delivered);
        if(!Left){Trouble(UI,X,Y,W,58,Warn,TEXT("矿脉已采空"),B.Level<3?TEXT("升级可勘探深层矿脉"):TEXT("原址已退化为贫瘠地块"),FFix());Y+=68;}
        else {UI.Round(X,Y,W,48,15,Soft,.75);UI.Txt(TEXT("剩余矿藏"),X+14,Y+24,14.5,Muted);UI.Txt(FString::Printf(TEXT("%d / %d 箱"),Left,Cap),X+W-14,Y+24,16,Left<80?Brick:Pine,2,0,1,true);Y+=58;}
    }
    if((B.Kind==Farm||B.Kind==Greenhouse)&&!B.Owner)
    {
        FArrive In(UI,3,S.Since);
        const int Day=G.S.Day+int(!Plan.Today),Air=Plan.Today?G.S.Weather:G.Forecast(Day),Now=FMath::Clamp(B.Crop,0,5);
        int Best=0,Most=0;for(int I=0;I<6;++I)if(const int Worth=FarmYield(G,L,B.Kind,I,Day,Air)*G.Price(I)-Goods[GrainSeed+I].Price*2;Worth>Most){Most=Worth;Best=I;}
        Heading(UI,X,Y+10,TEXT("作物"));Y+=34;
        const double Cell=(W-30)/6;
        for(int I=0;I<6;++I)
        {
            const double A=X+I*(Cell+6);const bool On=I==Now;const int Qty=FarmYield(G,L,B.Kind,I,Day,Air);
            const double Over=UI.Hover(A,Y,Cell,72,TEXT("CropTo"),B.Id,I,FString(Goods[I].Label)+TEXT("  ")+Swing(Qty*G.Price(I)));
            if(On)UI.Round(A-2,Y-2,Cell+4,76,16,Sea);
            UI.Round(A,Y,Cell,72,14,On?Leaf:Soft,On?1.:.7+.3*Over);UI.Good(I,A+Cell*.5,Y+28-Over*2,42+Over*3);UI.Txt(TEXT("×")+N(Qty),A+Cell*.5,Y+59,14,On?Pine:Muted,1,Cell-4,1,true);
            if(I==Best){UI.Round(A+Cell*.5-21,Y-9,42,17,8.5,Gold);UI.Txt(TEXT("推荐"),A+Cell*.5,Y-.3,11.5,0x4a3200,1,0,1,true);}
        }
        Y+=86;
    }
    if(Plans[B.Kind].Jobs&&Y+100<Bottom){FArrive In(UI,4,S.Since);Y=Crew(UI,X,Y,W,G,L,B)+6;}
    return Y;
}
double FieldBody(AHarborHUD& UI,const FPanel& S,double Y,const FSim& G,const FTIPlace& B)
{
    using namespace Tide;
    const double X=S.X+Pad,W=S.W-Pad*2;
    {
        FArrive In(UI,1,S.Since);
        UI.Round(X,Y,W,96,18,Soft,.75);
        if(B.Crop<0)
        {
            UI.Icon(Harbor::Shoot,X+48,Y+48,60);UI.Txt(TEXT("空地"),X+100,Y+48,20,Ink,0,W-110,1,true);
        }
        else
        {
            const double Share=FMath::Clamp(double(B.Growth)/(GrowHours[B.Crop]*2),0.,1.);const bool Wet=B.WaterDay==G.S.Day||G.S.Weather==Showers;
            Ring(UI,X+48,Y+48,36,6,Share*Roll(UI,uint32(B.Id)*8+3,1.),B.Ripe()?Gold:Jade,Rule);UI.Good(B.Crop,X+48,Y+48,46);
            UI.Txt(B.Ripe()?FString(Goods[B.Crop].Label)+TEXT("  可收获"):FString::Printf(TEXT("%s  %d 小时"),Goods[B.Crop].Label,FMath::Max(1,GrowHours[B.Crop]-B.Growth/2)),X+100,Y+36,18,Ink,0,W-116,1,true);
            if(!B.Ripe()){UI.Icon(Drop,X+110,Y+64,20,Wet?1.:.4);UI.Txt(Wet?TEXT("已浇水"):TEXT("未浇水"),X+126,Y+64,15,Wet?Muted:Brick,0,W-140);}
        }
        Y+=108;
    }
    {
        FArrive In(UI,2,S.Since);
        Heading(UI,X,Y+10,TEXT("种子"));Y+=34;
        const double Cell=(W-30)/6;
        for(int I=0;I<6;++I)
        {
            const double A=X+I*(Cell+6);const int Have=G.S.Pack[GrainSeed+I];const bool On=I==G.S.SelectedSeed,Now=FavoredSeason[I]==G.S.Crops();
            const double Over=UI.Hover(A,Y,Cell,78,TEXT("SeedTo"),I,0,FString(Goods[I].Label)+TEXT("  ")+N(GrowHours[I])+TEXT(" 小时  ×")+N(Yields[I]+int(Now)));
            if(On)UI.Round(A-2,Y-2,Cell+4,82,16,Sea);
            UI.Round(A,Y,Cell,78,14,On?Leaf:Soft,On?1.:.7+.3*Over);UI.Good(I,A+Cell*.5,Y+29-Over*2,44+Over*3,Have?1.:.45);UI.Txt(N(Have),A+Cell*.5,Y+63,14.5,Have?(On?Pine:Muted):Brick,1,Cell-4,1,true);
            if(Now){UI.Round(A+Cell*.5-21,Y-9,42,17,8.5,Gold);UI.Txt(TEXT("当季"),A+Cell*.5,Y-.3,11.5,0x4a3200,1,0,1,true);}
        }
        Y+=92;
        if(!G.S.Pack[GrainSeed+G.S.SelectedSeed]){Trouble(UI,X,Y,W,54,Basket,TEXT("缺")+FString(Goods[GrainSeed+G.S.SelectedSeed].Label),Tens(G.Ask(GrainSeed+G.S.SelectedSeed)*5),{TEXT("购买 ×5"),TEXT("Buy"),GrainSeed+G.S.SelectedSeed,5},false);Y+=64;}
    }
    return Y;
}
// ---- water, power, rubbish, storage
struct FUse {FString Name;int Kind=-1,Icon=-1,Sum=0;};
double Gauge(AHarborHUD& UI,double X,double Y,double W,uint32 Id,const TCHAR* What,int Used,int Room,int Icon,uint32 Tint,const TArray<FUse>& Users,const TCHAR* Unit_)
{
    const bool Short=Used>Room;
    UI.Round(X,Y,W,104,18,Short?Blush:Soft,Short?1.:.75);UI.Icon(Icon,X+34,Y+34,44);
    UI.Txt(What,X+64,Y+22,14.5,Short?Brick:Muted);
    const double Wide=UI.Txt(RollCount(UI,Id,Used),X+64,Y+47,25,Short?Red:Ink,0,0,1,true);UI.Txt(TEXT("/ ")+N(Room)+Unit_,X+70+Wide,Y+50,16,Muted);
    UI.Txt(Short?TEXT("还差 ")+N(Used-Room):TEXT("剩余 ")+N(Room-Used),X+W-16,Y+36,17,Short?Red:Pine,2,120,1,true);
    UI.Round(X+16,Y+76,W-32,14,7,Fresh);
    // Who uses it, side by side in one bar
    static const uint32 Tints[]={0x14b8a6,0x2f80ed,0xffc53d,0xff8f6b,0x9b7be0,0xa7b3bb};
    const double Span=FMath::Max(1,FMath::Max(Used,Room)),Seen=Roll(UI,Id+77,1.);double At=X+16;
    for(int I=0;I<Users.Num();++I)
    {
        const double Long=(W-32)*Users[I].Sum/Span*Seen;if(Long<.5)continue;
        UI.Round(At,Y+76,FMath::Max(3.,Long-1.5),14,FMath::Min(5.,Long*.5),Users.Num()>1?Tints[I%6]:Tint);UI.Hit(At,Y+72,Long,22,NAME_None,0,0,Users[I].Name+TEXT(" ")+N(Users[I].Sum));At+=Long;
    }
    if(Short)UI.Rect(X+16+(W-32)*Room/Span,Y+72,2.5,22,Brick);
    Y+=114;
    // The same, as a legend
    const int Fit=FMath::Min(6,Users.Num());const double Cell=W/3;
    for(int I=0;I<Fit;++I){const double A=X+(I%3)*Cell,U=Y+8+(I/3)*24;UI.Dot(A+6,U,5,Users.Num()>1?Tints[I%6]:Tint);const double Said=UI.Txt(Users[I].Name,A+16,U,14,Ink,0,Cell-52);UI.Txt(N(Users[I].Sum),A+22+Said,U,14,Muted,0,0,1,true);}
    return Y+FMath::DivideAndRoundUp(Fit,3)*24+8;
}
void Compact(TArray<FUse>& Users)
{
    Users.RemoveAll([](const FUse& Use){return Use.Sum<=0;});Users.StableSort([](const FUse& A,const FUse& B){return A.Sum>B.Sum;});
    if(Users.Num()>6){int Rest=0;for(int I=5;I<Users.Num();++I)Rest+=Users[I].Sum;Users.SetNum(5);Users.Add({TEXT("其他"),-1,-1,Rest});}
}
double UtilityBody(AHarborHUD& UI,const FPanel& S,double Y,double Bottom,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    using namespace Tide;
    const double X=S.X+Pad,W=S.W-Pad*2;const int K=B.Kind;
    TArray<FUse> Users;auto Add=[&](const FString& Name,int Sum){if(auto* Known=Users.FindByPredicate([&](const FUse& Use){return Use.Name==Name;}))Known->Sum+=Sum;else Users.Add({Name,-1,-1,Sum});};
    if(K==Well)
    {
        Add(TEXT("国民"),L.People.Num());Add(TEXT("游客"),L.Visitors);for(const auto& Other:L.Places)if(const int Use=WaterUse(G,Other))Add(Plans[Other.Kind].Label,Use);
        Compact(Users);
        {FArrive In(UI,1,S.Since);Y=Gauge(UI,X,Y,W,uint32(B.Id)*8+4,TEXT("用水"),L.Used,L.Capacity,Drop,Sea,Users,TEXT(""));}
        FArrive In(UI,2,S.Since);
        const int Mine=24*B.Level*(G.S.Weather==Heat?3:4)/4;
        UI.Txt(TEXT("本站 ")+N(Mine)+(G.S.Weather==Heat?TEXT("   高温 −25%"):G.S.Weather==Showers?*FString::Printf(TEXT("   %s +9"),Tide::SkyName(G.S.Day,Showers)):TEXT("")),X,Y+8,15.5,Muted,0,W);Y+=28;
        if(L.Used>L.Capacity){Trouble(UI,X,Y,W,58,Drop,TEXT("缺水"),TEXT("国民心情下降"),Figures(G,Well,B.Id));Y+=68;}
        return Y;
    }
    if(K==Wind||K==Solar||K==Mast)
    {
        for(const auto& Other:L.Places)if(Other.Ready())if(const int Use=FSim::PowerUse(Other))Add(Plans[Other.Kind].Label,Use);
        Compact(Users);
        {FArrive In(UI,1,S.Since);Y=Gauge(UI,X,Y,W,uint32(B.Id)*8+4,TEXT("用电"),L.Demand,L.Power,Bolt,Gold,Users,TEXT(""));}
        FArrive In(UI,2,S.Since);
        if(K==Wind)UI.Txt(TEXT("本机 ")+N(24*B.Level),X,Y+8,15.5,Muted,0,W);
        else if(K==Solar){static const int Yield[5]={16,8,3,18,5};UI.Txt(TEXT("本机 ")+N(Yield[FMath::Clamp(G.S.Weather,0,4)]*B.Level)+TEXT("   晴天 ")+N(16*B.Level),X,Y+8,15.5,Muted,0,W);}
        Y+=28;
        if(L.Demand>L.Power)
        {
            // The ones that stand still for it
            TArray<const FTIPlace*> Still;for(const auto& Other:L.Places)if(Other.Ready()&&((Plans[Other.Kind].Group==3&&Other.Priority<=1&&!Sells(Other.Kind))||Other.Kind==Greenhouse))Still.Add(&Other);
            Trouble(UI,X,Y,W,58,Bolt,Still.Num()?FString::Printf(TEXT("%d 家停工"),Still.Num()):FString(TEXT("缺电")),TEXT("店铺效率 −30%"),Figures(G,G.Locked(Solar)?int(Wind):K==Solar?int(Solar):int(Wind),B.Id));Y+=68;
            if(Still.Num()&&Y+80<Bottom){Heading(UI,X,Y+12,TEXT("停工"));Thumbs(UI,X,Y+28,46,Still,W);Y+=84;}
        }
        return Y;
    }
    if(K==Recycle)
    {
        const auto Dirt=RubbishToday(G,L);
        {
            FArrive In(UI,1,S.Since);
            Add(TEXT("国民"),Dirt.Residents);Add(TEXT("游客"),Dirt.Guests);Add(TEXT("工厂"),Dirt.Works);Compact(Users);
            Y=Gauge(UI,X,Y,W,uint32(B.Id)*8+4,TEXT("垃圾"),Dirt.Made,Dirt.Taken,Bin,Jade,Users,TEXT(""));
        }
        FArrive In(UI,2,S.Since);
        const double Cw=(W-8)*.5;
        UI.Round(X,Y,Cw,62,15,Soft,.75);UI.Txt(TEXT("堆积"),X+13,Y+17,13.5,Muted);UI.Txt(N(L.Waste),X+13,Y+41,18.5,L.Waste>=30?Red:Ink,0,0,1,true);
        UI.Round(X+Cw+8,Y,Cw,62,15,Soft,.75);UI.Txt(TEXT("环境"),X+Cw+21,Y+17,13.5,Muted);UI.Txt(RollCount(UI,uint32(B.Id)*8+5,L.Clean),X+Cw+21,Y+41,18.5,L.Clean<60?Red:Ink,0,0,1,true);UI.Icon(L.Clean>=75?Like:L.Clean>=50?Flat:Dislike,X+W-28,Y+34,32);
        Y+=74;
        if(Dirt.Piles()>0){Trouble(UI,X,Y,W,58,Bin,TEXT("垃圾超量"),FString::Printf(TEXT("每天 +%d"),Dirt.Piles()),Figures(G,Recycle,B.Id));Y+=68;}
        const auto Close=HomesNear(L,B.Cell);if(Close.Num()){Trouble(UI,X,Y,W,54,Angry,FString::Printf(TEXT("异味影响 %d 栋住宅"),Close.Num()),FString(),{TEXT("搬迁"),TEXT("Carry"),B.Id,0},false,false);Y+=64;}
        return Y;
    }
    // Warehouse
    for(int I=0;I<CountItems;++I)if(Storable(I))Add(Goods[I].Label,L.Stocks[I]);Compact(Users);
    {FArrive In(UI,1,S.Since);Y=Gauge(UI,X,Y,W,uint32(B.Id)*8+4,TEXT("库存"),L.StockTotal(),L.StockCap(),Crate,Sea,Users,TEXT(""));}
    FArrive In(UI,2,S.Since);
    int Coming=0;for(const auto& C:G.S.Cargo)if(C.To==L.Id)Coming+=C.Qty;for(const auto& C:G.S.Supply.Coming)if(C.Island==L.Id)Coming+=C.Qty;
    if(Coming){UI.Icon(Truck,X+12,Y+8,24);UI.Txt(TEXT("+")+N(Coming),X+30,Y+8.5,15.5,Muted,0,0,1,true);Y+=30;}
    UI.Button(X,Y,W,44,TEXT("查看库存"),TEXT("Page"),int(EPage::Stocks),1,Primary,Pack);Y+=56;
    if(L.StockTotal()+Coming>=L.StockCap()){Trouble(UI,X,Y,W,58,Crate,TEXT("仓库已满"),FString(),Figures(G,Warehouse,B.Id));Y+=68;}
    return Y;
}
// ---- streets, trees, sights, public buildings: what they do for the neighbourhood
struct FEffect {int Icon;FString Text;bool Good=true;FFix Fix;};
TArray<FEffect> Effects(const FSim& G,const FTILand& L,const FTIPlace& B)
{
    using namespace Tide;
    TArray<FEffect> Out;const int K=B.Kind;auto Say=[&](int Icon,const FString& Text,bool Good=true,const FFix& Fix=FFix()){Out.Add({Icon,Text,Good,Fix});};
    // Sights live on the people who walk past, the others only profit from them.
    const int Pass=Passers(G,L,B.Cell);const bool Sight=K==PhotoSign||K==Duck||K==Fountain||K==Toilet;
    if(Pass||Sight)if(IsRoad(K)||Sight||K==Pier||K==Beacon||K==Court||K==Park||K==Garden||K==Station)
        Say(Friends,Pass?FString::Printf(TEXT("人流 %d"),Pass):FString(TEXT("无人流")),Pass>0,Pass?FFix():FFix{TEXT("搬迁"),TEXT("Carry"),B.Id,0});
    int Miss=0;for(const auto& Gripe:Gripes(G.S,3))if(Gripe.Moment==(K==Toilet?BadToilet:K==Mast?BadSignal:-1))Miss+=Gripe.People;
    switch(K)
    {
    case Road:Say(Truck,B.Level>1?TEXT("运输 +30%"):TEXT("运输加快"));break;
    case Lamp:Say(Lantern,TEXT("夜间照明"));break;
    case Stop:Say(Truck,TEXT("运输 +30%"));Say(Clock,TEXT("通勤 −50%"));break;
    case Grove:Say(Leaflet,FString::Printf(TEXT("环境 +%d"),4*B.Level));Say(Harbor::Storm,TEXT("防风"));break;
    case Park:Say(Happy,TEXT("心情 +2"));Say(Bench,TEXT("游客休息"));break;
    case School:Say(Book,TEXT("员工学习 +100%"));Say(Clock,TEXT("培训 1 天"));break;
    case Clinic:Say(Happy,TEXT("心情 +3"));Say(Trophy,TEXT("可举办环岛跑"));break;
    case Court:Say(Happy,TEXT("心情 +2"));Say(Like,TEXT("游客娱乐"));break;
    case Toilet:Say(Miss?Dislike:Like,Miss?FString::Printf(TEXT("%d 人找不到厕所"),Miss):FString(TEXT("无投诉")),!Miss,Miss?Figures(G,Toilet,B.Id):FFix());break;
    case Mast:Say(Wifi,TEXT("可入住远程员工"));Say(Parcel,TEXT("网店订单 +25%"));break;
    case Beacon:Say(Boat,TEXT("大风通航"));Say(Harbor::Camera,TEXT("景点"));break;
    case Pier:Say(Harbor::Fish,TEXT("可钓鱼"));Say(Harbor::Camera,TEXT("景点"));break;
    case PhotoSign:case Duck:Say(Harbor::Camera,K==Duck?TEXT("合影点"):TEXT("合影点"));Say(Megaphone,TEXT("吸引博主"));break;
    case Fountain:Say(Harbor::Camera,TEXT("景点"));Say(Drop,FString::Printf(TEXT("用水 %d"),2*B.Level));break;
    case Station:
    {
        const auto* Day=G.S.Market.Last.IsValidIndex(L.Id)?&G.S.Market.Last[L.Id]:nullptr;
        Say(Ticket,FString::Printf(TEXT("运力 %d"),BoatSeats(L)));
        if(Day&&Day->NoSeat>0)Say(Warn,FString::Printf(TEXT("昨天缺票 %d"),Day->NoSeat),false);
        Say(Boat,TEXT("岛间货运"));break;
    }
    default:break;
    }
    if(const int Worth=Nudge(K);Worth>0)if(const int Count=HomesNear(L,B.Cell).Num())Say(Cottage,FString::Printf(TEXT("提升 %d 栋住宅"),Count));
    if(K==Garden)for(const auto& Other:L.Places)if(Other.Kind==Hive&&Other.Ready()&&Range(Other.Cell,B.Cell)<=3){Say(Leaflet,TEXT("养蜂场 +1"));break;}
    return Out;
}
double StreetBody(AHarborHUD& UI,const FPanel& S,double Y,double Bottom,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    const double X=S.X+Pad,W=S.W-Pad*2;
    const auto Rows=Effects(G,L,B);
    if(Rows.Num())
    {
        FArrive In(UI,1,S.Since);
        Heading(UI,X,Y+12,TEXT("效果"));Y+=28;
        for(int I=0;I<Rows.Num();++I)
        {
            const auto& Row=Rows[I];const bool Go=!Row.Fix.Id.IsNone();const double Wide=Go?UI.Len(Row.Fix.Label,15,0,true)+26:0;
            UI.Dot(X+17,Y+17,17,Row.Good?Leaf:Blush);UI.Icon(Row.Icon,X+17,Y+17,24);UI.Txt(Row.Text,X+44,Y+17,15.5,Row.Good?Ink:Brick,0,W-50-Wide,1,!Row.Good);
            if(Go)UI.Button(X+W-Wide,Y+1,Wide,32,Row.Fix.Label,Row.Fix.Id,Row.Fix.A,Row.Fix.B,Primary);
            Y+=40;
        }
        Y+=6;
    }
    // Shops and sights that go together
    struct FPair_ {int Combo;TArray<int> Lacks;bool Done;};TArray<FPair_> Sets;
    for(int I=0;I<Tide::CountCombos;++I)
    {
        if(B.Combo&1<<I){Sets.Add({I,{},true});continue;}
        TArray<int> Lacks;if(Tide::ComboLacks(L,I,B.Kind,B.Cell,Lacks)>0&&Lacks.Num()<=2)Sets.Add({I,Lacks,false});
    }
    Sets.StableSort([](const FPair_& A,const FPair_& C){return A.Lacks.Num()<C.Lacks.Num();});
    for(int I=0;I<FMath::Min(2,Sets.Num())&&Y+62<Bottom;++I)
    {
        FArrive In(UI,2+I,S.Since);const auto& Set=Sets[I];const auto& Combo=Tide::Combos[Set.Combo];
        if(Set.Done){UI.Round(X,Y,W,54,16,Leaf);UI.Icon(Layers,X+30,Y+27,34);UI.Txt(Combo.Name,X+56,Y+17,16.5,Pine,0,W-70,1,true);UI.Txt(Combo.Gain,X+56,Y+38,13.5,Pine,0,W-70);}
        else
        {
            FString Lack;for(int Kind:Set.Lacks)Lack+=(Lack.IsEmpty()?TEXT(""):TEXT("、"))+FString(Tide::Plans[Kind].Label);
            Trouble(UI,X,Y,W,54,Layers,FString(Combo.Name)+TEXT("  缺")+Lack,Combo.Gain,Figures(G,Set.Lacks[0],B.Id,TEXT("建造")),false,false);
        }
        Y+=62;
    }
    if(const auto Homes=HomesNear(L,B.Cell);Homes.Num()&&Tide::Nudge(B.Kind)&&Y+80<Bottom)
    {
        FArrive In(UI,4,S.Since);
        Heading(UI,X,Y+12,TEXT("影响"));Thumbs(UI,X,Y+28,46,Homes,W);Y+=84;
    }
    if(Tide::Plans[B.Kind].Jobs&&Y+112<Bottom){FArrive In(UI,4,S.Since);Y=Crew(UI,X,Y,W,G,L,B)+6;}
    if(B.Kind==Tide::Station){UI.Button(X,Y,W,44,TEXT("岛屿"),TEXT("Page"),int(EPage::Customs),0,Primary,Boat);Y+=56;}
    if(B.Kind==Tide::Hall){UI.Button(X,Y,W,44,TEXT("目标"),TEXT("Page"),int(EPage::Journal),0,Primary,Book);Y+=56;}
    return Y;
}
// ---- schools, hospitals, stations, ports: what the state runs for everybody
double CivicBody(AHarborHUD& UI,const FPanel& S,double Y,double Bottom,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    using namespace Tide;
    const double X=S.X+Pad,W=S.W-Pad*2;const int Serv=ServiceOf(B.Kind),Dept=DepartmentOf(B.Kind);
    static const int Icons_[CountServices]={Bolt,Drop,Bin,Truck,Wifi,Cottage,HospitalIcon,SchoolCap,PoliceIcon,Plane};
    static const EPage Pages[]={EPage::Transit,EPage::Tourism,EPage::Trade,EPage::Politics,EPage::Abroad};
    if(Serv>=0)
    {
        // The whole country in one bar, and the piece this house carries
        FArrive In(UI,1,S.Since);const auto& Q=G.S.Services;const int Have=Q.Supply.IsValidIndex(Serv)?Q.Supply[Serv]:0,Need=Q.Demand.IsValidIndex(Serv)?Q.Demand[Serv]:0,Mine=FMath::Min(Have,ServiceWorth(G,B.Kind,B.Level)*FMath::Max(1,B.Jobs)/FMath::Max(1,B.JobSlots()));
        Heading(UI,X,Y+12,ServiceNames[Serv],N(LevelOf(G,Serv))+TEXT(" 级"),W,Pine);Y+=28;UI.Round(X,Y,W,86,18,Soft,.75);UI.Icon(Icons_[Serv],X+38,Y+43,46);
        const double Most=FMath::Max3(1,Have,Need)*1.04,Bar=W-104;UI.Round(X+78,Y+24,Bar,16,7,Fresh);UI.Round(X+78,Y+24,FMath::Max(8.,Bar*Have/Most),16,7,Have<Need?Coral:Mint);if(Mine>0)UI.Round(X+78,Y+24,FMath::Max(8.,Bar*Mine/Most),16,7,Sea);UI.Round(X+76.5+Bar*Need/Most,Y+19,3,26,1.5,Ink);
        if(Mine>0)UI.Txt(TEXT("本处 ")+N(Mine),X+78,Y+62,15.5,Pine,0,0,1,true);UI.Txt(TEXT("全国 ")+N(Have)+TEXT(" / ")+N(Need),X+W-20,Y+62,15.5,Have<Need?Brick:Muted,2,0,1,true);Y+=98;
    }
    if((B.Kind==Offices||B.Kind==DataCentre||B.Kind==Shipyard)&&!B.Status.IsEmpty())
    {
        FArrive In(UI,1,S.Since);const bool Bad=B.Status.StartsWith(TEXT("缺"));
        UI.Round(X,Y,W,52,15,Bad?Blush:Leaf,.85);UI.Icon(Bad?Warn:Dollar,X+28,Y+26,30);UI.Txt(B.Status,X+54,Y+26,16,Bad?Brick:Pine,0,W-68,1,true);Y+=62;
    }
    {
        FArrive In(UI,2,S.Since);const auto Bill=CostOf(G,B.Kind,10);const double Cw=(W-8)*.5;(void)Bill;const int Day=FMath::RoundToInt32(B.CostPerDay()*BudgetFactor(G,B.Kind)),Pay=[&]{int Sum=0;for(const auto& R:L.People)if(R.Work==B.Id)Sum+=R.Wage;return Sum;}();
        auto Tile=[&](int I,int Icon,const TCHAR* Label,const FString& Value){UI.Round(X+I*(Cw+8),Y,Cw,58,15,Soft,.75);UI.Icon(Icon,X+I*(Cw+8)+28,Y+29,34);UI.Txt(Label,X+I*(Cw+8)+52,Y+18,13.5,Muted);UI.Txt(Value,X+I*(Cw+8)+52,Y+39,17.5,Brick,0,Cw-60,1,true);};
        Tile(0,Tools,TEXT("日维护费"),Tens(-Day));Tile(1,Friends,TEXT("日薪支出"),Tens(-Pay));Y+=68;
    }
    if(Plans[B.Kind].Jobs&&!B.Private())
    {
        FArrive In(UI,3,S.Since);UI.Txt(TEXT("拨款"),X,Y+20,15.5,Muted);UI.Segments(X+52,Y,W-52,40,{TEXT("低"),TEXT("中"),TEXT("高")},B.Budget,TEXT("BudgetOf"),B.Id,{TEXT("开支 −15%，效率 −"),TEXT("标准拨款"),TEXT("开支 +25%，效率 +")});Y+=52;
    }
    if(Plans[B.Kind].Jobs&&Y+100<Bottom){FArrive In(UI,4,S.Since);Y=Crew(UI,X,Y,W,G,L,B)+6;}
    {
        FArrive In(UI,5,S.Since);struct FWay {int Kind;EPage Page;int Tab,Icon;const TCHAR* Text;};static const FWay Ways[]={{Airport,EPage::Tourism,1,Plane,TEXT("航线")},{ControlTower,EPage::Transit,0,Radar,TEXT("飞越费")},{CargoPort,EPage::Trade,0,Container,TEXT("出口")},{BoxYard,EPage::Trade,0,Container,TEXT("出口")},{Shipyard,EPage::Trade,0,Ship,TEXT("出口")},{CruisePier,EPage::Tourism,1,Ship,TEXT("邮轮")},{CableStation,EPage::Transit,0,Wifi,TEXT("电缆")},{DataCentre,EPage::Transit,0,Wifi,TEXT("电缆")},{Offices,EPage::Economy,0,Trend,TEXT("经济")},{LaunchPad,EPage::Transit,0,Rocket,TEXT("发射")},{Patrol,EPage::Transit,0,Harbor::Fish,TEXT("渔权")},{Capitol,EPage::Politics,1,Law,TEXT("法令")},{Assembly,EPage::Politics,0,Harbor::Vote,TEXT("派系")},{Embassy,EPage::Abroad,0,EmbassyIcon,TEXT("外交")},{CentralBank,EPage::Treasury,2,Harbor::Bank,TEXT("央行")},{BankHouse,EPage::Economy,4,Harbor::Bank,TEXT("银行")},{TvStation,EPage::News,0,Newspaper,TEXT("新闻")},{Stadium,EPage::Team,0,Rugby,TEXT("国家队")},{PostOffice,EPage::Stamps,0,Harbor::Stamp,TEXT("邮票")},{Station,EPage::Tourism,0,Boat,TEXT("游客")},{Hall,EPage::Journal,0,Trophy,TEXT("目标")},{School,EPage::Treasury,0,SchoolCap,TEXT("教育预算")},{Hospital,EPage::Treasury,0,HospitalIcon,TEXT("医疗预算")},{Police,EPage::Treasury,0,PoliceIcon,TEXT("治安预算")}};
        for(const auto& Way:Ways)if(Way.Kind==B.Kind){UI.Button(X,Y,W,44,Way.Text,TEXT("Page"),int(Way.Page),Way.Tab,Primary,Way.Icon);Y+=54;break;}
    }
    (void)Dept;(void)Pages;return Y;
}
// ---- somebody else's money: what the place earns, what it owes, what it pays and asks
double FirmBody(AHarborHUD& UI,const FPanel& S,double Y,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    const double X=S.X+Pad,W=S.W-Pad*2;FArrive In(UI,1,S.Since);
    if(B.Owner==Tide::Vacant)
    {
        const auto P=Tide::Prospect(G,L,B.Kind,B.Cell);const double Days=P.Days()*.4;UI.Round(X,Y,W,58,16,Blush,.6);UI.Txt(TEXT("空置招租"),X+18,Y+29,18,Brick,0,0,1,true);
        UI.Txt(Days>300?FString(TEXT("预计亏本")):TEXT("预计回本 ")+N(FMath::RoundToInt32(Days))+TEXT(" 天"),X+W-18,Y+29,16,Muted,2);return Y+70;
    }
    const auto* F=Tide::FirmAt(G.S,B.Id);if(!F)return Y;const double Cw=(W-16)/3,Gain=Tide::FirmProfit(*F,3);const bool House=Tide::IsHome(B.Kind);const auto* Shop=Tide::Sells(B.Kind)?Tide::ShopOf(G.S,B):nullptr;
    auto Tile=[&](int I,const TCHAR* Label,const FString& Value,uint32 Tint){const double U=Y+(I/3)*66,A=X+(I%3)*(Cw+8);UI.Round(A,U,Cw,60,15,Soft,.75);UI.Txt(Label,A+13,U+17,13.5,Muted,0,Cw-20);UI.Txt(Value,A+13,U+40,18,Tint,0,Cw-20,1,true);};
    Tile(0,TEXT("日利润"),F->Past.Num()?Swing(FMath::RoundToInt32(Gain)):FString(TEXT("–")),GoodBad(Gain));Tile(1,TEXT("现金"),Tens(F->Cash),F->Cash<0?Brick:Ink);Tile(2,TEXT("贷款"),F->Loan?Tens(F->Loan):FString(TEXT("–")),Ink);
    if(House)return Y+72;
    Tile(3,TEXT("日薪"),N(F->Pay?F->Pay:G.S.Economy.Wage),Ink);Tile(4,TEXT("定价"),Shop?FString(Tide::PriceNames[FMath::Clamp(Shop->Step,0,4)]):FString(TEXT("市价")),Ink);Tile(5,TEXT("亏损天数"),N(F->Red),F->Red>3?Brick:Ink);
    return Y+138;
}
// ---- a shop, seen as a building
double ShopBody(AHarborHUD& UI,const FPanel& S,double Y,double Bottom,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    const double X=S.X+Pad,W=S.W-Pad*2;const auto* Shop=Tide::ShopOf(G.S,B);
    if(Shop&&!B.Owner)
    {
        FArrive In(UI,1,S.Since);const double Cw=(W-16)/3;
        auto Tile=[&](int I,const TCHAR* Label,const FString& Value,uint32 Tint){UI.Round(X+I*(Cw+8),Y,Cw,62,15,Soft,.75);UI.Txt(Label,X+I*(Cw+8)+13,Y+17,13.5,Muted,0,Cw-20);UI.Txt(Value,X+I*(Cw+8)+13,Y+41,18.5,Tint,0,Cw-20,1,true);};
        Tile(0,TEXT("收入"),RollCount(UI,uint32(B.Id)*8+1,Shop->Today.Revenue),Amber);Tile(1,TEXT("顾客"),N(Shop->Today.Served),Ink);
        Tile(2,TEXT("评分"),Shop->Stars?FString::Printf(TEXT("%.1f"),Shop->Stars*.01):FString(TEXT("–")),Ink);
        Y+=74;
        UI.Button(X,Y,W,46,TEXT("经营"),TEXT("Inspect"),B.Id,0,Primary,Shopfront);
        Y+=60;
    }
    const auto Loud=Tide::Disturbed(L,B.Kind,B.Cell);
    if(Loud.Num()&&Y+62<Bottom)
    {
        FArrive In(UI,2,S.Since);const auto* First=L.ById(Loud[0]);const bool Me=Tide::Noisy(B.Kind);
        Trouble(UI,X,Y,W,54,Megaphone,Me?FString::Printf(TEXT("噪音影响 %d 家住宿"),Loud.Num()):FString(Tide::Plans[First->Kind].Label)+TEXT("噪音"),FString(),{TEXT("查看"),TEXT("Inspect"),Loud[0],1},true,false);Y+=64;
    }
    return StreetBody(UI,S,Y,Bottom,G,L,B);
}
// ---- while it is being built
double SiteBody(AHarborHUD& UI,const FPanel& S,double Y,const FSim& G,const FTILand& L,const FTIPlace& B,const Tide::FSiteEnd& End)
{
    using namespace Tide;
    const double X=S.X+Pad,W=S.W-Pad*2;
    const int Full=FMath::Max(1,B.Upgrade?Plans[B.Kind].Hours/2:B.Repair?FMath::Max(B.Hours,3):Plans[B.Kind].Hours),Hands=Crews(G,L);
    const bool Waiting=End.Ahead>=Hands;
    {
        FArrive In(UI,1,S.Since);
        const double Share=FMath::Clamp(1.-double(B.Hours)/Full,0.,1.);
        UI.Round(X,Y,W,124,18,Soft,.75);
        Ring(UI,X+62,Y+62,42,10,Share*Roll(UI,uint32(B.Id)*8+6,1.),Gold,Rule);UI.Txt(N(FMath::RoundToInt(Share*100*Roll(UI,uint32(B.Id)*8+6,1.)))+TEXT("%"),X+62,Y+62,22,Ink,1,0,1,true);
        UI.Txt(N(B.Hours)+TEXT(" 小时"),X+126,Y+48,26,Ink,0,W-142,1,true);
        UI.Txt(End.Day?HourText(End.Day,End.Hour,G.S.Day)+TEXT("完工"):FString(TEXT("排队中")),X+126,Y+80,16.5,Pine,0,W-142,1,true);
        Y+=134;
    }
    TArray<const FTIPerson*> Here;for(const auto& R:L.People)if(R.Mode==Builder&&R.Destination==B.Id)Here.Add(&R);
    TArray<const FTIPlace*> Others;for(const auto& Site:L.Places)if(Site.Hours>0&&Site.Id!=B.Id)Others.Add(&Site);
    if(Waiting)
    {
        FArrive In(UI,2,S.Since);
        Trouble(UI,X,Y,W,58,Hammer,FString::Printf(TEXT("排队 %d"),End.Ahead),FString::Printf(TEXT("施工队 %d"),Hands),B.Priority<2?FFix{TEXT("优先"),TEXT("PriorityTo"),B.Id,2}:FFix());Y+=68;
    }
    {
        FArrive In(UI,3,S.Since);
        Heading(UI,X,Y+12,TEXT("施工队"));
        for(int I=0;I<FMath::Min(5,Here.Num());++I){const double C=X+26+I*62;FaceDot(UI,*Here[I],C,Y+52,44,TEXT("Resident"),Here[I]->Id,0,Here[I]->Name);UI.Dot(C+16,Y+38,10,Fresh);UI.Icon(Hammer,C+16,Y+38,17);UI.Txt(Here[I]->Name,C,Y+84,13,Ink,1,60);}
        if(Here.IsEmpty()){const int H=G.S.Minute/60;UI.Icon(Hammer,X+26,Y+54,40);UI.Txt(Waiting?TEXT("排队中"):H>=20||H<7?TEXT("已下班"):TEXT("施工中"),X+58,Y+54,15,Muted,0,W-70);}
        Y+=104;
    }
    {
        FArrive In(UI,3,S.Since);
        UI.Txt(TEXT("优先级"),X,Y+20,15.5,Muted);UI.Segments(X+64,Y,W-64,40,{TEXT("低"),TEXT("中"),TEXT("高")},B.Priority,TEXT("PriorityTo"),B.Id);Y+=54;
    }
    if(Others.Num())
    {
        FArrive In(UI,4,S.Since);
        Heading(UI,X,Y+12,TEXT("其他工地"));Y+=28;
        const int Fit=FMath::Min(6,Others.Num());const double Cell=(W-40)/6;
        for(int I=0;I<Fit;++I)
        {
            const auto& Site=*Others[I];const double A=X+I*(Cell+8),Over=UI.Hover(A,Y,Cell,74,TEXT("Inspect"),Site.Id,1,Plans[Site.Kind].Label);
            UI.Round(A,Y-Over*2,Cell,74,14,Soft,.7+.3*Over);UI.Drawing(Site.Kind,A+Cell*.5,Y+29-Over*3,52);UI.Txt(N(Site.Hours)+TEXT("h"),A+Cell*.5,Y+61-Over*2,13,Muted,1,Cell-4,1,true);
        }
        Y+=86;
    }
    return Y;
}
// ---- the end of the panel: the next level and what else can be done
double Feet(AHarborHUD& UI,const FPanel& S,double Y,const FSim& G,const FTILand& L,const FTIPlace& B)
{
    using namespace Tide;
    auto& P=*UI.Captain;const double X=S.X+Pad,W=S.W-Pad*2;const auto& Plan=Plans[B.Kind];
    const bool Mine=!B.Owner&&B.Kind!=Hall;
    if(Mine&&!B.Hours&&B.Kind!=Fence&&B.Level<3)
    {
        const auto Lines=Gains(G,L,B);const auto Need=G.UpgradeCost(B);const int Fee=Need.Yuan;const bool Rich=G.S.Wallet>=Fee&&G.S.Treasury.Reserves>=Need.Dollars,Can=Rich&&B.Ready();
        if(Lines.Num())
        {
            FArrive In(UI,5,S.Since);
            const int Rows=FMath::Min(3,Lines.Num());const double Tall=38+Rows*23.;
            UI.Round(X-1,Y-1,W+2,Tall+2,18,Rule);UI.Round(X,Y,W,Tall,17,Fresh);
            UI.Txt(TEXT("等级 ")+N(B.Level+1),X+16,Y+19,16.5,Ink,0,0,1,true);UI.Icon(Clock,X+92,Y+19,18);UI.Txt(N(FMath::Max(1,Plan.Hours/2))+TEXT("h"),X+104,Y+19.5,14,Muted,0,0,1,true);
            for(int I=0;I<Rows;++I)
            {
                const auto& Gain=Lines[Rows<Lines.Num()&&I==Rows-1?Lines.Num()-1:I];const double U=Y+44+I*23;
                UI.Txt(Gain.Label,X+16,U,14.5,Muted,0,76);const double From=UI.Txt(Gain.Now,X+94,U,14.5,Muted,0,64);
                UI.Txt(TEXT("→"),X+103+From,U,14.5,Ghost);UI.Txt(Gain.Next,X+122+From,U,15.5,Gain.Cost?Amber:Pine,0,W-140-From-132,1,true);
            }
            const double Over=Can?UI.Hover(X+W-134,Y+10,124,Tall-20,TEXT("Upgrade"),B.Id):double(UI.Hit(X+W-134,Y+10,124,Tall-20,NAME_None,0,0,!Rich?(G.S.Wallet<Fee?TEXT("还差 ")+Tens(Fee-G.S.Wallet):TEXT("还差 $")+N((Need.Dollars-G.S.Treasury.Reserves)*10)):FString(TEXT("需要先开业"))))*0.,Down=UI.Push(TEXT("Upgrade"),B.Id);
            const double U=Y+10-Over*1.5+Down*2.5,Bh=Tall-20;
            if(Can)UI.Shade(X+W-128,U+2,112,Bh-4,14,.10+.10*Over);
            UI.Round(X+W-134,U,124,Bh,15,Can?Gold:Soft);if(Over>0)UI.Round(X+W-134,U,124,Bh,15,White,Over*.28);
            UI.Txt(TEXT("升级"),X+W-72,U+Bh*.5-(Bh>50?12:9),Bh>50?18.5:16,Can?0x4a3200:Ghost,1,0,1,true);UI.Txt(Tens(Fee)+(Need.Dollars?TEXT("  $")+N(Need.Dollars*10):FString()),X+W-72,U+Bh*.5+(Bh>50?13:10),Need.Dollars?13.5:15,Can?0x7a5600:Rich?Ghost:Red,1,112,1,true);
            Y+=Tall+12;
        }
    }
    {
        FArrive In(UI,6,S.Since);
        struct FDo {int Icon;FString Name,Under;FName Id;int A,B;bool Able,Hot;FString Help;};TArray<FDo> Do;
        Do.Add({Harbor::Pin,TEXT("前往"),FString(),TEXT("GoTo"),B.Id,0,true,false,FString()});
        if(Mine&&!IsRoad(B.Kind)&&!B.Hours)Do.Add({Arrows,TEXT("搬迁"),Tens(G.MovingFee(B)),TEXT("Carry"),B.Id,0,true,false,FString()});
        if(Mine&&!B.Hours&&!B.Protected&&!IsHome(B.Kind)&&!IsRoad(B.Kind)&&B.Kind!=Warehouse&&(Plan.Upkeep||Plan.Jobs))Do.Add({B.Online?Padlock:Key,B.Online?TEXT("停业"):TEXT("开业"),FString(),TEXT("Toggle"),B.Id,0,true,false,FString()});
        if(B.Kind!=Hall&&!G.Locked(B.Kind))Do.Add({Dropper,TEXT("吸取"),FString(),TEXT("Sample"),B.Id,0,true,false,FString()});
        if(!B.Hours&&B.Private())Do.Add({Harbor::Vote,TEXT("收归国有"),Tens(-G.PrivatePrice(B)),TEXT("Nationalise"),B.Id,0,true,false,TEXT("商会好感 −")});
        else if(Mine&&!B.Hours&&Tide::Leasable(B.Kind))Do.Add({Handshake,TEXT("出售产权"),TEXT("+")+Tens(G.PrivatePrice(B)),TEXT("Privatise"),B.Id,0,true,false,TEXT("转为私营并纳税")});
        if(Mine&&!B.Protected)
        {
            const bool Hot=Look.Armed==B.Id&&P.T-Look.ArmedAt<3.5;
            const bool Lived=IsHome(B.Kind)&&L.Occupants(B.Id)>0,Full=B.Kind==Warehouse&&L.StockTotal()>L.StockCap()-Tide::StoreRoom*B.Level;
            Do.Add({Dozer,Hot?TEXT("确认拆除"):TEXT("拆除"),TEXT("+")+Tens(G.Refund(B)),TEXT("PullDown"),B.Id,0,!Lived&&!Full,Hot,Lived?TEXT("尚有住户"):Full?TEXT("库容不足"):FString()});
        }
        const double Gap=8,Cell=FMath::Min(193.,(W-Gap*(Do.Num()-1))/FMath::Max(1,Do.Num()));
        for(int I=0;I<Do.Num();++I){const auto& One=Do[I];Tool(UI,X+I*(Cell+Gap),Y,Cell,72,One.Icon,One.Name,One.Under,One.Id,One.A,One.B,One.Able,One.Hot,One.Help);}
        Y+=72+Pad;
    }
    return Y;
}
void NeighbourMarks(AHarborHUD& UI,const FTILand& L,const FTIPlace& B,double Age)
{
    if(B.Hours)return;
    if(Tide::IsHome(B.Kind)){for(const auto& Near:Around(L,B.Cell))Mark(UI,L,*Near.Place,Near.Worth<0?Angry:Near.Place->Kind==Tide::Lamp?Lantern:Heart,Near.Worth<0?Coral:Jade,Age);}
    else if(const int Worth=Tide::Nudge(B.Kind)){for(const auto* House:HomesNear(L,B.Cell))Mark(UI,L,*House,Worth>0?Heart:Angry,Worth>0?Jade:Coral,Age);}
    else if(B.Kind==Tide::Hive){for(const auto& Other:L.Places)if((Other.Kind==Tide::Garden||Other.Kind==Tide::Orchard)&&Other.Ready()&&Tide::Range(Other.Cell,B.Cell)<=3)Mark(UI,L,Other,Leaflet,Jade,Age);}
}
void PlaceScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;auto& L=G.Here();
    const FTIPlace* Site=L.ById(P.Focus);
    if(!Site)for(const auto& B:L.Places)if(B.Hours>0){Site=&B;break;}
    if(!Site&&L.Places.Num())Site=&L.Places[0];
    if(!Site){UI.Opacity=1;UI.ShiftY=0;UI.Hits.Add({0,0,UI.W,UI.H,TEXT("Back"),0,0});return;}
    P.Focus=Site->Id;const auto& B=*Site;
    if(Look.Id!=B.Id||Look.Revision!=G.Revision||Look.Minute!=G.S.Minute)
    {
        Look.Id=B.Id;Look.Revision=G.Revision;Look.Minute=G.S.Minute;
        Look.Plan=Makes(B.Kind)?PlanRun(G,L,B):FRunPlan();Look.End=B.Hours>0?DoneAt(G,L,B.Id):FSiteEnd();
    }
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    if(Look.Shown!=B.Id||P.T<Look.Since){Look.Shown=B.Id;Look.Since=P.T;}
    LotFrame(UI,B,L.Id,P.T-Look.Since-.12);NeighbourMarks(UI,L,B,P.T-Look.Since-.2);
    UI.Mask(6,0,0,UI.W,118,0x0d2230,.16);
    const FPanel S=SidePanel(UI,B.Id);
    {const double Shift=UI.ShiftX;UI.ShiftX=0;TimePlate(UI);UI.ShiftX=Shift;}
    double Y;{FArrive In(UI,0,S.Since,0,8);Y=Head(UI,S,G,L,B,Look.Plan);}
    // What has to fit below the middle part: the next level and the row of tools
    const double Foot=72+Pad+(B.Level<3&&!B.Hours&&!B.Owner&&B.Kind!=Hall?119:0),Bottom=S.Y+S.Room-Foot;
    if(B.Hours>0)Y=SiteBody(UI,S,Y,G,L,B,Look.End);
    else if(IsHome(B.Kind))Y=HomeBody(UI,S,B.Private()?FirmBody(UI,S,Y,G,L,B):Y,Bottom,G,L,B);
    else if(B.Kind==Field)Y=FieldBody(UI,S,Y,G,B);
    else if(Sells(B.Kind))Y=ShopBody(UI,S,B.Private()?FirmBody(UI,S,Y,G,L,B):Y,Bottom,G,L,B);
    else if(Makes(B.Kind)&&Look.Plan.Item>=0)Y=MakerBody(UI,S,B.Private()?FirmBody(UI,S,Y,G,L,B):Y,Bottom,G,L,B,Look.Plan);
    else if(B.Kind==Well||B.Kind==Wind||B.Kind==Solar||B.Kind==Recycle||B.Kind==Warehouse)Y=UtilityBody(UI,S,B.Private()?FirmBody(UI,S,Y,G,L,B):Y,Bottom,G,L,B);
    else if(ServiceOf(B.Kind)>=0||B.Kind==Hall||B.Kind==ControlTower||B.Kind==LaunchPad||B.Kind==Capitol||B.Kind==Assembly||B.Kind==Embassy||B.Kind==CentralBank||B.Kind==BankHouse||B.Kind==TvStation||B.Kind==Offices||B.Kind==PostOffice||B.Kind==DataCentre||B.Kind==Shipyard||B.Kind==Landfill)Y=CivicBody(UI,S,B.Private()?FirmBody(UI,S,Y,G,L,B):Y,Bottom,G,L,B);
    else Y=StreetBody(UI,S,B.Private()?FirmBody(UI,S,Y,G,L,B):Y,Bottom,G,L,B);
    Y=Feet(UI,S,Y,G,L,B);
    PanelEnds(UI,S,Y);
}
}
namespace Harbor
{
FPlaceNow PlaceNow(const FSim& G,const FTILand& L,const FTIPlace& B)
{
    const auto Plan=Tide::Makes(B.Kind)?Tide::PlanRun(G,L,B):Tide::FRunPlan();const auto Now=StateOf(G,L,B,Plan);
    FPlaceNow Out;Out.Text=Now.Text;Out.Back=Now.Back;Out.Fore=Now.Fore;Out.Bad=Now.Back==Blush;
    if(!Out.Bad)return Out;
    if(Tide::Plans[B.Kind].Jobs&&!B.Jobs)Out.Icon=Recruit;
    else if(Plan.Hold!=Tide::EHold::None)Out.Icon=HoldText(G,L,B,Plan).Icon;
    else Out.Icon=B.Kind==Tide::Well?int(Drop):B.Kind==Tide::Wind||B.Kind==Tide::Solar?int(Bolt):B.Kind==Tide::Recycle?int(Bin):B.Kind==Tide::Warehouse?int(Crate):int(Warn);
    return Out;
}
bool PlacePages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Project)return false;
    PlaceScreen(UI);return true;
}
void PlaceCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom)
{
    const auto* B=P.Game.Here().ById(P.Focus);if(!B)return;
    // Turn no further than it takes to see the front, and step back for anything tall.
    const double Front=26.+B->Turn*90.,Wish=Front+FMath::Clamp(FMath::FindDeltaAngleDegrees(Front,P.Game.S.Camera),-48.,48.);
    const bool Tall=B->Kind==Tide::Apt||B->Kind==Tide::Wind||B->Kind==Tide::Beacon||B->Kind==Tide::Mast,Wide_=Tide::Large(B->Kind),Huge=B->Kind==Tide::Hotel||B->Kind==Tide::Ferris||Wide_;
    const int Span=FMath::Max(Tide::Plans[B->Kind].Wide,Tide::Plans[B->Kind].Deep);Zoom=Wide_?3300.+Span*820.:Huge?4300.:Tall?3500.:Tide::IsHome(B->Kind)||Tide::Nudge(B->Kind)?3150.:2750.;Pitch=Huge?-30.:-36.;
    Target=Tide::MiddleOf(*B);Yaw=ClearYaw(P,MakeArrayView(&Target,1),Wish,72,Pitch,B->Id);
    const FVector2D Ahead(FMath::Cos(FMath::DegreesToRadians(Yaw)),FMath::Sin(FMath::DegreesToRadians(Yaw)));
    Target+=Ahead*(Huge?2.2:Tall?1.2:.25);
    PanelView(P,Target,Yaw,Pitch,Zoom);
}
bool PlaceCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    using namespace Tide;
    auto& G=P.Game;auto& L=G.Here();
    if(Id==TEXT("Beside"))
    {
        // A click next to the panel: another building, somebody in the street, or nothing at all.
        const FActionTile Goal=P.MouseOK?P.Aim():FActionTile();
        if(L.Person(Goal.Person)){P.Focus=Goal.Person;P.Show(EPage::Person,Goal.Person);return true;}
        const auto* There=L.ById(Goal.Place);
        if(There&&!IsRoad(There->Kind)&&There->Kind!=Fence&&!(P.Page==EPage::Project&&There->Id==P.Focus))
        {
            P.Focus=There->Id;if(Sells(There->Kind)&&There->Ready()&&!There->Owner&&P.Page!=EPage::Project)P.Show(EPage::Stores,There->Id);else if(P.Page!=EPage::Project)P.Show(EPage::Project,There->Id);
            return true;
        }
        if(!There||There->Id!=P.Focus||P.Page!=EPage::Project)P.Back();
        return true;
    }
    if(Id==TEXT("Flip"))
    {
        const auto* Now=L.ById(P.Focus);if(!Now)return true;
        TArray<int> Same;for(const auto& Other:L.Places)if(Other.Kind==Now->Kind)Same.Add(Other.Id);Same.Sort();
        P.Focus=Same[(Same.IndexOfByKey(Now->Id)+A+Same.Num())%Same.Num()];Look.Armed=0;return true;
    }
    if(Id==TEXT("LookTo")){if(auto* Site=L.ById(A);Site&&!Site->Owner){Site->Style=FMath::Clamp(B,0,int(CountStyles)-1);++G.Revision;}return true;}
    if(Id==TEXT("CropTo")){if(auto* Site=L.ById(A);Site&&!Site->Owner&&B>=0&&B<6){Site->Crop=B;++G.Revision;G.Report(FString(TEXT("作物改为"))+Goods[B].Label);}return true;}
    if(Id==TEXT("SeedTo")){G.S.SelectedSeed=FMath::Clamp(A,0,5);return true;}
    if(Id==TEXT("PriorityTo")){if(auto* Site=L.ById(A);Site&&!Site->Owner){Site->Priority=FMath::Clamp(B,0,2);G.Assign(L);G.Schedule(L);++G.Revision;}return true;}
    if(Id==TEXT("BudgetOf"))return G.SetBudgetOf(A,B),true;
    if(Id==TEXT("Privatise"))return G.Privatise(A),true;
    if(Id==TEXT("Nationalise"))return G.Nationalise(A),true;
    if(Id==TEXT("PlanNear")){const auto* Near=L.ById(B);const FVector2D At=Near?Pt(Near->Cell):G.S.Player;P.Command(TEXT("Plan"),A);if(P.Designing())P.Offset=At;return true;}
    if(Id==TEXT("Restock")){P.Show(EPage::Wholesale,A,0);P.Pick=A;return true;}
    if(Id==TEXT("Hire"))
    {
        // The best pair of hands that has nothing to do
        const auto* Site=L.ById(A);if(!Site)return true;int Best=0,Score=INT_MAX;
        for(const auto& R:L.People)if(R.Adult()&&!R.Work&&!R.AwayFor&&!(R.Business&&L.ById(R.Business))){const auto* Home_=L.ById(R.Home);const int V=Range(Home_?Home_->Cell:Cell(R.Position),Site->Cell)*7-R.Skill*2;if(V<Score){Score=V;Best=R.Id;}}
        if(Best)PutAt(G,Best,A);else G.Fail(TEXT("暂无空闲人力"));return true;
    }
    if(Id==TEXT("PullDown"))
    {
        if(Look.Armed!=A||P.T-Look.ArmedAt>3.5){Look.Armed=A;Look.ArmedAt=P.T;return true;}
        Look.Armed=0;if(G.SellBuilding(A)){P.Show(EPage::Play);P.Sfx(3);}
        return true;
    }
    return false;
}
}
