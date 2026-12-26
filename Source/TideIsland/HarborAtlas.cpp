#include "HarborAtlas.h"
#include "HarborIsle.h"
#include "HarborKit.h"
#include "HarborPlace.h"
#include "CoastalScene.h"
#include "IslandBuildKit.h"
#include "IslandOutlook.h"
#include "IslandStaff.h"
#include "IslandTown.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
enum ELook:int {Whole,Selling,Living,Folk,Hands,Shelves,Loud,Looks};
const TCHAR* LookNames[]={TEXT("全部"),TEXT("店铺"),TEXT("住宅"),TEXT("国民"),TEXT("缺人"),TEXT("缺货"),TEXT("噪音")};
const int LookIcons[]={Foldout,Shopfront,Cottage,Friends,Recruit,Crate,Megaphone};
constexpr double Slope=-66.,Near=4600.,Far=34000.,Wide55=.5205671; // Wide55: tan of half the lens Zoom is measured with
struct FAbove
{
    bool Open=false,Return=false,Here=false;int Epoch=-1,Island=-1,Tab=0;
    FVector2D At=FVector2D::ZeroVector;double Zoom=20000,W=1440,H=810;
    int Drag=0;bool Moved=false;FVector2D From=FVector2D::ZeroVector,Last=FVector2D::ZeroVector; // 1 left, 2 middle button
    int Over=0;double Since=-9;
} Above;

// ---- what the signs say
struct FPin
{
    int Place=0,Node=-1;FVector2D At=FVector2D::ZeroVector;
    int Icon=-1,Good=-1;TArray<int> Products;FString Text;uint32 Skin=Fresh,Fore=Ink;int Rank=0;bool Bad=false,Quiet=false; // Quiet: only a dot
};
struct FNews {int Icon=0;FString Big,Text;FFix Fix;};
struct FSurvey
{
    int Epoch=-1,Revision=-1,Minute=-1,Island=-1;
    TArray<FPin> Pins[Looks];FNews News[Looks];int Count[Looks]={};
    TArray<FIntPoint> Red;TArray<TPair<FIntPoint,FIntPoint>> Heard; // who hears whom
} Survey;
bool Dull(int K){return Tide::IsRoad(K)||K==Tide::Fence||K==Tide::Garden||K==Tide::Grove||K==Tide::Lamp;}
double Roof(const FTIPlace& B){const auto* Life=Tide::Clay::Kit::LifeOf(B);return Life?FMath::Clamp(Life->High,60.,1700.):200.;}
FVector2D Spot(const FTIPlace& B){return Tide::Pt(B.Cell);}
void Look(const FSim& G,const FTILand& L)
{
    using namespace Tide;
    const auto& S=G.S;auto& V=Survey;
    if(V.Revision==G.Revision&&V.Minute==S.Minute&&V.Island==L.Id&&V.Epoch==Above.Epoch)return;
    V=FSurvey();V.Revision=G.Revision;V.Minute=S.Minute;V.Island=L.Id;V.Epoch=Above.Epoch;
    int Idle=0,Busy=0,Empty=0,Beds=0;for(const auto& R:L.People){Idle+=R.Adult()&&!R.Work;Busy+=R.Mode==Working;}
    int Takings=0,Past=0,Top=0;const FTIPlace* Best=nullptr;const FTIPlace *FirstRipe=nullptr;int Ripe=0;FString Lacking;
    TMap<int,int> At;for(const auto& R:L.People)if(R.Work)++At.FindOrAdd(R.Work);
    for(const auto& B:L.Places)if(Sells(B.Kind)&&!B.Owner)if(const auto* Shop=ShopOf(S,B)){Takings+=Shop->Today.Revenue;if(Shop->Past.Num())Past+=Shop->Past[0].Revenue;if(Shop->Today.Revenue>Top){Top=Shop->Today.Revenue;Best=&B;}}
    for(const auto& B:L.Places)
    {
        if(Dull(B.Kind)&&!B.Hours)continue;
        FPin Pin;Pin.Place=B.Id;Pin.At=Spot(B);
        if(B.Hours>0&&!IsRoad(B.Kind)){Pin.Icon=Hammer;Pin.Text=N(B.Hours)+TEXT(" 小时");Pin.Skin=Butter;Pin.Fore=Umber;Pin.Rank=20;V.Pins[Whole].Add(Pin);continue;}
        if(B.Hours>0||IsRoad(B.Kind))continue;
        const auto* Shop=Sells(B.Kind)&&!B.Owner?ShopOf(S,B):nullptr;const auto Now=PlaceNow(G,L,B);
        TArray<int> Gone;if(Shop&&B.Online)for(int Product:Shop->Menu)if(!CanServe(L,*Shop,Product))Gone.Add(Product);
        // anything that needs a hand
        // Short of water or power is the whole island: one sign says it, not one on every pump.
        const bool Said=Now.Bad&&(B.Kind==Well||B.Kind==Wind||B.Kind==Solar||B.Kind==Recycle)&&V.Pins[Whole].ContainsByPredicate([&](const FPin& Old){return Old.Text==Now.Text;});
        if(!Said&&(Now.Bad||Gone.Num()))
        {
            FPin Sign_=Pin;Sign_.Bad=true;Sign_.Skin=Blush;Sign_.Fore=Brick;Sign_.Rank=60;
            if(Now.Bad){Sign_.Icon=Now.Icon;Sign_.Text=Now.Text;}else {Sign_.Products.Add(Gone[0]);Sign_.Text=TEXT("缺货");}
            V.Pins[Whole].Add(Sign_);++V.Count[Whole];
        }
        else if(B.Kind==Hall||B.Kind==Station){FPin Name=Pin;Name.Text=Plans[B.Kind].Label;Name.Skin=0x24384a;Name.Fore=White;Name.Rank=8;V.Pins[Whole].Add(Name);}
        if(B.Ripe()){++Ripe;const FVector2D Me=S.Player;if(!FirstRipe||FVector2D::Distance(Me,Spot(B))<FVector2D::Distance(Me,Spot(*FirstRipe)))FirstRipe=&B;}
        if(Shop)
        {
            FPin Sold=Pin;const int Yuan=Takings?Shop->Today.Revenue:Shop->Past.Num()?Shop->Past[0].Revenue:0;Sold.Text=B.Online?N(Yuan):FString(TEXT("停业"));Sold.Rank=10+FMath::Min(40,Yuan/200);
            if(Best==&B){Sold.Icon=Crown;Sold.Skin=Gold;Sold.Fore=0x4a3200;Sold.Rank=80;}else if(!B.Online||!Yuan){Sold.Skin=Soft;Sold.Fore=Muted;Sold.Quiet=B.Online;}
            Sold.Bad=Now.Bad||Gone.Num();V.Pins[Selling].Add(Sold);
        }
        if(IsHome(B.Kind)&&!B.Owner)
        {
            int Mood=0,In=0;for(const auto& R:L.People)if(R.Home==B.Id){Mood+=R.Mood;++In;}const int Room=B.Capacity();Beds+=Room;Empty+=FMath::Max(0,Room-In);
            FPin House=Pin;House.Text=N(In)+TEXT(" / ")+N(Room);House.Rank=20;if(In){House.Icon=MoodIcon(Mood/In);House.Skin=MoodPaper(Mood/In);House.Bad=Mood/In<45;}else {House.Icon=Bed;House.Skin=Butter;House.Fore=Umber;}
            V.Pins[Living].Add(House);
        }
        if(const int Posts=B.Online&&!B.Owner?FMath::Min(B.TargetJobs,B.JobSlots()):0)if(const int Miss=Posts-At.FindRef(B.Id);Miss>0)
        {
            FPin Post=Pin;Post.Icon=Recruit;Post.Text=TEXT("缺 ")+N(Miss);Post.Skin=At.FindRef(B.Id)?Butter:Blush;Post.Fore=At.FindRef(B.Id)?Umber:Brick;Post.Rank=At.FindRef(B.Id)?30:60;V.Pins[Hands].Add(Post);V.Count[Hands]+=Miss;
        }
        if(Gone.Num())
        {
            FPin Dry=Pin;Dry.Products=Gone;if(Dry.Products.Num()>3)Dry.Products.SetNum(3);Dry.Skin=Blush;Dry.Fore=Brick;Dry.Text=Gone.Num()>3?TEXT("+")+N(Gone.Num()-3):FString();Dry.Rank=50;V.Pins[Shelves].Add(Dry);++V.Count[Shelves];
            if(Lacking.IsEmpty())Lacking=FString(Products[Gone[0]].Label)+TEXT("缺货");
        }
        else if(Makes(B.Kind)&&B.Online)if(const auto Plan=PlanRun(G,L,B);Plan.Hold==EHold::Stock&&Plan.Lack>=0)
        {
            FPin Dry=Pin;Dry.Good=Plan.Lack;Dry.Text=TEXT("缺");Dry.Skin=Blush;Dry.Fore=Brick;Dry.Rank=50;V.Pins[Shelves].Add(Dry);++V.Count[Shelves];
            if(Lacking.IsEmpty())Lacking=FString(Plans[B.Kind].Label)+TEXT("缺")+Goods[Plan.Lack].Label;
        }
        // noise: homes mind what stands within three lots, guests in bed what they hear from four
        const bool Lodge=Lodging(B.Kind),House=IsHome(B.Kind);
        if(Lodge||House)
        {
            bool Hears=false;
            for(const auto& Other:L.Places)if(Other.Id!=B.Id&&!Other.Hours)
            {
                const FIntPoint D=Other.Cell-B.Cell;const bool Reach=House?Nudge(Other.Kind)<0&&Other.Kind!=Recycle&&Range(Other.Cell,B.Cell)<=3:Noisy(Other.Kind)&&FMath::Abs(D.X)+FMath::Abs(D.Y)<=4;
                if(Reach){Hears=true;V.Heard.Emplace(B.Cell,Other.Cell);}
            }
            if(Hears){FPin Poor=Pin;Poor.Icon=Angry;Poor.Text=TEXT("噪音");Poor.Skin=Blush;Poor.Fore=Brick;Poor.Rank=60;V.Pins[Loud].Add(Poor);++V.Count[Loud];}
        }
        if(Noisy(B.Kind)||(Nudge(B.Kind)<0&&B.Kind!=Recycle))
        {
            FPin Din=Pin;Din.Icon=Megaphone;Din.Text=Plans[B.Kind].Label;Din.Skin=0x24384a;Din.Fore=White;Din.Rank=30;V.Pins[Loud].Add(Din);
            const int Reach=Noisy(B.Kind)?4:3;for(int X=-Reach;X<=Reach;++X)for(int Y=-Reach;Y<=Reach;++Y)if(FMath::Abs(X)+FMath::Abs(Y)<=Reach&&Coast(L.Id,Pt(B.Cell+FIntPoint(X,Y)))>.6)V.Red.AddUnique(B.Cell+FIntPoint(X,Y));
        }
    }
    TMap<FIntPoint,int> Blame;int Worst=0;const FTIPlace* Din=nullptr;for(const auto& Pair:V.Heard)if(const int Sum=++Blame.FindOrAdd(Pair.Value);Sum>Worst){Worst=Sum;Din=L.At(Pair.Value);}
    if(FirstRipe){FPin Crop;Crop.Place=FirstRipe->Id;Crop.At=Spot(*FirstRipe);Crop.Good=FirstRipe->Crop;Crop.Text=Ripe>1?TEXT("可收获 ")+N(Ripe):FString(TEXT("可收获"));Crop.Skin=Leaf;Crop.Fore=Pine;Crop.Rank=30;V.Pins[Whole].Add(Crop);}
    for(int I=0;I<L.Nodes.Num();++I)
    {
        const auto& Q=L.Nodes[I];if(Q.Kind!=Pool&&Q.Kind!=TidePool&&Q.Kind!=Vista)continue;
        FPin Trip;Trip.Node=I;Trip.At=Pt(Q.Cell);Trip.Rank=4;if(Q.Kind==TidePool)Trip.Good=Shell;else Trip.Icon=Q.Kind==Pool?int(Harbor::Fish):int(Camera);V.Pins[Whole].Add(Trip);
    }
    for(auto& List:V.Pins)List.StableSort([](const FPin& A,const FPin& B){return A.Rank>B.Rank;});
    const int People_=L.People.Num();
    V.News[Whole]={Foldout,Isle[L.Id],V.Count[Whole]?N(V.Count[Whole])+TEXT(" 项待处理"):FString(),{}};
    V.News[Selling]={Coin,(Takings||!Past?TEXT("今日收入 "):TEXT("昨日收入 "))+N(Takings?Takings:Past),Best?TEXT("最高 ")+FString(Plans[Best->Kind].Label)+TEXT(" ")+N(Top):FString(),{TEXT("店铺"),TEXT("Page"),int(EPage::Stores),0}};
    V.News[Living]={Cottage,TEXT("国民 ")+N(People_),TEXT("空床 ")+N(Empty),FFix{TEXT("国民"),TEXT("Page"),int(EPage::Citizens),0}};
    V.News[Folk]={Friends,TEXT("在岗 ")+N(Busy),TEXT("空闲 ")+N(Idle),{TEXT("国民"),TEXT("Page"),int(EPage::Citizens),0}};
    V.News[Hands]={Recruit,TEXT("缺 ")+N(V.Count[Hands])+TEXT(" 人"),TEXT("空闲 ")+N(Idle),V.Count[Hands]?FFix{TEXT("员工"),TEXT("Page"),int(EPage::Staff),2}:FFix{}};
    V.News[Shelves]={Crate,TEXT("缺货 ")+N(V.Count[Shelves]),V.Count[Shelves]?Lacking:FString(),V.Count[Shelves]?FFix{TEXT("批发"),TEXT("Page"),int(EPage::Wholesale),0}:FFix{}};
    V.News[Loud]={Megaphone,TEXT("受影响 ")+N(V.Count[Loud]),Din?TEXT("最吵 ")+FString(Plans[Din->Kind].Label):FString(),Din&&!Din->Owner?FFix{TEXT("查看"),TEXT("Inspect"),Din->Id,1}:FFix{}};(void)Worst;
}
// ---- camera
double PerTile(){return Above.W/(2*Above.Zoom*Wide55/Tide::Unit);} // logical pixels, across
void Fit(const AIslandCaptain& P)
{
    // The town with a little green around it, between the bars at the top and the bottom.
    const auto& L=P.Game.Here();FBox2D Town(ForceInit);
    for(const auto& B:L.Places)Town+=Tide::Pt(B.Cell);Town+=Tide::Pt(L.Dock);Town+=P.Game.S.Player;
    const FVector2D Size=Town.GetSize()+FVector2D(3.,4.);const double Rise=FMath::Sin(FMath::DegreesToRadians(-Slope)),Clear=Above.H-268;
    const double Need=FMath::Max(Size.Y*Above.W/(Above.W-90),Size.X*Rise*Above.W/Clear);
    Above.Zoom=FMath::Clamp(Need*Tide::Unit/(2*Wide55),7000.,Far);Above.At=Town.GetCenter()+FVector2D(6./(PerTile()*Rise),0);
    Above.Epoch=P.Epoch;Above.Island=L.Id;
}
void Keep(const AIslandCaptain& P)
{
    const FVector2D M(P.Game.S.Local?5.:8.,0);const double R=P.Game.S.Local==2?17.:21.;const FVector2D Off=Above.At-M;if(Off.Size()>R)Above.At=M+Off.GetSafeNormal()*R;
    Above.Zoom=FMath::Clamp(Above.Zoom,Near,Far);
}
void ZoomBy(AIslandCaptain& P,int Steps,FVector2D Hold)
{
    const double Was=Above.Zoom;Above.Zoom=FMath::Clamp(Above.Zoom*FMath::Pow(.84,double(Steps)),Near,Far);
    Above.At=Hold+(Above.At-Hold)*(Above.Zoom/Was);Keep(P);
}
// ---- drawing
void GroundTile(AHarborHUD& UI,int Island,FIntPoint Cell,uint32 Paint,double Alpha)
{
    const FVector2D M=Tide::Pt(Cell);FVector2D V[4];const FVector2D Off[]={{-.5,-.5},{.5,-.5},{.5,.5},{-.5,.5}};
    for(int I=0;I<4;++I)if(!ToScreen(UI,Island,M+Off[I],10,V[I]))return;
    const FLinearColor Tint=FLinearColor(FColor((Paint>>16)&255,(Paint>>8)&255,Paint&255,uint8(255*Alpha*UI.Opacity)));
    for(int I=0;I<2;++I){FCanvasTriangleItem Item(V[0]*UI.Sc,V[1+I]*UI.Sc,V[2+I]*UI.Sc,GWhiteTexture);Item.SetColor(Tint);Item.BlendMode=SE_BLEND_Translucent;UI.Surface()->DrawItem(Item);}
}
struct FPlaced {const FPin* Pin;FVector2D Foot;FBox2D Box;bool Small=false;};
double PinWide(const AHarborHUD& UI,const FPin& Pin)
{
    const int Pictures=(Pin.Icon>=0)+(Pin.Good>=0)+Pin.Products.Num();const double Text=Pin.Text.IsEmpty()?0:UI.Len(Pin.Text,14.5,0,true)*1.03;
    return Pictures*25+Text+(Pin.Text.IsEmpty()?11:Pictures?20:24);
}
void DrawStem(AHarborHUD& UI,const FPlaced& Q)
{
    if(Q.Small||Q.Pin->Node>=0)return;
    const double C=(Q.Box.Min.X+Q.Box.Max.X)*.5,Y=(Q.Box.Min.Y+Q.Box.Max.Y)*.5;UI.Stroke(C,Y+1,Q.Foot.X,Q.Foot.Y+1,4.6,0x0d2230,.2);UI.Stroke(C,Y,Q.Foot.X,Q.Foot.Y,2.6,White);
    UI.Dot(Q.Foot.X,Q.Foot.Y,4.6,White);UI.Dot(Q.Foot.X,Q.Foot.Y,2.6,Q.Pin->Skin==Fresh?Sea:Q.Pin->Skin==0x24384a?uint32(Ink):Q.Pin->Fore);
}
void DrawPin(AHarborHUD& UI,const FPlaced& Q,double Over)
{
    const auto& Pin=*Q.Pin;const double X=Q.Box.Min.X,Y=Q.Box.Min.Y-Over*2,W=Q.Box.GetSize().X,H=Q.Box.GetSize().Y,C=(X+Q.Box.Max.X)*.5;
    if(Q.Small){UI.Dot(Q.Foot.X,Q.Foot.Y,8,White,.95);UI.Dot(Q.Foot.X,Q.Foot.Y,6,Pin.Bad||Pin.Skin==Blush?Coral:Pin.Skin==Fresh||Pin.Skin==Soft?Mint:Pin.Skin);return;}
    if(Pin.Node>=0){UI.Dot(C,Y+H*.5+1.5,H*.5+1.5,0x0d2230,.22);UI.Dot(C,Y+H*.5,H*.5+1.5,White,.8+.2*Over);const double Size=20+Over*4;if(Pin.Good>=0)UI.Good(Pin.Good,C,Y+H*.5,Size);else UI.Icon(Pin.Icon,C,Y+H*.5,Size);return;}
    UI.Shade(X,Y,W,H,H*.5,.22);UI.Round(X-1.5,Y-1.5,W+3,H+3,H*.5+1.5,White);UI.Round(X,Y,W,H,H*.5,Pin.Skin);
    double At=X+(Pin.Text.IsEmpty()?5.5:8);
    auto Picture=[&]{At+=25;return At-12.5;};
    if(Pin.Icon>=0)UI.Icon(Pin.Icon,Picture(),Y+H*.5,24);if(Pin.Good>=0)UI.Good(Pin.Good,Picture(),Y+H*.5,25);for(int I:Pin.Products)UI.Product(I,Picture(),Y+H*.5,24);
    if(!Pin.Text.IsEmpty())UI.Txt(Pin.Text,X+W-(Pin.Icon>=0||Pin.Good>=0||Pin.Products.Num()?10:12),Y+H*.5+.5,14.5,Pin.Fore,2,0,1,true);
    if(Pin.Bad&&Pin.Skin!=Blush){UI.Dot(X+W-4,Y+3,6.5,White);UI.Dot(X+W-4,Y+3,5,Coral);}
}
FBox2D BodyOf(AHarborHUD& UI,int Island,const FTIPlace& B)
{
    // What a building covers on the screen, ground and roof together
    FBox2D Box(ForceInit);const FVector2D C=Spot(B);const double High=Roof(B)*.8;FVector2D V;
    for(double X:{-.42,.42})for(double Y:{-.42,.42})for(double Z:{0.,High})if(ToScreen(UI,Island,C+FVector2D(X,Y),Z,V))Box+=V;
    return Box;
}
void Tag(AHarborHUD& UI,const FSim& G,const FTILand& L,const FTIPlace& B,FVector2D Foot,double Age,double Top,double Bottom)
{
    // Who is this, how is it doing
    using namespace Tide;
    const auto Now=PlaceNow(G,L,B);const auto* Shop=Sells(B.Kind)&&!B.Owner?ShopOf(G.S,B):nullptr;FString Line;FString State=Now.Text;uint32 Back=Now.Back,Fore=Now.Fore;
    if(Shop)
    {
        Line=TEXT("今日 ")+N(Shop->Today.Revenue)+(Shop->Rated?FString::Printf(TEXT("   评分 %.1f"),Shop->Stars*.01):FString());
        if(!Now.Bad&&B.Online)for(int Product:Shop->Menu)if(!CanServe(L,*Shop,Product)){State=FString(Products[Product].Label)+TEXT("缺货");Back=Blush;Fore=Brick;break;}
    }
    else if(IsHome(B.Kind)){int Mood=0,In=0;for(const auto& R:L.People)if(R.Home==B.Id){Mood+=R.Mood;++In;}Line=In?TEXT("住户 ")+N(In)+TEXT("   心情 ")+N(Mood/In):FString(TEXT("空置"));}
    else if(B.Kind==Field)Line=B.Crop>=0?FString(Goods[B.Crop].Label):FString();
    else if(Makes(B.Kind)){int In=0;for(const auto& R:L.People)In+=R.Work==B.Id;Line=In?TEXT("员工 ")+N(In):FString();}
    if(State.IsEmpty()&&Line.IsEmpty())Line=Plans[B.Kind].Info;
    const double W=FMath::Clamp(FMath::Max(UI.Len(Plans[B.Kind].Label,18,0,true)+60,FMath::Max(UI.Len(State,14,0,true)+22,UI.Len(Line,14)))+100,210.,320.),H=92,In=UI.Captain->Subtle?1.:Ease(Age*7.);
    double X=FMath::Clamp(Foot.X-W*.5,14.,UI.W-W-14),Y=Foot.Y-H-26;const bool Under=Y<Top;if(Under)Y=FMath::Min(Foot.Y+44,Bottom-H);Y+=(1-In)*(Under?-8:8);
    if(!Under)for(int I=0;I<9;++I)UI.Rect(FMath::Clamp(Foot.X,X+24,X+W-24)-9+I,Y+H-1+I,18-I*2,1.5,Fresh,In);
    UI.Shade(X,Y,W,H,18,.28*In);UI.Round(X,Y,W,H,18,Fresh,In);UI.Round(X+9,Y+9,74,74,14,Ice,In);UI.Drawing(B.Kind,X+46,Y+46,80,In,B.Level);
    double U=Y+(State.IsEmpty()||Line.IsEmpty()?32:24);const double Long=UI.Txt(Plans[B.Kind].Label,X+94,U,18,Ink,0,W-104,In,true);if(!OpenTile(B.Kind))for(int I=0;I<3;++I)UI.Dot(X+106+Long+I*10,U,3.4,I<B.Level?Jade:Rule,In);U+=25;
    if(!State.IsEmpty()){const double C=UI.Len(State,14,0,true)*1.03+18;UI.Round(X+93,U-12,C,24,12,Back,In);UI.Txt(State,X+93+C*.5,U+.5,14,Fore,1,0,In,true);U+=25;}
    if(!Line.IsEmpty())UI.Txt(Line,X+94,U,14,Muted,0,W-104,In);
}
void Faces(AHarborHUD& UI,const FSim& G,const FTILand& L)
{
    // Everybody where they are right now. Those in one building stand side by side on its roof.
    auto& P=*UI.Captain;struct FSpot_ {FVector2D At;double High;TArray<const FTIPerson*> Who;};TArray<FSpot_> Spots;TMap<int,int> Known;
    for(const auto& R:L.People)
    {
        const auto* Drawn=P.Scene?P.Scene->RenderPos.Find(R.Id):nullptr;const auto* In=L.ById(R.Mode==Tide::Working?R.Work:R.Home);
        if(Tide::OnLeave(R,G.S.Day)&&R.AwayFor==Tide::LeaveTraining)continue;
        if(!Drawn&&In){int* At=Known.Find(In->Id);if(!At){At=&Known.Add(In->Id,Spots.Num());Spots.Add({Spot(*In),Roof(*In),{}});}Spots[*At].Who.Add(&R);continue;}
        const FVector2D At=Drawn?*Drawn:R.Position;bool Joined=false;
        for(auto& One:Spots)if(One.High==150&&FVector2D::Distance(One.At,At)<.55){One.Who.Add(&R);Joined=true;break;}
        if(!Joined)Spots.Add({At,150,{&R}});
    }
    Spots.StableSort([](const auto& A,const auto& B){return A.At.X>B.At.X;});
    for(const auto& One:Spots)
    {
        FVector2D V;if(!ToScreen(UI,L.Id,One.At,One.High,V))continue;const int Show=FMath::Min(4,One.Who.Num());constexpr double Size=36,Gap=25;const double Y=V.Y-Size*.5-9,Left=V.X-(Show-1)*Gap*.5;
        UI.Stroke(V.X,Y+Size*.4,V.X,V.Y,2.6,White);UI.Dot(V.X,V.Y,3.6,White);
        for(int I=0;I<Show;++I){UI.Dot(Left+I*Gap,Y,Size*.5+2.2,White);FaceDot(UI,*One.Who[I],Left+I*Gap,Y,Size,TEXT("Resident"),One.Who[I]->Id,0,One.Who[I]->Name+(One.Who[I]->Notice?TEXT("  准备离职"):TEXT("  心情 ")+N(One.Who[I]->Mood)));}
        if(One.Who.Num()>Show){const FString More=TEXT("+")+N(One.Who.Num()-Show);const double A=Left+Show*Gap-2;UI.Dot(A,Y+8,11.5,White);UI.Dot(A,Y+8,10,Ink);UI.Txt(More,A,Y+8.4,11.5,White,1,0,1,true);}
    }
}
void Bar(AHarborHUD& UI,double Left,double Right)
{
    // Filters, with a number where something is wrong
    auto& P=*UI.Captain;double Wide_=10;for(int I=0;I<Looks;++I)Wide_+=UI.Len(LookNames[I],16.5,0,true)+54+5;
    const double Room=Right-Left,X=FMath::Clamp(UI.W*.5-Wide_*.5,Left,FMath::Max(Left,Right-Wide_)),Y=20;(void)Room;
    UI.Shade(X,Y,Wide_,54,22,.2);UI.Round(X,Y,Wide_,54,22,Fresh,.97);UI.Hit(X,Y,Wide_,54,NAME_None);double At=X+7;
    for(int I=0;I<Looks;++I)
    {
        const bool On=P.Tab==I;const double W=UI.Len(LookNames[I],16.5,0,true)+54,Over=UI.Hover(At,Y+6,W,42,TEXT("Tab"),I),Down=UI.Push(TEXT("Tab"),I);
        UI.Round(At,Y+6+Down,W,42-Down,18,On?Ink:Soft,On?1.:.25+.75*Over);UI.Icon(LookIcons[I],At+22,Y+27,25+Over*2);UI.Txt(LookNames[I],At+39,Y+27.5,16.5,On?White:Ink,0,0,1,true);
        if(I!=Whole&&Survey.Count[I]){UI.Dot(At+W-5,Y+9,9.5,Fresh);UI.Dot(At+W-5,Y+9,8,Coral);UI.Txt(N(Survey.Count[I]),At+W-5,Y+9.3,11,White,1,0,1,true);}At+=W+5;
    }
}
void MapScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;const auto& S=G.S;const auto& L=G.Here();
    Above.W=UI.W;Above.H=UI.H;P.Tab=FMath::Clamp(P.Tab,0,int(Looks)-1);Above.Tab=P.Tab;Look(G,L);
    const double Fade_=UI.Opacity;UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    UI.Mask(6,0,0,UI.W,118,0x0d2230,.18);
    const double Low=UI.H-22,Left=22,CardW=412,CardH=86,IslesW=286,IslesH=104;
    auto Panels=[&]{return UI.My<84||(UI.My>Low-CardH&&UI.Mx<Left+CardW)||(UI.My>Low-IslesH-58&&UI.Mx>UI.W-22-IslesW);};
    if(P.Tab==Loud)
    {
        const double Beat=P.Subtle?.36:.34+.05*FMath::Sin(P.T*3.);for(const auto& Cell:Survey.Red)GroundTile(UI,L.Id,Cell,0xff3b48,Beat*Fade_);
        for(const auto& Pair:Survey.Heard){FVector2D A,B;if(!ToScreen(UI,L.Id,Pt(Pair.Value),160,A)||!ToScreen(UI,L.Id,Pt(Pair.Key),160,B))continue;const int Dots=FMath::Max(3,int(FVector2D::Distance(A,B)/11));for(int I=1;I<Dots;++I){const auto V=FMath::Lerp(A,B,FMath::Frac(double(I)/Dots+(P.Subtle?0:P.T*.35/Dots*3)));UI.Dot(V.X,V.Y,2.6,White,.9*Fade_);}}
    }
    // Buildings can be pressed wherever they show. The nearest one wins.
    TArray<const FTIPlace*> Order;for(const auto& B:L.Places)if(!IsRoad(B.Kind)&&B.Kind!=Fence&&B.Kind!=Lamp)Order.Add(&B);Order.StableSort([](const FTIPlace& A,const FTIPlace& B){return A.Cell.X>B.Cell.X;});
    int Under=0;const FBox2D Glass(FVector2D::ZeroVector,FVector2D(UI.W,UI.H));
    for(const auto* B:Order){auto Box=BodyOf(UI,L.Id,*B);if(!Box.bIsValid||Box.Max.X<0||Box.Min.X>UI.W||Box.Max.Y<0||Box.Min.Y>UI.H)continue;Box=Box.Overlap(Glass);if(UI.Hit(Box.Min.X,Box.Min.Y,Box.GetSize().X,Box.GetSize().Y,TEXT("Inspect"),B->Id,Sells(B->Kind)&&!B->Owner?1:0)&&!Panels())Under=B->Id;}
    // Signs, the important ones first. Where there is no room a dot has to do.
    TArray<FPlaced> Signs;TArray<FBox2D> Taken;
    for(const auto& Pin:Survey.Pins[P.Tab])
    {
        const auto* B=Pin.Place?L.ById(Pin.Place):nullptr;FVector2D Foot;if(!ToScreen(UI,L.Id,Pin.At,B?Roof(*B):40,Foot)||Foot.X<-60||Foot.X>UI.W+60||Foot.Y<60||Foot.Y>UI.H+60)continue;
        const double W=PinWide(UI,Pin),H=30;FPlaced Q{&Pin,Foot,FBox2D(ForceInit)};bool Free=false;
        if(Pin.Node>=0){Q.Box=FBox2D(Foot-FVector2D(13,13),Foot+FVector2D(13,13));Free=true;}
        else if(!Pin.Quiet)for(int Step=0;Step<9&&!Free;++Step)
        {
            const double Up=16+(Step/3)*34,Side=(Step%3==1?-1:Step%3==2?1:0)*W*.42;FVector2D A(Foot.X-W*.5+Side,Foot.Y-Up-H);if(A.Y<84)A.Y=Foot.Y+22+(Step/3)*34; // under the roof where the bar is in the way
            Q.Box=FBox2D(A,A+FVector2D(W,H));
            Free=true;const FBox2D Grown=Q.Box.ExpandBy(FVector2D(1.5,1.5));for(const auto& Other:Taken)if(Other.Intersect(Grown)){Free=false;break;}
        }
        if(!Free){Q.Small=true;Q.Box=FBox2D(Foot-FVector2D(8,8),Foot+FVector2D(8,8));}Taken.Add(Q.Box);Signs.Add(Q);
    }
    Signs.StableSort([](const FPlaced& A,const FPlaced& B){return A.Foot.Y<B.Foot.Y;});
    UI.Opacity=Fade_;for(const auto& Q:Signs)DrawStem(UI,Q);
    for(int I=0;I<Signs.Num();++I)
    {
        const auto& Q=Signs[I];const auto& Pin=*Q.Pin;const FBox2D Touch=Q.Box.Overlap(Glass);if(!Touch.bIsValid)continue;const FVector2D Size=Touch.GetSize(),Corner=Touch.Min;const auto* B=Pin.Place?L.ById(Pin.Place):nullptr;double Over=0;
        if(Pin.Node>=0){const int K=L.Nodes[Pin.Node].Kind;Over=UI.Hover(Corner.X,Corner.Y,Size.X,Size.Y,TEXT("GoTo"),Pin.Node,2,K==Pool?TEXT("钓鱼"):K==TidePool?TEXT("赶海"):TEXT("前往"));}
        else if(B)
        {
            const bool On=UI.Hit(Corner.X,Corner.Y,Size.X,Size.Y,TEXT("Inspect"),B->Id,Sells(B->Kind)&&!B->Owner?1:0)&&!Panels();if(On)Under=B->Id;Over=Under==B->Id;
        }
        DrawPin(UI,Q,Over);
    }
    if(P.Tab==Folk)Faces(UI,G,L);
    // The boss
    if(FVector2D V;ToScreen(UI,L.Id,S.Player,190,V))
    {
        const double Bob=P.Subtle?0:FMath::Abs(FMath::Sin(P.T*2.6))*5,Y=V.Y-32-Bob;
        for(int I=0;I<10;++I)UI.Rect(V.X-10+I,Y+20+I,20-I*2,1.5,Sea);UI.Shade(V.X-25,Y-25,50,50,25,.3);UI.Dot(V.X,Y,25,Sea);UI.Dot(V.X,Y,21.5,Leaf);UI.Face(100,V.X,Y,43);
        UI.Hit(V.X-25,Y-25,50,50,NAME_None,0,0,TEXT("你"));
    }
    // What the pointer is on
    if(Under!=Above.Over){Above.Over=Under;Above.Since=P.T;}
    if(const auto* B=Under&&P.Tab!=Folk?L.ById(Under):nullptr)
    {
        UI.Opacity=1;LotFrame(UI,L.Id,B->Cell,P.T-Above.Since+.1,FMath::Clamp(9000./Above.Zoom,.62,1.));FVector2D Foot;double Peak=1e9;for(const auto& Q:Signs)if(Q.Pin->Place==B->Id&&!Q.Small)Peak=Q.Box.Min.Y+18;
        if(ToScreen(UI,L.Id,Spot(*B),Roof(*B),Foot)){Foot.Y=FMath::Min(Foot.Y,Peak);Tag(UI,G,L,*B,Foot,P.T-Above.Since,86,Low-CardH-8);}UI.Opacity=Fade_;
    }
    // Clock and money, filters, close
    TimePlate(UI);Bar(UI,486,UI.W-80);
    {const double X=UI.W-22-54,Over=UI.Hover(X,20,54,54,TEXT("Back"),0,0,TEXT("关闭   Esc"));UI.Shade(X,20,54,54,20,.2);UI.Round(X,20,54,54,20,Fresh,.97);UI.Round(X+6,26,42,42,16,Soft,.4+.6*Over);Cross(UI,X+27,47,7+Over,3,Muted);}
    // The headline
    {
        FArrive In(UI,1,UI.PageSince);const auto& News=Survey.News[P.Tab];const double X=Left,Y=Low-CardH;UI.Shade(X,Y,CardW,CardH,22,.22);UI.Round(X,Y,CardW,CardH,22,Fresh,.98);UI.Hit(X,Y,CardW,CardH,NAME_None);
        UI.Round(X+12,Y+12,62,62,18,Ice);UI.Icon(News.Icon,X+43,Y+43,48);const bool Go=!News.Fix.Id.IsNone();const double Bw=Go?UI.Len(News.Fix.Label,16,0,true)+34:0;
        UI.Txt(News.Big,X+88,Y+31,20,Ink,0,CardW-104-Bw,1,true);UI.Txt(News.Text,X+88,Y+58,14.5,Muted,0,CardW-104-Bw);
        if(Go)UI.Button(X+CardW-Bw-14,Y+22,Bw,42,News.Fix.Label,News.Fix.Id,News.Fix.A,News.Fix.B,Primary);
    }
    // Nearer, further, and the other islands
    {
        FArrive In(UI,2,UI.PageSince);const double X=UI.W-22-IslesW,Y=Low-IslesH;UI.Shade(X,Y,IslesW,IslesH,22,.22);UI.Round(X,Y,IslesW,IslesH,22,Fresh,.98);UI.Hit(X,Y,IslesW,IslesH,NAME_None);const double Cell=(IslesW-16)/Islands;
        for(int I=0;I<Islands;++I)
        {
            const bool Here=I==S.Local;const double A=X+8+I*Cell,Over=UI.Hover(A,Y+8,Cell-4,IslesH-16,TEXT("SeaTo"),I,0,Here?TEXT("物流"):S.Lands[I].Owned?TEXT("前往"):TEXT("未开发"));
            UI.Round(A,Y+8,Cell-4,IslesH-16,16,Here?Leaf:Soft,Here?1.:.35+.65*Over);DrawIsle(UI,I,A+Cell*.5-2,Y+42-Over*2,78+Over*4,S.Lands[I].Owned?1.:.45);UI.Txt(Isle[I],A+Cell*.5-2,Y+82,14,Here?Pine:Ink,1,0,1,true);
        }
        const double Zy=Y-52;UI.Shade(UI.W-22-92,Zy,92,44,18,.2);UI.Round(UI.W-22-92,Zy,92,44,18,Fresh,.97);UI.Hit(UI.W-22-92,Zy,92,44,NAME_None);
        for(int I=0;I<2;++I){const double A=UI.W-22-92+5+I*42;const bool Able=I?Above.Zoom>Near*1.02:Above.Zoom<Far*.98;UI.Button(A,Zy+5,40,34,I?TEXT("+"):TEXT("−"),TEXT("Nearer"),I?1:-1,0,OnLight,-1,Able,I?TEXT("放大"):TEXT("缩小"));}
    }
}
}
namespace Harbor
{
bool AtlasPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Map)return false;
    MapScreen(UI);return true;
}
bool AtlasCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    (void)B;
    if(Id==TEXT("SeaTo")){P.To=FMath::Clamp(A,0,int(Tide::Islands)-1);P.Show(EPage::Customs);return true;}
    if(P.Page!=EPage::Map)return false;
    if(Id==TEXT("Nearer")){ZoomBy(P,A*2,Above.At);return true;}
    return false;
}
bool BackToMap(AIslandCaptain& P)
{
    if(!Above.Return||(P.Page!=EPage::Project&&P.Page!=EPage::Person)||Above.Island!=P.Game.S.Local)return false;
    Above.Return=false;P.Show(EPage::Map,0,Above.Tab);return true;
}
void AtlasTick(AIslandCaptain& P,double Dt)
{
    const bool Beside_=P.Page==EPage::Project||P.Page==EPage::Person;
    if(P.Page!=EPage::Map)
    {
        // Straight from the map to a building or a person: going back leads here, and the view is still where it was.
        if(Above.Here&&Beside_)Above.Return=true;
        Above.Here=false;Above.Drag=0;if(!Beside_)Above.Return=Above.Open=false;
        return;
    }
    Above.Here=true;Above.Return=false;
    if(!Above.Open||Above.Epoch!=P.Epoch||Above.Island!=P.Game.S.Local){Above.Open=true;Fit(P);}
    if((P.Testing||P.Demo)&&!P.Lensing.Keys)return;
    auto* PC=P.GetWorld()->GetFirstPlayerController();auto* UI=PC?Cast<AHarborHUD>(PC->GetHUD()):nullptr;if(!UI)return;
    auto Hold=[&](FKey A,FKey B){return double(PC->IsInputKeyDown(A)||PC->IsInputKeyDown(B));};
    const FVector2D Walk(Hold(EKeys::W,EKeys::Up)-Hold(EKeys::S,EKeys::Down),Hold(EKeys::D,EKeys::Right)-Hold(EKeys::A,EKeys::Left));
    if(!Walk.IsZero()){Above.At+=Walk*(Dt*Above.Zoom*.0011);Keep(P);}
    if(const int Wheel=int(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))-int(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown));Wheel)ZoomBy(P,Wheel,P.MouseOK?P.Point:Above.At);
    if(PC->WasInputKeyJustPressed(EKeys::X)&&P.T-UI->PageSince>.2){P.Back();return;}
    const double Tile=FMath::Max(1.,PerTile()*UI->Sc),Rise=FMath::Sin(FMath::DegreesToRadians(-Slope));
    if(!Above.Drag&&P.MouseOK)
    {
        const bool Left=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton),Middle=PC->WasInputKeyJustPressed(EKeys::MiddleMouseButton);
        const FVector2D At=P.Cursor/UI->Sc;const bool Something=UI->Hits.ContainsByPredicate([&](const auto& Hit){return Hit.Inside(At.X,At.Y);});
        if(Middle||(Left&&!Something)){Above.Drag=Middle?2:1;Above.Moved=false;Above.From=Above.Last=P.Cursor;}
    }
    if(!Above.Drag)return;
    if(PC->IsInputKeyDown(Above.Drag==1?EKeys::LeftMouseButton:EKeys::MiddleMouseButton))
    {
        if(FVector2D::Distance(P.Cursor,Above.From)>7)Above.Moved=true;
        if(Above.Moved){const FVector2D D=P.Cursor-Above.Last;Above.At+=FVector2D(D.Y/(Tile*Rise),-D.X/Tile);Keep(P);}
        Above.Last=P.Cursor;return;
    }
    // Let go without having moved: walk there
    const bool Walked=Above.Drag==1&&!Above.Moved;Above.Drag=0;
    if(!Walked||Tide::Coast(P.Game.S.Local,P.Point)<.4)return;
    const FIntPoint To=Tide::Cell(P.Point);if(Tide::FMap::Inside(To))P.Command(TEXT("GoTo"),(To.X+32)*64+To.Y+32,3);
}
void AtlasCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom)
{
    if(!Above.Open||Above.Epoch!=P.Epoch||Above.Island!=P.Game.S.Local)Fit(P);
    Target=Above.At;Yaw=0;Pitch=Slope;Zoom=Above.Zoom;
}
}
