#include "HarborHUD.h"
#include "IslandClimate.h"
#include "HarborGuide.h"
#include "HarborState.h"
#include "IslandPolitics.h"
#include "IslandPress.h"
#include "IslandAbroad.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"
#include "HarborNight.h"
#include "IslandOutlook.h"
#include "HarborKit.h"
#include "HarborTasks.h"
#include "HarborTerms.h"
#include "HarborEconomy.h"
#include "IslandCompany.h"
#include "IslandGuide.h"
#include "HarborShops.h"
#include "CoastalScene.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandStorm.h"
#include "IslandVisitors.h"
#include "GameFramework/PlayerController.h"
using namespace Harbor;

namespace
{
int MoodFace(int Mood){return Mood>=82?Love:Mood>=60?Happy:Mood>=38?Flat:Angry;}
int GuestsHere(const Tide::FSim& G)
{
    int People=0;
    for(const auto& Guest:G.S.VisitorBook.Guests)if(Guest.Island==G.S.Local)People+=Guest.Size;
    return People;
}
// ---- the pieces of the main screen. Pictures and numbers, words only where there is no other way.
void Tablet(AHarborHUD& UI,double X,double Y,double W,double H,double R){UI.Shade(X,Y,W,H,R,.20);UI.Round(X,Y,W,H,R,Fresh,.97);}
// What the day has brought so far, less what is due when the books close. Red in the morning, green once the day has earned its keep.
struct FToday {int Yuan=0,Dollars=0;};
FToday ResultToday(const AIslandCaptain& B)
{
    static int64 Key=-1;static FToday Value;const auto& S=B.Game.S;const int64 Now=((int64(B.Epoch)*100000+S.Day)*1440+S.Minute)*64+S.Lands[S.Local].Places.Num()%64;
    if(Now!=Key){Key=Now;const auto Late=Tide::Tonight(B.Game);Value.Yuan=S.Today.OperatingNet()+Late.Net();Value.Dollars=S.Today.DollarsIn-S.Today.DollarsOut-Late.Dollars;}
    return Value;
}
void ClockPlate(AHarborHUD& UI)
{
    auto& B=*UI.Captain;auto& G=B.Game;auto& S=G.S;
    if(UI.SeenEpoch!=B.Epoch){UI.SeenEpoch=B.Epoch;UI.LastBalance=S.Wallet;UI.MoneyShown=S.Wallet;UI.MoneyAnim=0;}
    if(UI.LastBalance!=S.Wallet){if(UI.LastBalance&&B.T>.5){UI.FloatChange=S.Wallet-UI.LastBalance;UI.MoneyAnim=1.;}else UI.MoneyShown=S.Wallet;UI.LastBalance=S.Wallet;}
    UI.MoneyShown=B.Subtle||FMath::Abs(UI.MoneyShown-S.Wallet)<.6?double(S.Wallet):FMath::FInterpTo(UI.MoneyShown,double(S.Wallet),UI.Dt,7.);
    // The hour, the sky, and how fast it all goes
    const double Night=Harbor::NightHour(),X=22,Y=20,H=60,Mid=Y+28,Cut=X+206;constexpr double Arms=1;
    const double Wide=212+Arms*188;Tablet(UI,X,Y,Wide,H,22);
    const FString Date=FString(Tide::Season[S.Term()])+TEXT("第 ")+N((S.Day-1)%Tide::SeasonDays+1)+TEXT(" 天");
    const double A=UI.Hover(X+58,Y,Cut-X-62,H,TEXT("Page"),int(EPage::Calendar),0,Date),W=UI.Hover(X+4,Y,54,H,TEXT("Page"),int(EPage::Weather),0,Tide::StormEye(S)?TEXT("风眼"):S.Storm.Phase==Tide::StormLanding&&S.Weather==Tide::Gale?TEXT("台风"):Tide::SkyName(S.Day,S.Weather));
    UI.Icon(Tide::SkyIcon(S.Day,S.Weather),X+35,Mid,46+W*3,1,S.Weather==0&&!B.Subtle?FMath::Sin(B.T*.81)*8.:0.);
    const FString Hour=Night<0?G.TimeText():FString::Printf(TEXT("%02d:%02d"),int(Night)%24,int(FMath::Frac(Night)*60));
    const double Clock_=UI.Txt(Hour,X+64,Mid,27,A>.3?0x0b7d73:Ink,0,0,1,true);
    const bool Weekend=(S.Day-1)%7>=5;UI.Txt(Tide::WeekdayName(S.Day),X+72+Clock_,Mid+2,15,Weekend?0xc93f3a:Muted,0,0,1,true);
    UI.Round(X+18,Y+H-7,Wide-36,3,1.5,Rule);if(Night<0)UI.Round(X+18,Y+H-7,FMath::Max(3.,(Wide-36)*double(S.Minute-Tide::DayStart)/(Tide::Dusk-Tide::DayStart)),3,1.5,Sea);
    if(Arms>.3)
    {
        const double Keep=UI.Opacity;UI.Opacity*=FMath::Clamp((Arms-.3)/.6,0.,1.);UI.Rect(Cut-2,Y+13,1.2,30,Rule);
        for(int I=0;I<4;++I)
        {
            const int Rate=I==3?4:I;const double L=Cut+5+45*I,O=UI.Hover(L,Y+5,45,46,TEXT("Speed"),Rate,0,I?N(I):FString(TEXT("空格"))),C=L+22.5;const bool On=Night<0&&Rate==B.Speed;
            if(On)UI.Round(L+1,Y+6,43,42,14,Rate?Sea:Gold);else if(O>0)UI.Round(L+1,Y+6,43,42,14,Soft,O);
            const uint32 Tint=On?(Rate?White:0x4a3200):Muted;
            if(!I){for(double D:{-5.4,5.4})UI.Round(C+D-2.7,Mid-10,5.4,18,2.2,Tint);continue;}
            const double Step=8.4,Left=C-(I*Step+2.4)*.5;for(int J=0;J<I;++J)for(int Q=0;Q<8;++Q)UI.Rect(Left+J*Step+Q*1.1,Mid-1-(8-Q),1.2,(8-Q)*2,Tint);
        }
        UI.Opacity=Keep;
    }
    Harbor::Explain(UI,TEXT("日结"),X+2,Y+2,Wide-4,H-4);
    UI.Motion.FindOrAdd(0x5bef)=X+Wide;
}
// Treasury, dollars, citizens, support: the four numbers a country lives by, and what today does to each.
void StatePlate(AHarborHUD& UI,double LeftEnd,double RightEnd)
{
    auto& B=*UI.Captain;auto& G=B.Game;auto& S=G.S;const auto Today=ResultToday(B);const auto& Log=S.Politics.Log;const bool Late=S.Day>1||S.Minute>12*60;
    struct FCell {int Tab,Icon;FString Value,Change;double Way;EPage Page;const TCHAR* Name;bool Red;const TCHAR* Term;};
    const int Crowd=S.Population(),Grown=S.History.Num()&&S.History[0].Population>0?Crowd-S.History[0].Population:0,Swayed=Log.Num()>1?S.Politics.Support-Log[1]:0;
    const FCell Cells[]={
        {0,Coin,Tens(FMath::RoundToInt(UI.MoneyShown)),Late?Swing(Today.Yuan):FString(),double(Today.Yuan),EPage::Treasury,TEXT("国库，今天"),S.Wallet<0,TEXT("国库")},
        {1,Dollar,N(S.Treasury.Reserves*10),Late?(Today.Dollars>0?FString(TEXT("+")):FString())+N(Today.Dollars*10):FString(),double(Today.Dollars),EPage::Treasury,TEXT("外汇，今天"),S.Treasury.Reserves<100,TEXT("外汇")},
        {1,Friends,N(Crowd),Grown?Sign(Grown):FString(),double(Grown),EPage::Nation,TEXT("人口，比昨天"),false,TEXT("人口")},
        {0,Harbor::Vote,N(S.Politics.Support)+TEXT("%"),Swayed?Sign(Swayed):FString(),double(Swayed),EPage::Politics,TEXT("支持率，比昨天"),S.Politics.Support<50,TEXT("支持率")}};
    TArray<const FCell*> Shown;for(const auto& C:Cells)Shown.Add(&C);
    if(Shown.IsEmpty())return;
    constexpr double Tall=60;double Wide=16;TArray<double> Spans;for(const auto* C:Shown){const double Need=FMath::Max(UI.Len(C->Value,22,0,true),C->Change.IsEmpty()?0.:UI.Len(C->Change,13.5,0,true)+12)+62;Spans.Add(Need);Wide+=Need;}
    double& Room=UI.Motion.FindOrAdd(0x9a1c,Wide);Room=B.Subtle?Wide:FMath::FInterpTo(Room,Wide,UI.Dt,10.);
    const bool Fits=RightEnd-LeftEnd>=Room+24;const double X=Fits?FMath::Clamp(UI.W*.5-Room*.5,LeftEnd+12,RightEnd-12-Room):22,Y=Fits?20:88;Tablet(UI,X,Y,Room,Tall,22);Harbor::Explain(UI,TEXT("FigureRow"),X,Y,Room,Tall);
    double L=X+8;
    for(int I=0;I<Shown.Num();++I)
    {
        const auto& C=*Shown[I];const double Span=Spans[I];if(L+Span>X+Room+8)break;const bool Money=!I;
        const double A=UI.Hover(L,Y+2,Span,Tall-4,TEXT("Page"),int(C.Page),C.Tab,C.Change.IsEmpty()?FString():FString(C.Name).RightChop(FString(C.Term).Len()+1)+TEXT(" ")+C.Change);Harbor::Explain(UI,C.Term,L,Y+2,Span,Tall-4);
        if(A>0)UI.Round(L+2,Y+5,Span-4,Tall-10,15,Soft,A);
        const double Jump=Money&&UI.MoneyAnim>.7&&!B.Subtle?FMath::Sin((1-UI.MoneyAnim)/.3*PI)*4:0;UI.Icon(C.Icon,L+25,Y+30,36+A*2+Jump);
        const bool Two=!C.Change.IsEmpty();UI.Txt(C.Value,L+48,Y+(Two?22.5:30.5),22,C.Red?Red:Ink,0,0,1,true);
        if(Two)
        {
            const bool Up=C.Way>=0;const uint32 Tint=C.Way==0?Muted:Up?0x0b8f63:Red;const double M=Y+45;if(C.Way!=0)for(int Q=0;Q<7;++Q){const double K=Up?Q:6-Q;UI.Rect(L+52-K*.62,M-4+Q*1.1,K*1.24+1,1.2,Tint);}
            UI.Txt(C.Change.StartsWith(TEXT("+"))||C.Change.StartsWith(TEXT("-"))?C.Change.Mid(1):C.Change,L+(C.Way!=0?61:48),M+.5,13.5,Tint,0,0,1,true);
        }
        if(I)UI.Rect(L-.5,Y+15,1,30,Rule);
        if(Money&&UI.MoneyAnim>0)
        {
            UI.MoneyAnim=FMath::Max(0.,UI.MoneyAnim-UI.Dt*.62);const double Rise=1.-FMath::Pow(UI.MoneyAnim,2.2),Show=FMath::Clamp(FMath::Min(UI.MoneyAnim*3.,(1.-UI.MoneyAnim)*9.),0.,1.);
            const FString Text=Swing(UI.FloatChange);const double Long=UI.Len(Text,18,0,true)+26,Q=Y+Tall+8-8*Rise;UI.Round(L+4,Q,Long,28,14,UI.FloatChange>0?Leaf:Blush,.96*Show);UI.Txt(Text,L+4+Long*.5,Q+14,18,UI.FloatChange>0?0x0b7d73:0xb3322f,1,0,Show,true);
        }
        L+=Span;
    }
}
// Rank, telephone, menu. Returns where it begins.
double TownPlate(AHarborHUD& UI,double Right)
{
    auto& B=*UI.Captain;auto& G=B.Game;auto& S=G.S;double L=Right-46;
    auto Knob=[&](int Icon,EPage Page,const TCHAR* Help,int Badge,bool Turns)
    {
        const double A=UI.Hover(L,27,46,46,TEXT("Page"),int(Page),0,Help);UI.Shade(L,27,46,46,23,.20);UI.Dot(L+23,50,23,Fresh,.97);UI.Icon(Icon,L+23,50,31+A*2,1,Turns?A*24:0);
        if(Badge>0){const FString Text=Badge>99?FString(TEXT("99+")):N(Badge);const double W=FMath::Max(20.,UI.Len(Text,12.5,0,true)+11);UI.Round(L+30,22,W,20,10,Coral);UI.Txt(Text,L+30+W*.5,32,12.5,White,1,0,1,true);}
        L-=54;
    };
    Knob(Gear,EPage::Pause,TEXT("菜单   Esc"),0,true);
    Knob(Phone,EPage::Phone,TEXT("手机   Tab"),0,false);
    {
        const double Wide=94,X=L+46-Wide;Tablet(UI,X,20,Wide,60,22);const double A=UI.Hover(X+2,22,Wide-4,56,TEXT("Page"),int(EPage::Nation),2,TEXT("世界排名   R"));
        if(A>0)UI.Round(X+4,25,Wide-8,50,15,Soft,A);UI.Icon(Trophy,X+29,50,36+A*2);UI.Txt(N(S.Company.Rank),X+52,50.5,22,Ink,0,0,1,true);L=X-8;
    }
    return L;
}
// The goals of the chapter: a picture, a word, how far along. A click goes where it is done.
void GoalCard(AHarborHUD& UI,double Right,double& Down)
{
    auto& B=*UI.Captain;auto& G=B.Game;auto& S=G.S;
    if(!B.ShowGuide||S.Chapter>=Tide::StoryCount||S.Local!=0&&S.Chapter<5)return;
    const double Wide=300,X=Right-Wide;
    if(G.Objective()>=100)
    {
        const double A=UI.Hover(X,Down,Wide,64,TEXT("Chapter")),Beat=B.Subtle?0:FMath::Sin(B.T*5.),U=Down-A*2;
        UI.Shade(X,U,Wide,64,22,.3);UI.Round(X,U,Wide,64,22,Gold);if(A>0)UI.Round(X,U,Wide,64,22,White,A*.25);
        UI.Icon(Present,X+42,U+32,46,1,Beat*7);UI.Txt(TEXT("目标 ")+N(S.Chapter+1)+TEXT(" 完成"),X+78,U+21,15.5,0x5c4300,0,0,1,true);UI.Txt(TEXT("领取奖励"),X+78,U+43,19,0x3d2a00,0,0,1,true);
        const FString Pay=Tens(Tide::Chapters[S.Chapter].Reward);UI.Txt(Pay,X+Wide-20,U+32.5,22,0x3d2a00,2,0,1,true);UI.Icon(Coin,X+Wide-40-UI.Len(Pay,22,0,true),U+32,32);
        Down+=76;return;
    }
    const auto Goals=Harbor::GoalsNow(G);const auto Opens=G.OpenedBy(S.Chapter+1);constexpr double Row=50,Head=44,Foot=42;const double Tall=Head+Goals.Num()*Row+Foot;
    Tablet(UI,X,Down,Wide,Tall,20);Harbor::Explain(UI,TEXT("GoalCard"),X,Down,Wide,Tall);
    UI.Txt(TEXT("目标 ")+N(S.Chapter+1),X+20,Down+24,18,Ink,0,0,1,true);UI.Txt(Tide::Chapters[S.Chapter].Name,X+Wide-20,Down+24.5,15.5,Muted,2,170,1,true);
    for(int I=0;I<Goals.Num();++I)
    {
        const auto& T=Goals[I];const bool Done=T.Done(),Go=!Done&&!T.Fix.Id.IsNone();const double U=Down+Head+I*Row,Mid=U+Row*.5;
        const double A=Go?UI.Hover(X+6,U,Wide-12,Row,T.Fix.Id,T.Fix.A,T.Fix.B):UI.Hover(X+6,U,Wide-12,Row,TEXT("Page"),int(EPage::Journal));
        if(A>0)UI.Round(X+6,U+1,Wide-12,Row-2,14,Soft,A);
        UI.Icon(T.Icon,X+34,Mid,32+A*2,Done?.6:1.);UI.Txt(T.Label,X+62,Mid-(Done?0.:9.),16.5,Done?Muted:Ink,0,Wide-(Done?106:84),1,true);
        if(Done){UI.Dot(X+Wide-28,Mid,11,Jade);CheckMark(UI,X+Wide-28,Mid,4.8,2.6,White);continue;}
        const double Count=UI.Txt(T.Count(),X+Wide-20,Mid+12,14.5,Muted,2,120,1,true);UI.Meter(X+62,Mid+9,Wide-94-Count,6,T.Share(),Gold,Rule);
    }
    // What it brings
    const double F=Down+Tall-Foot*.5-2;UI.Rect(X+18,Down+Tall-Foot-2,Wide-36,1,Rule);UI.Icon(Present,X+34,F,24);const double Paid=UI.Txt(Tens(Tide::Chapters[S.Chapter].Reward),X+54,F+.5,15.5,Amber,0,0,1,true);
    if(Opens.Num())UI.Txt(TEXT("解锁 ")+N(Opens.Num())+TEXT(" 种建筑"),X+Wide-20,F+.5,15,Muted,2,Wide-94-Paid);
    Down+=Tall+12;
}
void AlertRows(AHarborHUD& UI,double Right,double& Down)
{
    auto& B=*UI.Captain;auto& G=B.Game;int Shown=0;const int Most=2;
    for(const auto& Alert:Harbor::Alerts(G))
    {
        if(Shown>=Most)break;
        if(Alert.Common&&Harbor::Watched(B))continue; // the card above speaks of it, with more than one way out
        const uint32 Key=GetTypeHash(Alert.Text.Left(4))^GetTypeHash(Alert.Fix.A*31+Alert.Icon);
        double& Slide=UI.Motion.FindOrAdd(Key,B.Subtle?1.:0.);Slide=FMath::Min(1.,Slide+UI.Dt*3.6);
        const double In=1.-FMath::Pow(1.-Slide,3.),Wide=FMath::Clamp(UI.Len(Alert.Text,16,0,true)+82,150.,300.),X=Right-Wide+(1.-In)*330,U=Down+Shown*50;
        const double A=UI.Hover(X,U,Wide,42,Alert.Fix.Id,Alert.Fix.A,Alert.Fix.B,Alert.Fix.Label);
        Tablet(UI,X,U-A*1.5,Wide,42,21);
        UI.Dot(X+22,U+21-A*1.5,16,Alert.Bad?Blush:Leaf);UI.Icon(Alert.Icon,X+22,U+21-A*1.5,24);
        UI.Txt(Alert.Text,X+46,U+21.5-A*1.5,16,Ink,0,Wide-74,1,true);Arrow(UI,X+Wide-17,U+21-A*1.5,4.6,2.4,A>.3?Sea:Ghost,1);
        ++Shown;
    }
    Down+=Shown*50;
}
void Dock(AHarborHUD& UI)
{
    auto& B=*UI.Captain;auto& G=B.Game;auto& S=G.S;
    // Everything a president can turn to, from the first minute. Four groups, so that the eye finds its way: what to put up, the
    // country itself, the world outside, and the office. The word under the pointer says what is behind it.
    struct FDock {int Group,Icon;const TCHAR* Name;const TCHAR* Key;EPage Page;};
    static const FDock Docks[]={{0,Tools,TEXT("建造"),TEXT("B"),EPage::Build},{1,Layers,TEXT("国情"),TEXT("N"),EPage::Nation},{1,Trend,TEXT("经济"),TEXT("J"),EPage::Economy},{1,Harbor::Bank,TEXT("财政"),TEXT("K"),EPage::Treasury},
        {2,Container,TEXT("贸易"),TEXT("U"),EPage::Trade},{2,Ship,TEXT("过境"),TEXT("T"),EPage::Transit},{2,Plane,TEXT("旅游"),TEXT("G"),EPage::Tourism},
        {3,Harbor::Vote,TEXT("政治"),TEXT("P"),EPage::Politics},{3,EmbassyIcon,TEXT("外交"),TEXT("O"),EPage::Abroad},{3,Newspaper,TEXT("新闻"),TEXT("I"),EPage::News}};
    constexpr int Many=UE_ARRAY_COUNT(Docks);static const TCHAR* Groups[4]={nullptr,TEXT("DockHome"),TEXT("DockWorld"),TEXT("DockState")};
    constexpr double Cell=78,H=88,Pad=8,Gap=14;const double Width=Many*Cell+8*Pad+3*Gap,U=UI.H-H-16;double Left=UI.W*.5-Width*.5;
    for(int I=0;I<Many;)
    {
        int End=I;while(End<Many&&Docks[End].Group==Docks[I].Group)++End;const double Wide=(End-I)*Cell+Pad*2;
        Tablet(UI,Left,U,Wide,H,26);if(const TCHAR* Name=Groups[Docks[I].Group])Harbor::Explain(UI,Name,Left,U,Wide,H);
        for(;I<End;++I)
        {
        const auto& Item=Docks[I];const double C=Left+Pad+Cell*(I-(End-int((Wide-Pad*2)/Cell+.5))+.5);
        const double A=UI.Hover(C-Cell*.5,U+3,Cell,H-6,TEXT("Page"),int(Item.Page),0,Item.Key),Down=UI.Push(TEXT("Page"),int(Item.Page));Harbor::Explain(UI,Item.Name,C-Cell*.5,U+3,Cell,H-6);
        if(A>.01)UI.Round(C-38,U+6,76,H-12,20,Soft,A);
        UI.Icon(Item.Icon,C,U+35-A*5+Down*3,52+A*7);UI.Txt(Item.Name,C,U+71,15.5,Ink,1,72,1,true);
        // What waits behind the button
        const int Waits=Item.Page==EPage::Politics?S.Politics.Demands.Num():Item.Page==EPage::Abroad?int(S.Abroad.Visit>0)+int(S.Abroad.Council):Item.Page==EPage::Trade?S.Trade.Offers.Num():0;
        if(Waits>0){const FString Text=N(FMath::Min(99,Waits));const double W=FMath::Max(21.,UI.Len(Text,13,0,true)+12);UI.Round(C+10,U+7,W,21,10.5,Coral);UI.Txt(Text,C+10+W*.5,U+17.5,13,White,1,0,1,true);}
        }
        Left+=Wide+Gap;
    }
}
}
void AHarborHUD::GameScreen()
{
    auto& B=*Captain;
    Opacity*=Harbor::ArrivalFade();if(Opacity<.01)return;
    Mask(6,0,0,W,118,0x0d2230,.18);
    Mask(5,0,H-120,W,120,0x0d2230,.18);
    WorldSigns();
    const double Right=W-22;
    ClockPlate(*this);const double Ends=TownPlate(*this,Right);StatePlate(*this,Motion.FindRef(0x5bef),Ends);
    double Down=90;
    // Where it could all lead, how things stand, what others ask for. While the card is unfolded the goals step aside.
    const bool Open=Harbor::GuideCard(*this,Right,Down);if(!Open)GoalCard(*this,Right,Down);
    if(!Harbor::Touring(B)){Harbor::DeskRows(*this,Right,Down);Harbor::MatterRows(*this,Right,Down,Open?0:2);AlertRows(*this,Right,Down);}
    Dock(*this);
    if(!B.Speed)
    {
        const double Y=B.Hint>0?142:96;Round(W*.5-30,Y,60,40,20,Gold);for(double D:{-9.,3.})Round(W*.5+D,Y+11,6.5,18,2.6,0x4a3200);
    }
}
void AHarborHUD::WorldSigns()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;
    auto* PC=GetOwningPlayerController();if(!PC)return;
    auto& L=G.Here();Harbor::MarketSigns(*this);
    auto Project=[&](FVector2D At,double Height,FVector2D& Out)
    {
        if(!PC->ProjectWorldLocationToScreen(Tide::WorldAt(L.Id,At,Height),Out))return false;
        Out/=Sc;
        return Out.X>48&&Out.X<W-48&&Out.Y>104&&Out.Y<H-126;
    };
    for(auto& B:L.Places)
    {
        FVector2D V;
        if(!B.Hours&&!(B.Kind==Tide::Field&&B.Ripe()&&P.LiveZoom<=9400.))continue;
        if(!Project(Tide::Pt(B.Cell),B.Hours?270:149,V))continue;
        if(B.Hours)
        {
            // A ring of progress around the helmet
            const int Total=B.Upgrade?FMath::Max(1,Tide::Plans[B.Kind].Hours/2):FMath::Max(1,Tide::Plans[B.Kind].Hours);
            Shade(V.X-46,V.Y-17,92,34,17,.2);Round(V.X-46,V.Y-17,92,34,17,Fresh,.97);
            Icon(Hammer,V.X-27,V.Y-1,27);
            Txt(N(B.Hours)+TEXT(" 小时"),V.X+13,V.Y-4,14,Ink,1,56,1,true);
            Meter(V.X-10,V.Y+7,46,4,1.-double(B.Hours)/Total,Gold,Rule);
        }
        else
        {
            const double Y=V.Y+(P.Subtle?0:3.*FMath::Sin(P.T*2.35+B.Id));
            Shade(V.X-17,Y-17,34,34,17,.18);Dot(V.X,Y-2,17,Fresh);
            Good(B.Crop,V.X,Y-2,28.);
        }
    }
    // Small bubbles over guests who just made up their mind about something
    const FTIGuest* Pointed=nullptr;double Near=34;FVector2D PointedAt=FVector2D::ZeroVector;
    if(P.LiveZoom<12500.)for(const auto& Guest:S.VisitorBook.Guests)
    {
        const auto* Drawn=P.Scene?P.Scene->GuestPos.Find(Guest.Id):nullptr;
        if(Guest.Island!=S.Local||!Drawn&&!Tide::GuestVisible(G,Guest))continue;
        const FVector2D At=Drawn?*Drawn:Guest.Position;
        FVector2D V;if(!Project(At,205,V))continue;
        const double Reach=FVector2D::Distance({V.X,V.Y+26},{Mx,My});
        if(P.MouseOK&&Reach<Near){Near=Reach;Pointed=&Guest;PointedAt=V;}
        const int Age=S.Minute-Guest.NoteAt;
        if(Guest.Note<0||Age<0||Age>14||P.LiveZoom>9400.)continue;
        const double Pop=P.Subtle?1.:FMath::Clamp(1.-double(Age)/14.,0.,1.),Alpha=FMath::Clamp(Pop*3.,0.,1.);
        Shade(V.X-15,V.Y-32,30,30,15,.18*Alpha);Dot(V.X,V.Y-18,15.5,Fresh,Alpha);
        Dot(V.X,V.Y-2,3.5,Fresh,Alpha);
        Icon(Guest.Note,V.X,V.Y-18,22,Alpha);
        if(Guest.NoteBad){Dot(V.X+11,V.Y-28,6.5,Coral,Alpha);Txt(TEXT("!"),V.X+11,V.Y-28,11,White,1,0,Alpha,true);}
    }
    if(Pointed&&!P.Hover.Person&&!Over())
    {
        const auto& Guest=*Pointed;
        const FString Doing=Tide::GuestDoing(G,Guest);
        const FString Cash=TEXT("消费 ")+N(Guest.Spent);
        const double Wide=FMath::Clamp(FMath::Max(Len(Doing,15.5),Len(Cash,14))+78.,196.,330.);
        const double X=FMath::Clamp(PointedAt.X-Wide*.5,14.,W-Wide-14.),Y=FMath::Max(108.,PointedAt.Y-104.);
        Box(X,Y,Wide,82,17,Fresh);
        Icon(MoodFace(Guest.Mood),X+32,Y+41,42);
        Txt(FString(Tide::GuestTypes[Guest.Type].Label)+(Guest.Size>1?TEXT("  ×")+N(Guest.Size):FString()),X+62,Y+20,16.5,Ink,0,Wide-76,1,true);
        Txt(Doing,X+62,Y+42,15.5,0x0b7d73,0,Wide-76);
        Txt(Cash,X+62,Y+63,14,Muted,0,Wide-76);
    }
}
void AHarborHUD::PhoneScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    const double PW=404,PH=FMath::Min(772.,H-24),X=FMath::RoundToDouble((W-PW)*.5),Y=FMath::RoundToDouble((H-PH)*.5);
    Hits.Add({0,0,W,H,TEXT("Back"),0,0});
    // Body and wallpaper. The sky behind the icons follows the time of day.
    Shade(X,Y,PW,PH,58,.42);
    Round(X,Y,PW,PH,58,0x0f171d);Round(X+3,Y+3,PW-6,PH-6,55,0x27343d);Round(X+7,Y+7,PW-14,PH-14,51,0x0a1014);
    const double SX=X+13,SY=Y+13,SW=PW-26,SH=PH-26,Hour=S.Minute/60.;
    const uint32 High=Hour<7?0x7fb6d9:Hour<16.5?0x3aa7d8:Hour<19?0xf08a6b:0x1b2c52,LowTint=Hour<7?0xffd9b0:Hour<16.5?0x9fe6dc:Hour<19?0x6d5aa8:0x3a5a8c;
    Round(SX,SY,SW,SH,45,High);
    Mask(5,SX+1,SY+SH*.25,SW-2,SH*.75-44,LowTint,.95);Round(SX,SY+SH-90,SW,90,45,LowTint,.95);
    Hits.Add({X,Y,PW,PH,NAME_None,0,0});
    // Status bar
    Txt(G.TimeText(),SX+42,SY+25,15.5,White,1,0,1,true);
    Round(SX+SW*.5-52,SY+11,104,28,14,0x0a1014);
    Icon(Wifi,SX+SW-66,SY+24,20);
    Round(SX+SW-50,SY+18,26,13,4,White,.45);Round(SX+SW-48.5,SY+19.5,23*FMath::Clamp(double(S.Energy)/FMath::Max(1,S.Vigour()),.08,1.),10,3,White);
    // Clock
    Txt(G.TimeText(),X+PW*.5,SY+88,58,White,1,0,1,true);
    Txt(FString(Tide::WeekdayName(S.Day))+TEXT("   ")+Tide::Season[S.Term()]+TEXT("第 ")+N((S.Day-1)%Tide::SeasonDays+1)+TEXT(" 天"),X+PW*.5,SY+132,16.5,White,1,SW-40,1,true);
    // Notifications
    double Top=SY+158;
    const auto News=Alerts(G);
    for(int I=0;I<FMath::Min(2,News.Num());++I)
    {
        const auto& Alert=News[I];
        const double A=Hover(SX+14,Top,SW-28,50,Alert.Fix.Id,Alert.Fix.A,Alert.Fix.B);
        Round(SX+14,Top,SW-28,50,17,White,.80+.2*A);
        Icon(Alert.Icon,SX+42,Top+25,31);
        Txt(Alert.Text,SX+66,Top+25,15.5,Ink,0,SW-172,1,true);
        Txt(Alert.Fix.Label,SX+SW-30,Top+25,14.5,0x0b7d73,2,96,1,true);
        Top+=57;
    }
    // Apps
    struct FApp {int Icon;FString Name;EPage Page;int Tab,Badge;uint32 Tint;};
    TArray<FApp> Apps;auto Put=[&](const FApp& Item){Apps.Add(Item);};
    Put({Trophy,TEXT("目标"),EPage::Journal,0,int(G.Objective()>=100&&S.Chapter<Tide::StoryCount),0xffffff});
    Put({Calendar,TEXT("日历"),EPage::Calendar,0,0,0xffffff});
    Put({Boat,TEXT("地图"),EPage::Map,0,0,0xffffff});
    Put({Shopfront,TEXT("企业"),EPage::Economy,1,0,0xffffff});
    Put({Friends,TEXT("国民"),EPage::Citizens,0,0,0xffffff});
    Put({Megaphone,TEXT("推广"),EPage::Marketing,1,0,0xffffff});
    if(S.Chapter>=3||S.Team.Founded)Put({Rugby,TEXT("国家队"),EPage::Team,0,int(Tide::MatchToday(G)),0xffffff});
    if(S.Lands[0].Built(Tide::PostOffice))Put({Harbor::Stamp,TEXT("邮票"),EPage::Stamps,0,0,0xffffff});
    int Chat=0;
    for(const auto* Module:Tide::Modules())
    {
        Tide::FLauncher Item;
        if(!Module->Launcher(G,Item))continue;
        if(Item.Page==EPage::GroupChat){Chat=Item.Badge;continue;}
        if(Item.Page!=EPage::Weather&&Item.Page!=EPage::Staff)continue;
        Put({Item.Icon,Item.Label,Item.Page,Item.Tab,Item.Badge,0xffffff});
    }
    Put({Question,TEXT("帮助"),EPage::Help,0,0,0xffffff});
    Put({Gear,TEXT("设置"),EPage::Settings,0,0,0xffffff});
    auto App=[&](const FApp& Item,double CX,double CY,double Size,bool Label)
    {
        const double A=Hover(CX-Size*.62,CY-Size*.6,Size*1.24,Size*(Label?1.6:1.2),TEXT("Page"),int(Item.Page),Item.Tab);
        const double Big=Size+A*4;
        Shade(CX-Big*.5+3,CY-Big*.5+2,Big-6,Big-4,Size*.28,.16);
        Round(CX-Big*.5,CY-Big*.5-A*2,Big,Big,Size*.29,Item.Tint);
        Icon(Item.Icon,CX,CY-A*2,Big*.76);
        if(Label)Txt(Item.Name,CX,CY+Size*.5+14,13.5,White,1,86,1,true);
        if(Item.Badge>0){Dot(CX+Big*.42,CY-Big*.42,11,Coral);Txt(N(FMath::Min(99,Item.Badge)),CX+Big*.42,CY-Big*.42,12.5,White,1,0,1,true);}
    };
    const double Dock=SY+SH-98,Room=Dock-14-Top;
    const int Rows=FMath::Max(1,FMath::Min(5,int(Room/92.)));
    const double Gap=FMath::Min(98.,Room/Rows);
    P.Scroll=FMath::Clamp(P.Scroll,0,(Apps.Num()-1)/(Rows*4));
    for(int I=0;I<Rows*4&&I+P.Scroll*Rows*4<Apps.Num();++I)App(Apps[I+P.Scroll*Rows*4],SX+SW*(I%4+.5)/4.+(1.5-I%4)*-2.,Top+38+(I/4)*Gap,58,true);
    if(Apps.Num()>Rows*4)for(int I=0;I<=(Apps.Num()-1)/(Rows*4);++I)
    {
        const double CX=X+PW*.5+(I-(Apps.Num()-1)/(Rows*4)*.5)*18;
        Hit(CX-9,Dock-18,18,18,TEXT("Scroll"),I-P.Scroll);
        Dot(CX,Dock-9,I==P.Scroll?4.5:3.5,White,I==P.Scroll?1.:.5);
    }
    Round(SX+12,Dock,SW-24,84,32,White,.38);
    const FApp Main[]={{Star,TEXT("点评"),EPage::Reviews,0,S.VisitorBook.Unread,0xffffff},{Bubbles,TEXT("群聊"),EPage::GroupChat,0,Chat,0xffffff},{Harbor::Camera,TEXT("动态"),EPage::Album,0,0,0xffffff},{Foldout,TEXT("地图"),EPage::Map,0,0,0xffffff}};
    for(int I=0;I<4;++I)App(Main[I],SX+SW*(I+.5)/4.+(1.5-I)*4.,Dock+42,58,false);
    Round(X+PW*.5-62,Y+PH-22,124,5,2.5,White,.85);
}
void AHarborHUD::Feedback()
{
    auto& B=*Captain;
    if(B.Hint>0&&B.IsPlaying&&!B.Game.Notice.IsEmpty()&&B.Page!=EPage::Postcard&&B.Page!=EPage::NewGame&&B.Page!=EPage::Title&&B.Page!=EPage::StoryReward)
    {
        // Messages drop in from the top like a phone notification.
        const FString& Text=B.Game.Notice;
        const double Wide=FMath::Clamp(Len(Text,17,0,true)+72,170.,720.),In=B.Subtle?1.:FMath::Clamp(B.Hint*4.,0.,1.);
        const double Y=(B.Designing()?84:B.Page==EPage::Play?92:22)-(1.-In)*22;
        Opacity=In;
        Shade(W*.5-Wide*.5,Y,Wide,44,18,.24);
        Round(W*.5-Wide*.5,Y,Wide,44,18,Fresh,.98);
        Dot(W*.5-Wide*.5+27,Y+22,15,B.Game.GoodNews?Leaf:Blush);
        Icon(B.Game.GoodNews?Harbor::Tick:Harbor::Warn,W*.5-Wide*.5+27,Y+22,B.Game.GoodNews?23:21);
        Txt(Text,W*.5+18,Y+22.5,17,Ink,1,Wide-66,1,true);
        Opacity=1;
    }
    if(B.BurstLife>0&&B.BurstItem>=0&&B.BurstQty!=0&&B.Page==EPage::Play)
    {
        FVector2D Pixel;
        if(GetOwningPlayerController()->ProjectWorldLocationToScreen(Tide::WorldAt(B.Game.S.Local,Tide::Pt(B.BurstAt),230+(1.25-B.BurstLife)*95),Pixel))
        {
            Pixel/=Sc;const double Alpha=FMath::Clamp(B.BurstLife*2.4,0.,1.);
            Shade(Pixel.X-42,Pixel.Y-18,84,36,18,.2*Alpha);Round(Pixel.X-42,Pixel.Y-18,84,36,18,Fresh,.97*Alpha);
            Good(B.BurstItem,Pixel.X-21,Pixel.Y,30,Alpha);Txt(Sign(B.BurstQty),Pixel.X+15,Pixel.Y,20,B.BurstQty>0?0x0b7d73:Red,1,46,Alpha,true);
        }
    }
    if(!Tip.IsEmpty()&&B.MouseOK)
    {
        const auto Rows=Wrapped(Tip,15.5,380,5);
        double Wide=60;for(const auto& Row:Rows)Wide=FMath::Max(Wide,Len(Row,15.5));
        Wide+=28;const double Tall=Rows.Num()*22.+14;
        const double X=FMath::Clamp(TipX-Wide*.5,10.,W-Wide-10.);
        double Y=TipY-Tall-3;if(Y<10)Y=FMath::Min(H-Tall-10.,TipY+78);
        Round(X,Y,Wide,Tall,11,Deep,.95);
        for(int I=0;I<Rows.Num();++I)Txt(Rows[I],X+14,Y+18+I*22,15.5,Fresh);
    }
}
