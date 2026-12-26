#include "HarborStart.h"
#include "HarborHUD.h"
#include "HarborKit.h"
#include "IslandCaptain.h"
#include "IslandSim.h"
#include "IslandFlag.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBox.h"

using namespace Harbor;

namespace
{
constexpr double StartWide=584,StartPad=26;
const TCHAR* const StartNames[]={TEXT("潮汐国"),TEXT("椰子国"),TEXT("海龟国"),TEXT("珊瑚国"),TEXT("蓝湾国"),TEXT("木瓜国"),TEXT("三岛国"),TEXT("浪花国"),TEXT("飞鱼国"),TEXT("贝壳国"),TEXT("南风国"),TEXT("寄居蟹国"),TEXT("晴湾国"),TEXT("棕榈国")};
// The name is typed into a real text field, so that every input method works. It is only visible while somebody types.
struct FNameField {TSharedPtr<SBox> Box;TSharedPtr<SEditableText> Edit;double X=0,Y=0,W=0,H=0;uint64 Drawn=0;TWeakObjectPtr<AIslandCaptain> Of;} NameField;
bool Typing(){return NameField.Edit.IsValid()&&NameField.Edit->HasKeyboardFocus();}
FString Tidy(const FString& Raw){FString Out;for(TCHAR C:Raw)if(C>32&&C!=0x3000&&Out.Len()<Tide::NameLong)Out.AppendChar(C);return Out;}
void CloseField()
{
    if(!NameField.Box.IsValid())return;
    if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(NameField.Box.ToSharedRef());
    if(Typing()&&FSlateApplication::IsInitialized())FSlateApplication::Get().SetAllUserFocusToGameViewport();
    NameField.Box.Reset();NameField.Edit.Reset();
}
void OpenField(AIslandCaptain& P,const AHarborHUD& UI)
{
    if(NameField.Box.IsValid()||!FSlateApplication::IsInitialized()||!GEngine||!GEngine->GameViewport||P.Reviewing||P.Testing)return;
    NameField.Of=&P;auto Scale=[]{return NameField.Box.IsValid()?FMath::Max(.1f,NameField.Box->GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale()):1.f;};
    const TWeakObjectPtr<const AHarborHUD> Hud=&UI;
    SAssignNew(NameField.Edit,SEditableText).Text(FText::FromString(P.Country.Name)).SelectAllTextWhenFocused(true).ClearKeyboardFocusOnCommit(true)
        .ColorAndOpacity_Lambda([]{return FSlateColor(Typing()?FLinearColor::FromSRGBColor(FColor(0x1c,0x28,0x30)):FLinearColor(0,0,0,0));})
        .Font_Lambda([Hud,Scale]{return FSlateFontInfo(Hud.IsValid()?Hud->Typeface:nullptr,float(25*.75*(Hud.IsValid()?Hud->Sc:1.)/Scale()),TEXT("Bold"));})
        .OnTextChanged_Lambda([](const FText& Text){if(auto* C=NameField.Of.Get())C->Country.Name=Tidy(Text.ToString());})
        .OnTextCommitted_Lambda([](const FText&,ETextCommit::Type){if(FSlateApplication::IsInitialized())FSlateApplication::Get().SetAllUserFocusToGameViewport();});
    SAssignNew(NameField.Box,SBox).HAlign(HAlign_Left).VAlign(VAlign_Top).Visibility(EVisibility::SelfHitTestInvisible)
        .Padding(TAttribute<FMargin>::CreateLambda([Hud,Scale]{const double K=(Hud.IsValid()?Hud->Sc:1.)/Scale();return FMargin(float(NameField.X*K),float(NameField.Y*K),0,0);}))
        [SNew(SBox).VAlign(VAlign_Center).WidthOverride(TAttribute<FOptionalSize>::CreateLambda([Hud,Scale]{return FOptionalSize(float(NameField.W*(Hud.IsValid()?Hud->Sc:1.)/Scale()));})).HeightOverride(TAttribute<FOptionalSize>::CreateLambda([Hud,Scale]{return FOptionalSize(float(NameField.H*(Hud.IsValid()?Hud->Sc:1.)/Scale()));}))[NameField.Edit.ToSharedRef()]];
    GEngine->GameViewport->AddViewportWidgetContent(NameField.Box.ToSharedRef(),20);
}
struct FDressing {bool On=false;FVector2D Was=FVector2D::ZeroVector;double Turn=0,Spin=0;int Look=-1;double Since=0;} Dress;
double OutToSea(const Tide::FSim& G)
{
    const FVector2D At=Tide::Pt(G.Here().Dock);return FMath::RadiansToDegrees(FMath::Atan2(At.Y,At.X));
}
// On the paving in front of the pier, clear of the seats and the lamp.
FVector2D StartSpot(const Tide::FSim& G)
{
    const double A=FMath::DegreesToRadians(OutToSea(G));return Tide::Pt(G.Here().Dock)-FVector2D(FMath::Cos(A),FMath::Sin(A))*1.15;
}
void Label(AHarborHUD& UI,double X,double Y,const TCHAR* Name){UI.Txt(Name,X,Y,19,Ink,0,0,1,true);}
}
namespace Harbor
{
void StartTick(AIslandCaptain& P)
{
    const bool Here=!P.IsPlaying&&P.Page==EPage::NewGame;auto& S=P.Game.S;
    if(!Here){CloseField();if(Dress.On){Dress.On=false;if(!P.IsPlaying)S.Player=Dress.Was;}return;}
    if(P.Country.Name.IsEmpty()&&P.Country.Colours.Num()!=3){P.Country=Tide::DefaultFlag();P.Country.Name=StartNames[0];}
    if(!Dress.On){Dress=FDressing();Dress.On=true;Dress.Was=S.Player;Dress.Look=P.Coat*16+P.Hair*4+P.Hat;}
    S.Player=StartSpot(P.Game);
    // Every change of clothes is shown off with a turn.
    const int Now=P.Coat*16+P.Hair*4+P.Hat;if(Now!=Dress.Look){Dress.Look=Now;Dress.Since=P.T;Dress.Spin=360;}
    const double T=FMath::Clamp((P.T-Dress.Since)*1.7,0.,1.),Left=P.Subtle?0.:Dress.Spin*FMath::Pow(1.-T,2.4);
    P.Heading=OutToSea(P.Game)+180.-10.+Left;S.Color=P.Coat;S.Hair=P.Hair;S.Hat=P.Hat;
}
bool StartView(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov)
{
    if(P.IsPlaying||P.Page!=EPage::NewGame)return false;
    Yaw=OutToSea(P.Game);Pitch=-9.;Zoom=500.;Lift=70.;Fov=30.;
    const double A=FMath::DegreesToRadians(Yaw);Look=StartSpot(P.Game)+FVector2D(-FMath::Sin(A),FMath::Cos(A))*(Zoom*1.0411/Tide::Unit*.20);
    return true;
}
void ShuffleName(AIslandCaptain& P)
{
    const int Now=[&]{for(int I=0;I<UE_ARRAY_COUNT(StartNames);++I)if(P.Country.Name==StartNames[I])return I;return -1;}();
    P.Country.Name=StartNames[(Now+1)%UE_ARRAY_COUNT(StartNames)];if(NameField.Edit.IsValid())NameField.Edit->SetText(FText::FromString(P.Country.Name));
}
bool TypeName(const FString& Text)
{
    if(!NameField.Edit.IsValid())return false;auto& App=FSlateApplication::Get();if(!App.SetKeyboardFocus(NameField.Edit,EFocusCause::Mouse))return false;
    const FModifierKeysState None;NameField.Edit->SelectAllText();for(const TCHAR One:Text)App.ProcessKeyCharEvent(FCharacterEvent(One,None,0,false));
    App.ProcessKeyDownEvent(FKeyEvent(EKeys::Enter,None,0,false,0,13));App.ProcessKeyUpEvent(FKeyEvent(EKeys::Enter,None,0,false,0,13));return true;
}
void ShuffleFlag(AIslandCaptain& P)
{
    auto& N=P.Country;N.Pattern=(N.Pattern+FMath::RandRange(1,Tide::FlagPatterns-1))%Tide::FlagPatterns;N.Emblem=FMath::RandRange(0,Tide::FlagEmblems-1);
    // Three colours that can be told apart: the light one always takes part
    TArray<int32> All;for(int I=0;I<Tide::FlagColours;++I)if(I!=6)All.Add(I);const int A=All[FMath::RandHelper(All.Num())];All.Remove(A);const int B=All[FMath::RandHelper(All.Num())];N.Colours={A,6,B};if(FMath::RandBool())Swap(N.Colours[1],N.Colours[2]);
}
void StartScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;const double X=UI.W-StartWide-24,Y=20,H=UI.H-40,Px=X+StartPad,Pw=StartWide-StartPad*2;auto& N0=P.Country;
    if(N0.Colours.Num()!=3)return;
    // The flag flies beside the president
    {
        const double Px0=FMath::Max(40.,X*.5-430),Wide=FMath::Min(330.,X*.36),Tall=Wide/1.5;UI.Stroke(Px0,UI.H+20,Px0,64,11,0xdfe6ea);UI.Stroke(Px0-2.5,UI.H+20,Px0-2.5,64,3,White,.8);UI.Dot(Px0,58,11,Gold);
        DrawFlag(UI,Px0+6,82,Wide,Tall,N0,P.Subtle?.35:1.);
    }
    UI.Shade(X,Y,StartWide,H,30,.3);UI.Round(X,Y,StartWide,H,30,Paper);UI.Hit(X,Y,StartWide,H,NAME_None);
    // Its name
    double U=Y+24;const double Nw=Pw-72;const bool Write=Typing();
    {
        const bool Point=UI.Mx>=Px&&UI.Mx<Px+Nw&&UI.My>=U&&UI.My<U+60;UI.Round(Px-1.5,U-1.5,Nw+3,63,19.5,Write?Sea:Point?0xb7c3cb:Rule);UI.Round(Px,U,Nw,60,18,Fresh);NameField.X=Px+22;NameField.Y=U+4;NameField.W=Nw-44;NameField.H=52;
        if(!Write)UI.Txt(N0.Name.IsEmpty()?FString(TEXT("国名")):N0.Name,Px+22,U+30.5,25,N0.Name.IsEmpty()?Ghost:Ink,0,0,1,true);
        if(!Write){UI.Stroke(Px+Nw-34,U+38,Px+Nw-22,U+24,4,Point?Sea:Ghost);UI.Stroke(Px+Nw-37,U+42,Px+Nw-36,U+40,3,Point?Sea:Ghost);}
        OpenField(P,UI);
    }
    auto Dice=[&](double A,double B,double S,FName Id,const TCHAR* Help){const double O=UI.Hover(A,B,S,S,Id,0,0,Help),Q=B-O*2;UI.Round(A-1.5,Q-1.5,S+3,S+3,S*.32,Rule);UI.Round(A,Q,S,S,S*.3,Fresh);for(const FVector2D& D:{FVector2D(-1,-1),FVector2D(1,-1),FVector2D(0,0),FVector2D(-1,1),FVector2D(1,1)})UI.Dot(A+S*.5+D.X*S*.2,Q+S*.5+D.Y*S*.2,S*.07,O>.3?Sea:Muted);};
    Dice(Px+Pw-60,U,60,TEXT("NameDice"),TEXT("随机国名"));
    // Its flag: how it is divided, what stands on it, three colours
    U+=78;UI.Round(Px,U,Pw,268,22,Fresh);
    {
        const double Cell=(Pw-24)/FlagPatterns;for(int I=0;I<FlagPatterns;++I)
        {
            FTINation One=N0;One.Pattern=I;One.Emblem=0;const double A=Px+12+I*Cell,O=UI.Hover(A,U+10,Cell,52,TEXT("FlagPattern"),I);const bool On=N0.Pattern==I;if(On)UI.Round(A+3,U+11,Cell-6,50,12,Sea);else if(O>0)UI.Round(A+3,U+11,Cell-6,50,12,Soft,O);
            DrawFlag(UI,A+Cell*.5-24,U+20,48,32,One,0);
        }
        const double Sign_=(Pw-24-54)/FlagEmblems;for(int I=0;I<FlagEmblems;++I)
        {
            FTINation One=N0;One.Pattern=0;One.Colours={1,6,6};One.Emblem=I;const double A=Px+12+I*Sign_,O=UI.Hover(A,U+72,Sign_,46,TEXT("FlagEmblem"),I);const bool On=N0.Emblem==I;UI.Dot(A+Sign_*.5,U+95-O*2,19.5,On?Sea:0xe4eaee);UI.Dot(A+Sign_*.5,U+95-O*2,17,0x1f6fb5);
            if(I)DrawFlag(UI,A+Sign_*.5-15,U+83.5-O*2,30,22,One,0);else UI.Stroke(A+Sign_*.5-8,U+103-O*2,A+Sign_*.5+8,U+87-O*2,2.6,White,.9);
        }
        Dice(Px+Pw-54,U+74,42,TEXT("FlagDice"),TEXT("随机国旗"));
        UI.Rect(Px+16,U+130,Pw-32,1,Rule);
        for(int I=0;I<3;++I){const double A=Px+20+I*62,O=UI.Hover(A,U+142,54,46,TEXT("FlagSlot"),I);const bool On=P.Pick==I;UI.Round(A,U+142-O*2,54,46,14,On?Sea:0xd3dce2);UI.Round(A+3,U+145-O*2,48,40,11.5,Fresh);UI.Round(A+6,U+148-O*2,42,34,9,FlagShades[FMath::Clamp(N0.Colours[I],0,FlagColours-1)]);}
        const double Each=(Pw-24)/FlagColours;for(int I=0;I<FlagColours;++I)
        {
            const double C=Px+12+Each*(I+.5),O=UI.Hover(C-Each*.5,U+202,Each,50,TEXT("FlagColour"),I),Q=U+227-O*2;const bool On=N0.Colours[FMath::Clamp(P.Pick,0,2)]==I;UI.Dot(C,Q,18.5,On?Sea:Rule);UI.Dot(C,Q,16,Fresh);UI.Dot(C,Q,13.5+O,FlagShades[I]);
        }
    }
    // Its president
    U+=284;const double Hat_=(Pw-36)/4;
    auto Heads=[&](int Part,int Chosen,double Tall)
    {
        for(int I=0;I<4;++I)
        {
            const double A=Px+I*(Hat_+12),Over=UI.Hover(A,U,Hat_,Tall,TEXT("Outfit"),Part,I-Chosen);const bool On=I==Chosen;const int Look=P.Coat*16+(Part==2?I*4:P.Hair*4+I);
            UI.Round(A,U-Over*2,Hat_,Tall,18,On?Sea:Rule);UI.Round(A+3,U+3-Over*2,Hat_-6,Tall-6,15,On?0xd6f3ef:0xe9f3f6);
            if(UI.Wardrobe)
            {
                const double Size=Part==2?86:70,Of=Part==2?160:112;
                UI.Blit(UI.Wardrobe,A+(Hat_-Size)*.5,U+Tall-3-Size-Over*2+(Part==2?0:-1),Size,Size,Look%8*256+(256-Of)*.5,Look/8*256+8,Of,Of);
            }
        }
        U+=Tall+10;
    };
    Heads(2,P.Hair,94);Heads(1,P.Hat,72);
    static const uint32 Coats[]={0xe95738,0x1c7c91,0xeab543,0x729d56,0x8267a6,0xd76580};
    for(int I=0;I<6;++I)
    {
        const double C=Px+Pw*(I+.5)/6,Over=UI.Hover(C-23,U,46,42,TEXT("Coat"),I),Q=U+21-Over*2;const bool On=I==P.Coat;
        UI.Dot(C,Q,19,On?Sea:Rule);UI.Dot(C,Q,16.4,Fresh);UI.Dot(C,Q,13.5+Over,Coats[I]);if(On)CheckMark(UI,C,Q,5.5,2.8,White);
    }
    // How hard it is, and the way in
    U+=56;UI.Segments(Px,U,Pw,50,{TEXT("轻松"),TEXT("普通"),TEXT("困难")},P.Difficulty,TEXT("PickLevel"),0,{TEXT("国库 90,000  外汇 $19,000"),TEXT("国库 60,000  外汇 $13,000"),TEXT("国库 40,000  外汇 $9,000")});
    UI.Button(Px,Y+H-76,130,56,TEXT("返回"),TEXT("Back"),0,0,Neutral);UI.Button(Px+144,Y+H-76,Pw-144,56,TEXT("开始"),TEXT("Start"),0,0,Special,Harbor::Boat,!N0.Name.IsEmpty(),TEXT("请输入国名"));
    if(P.Signing>0)UI.Rect(-10,-10,UI.W+20,UI.H+20,0x0b1e28,FMath::Clamp(P.Signing*2.4,0.,1.));
}
}
