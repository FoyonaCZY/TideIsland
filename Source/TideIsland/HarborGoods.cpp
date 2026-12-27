#include "HarborGoods.h"
#include "HarborKit.h"
#include "IslandModules.h"
#include "IslandOutlook.h"
#include "IslandShops.h"
#include "GameFramework/PlayerController.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr double Wide=1200,Tall=704,Aside=396;
enum EShelf:int {InBag,InStore,Seeds,Edible,Everything,CountShelves};
// Prices of this morning and of the day before, as long as the game has been running.
struct FPriceBook {int Epoch=-1,Island=-1,Day=-1;TArray<int> Now,Before;} PriceBook;
struct FGoodsView {double Page=-1;TSet<int> Hold;int Epoch=-1;double SoldAt=-9;int Sold=0;} View;
// Something from the shelf in the hand. While it is, the card on the right turns into two bins.
struct FHaul {int Item=-1,Into=0,Amount=0;bool Moving=false;FVector2D From=FVector2D::ZeroVector,At=FVector2D::ZeroVector;double Tilt=0,Since=-9,Landed=-9;FBox2D Bins[2]={FBox2D(ForceInit),FBox2D(ForceInit)};} Haul;

int Bite(int I)
{
    using namespace Tide;
    return I==Stew?55:I==Pie||I==Sandwich?48:I==Juice||I==Bread||I==Cheese?30:I==Carrot||I==Tomato||I==Berry||I==Melon||I==Milk||I==Honey||I==Preserve?16:0;
}
bool Loose(int I){return Tide::Storable(I);} // can lie in the warehouse and be sold
struct FSpare {int Item,Store,Bag;int Qty()const{return Store+Bag;}};
TArray<FSpare> Spares(const FSim& G,const FTILand& L)
{
    TArray<FSpare> Out;
    for(int I=0;I<Tide::CountItems;++I)if(Loose(I))
    {
        const int Keep=Tide::KeepBack(G,L,I),Store=FMath::Max(0,L.Stocks[I]-Keep),Bag=Bite(I)?0:FMath::Max(0,G.S.Pack[I]-FMath::Max(0,Keep-L.Stocks[I]));
        if(Store+Bag>0)Out.Add({I,Store,Bag});
    }
    Out.StableSort([&](const FSpare& A,const FSpare& B){return A.Qty()*G.Price(A.Item)>B.Qty()*G.Price(B.Item);});
    return Out;
}
int Usual(int Item){return FMath::Max(1,Tide::Goods[Item].Price*9/20);}
// How today compares, in words short enough for a tag
FString Trend_(const FSim& G,int Item,int& Way)
{
    const int Now=G.Price(Item);
    if(PriceBook.Before.IsValidIndex(Item)&&PriceBook.Island==G.S.Local){const int D=Now-PriceBook.Before[Item];Way=D;return D?Swing(D):FString();}
    const int Share=FMath::RoundToInt(100.*Now/Usual(Item))-100;Way=FMath::Abs(Share)<4?0:Share;
    return Way?Sign(Share)+TEXT("%"):FString();
}
struct FWant {int Kind=-1,Icon=-1,Face=-1;FString Count,Help;bool Here=true;};
TArray<FWant> Wants(const FSim& G,const FTILand& L,int Item)
{
    using namespace Tide;
    TArray<FWant> Out;int Wishing=0;const FTIPerson* First=nullptr;
    for(const auto& U:UsersOf(G,L,Item))switch(U.Who)
    {
    case EUser::Order:Out.Add({-1,Parcel,-1,TEXT("×")+N(U.Qty),TEXT("订单 ")+Tens(G.S.Orders[U.Id].Pay)});break;
    case EUser::Favour:if(const auto* R=L.Person(U.Id))Out.Add({-1,-1,PortraitIndex(*R),TEXT("×")+N(U.Qty),R->Name});break;
    case EUser::Project:Out.Add({-1,Layers,-1,TEXT("×")+N(U.Qty),TEXT("公共工程")});break;
    case EUser::Recipe:Out.Add({U.Kind,-1,-1,FString(),FString(Plans[U.Kind].Label)+TEXT("  ")+Goods[U.Out].Label,U.Here});break;
    case EUser::Counter:Out.Add({U.Kind,-1,-1,FString(),FString(Plans[U.Kind].Label)+TEXT("  ")+Products[U.Out].Label,U.Here});break;
    case EUser::Site:Out.Add({-1,Hammer,-1,FString(),TEXT("建造材料")});break;
    case EUser::Wish:++Wishing;if(!First)First=L.Person(U.Id);break;
    }
    if(Wishing&&First)Out.Insert({-1,-1,PortraitIndex(*First),Wishing>1?TEXT("×")+N(Wishing):FString(),TEXT("可以送礼")},FMath::Min(1,Out.Num()));
    Out.StableSort([](const FWant& A,const FWant& B){return A.Here&&!B.Here;});
    return Out;
}
void Users(AHarborHUD& UI,double X,double Y,double W,double Room,const TArray<FWant>& Who)
{
    constexpr double Cell=58;const int Per=FMath::Max(1,int(W/Cell)),Rows=FMath::Max(1,int(Room/Cell));
    for(int I=0;I<Who.Num()&&I<Per*Rows;++I)
    {
        const auto& One=Who[I];const double A=X+(I%Per)*Cell,U=Y+(I/Per)*Cell,C=A+26,Cy=U+26;
        const double Over=UI.Hover(A,U,52,52,NAME_None,I+1,0,One.Help);UI.Round(A,U,52,52,15,Over>.02?Leaf:Soft,.85);
        if(One.Face>=0)UI.Face(One.Face,C,Cy,46);else if(One.Kind>=0){UI.Drawing(One.Kind,C,Cy,54,One.Here?1.:.35);if(!One.Here){UI.Dot(A+42,U+42,9,Fresh);UI.Icon(Padlock,A+42,U+42,13);}}else UI.Icon(One.Icon,C,Cy,34);
        if(!One.Count.IsEmpty()){const double Bw=UI.Len(One.Count,12.5,0,true)+12;UI.Round(A+54-Bw,U+36,Bw,19,9.5,Ink);UI.Txt(One.Count,A+54-Bw*.5,U+45.5,12.5,White,1,0,1,true);}
    }
}
void Counts(AHarborHUD& UI,double CX,double Y,int Bag,int Store,bool Personal)
{
    // Two small numbers with their picture, centred
    const FString A=N(Bag),B=N(Store);const bool One=Personal||!Store,Two=!Personal&&Store>0;const double Wa=One||Bag?UI.Len(A,12.5,0,true)+19:0,Wb=Two?UI.Len(B,12.5,0,true)+19:0;
    double X=CX-(Wa+Wb)*.5;
    if(Wa){UI.Icon(Pack,X+8,Y,15,Bag?1.:.35);UI.Txt(A,X+17,Y+.5,12.5,Bag?Ink:Ghost,0,0,1,true);X+=Wa;}
    if(Wb){UI.Icon(Crate,X+8,Y,15);UI.Txt(B,X+17,Y+.5,12.5,Amber,0,0,1,true);}
}
void Shelf(AHarborHUD& UI,double X,double Y,double W,double H,const FSim& G,const FTILand& L,const TArray<int>& Items)
{
    auto& P=*UI.Captain;const bool Dense=Items.Num()>36;const int Per=Dense?10:9,Rows=Dense?5:4;const double Cell=W/Per,Row=H/Rows;
    for(int K=0;K<Items.Num()&&K<Per*Rows;++K)
    {
        const int I=Items[K];const double A=X+(K%Per)*Cell,U=Y+(K/Per)*Row,Cw=Cell-6,Ch=Row-6;
        FArrive In(UI,1+K/Per+K%Per/4,UI.PageSince);
        const bool On=P.Pick==I,Have=G.S.Pack[I]||L.Stocks[I];const double Over=Haul.Moving?0.:UI.Hover(A,U,Cw,Ch,TEXT("Select"),I),Down=UI.Push(TEXT("Select"),I),Q=U-Over*2.5+Down*2;
        if(On)UI.Round(A-2.5,Q-2.5,Cw+5,Ch+5,17,Sea);else if(Over>.02)UI.Shade(A,Q,Cw,Ch,15,.12*Over);
        UI.Round(A,Q,Cw,Ch,15,On?Leaf:Over>.02?Fresh:Soft,On||Over>.02?1.:Have?.75:.4);
        UI.Good(I,A+Cw*.5,Q+(Dense?26:34),(Dense?43:54)+Over*3,Haul.Moving&&Haul.Item==I?.25:Have||On?1.:.38);UI.Txt(Tide::Goods[I].Label,A+Cw*.5,Q+Ch-(Dense?26:33),Dense?12.2:13,Have||On?Ink:Ghost,1,Cw-4,1,true);
        Counts(UI,A+Cw*.5,Q+Ch-(Dense?11:14),G.S.Pack[I],L.Stocks[I],!Loose(I));
        // Dear or cheap today
        if(Loose(I)&&Have){const int Share=100*L.Prices[I]/FMath::Max(1,Tide::Goods[I].Price)-100;if(FMath::Abs(Share)>=9){const double C=A+Cw-12,Cy=Q+13;UI.Dot(C,Cy,9,Share>0?Leaf:Blush);const int Way=Share>0?-1:1;UI.Stroke(C-4,Cy-Way*2,C,Cy+Way*2.4,2.2,Share>0?Pine:Brick);UI.Stroke(C,Cy+Way*2.4,C+4,Cy-Way*2,2.2,Share>0?Pine:Brick);}}
        if(G.S.Orders.ContainsByPredicate([&](const auto& O){return O.Good==I;})){UI.Dot(A+13,Q+13,9.5,Butter);UI.Icon(Mail,A+13,Q+13,14);}
    }
}
int Fits(const FSim& G,const FTILand& L,int Item,int Bin,int Asked)
{
    // Into the warehouse goes all of it, into the bag what you asked for or a good armful.
    if(Bin)return FMath::Min(G.S.Pack[Item],FMath::Max(0,L.StockCap()-L.StockTotal()));
    return FMath::Min3(L.Stocks[Item],FMath::Max(0,G.BagRoom()-G.S.BagSize()),Asked>1?Asked:10);
}
void Bins(AHarborHUD& UI,double X,double Y,double H,const FSim& G,const FTILand& L)
{
    auto& P=*UI.Captain;const bool Falling=!Haul.Moving&&P.T-Haul.Landed<.5&&P.T>=Haul.Landed;if(!Haul.Moving&&!Falling)return;
    const double In=P.Subtle?1.:Ease((P.T-Haul.Since)*7.),Wd=(Aside-36)*.5;const int Item=Haul.Item>=0?Haul.Item:0;
    UI.Round(X,Y,Aside,H,20,Fresh,.97*In);UI.Hit(X,Y,Aside,H,NAME_None);
    for(int I=0;I<2;++I)
    {
        const double A=X+12+I*(Wd+12),Cx=A+Wd*.5;Haul.Bins[I]=FBox2D(FVector2D(A,Y+12),FVector2D(A+Wd,Y+H-12));
        const bool Over=Haul.Moving?Haul.Bins[I].IsInside(FVector2D(UI.Mx,UI.My)):Haul.Into==I;double& Grow=UI.Motion.FindOrAdd(0x81a0u+I);Grow=P.Subtle?double(Over):FMath::FInterpTo(Grow,Over?1.:0.,UI.Dt,14.);
        const int Have=I?L.Stocks[Item]:G.S.Pack[Item],Add=Haul.Moving?Fits(G,L,Item,I,P.Qty):0;const double Thud=Falling&&Over?FMath::Sin(FMath::Min(1.,(P.T-Haul.Landed)*3.4)*PI)*.16:0.;
        UI.Round(A,Y+12,Wd,H-24,18,Add||Falling?Leaf:Soft,.45+.55*Grow);if(Grow>.02)for(int K=0;K<3;++K)UI.Round(A+6+K,Y+18+K,Wd-12-K*2,H-36-K*2,14,White,.16*Grow);
        UI.Icon(I?Crate:Pack,Cx,Y+H*.40-Grow*6,112*(1+.12*Grow+Thud));UI.Txt(I?TEXT("仓库"):TEXT("背包"),Cx,Y+H*.40+92,20,Ink,1,0,1,true);
        UI.Txt(I?Ratio(L.StockTotal(),L.StockCap()):Ratio(G.S.BagSize(),G.BagRoom()),Cx,Y+H*.40+122,15,Muted,1);
        UI.Txt(Add?N(Have)+TEXT(" +")+N(Add):Haul.Moving&&(I?G.S.Pack[Item]:L.Stocks[Item])?FString(TEXT("已满")):N(Have),Cx,Y+H*.40+152,17,Add||Falling?Pine:Muted,1,Wd-14,1,true);
    }
}
void InHand(AHarborHUD& UI)
{
    // The thing follows the pointer, a little late and leaning into the turn. Let go over a bin it drops in.
    auto& P=*UI.Captain;const double Age=P.T-Haul.Landed;const bool Falling=!Haul.Moving&&Age<.22&&Age>=0;if((!Haul.Moving&&!Falling)||Haul.Item<0||!UI.GoodsSheet)return;
    FVector2D V=Haul.At;double Size=84;if(Falling){const auto C=Haul.Bins[Haul.Into].GetCenter()-FVector2D(0,60);V=FMath::Lerp(Haul.At,C,Ease(Age/.22));Size=FMath::Lerp(84.,30.,Age/.22);}
    UI.Dot(V.X+3,V.Y+Size*.42,Size*.30,0x0d2230,.16);UI.Blit(UI.GoodsSheet,V.X-Size*.5,V.Y-Size*.5,Size,Size,Haul.Item%8*192,Haul.Item/8*192,192,192,White,1,Haul.Tilt);
}
void Clearing(AHarborHUD& UI,double X,double Y,double W,const FSim& G,const FTILand& L)
{
    // What nobody on the island is going to use, and the button that turns it into money
    auto& P=*UI.Captain;UI.Card(X,Y,W,76,18);
    const auto All=Spares(G,L);int Sum=0,Kinds=0;for(const auto& One:All)if(!View.Hold.Contains(One.Item)){Sum+=G.Price(One.Item)*One.Qty();++Kinds;}
    if(P.T-View.SoldAt<2.4){UI.Icon(Coin,X+40,Y+38,46);UI.Txt(TEXT("+")+Tens(FMath::RoundToInt(Roll(UI,8100,View.Sold,7.))),X+74,Y+38,20,Pine,0,W-100,1,true);return;}
    if(All.IsEmpty()){UI.Icon(Like,X+W*.5,Y+38,44,.6);return;}
    UI.Txt(TEXT("富余"),X+20,Y+38.5,17,Ink,0,0,1,true);
    const double From=X+76,Room=W-76-204;const int Fit=FMath::Min(All.Num(),int(Room/58));
    for(int I=0;I<Fit;++I)
    {
        const auto& One=All[I];const double A=From+I*58;const bool Kept=View.Hold.Contains(One.Item);
        const double Over=UI.Hover(A,Y+10,54,56,TEXT("KeepIt"),One.Item,0,FString(Tide::Goods[One.Item].Label)+TEXT("  ")+Tens(G.Price(One.Item)*One.Qty())+(Kept?TEXT("  保留"):TEXT("")));
        if(Over>.02)UI.Round(A,Y+10,54,56,13,Soft,Over);UI.Good(One.Item,A+25,Y+36,42,Kept?.3:1.);
        const FString Many=TEXT("×")+N(One.Qty());const double Bw=UI.Len(Many,12,0,true)+10;UI.Round(A+54-Bw,Y+46,Bw,18,9,Kept?Rule:Sea);UI.Txt(Many,A+54-Bw*.5,Y+55,12,Kept?Muted:White,1,0,1,true);
    }
    if(All.Num()>Fit)UI.Txt(TEXT("+")+N(All.Num()-Fit),From+Fit*58+4,Y+38,13.5,Muted);
    UI.Button(X+W-190,Y+13,176,50,Kinds?TEXT("一键出售 ")+Tens(Sum):FString(TEXT("一键出售")),TEXT("SellSpare"),0,0,Special,Coin,Kinds>0);
}
void Detail(AHarborHUD& UI,double X,double Y,double H,const FSim& G,const FTILand& L,int Item)
{
    using namespace Tide;
    auto& P=*UI.Captain;const auto& S=G.S;const double W=Aside;const auto& Info=Goods[Item];
    UI.Card(X,Y,W,H,20);
    const bool Free=Loose(Item);const int Hand=S.Pack[Item],Stored=L.Stocks[Item],Q=FMath::Clamp(P.Qty,1,99);const uint32 Key=uint32(Item)*16;
    UI.Round(X+16,Y+14,92,92,20,Info.Shade,.22);UI.Good(Item,X+62,Y+60,90);
    UI.Txt(Info.Label,X+126,Y+60,27,Ink,0,W-140,1,true);
    double U=Y+116;
    // Where it is. The arrows carry the chosen number across.
    const double Half=(W-32-52)*.5;
    auto Place=[&](double A,double Bw,int Picture,const TCHAR* Name,int Count,uint32 Id){UI.Round(A,U,Bw,58,16,Soft,.8);UI.Icon(Picture,A+34,U+29,42,Count?1.:.45);UI.Hit(A,U,Bw,58,NAME_None,0,0,Name);UI.Txt(RollCount(UI,Id,Count),A+64,U+29.5,24,Count?Ink:Ghost,0,Bw-60,1,true);};
    if(Free)
    {
        Place(X+16,Half,Pack,TEXT("背包"),Hand,Key+1);Place(X+W-16-Half,Half,Crate,TEXT("仓库"),Stored,Key+2);
        const double C=X+W*.5;
        for(int Way:{1,-1})
        {
            const double Cy=U+29-Way*15;const bool Able=Way>0?Hand>=Q:Stored>=Q;const FName Id=Way>0?FName(TEXT("Store")):FName(TEXT("Withdraw"));const double A=Able?UI.Hover(C-21,Cy-14,42,28,Id,Item,Q,(Way>0?TEXT("存入 "):TEXT("取出 "))+N(Q)):0.;if(!Able)UI.Hit(C-21,Cy-14,42,28,NAME_None,0,0,TEXT("数量不足"));
            UI.Round(C-19,Cy-13,38,26,13,Able?Sea:Soft,Able?.86+.14*A:.8);const double D=C+Way*(A*2.5);UI.Stroke(D-7,Cy,D+7,Cy,2.6,Able?White:Ghost);UI.Stroke(D+7*Way,Cy,D+2*Way,Cy-5,2.6,Able?White:Ghost);UI.Stroke(D+7*Way,Cy,D+2*Way,Cy+5,2.6,Able?White:Ghost);
        }
    }
    else {Place(X+16,W-32,Pack,TEXT("背包"),Hand,Key+1);if(Item>=GrainSeed&&Item<=MelonSeed){UI.Icon(Clock,X+W-138,U+29,26);UI.Txt(N(GrowHours[Item-GrainSeed])+TEXT("h"),X+W-122,U+29.5,17,Ink,0,0,1,true);UI.Good(Item-GrainSeed,X+W-70,U+29,28);UI.Txt(TEXT("×")+N(Yields[Item-GrainSeed]),X+W-54,U+29.5,17,Ink,0,0,1,true);}}
    U+=67;
    // What it fetches
    int Way=0;const FString Tag=Free?Trend_(G,Item,Way):FString();
    UI.Round(X+16,U,W-32,48,16,Way>0?Leaf:Way<0?Blush:Soft,.85);
    if(Free)
    {
        UI.Icon(Coin,X+40,U+24,30);UI.Txt(Tens(G.Price(Item)),X+60,U+24.5,23,Way<0?Brick:Pine,0,0,1,true);
        if(!Tag.IsEmpty()){const double Q0=X+W-40-UI.Len(Tag,16.5,0,true);UI.Txt(Tag,X+W-30,U+25,16.5,Way>0?Pine:Brick,2,0,1,true);for(int I=0;I<9;++I)UI.Rect(Q0-10-I*.7,U+(Way>0?20+I:29-I),I*1.4+1,1.3,Way>0?Pine:Brick);}
    }
    else {UI.Icon(Coin,X+40,U+24,30);UI.Txt(Tens(G.Ask(Item)),X+60,U+24.5,23,Ink,0,0,1,true);}
    U+=60;
    // Who wants it
    const auto Who=Wants(G,L,Item);const double Low=Y+H-194;
    if(Free)
    {
        if(Who.Num())Users(UI,X+16,U+2,W-32,Low-U,Who);
    }
    else if(Item>=GrainSeed&&Item<=MelonSeed)
    {
        const int Crop=Item-GrainSeed;UI.Good(Crop,X+48,U+34,60);static const TCHAR* When[]={TEXT("旱季 +1"),TEXT("换季 +1"),TEXT("雨季 +1"),TEXT("季末 +1")};const bool Now=FavoredSeason[Crop]==S.Crops();
        UI.Chip(X+92,U+18,96,When[FMath::Clamp(FavoredSeason[Crop],0,3)],Now?Leaf:Soft,Now?Pine:Muted,32);
    }
    else if(Item==Bait)UI.Icon(Harbor::Fish,X+48,U+34,56);
    else if(Who.Num())Users(UI,X+16,U+2,W-32,Low-U,Who);
    // How many
    U=Y+H-188;const int Top=FMath::Max(1,FMath::Min(99,FMath::Max(Hand,Free?Stored:0)));
    UI.Button(X+16,U,42,42,TEXT("−"),TEXT("Quantity"),0,-1,OnLight,-1,Q>1);UI.Txt(N(Q),X+90,U+21.5,24,Ink,1,58,1,true);UI.Button(X+122,U,42,42,TEXT("+"),TEXT("Quantity"),0,1,OnLight,-1,Q<99);
    const int Steps[]={1,5,10};for(int I=0;I<3;++I)UI.Button(X+180+I*48,U+2,42,38,N(Steps[I]),TEXT("Quantity"),Steps[I],0,Q==Steps[I]?Selected:Quiet);
    UI.Button(X+326,U+2,54,38,TEXT("全部"),TEXT("Quantity"),Top,0,Q==Top&&Top>1&&Top!=5&&Top!=10?Selected:Quiet,-1,Hand+Stored>0);
    U+=54;
    // One thing to do first, the others below it
    const int Cost=FMath::Max(1,FMath::RoundToInt(G.Ask(Item)*Q*FMath::Clamp(1.-G.Bonus(EBonus::BuyDiscount,Item),.4,1.))),Income=FMath::RoundToInt(G.Price(Item)*Q*FMath::Clamp(1.+G.Bonus(EBonus::SellPrice,Item),.5,2.));
    const bool CanBuy=Item!=Pearl&&G.CanHold(Item,Q)&&S.Wallet>=Cost,CanSell=Free&&Hand+Stored>=Q;const FName Sell=Hand>=Q?FName(TEXT("Sell")):Stored>=Q?FName(TEXT("SellDepot")):FName(TEXT("SellBoth"));
    const int Gain=FMath::Min(Bite(Item),FMath::Max(0,S.Vigour()-S.Energy));const bool Eat=Bite(Item)>0,Hungry=P.Tab==Edible&&Hand>0&&Gain>0,Plant=Item>=GrainSeed&&Item<=MelonSeed;
    const FString Buy=TEXT("购买 ")+Tens(Cost),NoBuy=Item==Pearl?TEXT("无法购买"):S.Wallet<Cost?TEXT("还差 ")+Tens(Cost-S.Wallet):FString(TEXT("背包已满"));
    const FString Sale=TEXT("出售 ")+Tens(Income);
    struct FMove {FString Text;FName Id;int A,B,Icon;bool Able;FString Help;};TArray<FMove> Moves;
    if(Eat)Moves.Add({Gain>0?TEXT("食用 +")+N(Gain):FString(TEXT("食用")),TEXT("Eat"),Item,0,Cutlery,Hand>0&&Gain>0,Hand?TEXT("体力已满"):TEXT("背包无此物")});
    if(Free)Moves.Add({Sale,Sell,Item,Q,Coin,CanSell,TEXT("数量不足")});
    if(Plant)Moves.Add({TEXT("播种"),TEXT("Seed"),Item-GrainSeed,0,Shoot,Hand>0,TEXT("没有种子")});
    Moves.Add({Buy,TEXT("Buy"),Item,Q,Basket,CanBuy,NoBuy});
    int Main=Hungry?0:Moves.IndexOfByPredicate([&](const FMove& M){return M.Able&&M.Id!=TEXT("Eat")&&M.Id!=TEXT("Seed");});if(Main<0)Main=Moves.Num()-1;if(Plant&&Hand>0)Main=0;
    {const auto& M=Moves[Main];UI.Button(X+16,U,W-32,58,M.Text,M.Id,M.A,M.B,Primary,M.Icon,M.Able,M.Able?FString():M.Help);}
    U+=68;Moves.RemoveAt(Main);const double Cell=(W-32-8*(Moves.Num()-1))/FMath::Max(1,Moves.Num());
    for(int I=0;I<Moves.Num();++I){const auto& M=Moves[I];UI.Button(X+16+I*(Cell+8),U,Cell,44,M.Text,M.Id,M.A,M.B,Neutral,-1,M.Able,M.Able?FString():M.Help);}
}
void GoodsScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;auto& L=G.Here();
    if(View.Epoch!=P.Epoch){View=FGoodsView();View.Epoch=P.Epoch;}
    if(View.Page!=UI.PageSince)
    {
        // The three ways in only differ in the shelf they open.
        View.Page=UI.PageSince;P.Qty=1;const int Asked=P.Tab;
        P.Tab=P.Page==EPage::Shop?(Asked==1?int(Seeds):int(Everything)):P.Page==EPage::Pantry?int(Edible):Asked?FMath::Clamp(Asked,0,int(CountShelves)-1):int(Everything);
    }
    double X,Y;UI.Frame(X,Y,Wide,Tall,TEXT("背包"),Pack);
    {const FString Bag=Ratio(G.S.BagSize(),G.BagRoom()),Store_=Ratio(L.StockTotal(),L.StockCap());UI.Icon(Pack,X+196,Y+46,30);const double Long=UI.Txt(Bag,X+216,Y+47,18,Muted,0,0,1,true);UI.Icon(Crate,X+252+Long,Y+46,30);UI.Txt(Store_,X+272+Long,Y+47,18,Muted,0,0,1,true);}
    UI.PageButton(X+Wide-216,Y+24,132,42,TEXT("制作"),EPage::Workshop,Pot);
    const int Shelves[]={Everything,InBag,InStore,Edible,Seeds};const TCHAR* Labels[]={TEXT("全部"),TEXT("背包"),TEXT("仓库"),TEXT("食物"),TEXT("种子")};const int Pictures[]={Layers,Pack,Crate,Cutlery,Shoot};
    const double Left=X+26,Shelf_=Wide-26*2-Aside-20;double At=Left;
    for(int I=0;I<5;++I)
    {
        const bool On=P.Tab==Shelves[I];const double Bw=UI.Len(Labels[I],16.5,0,true)+58,Over=UI.Hover(At,Y+98,Bw,40,TEXT("Tab"),Shelves[I]);
        UI.Round(At,Y+98,Bw,40,20,On?Ink:Soft,On?1.:.7+.3*Over);UI.Icon(Pictures[I],At+24,Y+118,25+Over*2);UI.Txt(Labels[I],At+42,Y+118.5,16.5,On?White:Ink,0,0,1,true);At+=Bw+8;
    }
    TArray<int> Items;
    for(int I=0;I<CountItems;++I)
    {
        const bool In=P.Tab==InBag?G.S.Pack[I]>0:P.Tab==InStore?Loose(I)&&L.Stocks[I]>0:P.Tab==Seeds?I>=GrainSeed&&I<=Bait:P.Tab==Edible?Bite(I)>0&&G.S.Pack[I]+L.Stocks[I]>0:G.S.Pack[I]+L.Stocks[I]>0||I>=GrainSeed&&I<=TomatoSeed||P.Page==EPage::Shop||I==P.Pick&&P.Pick>0;
        if(In)Items.Add(I);
    }
    if(Items.IsEmpty())
    {
        UI.Icon(P.Tab==InStore?Crate:Pack,Left+Shelf_*.5,Y+340,150,.35);
    }
    else
    {
        if(!Items.Contains(P.Pick))
        {
            // Start with the thing that brings the most.
            int Best=Items[0],Most=-1;for(int I:Items){const int Worth=(G.S.Pack[I]+L.Stocks[I])*(P.Tab==Edible?Bite(I)*int(G.S.Pack[I]>0):G.Price(I));if(Worth>Most){Most=Worth;Best=I;}}P.Pick=Best;
        }
        Shelf(UI,Left,Y+152,Shelf_,Tall-152-108,G,L,Items);
    }
    {FArrive In(UI,5,UI.PageSince);Clearing(UI,Left,Y+Tall-98,Shelf_-2,G,L);}
    {FArrive In(UI,2,UI.PageSince);Detail(UI,X+Wide-26-Aside,Y+98,Tall-98-22,G,L,FMath::Clamp(P.Pick,0,int(CountItems)-1));}
    Bins(UI,X+Wide-26-Aside,Y+98,Tall-98-22,G,L);InHand(UI);
}
// ---- making things by hand
struct FMake {int Index,Now=0,Reach=0,Price=0;bool House=true,Can=true;}; // times it works from the bag, with the warehouse, what the rest costs
int Limit(const FSim& G,int Index)
{
    // Strength, daylight and room in the bag
    const auto& R=Tide::Recipes[Index];const int Grow=R.Qty-R.NA-R.NB,Room=G.BagRoom()-G.S.BagSize();
    int Most=FMath::Min(G.S.Energy/FMath::Max(1,G.EnergyCost(5)),(Tide::Dusk-G.S.Minute)/20);if(Grow>0)Most=FMath::Min(Most,Room/Grow);
    return FMath::Clamp(Most,0,20);
}
FMake Look(const FSim& G,const FTILand& L,int Index)
{
    using namespace Tide;
    const auto& R=Recipes[Index];FMake M;M.Index=Index;M.House=L.Built(R.Kind)||(R.Kind==Kitchen&&Index>=12);
    M.Now=G.S.Pack[R.A]/R.NA;M.Reach=(G.S.Pack[R.A]+L.Stocks[R.A])/R.NA;if(R.B>=0){M.Now=FMath::Min(M.Now,G.S.Pack[R.B]/R.NB);M.Reach=FMath::Min(M.Reach,(G.S.Pack[R.B]+L.Stocks[R.B])/R.NB);}
    M.Can=M.House&&M.Now>0;return M;
}
void Machines(AHarborHUD& UI,double X,double Y,double W)
{
    using namespace Tide;
    auto& P=*UI.Captain;const auto& S=P.Game.S;
    const int Costs[]={140,150,130,180,250,580},Values[]={S.Rod,S.Hoe,S.Boots,S.Lot,S.Equipment,S.Machine},Pictures[]={Harbor::Fish,Harbor::Shoot,Scooter,Pack,Tools,Gear};
    const TCHAR* Labels[]={TEXT("鱼竿"),TEXT("锄头"),TEXT("电动车"),TEXT("背包"),TEXT("工具箱"),TEXT("工厂设备")};
    const TCHAR* Gains[6][3]={{TEXT("更稳"),TEXT("稀有鱼 +"),TEXT("传说鱼")},{TEXT("体力 −1"),TEXT("生长加快"),TEXT("收获 +1")},{TEXT("速度 +10%"),TEXT("速度 +10%"),TEXT("速度 +10%")},
        {TEXT("容量 +15"),TEXT("容量 +15"),TEXT("容量 +15")},{TEXT("采集 +1"),TEXT("采集 +1"),TEXT("采集 +1")},{TEXT("产量 +1"),TEXT("每天 +1 批"),TEXT("每天 +1 批")}};
    const double Cell=(W-20)/2,Row=172;
    for(int I=0;I<6;++I)
    {
        FArrive In(UI,1+I/2,UI.PageSince);
        const double A=X+(I%2)*(Cell+20),U=Y+(I/2)*(Row+14);const bool Done=Values[I]>=3;const int Fee=Costs[I]*(1+Values[I]);const bool Rich=S.Wallet>=Fee;
        UI.Card(A,U,Cell,Row,20);UI.Round(A+18,U+22,120,120,26,Done?Butter:Ice);UI.Icon(Pictures[I],A+78,U+82,84);
        UI.Txt(Labels[I],A+160,U+38,22,Ink,0,0,1,true);for(int K=0;K<3;++K)UI.Round(A+Cell-26-(3-K)*34,U+32,28,10,5,K<Values[I]?Sea:Rule);
        if(!Done)UI.Txt(Gains[I][Values[I]],A+160,U+71,17,Pine,0,Cell-180,1,true);
        if(Done)UI.Icon(Trophy,A+186,U+106,56);
        else UI.Button(A+160,U+96,Cell-184,46,Rich?Tens(Fee):TEXT("还差 ")+Tens(Fee-S.Wallet),TEXT("Equip"),I,0,Primary,Rich?int(Coin):-1,Rich);
    }
}
void MakeScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;const auto& S=G.S;auto& L=G.Here();
    double X,Y;UI.Frame(X,Y,Wide,Tall,TEXT("制作"),Pot,FString());
    UI.Icon(Heart,X+192,Y+46,30);UI.Txt(Ratio(S.Energy,S.Vigour()),X+212,Y+47,18,Muted,0,0,1,true);
    UI.Tabs(X+760,Y+26,320,{TEXT("制作"),TEXT("装备")});P.Tab=FMath::Clamp(P.Tab,0,1);
    if(P.Tab==1){Machines(UI,X+26,Y+112,Wide-52);return;}
    TArray<FMake> All;for(int I=0;I<RecipeCount;++I)All.Add(Look(G,L,I));
    auto Rank=[](const FMake& M){return M.Can?0:M.House&&M.Reach?1:M.House?2:3;};
    All.StableSort([&](const FMake& A,const FMake& B){return Rank(A)<Rank(B);});
    if(View.Page!=UI.PageSince){View.Page=UI.PageSince;if(!P.Pick)P.Pick=All[0].Index;P.Qty=1;}
    P.Pick=FMath::Clamp(P.Pick,0,RecipeCount-1);
    const double Left=X+26,Shelf_=Wide-52-Aside-20,Cell=(Shelf_-16)/3,Row=112;
    for(int K=0;K<All.Num();++K)
    {
        const auto& M=All[K];const auto& R=Recipes[M.Index];const double A=Left+(K%3)*(Cell+8),U=Y+100+(K/3)*(Row+5);const bool On=P.Pick==M.Index;
        FArrive In(UI,1+K/3,UI.PageSince);
        const double Over=UI.Hover(A,U,Cell,Row,TEXT("Select"),M.Index),Q=U-Over*2+UI.Push(TEXT("Select"),M.Index)*2;
        if(On)UI.Round(A-2.5,Q-2.5,Cell+5,Row+5,19,Sea);else if(Over>.02)UI.Shade(A,Q,Cell,Row,17,.12*Over);
        UI.Round(A,Q,Cell,Row,17,On?Leaf:M.House?Fresh:Soft,On||M.House?1.:.7);if(!On&&M.House){UI.Round(A,Q,Cell,Row,17,Soft,.45);}
        const double Fade_=M.House?1.:.45;UI.Good(R.A,A+30,Q+30,38,Fade_*(S.Pack[R.A]+L.Stocks[R.A]>=R.NA?1.:.4));if(R.B>=0)UI.Good(R.B,A+62,Q+30,38,Fade_*(S.Pack[R.B]+L.Stocks[R.B]>=R.NB?1.:.4));
        auto Count=[&](double Cx,int Many){UI.Round(Cx-9,Q+38,18,17,8.5,White,Fade_);UI.Txt(N(Many),Cx,Q+46.5,12.5,M.House?Ink:Muted,1,0,Fade_,true);}; // three in, two out
        Count(A+45,R.NA);if(R.B>=0)Count(A+77,R.NB);
        const double Ar=A+(R.B>=0?88:58);UI.Txt(TEXT("→"),Ar,Q+30,18,Ghost,0,0,1,true);UI.Good(R.Out,Ar+52,Q+34,58,Fade_);
        UI.Txt(FString(Goods[R.Out].Label)+TEXT(" ×")+N(R.Qty),A+14,Q+68,16,M.House?Ink:Muted,0,Cell-24,1,true);
        const FString Tag=M.Can?TEXT("×")+N(M.Now):!M.House?FString(Plans[R.Kind].Label):M.Reach?FString(TEXT("仓库")):TEXT("缺")+FString(Goods[S.Pack[R.A]+L.Stocks[R.A]<R.NA?R.A:R.B].Label);
        UI.Chip(A+12,Q+82,FMath::Min(Cell-24,UI.Len(Tag,13.5,0,true)+20),Tag,M.Can?Leaf:!M.House?Rule:Butter,M.Can?Pine:!M.House?Muted:Umber,23);
        if(M.Can&&On){UI.Round(A+12,Q+82,UI.Len(Tag,13.5,0,true)+20,23,11.5,Sea);UI.Txt(Tag,A+22,Q+94,13.5,White,0,0,1,true);}
    }
    // The chosen one
    {
        FArrive In(UI,2,UI.PageSince);
        const double A=X+Wide-26-Aside,U=Y+98,W=Aside,H=Tall-98-22;const auto& R=Recipes[P.Pick];const auto M=Look(G,L,P.Pick);const int Most=Limit(G,P.Pick),Times=FMath::Clamp(P.Qty,1,20);
        UI.Card(A,U,W,H,20);UI.Round(A+16,U+16,104,104,22,Goods[R.Out].Shade,.22);UI.Good(R.Out,A+68,U+68,102);
        UI.Txt(Goods[R.Out].Label,A+138,U+52,27,Ink,0,W-150,1,true);UI.Icon(Coin,A+150,U+90,26);UI.Txt(Tens(G.Price(R.Out)),A+168,U+90.5,19,Amber,0,0,1,true);
        double V=U+136;int Bill=0;bool Short=false,Store=false;
        auto Part=[&](int Item,int Each)
        {
            if(Item<0)return;const int Need=Each*Times,Bag=S.Pack[Item],Lack=FMath::Max(0,Need-Bag),Take=FMath::Min(Lack,L.Stocks[Item]),Rest=Lack-Take;
            UI.Round(A+16,V,W-32,64,16,Lack?Butter:Leaf,.9);UI.Good(Item,A+50,V+32,50);UI.Txt(TEXT("×")+N(Need),A+82,V+32.5,21,Ink,0,0,1,true);
            if(Lack){UI.Icon(Pack,A+W-190,V+32,28);UI.Txt(N(Bag),A+W-172,V+32.5,17,Umber,0,0,1,true);UI.Icon(Crate,A+W-120,V+32,28);UI.Txt(N(L.Stocks[Item]),A+W-102,V+32.5,17,Umber,0,0,1,true);}
            if(!Lack){UI.Dot(A+W-40,V+32,13,Jade);CheckMark(UI,A+W-40,V+32,5.5,2.8,White);}
            Short|=Lack>0;Store|=Take>0;if(Rest)Bill+=G.Ask(Item)*Rest;V+=74;
        };
        Part(R.A,R.NA);Part(R.B,R.NB);
        if(!M.House){Trouble(UI,A+16,V,W-32,60,Hammer,TEXT("需要")+FString(Plans[R.Kind].Label),FString(),{G.Locked(R.Kind)?FString():FString(TEXT("建造")),G.Locked(R.Kind)?NAME_None:FName(TEXT("Plan")),R.Kind,0});V+=70;}
        else if(Short)
        {
            UI.Button(A+16,V,W-32,46,Bill?TEXT("补齐 ")+Tens(Bill):FString(TEXT("取料")),TEXT("GetParts"),P.Pick,Times,Primary,Bill?Basket:Crate,S.Wallet>=Bill,TEXT("余额不足"));V+=58;
        }
        if(const auto Who=Wants(G,L,R.Out);Who.Num()&&U+H-190-V>60)Users(UI,A+16,V+4,W-32,U+H-186-V,Who);
        // How often
        V=U+H-150;
        UI.Button(A+16,V,42,42,TEXT("−"),TEXT("Quantity"),0,-1,OnLight,-1,Times>1);UI.Txt(N(Times),A+90,V+21.5,24,Ink,1,50,1,true);UI.Button(A+122,V,42,42,TEXT("+"),TEXT("Quantity"),0,1,OnLight,-1,Times<20);
        const int Full=FMath::Clamp(FMath::Min(M.Now,Most),1,20);UI.Icon(Heart,A+196,V+21,24);UI.Txt(TEXT("−")+N(G.EnergyCost(5)*Times),A+211,V+21.5,16,S.Energy<G.EnergyCost(5)*Times?Red:Muted,0,0,1,true);UI.Icon(Clock,A+260,V+21,24);UI.Txt(Times*20>=60?FString::Printf(TEXT("%.1fh"),Times/3.):FString::Printf(TEXT("%dm"),Times*20),A+275,V+21.5,16,Muted,0,0,1,true);UI.Button(A+W-70,V,54,42,TEXT("最多"),TEXT("Quantity"),Full,0,Times==Full?Selected:Quiet,-1,M.Now>0&&Most>0);
        V+=56;const bool Ready=M.House&&!Short&&Times<=Most&&!S.Insolvent;
        const FString Why=S.Energy<G.EnergyCost(5)*Times?FString(TEXT("体力不足")):S.Minute+20*Times>Dusk?FString(TEXT("时间不足")):Times>Most?FString(TEXT("背包已满")):Short?FString(TEXT("材料不足")):FString();
        UI.Button(A+16,V,W-32,60,Ready||Why.IsEmpty()?TEXT("制作 ×")+N(R.Qty*Times):Why,Times==1?TEXT("Make"):TEXT("MakeMany"),P.Pick,Times==1?0:Times,Special,Pot,Ready,Why);
    }
}
}
namespace Harbor
{
bool GoodsPages(AHarborHUD& UI,EPage Page)
{
    switch(Page)
    {
    case EPage::Shop:case EPage::Stocks:case EPage::Pantry:GoodsScreen(UI);return true;
    case EPage::Workshop:MakeScreen(UI);return true;
    default:return false;
    }
}
void Carry(AIslandCaptain& P)
{
    // Press on the shelf, pull, let go over a bin
    auto* PC=P.GetWorld()->GetFirstPlayerController();auto* UI=PC?Cast<AHarborHUD>(PC->GetHUD()):nullptr;
    const bool Here=P.Page==EPage::Shop||P.Page==EPage::Stocks||P.Page==EPage::Pantry;if(!Here||!UI||!P.MouseOK||((P.Testing||P.Demo)&&!P.Lensing.Keys)){Haul.Item=-1;Haul.Moving=false;return;}
    const FVector2D At=P.Cursor/UI->Sc;
    if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        Haul.Item=-1;Haul.Moving=false;Haul.Landed=-9;
        for(int I=UI->Hits.Num()-1;I>=0;--I)if(const auto& Hit=UI->Hits[I];Hit.Inside(At.X,At.Y)){if(Hit.Id==TEXT("Select")&&Loose(Hit.A)&&(P.Game.S.Pack[Hit.A]||P.Game.Here().Stocks[Hit.A])){Haul.Item=Hit.A;Haul.From=At;}break;}
    }
    if(Haul.Item<0||Haul.Landed>0)return;
    if(PC->IsInputKeyDown(EKeys::LeftMouseButton))
    {
        if(!Haul.Moving&&FVector2D::Distance(At,Haul.From)>9){Haul.Moving=true;Haul.Since=P.T;Haul.At=Haul.From;Haul.Tilt=0;P.Sfx(1);}
        if(!Haul.Moving)return;
        const FVector2D Was=Haul.At;Haul.At=P.Subtle?At:FMath::Vector2DInterpTo(Haul.At,At,UI->Dt,22.);
        Haul.Tilt=P.Subtle?0.:FMath::FInterpTo(Haul.Tilt,FMath::Clamp((Haul.At.X-Was.X)*1.6,-24.,24.),UI->Dt,10.);return;
    }
    if(!Haul.Moving){Haul.Item=-1;return;}
    Haul.Moving=false;Haul.Into=Haul.Bins[0].IsInside(At)?0:Haul.Bins[1].IsInside(At)?1:-1;
    const int Many=Haul.Into<0?0:Fits(P.Game,P.Game.Here(),Haul.Item,Haul.Into,P.Qty);
    if(!Many){Haul.Item=-1;if(Haul.Into>=0)P.Sfx(6);Haul.Into=0;return;}
    Haul.Landed=P.T;P.Command(Haul.Into?TEXT("Store"):TEXT("Withdraw"),Haul.Item,Many);
}
void GoodsTick(AIslandCaptain& P)
{
    if(!P.IsPlaying)return;
    Carry(P);
    const auto& G=P.Game;
    if(PriceBook.Epoch!=P.Epoch||PriceBook.Island!=G.S.Local){PriceBook=FPriceBook();PriceBook.Epoch=P.Epoch;PriceBook.Island=G.S.Local;}
    if(PriceBook.Day!=G.S.Day)
    {
        PriceBook.Before=PriceBook.Day==G.S.Day-1?PriceBook.Now:TArray<int>();PriceBook.Day=G.S.Day;PriceBook.Now.Reset();
        for(int I=0;I<Tide::CountItems;++I)PriceBook.Now.Add(G.Price(I));
    }
}
bool GoodsCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    using namespace Tide;
    auto& G=P.Game;auto& L=G.Here();
    if(Id==TEXT("KeepIt")){if(View.Hold.Contains(A))View.Hold.Remove(A);else View.Hold.Add(A);return true;}
    if(Id==TEXT("SellSpare"))
    {
        const int Before=G.S.Wallet;int Kinds=0;
        for(const auto& One:Spares(G,L))if(!View.Hold.Contains(One.Item)){if(One.Store)G.Sell(One.Item,One.Store,true);if(One.Bag)G.Sell(One.Item,One.Bag,false);++Kinds;}
        if(Kinds){View.Sold=G.S.Wallet-Before;View.SoldAt=P.T;G.Report(TEXT("售出 +")+Tens(View.Sold));}
        return true;
    }
    if(Id==TEXT("SellBoth")){if(!G.S.Pack.IsValidIndex(A)||B<=0||G.S.Pack[A]+L.Stocks[A]<B){G.Fail(TEXT("数量不足"));return true;}const int Bag=G.S.Pack[A];if(Bag)G.Sell(A,FMath::Min(Bag,B),false);if(B>Bag)G.Sell(A,B-Bag,true);return true;}
    if(Id==TEXT("GetParts"))
    {
        if(A<0||A>=RecipeCount)return true;const auto& R=Recipes[A];const int Times=FMath::Clamp(B,1,20);
        auto Get=[&](int Item,int Each){if(Item<0)return true;int Lack=Each*Times-G.S.Pack[Item];if(Lack<=0)return true;const int Take=FMath::Min(Lack,L.Stocks[Item]);if(Take>0&&!G.Transfer(Item,Take,false))return false;Lack-=FMath::Max(0,Take);return Lack<=0||G.Buy(Item,Lack);};
        if(Get(R.A,R.NA)&&Get(R.B,R.NB))G.Report(TEXT("材料已备齐"));return true;
    }
    if(Id==TEXT("MakeMany"))
    {
        int Done=0;for(int I=0;I<FMath::Clamp(B,1,20);++I){if(!G.Cook(A))break;++Done;if(G.NewDay)break;}
        if(Done>1)G.Report(FString(Goods[Recipes[A].Out].Label)+TEXT(" ×")+N(Done*Recipes[A].Qty));
        return true;
    }
    return false;
}
}
