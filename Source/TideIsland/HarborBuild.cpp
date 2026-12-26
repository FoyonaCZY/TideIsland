#include "HarborBuild.h"
#include "IslandHomes.h"
#include "IslandEconomics.h"
#include "IslandSea.h"
#include "HarborKit.h"
#include "IslandTreasury.h"
#include "HarborGuide.h"
#include "IslandGuide.h"
#include "HarborTerms.h"
#include "HarborHUD.h"
#include "HarborShops.h"
#include "IslandShops.h"
#include "IslandTown.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
struct FShelf {const TCHAR* Name;int Icon;TArray<int> Kinds;};
const TArray<FShelf>& Shelves()
{
    using namespace Tide;
    static const TArray<FShelf> List={
        {TEXT("交通"),Boat,{Road,Lamp,Stop,GasStation,EbikeDock,Station,CargoPort,CruisePier,Airport,ControlTower,Beacon,BoxYard}},
        {TEXT("水电"),Bolt,{Well,Diesel,Wind,Solar,Desal,Recycle,Sewage,Mast,CableStation,Toilet}},
        {TEXT("住宅"),Cottage,{Home,Apt,Social,HighRise,Villa}},
        {TEXT("商业"),Shopfront,{Bazaar,Market,Bakery,Cafe,JuiceBar,Kitchen,Barbecue,GiftShop,Vending,Mall,BankHouse,Offices,ParcelStation}},
        {TEXT("农渔"),Harbor::Shoot,{CoconutGrove,Farm,CaneField,Fishery,Coop,Ranch,Orchard,Hive,VanillaFarm,PearlFarm,Greenhouse}},
        {TEXT("工业"),Crate,{OilMill,SugarMill,FishCannery,Cannery,Mill,Creamery,Loom,Workshop,Bottler,CementWorks,Shipyard,Phosphate,DataCentre,LaunchPad,Warehouse}},
        {TEXT("公共"),Recruit,{School,Clinic,Police,FireHouse,Assembly,PostOffice,TvStation,College,Hospital,Stadium,NationalMuseum,Park,Court,Capitol,CentralBank,Embassy,Patrol}},
        {TEXT("旅游"),Bed,{Inn,Camp,Beach,Overwater,DiveShop,SurfShop,Hotel,Museum,Cinema,Casino,Pier,Ferris}},
        {TEXT("海岸"),Swim,{SeaWall,Mangrove,Landfill}},
        {TEXT("装饰"),Harbor::Tree,{Garden,Grove,Fence,PhotoSign,Fountain,Duck,Statue,FlagPole}},
        {TEXT("分区"),Foldout,{}}};
    return List;
}
constexpr int LandShelf=10;
enum EView : int { ViewAuto, ViewStreets, ViewNoise, ViewCombos, ViewNone };
constexpr double CardW=118,CardH=126,CardGap=8;
struct FBuildView
{
    int Shelf=0,Look=ViewAuto,Plan=-1;
    double Show=0,Aim=0,In=0;
    uint64 Frame=0;
    // Lots where the building in hand would complete a combo. Worked out once per change.
    int HintKind=-1,HintRevision=-1,HintIsland=-1;TArray<FIntPoint> Hints;
} BuildView;

struct FGround
{
    AHarborHUD& UI;int Island;
    bool At(FVector2D Where,double Height,FVector2D& Out)const
    {
        const FVector P=UI.Surface()->Project(Tide::WorldAt(Island,Where,Height),false);
        Out=FVector2D(P.X,P.Y)/UI.Sc;return P.Z>0;
    }
    void Tile(FIntPoint Cell,uint32 Paint,double Alpha,double Inset=.04)const
    {
        const FVector2D M=Tide::Pt(Cell);const double R=.5-Inset;FVector2D V[4];
        if(!At(M+FVector2D(-R,-R),9,V[0])||!At(M+FVector2D(R,-R),9,V[1])||!At(M+FVector2D(R,R),9,V[2])||!At(M+FVector2D(-R,R),9,V[3]))return;
        if(FMath::Max(V[0].X,V[2].X)<0||FMath::Min(V[0].X,V[2].X)>UI.W||FMath::Max(V[1].Y,V[3].Y)<-60||FMath::Min(V[1].Y,V[3].Y)>UI.H+60)return;
        const FLinearColor Tint=FLinearColor(FColor((Paint>>16)&255,(Paint>>8)&255,Paint&255,uint8(255*Alpha*UI.Opacity)));
        for(int I=0;I<2;++I)
        {
            FCanvasTriangleItem Item(V[0]*UI.Sc,V[1+I]*UI.Sc,V[2+I]*UI.Sc,GWhiteTexture);
            Item.SetColor(Tint);Item.BlendMode=SE_BLEND_Translucent;UI.Surface()->DrawItem(Item);
        }
    }
};
uint32 Blend(uint32 A,uint32 B,double T)
{
    uint32 Out=0;
    for(int Shift:{16,8,0}){const double X=(A>>Shift)&255,Y=(B>>Shift)&255;Out|=uint32(FMath::RoundToInt(FMath::Lerp(X,Y,FMath::Clamp(T,0.,1.))))<<Shift;}
    return Out;
}
uint32 HeatPaint(double T){return T<.5?Blend(0xffe9b8,0xffa63d,T*2):Blend(0xffa63d,0xd9421a,T*2-1);}
void Plate(AHarborHUD& UI,double X,double Y,double W,double H,double R,double Alpha=.97){UI.Shade(X,Y,W,H,R,.22);UI.Round(X,Y,W,H,R,Fresh,Alpha);UI.Hit(X,Y,W,H,NAME_None);}

// ---- colours over the ground
void GroundView(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;const auto& L=G.Here();
    const FGround Land{UI,L.Id};
    const bool Tool=P.Planning()&&!P.Remove&&P.Zone<0;
    const int Kind=Tool?P.Plan:-1;
    int Look=BuildView.Look;
    const bool Lodge=Kind==Tide::Inn||Kind==Tide::Camp||Kind==Tide::Hotel;
    if(Look==ViewAuto)Look=!Tool?ViewNone:Tide::Noisy(Kind)&&!Tide::Sells(Kind)||Lodge?ViewNoise:Tide::Sells(Kind)||Kind==Tide::PhotoSign||Kind==Tide::Toilet||Kind==Tide::Vending?ViewStreets:ViewNone;
    if(Look==ViewStreets)
    {
        int Most=12;
        for(int I=0;I<Tide::FMap::Size;++I)if(L.Traffic.IsValidIndex(I)||L.Steps.IsValidIndex(I))Most=FMath::Max(Most,Tide::Footfall(G,L,Tide::FMap::Coords(I)));
        for(const auto& B:L.Places)if(Tide::IsRoad(B.Kind)&&!B.Hours)
        {
            const int Count=Tide::Footfall(G,L,B.Cell);
            if(Count>0){const double T=FMath::Sqrt(double(Count)/Most);Land.Tile(B.Cell,HeatPaint(T),.34+.36*T,.10);}
        }
    }
    if(Look==ViewNoise)
    {
        TSet<FIntPoint> Loud;
        auto Spread=[&](FIntPoint At){for(int X=-4;X<=4;++X)for(int Y=-4;Y<=4;++Y)if(FMath::Abs(X)+FMath::Abs(Y)<=4)Loud.Add(At+FIntPoint(X,Y));};
        for(const auto& B:L.Places)if(Tide::Noisy(B.Kind))Spread(B.Cell);
        const bool Adding=Tool&&Tide::Noisy(Kind)&&P.MouseOK&&!UI.Over();
        for(const FIntPoint Cell:Loud)if(Tide::FMap::Inside(Cell)&&Tide::Coast(L.Id,Tide::Pt(Cell))>.6)Land.Tile(Cell,0xe5484d,.24,.0);
        if(Adding)
        {
            Loud.Reset();Spread(Tide::Cell(P.Point));
            for(const FIntPoint Cell:Loud)if(Tide::FMap::Inside(Cell)&&Tide::Coast(L.Id,Tide::Pt(Cell))>.6)Land.Tile(Cell,0xffb020,.26,.0);
        }
    }
    // Where the next very high tide comes to, for whoever is about to build against it
    if(Kind==Tide::SeaWall||Kind==Tide::Mangrove)
    {
        const double Level=Tide::FloodLevel(G,Tide::NextKingTide(G.S.Day)),Tone0=P.Subtle?.36:.36+.07*FMath::Sin(P.T*2.2);
        for(int I=0;I<Tide::FMap::Size;++I){const FIntPoint Cell=Tide::FMap::Coords(I);if(Tide::Floods(G,L,Cell,Level))Land.Tile(Cell,L.At(Cell)&&!Tide::IsRoad(L.At(Cell)->Kind)?0x1f62c4:0x46a6e8,Tone0,.0);}
    }
    // Lots that would complete a combo, for the building in hand
    if(Tool&&!P.Carry&&(BuildView.Look==ViewAuto||BuildView.Look==ViewCombos))
    {
        if(BuildView.HintKind!=Kind||BuildView.HintRevision!=G.Revision||BuildView.HintIsland!=L.Id)
        {
            BuildView.HintKind=Kind;BuildView.HintRevision=G.Revision;BuildView.HintIsland=L.Id;BuildView.Hints.Reset();
            const int Have=Tide::CombosIn(L);
            for(int I=0;I<Tide::FMap::Size;++I)
            {
                const FIntPoint Cell=Tide::FMap::Coords(I);
                if(!Tide::FMap::Inside(Cell)||L.At(Cell)||Tide::Coast(L.Id,Tide::Pt(Cell))<.65)continue;
                if((Tide::CombosAt(L,Kind,Cell)&~Have)&&G.Quote(Kind,Cell,true).Valid())BuildView.Hints.Add(Cell);
            }
        }
        const double Beat=P.Subtle?.30:.26+.08*FMath::Sin(P.T*3.2);
        for(const FIntPoint Cell:BuildView.Hints)Land.Tile(Cell,0x14b8a6,Beat,.10);
    }
    if(Look==ViewCombos)
    {
        for(int Combo=0;Combo<Tide::CountCombos;++Combo)
        {
            FVector2D Sum=FVector2D::ZeroVector;int Count=0;
            for(const auto& B:L.Places)if(B.Combo&1<<Combo){Sum+=Tide::Pt(B.Cell);++Count;Land.Tile(B.Cell,0x14b8a6,.42,.02);}
            FVector2D V;if(!Count||!Land.At(Sum/Count,330,V))continue;
            const FString Name=Tide::Combos[Combo].Name;const double Wide=UI.Len(Name,16,0,true)+44;
            UI.Shade(V.X-Wide*.5,V.Y-17,Wide,34,17,.2);UI.Round(V.X-Wide*.5,V.Y-17,Wide,34,17,0x0d9f92);
            UI.Icon(Layers,V.X-Wide*.5+20,V.Y,24);UI.Txt(Name,V.X-Wide*.5+35,V.Y,16,White,0,0,1,true);
        }
    }
}
// ---- facts about a building kind
int SellsRow(AHarborHUD& UI,int Kind,double X,double Y,double Width)
{
    TArray<int> Items;for(int I=0;;++I){const int Product=Tide::ShopKindProducts(Kind,I);if(Product<0)break;Items.Add(Product);}
    if(Items.IsEmpty())return 0;
    const int Fit=FMath::Min(Items.Num(),6);const double Cell=Width/6;
    for(int I=0;I<Fit;++I)
    {
        UI.Round(X+I*Cell,Y,Cell-6,Cell-6,11,Soft);UI.Product(Items[I],X+I*Cell+(Cell-6)*.5,Y+(Cell-6)*.5,Cell-12);
        UI.Hit(X+I*Cell,Y,Cell-6,Cell-6,NAME_None,0,0,FString(Tide::Products[Items[I]].Label)+TEXT("   ")+N(Tide::Products[Items[I]].Price));
    }
    return Items.Num();
}
struct FNote {int Icon;FString Text;int Mood;}; // -1 bad, 0 plain, 1 good
TArray<FNote> LotNotes(const FSim& G,int Kind,FIntPoint Cell,const Tide::FQuote& Quote,int Moving)
{
    TArray<FNote> Out;const auto& L=G.Here();
    if(Tide::Sells(Kind)||Kind==Tide::Vending||Kind==Tide::PhotoSign||Kind==Tide::Toilet)
    {
        const int Pass=Tide::Passers(G,L,Cell);
        bool Any=false;for(int V:L.Traffic)if(V){Any=true;break;}
        if(!Any)for(int V:L.Steps)if(V){Any=true;break;}
        if(Any)Out.Add({Friends,TEXT("人流 ")+N(Pass),Pass>=30?1:Pass<6?-1:0});
    }
    if(!Moving&&Quote.Link<0&&Quote.Price)Out.Add({Harbor::Pin,TEXT("未接道路 +10%"),-1});
    TArray<int> Lacks;const int Mask=Tide::CombosAt(L,Kind,Cell);
    for(int Combo=0;Combo<Tide::CountCombos;++Combo)
    {
        if(Mask&1<<Combo){Out.Add({Layers,FString(Tide::Combos[Combo].Name),1});continue;}
        if(Out.Num()<5&&Tide::ComboLacks(L,Combo,Kind,Cell,Lacks)==1)Out.Add({Layers,FString::Printf(TEXT("%s  缺%s"),Tide::Combos[Combo].Name,Tide::Plans[Lacks[0]].Label),0});
    }
    const auto Upset=Tide::Disturbed(L,Kind,Cell);
    if(Upset.Num())
    {
        const auto* First=L.ById(Upset[0]);
        if(Tide::Noisy(Kind))Out.Add({Angry,Upset.Num()>1?FString::Printf(TEXT("噪音影响 %d 家"),Upset.Num()):FString::Printf(TEXT("噪音影响%s"),Tide::Plans[First->Kind].Label),-1});
        else Out.Add({Angry,FString(Tide::Plans[First->Kind].Label)+TEXT("噪音"),-1});
    }
    if(!Moving)
    {
        FTIPlace Fake;Fake.Kind=Kind;Fake.Level=1;
        const int Use=FSim::PowerUse(Fake),Spare=L.Power-L.Demand-Use;
        if(Use&&Spare<0)Out.Add({Bolt,FString::Printf(TEXT("缺电 %d"),-Spare),-1});
        if(Quote.Zone&&Quote.Price&&Quote.Price<Tide::Plans[Kind].Cost*9/10)Out.Add({Foldout,TEXT("分区 −15%"),1});
    }
    return Out;
}
// Would a click on this name a lot for others, rather than spend the treasury?
bool ForOthers(const AIslandCaptain& P,int Kind){return P.Let&&P.Carry<=0&&Tide::Leasable(Kind);}
// Days until somebody else would have the money back, worked out once a day for every kind
struct FPay {double Days=999;int Cost=0;bool Here=false;};
// Somewhere ordinary on the island, or on the very lot under the pointer
FPay PayOf(const AHarborHUD& UI,int Kind)
{
    const auto& P=*UI.Captain;const auto& G=P.Game;
    if(P.MouseOK&&!UI.Over()&&P.Planning()&&P.Plan==Kind&&P.Letting()&&!P.Granting()&&!P.Remove&&P.Zone<0&&P.Carry<=0)
    {
        static uint32 Lot=0;static FPay There;const FIntPoint Cell=Tide::Cell(P.Point);
        if(const uint32 Now=HashCombine(HashCombine(HashCombine(GetTypeHash(Cell),Kind*4+(P.Rotate&3)),GetTypeHash(G.S.Day)),GetTypeHash(G.S.Local*4096+G.Here().Places.Num()))|1u;Now!=Lot)
        {
            Lot=Now;const auto R=Tide::Prospect(G,G.Here(),Kind,Cell);There={R.Days(),R.Cost,G.Quote(Kind,Cell,true,P.Rotate&3,0).Valid()};
        }
        if(There.Here)return There;
    }
    static TMap<int,FPay> Known;static uint32 Key=0;const auto& L=G.Here();if(const uint32 Now=HashCombine(HashCombine(GetTypeHash(G.S.Day),GetTypeHash(G.S.Seed)),GetTypeHash(L.Id*4096+L.Places.Num()))|1u;Now!=Key){Key=Now;Known.Reset();}
    if(const auto* Pay=Known.Find(Kind))return *Pay;
    const auto R=Tide::Prospect(G,L,Kind,Tide::IsHome(Kind)?Tide::UsualLot(L):L.Dock+FIntPoint(6,0));return Known.Add(Kind,{R.Days(),R.Cost,false});
}
FString PayBack(const FPay& Pay){const double Days=Pay.Days;return Days>=900?FString(TEXT("预计亏本")):(Pay.Here?TEXT("回本 "):TEXT("回本约 "))+N(FMath::RoundToInt32(Days))+TEXT(" 天");}
void FactCard(AHarborHUD& UI,int Kind)
{
    auto& P=*UI.Captain;auto& G=P.Game;const auto& L=G.Here();const auto& B=Tide::Plans[Kind];
    const double X=UI.W-22-306,Y=20,W=306;
    const int Need=G.Locked(Kind);const auto Price0=Tide::CostOf(G,Kind,B.Cost);
    const auto Info=UI.Wrapped(B.Info,15.5,W-36,4);
    const bool Shop=Tide::ShopKindProducts(Kind,0)>=0;
    const FIntPoint Cell=Tide::Cell(P.Point);
    const bool Placing=P.Planning()&&P.Plan==Kind&&P.MouseOK&&!UI.Over();
    const auto Quote=G.Quote(Kind,Cell,P.Carry>0,P.Rotate&3,P.Carry);
    TArray<FNote> Notes;if(Placing&&Quote.Valid())Notes=LotNotes(G,Kind,Cell,Quote,P.Carry);
    const double SellTop=134+Info.Num()*22.,FactTop=SellTop+(Shop?58:0),LookTop=FactTop+(P.Carry?0:66),NoteTop=LookTop+(Tide::OpenTile(Kind)?0:66);
    const double Tall=NoteTop+(Notes.Num()?Notes.Num()*31.+16:4);
    Plate(UI,X,Y,W,Tall,22);
    UI.Round(X+14,Y+14,102,102,18,0xe3f3f5);UI.Drawing(Kind,X+65,Y+64,104,1,1);
    UI.Txt(B.Label,X+130,Y+36,22,Ink,0,162,1,true);
    const int Built=L.Built(Kind);
    UI.Txt(P.Carry?FString(TEXT("搬迁")):Need?FString::Printf(TEXT("目标 %d 解锁"),Need):ForOthers(P,Kind)?FString():Built?FString::Printf(TEXT("已有 %d"),Built):FString(),X+130,Y+63,15,Need?Amber:Muted,0,162);
    if(ForOthers(P,Kind))
    {
        // What it costs, who pays, and how soon they would have it back
        const auto Pay=PayOf(UI,Kind);const bool Bad=Pay.Days>Tide::Patience(G,L,Kind)*1.25;
        UI.Icon(Coin,X+142,Y+66,25);const double Q=UI.Txt(Tens(Pay.Cost),X+159,Y+66.5,18.5,Ink,0,90,1,true);UI.Txt(TEXT("投资人付"),X+166+Q,Y+67,14,Muted,0,X+W-X-172-Q);
        UI.Icon(Handshake,X+142,Y+96,25);UI.Txt(PayBack(Pay),X+159,Y+96.5,17,Bad?Brick:Pine,0,134,1,true);
    }
    else if(!P.Carry&&Price0.Dollars)
    {
        /* Both are paid, each out of its own purse */
        UI.Icon(Coin,X+142,Y+86,23);const double Q=UI.Txt(TEXT("国库"),X+159,Y+86.5,14.5,Muted);UI.Txt(Tens(Price0.Yuan),X+167+Q,Y+86.5,17.5,G.S.Wallet<Price0.Yuan?Red:Amber,0,W-185-Q,1,true);
        UI.Icon(Dollar,X+142,Y+110,23);const double R=UI.Txt(TEXT("外汇"),X+159,Y+110.5,14.5,Muted);UI.Txt(TEXT("$")+N(Price0.Dollars*10),X+167+R,Y+110.5,17.5,G.S.Treasury.Reserves<Price0.Dollars?Red:Pine,0,W-185-R,1,true);
    }
    else {UI.Icon(Coin,X+142,Y+93,25);UI.Txt(P.Carry?Tens(G.MovingFee(*L.ById(P.Carry))):Tens(Price0.Yuan),X+159,Y+93.5,18.5,G.S.Wallet<Price0.Yuan&&!P.Carry?Red:Amber,0,134,1,true);}
    for(int I=0;I<Info.Num();++I)UI.Txt(Info[I],X+18,Y+140+I*22,15.5,Muted,0,W-36);
    if(Shop)SellsRow(UI,Kind,X+18,Y+SellTop+6,W-30);
    if(!P.Carry)
    {
        const int Icons_[]={Clock,Friends,Receipt};
        const FString Texts[]={N(B.Hours)+TEXT(" 小时"),N(B.Jobs),Tens(B.Upkeep)};
        const TCHAR* Help[]={TEXT("工期"),TEXT("员工"),TEXT("每日维护费")};
        for(int I=0;I<3;++I)
        {
            const double A=X+14+I*94;UI.Round(A,Y+FactTop+4,90,50,13,Soft);UI.Hit(A,Y+FactTop+4,90,50,NAME_None,0,0,Help[I]);
            UI.Icon(Icons_[I],A+45,Y+FactTop+20,23);UI.Txt(Texts[I],A+45,Y+FactTop+42,14,Ink,1,82,1,true);
        }
    }
    if(!Tide::OpenTile(Kind))
    {
        static const uint32 Walls[]={0xfbfbf8,0xff9d86,0xb5bcc0,0xc99a68,0xb65a48};
        for(int I=0;I<Tide::CountStyles;++I)
        {
            const double A=X+18+I*55,Over=UI.Hover(A,Y+LookTop+2,50,50,TEXT("StyleTo"),0,I);
            const bool On=P.Style==I;
            if(On)UI.Round(A-1,Y+LookTop+1,52,52,14,Sea);
            UI.Round(A+1.5,Y+LookTop+3.5,47,47,12,Blend(Soft,Leaf,Over));
            UI.Round(A+13,Y+LookTop+9,24,20,6,0xc6d0d6);UI.Round(A+14,Y+LookTop+10,22,18,5,Walls[I]);
            UI.Txt(Tide::Styles[I],A+25,Y+LookTop+40,12.5,On?0x0b7d73:Muted,1,44,1,On);
        }
    }
    if(Notes.Num())UI.Rect(X+18,Y+NoteTop+1,W-36,1,Rule);
    for(int I=0;I<Notes.Num();++I)
    {
        const double U=Y+NoteTop+24+I*31;
        UI.Icon(Notes[I].Icon,X+31,U,25);
        UI.Txt(Notes[I].Text,X+50,U,15.5,Notes[I].Mood>0?0x0b7d73:Notes[I].Mood<0?Red:Ink,0,W-68,1,Notes[I].Mood!=0);
    }
}
// ---- the building that was clicked
void ChosenBar(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;const auto* B=G.Here().ById(P.Chosen);
    if(!B){P.Chosen=0;return;}
    const FGround Land{UI,G.Here().Id};FVector2D V;
    if(!Land.At(Tide::Pt(B->Cell),0,V))return;
    const bool Fixed=B->Kind==Tide::Hall||B->Owner,Open=Tide::OpenTile(B->Kind);
    const int Fee=G.UpgradeCost(*B).Yuan;
    struct FDo {int Icon;FString Name,Under;FName Id;int A,B;bool Able;};
    TArray<FDo> Do;
    if(!Tide::IsRoad(B->Kind))Do.Add({Eye,TEXT("详情"),FString(),TEXT("Inspect"),B->Id,0,true});
    if(!Fixed&&!Open)Do.Add({Harbor::Forward,B->Level>=3?TEXT("满级"):TEXT("升级"),B->Level>=3?FString():Tens(Fee),TEXT("Upgrade"),B->Id,0,B->Level<3&&!B->Hours&&G.S.Wallet>=Fee});
    if(!Fixed&&!Tide::IsRoad(B->Kind))Do.Add({Arrows,TEXT("搬迁"),Tens(G.MovingFee(*B)),TEXT("Carry"),B->Id,0,!B->Hours});
    if(B->Kind!=Tide::Hall)Do.Add({Dropper,TEXT("吸取"),FString(),TEXT("Sample"),B->Id,0,!G.Locked(B->Kind)});
    if(!Fixed)Do.Add({Dozer,TEXT("拆除"),TEXT("+")+Tens(G.Refund(*B)),TEXT("Demolish"),B->Id,0,!B->Protected});
    const double Wide=FMath::Max(190.,Do.Num()*78.+16),Tall=118;
    const double X=FMath::Clamp(V.X-Wide*.5,16.,UI.W-Wide-16.),Y=FMath::Clamp(V.Y-Tall-124.,84.,UI.H-390.);
    Plate(UI,X,Y,Wide,Tall,20);
    UI.Txt(Tide::Plans[B->Kind].Label,X+18,Y+22,17,Ink,0,Wide-110,1,true);
    UI.Txt(B->Hours?N(B->Hours)+TEXT(" 小时"):Fixed?FString(TEXT("私有")):Open?FString():TEXT("等级 ")+N(B->Level),X+Wide-18,Y+22,14.5,Muted,2);
    for(int I=0;I<Do.Num();++I)
    {
        const double A=X+8+I*78,Over=Do[I].Able?UI.Hover(A,Y+38,78,72,Do[I].Id,Do[I].A,Do[I].B):0;
        if(Over>0)UI.Round(A+3,Y+39,72,72,14,Soft,Over);
        UI.Icon(Do[I].Icon,A+39,Y+60-Over*2,34,Do[I].Able?1.:.35);
        UI.Txt(Do[I].Name,A+39,Y+(Do[I].Under.IsEmpty()?92:86),14.5,Do[I].Able?Ink:Ghost,1,72,1,true);
        if(!Do[I].Under.IsEmpty())UI.Txt(Do[I].Under,A+39,Y+102,12.5,Do[I].Able?Muted:Ghost,1,72);
    }
}
// ---- next to the pointer
void PointerNote(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;const auto& L=G.Here();
    if(!P.MouseOK||UI.Over()||!P.Planning())return;
    const FIntPoint Cell=Tide::Cell(P.Point);const auto* There=L.At(Cell);
    if(!P.Remove&&P.Zone<0&&P.Carry<=0&&There&&G.History.Num()&&G.History.Last().Id==There->Id)return; // it stands, nothing to say until the pointer moves on
    FString Text;bool Good=true;
    if(P.Remove){Good=There&&G.Refund(*There)>0;Text=Good?TEXT("+")+Tens(G.Refund(*There)):FString(There?TEXT("无法拆除"):TEXT("拆除"));}
    else if(P.Zone>=0){Good=Tide::FMap::Inside(Cell)&&Tide::Coast(L.Id,Tide::Pt(Cell))>=.7&&(!There||!P.Zone);Text=Good?FString(Tide::Zones[P.Zone]):FString(TEXT("无法分区"));}
    else
    {
        const bool Given=P.Granting(),Lets=Given||P.Carry<=0&&P.Letting();
        const auto Quote=G.Quote(P.Plan,Cell,P.Carry>0||Lets,P.Rotate&3,P.Carry);
        const auto* Moving=L.ById(P.Carry);
        Good=Quote.Valid()||(Moving&&Moving->Cell==Cell);
        const auto Pay=Lets&&!Given&&Good?PayOf(UI,P.Plan):FPay();
        Text=!Good?Quote.Issue:Given?FString(TEXT("选址开工")):Lets?TEXT("招商   造价 ")+Tens(Pay.Cost)+TEXT("   ")+PayBack(Pay):Moving?Tens(G.MovingFee(*Moving)):Tens(Quote.Price)+(Quote.Dollars?TEXT("   $")+N(Quote.Dollars*10):FString());
    }
    const double Wide=FMath::Min(420.,UI.Len(Text,16,0,true)+34),X=FMath::Clamp(UI.Mx+20,12.,UI.W-Wide-12),Y=FMath::Clamp(UI.My+22,12.,UI.H-250.);
    UI.Shade(X,Y,Wide,34,17,.22);UI.Round(X,Y,Wide,34,17,Good?Deep:0xc93f3a,.95);
    UI.Txt(Text,X+Wide*.5,Y+17.5,16,White,1,Wide-22,1,true);
}
void BuildScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;const auto& L=G.Here();
    UI.Opacity=1;UI.ShiftY=0; // the shelf slides in by itself
    if(BuildView.Frame+3<GFrameCounter){BuildView.In=P.Subtle?1.:0.;BuildView.Show=BuildView.Aim=0;BuildView.Shelf=FMath::Max(0,ShelfOf(P.Plan));P.Scroll=0;}
    BuildView.Frame=GFrameCounter;
    // A building that comes from somewhere else, an alert or a sample, opens its own shelf.
    if(P.Planning()&&P.Zone<0&&!P.Remove&&BuildView.Plan!=P.Plan)
    {
        const int Shelf=ShelfOf(P.Plan);
        if(Shelf>=0)
        {
            const double Room=FMath::Min(UI.W-44.,1352.)-28,At=Shelves()[Shelf].Kinds.IndexOfByKey(P.Plan)*(CardW+CardGap);
            if(Shelf!=BuildView.Shelf){BuildView.Shelf=Shelf;BuildView.Aim=BuildView.Show=0;}
            BuildView.Aim=FMath::Clamp(BuildView.Aim,FMath::Max(0.,At+CardW-Room),At);
        }
        BuildView.Plan=P.Plan;
    }
    if(!P.Planning())BuildView.Plan=-1;
    BuildView.In=FMath::Min(1.,BuildView.In+UI.Dt*4.);
    const double In=1.-FMath::Pow(1.-BuildView.In,3.);
    UI.Mask(6,0,0,UI.W,118,0x0d2230,.18);UI.Mask(5,0,UI.H-150,UI.W,150,0x0d2230,.24);
    // Panels first only claim the pointer, the ground view needs to know where they are.
    const double SW=FMath::Min(UI.W-44.,1352.),SH=196.,SX=(UI.W-SW)*.5,SY=UI.H-SH-16+(1.-In)*230;
    UI.Hits.Add({SX,SY,SW,SH,NAME_None,0,0});
    GroundView(UI);
    ChosenBar(UI);
    // Money and views
    Plate(UI,22,20,74+UI.Len(Tens(S.Wallet),23,0,true),54,20);UI.Icon(Coin,50,47,36);UI.Txt(Tens(S.Wallet),74,47.5,23,S.Wallet<0?Red:Ink,0,138,1,true);
    {
        const double X=UI.W*.5-228,Wide=400;
        Plate(UI,X,20,Wide+12,50,18);
        UI.Segments(X+6,26,Wide,38,{TEXT("自动"),TEXT("人流"),TEXT("噪音"),TEXT("商圈"),TEXT("关闭")},BuildView.Look,TEXT("BuildLook"),0);
    }
    // The shelf
    UI.Shade(SX,SY,SW,SH,26,.26);UI.Round(SX,SY,SW,SH,26,Fresh,.98);
    double X=SX+14;
    for(int I=0;I<Shelves().Num();++I)
    {
        const auto& Shelf=Shelves()[I];const double Wide=UI.Len(Shelf.Name,16,0,true)+50,A=UI.Hover(X,SY+10,Wide,38,TEXT("Shelf"),I);
        const bool On=BuildView.Shelf==I;
        UI.Round(X,SY+10,Wide,38,14,On?Leaf:Soft,On?1.:A);
        UI.Icon(Shelf.Icon,X+21,SY+29,25);UI.Txt(Shelf.Name,X+37,SY+29.5,16,On?0x0b7d73:Muted,0,0,1,true);
        X+=Wide+4;
    }
    // Tools
    {
        double R=SX+SW-14;
        auto Tool=[&](const FString& Name,int Picture,FName Id,int A,bool On,bool Able,const FString& Help,bool Bad)
        {
            const double Wide=Name.IsEmpty()?40:UI.Len(Name,15.5,0,true)+48;R-=Wide;
            const double Over=Able?UI.Hover(R,SY+10,Wide,38,Id,A,0,Help):0;
            UI.Round(R,SY+10,Wide,38,14,On?(Bad?Red:Sea):Soft,On?1.:.6+.4*Over);
            UI.Icon(Picture,R+(Name.IsEmpty()?20:21),SY+29,23+Over*2,Able?1.:.35);
            if(!Name.IsEmpty())UI.Txt(Name,R+36,SY+29.5,15.5,On?White:Able?Ink:Ghost,0,0,1,true);
            R-=6;
        };
        const double Over=UI.Hover(R-40,SY+10,40,38,TEXT("Page"),int(EPage::Play),0,TEXT("关闭   B"));
        UI.Round(R-40,SY+10,40,38,14,Blend(Soft,Blush,Over));
        for(double Side:{-1.,1.})UI.Stroke(R-26,SY+29-6*Side,R-14,SY+29+6*Side,2.6,Muted);
        R-=48;
        {
        Tool(TEXT("拆除"),Dozer,TEXT("Remove"),0,P.Planning()&&P.Remove,true,TEXT("X"),true);
        const int Back=G.Undoable();
        Tool(FString(),Harbor::Undo,TEXT("Undo"),0,false,Back>0,TEXT("撤销，全额退款   Ctrl+Z"),false);
        // Who pays: the treasury, or whoever wants to open it
        {
            const double Wide=148;R-=Wide;UI.Round(R,SY+10,Wide,38,14,Soft);const double Cell=(Wide-6)*.5;
            for(int I=0;I<2;++I)
            {
                const double A=R+3+I*Cell,Lit=UI.Hover(A,SY+13,Cell,32,TEXT("Let"),0,I);const bool On=P.Let==(I==1);if(On)UI.Round(A,SY+13,Cell,32,11,I?Sea:Gold);else if(Lit>0)UI.Round(A,SY+13,Cell,32,11,Leaf,Lit);
                UI.Icon(I?Handshake:Harbor::Bank,A+16,SY+29,20);UI.Txt(I?TEXT("民营"):TEXT("国营"),A+30,SY+29.5,15.5,On?(I?White:0x4a3200):Muted,0,0,1,true);
            }
            R-=6;
        }
        Tool(FString(),Harbor::Turn,TEXT("Rotate"),1,false,P.Planning()&&!P.Remove&&P.Zone<0,TEXT("旋转   R"),false);
        }
    }
    int Pointed=-1;
    const auto& Shelf=Shelves()[BuildView.Shelf];
    const double Top=SY+57.,Left=SX+14.,Room=SW-28.;
    if(BuildView.Shelf==LandShelf)
    {
        const int Icons_[]={Undo,Cottage,Harbor::Shoot,Basket,Boat};
        const uint32 Tints[]={Soft,0xd5ebdc,0xe9efc4,0xd6ebf5,0xffe6c4};
        for(int I=0;I<5;++I)
        {
            const double A=Left+I*158,Over=UI.Hover(A,Top,150,CardH,TEXT("Zone"),I);const bool On=P.Planning()&&P.Zone==I;
            if(On)UI.Round(A-2,Top-2-Over*3,154,CardH+4,18,Sea);
            UI.Round(A,Top-Over*3,150,CardH,16,Tints[I]);
            UI.Icon(Icons_[I],A+75,Top+36-Over*4,46);UI.Txt(Tide::Zones[I],A+75,Top+84-Over*3,17,Ink,1,140,1,true);
        }
        const double A=Left+5*158;UI.Lines(TEXT("国民自动建房开店\n同区建造 −15%"),A+22,Top+44,15.5,SX+SW-A-46,Muted,1.5,3); // the joint projects of the resort stood here, they never open
    }
    else
    {
        const auto& Kinds=Shelf.Kinds;bool Shown=false,Told=false;const double Pitch=CardW+CardGap,Full=Kinds.Num()*Pitch-CardGap;
        // The wheel and the arrows move the row.
        if(P.Scroll==0)P.Scroll=1000;
        const int Moved=P.Scroll-1000;P.Scroll=1000;
        const double Most=FMath::Max(0.,Full-Room);
        BuildView.Aim=FMath::Clamp(BuildView.Aim+Moved*Pitch*2,0.,Most);
        BuildView.Show=P.Subtle?BuildView.Aim:FMath::FInterpTo(BuildView.Show,BuildView.Aim,UI.Dt,13.);
        for(int I=0;I<Kinds.Num();++I)
        {
            const int Kind=Kinds[I];const double A=Left+I*Pitch-BuildView.Show;
            const double Seen=FMath::Clamp(FMath::Min(A-Left+30,Left+Room+30-A-CardW)/30.,0.,1.);
            if(Seen<=0)continue;
            const auto& Plan=Tide::Plans[Kind];const int Need=G.Locked(Kind);const auto Price=Tide::CostOf(G,Kind,Plan.Cost);
            const bool On=P.Planning()&&P.Plan==Kind&&!P.Remove&&P.Zone<0,Poor=!Need&&(S.Wallet<Price.Yuan||S.Treasury.Reserves<Price.Dollars);
            const double Over=UI.Hover(A,Top,CardW,CardH,TEXT("Plan"),Kind),Up=Top-Over*4;
            if(Over>.4)Pointed=Kind;
            const double Keep=UI.Opacity;UI.Opacity=Seen;
            if(On)UI.Round(A-2,Up-2,CardW+4,CardH+4,18,Sea);
            UI.Round(A,Up,CardW,CardH,16,On?Leaf:Blend(Soft,0xe3f3f5,Over));
            UI.Drawing(Kind,A+CardW*.5,Up+37,78+Over*7,Need?.32:1.);
            UI.Txt(Plan.Label,A+CardW*.5,Up+83,15,Need?Muted:Ink,1,CardW-10,1,true);
            if(Need){UI.Icon(Padlock,A+CardW*.5,Up+38,32);UI.Txt(FString::Printf(TEXT("目标 %d"),Need),A+CardW*.5,Up+100,13,Muted,1,CardW-10);}
            else if(ForOthers(P,Kind))
            {
                // The price is there all the same, only it is not ours to pay
                const auto Pay=PayOf(UI,Kind);UI.Txt(Tens(Pay.Cost),A+CardW*.5,Up+100,14,Muted,1,CardW-10,1,true);UI.Txt(PayBack(Pay),A+CardW*.5,Up+115,13,Pay.Days<Tide::Patience(G,L,Kind)?Pine:Brick,1,CardW-10,1,true);
                if(!Told&&Seen>=1){Told=true;if(!Shown)Harbor::Explain(UI,TEXT("造价"),A+20,Up+91,CardW-40,17);Shown=true;Harbor::Explain(UI,TEXT("回本"),A+14,Up+107,CardW-28,17);}
            }
            else
            {
                UI.Txt(Tens(Price.Yuan),A+CardW*.5,Up+(Price.Dollars?100:107),14.5,Poor?Red:Amber,1,CardW-10,1,true);if(Price.Dollars)UI.Txt(TEXT("$")+N(Price.Dollars*10),A+CardW*.5,Up+115,13,Pine,1,CardW-10,1,true);
                if(!Shown&&Seen>=1){Shown=true;Harbor::Explain(UI,TEXT("造价"),A+20,Up+91,CardW-40,33);}
            }
            const int Built=L.Built(Kind);
            if(Built&&!Need){const FString Many=TEXT("×")+N(Built);const double Wide=UI.Len(Many,12,0,true)+12;UI.Round(A+CardW-Wide-5,Up+5,Wide,19,9.5,White,.9);UI.Txt(Many,A+CardW-Wide*.5-5,Up+14.5,12,Muted,1,0,1,true);}
            UI.Opacity=Keep;
        }
        for(int Side:{-1,1})if(Side<0?BuildView.Aim>4:BuildView.Aim<Most-4)
        {
            const double A=Side<0?SX+6:SX+SW-40,Over=UI.Hover(A,Top+36,34,42,TEXT("Scroll"),Side*2);
            UI.Shade(A,Top+36,34,42,14,.2);UI.Round(A,Top+36,34,42,14,White);
            UI.Stroke(A+17-4*Side,Top+49,A+17+4*Side,Top+57,2.8,Over>.4?Sea:Muted);UI.Stroke(A+17+4*Side,Top+57,A+17-4*Side,Top+65,2.8,Over>.4?Sea:Muted);
        }
    }
    // What the hand or the pointer holds
    if(P.Planning()&&!P.Remove&&P.Zone<0)FactCard(UI,Pointed>=0?Pointed:P.Plan);
    else if(Pointed>=0)FactCard(UI,Pointed);
    if(P.Planning())
    {
        // The keys that matter right now, drawn as keys
        struct FKeyTip {const TCHAR* Key;const TCHAR* Does;};TArray<FKeyTip> Tips;
        if(!P.Remove&&P.Zone<0){if(P.Plan==Tide::Road&&P.Carry<=0)Tips.Add({TEXT("左键"),TEXT("拖动铺设")});else {Tips.Add({TEXT("R"),TEXT("旋转")});if(!Tide::OpenTile(P.Plan)&&P.Carry<=0)Tips.Add({TEXT("V"),TEXT("外观")});}}
        else if(P.Zone>=0)Tips.Add({TEXT("左键"),TEXT("拖动")});
        Tips.Add({TEXT("右键"),TEXT("取消")});
        double Wide=14;for(const auto& Tip:Tips)Wide+=FMath::Max(26.,UI.Len(Tip.Key,14,0,true)+14)+UI.Len(Tip.Does,15.5,0,true)+26;
        double A=UI.W*.5-Wide*.5;UI.Round(A,SY-48,Wide,38,19,Deep,.82*In);A+=14;
        for(const auto& Tip:Tips){const double Kw=FMath::Max(26.,UI.Len(Tip.Key,14,0,true)+14);UI.Round(A,SY-42,Kw,26,8,White,.94*In);UI.Txt(Tip.Key,A+Kw*.5,SY-28.5,14,Ink,1,0,In,true);A+=Kw+8;A+=UI.Txt(Tip.Does,A,SY-28.5,15.5,White,0,0,In,true)+18;}
    }
    PointerNote(UI);
}
}
namespace Harbor
{
int ShelfOf(int Kind)
{
    for(int I=0;I<Shelves().Num();++I)if(Shelves()[I].Kinds.Contains(Kind))return I;
    return -1;
}
bool BuildPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Build&&Page!=EPage::Plan)return false;
    BuildScreen(UI);return true;
}
bool BuildCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    if(Id==TEXT("Shelf")){BuildView.Shelf=FMath::Clamp(A,0,Shelves().Num()-1);BuildView.Aim=BuildView.Show=0;return true;}
    if(Id==TEXT("BuildLook")){BuildView.Look=B;return true;}
    if(Id==TEXT("NextPlan"))
    {
        const auto& Kinds=Shelves()[BuildView.Shelf==LandShelf?0:BuildView.Shelf].Kinds;
        int At=Kinds.IndexOfByKey(P.Plan);
        for(int Try=0;Try<Kinds.Num();++Try)
        {
            At=(At+(A>0?1:-1)+Kinds.Num())%Kinds.Num();
            if(!P.Game.Locked(Kinds[At])){P.DropTool();P.Chosen=0;P.Plan=Kinds[At];P.Show(EPage::Plan,P.Plan);break;}
        }
        return true;
    }
    return false;
}
}
