#include "HarborGuide.h"
#include "HarborAdvice.h"
#include "HarborBuild.h"
#include "HarborHUD.h"
#include "HarborIntro.h"
#include "HarborKit.h"
#include "HarborTerms.h"
#include "TideIsland.h"
#include "CoastalScene.h"
#include "IslandClimate.h"
#include "IslandFestival.h"
#include "IslandGuide.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

using namespace Harbor;

namespace
{
struct FGuideView
{
    int Epoch=-1;double Since=0;
    int Tour=-1,Stop=0,Next=-1;                  // the page being gone through, and the one the card proposes
    double StopAt=0,Lost=0,Rested=0;             // since when at this stop, for how long its label is missing, when the last one ended
    bool Again=false,WasLet=true;
    TArray<FMatter> All;int Pick=MatterNone;bool Unfolded=false;double Thought=-99,CardAt=0;int Shown=-1;
    double Rise=0,Risen=0;                       // the view goes up from the pier
    int Day=0;double Card=0;
    bool Forced=false;
    double Steps=0,Zoomed=0;FVector2D Last=FVector2D::ZeroVector; // how far the view has been moved by hand
    double Silent=0;int Missing=0,Acts=0,ActDay=0;
} View;

bool Watching(const AIslandCaptain& P){return P.IsPlaying&&P.ShowGuide&&(View.Forced||P.Newcomer||!(P.Demo||P.Testing||P.Reviewing));}
bool Active(const AIslandCaptain& P){return Watching(P)&&P.Game.S.Guide.Led;}
bool Toured(const AIslandCaptain& P,int Tour){return (P.Game.S.Guide.Toured>>Tour&1)!=0;}
const FTideHit* FindHit(const AHarborHUD& UI,FName Id,int A){const FTideHit* Out=nullptr;for(const auto& Hit:UI.Hits)if(Hit.Id==Id&&(A<0||Hit.A==A)&&(!Out||Hit.W<Out->W-1))Out=&Hit;return Out;}
const FMatter* Current(){for(const auto& M:View.All)if(M.Key==View.Pick)return &M;return View.All.Num()?&View.All[0]:nullptr;}
void Outline(AHarborHUD& UI,double X,double Y,double W,double H,double R,double Thick,uint32 Tint,double Alpha)
{
    R=FMath::Min3(R,W*.5,H*.5);
    UI.Stroke(X+R,Y,X+W-R,Y,Thick,Tint,Alpha);UI.Stroke(X+R,Y+H,X+W-R,Y+H,Thick,Tint,Alpha);UI.Stroke(X,Y+R,X,Y+H-R,Thick,Tint,Alpha);UI.Stroke(X+W,Y+R,X+W,Y+H-R,Thick,Tint,Alpha);
    const FVector2D Mid[]={{X+W-R,Y+H-R},{X+R,Y+H-R},{X+R,Y+R},{X+W-R,Y+R}};
    for(int C=0;C<4;++C)for(int I=0;I<5;++I)
    {
        const double A=(C+I/5.)*PI*.5,B=(C+(I+1)/5.)*PI*.5;UI.Stroke(Mid[C].X+FMath::Cos(A)*R,Mid[C].Y+FMath::Sin(A)*R,Mid[C].X+FMath::Cos(B)*R,Mid[C].Y+FMath::Sin(B)*R,Thick,Tint,Alpha);
    }
}
void MorningCard(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& S=P.Game.S;
    const double Age=3.-View.Card,In=P.Subtle?1.:FMath::Clamp(FMath::Min(Age*3.2,View.Card*2.6),0.,1.),Soft_=1.-FMath::Pow(1.-In,3.);
    const FString Day=TEXT("第 ")+N(S.Day)+TEXT(" 天");const int Festival=Tide::FestivalOn(S.Day);
    const FString Mark=Festival!=Tide::NoFestival?FString(Tide::Festivals[Festival].Name):FString(Tide::WeekdayName(S.Day));
    const double Long=UI.Len(Day,37,0,true),Tag=UI.Len(Mark,17,0,true)+26,Wide=Long+Tag+124,X=(UI.W-Wide)*.5,Y=118-(1.-Soft_)*26;
    UI.Opacity=Soft_;UI.Shade(X,Y,Wide,76,30,.34);UI.Round(X,Y,Wide,76,30,Deep,.88);
    UI.Icon(Tide::SkyIcon(S.Day,S.Weather),X+48,Y+38,54);UI.Txt(Day,X+86,Y+39,37,White,0,0,1,true);
    UI.Chip(X+98+Long,Y+23,Tag,Mark,Festival!=Tide::NoFestival?Gold:Petrol,Festival!=Tide::NoFestival?0x4a3200:Mint,30);UI.Opacity=1;
}
void Keys(AHarborHUD& UI)
{
    // How to look around, without a word: four keys, the wheel, and a right button that drags. It goes once somebody has tried.
    auto& P=*UI.Captain;const double Seen=FMath::Clamp(FMath::Min((P.T-View.Since)*2.5,(3.6-View.Steps)*1.6),0.,1.);if(Seen<=0)return;
    auto* PC=UI.GetOwningPlayerController();const double K=50,Gap=6,Wide=340,X=UI.W*.5-Wide*.5+24,Y=UI.H-146;const double Beat=P.Subtle?0:P.T*1.35;
    struct FKeyCap {const TCHAR* Name;FKey Key;double X,Y;};const FKeyCap Caps[]={{TEXT("W"),EKeys::W,1,0},{TEXT("A"),EKeys::A,0,1},{TEXT("S"),EKeys::S,1,1},{TEXT("D"),EKeys::D,2,1}};
    UI.Shade(X-24,Y-20,Wide,K*2+Gap+40,30,.28*Seen);UI.Round(X-24,Y-20,Wide,K*2+Gap+40,30,Deep,.66*Seen);
    for(int I=0;I<4;++I)
    {
        const bool Held=PC&&PC->IsInputKeyDown(Caps[I].Key)||int(Beat)%5==I&&FMath::Frac(Beat)<.55;const double A=X+Caps[I].X*(K+Gap),B=Y+Caps[I].Y*(K+Gap)+(Held?4:0);
        UI.Round(A,B+(Held?1:5),K,K-1,13,Held?Umber:Ghost,Seen);UI.Round(A,B,K,K-4,13,Held?Gold:Fresh,Seen);UI.Txt(Caps[I].Name,A+K*.5,B+K*.5-1.5,23,Held?0x4a3200:Ink,1,0,Seen,true);
    }
    // The mouse shows both by turns: the wheel rolls, then the right button is held and it slides.
    const bool Rolls=int(Beat*.45)%2==0;const double Slide=Rolls||P.Subtle?0:FMath::Sin(P.T*3.2)*13,Mx=X+212+Slide,My=Y+3;
    UI.Round(Mx,My+5,66,98,33,Ghost,Seen);UI.Round(Mx,My,66,98,33,Fresh,Seen);
    if(!Rolls)UI.Round(Mx+35,My+4,27,38,13,Gold,Seen);
    UI.Rect(Mx+32.4,My+6,1.2,34,Rule);
    UI.Round(Mx+27,My+15+(Rolls&&!P.Subtle?FMath::Sin(P.T*7)*5:0),12,20,6,Rolls?Gold:Muted,Seen);
}
// ---- a walk round the page
void Enter(AIslandCaptain& P,int Tour)
{
    View.Tour=Tour;View.Stop=0;View.StopAt=P.T;View.Lost=0;View.WasLet=P.Let;View.Unfolded=false;if(Tours()[Tour].Page==EPage::Build){P.Plan=Tide::Home;P.Command(TEXT("Shelf"),ShelfOf(Tide::Home),0);} // something that is open from the first day
}
void Leave(AIslandCaptain& P)
{
    if(View.Tour<0)return;auto& Book=P.Game.S.Guide;const auto& Tour=Tours()[View.Tour];
    Book.Toured|=int64(1)<<View.Tour;
    if(Tour.Page==EPage::Build)P.Let=View.WasLet;
    View.Tour=-1;View.Next=-1;View.Rested=P.T;View.Again=false;
}
void Onward(AIslandCaptain& P)
{
    if(View.Tour<0)return;const auto& Tour=Tours()[View.Tour];View.StopAt=P.T;View.Lost=0;
    if(++View.Stop>=Tour.Spots.Num()){Leave(P);P.Sfx(SfxTick);}
}
void Walk(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& Tour=Tours()[View.Tour];if(!Tour.Spots.IsValidIndex(View.Stop)){Leave(P);return;}
    const auto& Spot=Tour.Spots[View.Stop];const auto* Term=TermOf(Spot.Term);const FVector4* At=UI.Named.Find(Spot.At?Spot.At:Spot.Term);
    if(!At||!Term&&Spot.Rows.IsEmpty())
    {
        // Not on the page today: a list may be empty. On to the next one
        View.Lost+=UI.Dt;if(View.Lost>.45){++View.Missing;UE_LOG(LogTideIsland,Display,TEXT("TOUR %s has no %s today"),Tour.Name,Spot.Term);Onward(P);}return;
    }
    const double Age=P.T-View.StopAt,In=P.Subtle?1.:FMath::Clamp(Age*4.5,0.,1.),Ease=1.-FMath::Pow(1.-In,3.);
    const double X=FMath::Max(6.,At->X-Spot.Left),Y=FMath::Max(6.,At->Y-Spot.Top),R=FMath::Min(UI.W-6,At->X+At->Z+Spot.Right),B=FMath::Min(UI.H-6,At->Y+At->W+Spot.Bottom),W=R-X,H=B-Y;
    UI.Tip.Empty();UI.Opacity=1;const double Dim=.46;UI.Rect(0,0,UI.W,Y,0x0b1a22,Dim);UI.Rect(0,B,UI.W,UI.H-B,0x0b1a22,Dim);UI.Rect(0,Y,X,H,0x0b1a22,Dim);UI.Rect(R,Y,UI.W-R,H,0x0b1a22,Dim);
    Outline(UI,X-2,Y-2,W+4,H+4,16,3.2,Gold,Ease);
    constexpr double Wide=344;const bool List=Spot.Rows.Num()>0;const FString Value=List?FString():TermValue(P.Game,Spot.Term);const auto Rows=List?TArray<FString>():UI.Wrapped(Term->Text,17,Wide-44,5);const double Tall=62+(List?Spot.Rows.Num()*34:Rows.Num()*26)+42;
    // Below when there is room, else above, else beside
    double Bx=FMath::Clamp(X+W*.5-Wide*.5,14.,UI.W-Wide-14.),By=B+18;bool Side=false;
    if(By+Tall>UI.H-12){By=Y-18-Tall;if(By<12){Side=true;By=FMath::Clamp(Y+H*.5-Tall*.5,12.,UI.H-Tall-12.);Bx=R+18+Wide<UI.W-12?R+18:X-18-Wide;if(Bx<12){Bx=UI.W-Wide-24;By=UI.H-Tall-24;}}}
    const double Slip=(1.-Ease)*(Side?0.:By>Y?14.:-14.);By+=Slip;UI.Hits.Add({0,0,UI.W,UI.H,TEXT("TourNext"),0,0});
    UI.Opacity=Ease;UI.Shade(Bx,By,Wide,Tall,22,.34);UI.Round(Bx,By,Wide,Tall,22,Fresh);
    if(!Side){const double Tip=FMath::Clamp(X+W*.5,Bx+26,Bx+Wide-26);const bool Up=By<Y;for(int I=0;I<11;++I)UI.Rect(Tip-(11-I),Up?By+Tall+I-1:By-I,2*(11-I),1.4,Fresh);}
    UI.Txt(Spot.Term,Bx+22,By+34,22,0x14323c,0,0,1,true);if(!Value.IsEmpty())UI.Txt(Value,Bx+Wide-22,By+34,22,Pine,2,150,1,true);
    for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],Bx+22,By+70+I*26,17,0x3c525c);
    for(int I=0;I<Spot.Rows.Num();++I){UI.Txt(Spot.Rows[I].Key,Bx+22,By+73+I*34,17.5,0x14323d,0,0,1,true);UI.Txt(Spot.Rows[I].Value,Bx+92,By+73.5+I*34,16,0x3c525c,0,Wide-112);}
    const double Foot=By+Tall-26;for(int I=0;I<Tour.Spots.Num();++I)UI.Dot(Bx+26+I*14,Foot,I==View.Stop?4.4:3.2,I==View.Stop?Gold:I<View.Stop?Sea:Rule);
    const FString Go=View.Stop+1<Tour.Spots.Num()?TEXT("继续"):TEXT("知道了");const double Bw=UI.Len(Go,16,0,true)+34;UI.Round(Bx+Wide-Bw-16,Foot-17,Bw,34,13,Sea);UI.Txt(Go,Bx+Wide-Bw*.5-16,Foot+.5,16,White,1,0,1,true);
    const FString Off=Tour.Page==EPage::Play?TEXT("跳过引导"):TEXT("跳过");const double Ow=UI.Len(Off,15)+20,O=UI.Hover(Bx+Wide-Bw-26-Ow,Foot-17,Ow,34,TEXT("TourSkip"),0);UI.Txt(Off,Bx+Wide-Bw-26-Ow*.5,Foot+.5,15,O>.3?Ink:Muted,1);
    UI.Opacity=1;
}
}
namespace Harbor
{
bool Guiding(const AIslandCaptain& P){return Active(P);}
bool Watched(const AIslandCaptain& P){return Watching(P);}
bool Touring(const AIslandCaptain& P){return View.Tour>=0&&P.IsPlaying;}
int TourStop(){return View.Tour<0?-1:View.Tour*16+View.Stop;}
bool GuideBelow(const AIslandCaptain& P){return Active(P)&&P.Page==EPage::Play&&(!P.Game.S.Guide.Looked||View.Tour>=0);}
double GuidePace(const AIslandCaptain& P)
{
    if(View.Tour>=0)return 0;
    // Nothing is lost while somebody new is still looking round
    return Active(P)&&P.Game.S.Day==1&&!Toured(P,0)&&P.Game.S.Minute>=Tide::DayStart+20?0:1;
}
void TourButton(AHarborHUD& UI,double X,double CY)
{
    auto& P=*UI.Captain;if(!P.IsPlaying||View.Tour>=0||TourAt(P.Page,P.Tab)<0)return;
    const double A=UI.Hover(X-15,CY-15,30,30,TEXT("TourAgain"),0,0,TEXT("名词解释"));UI.Dot(X,CY,13,A>.3?Leaf:Soft);UI.Txt(TEXT("?"),X,CY+.5,17,A>.3?Pine:Muted,1,0,1,true);
}
// The lens goes up from wherever it was until the whole street lies below.
void Arrive(AIslandCaptain& P)
{
    auto& S=P.Game.S;const bool Forced=View.Forced;
    View=FGuideView();View.Forced=Forced;View.Epoch=P.Epoch;View.Day=S.Day;View.Since=P.T;
    S.Player=FVector2D(.8,1.7);View.Rise=View.Risen=P.Testing||P.Demo||P.Reviewing?.1:4.2;View.Last=S.Player;View.Zoomed=S.Zoom;
}
double ArrivalFade(){return View.Rise>0?FMath::Clamp(1.-(View.Rise-.2)/.9,0.,1.):1.;}
double ArrivalRate(){return View.Rise>0&&View.Risen>1?FMath::Lerp(.5,3.2,FMath::Square(1.-View.Rise/View.Risen)):0.;}
bool ArrivalView(const AIslandCaptain&,FVector2D&,double&,double&,double&){return false;}
bool GuideCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    using namespace Tide;
    auto& G=P.Game;auto& Book=G.S.Guide;
    if(Id==TEXT("TourNext")){if(P.T-View.StopAt>.25)Onward(P);return true;}
    if(Id==TEXT("TourAgain")){if(const int Tour=TourAt(P.Page,P.Tab);Tour>=0){Enter(P,Tour);View.Again=true;}return true;}
    if(Id==TEXT("TourSkip"))
    {
        // On the first day this means all of it
        const bool All=View.Tour==0;Leave(P);if(All){Book.Toured=(int64(1)<<Tours().Num())-1;}return true;
    }
    if(Id==TEXT("CardOff")){if(View.Next>=0){Book.Toured|=int64(1)<<View.Next;View.Next=-1;View.Rested=P.T;}return true;}
    if(Id==TEXT("GuideGo"))
    {
        if(View.Next>=0){const auto& Tour=Tours()[View.Next];P.Show(Tour.Page,0,FMath::Max(0,Tour.Tab));return true;}
        const auto* M=Current();if(!M)return true;
        View.Unfolded=!View.Unfolded;return true;
    }
    if(Id==TEXT("Matter")){const bool Same=View.Pick==A&&View.Unfolded;View.Pick=Same?int(MatterNone):A;View.Unfolded=!Same;View.CardAt=P.T;return true;}
    if(Id==TEXT("Way"))
    {
        const auto* M=Current();if(!M||!M->Ways.IsValidIndex(A))return true;const FWay Way=M->Ways[A];View.Unfolded=false;View.Pick=MatterNone;P.Show(Way.Page,0,Way.Tab);return true;
    }
#if TIDE_TOOLS
    if(Id==TEXT("GuideOn"))    // for pictures: -1 = as it is in the save, 0 = from the start, 1 = also get off the boat, 10+n = straight to tour n
    {
        View=FGuideView();View.Epoch=P.Epoch;View.Day=G.S.Day;View.Forced=true;P.ShowGuide=true;View.Last=G.S.Player;View.Since=P.T;if(A<0)return true;
        Book=FTIGuide();G.Guided=true;if(A<10&&G.S.Day==1)ModuleById(TEXT("Guide"))->Begin(G);else {Book.Started=1;Book.Led=true;}G.Guided=false;
        if(A>=10){Book.Looked=true;for(int I=0;I<A-10&&I<Tours().Num();++I){View.Tour=I;Leave(P);}}
        if(A==1)Arrive(P);return true;
    }
#endif
    return false;
}
void GuideTick(AIslandCaptain& P,float Dt)
{
    using namespace Tide;
    auto& G=P.Game;auto& S=G.S;auto& Book=S.Guide;
    if(View.Epoch!=P.Epoch){const bool Keep=View.Forced;View=FGuideView();View.Forced=Keep;View.Epoch=P.Epoch;View.Day=S.Day;View.Last=S.Player;View.Since=P.T;}
    if(!P.IsPlaying){View.Tour=-1;return;}
    if(View.Rise>0){View.Rise-=Dt;View.Last=S.Player;View.Zoomed=S.Zoom;View.Since=P.T;}
    if(P.Page==EPage::Play)
    {
        if(View.Day!=S.Day&&!(P.Testing||P.Demo)){View.Day=S.Day;View.Card=3.;}
        View.Card=FMath::Max(0.,View.Card-Dt);
        if(View.Rise<=0){View.Steps+=FMath::Min(1.,FVector2D::Distance(View.Last,S.Player))+FMath::Abs(S.Zoom-View.Zoomed)/2400.;View.Last=S.Player;View.Zoomed=S.Zoom;}
        if(!Book.Looked&&(S.Day>1||View.Rise<=0&&(View.Steps>3.4||P.T-View.Since>14)))Book.Looked=true;
    }
    if(View.Tour>=0)
    {
        const auto& Tour=Tours()[View.Tour];
        if(Tour.Page!=P.Page||Tour.Tab>=0&&Tour.Tab!=P.Tab)Leave(P);
        else if(Tour.Spots.IsValidIndex(View.Stop)){if(Tour.Page==EPage::Build)P.Let=View.Stop>0;}
        return;
    }
    if(!Watching(P)||View.Rise>0){View.Next=-1;View.All.Reset();return;}
    // The first time a page is opened it explains itself. The main screen comes first of all
    if(const int Here=TourAt(P.Page,P.Tab);Here>=0&&!Toured(P,Here)&&TourReady(G,Here)&&(Here?P.T-View.Rested>.1:Book.Looked)&&P.Speed>=0){if(P.Page!=EPage::Play||!P.Moving){Enter(P,Here);return;}}
    // Pages nobody has opened yet are mentioned one at a time, over the first week
    const int Now=S.Day*1440+S.Minute;View.Next=-1;
    for(int I=1;I<Tours().Num();++I)
    {
        const auto& Tour=Tours()[I];if(!Tour.Day||Now<Tour.Day*1440+Tour.Minute||!Toured(P,0))continue;
        if(View.Next<0&&!Toured(P,I)&&TourReady(G,I))View.Next=I;
    }
    if(P.Page!=EPage::Play)return;
    if(P.T-View.Thought>.7){View.Thought=P.T;View.All=Matters(G);if(View.Pick!=MatterNone&&!View.All.ContainsByPredicate([](const auto& M){return M.Key==View.Pick;})){View.Pick=MatterNone;View.Unfolded=false;}}
    const int Shown=View.Next>=0?1000+View.Next:Current()?Current()->Key:-1;if(Shown!=View.Shown){View.Shown=Shown;View.CardAt=P.T;if(View.Next>=0){View.Unfolded=false;P.Sfx(SfxBuzz);}}
    View.Silent=0.;
}
bool GuideCard(AHarborHUD& UI,double Right,double& Down)
{
    auto& P=*UI.Captain;if(!Watching(P)||P.Game.S.Guide.Led&&!Toured(P,0))return false;
    const bool New=View.Next>=0;const auto* M=New?nullptr:Current();if(!New&&!M)return false;
    const double In=P.Subtle?1.:FMath::Clamp((P.T-View.CardAt)*2.8,0.,1.),Slide=1.-FMath::Pow(1.-In,3.),Wide=300,Tall=66,X=Right-Wide+(1.-Slide)*(Wide+40),Y=Down;
    const bool Open=M&&View.Unfolded&&M->Ways.Num();const auto Why=Open?UI.Wrapped(M->Why,15,Wide-40,3):TArray<FString>();
    double& Fold=UI.Motion.FindOrAdd(0x9e11,Open?1.:0.);Fold=P.Subtle?double(Open):FMath::FInterpTo(Fold,Open?1.:0.,UI.Dt,14.);
    const double More=Open?(Why.Num()*21+14+M->Ways.Num()*50+8)*Fold:0;
    UI.Hits.Add({X,Y,Wide,Tall+More,NAME_None,0,0});UI.Shade(X,Y,Wide,Tall+More,22,.26);UI.Round(X,Y,Wide,Tall+More,22,Fresh,.98);
    const double Over=UI.Hover(X,Y,Wide,Tall,TEXT("GuideGo"),0,0),Mid=Y+Tall*.5;if(Over>0)UI.Round(X+4,Y+4,Wide-8,Tall-8,18,Soft,Over*.8);
    const auto* Tour=New?&Tours()[View.Next]:nullptr;UI.Dot(X+38,Mid,24,New?Butter:M->Bad?Blush:Soft);UI.Icon(New?Tour->Icon:M->Icon,X+38,Mid,34,1,New&&!P.Subtle?FMath::Sin(P.T*4.2)*5.*FMath::Clamp(3.-(P.T-View.CardAt),0.,1.):0.);
    if(New)
    {
        // Something that has not been explained yet. It can wait, or be waved off
        const double Long=UI.Txt(Tour->Name,X+72,Mid+.5,20,Ink,0,0,1,true);UI.Txt(TEXT("介绍"),X+82+Long,Mid+1,16,Muted);
        const double O=UI.Hover(X+Wide-46,Mid-16,32,32,TEXT("CardOff"),0,0,TEXT("不再提示"));Cross(UI,X+Wide-30,Mid,5.,2.3,O>.3?Coral:Ghost);
        Down+=Tall+12;return false;
    }
    UI.Txt(M->Text,X+72,Mid+.5,19,Ink,0,132,1,true);if(!M->Count.IsEmpty())UI.Txt(M->Count,X+Wide-38,Mid+.5,16,M->Bad?Brick:Muted,2,96,1,true);
    {const double C=X+Wide-22,D=Open?-3.2:3.2;UI.Stroke(C-5.5,Mid-D,C,Mid+D,2.4,Over>.3?Sea:Ghost);UI.Stroke(C,Mid+D,C+5.5,Mid-D,2.4,Over>.3?Sea:Ghost);}
    if(Open&&Fold>.6)
    {
        const double Keep=UI.Opacity;UI.Opacity*=FMath::Clamp((Fold-.6)*2.5,0.,1.);double U=Y+Tall;for(const auto& Row:Why){UI.Txt(Row,X+20,U+9,15,Muted);U+=21;}U+=10;
        for(int I=0;I<M->Ways.Num();++I,U+=50)
        {
            const auto& Way=M->Ways[I];const double A=UI.Hover(X+8,U,Wide-16,46,TEXT("Way"),I);UI.Round(X+8,U,Wide-16,46,15,Soft,.55+.45*A);
            UI.Icon(Way.Icon,X+34,U+23,28+A*2);
            const double Note=Way.Note.IsEmpty()?0.:FMath::Min(124.,UI.Len(Way.Note,14.5));UI.Txt(Way.Name,X+62,U+23.5,16.5,Ink,0,Wide-94-Note,1,true);if(Note>0)UI.Txt(Way.Note,X+Wide-32,U+23.5,14.5,Muted,2,124);
            Arrow(UI,X+Wide-20,U+23,4.4,2.2,A>.3?Sea:Ghost,1);
        }
        UI.Opacity=Keep;
    }
    Down+=Tall+More+12;return Open;
}
void MatterRows(AHarborHUD& UI,double Right,double& Down,int Most)
{
    auto& P=*UI.Captain;if(!Watching(P)||P.Game.S.Guide.Led&&!Toured(P,0))return;const auto* First=View.Next>=0?nullptr:Current();int Shown=0;
    for(const auto& M:View.All)
    {
        if(Shown>=Most)break;if(&M==First)continue;
        const FString Text=M.Text+TEXT("  ")+M.Count;const double Wide=FMath::Clamp(UI.Len(Text,16,0,true)+82,150.,300.),X=Right-Wide,A=UI.Hover(X,Down,Wide,42,TEXT("Matter"),M.Key),U=Down-A*1.5;
        UI.Shade(X,U,Wide,42,21,.2);UI.Round(X,U,Wide,42,21,Fresh,.97);UI.Dot(X+22,U+21,16,M.Bad?Blush:Leaf);UI.Icon(M.Icon,X+22,U+21,24);UI.Txt(Text,X+46,U+21.5,16,Ink,0,Wide-74,1,true);Arrow(UI,X+Wide-17,U+21,4.6,2.4,A>.3?Sea:Ghost,1);
        Down+=50;++Shown;
    }
}
void GuideOverlay(AHarborHUD& UI)
{
    auto& P=*UI.Captain;UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    if(View.Epoch!=P.Epoch||!P.IsPlaying)return;
    if(View.Card>0&&P.Page==EPage::Play&&P.Hint<=0&&View.Tour<0)MorningCard(UI);
    if(View.Tour>=0&&P.T-UI.PageSince>.35){Walk(UI);return;}
    if(Active(P)&&!P.Game.S.Guide.Looked&&P.Page==EPage::Play&&View.Rise<=0)Keys(UI);
}
#if TIDE_TOOLS
FString GuideBot(AIslandCaptain& P,AHarborHUD& UI)
{
    using namespace Tide;
    auto Press=[&](const FTideHit* Hit)
    {
        if(!Hit)return FString();
        const FTideHit Goal=*Hit;const double X=Goal.X+Goal.W*.5,Y=Goal.Y+Goal.H*.5;
        P.Cursor=FVector2D(X,Y)*UI.Sc;P.MouseOK=true;UI.Mx=X;UI.My=Y;UI.Click();return Goal.Id.ToString();
    };
    if(FilmOn(P)||View.Rise>0)return FString();
    if(View.ActDay!=P.Game.S.Day){View.ActDay=P.Game.S.Day;View.Acts=0;}
    if(View.Tour>=0){if(P.T-View.StopAt<.6)return FString();P.Command(TEXT("TourNext"),0,0);return TEXT("reads on");}
    if(!P.Game.S.Guide.Looked&&P.Page==EPage::Play){P.Game.S.Player.X+=.6;return TEXT("looks around");}
    switch(P.Page)
    {
    case EPage::Play:
        if(View.Next>=0)return Press(FindHit(UI,TEXT("GuideGo"),0));
        if(P.Game.Objective()>=100)return Press(FindHit(UI,TEXT("Chapter"),0));
        if(const auto* M=Current();M&&M->Ways.Num()&&View.Acts<3)
        {
            if(!View.Unfolded)return Press(FindHit(UI,TEXT("GuideGo"),0));
            ++View.Acts;return Press(FindHit(UI,TEXT("Way"),0));
        }
        return FString();
    case EPage::Envoy:return P.T-UI.PageSince>2?Press(FindHit(UI,TEXT("AnswerEnvoy"),1)?FindHit(UI,TEXT("AnswerEnvoy"),1):FindHit(UI,TEXT("Council"),0)?FindHit(UI,TEXT("Council"),0):FindHit(UI,TEXT("Back"),-1)):FString();
    case EPage::Build:return Press(FindHit(UI,TEXT("Page"),int(EPage::Play)));
    case EPage::Event:return Press(FindHit(UI,TEXT("Decide"),-1)?FindHit(UI,TEXT("Decide"),-1):FindHit(UI,TEXT("Back"),-1));
    default:return P.T-UI.PageSince>1.4?Press(FindHit(UI,TEXT("Back"),-1)):FString();
    }
}
int LostStops(){return View.Missing;}
FString GuideSays(){if(View.Tour>=0&&Tours()[View.Tour].Spots.IsValidIndex(View.Stop))return FString(Tours()[View.Tour].Name)+TEXT("/")+Tours()[View.Tour].Spots[View.Stop].Term;if(View.Next>=0)return FString(TEXT("新 "))+Tours()[View.Next].Name;const auto* M=Current();return M?M->Text+TEXT(" ")+M->Count:FString();}
#endif
}
