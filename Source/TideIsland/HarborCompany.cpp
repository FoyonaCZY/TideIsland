#include "HarborCompany.h"
#include "IslandClimate.h"
#include "HarborKit.h"
#include "IslandAbroad.h"
#include "IslandAviation.h"
#include "IslandPolitics.h"
#include "IslandSea.h"
#include "HarborHUD.h"
#include "HarborShops.h"
#include "IslandCompany.h"
#include "IslandFestival.h"
#include "IslandShops.h"
#include "IslandSupply.h"
#include "IslandVisitors.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr uint32 Teal=0x0d9f92;
void Heading(AHarborHUD& UI,double X,double Y,const FString& Text,double Width=400){UI.Txt(Text,X,Y,18.5,Ink,0,Width,1,true);}
void ChartTab(AHarborHUD& UI,double X,double Y,const FSim& G)
{
    const auto& S=G.S;const auto& C=S.Company;
    const auto Order=Tide::Chart(G);
    const int Own=Tide::OwnScore(G),Pace=Tide::RankOf(S,Own);
    UI.Card(X+24,Y+163,560,521,20);
    // The top, and the neighbourhood we live in
    TArray<int> Rows;
    if(C.Rank<=10)for(int I=0;I<10;++I)Rows.Add(I);
    else {for(int I=0;I<4;++I)Rows.Add(I);Rows.Add(-1);for(int I=C.Rank-3;I<C.Rank+2;++I)if(Order.IsValidIndex(I))Rows.Add(I);}
    double Top=1;for(int Score:C.Rivals)Top=FMath::Max(Top,double(Score));
    for(int Row=0;Row<Rows.Num();++Row)
    {
        const double U=Y+179+Row*49;
        if(Rows[Row]<0){for(int I=0;I<3;++I)UI.Dot(X+290+I*14,U+22,3,Ghost);continue;}
        const int Who=Order[Rows[Row]],Rank=Rows[Row]+1;const bool Us=Who<0;
        const int Score=Us?Own:C.Rivals[Who];
        if(Us)UI.Round(X+36,U,536,44,13,Leaf);
        if(Rank<=3)UI.Icon(Rank==1?Crown:Medal,X+66,U+22,34,Rank==3?.85:1.);
        else UI.Txt(N(Rank),X+66,U+22,20,Us?0x0b7d73:Muted,1,40,1,true);
        UI.Txt(Us?S.Nation.Name:FString(Tide::RivalName(Who)),X+100,U+22,17.5,Us?0x0b7d73:Ink,0,190,1,Us||Rank<=3);
        const double Long=FMath::Max(6.,176.*Score/Top*UI.Fade);
        UI.Round(X+306,U+17,Long,10,4,Us?Teal:0xc4d0d7);
        UI.Txt(N(Score),X+560,U+22,15.5,Muted,2,70,1,Us);
        if(Us&&C.Rank!=C.LastRank)
        {
            const bool Up=C.Rank<C.LastRank;
            UI.Txt((Up?TEXT("↑"):TEXT("↓"))+N(FMath::Abs(C.LastRank-C.Rank)),X+500,U+22,15,Up?0x0b7d73:Red,1,0,1,true);
        }
    }
    const double R=X+600;
    UI.Round(R,Y+163,592,150,20,Dark);
    UI.Txt(TEXT("排名"),R+28,Y+194,17,0xa9bcc7,0,0,1,true);
    const double Wide=UI.Txt(N(C.Rank),R+26,Y+248,66,White,0,0,1,true);
    (void)Wide;
    {const TCHAR* Names_[]={TEXT("上周"),TEXT("最高"),TEXT("预计")};const int Ranks[]={C.LastRank,C.BestRank,Pace};for(int I=0;I<3;++I){const double Q=R+230+I*118;UI.Txt(Names_[I],Q,Y+206,15.5,0xa9bcc7);UI.Txt(N(Ranks[I]),Q,Y+246,34,I==2?(Pace<C.Rank?0x7fe0d3:Pace>C.Rank?0xffb0a6:0xd7e2e8):0xd7e2e8,0,0,1,true);}}
    // What the score is made of
    UI.Card(R,Y+327,592,214,20);
    Heading(UI,R+22,Y+354,TEXT("得分"));
    const int Days=(S.Day-1)%7,Guests=FMath::RoundToInt(C.LastWeek*(7-Days)/7.+C.WeekGuests),Stars_=S.VisitorBook.Rating?FMath::Max(-60,(S.VisitorBook.Rating-30)*8):0;
    const int Icons_[]={Ticket,Flame,Star};
    const FString Names[]={TEXT("本周游客"),TEXT("人气"),TEXT("评分")};
    const FString Notes[]={N(Guests),N(S.Fame)+TEXT(" ×4"),S.VisitorBook.Rating?FString::Printf(TEXT("%.1f"),S.VisitorBook.Rating*.1):FString(TEXT("–"))};
    const int Points[]={Guests,S.Fame*4,Stars_};
    double Most=60;for(int V:Points)Most=FMath::Max(Most,double(V));
    for(int I=0;I<3;++I)
    {
        const double U=Y+394+I*48;
        UI.Icon(Icons_[I],R+42,U,31);
        UI.Txt(Names[I],R+68,U-9,16.5,Ink,0,160,1,true);UI.Txt(Notes[I],R+68,U+11,14,Muted,0,232);
        UI.Round(R+310,U-6,FMath::Max(3.,190.*FMath::Abs(Points[I])/Most*UI.Fade),12,4,Points[I]<0?0xee5245:Teal);
        UI.Txt(Sign(Points[I]),R+572,U,17,Points[I]<0?Red:Ink,2,80,1,true);
    }
    // The next one to beat
    UI.Card(R,Y+555,592,129,20);
    const int Above=C.Rank>1&&Order.IsValidIndex(C.Rank-2)?Order[C.Rank-2]:-1;
    if(Above>=0)
    {
        const int Gap=C.Rivals[Above]-Own+1;
        UI.Icon(Trophy,R+58,Y+619,72);
        UI.Txt(Tide::RivalName(Above),R+108,Y+594,21,Ink,0,460,1,true);
        UI.Txt(Gap>0?TEXT("还差 ")+N(Gap)+TEXT(" 分"):FString(TEXT("已超过")),R+108,Y+628,18,Gap>0?Amber:0x0b7d73,0,460,1,true);
    }
    else
    {
        UI.Icon(Crown,R+58,Y+619,72);
        UI.Txt(TEXT("世界第一"),R+108,Y+612,24,Ink,0,460,1,true);
    }
}
void PromoTab(AHarborHUD& UI,double X,double Y,const FSim& G)
{
    const auto& S=G.S;const auto& L=G.Here();
    const int Pictures[]={Ticket,Megaphone,Camera};
    for(int I=0;I<Tide::CountPromos;++I)
    {
        const auto& Promo=Tide::Promos[I];const FString State=Tide::PromoState(S,I);
        const double A=X+24+I*392,U=Y+163;
        UI.Card(A,U,376,300,20);
        UI.Round(A+14,U+14,348,118,15,I==0?0xfff1cc:I==1?0xffe3df:0xdcebfd);
        UI.Icon(Pictures[I],A+188,U+74,96);
        UI.Txt(Promo.Label,A+188,U+162,23,Ink,1,330,1,true);
        UI.Lines(Promo.Info,A+188,U+193,16,322,Muted,1.45,2,1);
        const bool Can=State.IsEmpty()&&S.Wallet>=Promo.Cost;
        UI.Button(A+24,U+236,328,46,State.IsEmpty()?(Promo.Cost?Tens(Promo.Cost):FString(TEXT("免费"))):State,TEXT("Promote"),I,0,Primary,-1,Can);
    }
    // Is it worth it? Seats on the ferry are the hard limit.
    const int Wish=FMath::RoundToInt(Tide::Demand(G,L,S.Day+1,G.Forecast(S.Day+1))),Seats=Tide::BoatSeats(L);
    UI.Card(X+24,Y+479,1168,205,20);
    Heading(UI,X+48,Y+508,TEXT("明日船位"));
    const double Left=X+48,Span=760,Most=FMath::Max3(20.,Wish*1.15,Seats*1.15);
    UI.Txt(TEXT("需求"),Left,Y+550,16,Muted);UI.Txt(TEXT("运力"),Left,Y+590,16,Muted);
    UI.Round(Left+76,Y+541,Span,18,6,Soft);UI.Round(Left+76,Y+581,Span,18,6,Soft);
    UI.Round(Left+76,Y+541,FMath::Max(8.,Span*Wish/Most*UI.Fade),18,6,Wish>Seats?0xee5245:Teal);
    UI.Round(Left+76,Y+581,FMath::Max(8.,Span*Seats/Most*UI.Fade),18,6,0x8fa3af);
    UI.Txt(N(Wish),Left+92+Span,Y+550.5,18,Ink,0,80,1,true);UI.Txt(N(Seats),Left+92+Span,Y+590.5,18,Ink,0,80,1,true);
    UI.Icon(Tide::SkyIcon(S.Day+1,G.Forecast(S.Day+1)),Left+14,Y+640,34);UI.Txt(Tide::WeekdayName(S.Day+1),Left+38,Y+640.5,17,Muted,0,0,1,true);if(S.Company.Trend>1)UI.Chip(Left+100,Y+625,70,TEXT("热搜"),Blush,0xb3322f,30);if(Wish>Seats)UI.Chip(Left+(S.Company.Trend>1?182:100),Y+625,100,TEXT("船位不足"),Butter,0x8a5a00,30);
    if(Wish*10>Seats*8)
    {
        const auto* Port=L.Places.FindByPredicate([](const auto& B){return B.Kind==Tide::Station;});
        UI.Button(X+986,Y+596,182,48,Port?TEXT("升级码头"):TEXT("建造码头"),Port?FName(TEXT("Inspect")):FName(TEXT("Plan")),Port?Port->Id:int(Tide::Station),0,Primary,Boat);
    }
}
void MarketingScreen(AHarborHUD& UI)
{
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("推广"),Megaphone);PromoTab(UI,X,Y-46,UI.Captain->Game);
}
void WholesaleScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("批发"),Truck);{UI.Icon(Crate,X+196,Y+46,30);const double Q=UI.Txt(Ratio(L.StockTotal(),L.StockCap()),X+216,Y+47,18,Muted,0,0,1,true);UI.Icon(Coin,X+250+Q,Y+46,30);UI.Txt(Tens(S.Wallet),X+270+Q,Y+47,18,Muted,0,0,1,true);}
    TArray<int> Items;for(int I=0;I<Tide::CountItems;++I)if(Tide::Storable(I)&&I!=Tide::Pearl)Items.Add(I);
    if(!Items.Contains(P.Pick))P.Pick=Items[0];
    // How much every shop and works on the island uses, so the shelf shows what is about to run out.
    TMap<int,int> Users;
    for(const auto& Shop:S.Market.Shops)if(Shop.Island==S.Local)for(int Product:Shop.Menu)
        for(int Item:{Tide::Products[Product].ItemA,Tide::Products[Product].ItemB})if(Item>=0)++Users.FindOrAdd(Item);
    for(const auto& B:L.Places)if(B.Ready())
    {
        for(int R=0;R<Tide::RecipeCount;++R)if(Tide::Recipes[R].Kind==B.Kind){++Users.FindOrAdd(Tide::Recipes[R].A);if(Tide::Recipes[R].B>=0)++Users.FindOrAdd(Tide::Recipes[R].B);}
        if(B.Kind==Tide::Shipyard){++Users.FindOrAdd(Tide::SteelSheet);++Users.FindOrAdd(Tide::MachineParts);}
    }
    for(int I=0;I<Items.Num();++I)
    {
        const int Item=Items[I];const double A=X+24+(I%7)*112,U=Y+104+(I/7)*110;
        const double Over=UI.Hover(A,U,104,102,TEXT("Select"),Item);
        UI.Card(A,U,104,102,15,Over,P.Pick==Item);
        UI.Good(Item,A+52,U+34-Over*2,50);
        UI.Txt(Tide::Goods[Item].Label,A+52,U+70,14,Ink,1,96,1,true);
        const int Stock=L.Stocks[Item],Coming=Tide::OnTheWay(G,S.Local,Item);
        UI.Txt(N(Stock)+(Coming?TEXT(" + ")+N(Coming):FString()),A+52,U+89,13.5,Users.Contains(Item)&&Stock<3?Red:Muted,1,94,1,Users.Contains(Item)&&Stock<3);
        if(Tide::FloorOf(G,S.Local,Item)){UI.Dot(A+90,U+14,9,Leaf);UI.Icon(Turn,A+90,U+14,13);}
        else if(Users.Contains(Item)&&Stock<3)UI.Dot(A+90,U+14,5,Coral);
    }
    const double B=X+24,Below=Y+674;
    UI.Dot(B+8,Below,5,Coral);UI.Txt(TEXT("短缺"),B+20,Below,14.5,Muted);
    UI.Icon(Turn,B+98,Below,16);UI.Txt(TEXT("自动补货"),B+112,Below,14.5,Muted);
    // The chosen item
    const int Item=P.Pick;const double R=X+822,Q=FMath::Clamp(P.Qty,1,99);
    UI.Card(R,Y+108,370,576,20);
    UI.Round(R+14,Y+122,342,108,15,0xe6f3f5);
    UI.Good(Item,R+76,Y+176,92);
    UI.Txt(Tide::Goods[Item].Label,R+138,Y+158,24,Ink,0,206,1,true);
    UI.Icon(Crate,R+148,Y+189,26);UI.Txt(N(L.Stocks[Item]),R+166,Y+190,18,Muted,0,0,1,true);
    FString Uses;
    for(int Product=0;Product<Tide::ProductCount;++Product)if(Tide::Products[Product].ItemA==Item||Tide::Products[Product].ItemB==Item)
        if(!Uses.Contains(Tide::Products[Product].Label))Uses+=(Uses.IsEmpty()?TEXT(""):TEXT("、"))+FString(Tide::Products[Product].Label);
    for(int Rec=0;Rec<Tide::RecipeCount;++Rec)if(Tide::Recipes[Rec].A==Item||Tide::Recipes[Rec].B==Item)
        if(!Uses.Contains(Tide::Plans[Tide::Recipes[Rec].Kind].Label))Uses+=(Uses.IsEmpty()?TEXT(""):TEXT("、"))+FString(Tide::Plans[Tide::Recipes[Rec].Kind].Label);
    if(Item==Tide::SteelSheet||Item==Tide::MachineParts)Uses+=(Uses.IsEmpty()?TEXT(""):TEXT("、"))+FString(Tide::Plans[Tide::Shipyard].Label);
    if(!Uses.IsEmpty())UI.Lines(Uses,R+20,Y+254,15.5,332,Muted,1.4,2);
    UI.Txt(TEXT("数量"),R+20,Y+318,17,Ink,0,0,1,true);
    UI.Stepper(R+110,Y+300,236,N(int(Q)),TEXT("Quantity"),0,1);
    const int Fast[]={5,10,20,40};
    for(int I=0;I<4;++I)UI.Button(R+20+I*82,Y+348,76,32,N(Fast[I]),TEXT("Quantity"),Fast[I],0,int(Q)==Fast[I]?Selected:OnLight);
    const int Slow=Tide::WholesalePrice(G,Item,false)*int(Q),Quick=Tide::WholesalePrice(G,Item,true)*int(Q);
    UI.Button(R+20,Y+396,330,52,TEXT("明早 8 点  ")+Tens(Slow),TEXT("Wholesale"),Item,int(Q),Primary,Truck,S.Wallet>=Slow);
    UI.Button(R+20,Y+458,330,46,TEXT("1 小时  ")+Tens(Quick),TEXT("DroneIn"),Item,int(Q),OnLight,Drone,S.Wallet>=Quick&&S.Supply.Flown+Q<=Tide::DroneLimit&&S.Weather!=Tide::Gale,
        FString::Printf(TEXT("今日 %d / %d"),S.Supply.Flown,int(Tide::DroneLimit)));
    UI.Rect(R+20,Y+520,330,1,Rule);
    const int Floor=Tide::FloorOf(G,S.Local,Item);
    UI.Txt(TEXT("自动补货"),R+20,Y+546,17,Ink,0,0,1,true);
    UI.Stepper(R+20,Y+590,330,Floor?TEXT("低于 ")+N(Floor):FString(TEXT("关闭")),TEXT("StockFloor"),Item,5);
    int Loads=0;for(const auto& Load:S.Supply.Coming)Loads+=Load.Island==S.Local;
    if(Loads){UI.Icon(Truck,R+170,Y+655,28);UI.Txt(N(Loads),R+190,Y+655.5,16,Muted,0,0,1,true);}
}
void CalendarScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("日历"),Calendar);
    // Two weeks of this season, or the next ones
    P.Scroll=FMath::Clamp(P.Scroll,0,7);
    const int First=((S.Day-1)/Tide::SeasonDays+P.Scroll)*Tide::SeasonDays+1;
    static const TCHAR* Heads[]={TEXT("周一"),TEXT("周二"),TEXT("周三"),TEXT("周四"),TEXT("周五"),TEXT("周六"),TEXT("周日")};
    const double Wide=108,Tall=206;
    UI.Txt(Tide::Season[((First-1)/Tide::SeasonDays)%4],X+28,Y+124,20,Ink,0,0,1,true);
    UI.Button(X+620,Y+107,78,34,TEXT("上两周"),TEXT("Scroll"),-1,0,OnLight,-1,P.Scroll>0);
    UI.Button(X+706,Y+107,78,34,TEXT("下两周"),TEXT("Scroll"),1,0,OnLight,-1,P.Scroll<7);
    for(int I=0;I<7;++I)UI.Txt(Heads[I],X+24+I*Wide+Wide*.5,Y+160,14.5,I>=5?0xc93f3a:Muted,1,0,1,true);
    for(int I=0;I<14;++I)
    {
        const int Day=First+I;const double A=X+24+(I%7)*Wide,U=Y+178+(I/7)*(Tall+8);
        const bool Now=Day==S.Day,Gone=Day<S.Day;const int Festival=Tide::FestivalOn(Day);
        UI.Round(A,U,Wide-8,Tall,14,Now?Sea:Rule,Gone?.5:1.);
        UI.Round(A+(Now?2:1),U+(Now?2:1),Wide-8-(Now?4:2),Tall-(Now?4:2),Now?12:13,Festival>=0?0xfff6dc:Fresh,Gone?.6:1.);
        UI.Txt(N(I+1),A+14,U+22,20,Gone?Ghost:Now?0x0b7d73:Ink,0,0,1,true);
        if(Day>=S.Day&&Day<=S.Day+4)UI.Icon(Tide::SkyIcon(Day,Day==S.Day?S.Weather:G.Forecast(Day)),A+Wide-32,U+23,30);
        double Down=U+52;
        if(Festival>=0)
        {
            UI.Round(A+8,Down,Wide-24,Day==First+I&&Tide::FestivalOn(Day-1)!=Festival?42:26,8,Gold,Gone?.5:1.);
            const bool Start=Tide::FestivalOn(Day-1)!=Festival;
            if(Start)UI.Icon(Festival==Tide::CanoeRace?Harbor::Boat:Festival==Tide::NewYear?Star:Ticket,A+Wide*.5-4,Down+14,22,Gone?.5:1.);
            UI.Txt(Tide::Festivals[Festival].Name,A+Wide*.5-4,Down+(Start?32:13),13,0x4a3200,1,Wide-28,1,true);
            Down+=Start?48:32;
        }
        struct FMark {bool On;int Icon;const TCHAR* Name;uint32 Back,Fore;};
        const FMark Marks[]={{Day==S.Politics.NextVote,Harbor::Vote,TEXT("大选"),Blush,0xb3322f},{Tide::KingTide(Day),Harbor::Wave,TEXT("大潮"),Sky,0x1f62c4},{Day==S.Abroad.NextCouncil,Globe2,TEXT("国际大会"),Leaf,0x0b7d73},{S.Aviation.Cruise&&Day==S.Aviation.Cruise,Ship,TEXT("邮轮"),Leaf,0x0b7d73},{S.Team.Founded&&S.Team.Round<Tide::CupRounds&&Day>=S.Team.Season&&Day<S.Team.Season+Tide::CupRounds*7&&(Day-S.Team.Season)%7==0,Rugby,TEXT("球赛"),Butter,0x7a5200},{Tide::WhaleSeason(Day)&&!Tide::WhaleSeason(Day-1),Harbor::Wave,TEXT("鲸鱼季"),Sky,0x1f62c4}};
        for(const auto& M:Marks)if(M.On){UI.Round(A+8,Down,Wide-24,27,8,M.Back,Gone?.5:1.);UI.Icon(M.Icon,A+24,Down+13.5,21,Gone?.5:1.);UI.Txt(M.Name,A+37,Down+14,13,M.Fore,0,Wide-56,1,true);Down+=32;}
        if(I%7==0&&Day>1){UI.Round(A+8,Down,Wide-24,26,8,Sky,Gone?.5:1.);UI.Txt(TEXT("排名更新"),A+Wide*.5-4,Down+13,13,0x1f62c4,1,Wide-28,1,true);Down+=32;}
        if(Day>=S.Day&&Day<=S.Day+4)
        {
            const int Coming=FMath::RoundToInt(FMath::Min(double(Tide::BoatSeats(L)),Tide::Demand(G,L,Day,Day==S.Day?S.Weather:G.Forecast(Day))));
            UI.Txt(TEXT("约 ")+N(Coming),A+Wide*.5-4,U+Tall-18,14.5,Muted,1,Wide-20);
        }
    }
    // What to get ready for
    const double R=X+804;
    int Starts=0;const int Next=Tide::NextFestival(S.Day,Starts);const auto& Info=Tide::Festivals[Next];
    UI.Card(R,Y+108,388,338,20);
    UI.Round(R+14,Y+122,360,86,15,0xfff1cc);
    UI.Icon(Next==Tide::CanoeRace?Harbor::Boat:Next==Tide::NewYear?Star:Ticket,R+58,Y+165,62);
    UI.Txt(Info.Name,R+100,Y+150,22,0x4a3200,0,250,1,true);
    UI.Txt(Starts<=S.Day?FString(TEXT("进行中")):FString::Printf(TEXT("%d 天后"),Starts-S.Day),R+100,Y+180,16,0x7a5a10);
    UI.Lines(Info.Info,R+22,Y+232,15.5,346,Muted,1.45,2);
    for(int I=0;I<3;++I)
    {
        const bool Done=Tide::FestivalReady(G,Next,I);const double U=Y+318+I*40;
        UI.Round(R+16,U-17,356,34,11,Done?Leaf:Soft,Done?1.:.7);
        UI.Dot(R+36,U,10,Done?Sea:Fresh);if(Done)UI.Txt(TEXT("✓"),R+36,U,14,White,1,0,1,true);
        UI.Txt(Info.Ready[I],R+56,U,15.5,Done?0x0b7d73:Ink,0,300,1,Done);
    }
    UI.Card(R,Y+460,388,224,20);
    struct FDate {int Icon;const TCHAR* Name;int Day;EPage Page;};const FDate Dates[]={{Harbor::Vote,TEXT("大选"),S.Politics.NextVote,EPage::Politics},{Harbor::Wave,TEXT("大潮"),Tide::NextKingTide(S.Day),EPage::Weather},{Globe2,TEXT("国际大会"),S.Abroad.NextCouncil,EPage::Abroad},{Ship,TEXT("邮轮"),S.Aviation.Cruise,EPage::Tourism}};int Row=0;
    for(const auto& D:Dates)if(D.Day>=S.Day){const double U=Y+472+Row++*50,H=UI.Hover(R+12,U,364,46,TEXT("Page"),int(D.Page));if(H>0)UI.Round(R+12,U,364,46,14,Soft,H);UI.Icon(D.Icon,R+44,U+23,34);UI.Txt(D.Name,R+72,U+23.5,17.5,Ink,0,0,1,true);UI.Txt(D.Day==S.Day?FString(TEXT("今天")):N(D.Day-S.Day)+TEXT(" 天后"),R+364,U+23.5,17,D.Day-S.Day<4?Brick:Muted,2,0,1,true);}
}
}
namespace Harbor
{
bool CompanyCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;
    if(Id==TEXT("Promote")){Tide::Promote(G,A);return true;}
    if(Id==TEXT("Wholesale")){Tide::Wholesale(G,A,B,false);return true;}
    if(Id==TEXT("DroneIn")){Tide::Wholesale(G,A,B,true);return true;}
    if(Id==TEXT("StockFloor")){Tide::SetFloor(G,A,FMath::Max(0,Tide::FloorOf(G,G.S.Local,A)+B));return true;}
    return false;
}
bool CompanyPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Marketing){MarketingScreen(UI);return true;}
    if(Page==EPage::Wholesale){WholesaleScreen(UI);return true;}
    if(Page==EPage::Calendar){CalendarScreen(UI);return true;}
    return false;
}
}
