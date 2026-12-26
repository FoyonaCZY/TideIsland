#include "HarborHUD.h"
#include "TideIsland.h"
#include "CoastalScene.h"
#include "HarborStart.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
using namespace Harbor;

void AHarborHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas)return;
    if(!Captain)Captain=Cast<AIslandCaptain>(GetOwningPawn());
    if(Captain&&Captain->Lensing.NoHud)return;
    if(!Captain||Captain->Game.S.Lands.Num()!=Tide::Islands)return;
    auto& P=*Captain;
    Sc=FMath::Max(.1,FMath::Min3(Canvas->SizeX/1440.*P.HudScale*.01,Canvas->SizeY/810.*P.HudScale*.01,FMath::Min(Canvas->SizeX/1250.,Canvas->SizeY/752.)));
    W=Canvas->SizeX/Sc;H=Canvas->SizeY/Sc;
    Mx=P.MouseOK?P.Cursor.X/Sc:-100;My=P.MouseOK?P.Cursor.Y/Sc:-100;
    Hits.Reset();Named.Reset();Tip.Empty();Written=0;Wrote.Reset();
    Dt=FMath::Clamp(P.T-LastT,0.,.1);LastT=P.T;
    const bool Kept=P.Designing()&&(DrawnPage==EPage::Plan||DrawnPage==EPage::Build); // picking a tool is not a new page
    if(DrawnPage!=P.Page){if(!Kept){Motion.Empty();Anim=0;}DrawnPage=P.Page;PageSince=P.T;}
    VisualTab=P.Tab;
    Anim=P.Subtle?1.:FMath::Min(1.,Anim+Dt*4.7);
    Fade=1.-FMath::Pow(1.-Anim,3.);
    Opacity=1;ShiftY=ShiftX=0;
    const bool Floating=P.Designing()||P.Page==EPage::Film||P.Page==EPage::Closing||P.Page==EPage::NewGame||P.Page==EPage::Stores||P.Page==EPage::Album||P.Page==EPage::Shift||P.Page==EPage::Errand||P.Page==EPage::Festival||P.Page==EPage::Play||P.Page==EPage::Fishing||P.Page==EPage::Museum||P.Page==EPage::Chat||P.Page==EPage::Regular||P.Page==EPage::Person||P.Page==EPage::StoryReward||P.Page==EPage::Project||P.Page==EPage::Title||P.Page==EPage::Postcard||P.Page==EPage::Map||P.Page==EPage::Pause||P.Page==EPage::Ending||P.Page==EPage::Phone||P.Page==EPage::GroupChat;
    if(!Floating)Rect(0,0,W,H,0x0f2029,.50*Fade);
    if(P.Page==EPage::Phone||P.Page==EPage::GroupChat||P.Page==EPage::Album)Rect(0,0,W,H,0x0f2029,.24*(P.Page==EPage::Phone?Fade:1.));
    if(P.Page!=EPage::Play&&P.Page!=EPage::Title)
    {
        ShiftY=(1.-Fade)*25.-FMath::Sin(PI*Anim)*3.;
        Opacity=Fade;
    }
    if(P.Page==EPage::Play||P.Page==EPage::Plan)for(auto* Module:Tide::Modules())Module->Signs(*this);
    bool Drawn=false;
    for(auto* Module:Tide::Modules())if(Module->Screen(*this,P.Page)){Drawn=true;break;}
    if(!Drawn)switch(P.Page)
    {
        case EPage::Title:TitleScreen();break;
        case EPage::NewGame:NewGameScreen();break;
        case EPage::Play:GameScreen();break;
        case EPage::Phone:PhoneScreen();break;
        default:SystemScreen();break;
    }
    ShiftX=ShiftY=0;Opacity=1;
    for(auto* Module:Tide::Modules())Module->Overlay(*this);
    Feedback();
}
// The word stands in the sea: the tide goes up and down inside the letters.
static void TideWord(AHarborHUD& UI,double X,double Y,double Width)
{
    if(!UI.Cover)return;
    constexpr double Tw=1500,Th=690,Step=10;
    const double K=Width/Tw,T=UI.Captain->Subtle?0.:UI.Captain->T;
    UI.Blit(UI.Cover,X,Y,Width,Th*K,0,0,Tw,Th);
    const double Level=322+88*FMath::Sin(T*.34-1.);
    for(double U=0;U<Tw;U+=Step)
    {
        const double Top=FMath::Clamp(Level+9*FMath::Sin(U*.0118+T*1.55)+5*FMath::Sin(U*.027-T*2.2),40.,560.);
        UI.Blit(UI.Cover,X+U*K,Y+Top*K,Step*K+.3,(566-Top)*K,U,Th+Top,Step,566-Top);
        UI.Blit(UI.Cover,X+U*K,Y+(Top-5)*K,Step*K+.3,9*K,U,Th*2+Top-5,Step,9,White,.95);
    }
}
void AHarborHUD::TitleScreen()
{
    auto& P=*Captain;
    Mask(4,0,0,W*.70,H,0x062e3b,.62);
    Mask(5,0,H*.76,W,H*.24,0x102530,.40);
    const double Left=FMath::Clamp(W*.055,44.,110.),Wide=FMath::Min(560.,W*.42),Come=P.Subtle?1.:1.-FMath::Pow(1.-FMath::Clamp((P.T-PageSince)*1.6,0.,1.),3.);
    TideWord(*this,Left-18-(1.-Come)*60,H*.5-372,Wide+36);
    int Which=-1;
    for(int I:{3,4,0,1,2})if(P.SaveLabels.IsValidIndex(I)&&!P.SaveLabels[I].IsEmpty()){Which=I;break;}
    // One big way in, everything else smaller
    double Y=H*.5-58;int Order=0;
    auto Choice=[&](double X,double Yy,double Cw,double Ch,const FString& Name,const FString& Under,int Picture,FName Id,int A,bool Main)
    {
        const double Seen=P.Subtle?1.:1.-FMath::Pow(1.-FMath::Clamp((P.T-PageSince-.12-Order++*.06)*3.6,0.,1.),3.);
        const double Over=Hover(X,Yy,Cw,Ch,Id,A),Up=Yy-Over*3+(1.-Seen)*26;
        Shade(X+4,Up+4,Cw-8,Ch-4,22,(.26+.10*Over)*Seen);
        Round(X,Up,Cw,Ch,FMath::Min(24.,Ch*.36),Main?Gold:Fresh,Seen);
        if(Over>0)Round(X,Up,Cw,Ch,FMath::Min(24.,Ch*.36),White,Over*(Main?.28:0.));
        const double Pic=Main?56:38;
        Icon(Picture,X+(Main?52:36),Up+Ch*.5,Pic+Over*4,Seen,Over*-5.);
        const double Tx=X+(Main?94:62);
        Txt(Name,Tx,Up+(Under.IsEmpty()?Ch*.5:Ch*.5-13),Main?27:19.5,Main?0x3d2a00:Ink,0,Cw-(Tx-X)-18,Seen,true);
        if(!Under.IsEmpty())Txt(Under,Tx,Up+Ch*.5+17,15.5,Main?0x7a5600:Muted,0,Cw-(Tx-X)-34,Seen,false);
        if(Main){Stroke(X+Cw-34+Over*4,Up+Ch*.5-8,X+Cw-26+Over*4,Up+Ch*.5,3.2,0x7a5600,Seen);Stroke(X+Cw-26+Over*4,Up+Ch*.5,X+Cw-34+Over*4,Up+Ch*.5+8,3.2,0x7a5600,Seen);}
    };
    if(Which>=0)
    {
        Choice(Left,Y,404,88,TEXT("继续"),FString(),Boat,TEXT("Load"),Which,true);Y+=102;
        Choice(Left,Y,197,60,TEXT("新游戏"),FString(),Shoot,TEXT("Page"),int(EPage::NewGame),false);
        Choice(Left+207,Y,197,60,TEXT("存档"),FString(),Book,TEXT("Page"),int(EPage::Saves),false);Y+=72;
    }
    else {Choice(Left,Y,404,88,TEXT("开始游戏"),FString(),Boat,TEXT("Page"),int(EPage::NewGame),true);Y+=102;}
    Choice(Left,Y,197,60,TEXT("设置"),FString(),Gear,TEXT("Page"),int(EPage::Settings),false);
    Choice(Left+207,Y,197,60,TEXT("帮助"),FString(),Question,TEXT("Page"),int(EPage::Help),false);Y+=78;
    {
        const double A=Hover(Left,Y,92,36,TEXT("Confirm"),5);
        Round(Left,Y,92,36,16,Deep,.42+.30*A);Txt(TEXT("退出"),Left+46,Y+18.5,16,White,1,0,1,true);
    }
    {static const FString Version=[]{FString V;GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),TEXT("ProjectVersion"),V,GGameIni);return V;}();Txt(Version,W-24,H-22,13.5,White,2,0,.7,true);}
}
void AHarborHUD::NewGameScreen(){Harbor::StartScreen(*this);}
