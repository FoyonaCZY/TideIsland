#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "IslandCaptain.h"
#include "IslandAvatar.h"
#include "HarborHUD.generated.h"

class UTexture2D;
struct FTideHit
{
    double X,Y,W,H;
    FName Id;
    int A,B;
    bool Inside(double PX,double PY) const {return PX>=X&&PX<X+W&&PY>=Y&&PY<Y+H;}
};
struct FTideGlyph {int Page,X,Y,W,H,DX,DY,Advance;};
namespace Harbor
{
constexpr uint32 Ink=0x223f41, Muted=0x57716b, Ghost=0x8a9881, Paper=0xfff4d8, Fresh=0xfffaed, Soft=0xf3e5c6, Rule=0xdbcaac,
 Dark=0x103d44, Deep=0x143239, Petrol=0x1f5358, Sea=0x176f70, Jade=0x208572, Mint=0x8fd1ad, Leaf=0xcae4c5,
 Gold=0xffc75d, Amber=0xa46324, Red=0xb34836, Coral=0xea7253, Wheat=0xffe5a3, Light=0xfaf6de, White=0xffffff;
enum EIcon:int { Sun, Cloud, Rain, Heatwave, Storm, Coin, Heart, Friends, Star, Tools, Basket, Pack, Book, Foldout, Purse, Boat, Gear, Mail, Pot, Tree, Leaflet, Grain, Fish, Crate, Shoot, Lighthouse, Cottage, Resident, Camera, Helm, Lantern, Hammer, Loaf };
enum EButton:int { Neutral, Primary, Special, Danger, Quiet, OnDark, Selected, OnLight, SoftDark };
inline FString N(int Value){return Tide::Cash(Value);}
inline FString Sign(int V){return V>0?FString(TEXT("+"))+N(V):N(V);}
inline FString Ratio(int V,int Max){return N(V)+TEXT(" / ")+N(Max);}
inline FString Money(int Value){return N(Value)+TEXT(" 元");}
}
UCLASS()
class TIDEISLAND_API AHarborHUD : public AHUD
{
    GENERATED_BODY()
public:
    void BeginPlay()override;
    void DrawHUD()override;
    bool Click();
    bool Over()const;
    bool Find(FName Id,int Param,FVector2D& Pixel)const;
    TArray<FTideHit> Hits;
    UPROPERTY() TObjectPtr<AIslandCaptain> Captain;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> FontPages;
    UPROPERTY() TObjectPtr<UTexture2D> Icons;
    UPROPERTY() TObjectPtr<UTexture2D> GoodsSheet;
    UPROPERTY() TObjectPtr<UTexture2D> Cover;
    UPROPERTY() TObjectPtr<UTexture2D> Masks;
    UPROPERTY() TObjectPtr<UTexture2D> Blueprints;
    UPROPERTY() TObjectPtr<UTexture2D> Portraits;
    UPROPERTY() TObjectPtr<UTexture2D> Wardrobe;
    TMap<int,FTideGlyph> Letters;
    TMap<uint32,double> Motion;
    TSet<int> Missing;
    EPage DrawnPage=EPage::Title;
    int VisualTab=-1,LastBalance=0,FloatChange=0;
    double W=1600,H=900,Sc=1,Mx=-1,My=-1,Opacity=1,ShiftY=0,ShiftX=0;
    double Anim=0,Fade=0,LastT=0,Dt=0,TipX=0,TipY=0,MoneyAnim=0;
    FString Tip;
    void Blit(UTexture2D* Tex,double X,double Y,double Width,double Height,double U,double V,double UW,double VH,uint32 Tint=0xffffff,double Alpha=1,double Rot=0);
    void Rect(double X,double Y,double Width,double Height,uint32 Tint,double Alpha=1.);
    void Mask(int I,double X,double Y,double Width,double Height,uint32 Tint,double Alpha=1.);
    void Round(double X,double Y,double Width,double Height,double Radius,uint32 Tint,double Alpha=1.);
    void Shade(double X,double Y,double Width,double Height,double Radius,double Alpha=.25);
    void Box(double X,double Y,double Width,double Height,double Radius=22,uint32 Tint=Harbor::Paper,double Alpha=1.);
    void Dot(double X,double Y,double R,uint32 Tint,double Alpha=1.);
    void Stroke(double X,double Y,double XX,double YY,double Thick,uint32 Tint,double Alpha=1.);
    void Icon(int Id,double X,double Y,double Size,double Alpha=1,double Rot=0);
    void Good(int Id,double X,double Y,double Size,double Alpha=1);
    void Drawing(int Id,double X,double Y,double Size,double Alpha=1);
    void Face(int Id,double X,double Y,double Size,double Alpha=1);
    double Len(const FString& Text,double Size,double Spacing=0)const;
    double Txt(const FString& Text,double X,double CY,double Size,uint32 Tint=Harbor::Ink,int Align=0,double MaxWidth=0,double Alpha=1.,bool Bold=false,double Spacing=0);
    double Lines(const FString& Text,double X,double CY,double Size,double Wrap,uint32 Tint=Harbor::Ink,double Gap=1.48,int Limit=3,int Align=0);
    void Meter(double X,double Y,double Width,double Height,double Fill,uint32 Fore,uint32 Back);
    bool Hit(double X,double Y,double Width,double Height,FName Id,int A=0,int B=0,FString Help=FString());
    double Hover(double X,double Y,double Width,double Height,FName Id,int A=0,int B=0,FString Help=FString());
    void Button(double X,double Y,double Width,double Height,const FString& Label,FName Id,int A=0,int B=0,int Style=0,int IconId=-1,bool Active=true,FString Help=FString());
    void PageButton(double X,double Y,double Width,double Height,const FString& Text,EPage Page,int IconId=-1,int Style=0,int Tab=0);
    void Chip(double X,double Y,double Width,const FString& Name,uint32 Tint,uint32 FG,double Height=27);
    void Hotkey(double X,double Y,double Width,const FString& Key,bool Light=false);
    void Tabs(double X,double Y,double Width,const TArray<FString>& Names);
    void Stepper(double X,double Y,double Width,const FString& Label,FName Id,int A,int B=1);
    void Paging(double X,double Y,double Width,int Total,int Per);
    void Frame(double& X,double& Y,double Width,double Height,const FString& Title,int IconId,const FString& Meta=FString(),bool Close=true);
    void TitleScreen();
    void NewGameScreen();
    void GameScreen();
    void WorldSigns();
    void PlanScreen();
    void AtlasScreen();
    void BuildScreen();
    void ProjectScreen();
    void SocialScreen();
    void TradeScreen();
    void FinanceScreen();
    void JournalScreen();
    void WorkshopScreen();
    void CustomsScreen();
    void SystemScreen();
    void EventScreen();
    void Feedback();
};
