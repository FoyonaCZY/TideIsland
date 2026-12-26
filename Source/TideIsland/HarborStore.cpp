#include "HarborStore.h"
#include "HarborKit.h"
#include "HarborShops.h"
#include "IslandAvatar.h"
#include "IslandErrand.h"
#include "IslandInside.h"
#include "IslandMuseum.h"
#include "IslandShift.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandStaff.h"
#include "IslandVisitors.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr double StoreWide=540,StorePad=20,StoreIn=StoreWide-StorePad*2;
constexpr uint32 StoreTeal=0x0d9f92,StoreRust=0xee5245,StoreHaze=0xdbe3e8;
struct FStoreView {int Open=0,Epoch=-1;double Row=0,Aim=0;} StoreNow;

struct FStoreRow {const FTIPlace* Place;const FTIShop* Shop;};
TArray<FStoreRow> StoreRows(const FSim& G)
{
    TArray<FStoreRow> Rows;const auto& L=G.Here();
    for(const auto& B:L.Places)if(Tide::Sells(B.Kind)&&!B.Owner&&(B.Hours<=0||B.Upgrade))if(const auto* Shop=Tide::ShopOf(G.S,B))Rows.Add({&B,Shop});
    Rows.StableSort([](const FStoreRow& A,const FStoreRow& B){return A.Place->Id<B.Place->Id;});
    return Rows;
}
int StoreWages(const FTILand& L,const FTIPlace& B,const FTIShop& Shop)
{
    int Sum=0;for(const auto& R:L.People)if(R.Work==B.Id)Sum+=R.Wage*(Shop.Shift==Tide::ShiftAll&&!Tide::Lodging(B.Kind)?15:10);return Sum;
}
// ---- what it sells
void MenuPart(AHarborHUD& UI,double X,double Y,const FSim& G,const FTILand& L,const FTIPlace& B,const FTIShop& Shop)
{
    TArray<FString> Steps;for(const double Step:Tide::PriceSteps){const int Off=FMath::RoundToInt((Step-1.)*100);Steps.Add(Off?Sign(Off)+TEXT("%"):FString(TEXT("原价")));}
    UI.Icon(Coin,X+16,Y+21,30);UI.Segments(X+40,Y,StoreIn-40,42,Steps,Shop.Step,TEXT("ShopPrice"),B.Id);
    const int Slots=Tide::MenuSlots(B);const double Cw=158,Ch=148,Gap=13;
    for(int I=0;I<9;++I)
    {
        const int Id=Tide::ShopKindProducts(B.Kind,I);if(Id<0)break;
        const auto& Product=Tide::Products[Id];const bool On=Shop.Menu.Contains(Id),Best=Shop.Special==Id,Full=!On&&Shop.Menu.Num()>=Slots,Coach=FCString::Strcmp(Product.Label,TEXT("冲浪课"))==0&&!Tide::CanServe(L,Shop,Id);
        const double A=X+(I%3)*(Cw+Gap),U=Y+58+(I/3)*(Ch+Gap),Over=UI.Hover(A,U,Cw,Ch,TEXT("ShopItem"),B.Id,Id,Coach?TEXT("需要教练当店长"):Full?TEXT("菜单已满"):TEXT("")),Q=U-Over*2;
        if(On){UI.Shade(A,Q,Cw,Ch,20,.10+.08*Over);UI.Round(A-2.5,Q-2.5,Cw+5,Ch+5,22,Best?Gold:Jade);UI.Round(A,Q,Cw,Ch,20,Fresh);}else UI.Round(A,Q,Cw,Ch,20,Soft,.75+.25*Over);
        UI.Product(Id,A+Cw*.5,Q+52,On?86:74,On?1.:.45);
        UI.Txt(Product.Label,A+Cw*.5,Q+106,17,On?Ink:Muted,1,Cw-14,1,true);
        UI.Txt(N(Tide::PriceOf(Shop,Id)),A+Cw*.5,Q+129,18,On?Amber:Ghost,1,70,1,true);
        // Where it comes from: portions of our own, or bought in
        if(Product.ItemA>=0)
        {
            const int Left=Tide::PortionsLeft(L,Shop,Id);const bool Buys=!Left&&Shop.AutoBuy&&Product.BuyIn>0;
            const FString Text=Left?N(Left):Buys?FString():FString(TEXT("0"));const double Wide=30+(Text.IsEmpty()?0:UI.Len(Text,13.5,0,true)+4);
            UI.Round(A+8,Q+8,Wide,24,12,Left?Leaf:Buys?Soft:Blush);if(Buys)UI.Icon(Basket,A+23,Q+20,18);else UI.Good(Product.ItemA,A+20,Q+20,20);if(!Text.IsEmpty())UI.Txt(Text,A+33,Q+20.5,13.5,Left?Pine:Brick,0,0,1,true);
            FString Need=Tide::Goods[Product.ItemA].Label;if(Product.ItemB>=0)Need+=FString(TEXT("、"))+Tide::Goods[Product.ItemB].Label;UI.Hit(A+6,Q+6,Wide+4,28,TEXT("ShopItem"),B.Id,Id,Need);
        }
        if(On)
        {
            const double Push=UI.Hover(A+Cw-42,Q+4,38,36,TEXT("ShopSpecial"),B.Id,Id,TEXT("设为招牌，销量 +30%"));
            UI.Dot(A+Cw-23,Q+22,15+Push,Best?Butter:Soft);UI.Icon(Star,A+Cw-23,Q+22,25+Push*4,Best?1.:.32+.3*Push);
        }
    }
    int Count=0;while(Tide::ShopKindProducts(B.Kind,Count)>=0)++Count;const double Low=Y+58+FMath::DivideAndRoundUp(FMath::Min(9,Count),3)*(Ch+Gap)+4;
    for(int I=0;I<Slots;++I)UI.Dot(X+9+I*17,Low+16,5.4,I<Shop.Menu.Num()?Jade:Rule);UI.Hit(X,Low+4,Slots*17+6,24,NAME_None,0,0,TEXT("菜单 ")+Ratio(Shop.Menu.Num(),Slots));
    bool Uses=false;for(int Id:Shop.Menu)Uses|=Tide::Products[Id].ItemA>=0;
    if(Uses){UI.Txt(TEXT("自动进货"),X+StoreIn-62,Low+16.5,16,Muted,2,120,1,true);UI.Switch(X+StoreIn-50,Low+2,Shop.AutoBuy,TEXT("ShopAuto"),B.Id,Shop.AutoBuy?0:1);}
}
// ---- how it is doing
void SalesPart(AHarborHUD& UI,double X,double Y,const FSim& G,const FTILand& L,const FTIPlace& B,const FTIShop& Shop)
{
    const auto* Last=Shop.Past.Num()?&Shop.Past[0]:nullptr;const int Cost=Shop.Today.Bought+StoreWages(L,B,Shop)+B.CostPerDay()*10,Net=Shop.Today.Revenue-Cost;
    struct FSum {const TCHAR* Name;int Value,Before;uint32 Tint;};const FSum Sums[]={{TEXT("收入"),Shop.Today.Revenue,Last?Last->Revenue:0,Ink},{TEXT("顾客"),Shop.Today.Served,Last?Last->Served:0,Ink},{TEXT("利润"),Net,Last?Last->Net():0,Net<0?Red:Pine}};
    for(int I=0;I<3;++I)
    {
        const double A=X+I*(StoreIn+12)/3,W=(StoreIn-24)/3;UI.Round(A,Y,W,76,18,Soft,.75);UI.Txt(Sums[I].Name,A+16,Y+21,15,Muted,0,0,1,true);UI.Txt(N(Sums[I].Value),A+16,Y+51,26,Sums[I].Tint,0,W-28,1,true);
        if(Last)UI.Hit(A,Y,W,76,NAME_None,0,0,TEXT("昨天 ")+N(Sums[I].Before));
    }
    // By the hour, yesterday behind it
    const double Top=Y+92,H=164,Limit=Tide::Lodging(B.Kind)?0:Tide::ServiceRate(G,L,B);double Most=FMath::Max(8.,Limit*1.12);for(int V:Shop.Rush)Most=FMath::Max(Most,double(V));for(int V:Shop.Before)Most=FMath::Max(Most,double(V));
    const double High=Nice(Most),Slot=StoreIn/16.,Base=Top+H-26,Room=H-40;UI.Rect(X,Base,StoreIn,1.4,0xcdd7dd);
    for(int I=0;I<16;++I)
    {
        const double C=X+Slot*(I+.5);const int Now=Shop.Rush.IsValidIndex(I)?Shop.Rush[I]:0,Then=Shop.Before.IsValidIndex(I)?Shop.Before[I]:0;const bool This=I+6==G.S.Minute/60;
        Column(UI,C,Base,Slot*.78,Room*Then/High,StoreHaze);Column(UI,C,Base,Slot*.46,Room*Now/High*UI.Fade,StoreTeal);if(I%2==0||This)UI.Txt(N(I+6),C,Base+14,13.5,This?Ink:Ghost,1,0,1,This);
        UI.Hit(C-Slot*.5,Top,Slot,H,NAME_None,0,0,FString::Printf(TEXT("%d 点  今天 %d  昨天 %d"),I+6,Now,Then));
    }
    if(Limit>0){const double U=Base-Room*FMath::Min(1.,Limit/High);for(double A=X;A<X+StoreIn;A+=11)UI.Rect(A,U,6,1.6,Muted,.7);UI.Hit(X,U-6,StoreIn,12,NAME_None,0,0,FString::Printf(TEXT("上限 %d 人/小时"),int(FMath::RoundToInt(Limit))));}
    // Lost: a picture for the reason, and a click to where it is put right
    double U=Top+H+14;const bool Today=Shop.Today.Served+Shop.Today.Missed()>0||!Last;const FTIShopDay& Day=Today?Shop.Today:*Last;
    UI.Txt(TEXT("流失"),X+2,U+27,17,Ink,0,0,1,true);
    static const int Why[]={Clock,Coin,Crate,Lantern,Book};static const int Tabs[]={2,0,0,2,0};
    if(!Day.Missed()){UI.Icon(Happy,X+72,U+27,34);}
    else {double A=X+58;for(int I=0;I<Tide::CountLosses;++I)if(const int Lost=Day.Lost.IsValidIndex(I)?Day.Lost[I]:0){const double W=UI.Len(N(Lost),18,0,true)+54,Over=UI.Hover(A,U+5,W,44,TEXT("Tab"),Tabs[I],I,Tide::LossNames[I]);UI.Round(A,U+5-Over*1.5,W,44,15,Blush,.7+.3*Over);UI.Icon(Why[I],A+23,U+27-Over*1.5,28);UI.Txt(N(Lost),A+42,U+27.5-Over*1.5,18,Brick,0,0,1,true);A+=W+8;}}
    U+=62;
    // Two weeks of profit
    const double Hh=118;double Up=60,Down=0;for(const auto& Past:Shop.Past){Up=FMath::Max(Up,double(Past.Net()));Down=FMath::Min(Down,double(Past.Net()));}
    const double Span=Up-Down,Zero=U+(Hh-8)*Up/Span,Wide=StoreIn/14.;UI.Rect(X,Zero,StoreIn,1.4,0xcdd7dd);
    for(int I=0;I<Shop.Past.Num()&&I<14;++I)
    {
        const auto& Past=Shop.Past[I];const double C=X+StoreIn-Wide*(I+.5);Column(UI,C,Zero+(Past.Net()<0?1.4:0),FMath::Min(24.,Wide*.62),(Hh-8)*Past.Net()/Span*UI.Fade,Past.Net()<0?StoreRust:StoreTeal);
        UI.Hit(C-Wide*.5,U,Wide,Hh,NAME_None,0,0,FString::Printf(TEXT("第 %d 天  利润 %s"),Past.Day,*Sign(Past.Net())));
    }
    if(Shop.Past.IsEmpty())UI.Icon(Trend,X+StoreIn*.5,U+Hh*.5-8,54,.3);
    U+=Hh+12;
    // What goes best
    TArray<int> Order;for(int I=0;I<Shop.Menu.Num();++I)if(Shop.Sold.IsValidIndex(I)&&Shop.Sold[I]>0)Order.Add(I);Order.StableSort([&](int A,int C){return Shop.Sold[A]>Shop.Sold[C];});
    UI.Txt(TEXT("热销"),X+2,U+30,17,Ink,0,0,1,true);if(Order.IsEmpty())UI.Icon(Clock,X+72,U+30,30,.4);
    for(int I=0;I<FMath::Min(4,Order.Num());++I){const double A=X+58+I*110;UI.Product(Shop.Menu[Order[I]],A+26,U+30,52);UI.Txt(TEXT("×")+N(Shop.Sold[Order[I]]),A+56,U+30.5,18,Ink,0,0,1,true);UI.Hit(A,U,104,58,NAME_None,0,0,Tide::Products[Shop.Menu[Order[I]]].Label);}
}
// ---- who works here and when
void StaffPart(AHarborHUD& UI,double X,double Y,const FSim& G,const FTILand& L,const FTIPlace& B,const FTIShop& Shop)
{
    using namespace Tide;
    const auto& Plan=Plans[B.Kind];if(!Plan.Jobs){UI.Icon(Happy,X+StoreIn*.5,Y+120,120);UI.Txt(TEXT("无人值守"),X+StoreIn*.5,Y+206,20,Muted,1,0,1,true);return;}
    double U=Y;
    if(!Lodging(B.Kind))
    {
        UI.Icon(Clock,X+16,U+21,30);UI.Segments(X+40,U,StoreIn-40,42,{TEXT("8–18 点"),TEXT("14–22 点"),TEXT("8–22 点")},Shop.Shift,TEXT("ShopShift"),B.Id,{TEXT("白班"),TEXT("晚班"),TEXT("全天，工资 +50%")});
        const int From=Shop.Shift==ShiftEvening?14:8,To=Shop.Shift==ShiftDay?18:22;const double Unit_=StoreIn/16.;U+=58;
        // The hours over the rush of the day before, so that a shut door in a busy hour shows
        double Most=4;for(int V:Shop.Before)Most=FMath::Max(Most,double(V));for(int I=0;I<16;++I){const int V=Shop.Before.IsValidIndex(I)?Shop.Before[I]:0;Column(UI,X+Unit_*(I+.5),U+40,Unit_*.6,34.*V/Most,StoreHaze);}
        UI.Round(X,U+44,StoreIn,12,6,Soft);UI.Round(X+(From-6)*Unit_,U+44,(To-From)*Unit_,12,6,Sea);UI.Round(X+FMath::Clamp((G.S.Minute/60.-6.)*Unit_,0.,StoreIn)-2,U+38,4,24,2,Coral);
        for(int H=6;H<=22;H+=4)UI.Txt(N(H),FMath::Clamp(X+(H-6)*Unit_,X+7,X+StoreIn-8),U+72,13.5,H>=From&&H<=To?Ink:Ghost,1);U+=92;
    }
    TArray<const FTIPerson*> Staff,Others;for(const auto& R:L.People)if(R.Work==B.Id)Staff.Add(&R);
    const int Most=Plan.Jobs+B.Level-1,Target=FMath::Min(B.TargetJobs,Most);
    auto Line=[&](const FTIPerson& R,double V,bool Here)
    {
        const bool Boss=Shop.Manager==R.Id;const auto& Talent=Talents[TalentOf(R)];
        const double Over=UI.Hover(X,V,StoreIn,56,TEXT("ShopManager"),B.Id,Boss?0:R.Id,Talent.Info);
        UI.Round(X,V-Over,StoreIn,56,17,Boss?Butter:Soft,Boss?1.:.6+.4*Over);UI.Dot(X+32,V+28-Over,23,MoodPaper(R.Mood));UI.Face(PortraitIndex(R),X+32,V+28-Over,46);
        UI.Txt(R.Name,X+64,V+28.5-Over,18,Ink,0,86,1,true);UI.Chip(X+154,V+15-Over,UI.Len(Talent.Label,14.5,0,true)+22,Talent.Label,Here||Boss?Fresh:Rule,Umber,26);
        for(int I=0;I<5;++I)UI.Icon(Star,X+286+I*17,V+28-Over,17,I<StarsOf(R)?1.:.18);UI.Hit(X+276,V+10,92,36,TEXT("ShopManager"),B.Id,Boss?0:R.Id,TEXT("手艺 ")+N(R.Skill));
        if(Here&&R.Resting)UI.Icon(Sleepy,X+396,V+28-Over,28);
        if(Boss){UI.Icon(Crown,X+StoreIn-62,V+28-Over,32);UI.Txt(TEXT("店长"),X+StoreIn-42,V+28.5-Over,15.5,Umber,0,0,1,true);}
        else if(!Here){UI.Dot(X+StoreIn-30,V+28-Over,14,Sea,.25+.75*Over);UI.Stroke(X+StoreIn-36,V+28-Over,X+StoreIn-24,V+28-Over,3,Over>.4?White:Sea);UI.Stroke(X+StoreIn-30,V+22-Over,X+StoreIn-30,V+34-Over,3,Over>.4?White:Sea);}
        else UI.Icon(Crown,X+StoreIn-30,V+28-Over,26,.16+.4*Over);
    };
    UI.Txt(TEXT("员工"),X+2,U+19,17,Ink,0,0,1,true);UI.Button(X+StoreIn-128,U+2,34,34,TEXT("−"),TEXT("Jobs"),B.Id,-1,OnLight,-1,Target>0);UI.Txt(Ratio(Staff.Num(),Target),X+StoreIn-64,U+19.5,17,Staff.Num()<Target?Red:Ink,1,56,1,true);UI.Button(X+StoreIn-34,U+2,34,34,TEXT("+"),TEXT("Jobs"),B.Id,1,OnLight,-1,Target<Most);U+=46;
    for(int I=0;I<FMath::Min(4,Staff.Num());++I){Line(*Staff[I],U,true);U+=63;}
    if(Staff.IsEmpty()){UI.Round(X,U,StoreIn,56,17,Blush);UI.Icon(Recruit,X+32,U+28,34);UI.Txt(L.People.Num()+1>=L.Housing()?TEXT("住房已满，无法招人"):TEXT("缺人"),X+64,U+28.5,18,Brick,0,0,1,true);U+=63;}
    // Better hands from elsewhere
    auto Worth=[&](const FTIPerson& R){return FitAsManager(R,B,Shop)+(R.Work?0:14);};
    for(const auto& R:L.People)if(R.Adult()&&R.Work!=B.Id&&!G.S.Market.Shops.ContainsByPredicate([&](const auto& Other){return Other.Manager==R.Id;})){const auto* Now=R.Work?L.ById(R.Work):nullptr;if(!Now||!Now->Owner)Others.Add(&R);}
    Others.StableSort([&](const FTIPerson& A,const FTIPerson& C){return Worth(A)>Worth(C);});
    if(Others.Num()){UI.Txt(TEXT("调入"),X+2,U+20,17,Ink,0,0,1,true);U+=40;}const int Fit=FMath::Clamp(int((Y+552-U)/63.),0,4);
    for(int I=0;I<FMath::Min(Fit,Others.Num());++I){Line(*Others[I],U,false);U+=63;}
}
// ---- more of everything
void GrowPart(AHarborHUD& UI,double X,double Y,const FSim& G,const FTIPlace& B,const FTIShop& Shop)
{
    using namespace Tide;
    const int Fee=Plans[B.Kind].Cost*(B.Level+1)/3;const bool Top=B.Level>=3,Able=B.Ready()&&!B.Upgrade&&!Top&&G.S.Wallet>=Fee;
    UI.Round(X,Y,StoreIn,140,22,Ice);UI.Drawing(B.Kind,X+82,Y+68,132,1,B.Level);
    if(Top){UI.Icon(Crown,X+330,Y+52,58);UI.Txt(TEXT("已满级"),X+330,Y+104,20,Umber,1,0,1,true);}
    else
    {
        Arrow(UI,X+166,Y+70,11,5,Sea,1);UI.Drawing(B.Kind,X+250,Y+66,146,1,B.Level+1);
        const FString Gain[]={Lodging(B.Kind)?TEXT("床位 +")+N(BedsIn(B)/FMath::Max(1,B.Level)):FString(TEXT("菜单 +1")),TEXT("员工 +1"),TEXT("效率 +20%")};for(int I=0;I<3;++I)UI.Txt(Gain[I],X+342,Y+24+I*23,16,Pine,0,150,1,true);
        UI.Button(X+338,Y+88,146,40,B.Upgrade?FString(TEXT("升级中")):Tens(Fee),TEXT("Upgrade"),B.Id,0,Primary,B.Upgrade?-1:int(Coin),Able);
    }
    static const int Pictures[]={Phone,Heatwave,Umbrella,Lantern,Card};static const TCHAR* Gains[]={TEXT("效率 +40%"),TEXT("高温天满意度 +2"),TEXT("效率 +10%"),TEXT("夜间满意度 +2"),TEXT("国民客流 +")};
    for(int I=0;I<CountAddOns;++I)
    {
        const auto& Item=AddOns[I];const bool Have=(Shop.AddOns&1<<I)!=0,Can=!Have&&G.S.Wallet>=Item.Cost;const double U=Y+156+I*74,Over=Have?0.:UI.Hover(X,U,StoreIn,66,Can?FName(TEXT("ShopAdd")):NAME_None,B.Id,I);
        UI.Round(X,U-Over*1.5,StoreIn,66,19,Have?Leaf:Soft,Have?1.:.6+.4*Over);UI.Dot(X+40,U+33-Over*1.5,25,Fresh);UI.Icon(Pictures[I],X+40,U+33-Over*1.5,38);
        UI.Txt(Item.Label,X+80,U+33.5-Over*1.5,19,Ink,0,130,1,true);UI.Txt(FString(Gains[I]),X+206,U+33.5-Over*1.5,15.5,Have?Pine:Muted,0,160,1,true);
        if(Have){UI.Dot(X+StoreIn-34,U+33,15,Jade);CheckMark(UI,X+StoreIn-34,U+33,6.4,3.2,White);}else {const FString Cost=Tens(Item.Cost);UI.Txt(Cost,X+StoreIn-20,U+33.5-Over*1.5,18,Can?Amber:Ghost,2,0,1,true);UI.Icon(Coin,X+StoreIn-36-UI.Len(Cost,18,0,true),U+33-Over*1.5,26,Can?1.:.4);}
    }
}
void VoicePart(AHarborHUD& UI,double X,double Y,double Room,const FSim& G,const FTIPlace& B)
{
    TArray<const FTIReview*> Posts;for(const auto& Post:G.S.VisitorBook.Posts)if(Post.Place==B.Id)Posts.Add(&Post);
    if(Posts.IsEmpty()){UI.Icon(Bubbles,X+StoreIn*.5,Y+Room*.4,130,.35);return;}
    const int Fit=FMath::Clamp(int((Room+10)/128.),1,5);for(int I=0;I<FMath::Min(Fit,Posts.Num());++I)DrawReview(UI,*Posts[I],X,Y+I*128,StoreIn,118,false);
}
void Switcher(AHarborHUD& UI,const TArray<FStoreRow>& Rows,int Focus,double Free)
{
    // Round pictures of all the shops, the one on the page bigger than the rest
    if(Rows.Num()<2)return;
    auto& P=*UI.Captain;const double Cell=78,Room=Free-44;const int Fit=FMath::Max(1,int((Room-20)/Cell)),At=Rows.IndexOfByPredicate([&](const FStoreRow& R){return R.Place->Id==Focus;});
    const double Full=Rows.Num()*Cell,Seen=FMath::Min(double(Fit)*Cell,Full),Wide=Seen+20,X=22+(Room-Wide)*.5,Y=UI.H-104;StoreNow.Aim=FMath::Clamp((At+.5)*Cell-Seen*.5,0.,Full-Seen);StoreNow.Row=P.Subtle?StoreNow.Aim:FMath::FInterpTo(StoreNow.Row,StoreNow.Aim,UI.Dt,11.);
    UI.Shade(X,Y,Wide,88,28,.24);UI.Round(X,Y,Wide,88,28,Fresh,.97);UI.Hit(X,Y,Wide,88,NAME_None);
    for(int I=0;I<Rows.Num();++I)
    {
        const double C=X+10+Cell*(I+.5)-StoreNow.Row;if(C<X+30||C>X+Wide-30)continue;const auto& B=*Rows[I].Place;const bool On=I==At;
        const double Over=UI.Hover(C-Cell*.5,Y+4,Cell,80,TEXT("Store"),B.Id,0,FString(Tide::Plans[B.Kind].Label)+TEXT("  ")+N(Rows[I].Shop->Today.Revenue)),R=32+Over*2;
        if(On)UI.Dot(C,Y+44,R+4,Sea);UI.Dot(C,Y+44,R,On?Leaf:Over>.1?Leaf:Soft);UI.Drawing(B.Kind,C,Y+42-Over*2,64+Over*5+(On?5:0),1,B.Level);
        const auto State=ShopState(P.Game,P.Game.Here(),B,*Rows[I].Shop);if(State.Weight>=40){UI.Dot(C+24,Y+20,11,Fresh);UI.Dot(C+24,Y+20,9.4,Coral);UI.Txt(TEXT("!"),C+24,Y+20.5,14,White,1,0,1,true);}
    }
}
}
namespace Harbor
{
void StoreScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    const auto Rows=StoreRows(G);
    if(Rows.IsEmpty()){P.Show(EPage::Build);return;}
    if(P.Pick>0){P.Focus=P.Pick;P.Pick=0;}
    int Chosen=Rows.IndexOfByPredicate([&](const FStoreRow& Row){return Row.Place->Id==P.Focus;});if(Chosen<0){Chosen=0;P.Focus=Rows[0].Place->Id;}
    const auto& B=*Rows[Chosen].Place;const auto& Shop=*Rows[Chosen].Shop;
    const auto Panel=SidePanel(UI,B.Id,StoreWide);const double Shift_=UI.ShiftX;
    UI.ShiftX=0;Switcher(UI,Rows,B.Id,Panel.X);TimePlate(UI);UI.ShiftX=Shift_;
    const double X=Panel.X+StorePad,Right=X+StoreIn;double Y=Panel.Y;
    // Name, level, rating
    const double Name=UI.Txt(Tide::Plans[B.Kind].Label,X,Y+40,29,Ink,0,230,1,true);for(int I=0;I<3;++I)UI.Dot(X+Name+18+I*14,Y+41,5,I<B.Level?Sea:Rule);UI.Hit(X+Name+8,Y+28,48,26,NAME_None,0,0,TEXT("等级 ")+N(B.Level));
    if(Shop.Stars){UI.Icon(Star,X+Name+86,Y+39,27);UI.Txt(FString::Printf(TEXT("%.1f"),Shop.Stars*.01),X+Name+103,Y+40,20,Ink,0,0,1,true);UI.Hit(X+Name+70,Y+24,74,32,NAME_None,0,0,N(Shop.Rated)+TEXT(" 人评分"));}
    PanelClose(UI,Panel);
    // What is going on, and the door
    const auto State=ShopState(G,L,B,Shop);UI.Chip(X,Y+72,FMath::Min(200.,UI.Len(State.Text,18,0,true)+30),State.Text,State.Back,State.Fore,34);
    {const double A=UI.Hover(Right-44,Y+68,44,44,TEXT("Inspect"),B.Id,1,TEXT("外观、搬迁、拆除"));UI.Round(Right-44,Y+68,44,44,15,Soft,.7+.3*A);UI.Icon(Hammer,Right-22,Y+90,27+A*2);}
    {const double A=UI.Hover(Right-94,Y+68,44,44,TEXT("Toggle"),B.Id,0,B.Online?TEXT("停业"):TEXT("开业"));UI.Round(Right-94,Y+68,44,44,15,B.Online?Soft:Blush,.7+.3*A);UI.Icon(B.Online?Key:Padlock,Right-72,Y+90,27+A*2);}
    // Tabs
    static const TCHAR* Names[]={TEXT("菜单"),TEXT("数据"),TEXT("员工"),TEXT("升级"),TEXT("点评")};TArray<FString> Tabs;for(const TCHAR* One:Names)Tabs.Add(One);
    P.Tab=FMath::Clamp(P.Tab,0,4);UI.Tabs(X,Y+128,StoreIn,Tabs);
    const double Top=Y+190,Room=Panel.Room-210;
    switch(P.Tab)
    {
    case 0:MenuPart(UI,X,Top,G,L,B,Shop);break;
    case 1:SalesPart(UI,X,Top,G,L,B,Shop);break;
    case 2:StaffPart(UI,X,Top,G,L,B,Shop);break;
    case 3:GrowPart(UI,X,Top,G,B,Shop);break;
    default:VoicePart(UI,X,Top,Room,G,B);break;
    }
    PanelEnds(UI,Panel,Panel.Y+Panel.Room);
}
void StoreTick(AIslandCaptain& P)
{
    const int Want=P.IsPlaying&&P.Page==EPage::Stores?P.Focus:0;
    if(StoreNow.Epoch!=P.Epoch){StoreNow=FStoreView();StoreNow.Epoch=P.Epoch;}
    if(Want!=StoreNow.Open){StoreNow.Open=Want;LookInside(P,Want);}
}
bool StoreCamera(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov)
{
    if(P.Page!=EPage::Stores)return false;
    return InsideView(P,P.Focus,(StoreWide+PanelGap)/1440.,Look,Yaw,Pitch,Zoom,Lift,Fov);
}
}
