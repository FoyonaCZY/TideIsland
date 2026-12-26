#pragma once
#include "HarborHUD.h"
#include "HarborShops.h"

// Pieces shared by the pages that stand beside or over the running world: cards that come in one after the other, numbers
// that roll to their value, the panel at the right edge, faces and signs that belong to something on the island.
namespace Harbor
{
constexpr uint32 Pine=0x0b7d73,Brick=0xb3322f,Umber=0x8a5a00,Ice=0xe3f3f5; // text on Leaf, Blush and Butter, the ground behind a picture
inline double Ease(double T){return 1.-FMath::Pow(1.-FMath::Clamp(T,0.,1.),3.);}

// Whatever is drawn while this lives arrives a moment after the block before it. All of them are in within a quarter of a second.
struct FArrive
{
    FArrive(AHarborHUD& Hud,int Order,double Since,double DX=0,double DY=16);
    ~FArrive(){UI.ShiftX=X;UI.ShiftY=Y;UI.Opacity=O;}
    double Seen=1;
private:
    AHarborHUD& UI;double X,Y,O;
};
double Roll(AHarborHUD& UI,uint32 Key,double Value,double Speed=9.); // where the number stands on its way to Value
FString RollMoney(AHarborHUD& UI,uint32 Key,int Value);              // tens of yuan
FString RollCount(AHarborHUD& UI,uint32 Key,int Value);

// The panel beside the world. It is as tall as what stands in it: draw from Y downwards and tell PanelEnds where that stopped.
// Everything drawn after SidePanel moves with it.
struct FPanel {double X=0,Y=0,W=0,Room=0,Since=0;bool Opened=false;}; // Room: how tall it may get
constexpr double PanelWide=430,PanelGap=16;
FPanel SidePanel(AHarborHUD& UI,int Subject,double Wide=PanelWide);
void PanelEnds(AHarborHUD& UI,const FPanel& S,double Bottom);
void PanelClose(AHarborHUD& UI,const FPanel& S);
void TimePlate(AHarborHUD& UI,bool Pause=true);                       // weather, clock, money and a pause button at the top left
// The camera for a page with a panel: the subject stands in the middle of what is left free.
void PanelView(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom);
// The direction nearest to Wanted, no more than Spread away from it, in which no house or tree stands between lens and subject.
double ClearYaw(const AIslandCaptain& P,TArrayView<const FVector2D> Seen,double Wanted,double Spread,double Pitch,int Ignore=0);

void Heading(AHarborHUD& UI,double X,double CY,const FString& Text,const FString& Right=FString(),double Width=394,uint32 Tint=Muted);
void Cross(AHarborHUD& UI,double X,double Y,double Size,double Thick,uint32 Tint,double Alpha=1);
void Arrow(AHarborHUD& UI,double X,double Y,double Size,double Thick,uint32 Tint,int Way,double Alpha=1); // -1 left, 1 right
void Ring(AHarborHUD& UI,double X,double Y,double R,double Thick,double Share,uint32 Fore,uint32 Back);
void Dashed(AHarborHUD& UI,double X,double Y,double R,uint32 Tint);   // the outline of somebody who is not there yet
void CheckMark(AHarborHUD& UI,double X,double Y,double Size,double Thick,uint32 Tint,double Alpha=1);
// A round face with the colour of the mood behind it. Sends Id,A when it can be pressed.
void FaceDot(AHarborHUD& UI,const struct FTIPerson& R,double X,double Y,double Size,FName Id=NAME_None,int A=0,int B=0,const FString& Help=FString());
// A picture button with a word under it, four to six in a row.
void Tool(AHarborHUD& UI,double X,double Y,double W,double H,int Icon,const FString& Name,const FString& Under,FName Id,int A,int B=0,bool Able=true,bool Hot=false,const FString& Help=FString());
// Something is wrong, and this is the button that puts it right.
void Trouble(AHarborHUD& UI,double X,double Y,double W,double H,int Icon,const FString& Text,const FString& Why,const FFix& Fix,bool Bad=true,bool Main=true);
void LotFrame(AHarborHUD& UI,const struct FTIPlace& B,int Island,double Age);
void LotFrameAt(AHarborHUD& UI,int Island,FVector2D Middle,FVector2D Half,double Age,double Size);
void LotFrame(AHarborHUD& UI,int Island,FIntPoint At,double Age,double Size=1); // four corners on the ground around a lot
void NamePin(AHarborHUD& UI,FVector2D At,const FString& Text,double Age); // a label with a point, standing on a place of the screen
bool ToScreen(const AHarborHUD& UI,int Island,FVector2D At,double Height,FVector2D& Out); // logical pixels, false when behind the lens
int MoodIcon(int Mood);
uint32 MoodPaper(int Mood);
FString HourText(int Day,int Hour,int Today); // 今天 14 点, 明天 9 点, 周五 9 点

}
