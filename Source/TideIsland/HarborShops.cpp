#include "HarborShops.h"
#include "HarborPolitics.h"
#include "HarborKit.h"
#include "HarborState.h"
#include "IslandPress.h"
#include "IslandTreasury.h"
#include "IslandAbroad.h"
#include "IslandSea.h"
#include "IslandAffairs.h"
#include "IslandAlarms.h"
#include "IslandAviation.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandTrade.h"
#include "IslandClimate.h"
#include "HarborGuide.h"
#include "HarborStore.h"
#include "IslandStaff.h"
#include "IslandStorm.h"
#include "IslandErrand.h"
#include "IslandFestival.h"
#include "IslandParty.h"
#include "IslandPerks.h"
#include "IslandHappenings.h"
#include "HarborHUD.h"
#include "HarborKit.h"
#include "IslandAvatar.h"
#include "IslandMuseum.h"
#include "IslandShops.h"
#include "IslandRegulars.h"
#include "IslandVisitors.h"
#include "GameFramework/PlayerController.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr uint32 Teal=0x0d9f92,Rust=0xee5245,Haze=0xdbe3e8; // gains, losses, yesterday. Checked for colour-blind readers
struct FCrowd {TMap<int,int> Waiting,Inside;};
FCrowd CrowdOf(const FSim& G)
{
    FCrowd Out;
    for(const auto& Guest:G.S.VisitorBook.Guests)if(Guest.Island==G.S.Local)
    {
        if(Guest.State==Tide::GuestQueue)Out.Waiting.FindOrAdd(Guest.Place)+=Guest.Size;
        else if(Guest.State==Tide::GuestInside)Out.Inside.FindOrAdd(Guest.Place)+=Guest.Size;
    }
    return Out;
}
FString Plain(int Yuan){return N(Yuan);}                              // real yuan, not the town's tens
FString Signed(int Yuan){return Yuan>0?TEXT("+")+N(Yuan):N(Yuan);}
int SoldOut(const FTILand& L,const FTIShop& Shop){for(int Product:Shop.Menu)if(!Tide::CanServe(L,Shop,Product))return Product;return -1;}
FShopState StateIn(const FSim& G,const FTILand& L,const FTIPlace& B,const FTIShop& Shop,const FCrowd& Crowd)
{
    const int Waiting=Crowd.Waiting.FindRef(B.Id),Inside=Crowd.Inside.FindRef(B.Id);
    if(B.Hours>0)return {TEXT("施工中 ")+N(B.Hours)+TEXT(" 小时"),Butter,Amber,0};
    if(!B.Online)return {TEXT("停业"),Soft,Muted,0};
    if(Tide::Plans[B.Kind].Jobs&&!B.Jobs)return {TEXT("缺人"),Blush,0xb3322f,90};
    if(SoldOut(L,Shop)>=0)return {TEXT("缺货"),Blush,0xb3322f,60};
    if(Waiting>=4)return {TEXT("排队 ")+N(Waiting),Butter,Amber,40+Waiting};
    if(Tide::Lodging(B.Kind))
    {
        const int Beds=Tide::BedsIn(B);int Taken=0;
        for(const auto& Guest:G.S.VisitorBook.Guests)if(Guest.Room==B.Id)Taken+=Guest.Size;
        return Taken>=Beds?FShopState{TEXT("满房"),Leaf,0x0b7d73,0}:FShopState{TEXT("入住 ")+Ratio(Taken,Beds),Taken?Leaf:Soft,Taken?0x0b7d73u:Muted,0};
    }
    if(B.Kind==Tide::ParcelStation)
    {
        int Orders=0;for(int Count:Shop.Basket)Orders+=Count;
        return Orders?FShopState{TEXT("待发 ")+N(Orders),Orders>12?Butter:Leaf,Orders>12?Amber:0x0b7d73u,Orders>20?45:0}:FShopState{TEXT("已发完"),Soft,Muted,0};
    }
    if(!Tide::Trading(G,L,B,G.S.Minute))return {TEXT("已打烊"),Soft,Muted,0};
    return {TEXT("营业中")+(Inside+Waiting>0?TEXT(" ")+N(Inside+Waiting):FString()),Leaf,0x0b7d73,0};
}
}
namespace Harbor
{
FShopState ShopState(const FSim& G,const FTILand& L,const FTIPlace& B,const FTIShop& Shop){return StateIn(G,L,B,Shop,CrowdOf(G));}
double Nice(double Top)
{
    for(double Step:{8.,12.,16.,20.,30.,40.,60.,80.,100.,120.,160.,200.,300.,400.,600.,800.,1000.,1500.,2000.,3000.,5000.,8000.,12000.,20000.,40000.,80000.})if(Top<=Step)return Step;
    return Top;
}
// A column with a rounded data end that stands square on its baseline. Negative values hang from it.
void Column(AHarborHUD& UI,double CX,double Base,double Width,double Tall,uint32 Tint,double Alpha)
{
    const double Size=FMath::Abs(Tall);if(Size<.6)return;
    const double Top=Tall>0?Base-Size:Base,R=FMath::Min3(4.,Width*.5,Size);
    UI.Round(CX-Width*.5,Top,Width,Size,R,Tint,Alpha);
    if(Size>R)UI.Rect(CX-Width*.5,Tall>0?Base-R:Base,Width,R,Tint,Alpha);
}
}
namespace
{
int BuiltFor(int Need)
{
    return Need==Tide::NeedDrink?Tea:Need==Tide::NeedEat?Cutlery:Need==Tide::NeedPlay?Swim:Need==Tide::NeedSee?Eye:Need==Tide::NeedBuy?Bag:Need==Tide::NeedSleep?Bed:Tissue;
}
int MomentIcon(int Moment,int Need)
{
    switch(Moment)
    {
    case Tide::BadQueue:return Clock;case Tide::BadPrice:return Coin;case Tide::BadStock:return Crate;case Tide::BadClosed:return Lantern;
    case Tide::BadRoom:return Bed;case Tide::BadDirt:return Bin;case Tide::BadToilet:return Tissue;case Tide::BadFar:return Pin;case Tide::BadNight:return Lantern;
    case Tide::BadNoise:return Megaphone;case Tide::BadSignal:return Wifi;case Tide::BadRain:return Rain;case Tide::BadStorm:return Storm;
    case Tide::BadUnmet:return BuiltFor(Need);default:return Bubbles;
    }
}
void ReviewsScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& Book=S.VisitorBook;
    Book.Unread=0;
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("点评"),Star);
    // The score
    UI.Round(X+24,Y+108,340,232,20,Dark);
    if(Book.Rating){UI.Txt(FString::Printf(TEXT("%.1f"),Book.Rating*.1),X+48,Y+166,62,White,0,0,1,true);UI.Rating(X+162,Y+152,29,Book.Rating*.1,true);}
    else UI.Rating(X+48,Y+160,46,0,true);
    UI.Icon(Bubbles,X+174,Y+186,24,.8);UI.Txt(N(Book.Reviews),X+192,Y+186.5,17,0xa9bcc7,0,0,1,true);
    int Count[6]={},Sum=0;
    for(const auto& Post:Book.Posts){++Count[FMath::Clamp(Post.Stars,1,5)];++Sum;}
    for(int I=5;I>=1;--I)
    {
        const double U=Y+224+(5-I)*21;UI.Txt(N(I),X+48,U,15,0xa9bcc7,0,0,1,true);UI.Icon(Star,X+66,U,14,.8);
        UI.Round(X+84,U-4,216,8,4,Petrol);
        if(Sum)UI.Round(X+84,U-4,FMath::Max(Count[I]?8.:0.,216.*Count[I]/Sum*UI.Fade),8,4,I>=4?0x14b8a6:I==3?Gold:Rust);
        UI.Txt(N(Count[I]),X+340,U,14,0xd7e2e8,2);
    }
    // What to put right first
    UI.Card(X+24,Y+354,340,330,20);
    const auto Bad=Tide::Gripes(S,3);
    for(int I=0;I<FMath::Min(4,Bad.Num());++I)
    {
        const auto& Gripe=Bad[I];const double U=Y+366+I*78;
        const bool Away=Gripe.Island!=S.Local;const auto Fix=Away?FFix{Tide::Isle[Gripe.Island],TEXT("Travel"),Gripe.Island,0}:FixFor(G,Gripe.Moment,Gripe.Info,Gripe.Place);
        const double Over=Fix.Id.IsNone()?0.:UI.Hover(X+36,U,316,70,Fix.Id,Fix.A,Fix.B,Fix.Label);
        UI.Round(X+36,U-Over*1.5,316,70,17,Soft,.65+.35*Over);UI.Dot(X+72,U+35-Over*1.5,24,Blush);UI.Icon(MomentIcon(Gripe.Moment,Gripe.Info),X+72,U+35-Over*1.5,34);
        UI.Txt(GripeText(Gripe.Moment,Gripe.Info,Gripe.Kind),X+108,U+35.5-Over*1.5,18,Ink,0,158,1,true);UI.Txt(N(Gripe.People),X+300,U+35.5-Over*1.5,20,Brick,1,40,1,true);
        if(!Fix.Id.IsNone())Arrow(UI,X+332,U+35-Over*1.5,5.5,2.8,Over>.3?Sea:Ghost,1);
    }
    if(Bad.IsEmpty())UI.Icon(Like,X+194,Y+518,120,Sum?1.:.35);
    // The posts
    const double A=X+384;
    UI.Tabs(A,Y+108,430,{TEXT("全部"),TEXT("差评"),TEXT("未回复")});
    TArray<const FTIReview*> Posts;
    for(const auto& Post:Book.Posts)if(P.Tab==0||(P.Tab==1&&Post.Stars<=3)||(P.Tab==2&&Post.Stars<=3&&!Post.Reply))Posts.Add(&Post);
    P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Posts.Num()-1)/4));
    for(int K=0;K<4&&K+P.Scroll*4<Posts.Num();++K)DrawReview(UI,*Posts[K+P.Scroll*4],A,Y+163+K*121,808,113,true);
    if(Posts.IsEmpty())UI.Icon(P.Tab?int(Like):int(Bubbles),A+404,Y+380,170,.4);
    UI.Paging(A,Y+650,808,Posts.Num(),4);
}
struct FBookLine {const TCHAR* Name;int Icon,Sum;};
void DayReport(AHarborHUD& UI)
{
    // One number, where it came from, where it went, and what tomorrow's paper says. It stands beside the town while the night goes by.
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    if(S.History.IsEmpty()){P.Show(EPage::Play);return;}
    using namespace Tide;const auto& Day=S.History[0];constexpr double Wide=500,Pad=22,In=Wide-Pad*2;
    const auto Panel=SidePanel(UI,90000+Day.Day,Wide);{const double Shift=UI.ShiftX;UI.ShiftX=0;TimePlate(UI,false);UI.ShiftX=Shift;}
    const double X=Panel.X+Pad,Right=X+In,Y=Panel.Y,Age=P.T-UI.PageSince;
    UI.Txt(TEXT("第 ")+N(Day.Day)+TEXT(" 天"),X,Y+33,25,Ink,0,0,1,true);PanelClose(UI,Panel);
    {
        const double C=Panel.X+Panel.W-74,A=UI.Hover(C-18,Y+14,36,36,TEXT("Pref"),11,1,P.Pinned?TEXT("每日自动继续"):TEXT("每日暂停结算"));
        UI.Dot(C,Y+32,17,P.Pinned?Gold:A>0?Rule:Soft);UI.Icon(Harbor::Pin,C,Y+32,22+A*2);
    }
    // Both purses
    const int Net=Day.OperatingNet(),Before=S.History.Num()>1?S.History[1].OperatingNet():0,Foreign=Day.DollarsIn-Day.DollarsOut;double U=Y+60;
    const double Count=P.Subtle?1.:Ease(Age*1.1);UI.Round(X,U,In,92,22,Dark);UI.Icon(Coin,X+44,U+46,52,1,P.Subtle?0.:(1.-Count)*180.);
    const double Long=UI.Txt(Swing(FMath::RoundToInt(Net*Count)),X+80,U+47,38,Net<0?0xff9b8d:White,0,220,1,true);
    if(S.History.Num()>1&&Net!=Before){const bool More=Net>Before;const double Q=X+98+Long;for(int I=0;I<12;++I)UI.Rect(Q-I*.75,U+(More?38+I:56-I),I*1.5+1,1.3,More?0x35d0a5:0xff8d80);UI.Hit(Q-16,U+28,32,38,NAME_None,0,0,TEXT("昨天 ")+Swing(Before));}
    UI.Icon(Dollar,Right-34,U+34,34);UI.Txt(DollarSwing(FMath::RoundToInt(Foreign*Count)),Right-58,U+35,21,Foreign<0?0xff9b8d:0x7fe0c4,2,150,1,true);
    // Neither of them is a result: a house that was bought, and money that only changed purses.
    if(const int Put=Day.Flow.IsValidIndex(Construction)?Day.Flow[Construction]:0,Turned=Day.Flow.IsValidIndex(Swapped)?Day.Flow[Swapped]:0;Put<0||Turned)
        UI.Txt((Turned?TEXT("兑换 ")+Swing(Turned):FString())+(Turned&&Put<0?TEXT("   "):TEXT(""))+(Put<0?TEXT("建造 ")+Swing(Put):FString()),Right-18,U+66,15,0xb9ced6,2,0,1,true);
    U+=104;
    // Where it came from, where it went
    auto Of=[&](std::initializer_list<int> Books){int Sum=0;for(int B:Books)if(Day.Flow.IsValidIndex(B))Sum+=Day.Flow[B];return Sum;};
    const TArray<FBookLine> All={{TEXT("税收"),Receipt,Of({Taxes})},{TEXT("房租"),Cottage,Of({Lease})},{TEXT("国民消费"),Bag,Of({Sales})},{TEXT("旅游"),Ticket,Of({Guests})},{TEXT("出口"),Container,Of({Export})},{TEXT("过境"),Ship,Of({Transit})},{TEXT("援助"),Handshake,Of({Aid,Grants})},
        {TEXT("工资"),Friends,Of({Payroll})},{TEXT("维护"),Tools,Of({Upkeep})},{TEXT("公共开支"),Heart,Of({PublicSpend})},{TEXT("进货"),Truck,Of({Costs,Freight})},{TEXT("利息"),Harbor::Bank,Of({Interest})},{TEXT("其他"),Foldout,Of({Events,Royalty,Online})}};
    for(int Side=0;Side<2;++Side)
    {
        TArray<FBookLine> Rows;for(const auto& Line:All)if(Side?Line.Sum<0:Line.Sum>0)Rows.Add(Line);Rows.StableSort([](const FBookLine& A,const FBookLine& B){return FMath::Abs(A.Sum)>FMath::Abs(B.Sum);});
        const double A=X+Side*(In*.5+4),W=In*.5-4;UI.Round(A,U,W,190,18,Soft,.62);double Most=1;for(const auto& One:Rows)Most=FMath::Max(Most,FMath::Abs(double(One.Sum)));
        for(int I=0;I<FMath::Min(5,Rows.Num());++I)
        {
            const double V=U+9+I*35,Go=P.Subtle?1.:Ease(Age*1.5-.2-I*.1);UI.Icon(Rows[I].Icon,A+22,V+17,25);UI.Txt(Rows[I].Name,A+40,V+10,14.5,Ink,0,82);UI.Txt(Tens(Rows[I].Sum),A+W-12,V+10,15.5,Side?Brick:Pine,2,92,1,true);
            UI.Round(A+40,V+22,W-52,5,2.5,Rule);UI.Round(A+40,V+22,FMath::Max(4.,(W-52)*FMath::Abs(Rows[I].Sum)/Most*Go),5,2.5,Side?Coral:Sea);
        }
        if(Rows.IsEmpty())UI.Txt(TEXT("–"),A+W*.5,U+95,20,Ghost,1);
    }
    U+=202;
    // The people
    {
        const auto& Log=S.Politics.Log;const int Grown=S.History.Num()>1?Day.Population-S.History[1].Population:0,Moved=Log.Num()>1?S.Politics.Support-Log[1]:0;const double Cw=(In-24)/4;
        const FString Values[]={N(Day.Population),N(S.Politics.Support)+TEXT("%"),N(L.Happy()),N(S.Company.Rank)};const int Changes[]={Grown,Moved,0,S.Company.LastRank-S.Company.Rank};const int Pictures[]={Friends,Harbor::Vote,MoodIcon(L.Happy()),Trophy};
        const TCHAR* Help[]={TEXT("人口"),TEXT("支持率"),TEXT("心情"),TEXT("世界排名")};const EPage To[]={EPage::Nation,EPage::Politics,EPage::Nation,EPage::Nation};const int Tabs[]={1,0,1,2};
        for(int I=0;I<4;++I)
        {
            const double A=X+I*(Cw+8),H=UI.Hover(A,U,Cw,58,TEXT("Page"),int(To[I]),Tabs[I],Help[I]);UI.Round(A,U-H*1.5,Cw,58,16,Soft,.62+.3*H);UI.Icon(Pictures[I],A+24,U+29-H*1.5,31);UI.Txt(Values[I],A+43,U+(Changes[I]?21.5:29.5)-H*1.5,19,Ink,0,Cw-46,1,true);if(Changes[I])UI.Txt(Sign(Changes[I]),A+43,U+43-H*1.5,13,GoodBad(Changes[I]),0,0,1,true);
        }
        U+=70;
    }
    // Page one of the paper
    if(const auto Sheet0=PaperOf(G,Day.Day);Sheet0.Num())
    {
        const auto& One=*Sheet0[0];const double H=UI.Hover(X,U,In,66,TEXT("Page"),int(EPage::News));UI.Round(X+3,U+3,In,66,8,0xe6e0d2);UI.Round(X,U-H*1.5,In,66,8,0xfbf8ef);UI.Icon(One.Icon,X+36,U+33-H*1.5,42);
        UI.Lines(One.Text,X+70,U+(UI.Len(One.Text,18,0,true)>In-90?21:33)-H*1.5,18,In-90,0x23201a,1.3,2,0,true);U+=80;
    }
    // The visitors that could not be served, and the one thing that would help most
    if(const FTIMarketDay* Trade=S.Market.Last.Num()?&S.Market.Last[0]:nullptr)
    {
        int Need=-1,Most=3;for(int I=0;I<CountNeeds;++I)if(const int Lost=I==NeedSleep?Trade->NoRoom:Trade->Unmet.IsValidIndex(I)?Trade->Unmet[I]:0;Lost>Most){Most=Lost;Need=I;}
        const int Kind=Need>=0?Suggest(S.Lands[0],Need):-1;
        if(Kind>=0&&!G.Locked(Kind)&&U+130<Panel.Y+Panel.Room){Trouble(UI,X,U,In,54,Angry,N(Most)+TEXT(" 名游客缺少")+NeedNames[Need],FString(),{TEXT("缺口"),TEXT("Page"),int(EPage::Tourism),0},true,false);U+=64;}
    }
    UI.Icon(SkyIcon(S.Day,S.Weather),X+22,U+26,42);UI.Txt(WeekdayName(S.Day),X+50,U+26.5,18,Ink,0,0,1,true);if(S.Politics.NextVote-S.Day<=7)UI.Chip(X+106,U+11,112,TEXT("大选 ")+N(FMath::Max(0,S.Politics.NextVote-S.Day))+TEXT(" 天"),Butter,Umber,30);else if(S.Negative)UI.Chip(X+106,U+11,64,TEXT("负债"),Blush,Brick,30);
    UI.PageButton(Right-236,U+2,86,48,TEXT("财政"),EPage::Treasury,-1,OnLight);UI.Button(Right-142,U+2,142,48,TEXT("继续"),TEXT("Back"),0,0,Primary,Sun);
    PanelEnds(UI,Panel,U+66);
}
}
namespace Harbor
{
FString GripeText(int Moment,int Need,int Kind)
{
    const FString Shop=Kind>=0&&Kind<Tide::CountKinds?FString(Tide::Plans[Kind].Label):FString();
    static const TCHAR* Lacks[]={TEXT("缺少餐饮"),TEXT("缺少饮品"),TEXT("缺少娱乐"),TEXT("缺少景点"),TEXT("缺少购物"),TEXT("客房不足"),TEXT("缺少公厕")};
    switch(Moment)
    {
    case Tide::BadQueue:return Shop.IsEmpty()?FString(TEXT("排队过久")):Shop+TEXT("排队");
    case Tide::BadPrice:return Shop.IsEmpty()?FString(TEXT("定价偏高")):Shop+TEXT("偏贵");
    case Tide::BadStock:return Shop.IsEmpty()?FString(TEXT("商品缺货")):Shop+TEXT("缺货");
    case Tide::BadClosed:return Shop.IsEmpty()?FString(TEXT("店铺打烊")):Shop+TEXT("已打烊");
    case Tide::BadUnmet:return Lacks[FMath::Clamp(Need,0,6)];
    case Tide::BadRoom:return TEXT("客房不足");
    case Tide::BadDirt:return TEXT("垃圾堆积");
    case Tide::BadToilet:return TEXT("缺少公厕");
    case Tide::BadFar:return TEXT("路途过远");
    case Tide::BadNight:return TEXT("缺少夜生活");
    case Tide::BadNoise:return TEXT("噪音扰客");
    case Tide::BadSignal:return TEXT("缺少信号");
    case Tide::BadRain:return TEXT("雨天无去处");
    case Tide::BadStorm:return TEXT("大风停航");
    default:return TEXT("其他");
    }
}
FFix FixFor(const FSim& G,int Moment,int Need,int Place)
{
    const auto& L=G.Here();
    const auto* B=Place?L.ById(Place):nullptr;
    if(B&&!B->Owner&&Tide::Sells(B->Kind))
    {
        if(Moment==Tide::BadQueue)return {TEXT("增派员工"),TEXT("Store"),Place,2};
        if(Moment==Tide::BadPrice)return {TEXT("价格"),TEXT("Store"),Place,0};
        if(Moment==Tide::BadStock)return {TEXT("菜单"),TEXT("Store"),Place,0};
        if(Moment==Tide::BadClosed)return {TEXT("营业时间"),TEXT("Store"),Place,2};
    }
    switch(Moment)
    {
    case Tide::BadPrice:return {TEXT("价格"),TEXT("Page"),int(EPage::Stores),0};
    case Tide::BadStock:return {TEXT("菜单"),TEXT("Page"),int(EPage::Stores),0};
    case Tide::BadClosed:return {TEXT("营业时间"),TEXT("Page"),int(EPage::Stores),2};
    case Tide::BadUnmet:case Tide::BadRoom:case Tide::BadNight:case Tide::BadRain:return {TEXT("缺口"),TEXT("Page"),int(EPage::Tourism),0};
    case Tide::BadToilet:case Tide::BadDirt:case Tide::BadFar:case Tide::BadSignal:return {TEXT("公共服务"),TEXT("Page"),int(EPage::Nation),0};
    default:return {};
    }
}
void DrawReview(AHarborHUD& UI,const FTIReview& Post,double X,double Y,double Width,double Height,bool Answer)
{
    const auto& G=UI.Captain->Game;
    UI.Card(X,Y,Width,Height,16);
    // Everybody has a face that fits their age.
    const int Band=Post.Type==Tide::Retired6?96:0;
    UI.Dot(X+40,Y+38,27,0xe6f3f5);
    const bool Known=Post.Regular>0&&Post.Regular<=Tide::CountRegulars;
    UI.Face(Known?Tide::Regulars[Post.Regular-1].Face:Band+Post.Look%48,X+40,Y+37,52);
    const FString Name=Known?FString(Tide::Regulars[Post.Regular-1].Name):Tide::GuestName(Post.Type,Post.Look);
    const double Long=UI.Txt(Name,X+78,Y+23,17,Ink,0,190,1,true);
    if(Known)UI.Icon(Love,X+100+Long,Y+23,24);else
    UI.Chip(X+88+Long,Y+12,UI.Len(Tide::GuestTypes[Post.Type].Label,13,0,true)+18,Tide::GuestTypes[Post.Type].Label,Soft,Muted,22);
    const int Shown=Post.Gained?Post.Gained:Post.Stars;
    UI.Rating(X+77,Y+48,17,Shown);
    FString Where=Post.Day==G.S.Day?FString(TEXT("今天")):Post.Day==G.S.Day-1?FString(TEXT("昨天")):N(G.S.Day-Post.Day)+TEXT(" 天前");
        UI.Txt(Where,X+174,Y+48.5,14,Muted);
    const bool Low=Post.Stars<=3;
    const double Room=Width-(Answer&&Low&&!Post.Reply?330:!Answer&&Low?142:96);
    UI.Lines(Tide::ReviewText(G,Post),X+78,Y+(Height>100?73:70),16.5,Room,Ink,1.4,Post.Reply?1:2);
    if(Post.Reply){UI.Round(X+78,Y+Height-24,3,16,1.5,Sea);UI.Txt(Tide::ReplyText(Post),X+88,Y+Height-16,14.5,0x0b7d73,0,Width-110);}
    if(Answer&&Low&&!Post.Reply)
    {
        const double R=X+Width-232;
        UI.Button(R,Y+12,218,Height*.5-15,TEXT("退款 ")+Tens(Tide::RefundFor(Post)),TEXT("Answer"),Post.Id,Tide::ReplySorry,Primary,-1,true,TEXT("评分 +1~2 星"));
        UI.Button(R,Y+Height*.5+3,105,Height*.5-15,TEXT("解释"),TEXT("Answer"),Post.Id,Tide::ReplyExplain,OnLight,-1,true,TEXT("45% 概率 +1 星"));
        UI.Button(R+113,Y+Height*.5+3,105,Height*.5-15,TEXT("回怼"),TEXT("Answer"),Post.Id,Tide::ReplyArgue,OnLight,-1,true,TEXT("人气 +，可能 −1 星"));
    }
    else if(!Answer&&Low)UI.Icon(MomentIcon(Post.Moment,Post.Info),X+Width-36,Y+Height*.5,38,.9);
}
TArray<FAlert> Alerts(const FSim& G)
{
    TArray<FAlert> Out;
    const auto& L=G.Here();const auto& S=G.S;
    const auto Crowd=CrowdOf(G);
    if(const double Gap=S.Treasury.Pegged?double(S.Treasury.Fair)/FMath::Max(1,S.Treasury.Course)-1.:0.;Gap>.06)Out.Add({Harbor::Bank,TEXT("汇率高估 ")+N(FMath::RoundToInt32(Gap*100))+TEXT("%"),{TEXT("央行"),TEXT("Page"),int(EPage::Treasury),2},Gap>.12?78:44,false});
    if(const double Up=Tide::Inflation(G);Up>.035&&S.Treasury.Rate<14)Out.Add({Trend,TEXT("物价上涨 ")+N(FMath::RoundToInt32(Up*100))+TEXT("%"),{TEXT("央行"),TEXT("Page"),int(EPage::Treasury),2},Up>.08?76:46,false,true});
    if(const int Left=Tide::NextKingTide(S.Day)-S.Day;Left<=3)if(const int Wet=Tide::WetSoon(G))Out.Add({Harbor::Wave,(Left?N(Left)+TEXT(" 天后大潮，"):FString(TEXT("今日大潮，")))+N(Wet)+TEXT(" 栋进水"),{TEXT("查看"),TEXT("Page"),int(EPage::Weather),0},Left?58:74,false});
    if(S.Economy.Shut>=S.Day)Out.Add({Harbor::Bank,TEXT("银行停业"),{TEXT("银行"),TEXT("Page"),int(EPage::Economy),4},96});
    else if(S.Economy.Trust<40)Out.Add({Harbor::Bank,TEXT("银行挤兑"),{TEXT("银行"),TEXT("Page"),int(EPage::Economy),4},94});
    if(S.Economy.Strike>=S.Day)Out.Add({Megaphone,TEXT("公务员罢工"),{TEXT("就业"),TEXT("Page"),int(EPage::Economy),2},92});
    if(Tide::MatchToday(G)){const int Rival=Tide::RivalOf(G,S.Team.Round);Out.Add({Rugby,FString(TEXT("国家队迎战"))+Tide::CountryNames[Rival],{TEXT("观赛"),TEXT("Page"),int(EPage::Match),0},86,false});}
    if(const auto* Affair=Tide::AffairNow(G);Affair&&S.Affairs.Answered<0)Out.Add({Affair->Picture,FString(Affair->Who)+TEXT("：")+Affair->Title,{TEXT("批示"),TEXT("Page"),int(EPage::Event),0},88,false});
    if(const auto& Q=S.Storm;Q.Phase!=Tide::StormNone)
    {
        const int Left=S.Local==0?Tide::LooseLeft(Q):0;const FFix Go{FString(),TEXT("Page"),int(EPage::Weather),0};
        if(Q.Unread)Out.Add({Harbor::Storm,TEXT("台风已过"),Go,99,false});
        else if(Tide::StormEye(S))Out.Add({Harbor::Storm,Left?FString::Printf(TEXT("风眼期，%d 处未加固"),Left):FString(TEXT("风眼期")),Go,99});
        else if(Q.Phase==Tide::StormLanding)Out.Add({Harbor::Storm,TEXT("台风过境"),Go,99});
        else if(Q.Phase==Tide::StormWatch)Out.Add({Harbor::Storm,Q.Lands-S.Day<=1&&Left?FString::Printf(TEXT("明日台风，%d 处未加固"),Left):FString::Printf(TEXT("台风 %s %d%%"),Tide::WeekdayName(Q.Lands),Q.Odds),Go,97});
        else if(Left)Out.Add({Bin,FString::Printf(TEXT("%d 处断枝待清"),Left),Go,40});
    }
    const auto& Alarm=S.Alarms;const auto& Vote_=S.Politics;const auto& World=S.Abroad;
    if(Alarm.Fires.Num())if(const auto* B=S.Lands[Alarm.Fires[0].Island].ById(Alarm.Fires[0].Place))Out.Add({Flame,FString(Tide::Plans[B->Kind].Label)+TEXT("起火"),{TEXT("消防站"),Tide::EngineFor(G,Alarm.Fires[0].Island,B->Cell)?FName(TEXT("Inspect")):FName(TEXT("Page")),Tide::EngineFor(G,Alarm.Fires[0].Island,B->Cell)?B->Id:int(EPage::Nation),0},98});
    if(Alarm.Fever)Out.Add({HospitalIcon,Alarm.Sprayed?FString(TEXT("登革热消杀中")):FString(TEXT("爆发登革热")),Alarm.Sprayed?FFix{TEXT("国民"),TEXT("Page"),int(EPage::Nation),1}:FFix{TEXT("灭蚊 $")+N(Tide::SprayCost*10),TEXT("Spray"),0,0},94});
    if(S.Wallet<0)Out.Add({Coin,TEXT("国库赤字"),{TEXT("债务"),TEXT("Page"),int(EPage::Treasury),3},97,true,true});
    // What an ordinary day costs. One day alone would count the power station that was bought on it
    int Out0=0;if(const int Days=FMath::Min(4,S.History.Num());Days>2){for(int I=0;I<Days;++I)Out0+=S.History[I].DollarsOut;Out0/=Days;}
    if(S.Treasury.Reserves<FMath::Max(60,Out0*4))Out.Add({Dollar,TEXT("外汇告急"),{TEXT("外汇"),TEXT("Page"),int(EPage::Treasury),1},93,true,true});
    if(Tide::Campaigning(G))Out.Add({Harbor::Vote,FMath::CountBits(uint32(Vote_.Chosen))?FString(TEXT("大选竞选中")):FString(TEXT("竞选承诺未定")),{TEXT("竞选"),TEXT("Page"),int(EPage::Election),0},91,false});
    if(World.Council)Out.Add({Globe2,TEXT("国际大会召开"),{TEXT("出席"),TEXT("Page"),int(EPage::Envoy),0},90,false});
    else if(World.Visit)Out.Add({EmbassyIcon,FString(Tide::CountryNames[World.Visit-1])+TEXT("大使来访"),{TEXT("接见"),TEXT("Page"),int(EPage::Envoy),0},90,false});
    if(S.Transit.CableCut)Out.Add({Wifi,TEXT("海底电缆中断"),{TEXT("抢修"),TEXT("Page"),int(EPage::Transit),0},89});
    {
        // The two services that fall short most, with the building that helps
        TArray<TPair<double,int>> Short;for(int I=0;I<Tide::CountServices;++I)if(I!=Tide::ServHomes&&S.Services.Demand.IsValidIndex(I)&&S.Services.Demand[I]>0)
        {
            const bool Now=I==Tide::ServPower||I==Tide::ServWater;const double Have=Now?(I==Tide::ServPower?double(L.Power)/FMath::Max(1,L.Demand):double(L.Capacity)/FMath::Max(1,L.Used)):double(S.Services.Supply[I])/S.Services.Demand[I];
            if(Have<(Now?1.:S.Day<6?.3:.8))Short.Add({Have-(Now?1.:0.),I});
        }
        Short.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});static const int Icons_[Tide::CountServices]={Bolt,Drop,Bin,Truck,Wifi,Cottage,HospitalIcon,SchoolCap,PoliceIcon,Plane};
        for(int I=0;I<FMath::Min(2,Short.Num());++I){const int Which=Short[I].Value;const bool Now=Which==Tide::ServPower||Which==Tide::ServWater;if(Tide::ServiceKind(G,Which)>=0)Out.Add({Icons_[Which],FString(Tide::ServiceNames[Which])+TEXT("不足"),{TEXT("国情"),TEXT("Page"),int(EPage::Nation),0},Now?96:63-I*8,true,true});}
    }
    for(const auto& D:Vote_.Demands)if(D.Due-S.Day<=3){Out.Add({Megaphone,FString(Tide::FactionNames[D.Faction])+TEXT("：")+DemandText(D).Left(11),DemandFix(D),74});break;}
    if(S.Trade.Offers.Num())Out.Add({Handshake,FString(Tide::CountryNames[S.Trade.Offers[0].Country])+TEXT("求购")+Tide::Goods[S.Trade.Offers[0].Item].Label,{TEXT("长单"),TEXT("Page"),int(EPage::Trade),1},56,false});
    {
        int Jobless=0,Grown=0;for(const auto& R:L.People)if(R.Adult()){++Grown;Jobless+=!R.Work&&!R.Sick;}
        if(Grown>12&&Jobless*7>Grown)Out.Add({Recruit,TEXT("失业 ")+N(Jobless),{TEXT("国民"),TEXT("Page"),int(EPage::Nation),1},66,true,true});
        if(L.ImmigrantVacancy()<=0&&L.Happy()>55&&S.Day>2)Out.Add({Cottage,TEXT("住房已满"),{TEXT("住房"),TEXT("Page"),int(EPage::Economy),3},61,true,true});
    }
    for(int I=0;I<S.Aviation.Routes.Num();++I)if(const auto& R=S.Aviation.Routes[I];S.Day-R.Since>7&&R.Filled<Tide::RouteNeeds(R)){Out.Add({Plane,FString(Tide::CountryNames[R.Country])+TEXT("航线上座率低"),{TEXT("航线"),TEXT("Page"),int(EPage::Tourism),1},64});break;}
    int Idle=0;
    for(const auto& B:L.Places)Idle+=!B.Owner&&Tide::Sells(B.Kind)&&B.Hours<=0&&B.Online&&Tide::Plans[B.Kind].Jobs&&!B.Jobs;
    for(const auto& B:L.Places)
    {
        if(B.Owner||!Tide::Sells(B.Kind))continue;
        const auto* Shop=Tide::ShopOf(S,B);if(!Shop||B.Hours>0||!B.Online)continue;
        const auto& Name=Tide::Plans[B.Kind].Label;
        if(Tide::Plans[B.Kind].Jobs&&!B.Jobs)
        {
            // One line however many doors are shut
            if(Idle>0)Out.Add({Recruit,Idle>1?N(Idle)+TEXT(" 家店缺人"):FString(Name)+TEXT("缺人"),FFix{TEXT("员工"),TEXT("Store"),B.Id,2},80});
            Idle=0;
        }
        else if(const int Waiting=Crowd.Waiting.FindRef(B.Id);Waiting>=7)Out.Add({Clock,FString(Name)+TEXT("排队 ")+N(Waiting),{TEXT("增派员工"),TEXT("Store"),B.Id,2},50+Waiting});
        else if(const int Product=SoldOut(L,*Shop);Product>=0)Out.Add({Crate,FString(Tide::Products[Product].Label)+TEXT("缺货"),{Name,TEXT("Store"),B.Id,0},60});
    }
    // People at a locked door, and a shop that has been losing money for days: only the worst of each, the rest can wait.
    {
        const FTIShop* Locked=nullptr;const FTIShop* Losing=nullptr;int Most=0,Worst=0;
        for(const auto& Shop:S.Market.Shops)if(const auto* B=Shop.Island==S.Local?L.ById(Shop.Place):nullptr;B&&!B->Owner&&B->Ready())
        {
            auto Turned=[](const FTIShopDay& Day){return Day.Lost.IsValidIndex(Tide::LossClosed)?Day.Lost[Tide::LossClosed]:0;};
            const int Away=FMath::Max(Turned(Shop.Today),Shop.Past.Num()?Turned(Shop.Past[0]):0);if(Away>Most&&Shop.Shift!=Tide::ShiftAll&&B->Jobs){Most=Away;Locked=&Shop;}
            if(Shop.Past.Num()<4)continue;int Sum=0;bool Always=true;for(int I=0;I<4;++I){Sum+=Shop.Past[I].Net();Always&=Shop.Past[I].Net()<0;}
            if(Always&&Sum<Worst){Worst=Sum;Losing=&Shop;}
        }
        if(Locked&&Most>=12)Out.Add({Lantern,FString(Tide::Plans[L.ById(Locked->Place)->Kind].Label)+FString::Printf(TEXT("打烊，流失 %d"),Most),{TEXT("营业时间"),TEXT("Store"),Locked->Place,2},55});
        if(Losing&&Worst<=-800)Out.Add({Trend,FString(Tide::Plans[L.ById(Losing->Place)->Kind].Label)+TEXT("连续亏损"),{TEXT("数据"),TEXT("Store"),Losing->Place,1},38});
    }
    if(L.Waste>=30)Out.Add({Bin,TEXT("垃圾过多"),{TEXT("国情"),TEXT("Page"),int(EPage::Nation),0},62});
    int Bad=0;for(const auto& Post:S.VisitorBook.Posts){if(Post.Day<S.Day-2)break;Bad+=Post.Stars<=2&&!Post.Reply;}
    if(Bad>=3)Out.Add({Dislike,N(Bad)+TEXT(" 条差评待回"),{TEXT("回复"),TEXT("Page"),int(EPage::Reviews),2},45});
    Out.StableSort([](const FAlert& A,const FAlert& B){return A.Weight>B.Weight;});
    return Out;
}
bool ShopCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;
    if(Id==TEXT("Store")){if(P.Page==EPage::Stores&&!B){P.Focus=A;return true;}P.Focus=A;P.Show(EPage::Stores,A,B);return true;}
    if(Id==TEXT("ShopPrice")){Tide::SetPrice(G,A,B);return true;}
    if(Id==TEXT("ShopShift")){Tide::SetShift(G,A,B);return true;}
    if(Id==TEXT("ShopItem")){Tide::ToggleProduct(G,A,B);return true;}
    if(Id==TEXT("ShopSpecial")){Tide::SetSpecial(G,A,B);return true;}
    if(Id==TEXT("ShopManager")){Tide::SetManager(G,A,B);return true;}
    if(Id==TEXT("ShopAdd")){Tide::InstallAddOn(G,A,B);return true;}
    if(Id==TEXT("ShopAuto")){Tide::SetAutoBuy(G,A,B!=0);return true;}
    if(Id==TEXT("Answer")){Tide::ReplyTo(G,A,B);return true;}
    return false;
}
bool ShopPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Stores){StoreScreen(UI);return true;}
    if(Page==EPage::Reviews){ReviewsScreen(UI);return true;}
    if(Page==EPage::Closing){DayReport(UI);return true;}
    return false;
}
// Over the doors: money coming in, queues, and shops that cannot serve anybody.
void ShopSigns(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    auto* PC=UI.GetOwningPlayerController();
    if(!PC||P.LiveZoom>12500.)return;
    auto Project=[&](FVector2D At,double Height,FVector2D& Out)
    {
        if(!PC->ProjectWorldLocationToScreen(Tide::WorldAt(L.Id,At,Height),Out))return false;
        Out/=UI.Sc;return Out.X>40&&Out.X<UI.W-40&&Out.Y>90&&Out.Y<UI.H-120;
    };
    struct FPop {int Place=0,Yuan=0;double Born=0;};
    static TArray<FPop> Pops;static int LastSerial=0;static double LastTime=0;
    if(P.T<LastTime||P.T>LastTime+2.){Pops.Reset();if(G.Recent.Num())LastSerial=G.Recent.Last().Serial;}
    LastTime=P.T;
    for(const auto& E:G.Recent)
    {
        if(E.Serial<=LastSerial)continue;
        LastSerial=E.Serial;
        if(E.Kind!=Tide::EHappen::ShopSale||E.Island!=S.Local||E.B<=0)continue;
        auto* Same=Pops.FindByPredicate([&](const FPop& Pop){return Pop.Place==E.Id&&P.T-Pop.Born<.55;});
        if(Same)Same->Yuan+=E.B;else Pops.Add({E.Id,E.B,P.T});
    }
    Pops.RemoveAll([&](const FPop& Pop){return P.T-Pop.Born>1.7;});
    const auto Crowd=CrowdOf(G);
    for(const auto& B:L.Places)
    {
        if(!Tide::Sells(B.Kind)||B.Hours>0)continue;
        const auto* Shop=Tide::ShopOf(S,B);if(!Shop)continue;
        FVector2D V;const double Height=Tide::Plans[B.Kind].Jobs?330+B.Level*70:200;
        const int Waiting=Crowd.Waiting.FindRef(B.Id);
        const bool Hovered=P.Hover.Place==B.Id&&P.MouseOK;
        const bool NoStaff=!B.Owner&&B.Online&&Tide::Plans[B.Kind].Jobs&&!B.Jobs;
        const bool Empty=!B.Owner&&B.Online&&!NoStaff&&SoldOut(L,*Shop)>=0;
        if(!Hovered&&!NoStaff&&!Empty&&Waiting<5)continue;
        if(!Project(Tide::Pt(B.Cell),Height,V))continue;
        if(Hovered)
        {
            const auto State=StateIn(G,L,B,*Shop,Crowd);
            const FString Line=State.Text+TEXT("  ")+N(Shop->Today.Revenue);
            const double Wide=FMath::Max(UI.Len(Tide::Plans[B.Kind].Label,17,0,true),UI.Len(Line,14.5))+34;
            UI.Box(V.X-Wide*.5,V.Y-50,Wide,50,14,Fresh);
            UI.Txt(Tide::Plans[B.Kind].Label,V.X,V.Y-33,17,Ink,1,Wide-20,1,true);
            UI.Txt(Line,V.X,V.Y-13,14.5,Muted,1,Wide-20);
            continue;
        }
        const double Lift=P.Subtle?0:FMath::Sin(P.T*2.3+B.Id)*2.5;
        if(NoStaff||Empty)
        {
            UI.Shade(V.X-19,V.Y-38+Lift,38,36,18,.22);UI.Dot(V.X,V.Y-20+Lift,19,Rust);UI.Dot(V.X,V.Y-20+Lift,16.5,Fresh);
            UI.Icon(NoStaff?Recruit:Crate,V.X,V.Y-20+Lift,27);
        }
        else
        {
            UI.Shade(V.X-30,V.Y-36+Lift,60,30,15,.22);UI.Round(V.X-30,V.Y-36+Lift,60,30,15,Gold);
            UI.Icon(Friends,V.X-14,V.Y-21+Lift,24);UI.Txt(N(Waiting),V.X+13,V.Y-21+Lift,16,0x4a3200,1,28,1,true);
        }
    }
    for(const auto& Pop:Pops)
    {
        const auto* B=L.ById(Pop.Place);FVector2D V;
        if(!B||!Project(Tide::Pt(B->Cell),260+B->Level*60,V))continue;
        const double Age=(P.T-Pop.Born)/1.7,Alpha=FMath::Clamp((1.-Age)*2.6,0.,1.)*FMath::Clamp(Age*9.,0.,1.);
        const FString Text=TEXT("+")+N(Pop.Yuan);
        const double Wide=UI.Len(Text,17,0,true)+38,U=V.Y-24-46*(1.-FMath::Pow(1.-Age,2.4));
        UI.Round(V.X-Wide*.5,U-14,Wide,28,14,Fresh,.94*Alpha);
        UI.Icon(Coin,V.X-Wide*.5+17,U,22,Alpha);
        UI.Txt(Text,V.X+10,U,17,Amber,1,Wide,Alpha,true);
    }
}
}
