#include "HarborFishing.h"
#include "HarborHUD.h"
#include "IslandAngling.h"
#include "IslandClay.h"
#include "IslandGroup.h"
#include "IslandMuseum.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace Harbor;

namespace
{
constexpr uint32 NightWater=0x0f3d52;
uint32 Rank(int Rarity){return Rarity>=5?0x8c98a0:Rarity==4?0xe0474c:Rarity==3?0xb86e00:Rarity==2?0x7a5ae0:Rarity==1?0x2f80ed:Sea;}
const TCHAR* RankName(int Rarity){static const TCHAR* Names[]={TEXT("普通"),TEXT("少见"),TEXT("稀有"),TEXT("珍稀"),TEXT("传说"),TEXT("杂物")};return Names[FMath::Clamp(Rarity,0,5)];}
void LogTabs(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const struct {const TCHAR* Text;EPage Page;int Icon;} All[]={{TEXT("图鉴"),EPage::FishBook,Harbor::Fish},{TEXT("冰桶"),EPage::Catch,Crate},{TEXT("海洋馆"),EPage::Museum,Eye}};
    for(int I=0;I<3;++I)UI.PageButton(X+I*132,Y,124,38,All[I].Text,All[I].Page,All[I].Icon,P.Page==All[I].Page?Selected:OnLight);
}
void Picture0(AHarborHUD& UI,int Species,double X,double Y,double Size,bool Known,double Alpha=1)
{
    if(Known){UI.Sprite(TEXT("Fishing"),Species,X+Size*.02,Y+Size*.05,Size,.16*Alpha,0,0x0a2a3a);UI.Sprite(TEXT("Fishing"),Species,X,Y,Size,Alpha);}
    else UI.Sprite(TEXT("Fishing"),Species,X,Y,Size,.52*Alpha,0,0x10222e);
}

// ---------------------------------------------------------------- every kind there is
void LogScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& F=G.S.Fishing;const int Total=Tide::FishKinds(),Known=Tide::SpeciesCaught(G);
    double X,Y;UI.Frame(X,Y,1240,716,TEXT("图鉴"),Harbor::Fish,Ratio(Known,Tide::RealFish));
    LogTabs(UI,X+UI.Len(TEXT("图鉴"),30,0,true)+330,Y+26);
    P.Pick=FMath::Clamp(P.Pick,0,Total-1);
    const double Cw=100,Ch=132,Gap=6;
    for(int I=0;I<Total;++I)
    {
        const auto& Q=Tide::FishInfo(I);const bool Have=F.Caught.IsValidIndex(I)&&F.Caught[I]>0,Tank=G.S.Museum.Tank.IsValidIndex(I)&&G.S.Museum.Tank[I]>0;
        const double U=X+26+(I%8)*(Cw+Gap),W=Y+104+(I/8)*(Ch+Gap+4),A=UI.Hover(U,W,Cw,Ch,TEXT("FishPick"),I),Up=W-A*4;const bool On=P.Pick==I;
        if(On)UI.Round(U-3,Up-3,Cw+6,Ch+6,17,Rank(Q.Rarity));
        UI.Shade(U+3,Up+3,Cw-6,Ch-4,15,.10+A*.08);UI.Round(U,Up,Cw,Ch,15,Have?Fresh:0xe7edf1);UI.Round(U+5,Up+5,Cw-10,80,12,Have?Tide::IsRubbish(I)?0xeceff1:0xdff1f7:0xdbe4e9);
        Picture0(UI,I,U+Cw*.5,Up+45,84+A*5,Have);
        UI.Txt(Have?FString(Q.Name):TEXT("？"),U+Cw*.5,Up+100,Have?16.5:18,Have?Ink:Ghost,1,Cw-10,1,true);
        if(Have)UI.Txt(Tide::IsRubbish(I)?TEXT("×")+N(F.Caught[I]):Tide::FishSize(F.Best[I]),U+Cw*.5,Up+119,13,Muted,1,Cw-10);
        if(Have&&Q.Rarity>=2&&!Tide::IsRubbish(I))UI.Icon(Star,U+17,Up+17,17);
        if(Tank){UI.Dot(U+Cw-16,Up+16,10,Sea);UI.Icon(Harbor::Drop,U+Cw-16,Up+16,15);}
    }
    // The chosen one
    const int I=P.Pick;const auto& Q=Tide::FishInfo(I);const bool Have=F.Caught.IsValidIndex(I)&&F.Caught[I]>0,Junk=Tide::IsRubbish(I);
    const double A=X+890,Wide=324;UI.Card(A,Y+104,Wide,586,20);
    UI.Round(A+12,Y+116,Wide-24,196,16,Have?Junk?0xe4e9ec:0xcfeaf4:0xd5e0e6);Picture0(UI,I,A+Wide*.5,Y+212,212,Have);
    if(!Have)
    {
        UI.Txt(TEXT("未发现"),A+22,Y+342,25,Ghost,0,Wide-44,1,true);
        if(I==Tide::BigOne)
        {
            const int Heard=Tide::HintsHeard(G);UI.Face(1,A+45,Y+392,50);UI.Txt(TEXT("吴水生"),A+78,Y+392,17,Muted);double Line=Y+432;
            if(!Heard)UI.Lines(TEXT("……"),A+22,Line,17,Wide-44,Ink,1.45,3);
            // The latest first: it is the longest and the most useful.
            for(int K=Heard-1;K>=0&&Line<Y+640;--K){const auto Rows=UI.Wrapped(Tide::BigHint[K],15.5,Wide-64);if(Line+Rows.Num()*22>Y+652)break;UI.Dot(A+28,Line,3,Sea);UI.Lines(Tide::BigHint[K],A+40,Line,15.5,Wide-64,K==Heard-1?Ink:Muted,1.42,7);Line+=Rows.Num()*22+10;}
            return;
        }
        UI.Txt(TEXT("出没"),A+22,Y+384,16,Muted);UI.Lines(Tide::WhereFound(I),A+22,Y+414,18,Wide-44,Ink,1.5,5);
        const bool Now=!Junk&&(Tide::Bites(G,I,Tide::FromShore,true)||Tide::Bites(G,I,Tide::FromPier,true)||Tide::Bites(G,I,Tide::FromSchool,true)||Tide::Bites(G,I,Tide::FromDeep,true));
        if(Now)UI.Chip(A+22,Y+640,100,TEXT("当前可钓"),Leaf,Sea,32);
        return;
    }
    UI.Txt(Q.Name,A+22,Y+342,28,Ink,0,190,1,true);UI.Chip(A+Wide-112,Y+326,92,RankName(Q.Rarity),Tide::Clay::Mix(Rank(Q.Rarity),0xffffff,.84),Rank(Q.Rarity),30);
    double Line=Y+384;auto Row=[&](const TCHAR* Name,const FString& Value){UI.Txt(Name,A+22,Line,16,Muted);UI.Txt(Value,A+Wide-22,Line,17.5,Ink,2,Wide-120,1,true);Line+=28;};
    if(!Junk)Row(TEXT("最大"),Tide::FishSize(F.Best[I]));
    Row(TEXT("数量"),N(F.Caught[I]));
    if(F.Since.IsValidIndex(I)&&F.Since[I]>0)Row(TEXT("首次"),FString::Printf(TEXT("第 %d 天"),F.Since[I]));
    Row(TEXT("价格"),Tens(Q.Price/10));
    UI.Rect(A+22,Line-6,Wide-44,1,Rule);Line+=16;
    Line=UI.Lines(Tide::WhereFound(I),A+22,Line,16,Wide-44,Muted,1.45,3)+14;
    const double Talk=Y+610;UI.Dot(A+45,Talk+20,26,Leaf);UI.Face(1,A+45,Talk+18,52);UI.Round(A+78,Talk-14,Wide-98,68,14,0xeaf6f4);UI.Lines(Q.Note,A+92,Talk+(UI.Len(Q.Note,16)>Wide-128?7:20),16,Wide-126,Ink,1.4,2);
}

// ---------------------------------------------------------------- the ice bucket
void BucketScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& Creel=G.S.Fishing.Creel;
    double X,Y;UI.Frame(X,Y,1240,716,TEXT("冰桶"),-1,Ratio(Creel.Num(),Tide::CreelRoom));LogTabs(UI,X+UI.Len(TEXT("图鉴"),30,0,true)+330,Y+26);UI.Sprite(TEXT("Fishing"),31,X+54,Y+46,52);
    if(Creel.IsEmpty())
    {
        UI.Sprite(TEXT("Fishing"),31,X+620,Y+370,230);
        return;
    }
    P.Pick=FMath::Clamp(P.Pick,0,Creel.Num()-1);const double Cw=162,Ch=132;
    for(int I=0;I<Creel.Num()&&I<20;++I)
    {
        const auto& One=Creel[I];const double U=X+26+(I%5)*(Cw+8),W=Y+104+(I/5)*(Ch+9),A=UI.Hover(U,W,Cw,Ch,TEXT("FishPick"),I),Up=W-A*4;const int Age=G.S.Day-One.Day;
        if(P.Pick==I)UI.Round(U-3,Up-3,Cw+6,Ch+6,17,Sea);UI.Shade(U+3,Up+3,Cw-6,Ch-4,15,.10+A*.08);UI.Round(U,Up,Cw,Ch,15,Fresh);UI.Round(U+5,Up+5,Cw-10,78,12,0xdcf0f8);
        Picture0(UI,One.Species,U+Cw*.5,Up+44,96+A*5,true);
        UI.Txt(Tide::FishInfo(One.Species).Name,U+12,Up+98,16.5,Ink,0,86,1,true);UI.Txt(Tide::FishSize(One.Length),U+12,Up+118,13.5,Muted);UI.Txt(Money(Tide::CreelYuan(G,I)/10),U+Cw-12,Up+108,16.5,Amber,2,80,1,true);
        if(Age>0)UI.Chip(U+Cw-62,Up+10,52,Age==1?TEXT("昨天"):TEXT("前天"),0xffe9c9,Amber,22);
    }
    const auto& One=Creel[P.Pick];const auto& Q=Tide::FishInfo(One.Species);const double A=X+890,Wide=324;UI.Card(A,Y+104,Wide,586,20);
    UI.Round(A+12,Y+116,Wide-24,176,16,0xcfeaf4);Picture0(UI,One.Species,A+Wide*.5,Y+202,200,true);
    UI.Txt(Q.Name,A+22,Y+322,28,Ink,0,190,1,true);UI.Txt(Tide::FishSize(One.Length),A+Wide-22,Y+322,20,Muted,2,120,1,true);
    int Item=-1;const int Goods=Tide::FishGoods(One.Species,One.Length,Item);FString Why;const bool Tank=Tide::CanDonate(G,One.Species,One.Length,&Why);const FString Price=Money(Tide::CreelYuan(G,P.Pick)/10);
    UI.Button(A+22,Y+352,Wide-44,46,TEXT("出售 ")+Price,TEXT("FishSell"),P.Pick,0,Primary,Coin);
    UI.Button(A+22,Y+406,Wide-44,46,Goods?FString::Printf(TEXT("加工  %s ×%d"),Tide::Goods[Item].Label,Goods):FString(TEXT("不可食用")),TEXT("FishChop"),P.Pick,0,OnLight,-1,Goods>0);
    UI.Button(A+22,Y+460,Wide-44,46,TEXT("捐给海洋馆"),TEXT("FishTank"),P.Pick,0,OnLight,-1,Tank,Why);
    UI.Rect(A+22,Y+526,Wide-44,1,Rule);
    UI.Button(A+22,Y+544,Wide-44,46,TEXT("全部出售 ")+Tens(Tide::CreelYuan(G)/10),TEXT("FishSell"),-1,0,Special,Coin);
}

// ---------------------------------------------------------------- the tank
void TankScreen(AHarborHUD& UI)
{
    if(Tide::Aquarium(UI.Captain->Game)){TankPage(UI);return;}
    double X,Y;UI.Frame(X,Y,1240,716,TEXT("海洋馆"),Eye);LogTabs(UI,X+UI.Len(TEXT("图鉴"),30,0,true)+330,Y+26);
    UI.Round(X+26,Y+104,1188,586,20,NightWater);for(int I=0;I<5;++I)UI.Sprite(TEXT("Fishing"),I*3+1,X+190+I*210,Y+290+30*FMath::Sin(I*2.),150,.30,0,0x9fd6e6);
    UI.Txt(FString::Printf(TEXT("每 %d 种鱼，门票 +10"),Tide::KindsPerStep),X+620,Y+440,22,Mint,1,900,1,true);UI.Button(X+510,Y+490,220,52,TEXT("建造"),TEXT("Page"),int(EPage::Build),0,Primary,Tools);
}
}
namespace Harbor
{
// Arrow keys leaf through the cards.
bool FishLogKeys(AIslandCaptain& P)
{
    const bool Book=P.Page==EPage::FishBook;auto* PC=P.GetWorld()->GetFirstPlayerController();if(!PC||(!Book&&P.Page!=EPage::Catch))return false;
    const int Count=Book?Tide::FishKinds():P.Game.S.Fishing.Creel.Num(),Row=Book?8:5;auto Press=[&](FKey A,FKey B){return int(PC->WasInputKeyJustPressed(A)||PC->WasInputKeyJustPressed(B));};
    const int Step=Press(EKeys::Right,EKeys::D)-Press(EKeys::Left,EKeys::A)+Row*(Press(EKeys::Down,EKeys::S)-Press(EKeys::Up,EKeys::W)),To=P.Pick+Step;
    if(Step&&To>=0&&To<Count){P.Pick=To;P.Sfx(1);}
    return Step!=0;
}
bool FishLogPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::FishBook){LogScreen(UI);return true;}
    if(Page==EPage::Catch){BucketScreen(UI);return true;}
    if(Page==EPage::Museum){TankScreen(UI);return true;}
    return false;
}
}
