#include "HarborKit.h"
#include "IslandClimate.h"
#include "CoastalScene.h"
#include "IslandAvatar.h"
#include "IslandBuildKit.h"
#include "IslandVisitors.h"
#include "Engine/Canvas.h"

namespace
{
struct FPanelView {double PageSince=-1,Since=0,Open=0,Last=-9,Free=0,Tall=0,Goal=420;int Subject=0;} Panel_;
}
namespace Harbor
{
bool ToScreen(const AHarborHUD& UI,int Island,FVector2D At,double Height,FVector2D& Out);
FArrive::FArrive(AHarborHUD& Hud,int Order,double Since,double DX,double DY):UI(Hud),X(Hud.ShiftX),Y(Hud.ShiftY),O(Hud.Opacity)
{
    Seen=UI.Captain->Subtle?1.:Ease((UI.Captain->T-Since-Order*.022)/.14);
    UI.ShiftX+=DX*(1.-Seen);UI.ShiftY+=DY*(1.-Seen);UI.Opacity*=Seen;
}
double Roll(AHarborHUD& UI,uint32 Key,double Value,double Speed)
{
    double& Shown=UI.Motion.FindOrAdd(HashCombine(0x70113u,Key),0.);
    Shown=UI.Captain->Subtle||FMath::Abs(Shown-Value)<FMath::Max(.5,FMath::Abs(Value)*.002)?Value:FMath::FInterpTo(Shown,Value,UI.Dt,Speed);
    return Shown;
}
FString RollMoney(AHarborHUD& UI,uint32 Key,int Value){return Tens(FMath::RoundToInt(Roll(UI,Key,Value)));}
FString RollCount(AHarborHUD& UI,uint32 Key,int Value){return N(FMath::RoundToInt(Roll(UI,Key,Value)));}
FPanel SidePanel(AHarborHUD& UI,int Subject,double Wide)
{
    auto& P=*UI.Captain;auto& V=Panel_;
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    const bool Turned=V.PageSince!=UI.PageSince;bool Opened=false;
    if(Turned){V.PageSince=UI.PageSince;if(P.T-V.Last>.15||P.T<V.Last){V.Open=P.T;V.Tall=0;Opened=true;}} // from one panel to the next it stays where it is
    if(Turned||V.Subject!=Subject){V.Subject=Subject;V.Since=P.T;}
    V.Last=P.T;
    FPanel S;S.W=Wide;S.X=UI.W-Wide-PanelGap;S.Y=PanelGap;S.Room=UI.H-PanelGap*2;S.Since=V.Since+(V.Open==V.Since?.05:0.);S.Opened=Opened;V.Free=S.X;
    if(V.Tall<=0||P.Subtle)V.Tall=V.Goal;else V.Tall=FMath::FInterpTo(V.Tall,V.Goal,UI.Dt,24.);
    UI.Hits.Add({0,0,UI.W,UI.H,TEXT("Beside"),0,0}); // the world next to it still answers
    UI.ShiftX=P.Subtle?0.:(1.-Ease((P.T-V.Open)/.19))*(Wide+PanelGap+20);
    UI.Shade(S.X,S.Y,S.W,V.Tall,26,.30);UI.Round(S.X,S.Y,S.W,V.Tall,26,Fresh,.985);
    UI.Hit(S.X,S.Y,S.W,V.Tall,NAME_None);
    return S;
}
void PanelEnds(AHarborHUD& UI,const FPanel& S,double Bottom){Panel_.Goal=FMath::Min(S.Room,Bottom-S.Y);UI.ShiftX=UI.ShiftY=0;UI.Opacity=1;}
void PanelClose(AHarborHUD& UI,const FPanel& S)
{
    const double X=S.X+S.W-32,Y=S.Y+32,A=UI.Hover(X-18,Y-18,36,36,TEXT("Back"),0,0,TEXT("关闭   Esc"));
    UI.Dot(X,Y,17,A>0?Rule:Soft);Cross(UI,X,Y,5.5+A,2.5,Muted);
}
void TimePlate(AHarborHUD& UI,bool Pause)
{
    auto& P=*UI.Captain;const auto& S=P.Game.S;const bool Stopped=!P.Speed;
    const double Skip=Pause?0.:-48.,Wide=452+Skip;
    UI.Shade(22,20,Wide,54,20,.2);UI.Round(22,20,Wide,54,20,Fresh,.97);UI.Hit(22,20,Wide,54,NAME_None);
    if(Pause)
    {
        const double A=UI.Hover(27,25,42,44,TEXT("Speed"),Stopped?FMath::Max(1,P.OldSpeed):0,0,Stopped?TEXT("继续"):TEXT("暂停"));
        UI.Round(28,26,40,42,14,Stopped?Gold:Soft,Stopped?1.:.55+.45*A);
        if(Stopped)for(int I=0;I<9;++I)UI.Rect(43+I*1.2,38.5+I,1.3,17-I*2,0x4a3200);
        else for(double D:{42.,50.})UI.Round(D,39,4.5,16,2,Muted);
    }
    UI.Icon(Tide::SkyIcon(S.Day,S.Weather),90+Skip,47,30);UI.Txt(P.Game.TimeText(),110+Skip,47.5,20,Ink,0,0,1,true);
    UI.Rect(176+Skip,34,1.2,26,Rule);
    double& Shown=UI.MoneyShown;if(!P.Subtle&&FMath::Abs(Shown-S.Wallet)>.6)Shown=FMath::FInterpTo(Shown,double(S.Wallet),UI.Dt,7.);else Shown=S.Wallet;
    UI.LastBalance=S.Wallet;
    UI.Icon(Coin,198+Skip,47,30);const double Sum=UI.Txt(Tens(FMath::RoundToInt(Shown)),218+Skip,47.5,20,S.Wallet<0?Red:Ink,0,112,1,true);(void)Sum;
    UI.Rect(330+Skip,34,1.2,26,Rule);UI.Icon(Dollar,352+Skip,47,30);UI.Txt(Tens(S.Treasury.Reserves),371+Skip,47.5,20,S.Treasury.Reserves<100?Red:Ink,0,98,1,true);
}
void PanelView(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom)
{
    // Half of what the panel hides, measured in world units at the distance of the subject.
    const double Screen=Panel_.Last>0&&Panel_.Free>0?Panel_.Free+PanelWide+PanelGap:1440.,Hidden=(PanelWide+PanelGap)*.5/Screen;
    const double Across=2*Zoom*FMath::Tan(FMath::DegreesToRadians(27.5))/Tide::Unit;
    const FVector2D Right(-FMath::Sin(FMath::DegreesToRadians(Yaw)),FMath::Cos(FMath::DegreesToRadians(Yaw)));
    Target+=Right*(Across*Hidden);
    (void)P;(void)Pitch;
}
static double Covered(const AIslandCaptain& P,FVector2D At,double Yaw,double Pitch,int Ignore)
{
    // Walks back along the line of sight and adds up what is taller than it.
    using namespace Tide;
    const auto& L=P.Game.Here();const FVector2D Back(-FMath::Cos(FMath::DegreesToRadians(Yaw)),-FMath::Sin(FMath::DegreesToRadians(Yaw)));
    const double Rise=FMath::Tan(FMath::DegreesToRadians(-Pitch))*Unit;double Sum=0;FIntPoint Counted(-99,-99);
    for(double D=.18;D<4.4;D+=.14)
    {
        const FVector2D Q=At+Back*D;const FIntPoint C=Cell(Q);if(C==Counted)continue;
        const FVector2D In=Q-Pt(C);double High=0;
        if(const auto* B=L.At(C))
        {
            if(B->Id==Ignore||OpenTile(B->Kind)||FMath::Max(FMath::Abs(In.X),FMath::Abs(In.Y))>.43)continue;
            const auto* Life=Clay::Kit::LifeOf(*B);High=Life&&Life->High>0?Life->High:300.;
        }
        else if(const auto* N=L.Node(C);N&&N->Kind==Tree&&In.Size()<.42)High=330;
        if(const double Over=High-85.-Rise*D;Over>0){Sum+=.4+Over/250.;Counted=C;}
    }
    return Sum;
}
double ClearYaw(const AIslandCaptain& P,TArrayView<const FVector2D> Seen,double Wanted,double Spread,double Pitch,int Ignore)
{
    static struct {double Yaw=0,Time=-9,Wanted=0;FVector2D At=FVector2D(-999,-999);int Ignore=-1,Epoch=-1;} Held;
    auto Blocked=[&](double Yaw){double Sum=0;for(const auto& At:Seen)Sum+=Covered(P,At,Yaw,Pitch,Ignore);return Sum;};
    const FVector2D At=Seen[0];
    // People walk: hold on to a good direction as long as it stays good.
    const bool Same=Held.Epoch==P.Epoch&&Held.Ignore==Ignore&&FVector2D::Distance(Held.At,At)<(Ignore?.1:1.2)&&FMath::Abs(FMath::FindDeltaAngleDegrees(Held.Wanted,Wanted))<(Ignore?2.:25.)&&P.T>=Held.Time;
    if(Same&&(P.T-Held.Time<.8||Blocked(Held.Yaw)<.3)){Held.At=At;return Held.Yaw;}
    double Best=Wanted,Least=1e9;
    for(double Off=0;Off<=Spread+.1;Off+=12.)for(int Side:{1,-1})
    {
        if(!Off&&Side<0)continue;
        const double Yaw=Wanted+Off*Side,Cost=Blocked(Yaw)*80.+Off*.5;
        if(Cost<Least){Least=Cost;Best=Yaw;}
    }
    Held.Yaw=Best;Held.Time=P.T;Held.Wanted=Wanted;Held.At=At;Held.Ignore=Ignore;Held.Epoch=P.Epoch;
    return Best;
}
void Heading(AHarborHUD& UI,double X,double CY,const FString& Text,const FString& Right,double Width,uint32 Tint)
{
    const double Used=Right.IsEmpty()?0:UI.Txt(Right,X+Width-3,CY+.5,15,Tint,2,Width*.6,1,true);
    UI.Txt(Text,X,CY,17.5,Ink,0,Width-Used-10,1,true);
}
void Cross(AHarborHUD& UI,double X,double Y,double Size,double Thick,uint32 Tint,double Alpha)
{
    UI.Stroke(X-Size,Y-Size,X+Size,Y+Size,Thick,Tint,Alpha);UI.Stroke(X-Size,Y+Size,X+Size,Y-Size,Thick,Tint,Alpha);
}
void Arrow(AHarborHUD& UI,double X,double Y,double Size,double Thick,uint32 Tint,int Way,double Alpha)
{
    UI.Stroke(X-Size*.5*Way,Y-Size,X+Size*.5*Way,Y,Thick,Tint,Alpha);UI.Stroke(X+Size*.5*Way,Y,X-Size*.5*Way,Y+Size,Thick,Tint,Alpha);
}
void CheckMark(AHarborHUD& UI,double X,double Y,double Size,double Thick,uint32 Tint,double Alpha)
{
    UI.Stroke(X-Size,Y,X-Size*.25,Y+Size*.75,Thick,Tint,Alpha);UI.Stroke(X-Size*.25,Y+Size*.75,X+Size,Y-Size*.7,Thick,Tint,Alpha);
}
void Ring(AHarborHUD& UI,double X,double Y,double R,double Thick,double Share,uint32 Fore,uint32 Back)
{
    // Thick canvas lines are wider on the diagonal, so the ring is a string of beads close enough to look like one stroke.
    Share=FMath::Clamp(Share,0.,1.);const double Around=2*PI*R,Gap=FMath::Max(1.1,Thick*.15);
    auto Bead=[&](double T,double Size,uint32 Tint){UI.Dot(X+FMath::Sin(T*2*PI)*R,Y-FMath::Cos(T*2*PI)*R,Size*.5,Tint);};
    const int All=FMath::Max(12,FMath::CeilToInt(Around/Gap)),Lit=FMath::Max(1,FMath::CeilToInt(Around*Share/Gap));
    if(Share<.999)for(int I=0;I<All;++I)Bead(double(I)/All,Thick,Back);
    if(Share>0)for(int I=0;I<=Lit;++I)Bead(Share*I/Lit,Thick,Fore);
}
void Dashed(AHarborHUD& UI,double X,double Y,double R,uint32 Tint)
{
    for(int I=0;I<12;++I)
    {
        const double A=I*PI/6,B=A+PI/11;
        UI.Stroke(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R,X+FMath::Cos(B)*R,Y+FMath::Sin(B)*R,1.8,Tint);
    }
}
int MoodIcon(int Mood){return Mood>=80?Love:Mood>=58?Happy:Mood>=42?Flat:Angry;}
uint32 MoodPaper(int Mood){return Mood>=58?Leaf:Mood>=42?Butter:Blush;}
void FaceDot(AHarborHUD& UI,const FTIPerson& R,double X,double Y,double Size,FName Id,int A,int B,const FString& Help)
{
    const double Over=Id.IsNone()&&Help.IsEmpty()?0.:UI.Hover(X-Size*.5,Y-Size*.5,Size,Size,Id,A,B,Help),Down=UI.Push(Id,A,B),K=Size*(1+.07*Over-.08*Down);
    UI.Dot(X,Y-Over*2,K*.5,MoodPaper(R.Mood));UI.Face(Tide::PortraitIndex(R),X,Y-Over*2,K*.98);
}
void Tool(AHarborHUD& UI,double X,double Y,double W,double H,int Picture,const FString& Name,const FString& Under,FName Id,int A,int B,bool Able,bool Hot,const FString& Help)
{
    const double Over=Able?UI.Hover(X,Y,W,H,Id,A,B,Help):double(UI.Hit(X,Y,W,H,NAME_None,0,0,Help))*0.,Down=Able?UI.Push(Id,A,B):0.;
    UI.Round(X,Y+Down*1.5,W,H-Down*1.5,16,Hot?Red:Soft,Hot?1.:Able?.62+.38*Over:.35);
    UI.Icon(Picture,X+W*.5,Y+24-Over*2+Down*2,30+Over*2,Able?1.:.35);
    UI.Txt(Name,X+W*.5,Y+(Under.IsEmpty()?53:49),14.5,Hot?White:Able?Ink:Ghost,1,W-6,1,true);
    if(!Under.IsEmpty())UI.Txt(Under,X+W*.5,Y+64,12,Hot?0xffd9d6:Able?Muted:Ghost,1,W-6);
}
void Trouble(AHarborHUD& UI,double X,double Y,double W,double H,int Picture,const FString& Text,const FString& Why,const FFix& Fix,bool Bad,bool Main)
{
    const bool Go=!Fix.Id.IsNone();const double Wide=Go?FMath::Max(84.,UI.Len(Fix.Label,16,0,true)+30):0.;
    UI.Round(X,Y,W,H,16,Bad?Blush:Soft);
    UI.Icon(Picture,X+30,Y+H*.5,34);
    const double Room=W-58-Wide-(Go?22:12);
    if(Why.IsEmpty())UI.Txt(Text,X+56,Y+H*.5,16.5,Bad?0x8f2420:Ink,0,Room,1,true);
    else {UI.Txt(Text,X+56,Y+H*.5-10,16.5,Bad?0x8f2420:Ink,0,Room,1,true);UI.Txt(Why,X+56,Y+H*.5+12,13.5,Bad?Brick:Muted,0,Room);}
    if(Go)UI.Button(X+W-Wide-12,Y+(H-38)*.5,Wide,38,Fix.Label,Fix.Id,Fix.A,Fix.B,Main?Primary:Neutral);
}
void LotFrame(AHarborHUD& UI,const FTIPlace& B,int Island,double Age)
{
    FVector2D Half(.5,.5);if(Tide::Large(B.Kind)){const auto& Plan=Tide::Plans[B.Kind];Half=FVector2D(Plan.Deep,Plan.Wide)*.5;if(B.Turn&1)Swap(Half.X,Half.Y);}
    LotFrameAt(UI,Island,Tide::MiddleOf(B),Half,Age,1);
}
void LotFrame(AHarborHUD& UI,int Island,FIntPoint At,double Age,double Size){LotFrameAt(UI,Island,Tide::Pt(At),FVector2D(.5,.5),Age,Size);}
void LotFrameAt(AHarborHUD& UI,int Island,FVector2D C,FVector2D Half,double Age,double Size)
{
    auto& P=*UI.Captain;
    const double In=P.Subtle?1.:Ease(Age*3.2),R=.05+(1.-In)*.35+(P.Subtle?0.:.014*FMath::Sin(P.T*3.2)),Arm=.2;if(In<.03)return;
    for(int Pass=0;Pass<2;++Pass)for(double SX:{-1.,1.})for(double SY:{-1.,1.})
    {
        FVector2D A,B,D;const FVector2D Corner(C.X+SX*(Half.X+R),C.Y+SY*(Half.Y+R));
        if(!ToScreen(UI,Island,Corner,16,A)||!ToScreen(UI,Island,Corner-FVector2D(SX*Arm,0),16,B)||!ToScreen(UI,Island,Corner-FVector2D(0,SY*Arm),16,D))continue;
        const double Thick=(Pass?4.6:7.6)*Size,Alpha=(Pass?1.:.2)*In;const uint32 Tint=Pass?White:0x0d2230;const double Down=Pass?0.:1.2;
        UI.Stroke(A.X,A.Y+Down,B.X,B.Y+Down,Thick,Tint,Alpha);UI.Stroke(A.X,A.Y+Down,D.X,D.Y+Down,Thick,Tint,Alpha);UI.Dot(A.X,A.Y+Down,Thick*.5,Tint,Alpha);UI.Dot(B.X,B.Y+Down,Thick*.5,Tint,Alpha);UI.Dot(D.X,D.Y+Down,Thick*.5,Tint,Alpha);
    }
}
void NamePin(AHarborHUD& UI,FVector2D At,const FString& Text,double Age)
{
    auto& P=*UI.Captain;const double In=P.Subtle?1.:Ease(Age*3.6);if(In<.03)return;
    const double W=UI.Len(Text,16,0,true)+30,Y=At.Y-46-(1-In)*18+(P.Subtle?0.:FMath::Sin(P.T*3.)*2.),X=At.X-W*.5;
    UI.Shade(X,Y,W,32,16,.24*In);UI.Round(X,Y,W,32,16,Sea,In);for(int I=0;I<9;++I)UI.Rect(At.X-9+I,Y+31+I,18-I*2,1.5,Sea,In);
    UI.Txt(Text,At.X,Y+16.5,16,White,1,0,In,true);
}
bool ToScreen(const AHarborHUD& UI,int Island,FVector2D At,double Height,FVector2D& Out)
{
    const FVector V=UI.Surface()->Project(Tide::WorldAt(Island,At,Height),false);
    Out=FVector2D(V.X,V.Y)/UI.Sc;return V.Z>0;
}
FString HourText(int Day,int Hour,int Today)
{
    return (Day==Today?FString(TEXT("今天")):Day==Today+1?FString(TEXT("明天")):Day==Today+2?FString(TEXT("后天")):Day<Today+7?FString(Tide::WeekdayName(Day)):N(Day-Today)+TEXT(" 天后"))+TEXT(" ")+N(Hour)+TEXT(" 点");
}
}
