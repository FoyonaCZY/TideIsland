#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "IslandCaptain.h"
#include "IslandAvatar.h"
#include "Fonts/FontCache.h"
#include "HarborHUD.generated.h"

class UTexture2D;
struct FTideHit
{
    double X,Y,W,H;
    FName Id;
    int A,B;
    bool Inside(double PX,double PY) const {return PX>=X&&PX<X+W&&PY>=Y&&PY<Y+H;}
};
// One shaped piece of text, kept while it stays on screen.
struct FTideRunKey
{
    FString Text;
    int32 Pixels=0,Spacing=0; // quarter pixels, thousandths of an em
    bool Bold=false;
    bool operator==(const FTideRunKey& O)const{return Pixels==O.Pixels&&Spacing==O.Spacing&&Bold==O.Bold&&Text==O.Text;}
    friend uint32 GetTypeHash(const FTideRunKey& K){return HashCombine(GetTypeHash(K.Text),uint32(K.Pixels*8+K.Spacing*3+int(K.Bold)));}
};
struct FTideRun {FShapedGlyphSequencePtr Glyphs;uint64 Frame=0;};
namespace Harbor
{
// Clean and contemporary: white cards on a cool light grey, dark text, few saturated accents.
constexpr uint32 Ink=0x1c2830, Muted=0x5f707b, Ghost=0xa7b3bb, Paper=0xf3f6f8, Fresh=0xffffff, Soft=0xecf1f4, Rule=0xdfe6ea,
 Dark=0x1d2b35, Deep=0x15212a, Petrol=0x2b3d49, Sea=0x0d9f92, Jade=0x14b8a6, Mint=0x9be3d8, Leaf=0xd3f3ee,
 Gold=0xffc53d, Amber=0xb86e00, Red=0xe0474c, Coral=0xff6b5b, Wheat=0xffdf8a, Light=0xf8fbfc, White=0xffffff, Blue=0x2f80ed, Sky=0xdcebfd, Blush=0xffe3df, Butter=0xfff1cc;
enum EIcon:int { Sun, Cloud, Rain, Heatwave, Storm, Coin, Heart, Friends, Star, Tools, Basket, Pack, Book, Foldout, Purse, Boat, Gear, Mail, Pot, Tree, Leaflet, Grain, Fish, Crate, Shoot, Lighthouse, Cottage, Resident, Camera, Helm, Lantern, Hammer, Loaf,
 Phone, Bubbles, Flame, Bell, Calendar, Trend, Card, Truck, Parcel, Shopfront, Ticket, Bed, Coffee, Tea, Cutlery,
 Bag, Tissue, Wifi, Bolt, Drop, Bin, Clock, Padlock, Tick, Warn, Trophy, Present, RedPacket, Megaphone, Recruit, Key,
 Pin, Arrows, Undo, Dropper, Layers, Turn, Dozer, Roller, PlayOn, PauseOn, Forward, Picture, Music, Globe, Drone, Scooter,
 Umbrella, Swim, Surfboard, Eye, Bench, Happy, Flat, Angry, Love, Sleepy, Like, Dislike, Crown, Medal, Receipt, Question,
 Dollar=97, Vote, Law, EmbassyIcon, Plane, Ship, Container, Factory, PoliceIcon, FireTruck, HospitalIcon, SchoolCap, Wave, CoralIcon, Stamp, Newspaper, Oil, Percent, Bank, Globe2, Rocket, Rugby, Handshake, Radar, IconCount }; // cell 96 is the snow cloud, see SkyIcon
enum EButton:int { Neutral, Primary, Special, Danger, Quiet, OnDark, Selected, OnLight, SoftDark };
inline FString N(int Value){return Tide::Cash(Value);}
inline FString Sign(int V){return V>0?FString(TEXT("+"))+N(V):N(V);}
inline FString Ratio(int V,int Max){return N(V)+TEXT(" / ")+N(Max);}
inline FString Money(int Value){return Tide::Yuan(Value);}
inline FString Tens(int Value){return N(Value*10);} // an amount without its unit
inline FString Swing(int V){return V>0?FString(TEXT("+"))+Tens(V):Tens(V);}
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
    UCanvas* Surface()const{return Canvas;}
    UPROPERTY() TObjectPtr<AIslandCaptain> Captain;
    UPROPERTY() TObjectPtr<UTexture2D> Icons;
    UPROPERTY() TObjectPtr<UTexture2D> GoodsSheet;
    UPROPERTY() TObjectPtr<UTexture2D> Cover;
    UPROPERTY() TObjectPtr<UTexture2D> Masks;
    UPROPERTY() TObjectPtr<UTexture2D> Blueprints;
    UPROPERTY() TObjectPtr<UTexture2D> Portraits;
    UPROPERTY() TObjectPtr<UTexture2D> Wardrobe;
    UPROPERTY() TObjectPtr<UTexture2D> CommunitySheet;
    UPROPERTY() TMap<FString,TObjectPtr<UTexture2D>> Sheets;
    TSharedPtr<const FCompositeFont> Typeface;
    TMap<FTideRunKey,FTideRun> Runs;
    mutable TMap<uint32,float> Advances;
    TSet<TCHAR> Checked;
    TSet<int> Missing; // characters the font cannot draw, reported by the interface playthrough
    TMap<uint32,double> Motion;
    EPage DrawnPage=EPage::Title;
    int VisualTab=-1,LastBalance=0,FloatChange=0,SeenEpoch=-1;
    double W=1600,H=900,Sc=1,Mx=-1,My=-1,Opacity=1,ShiftY=0,ShiftX=0;
    double PageSince=0; // clock when this page came up
    FName Pushed;int PushedA=0,PushedB=0;double PushedAt=-9; // the control pressed last
    double Push(FName Id,int A=0,int B=0)const;              // 1 right after the press, 0 a moment later
    int Written=0;          // Chinese characters drawn this frame, what the player is asked to read
    TArray<FString> Wrote;  // and which, only while pictures are taken
    double Anim=0,Fade=0,LastT=0,Dt=0,TipX=0,TipY=0,MoneyAnim=0,MoneyShown=0;
    FString Tip;
    TMap<FString,FVector4> Named; // where the words that can be explained stand this frame: x, y, width, height
    void Blit(UTexture2D* Tex,double X,double Y,double Width,double Height,double U,double V,double UW,double VH,uint32 Tint=0xffffff,double Alpha=1,double Rot=0);
    void Rect(double X,double Y,double Width,double Height,uint32 Tint,double Alpha=1.);
    void Mask(int I,double X,double Y,double Width,double Height,uint32 Tint,double Alpha=1.);
    void Round(double X,double Y,double Width,double Height,double Radius,uint32 Tint,double Alpha=1.);
    void Shade(double X,double Y,double Width,double Height,double Radius,double Alpha=.25);
    void Box(double X,double Y,double Width,double Height,double Radius=22,uint32 Tint=Harbor::Paper,double Alpha=1.);
    void Dot(double X,double Y,double R,uint32 Tint,double Alpha=1.);
    void Stroke(double X,double Y,double XX,double YY,double Thick,uint32 Tint,double Alpha=1.); // smooth edges, round ends, really see-through
    void Fan(TConstArrayView<FVector2D> Points,TConstArrayView<double> Shares,uint32 Tint); // triangles, three points each, every point with its own opacity
    void Icon(int Id,double X,double Y,double Size,double Alpha=1,double Rot=0);
    void Good(int Id,double X,double Y,double Size,double Alpha=1);
    void Product(int Id,double X,double Y,double Size,double Alpha=1); // something a shop sells
    double Rating(double X,double CY,double Size,double Stars,bool Light=false); // five stars, partly filled. Returns the width
    void Segments(double X,double Y,double Width,double Height,const TArray<FString>& Names,int Chosen,FName Id,int A,const TArray<FString>& Help=TArray<FString>()); // sends Id,A,index
    void Switch(double X,double Y,bool On,FName Id,int A,int B,FString Help=FString()); // sends Id,A,B
    void Card(double X,double Y,double Width,double Height,double Radius=18,double Lift=0,bool Chosen=false);
    void Drawing(int Id,double X,double Y,double Size,double Alpha=1,int Level=1);
    void Face(int Id,double X,double Y,double Size,double Alpha=1);
    UTexture2D* Sheet(const FString& Stem); // loads Content/Island/<Stem>.png once
    UTexture2D* FromFile(const FString& File); // any image file, loaded once, null when it is gone
    void Sprite(const FString& Stem,int Index,double X,double Y,double Size,double Alpha=1,double Rot=0,uint32 Tint=0xffffff); // 8 columns of 192 px
    void LandmarkDrawing(int Id,int Stage,double X,double Y,double Size);
    double Advance(TCHAR Letter,bool Bold)const; // width of one character in ems
    double Real(double Size)const; // the size letters get after the font renderer has rounded to whole pixels
    double Len(const FString& Text,double Size,double Spacing=0,bool Bold=false)const;
    double Txt(const FString& Text,double X,double CY,double Size,uint32 Tint=Harbor::Ink,int Align=0,double MaxWidth=0,double Alpha=1.,bool Bold=false,double Spacing=0);
    double Lines(const FString& Text,double X,double CY,double Size,double Wrap,uint32 Tint=Harbor::Ink,double Gap=1.48,int Limit=3,int Align=0,bool Bold=false);
    TArray<FString> Wrapped(const FString& Text,double Size,double Wrap,int Limit=0,bool Bold=false)const;
    FString Cut(const FString& Text,double Size,double Width,bool Bold=false)const; // one line, dots at the end when it is too long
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
    void PhoneScreen();
    void SystemScreen();
    void Feedback();
};
