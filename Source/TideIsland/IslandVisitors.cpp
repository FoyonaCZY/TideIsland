#include "IslandVisitors.h"
#include "IslandRegulars.h"
#include "IslandMuseum.h"
#include "IslandModules.h"
#include "HarborHUD.h"
#include "IslandFestival.h"
#include "IslandFestivalSite.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandAbroad.h"
#include "IslandAviation.h"
#include "IslandStorm.h"
#include "IslandPerks.h"

namespace Tide
{
//                         people  day budget  bed  stay patience share  eat drink play see buy sleep rest
const FGuestType GuestTypes[CountGuestTypes]={
 {TEXT("情侣"),2,2,680,520,45,30,22,{100,110,80,140,80,100,80}},
 {TEXT("家庭"),3,4,450,460,45,25,18,{120,90,140,80,90,100,130}},
 {TEXT("学生"),1,3,260,190,30,40,18,{110,120,90,120,40,100,60}},
 {TEXT("上班族"),1,2,740,980,60,20,14,{100,130,50,90,70,100,140}},
 {TEXT("退休团"),3,5,340,480,30,40,12,{90,60,40,110,130,100,150}},
 {TEXT("钓鱼客"),1,2,560,400,40,60,8,{90,60,160,40,40,100,60}},
 {TEXT("冲浪客"),1,3,640,420,55,35,6,{110,130,180,60,40,100,50}},
 {TEXT("博主"),1,1,560,560,50,20,4,{80,110,70,200,60,100,50}},
 {TEXT("远程员工"),1,1,460,420,100,30,5,{100,150,40,60,30,100,90}}
};
static FTIMarketDay& Book(FSim& G,int Island)
{
    auto& Days=G.S.Market.Today;
    if(Days.Num()!=Islands){Days.SetNum(Islands);}
    if(Days[Island].Unmet.Num()!=CountNeeds)Days[Island].Unmet.SetNumZeroed(CountNeeds);
    if(Days[Island].Causes.Num()!=CountNeeds*CountCauses)Days[Island].Causes.SetNumZeroed(CountNeeds*CountCauses);
    return Days[Island];
}
double WeekFactor(int Day)
{
    static const double Factors[7]={.7,.7,.7,.75,1.,1.6,1.4};
    return Factors[(FMath::Max(1,Day)-1)%7];
}
const TCHAR* WeekdayName(int Day)
{
    static const TCHAR* Labels[7]={TEXT("周一"),TEXT("周二"),TEXT("周三"),TEXT("周四"),TEXT("周五"),TEXT("周六"),TEXT("周日")};
    return Labels[(FMath::Max(1,Day)-1)%7];
}
int Expectation(const FTISession& S){return FMath::RoundToInt(FMath::Max(0,S.VisitorBook.Rating-32)*.42+FMath::Max(0,S.Fame-40)*.07);}
int Stars(int Mood){return Mood<30?1:Mood<46?2:Mood<62?3:Mood<82?4:5;}
double RatingFactor(const FTISession& S)
{
    const int Rating=S.VisitorBook.Rating;
    if(!Rating||S.VisitorBook.Posts.Num()<5)return 1.;
    return Rating<30?FMath::Max(.3,.5-(30-Rating)*.014):.5+(Rating-30)*.05;
}
int BoatSeats(const FTILand& L)
{
    int Seats=16;
    for(const auto& B:L.Places)if(B.Kind==CargoPort&&B.Ready())Seats+=20;else if(B.Kind==Station&&B.Ready())Seats+=B.Level==1?44:B.Level==2?84:144;
    return Seats;
}
double Attraction(const FSim& G,const FTILand& L)
{
    // The first of a kind counts in full, every further one half as much as the one before.
    double Pull=0;TMap<int,double> Seen;
    for(const auto& B:L.Places)
    {
        if(!B.Ready())continue;
        double Worth=0;
        switch(B.Kind)
        {
        case Beach:Worth=G.S.Season()==1?9.:4.;break;
        case Museum:{int Known=0;for(int I=0;I<GrainSeed;++I)Known+=G.S.Discoveries[I];Worth=4.+Known/5.+TankKinds(G)*.3;break;}
        case Beacon:Worth=5.;break;
        case Pier:Worth=2.;break;
        case Fountain:Worth=2.;break;
        case Park:Worth=1.;break;
        case Garden:Worth=.6;break;
        case Cafe:case Kitchen:case GiftShop:Worth=2.;break;
        case JuiceBar:case Bakery:case Barbecue:Worth=1.5;break;
        case SurfShop:case Cinema:Worth=4.;break;
        case DiveShop:Worth=G.S.Sea.Reef*.1;break;
        case Overwater:Worth=3.;break;
        case NationalMuseum:case Statue:case Mall:Worth=4.;break;
        case Casino:Worth=11.;break;
        case Stadium:Worth=6.;break;
        case Bazaar:Worth=2.;break;
        case PhotoSign:Worth=3.;break;
        case Duck:Worth=5.;break;
        case Ferris:Worth=14.;break;
        case Camp:Worth=1.;for(const auto& A:L.Places)if(A.Ready()&&A.Kind==Grove&&Range(A.Cell,B.Cell)<4){Worth=3.;break;}break;
        default:break;
        }
        if(Worth<=0)continue;
        double& Share=Seen.FindOrAdd(B.Kind,1.);
        Pull+=Worth*Share*(1.+.25*(B.Level-1));Share*=.5;
    }
    return Pull;
}
double Demand(const FSim& G,const FTILand& L,int Day,int Weather)
{
    const auto& S=G.S;
    // The name of the main island only sends people on to the other two when there is something to see. An empty one gets a handful of explorers.
    const double Pull=Attraction(G,L);double People=(L.Id==0?2.+S.Fame*.5:1.5+S.Fame*.3*FMath::Min(1.,Pull/16.))+Pull+G.Bonus(EBonus::VisitorPull,-1,L.Id);
    if(L.Policy==Tourist)People+=4;
    if(L.Promotion>0)People+=6;
    static const double Skies[5]={1.,.95,.6,.9,.15};
    static const double Seasons[4]={1.05,1.2,1.,.8};
    People*=WeekFactor(Day)*Skies[FMath::Clamp(Weather,0,4)]*Seasons[((Day-1)/SeasonDays)%4]*RatingFactor(S)*CompanyPull(S)*FMath::Max(.1,1.+G.Bonus(EBonus::Demand,-1,L.Id));
    if(L.Id==0)if(const int Festival=FestivalOn(Day);Festival!=NoFestival)People*=Festivals[Festival].Pull;
    return People*FMath::Clamp(.4+L.Clean*.0075,.4,1.1);
}
static FIntPoint DoorOf(const FMap& M,const FTIPlace& B)
{
    static const FIntPoint Front[4]={{-1,0},{0,-1},{1,0},{0,1}};
    const FIntPoint Door=B.Cell+Front[B.Turn&3];
    if(M.Walk(B.Cell))return B.Cell;
    if(M.Walk(Door)&&(M.Cost[FMap::Id(Door)]<10||!M.Linked(Door)))
    {
        bool Paved=M.Cost[FMap::Id(Door)]<10;
        if(!Paved)for(const auto& Step:Cardinal)Paved|=M.Walk(B.Cell+Step)&&M.Cost[FMap::Id(B.Cell+Step)]<10;
        if(M.Cost[FMap::Id(Door)]<10||!Paved)return Door;
    }
    for(const auto& Step:Cardinal)if(M.Walk(B.Cell+Step)&&M.Cost[FMap::Id(B.Cell+Step)]<10)return B.Cell+Step;
    return M.Approach(B.Cell,Door);
}
static FIntPoint Landing(const FSim& G,const FTILand& L,int By=ByFerry)
{
    if(By!=ByFerry)if(const auto* Gate=L.ById(L.Nearest(By==ByPlane?Airport:CruisePier,L.Dock)))if(Gate->Ready())return DoorOf(G.Maps[L.Id],*Gate);
    if(const auto* Port=L.ById(L.Nearest(Station,L.Dock)))if(Port->Ready())return DoorOf(G.Maps[L.Id],*Port);
    return G.Maps[L.Id].Walk(L.Dock)?L.Dock:G.Maps[L.Id].Approach(L.Dock,{0,0});
}
void PlanBoats(FSim& G,FTILand& L)
{
    auto& S=G.S;auto& Boats=S.VisitorBook.Boats;
    Boats.RemoveAll([&](const FTIBoat& Boat){return Boat.Island==L.Id;});
    int Staying=0;for(const auto& Guest:S.VisitorBook.Guests)if(Guest.Island==L.Id)Staying+=Guest.Size;
    auto& Day=Book(G,L.Id);
    if(Day.Day&&Day.Day!=S.Day){if(S.Market.Last.Num()!=Islands)S.Market.Last.SetNum(Islands);S.Market.Last[L.Id]=Day;}
    Day=FTIMarketDay();Day.Day=S.Day;Day.Unmet.Init(0,CountNeeds);Day.Causes.Init(0,CountNeeds*CountCauses);Day.Stayed=Staying;
    const double Wish=Demand(G,L,S.Day,S.Weather);
    const int Want=FMath::Max(0,FMath::RoundToInt(Wish*(.9+G.Roll(21)*.01)));
    const int Seats=BoatSeats(L)+(L.Id==0&&PactOn(G,MatterFerry)?24:0),Limit=FMath::Max(0,L.VisitorLimit-Staying);
    int People=FMath::Min3(Want,Seats,Limit);
    if(S.Day<FirstTourists)People=0; // nobody has heard of the country yet
    if((S.Weather==Gale&&!L.Built(Beacon))||CutOff(G,L)||(L.Id==0&&BoatsHalted(S,S.Day)))People=0;
    Day.NoSeat=S.Day<FirstTourists||S.Weather==Gale||BoatsHalted(S,S.Day)?0:FMath::Max(0,FMath::Min(Want,Limit)-Seats);
    const bool Port=L.Built(Station)>0;
    static const int Early[2]={9*60,13*60},Full[5]={8*60,10*60,12*60,14*60,16*60};
    static const double Weights[5]={.24,.3,.2,.18,.08};
    int Left=People;
    for(int I=0;I<(Port?5:2);++I)
    {
        const int Aboard=I==(Port?4:1)?Left:FMath::Min(Left,FMath::RoundToInt(People*(Port?Weights[I]:.6)));
        if(Aboard<=0)continue;
        auto& Boat=Boats.AddDefaulted_GetRef();Boat.Island=L.Id;Boat.Minute=Port?Full[I]:Early[I];Boat.People=Aboard;
        Left-=Aboard;
    }
    // Planes bring people who booked weeks ago, and once in a while a white ship brings a whole village for the day.
    int More=0;
    if(L.Id==0&&S.Weather!=Gale&&!CutOff(G,L)&&!BoatsHalted(S,S.Day))
    {
        for(const auto& One:Flights(G,S.Day))
        {
            const auto& Route=S.Aviation.Routes[One.Route];const int Aboard=FMath::Min(FMath::RoundToInt32(PlaneSeats[FMath::Clamp(Route.Size,0,2)]*Route.Filled*.01),Limit-People-More);
            if(Aboard<=0)continue;
            auto& Plane=Boats.AddDefaulted_GetRef();Plane.Island=0;Plane.Minute=(One.Minute+24)/5*5;Plane.People=Aboard;Plane.By=ByPlane;More+=Aboard;
        }
        if(S.Aviation.Cruise==S.Day&&L.Built(CruisePier)){auto& Ship=Boats.AddDefaulted_GetRef();Ship.Island=0;Ship.Minute=9*60+15;Ship.People=CruisePeople;Ship.By=ByCruise;More+=CruisePeople;}
    }
    L.Visitors=People+Staying+More;
    if(L.Promotion>0)--L.Promotion;
}
static int PickType(FSim& G,const FTILand& L)
{
    const auto& S=G.S;
    const int Weekday=(S.Day-1)%7;const bool Weekend=Weekday>=5;
    double Weights[CountGuestTypes],Total=0;
    int Photos=L.Built(PhotoSign)+L.Built(Duck)+L.Built(Ferris)+L.Built(Beacon);
    for(int T=0;T<CountGuestTypes;++T)
    {
        double W=GuestTypes[T].Share;
        if(T==Family)W*=Weekend?1.6:.6;
        if(T==Family&&S.Season()==1)W*=1.4;
        if(T==Worker)W*=Weekend?1.4:.7;
        if(T==Retired6)W*=Weekend?.5:1.8;
        if(T==Surfer)W*=L.Built(SurfShop)?2.2:L.Built(Beach)?.7:.25;
        if(T==Angler)W*=L.Built(Pier)||L.Built(Fishery)?1.4:.4;
        if(T==Blogger)W*=1.+Photos*.35;
        if(T==Remote)W*=(L.Built(Cafe)?1.2:.3)*(L.Built(Mast)?1.8:.6);
        Weights[T]=W;Total+=W;
    }
    double Dice=G.Roll(10000)*Total/10000.;
    for(int T=0;T<CountGuestTypes;++T){Dice-=Weights[T];if(Dice<0)return T;}
    return Couple;
}
// One party in nine does not look at prices. That is who sleeps over the water.
static bool Rich(const FTIGuest& Guest){return Guest.Look%9==0&&Guest.Type!=Student;}
static int BedMoney(const FTIGuest& Guest){return GuestTypes[Guest.Type].Bed*(Rich(Guest)?4:1);}
static int BedsTaken(const FTISession& S,int Place){int N=0;for(const auto& Guest:S.VisitorBook.Guests)if(Guest.Room==Place)N+=Guest.Size;return N;}
static void Remember(FTIGuest& Guest,int Moment,int Weight,int Place=0,int Info=0)
{
    if(Moment<Praise){if(Weight>Guest.BadWeight){Guest.Bad=Moment;Guest.BadWeight=Weight;Guest.BadPlace=Place;Guest.BadInfo=Info;}}
    else if(Weight>Guest.GoodWeight){Guest.Good=Moment;Guest.GoodWeight=Weight;Guest.GoodPlace=Place;Guest.GoodInfo=Info;}
}
static void Note(const FSim& G,FTIGuest& Guest,int Icon,bool Bad){Guest.Note=Icon;Guest.NoteAt=G.S.Minute;Guest.NoteBad=Bad;}
// Every experience pulls the mood a part of the way towards what it was worth, the stronger ones further. An ordinary coffee makes an annoyed guest
// content, but not a happy one happier. So a day with one mishap ends at three or four stars, and it takes a really good or a really bad one for five or one.
static void Feel(FTIGuest& Guest,double Delta)
{
    if(Delta==0)return;
    const double Worth=Delta>0?51.+Delta*4.1-Guest.Expect:46.+Delta*5.,Pull=FMath::Min(.42,.12+FMath::Abs(Delta)*.014),Step=(Worth-Guest.Mood)*Pull;
    if((Step>0)!=(Delta>0))return;
    const int Whole=FMath::FloorToInt(Step);
    Guest.Mood=FMath::Clamp(Guest.Mood+Whole+int((Step-Whole)*100.>((Guest.Id*37+Guest.Mood*13)%100)),0,100);
}
// Word of mouth is slow. A single day of reviews can only move the town's name so far.
static void Buzz(FSim& G,int Delta)
{
    int& Today=G.S.VisitorBook.Buzz;
    if((Delta>0&&Today>=3)||(Delta<0&&Today<=-3))return;
    if(Delta>0&&G.Roll(100)<G.S.Fame*7/10)return;
    Today+=Delta;G.Award(0,Delta);
}
static bool FindRoom(FSim& G,FTILand& L,FTIGuest& Guest)
{
    int Best=0;double Score=-1.e9;bool TooDear=false;
    for(const auto& B:L.Places)
    {
        if(!Lodging(B.Kind)||!Trading(G,L,B,G.S.Minute))continue;
        const auto* Shop=ShopOf(G.S,B);if(!Shop)continue;
        if(BedsIn(B)-BedsTaken(G.S,B.Id)<Guest.Size)continue;
        const int Price=PriceOf(*Shop,ShopKindProducts(B.Kind,0));
        if(Price>BedMoney(Guest)*13/10){TooDear=true;Lose(G,L,G.S.Market.Shops[int(Shop-G.S.Market.Shops.GetData())],LossPrice);continue;}
        const double Value=(B.Kind==Overwater?46:B.Kind==Hotel?34:B.Kind==Inn?22:10)+B.Level*6+(Shop->Stars?(Shop->Stars-300)*.06:0)-Price*20./FMath::Max(40,BedMoney(Guest))+G.Roll(8);
        if(Value>Score){Score=Value;Best=B.Id;}
    }
    if(Best){Guest.Room=Best;return true;}
    Remember(Guest,TooDear?BadPrice:BadRoom,TooDear?8:9,0,NeedSleep);
    return false;
}
static void Land_(FSim& G,FTILand& L,int People,int Kind=-1,int By=ByFerry)
{
    auto& S=G.S;const FIntPoint Dock=Landing(G,L,By);
    while(People>0)
    {
        FTIGuest Guest;
        Guest.Type=PickType(G,L);
        if(Kind>=0&&Kind<CountGuestTypes)Guest.Type=Kind;else if(Kind<-1){Guest.Type=Worker;Guest.Party=true;}
        else if(S.Company.Invite&&S.Day>S.Company.InviteDay){Guest.Type=Blogger;S.Company.Invite=0;Guest.Invited=true;}
        const auto& Type=GuestTypes[Guest.Type];
        Guest.Size=FMath::Min(People,Type.Least+G.Roll(Type.Most-Type.Least+1));
        People-=Guest.Size;
        Guest.Id=S.VisitorBook.NextGuest++;Guest.Island=L.Id;Guest.Look=G.Roll(100000);
        Guest.Budget=FMath::RoundToInt(Type.Budget*Guest.Size*(Rich(Guest)?3:1)*(80+G.Roll(51))/100*(1.+G.Bonus(EBonus::GuestMoney,-1,L.Id)));
        Guest.Mood=48+G.Roll(9);Guest.Expect=L.Id?Expectation(S)/2:Expectation(S);
        Guest.Wants={40+G.Roll(35),40+G.Roll(30),50+G.Roll(30),50+G.Roll(30),10+G.Roll(20),0,5+G.Roll(20)};
        Guest.Position=Pt(Dock)+FVector2D((G.Roll(9)-4)*.05,(G.Roll(9)-4)*.05);Guest.Goal=Dock;Guest.Spot=Guest.Position;
        Guest.Until=S.Minute+G.Roll(3)*5;
        Guest.LastDay=S.Day;Guest.LeaveAt=G.Roll(100)<45?17*60:20*60;Guest.By=By;
        if(By==ByCruise){Guest.LeaveAt=16*60+15;Guest.Budget=Guest.Budget*45/100;}
        const bool Holiday=WeekFactor(S.Day)>=1.4&&WeekFactor(S.Day+1)>=1.4;
        if(Kind==-1&&By!=ByCruise&&Type.Bed>0&&(By==ByPlane||G.Roll(100)<Type.Stay*(Holiday?5:4)/4))
        {
            if(FindRoom(G,L,Guest))
            {
                Guest.LastDay=S.Day+(Guest.Type==Remote?4+G.Roll(5):By==ByPlane?2+G.Roll(4):1+int(G.Roll(100)<25));
                Guest.LeaveAt=10*60+G.Roll(7)*60;
            }
            else {Book(G,L.Id).NoRoom+=Guest.Size;Feel(Guest,-4);}
        }
        Book(G,L.Id).Arrived+=Guest.Size;S.TotalVisitors+=Guest.Size;S.Today.Tourists+=Guest.Size;
        S.VisitorBook.Guests.Add(MoveTemp(Guest));
    }
}

int LandGuest(FSim& G,FTILand& L,int Type,int Size)
{
    // No dice of the island are rolled for them: with or without somebody we know, the day goes the same way for everybody else.
    auto& S=G.S;const FIntPoint Dock=Landing(G,L);const auto& Kind=GuestTypes[FMath::Clamp(Type,0,CountGuestTypes-1)];
    FTIGuest Guest;Guest.Type=Type;Guest.Size=FMath::Clamp(Size,1,6);Guest.Id=S.VisitorBook.NextGuest++;Guest.Island=L.Id;
    auto Some=[&](int Salt,int Range){uint32 H=uint32(Guest.Id)*2654435761u^uint32(Salt+S.Day*31)*2246822519u;H^=H>>15;H*=3266489917u;return int((H>>9)%uint32(Range));};
    Guest.Look=Some(1,100000);Guest.Budget=FMath::RoundToInt(Kind.Budget*Guest.Size*(1.+G.Bonus(EBonus::GuestMoney,-1,L.Id)));
    Guest.Mood=52;Guest.Expect=L.Id?Expectation(S)/2:Expectation(S);
    Guest.Wants={40+Some(2,35),40+Some(3,30),50+Some(4,30),50+Some(5,30),10+Some(6,20),0,5+Some(7,20)};
    Guest.Position=Pt(Dock)+FVector2D((Some(8,9)-4)*.05,(Some(9,9)-4)*.05);Guest.Goal=Dock;Guest.Spot=Guest.Position;
    Guest.Until=S.Minute+5;Guest.LastDay=S.Day;Guest.LeaveAt=Some(10,100)<45?17*60:20*60;
    Book(G,L.Id).Arrived+=Guest.Size;S.TotalVisitors+=Guest.Size;S.Today.Tourists+=Guest.Size;
    const int Id=Guest.Id;S.VisitorBook.Guests.Add(MoveTemp(Guest));return Id;
}

// Things to do that cost nothing: how well a building kind answers a need, 0 = not at all.
static int FreeWorth(int Kind,int Need)
{
    if(Need==NeedSee)switch(Kind)
    {
    case Beacon:case Duck:case Ferris:case Statue:return 5;case PhotoSign:case Pier:return 4;case Fountain:case Beach:return 3;case Garden:case Park:return 2;default:return 0;
    }
    if(Need==NeedRest)switch(Kind)
    {
    case Toilet:return 5;case Park:case Fountain:return 3;case Beach:case Pier:return 2;default:return 0;
    }
    if(Need==NeedPlay)return Kind==Court?3:Kind==Park?1:0;
    return 0;
}
static bool OpenAir(int Kind){return OpenTile(Kind)||Kind==Kitchen||Kind==Barbecue||Kind==Beach||Kind==Camp||Kind==PhotoSign||Kind==Duck||Kind==Court||Kind==Cinema||Kind==Vending||Kind==JuiceBar||Kind==Bazaar;}
FString GuestDoing(const FSim& G,const FTIGuest& Guest)
{
    const auto* Place=G.S.Lands[Guest.Island].ById(Guest.Place);
    const FString Name=Place?FString(Plans[Place->Kind].Label):FString();
    switch(Guest.State)
    {
    case GuestQueue:return Name.IsEmpty()?FString(TEXT("排队中")):Guest.Waited>=5?FString::Printf(TEXT("%s排队 %d 分钟"),*Name,Guest.Waited):Name+TEXT("排队");
    case GuestInside:return Name.IsEmpty()?FString(TEXT("在店里")):TEXT("在")+Name;
    case GuestLooking:if(FVector2D Eye;Name.IsEmpty()&&Guest.Island==0&&FestivalOn(G.S.Day)!=NationalDay&&Fest::Watches(G,Guest.Position,Eye))return FString(Festivals[FestivalOn(G.S.Day)].Name);
        return Name.IsEmpty()?FString(TEXT("看海")):TEXT("看")+Name;
    case GuestLeaving:return TEXT("离开中");
    case GuestWalking:return Name.IsEmpty()?FString(TEXT("散步")):TEXT("去")+Name;
    case GuestAsleep:return StormIndoors(G.S)?TEXT("避风"):TEXT("睡觉");
    default:break;
    }
    int Need=0;for(int I=1;I<Guest.Wants.Num();++I)if(Guest.Wants[I]>Guest.Wants[Need])Need=I;
    static const TCHAR* Wishes[CountNeeds]={TEXT("想吃饭"),TEXT("想喝饮品"),TEXT("想玩"),TEXT("想看风景"),TEXT("想购物"),TEXT("想住宿"),TEXT("想上厕所")};
    return Guest.Wants.IsValidIndex(Need)&&Guest.Wants[Need]>45?Wishes[Need]:TEXT("闲逛");
}
bool GuestVisible(const FSim& G,const FTIGuest& Guest)
{
    if(Guest.State==GuestAsleep)return false;
    if(Guest.State!=GuestInside)return true;
    const auto* Place=G.S.Lands[Guest.Island].ById(Guest.Place);
    return Place&&OpenAir(Place->Kind);
}
static double Clocked(int Need,int Minute)
{
    const double H=Minute/60.;
    switch(Need)
    {
    case NeedEat:return H<9.5?1.15:H>=11&&H<13.5?1.6:H>=17&&H<20?1.7:H>=20?1.2:.6;
    case NeedDrink:return H>=13&&H<17?1.3:1.;
    case NeedPlay:return H<18?1.:.8;
    case NeedSee:return H>=17&&H<19.5?1.4:1.;
    case NeedBuy:return H>=14?1.15:.35; // nobody carries presents around all day
    default:return 1.;
    }
}
static constexpr int Growth[CountNeeds]={17,19,12,9,9,0,8}; // tenths per five minutes
// Minutes until they want something badly enough to go for it. 200 = nothing in sight.
static int Spare(const FSim& G,const FTIGuest& Guest)
{
    const auto& S=G.S;if(S.Day>=Guest.LastDay&&Guest.LeaveAt-S.Minute<260)return 0;
    for(int In=0;In<200;In+=10)for(int Need=0;Need<CountNeeds;++Need)
    {
        const double Wants=FMath::Min(100.,Guest.Wants[Need]+(Growth[Need]+(Need==NeedDrink&&(S.Weather==Heat||S.Season()==1)?6:0))*In/50.);
        if(Need!=NeedSleep&&Wants*GuestTypes[Guest.Type].Want[Need]*.01*Clocked(Need,S.Minute+In)>=42.)return In;
    }
    return 200;
}
static int Offers(const FSim& G,const FTILand& L,const FTIShop& Shop,int Need,int Purse,bool& Dear,bool& Empty)
{
    // The best thing on the menu for this need that we have and they can afford.
    int Best=-1,Score=-1;
    for(int Product:Shop.Menu)
    {
        const auto& P=Products[Product];
        if(P.Need!=Need)continue;
        if(PriceOf(Shop,Product)>Purse){Dear=true;continue;}
        if(!CanServe(L,Shop,Product)){Empty=true;continue;}
        const int Value=P.Appeal*10+(Shop.Special==Product?12:0)+((P.Tags&Tag::Cold)&&(G.S.Weather==Heat||G.S.Season()==1)?12:0)
            +((P.Tags&Tag::Rain)&&G.S.Weather==Showers?40:0)+((P.Tags&Tag::Sun)&&G.S.Weather<=Cloudy?8:0)+((P.Tags&Tag::Night)&&G.S.Minute>=18*60?12:0)+((P.Tags&Tag::Morning)&&G.S.Minute<11*60?10:0);
        if(Value>Score){Score=Value;Best=Product;}
    }
    return Best;
}
// Nobody spends the dinner money on souvenirs at noon.
static int PurseFor(const FTIGuest& Guest,int Need)
{
    const int Left=Guest.Budget/Guest.Size;
    return Need==NeedEat?Left:Need==NeedDrink?Left*6/10:Need==NeedPlay?Left*6/10:Left*5/10;
}
struct FChoice {int Place=0;double Score=-1.e9;bool Sale=false;int Door=0;};  // Door: a shop that would have been right, had it been open
static FChoice Choose(FSim& G,FTILand& L,const FTIGuest& Guest,int Need,const TMap<int,int>& Queues,const TMap<int,double>& Rates,int& Why)
{
    const auto& M=G.Maps[L.Id];const FIntPoint Here=M.Walk(Cell(Guest.Position))?Cell(Guest.Position):Guest.Goal;
    const bool Wet=G.S.Weather==Showers;
    FChoice Best;bool Dear=false,Empty=false,Shut=false;double Nearest=1.e9;
    for(const auto& B:L.Places)
    {
        if(!B.Ready())continue;
        double Worth=0;bool Sale=false;
        if(Sells(B.Kind)&&!Lodging(B.Kind))
        {
            bool Any=false;
            for(int I=0,P;(P=ShopKindProducts(B.Kind,I))>=0;++I)Any|=Products[P].Need==Need;
            if(Any)
            {
                const auto* Shop=ShopOf(G.S,B);
                if(!Shop)continue;
                if(!Trading(G,L,B,G.S.Minute))
                {
                    Shut=true;const uint16 Way=M.Flow(DoorOf(M,B))[FMap::Id(Here)];const double Far=Way==MAX_uint16?1.e8:Way*.17-Shop->Stars*.02-(B.Jobs?0:20);if(Far<Nearest){Nearest=Far;Best.Door=B.Id;}
                }
                else
                {
                    const int Product=Offers(G,L,*Shop,Need,PurseFor(Guest,Need),Dear,Empty);
                    if(Product>=0)
                    {
                        Sale=true;Worth=Products[Product].Appeal*7.+B.Level*3.+(Shop->Stars?(Shop->Stars-300)*.07:0.);
                        Worth-=(Shop->Step-2)*6.;
                        const auto* Manager=Shop->Manager?L.Person(Shop->Manager):nullptr;
                        if(Manager&&Manager->Work==B.Id&&!Manager->Resting&&TalentOf(*Manager)==TalentVoice)Worth+=8.;
                        const double Rate=Rates.Contains(B.Id)?Rates[B.Id]:8.;
                        Worth-=Queues.FindRef(B.Id)*60./FMath::Max(4.,Rate)*.7;
                        if(Wet&&OpenAir(B.Kind))Worth-=14.;
                    }
                }
            }
        }
        if(!Sale)
        {
            const int Free=FreeWorth(B.Kind,Need);
            if(!Free)continue;
            Worth=Free*8.+B.Level*2.-(Wet?8.:0.);
        }
        // Shops that belong together pull each other's customers.
        if(B.Combo)
        {
            if(B.Combo&1<<TeaStreet)Worth+=4.;
            if(B.Combo&1<<BeachSet)Worth+=5.;
            if(B.Combo&1<<NightStreet&&G.S.Minute>=18*60)Worth+=7.;
            if(B.Combo&1<<KidsCorner&&Guest.Type==Family)Worth+=6.;
        }
        if(Guest.Seen.Contains(B.Id))Worth-=Need==NeedSee||Need==NeedPlay?17.:5.;
        const uint16 Steps=M.Flow(DoorOf(M,B))[FMap::Id(Here)];
        if(Steps==MAX_uint16)continue;
        const double Minutes=Steps*.17;
        Worth-=Minutes*.55;
        Worth+=((uint32(Guest.Id*7919+B.Id*104729)>>4)%100)*.09;
        if(Worth>Best.Score){Best.Score=Worth;Best.Place=B.Id;Best.Sale=Sale;}
    }
    Why=Best.Place&&Best.Score>-6.?0:Best.Place?BadFar:Dear?BadPrice:Empty?BadStock:Shut?BadClosed:BadUnmet;
    if(Why)Best.Place=0;
    return Best;
}
static void Head(FSim& G,FTILand& L,FTIGuest& Guest,int Place,int Need)
{
    const auto* B=L.ById(Place);if(!B)return;
    Guest.Place=Place;Guest.Need=Need;Guest.State=GuestWalking;
    Guest.Goal=DoorOf(G.Maps[L.Id],*B);
    const double Angle=((Guest.Id*137)%360)*PI/180.;
    if(OpenTile(B->Kind))Guest.Spot=Pt(Guest.Goal)+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*.36;
    else
    {
        const FVector2D Out=(Pt(Guest.Goal)-Pt(B->Cell)).GetSafeNormal();
        Guest.Spot=Pt(Guest.Goal)-Out*.32+FVector2D(-Out.Y,Out.X)*(((Guest.Id%5)-2)*.08);
    }
}
static void WalkOut(FSim& G,FTILand& L,FTIGuest& Guest)
{
    Guest.State=GuestLeaving;Guest.Place=0;Guest.Need=-1;Guest.Room=0;
    Guest.Goal=Landing(G,L,Guest.By);Guest.Spot=Pt(Guest.Goal);
}
static void Unmet(FSim& G,FTILand& L,FTIGuest& Guest,int Need,int Why,int Door)
{
    // Somebody who has already spent the day's money is simply done shopping.
    if(Why==BadPrice&&Guest.Spent>Guest.Budget*2){Guest.Wants[Need]=FMath::Max(0,Guest.Wants[Need]-60);return;}
    auto& Day=Book(G,L.Id);
    if(Why==BadPrice)Day.Dear+=Guest.Size;
    else {Day.Unmet[Need]+=Guest.Size;Day.Causes[Need*CountCauses+(Why==BadClosed?CauseClosed:Why==BadStock?CauseSoldOut:Why==BadFar?CauseFar:CauseNone)]+=Guest.Size;}
    Guest.Wants[Need]=FMath::Max(0,Guest.Wants[Need]-(Need==NeedBuy?40:70));
    const int Pain=Need==NeedEat?7:Need==NeedRest?8:Need==NeedDrink||Need==NeedPlay?5:3;
    Feel(Guest,-Pain);
    static const int Wishes[CountNeeds]={Harbor::Cutlery,Harbor::Tea,Harbor::Swim,Harbor::Eye,Harbor::Bag,Harbor::Bed,Harbor::Tissue};
    Note(G,Guest,Why==BadPrice?int(Harbor::Coin):Wishes[Need],true);
    const bool Late=G.S.Minute>=19*60&&(Need==NeedEat||Need==NeedDrink);
    if(Why==BadClosed&&Door)
    {
        // They stood in front of it. The shop knows, and the review names it, so the boss knows which hours to change.
        if(auto* Shop=ShopAt(G.S,Door))for(int I=0;I<Guest.Size;++I)Lose(G,L,*Shop,LossClosed);
        Remember(Guest,BadClosed,Pain+3,Door,Need+(G.S.Minute>=18*60?ClosedLate:0));return;
    }
    const int Moment=Need==NeedRest?BadToilet:Late&&Why!=BadPrice&&Why!=BadFar?BadNight:G.S.Weather==Showers&&Need==NeedPlay?BadRain:Why;
    Remember(Guest,Moment,Pain+3,0,Need);
}
static void Decide(FSim& G,FTILand& L,FTIGuest& Guest,const TMap<int,int>& Queues,const TMap<int,double>& Rates)
{
    auto& S=G.S;
    const auto& M=G.Maps[L.Id];
    const FIntPoint Here=M.Walk(Cell(Guest.Position))?Cell(Guest.Position):Guest.Goal;
    const bool Stranded=CutOff(G,L);
    if(S.Day>=Guest.LastDay&&!Stranded)
    {
        const uint16 Steps=M.Flow(Landing(G,L))[FMap::Id(Here)];
        if(S.Minute+(Steps==MAX_uint16?0:int(Steps*.17))+5>=Guest.LeaveAt){WalkOut(G,L,Guest);return;}
    }
    auto Watch=[&](const FVector2D& There,int Minutes){Guest.State=GuestLooking;Guest.Place=0;Guest.Need=-1;Guest.Until=S.Minute+Minutes;Guest.Goal=Cell(There);Guest.Spot=There;};
    if(Guest.Room&&(S.Minute>=21*60||(S.Minute>=20*60&&Guest.Type!=Surfer&&Guest.Type!=Student&&Guest.Id%2)))
    {
        // On the evening of a festival nobody with a bed on the island is in it before the show is over. The shops do not notice, they would be asleep.
        if(FVector2D There;L.Id==0&&Fest::Visit(G,Guest.Id,Here,200,There,true)){Watch(There,15);return;}
        if(L.ById(Guest.Room)){Head(G,L,Guest,Guest.Room,NeedSleep);return;}
        Guest.Room=0;
    }
    int Order[CountNeeds];double Pull[CountNeeds];int Count=0;
    for(int Need=0;Need<CountNeeds;++Need)
    {
        if(Need==NeedSleep)continue;
        double Value=Guest.Wants[Need]*GuestTypes[Guest.Type].Want[Need]*.01*Clocked(Need,S.Minute);
        // Nobody goes home empty-handed if there is a gift shop on the way to the boat.
        if(Need==NeedBuy&&S.Day>=Guest.LastDay&&Guest.LeaveAt-S.Minute<160)Value=Value*1.7+12.;
        if(Value<42.)continue;
        int At=Count++;
        while(At>0&&Pull[At-1]<Value){Pull[At]=Pull[At-1];Order[At]=Order[At-1];--At;}
        Pull[At]=Value;Order[At]=Need;
    }
    for(int I=0;I<Count;++I)
    {
        // Somebody who wants to see something looks at the festival. It costs as little as the other sights.
        if(FVector2D There;Order[I]==NeedSee&&L.Id==0&&Fest::Visit(G,Guest.Id,Here,Spare(G,Guest),There)){Guest.Wants[NeedSee]=FMath::Max(0,Guest.Wants[NeedSee]-50);Feel(Guest,2);Watch(There,20);return;}
        int Why=0;const auto Pick=Choose(G,L,Guest,Order[I],Queues,Rates,Why);
        if(Pick.Place){Head(G,L,Guest,Pick.Place,Order[I]);return;}
        if(Pull[I]>=62.)Unmet(G,L,Guest,Order[I],Why,Pick.Door);
    }
    // Nothing pressing: wander to a neighbouring street and look around.
    Guest.State=GuestLooking;Guest.Place=0;Guest.Need=-1;Guest.Until=S.Minute+10+G.Roll(3)*5;
    FIntPoint Aim=Here;int Best=-1;
    for(int I=0;I<6;++I)
    {
        const FIntPoint Try=Here+FIntPoint(G.Roll(9)-4,G.Roll(9)-4);
        if(!M.Walk(Try)||M.Components[FMap::Id(Try)]!=M.Components[FMap::Id(Here)])continue;
        const int Value=(M.Cost[FMap::Id(Try)]<10?20:0)+G.Roll(12);
        if(Value>Best){Best=Value;Aim=Try;}
    }
    Guest.Goal=Aim;Guest.Spot=Pt(Aim)+FVector2D((Guest.Id%7-3)*.08,(Guest.Id/7%7-3)*.08);
    // On the big days they walk over to the festival instead, as long as they are back on the street before they get hungry. It is only a walk: nothing is sold there and nobody is happier for it.
    // Late in the evening whatever they did not find is shut until tomorrow, so there is time until the boat goes.
    const int Free=S.Minute<20*60+30?Spare(G,Guest):FMath::Max(Spare(G,Guest),S.Day>=Guest.LastDay?Guest.LeaveAt-S.Minute-30:200);
    if(FVector2D There;L.Id==0&&((Guest.Room&&S.Minute>=19*60&&Fest::Visit(G,Guest.Id,Here,Free,There,true))||Fest::Stroll(G,Guest.Id,Here,Free,There))){Guest.Goal=Cell(There);Guest.Spot=There;}
}
static void Average(FTISession& S)
{
    const auto& Posts=S.VisitorBook.Posts;
    // The last eighty, but no day speaks for more than a third of them: a bad Sunday hurts, it does not wipe out a good month.
    const int Recent=FMath::Min(RatedPosts,Posts.Num());double Sum=0,Weight=0;
    for(int I=0;I<Recent;)
    {
        int Next=I;double Day=0;for(;Next<Recent&&Posts[Next].Day==Posts[I].Day;++Next)Day+=Posts[Next].Gained?Posts[Next].Gained:Posts[Next].Stars;
        const double Counts=FMath::Min(double(Next-I),RatedPosts/3.);Sum+=Day/(Next-I)*Counts;Weight+=Counts;I=Next;
    }
    if(Recent)S.VisitorBook.Rating=FMath::RoundToInt(Sum*10./Weight);
}
int RefundFor(const FTIReview& Review){return Review.Moment==BadRoom||Review.Info==NeedSleep?12:Review.Moment==BadPrice||Review.Moment==BadQueue?6:4;}
bool ReplyTo(FSim& G,int Review,int How)
{
    auto* Post=G.S.VisitorBook.Posts.FindByPredicate([&](const auto& P){return P.Id==Review;});
    if(!Post)return G.Fail(TEXT("点评已失效"));
    if(Post->Reply)return G.Fail(TEXT("已回复"));
    if(Post->Stars>3||How<ReplySorry||How>ReplyArgue)return G.Fail(TEXT("无需回复"));
    const int Kind_=How==ReplyArgue?0:int(G.Bonus(EBonus::ReplyLuck)),Luck=FMath::Max(0,int(G.Roll(100))-Kind_);
    if(How==ReplyArgue)Feat(G,FeatArgued);
    Post->Gained=Post->Stars;
    if(How==ReplySorry)
    {
        const int Cost=RefundFor(*Post);
        if(!G.CanPay(Cost)){Post->Gained=0;return false;}
        G.Change(Costs,-Cost);
        Post->Gained=FMath::Min(5,Post->Stars+(Luck<35?2:1));
        G.Report(FString::Printf(TEXT("退款 %s，评分升至 %d 星"),*Yuan(Cost),Post->Gained));
    }
    else if(How==ReplyExplain)
    {
        if(Luck<45)Post->Gained=FMath::Min(5,Post->Stars+1);
        G.Report(Luck<45?TEXT("评分 +1 星"):TEXT("评分未变"));
    }
    else
    {
        if(Luck<45){Post->Gained=FMath::Max(1,Post->Stars-1);G.Award(0,Luck<22?2:0);}
        else G.Award(0,1);
        G.Report(Luck<22?TEXT("人气 +2"):Luck<45?TEXT("评分 −1 星"):TEXT("人气 +1"));
    }
    Post->Reply=How;Average(G.S);++G.Revision;
    return true;
}
FString ReplyText(const FTIReview& Review)
{
    static const TCHAR* Sorry[]={TEXT("抱歉体验不佳，费用已全额退还，欢迎再来。"),TEXT("是我们疏忽，已为您办理退款，马上整改。"),TEXT("抱歉让您久等，款项已原路退回，感谢指正。")};
    static const TCHAR* Explain[]={TEXT("当天客流较大，现已增派人手，感谢理解。"),TEXT("您到店时正逢补货，目前已恢复正常供应。"),TEXT("感谢反馈，问题已核实处理，欢迎再次光临。")};
    static const TCHAR* Argue[]={TEXT("您那天点了三份，吃完两份半才说不好吃。"),TEXT("监控调出来看了三遍，真没有您说的这回事。"),TEXT("行，那您下回别来，船票省下来买水喝。")};
    const uint32 Pick=uint32(Review.Id)%3;
    return Review.Reply==ReplySorry?Sorry[Pick]:Review.Reply==ReplyExplain?Explain[Pick]:Review.Reply==ReplyArgue?Argue[Pick]:TEXT("");
}
TArray<FGripe> Gripes(const FTISession& S,int Days)
{
    TArray<FGripe> Out;
    for(const auto& Post:S.VisitorBook.Posts)
    {
        if(Post.Day<=S.Day-Days)break;
        if(Post.Stars>3||Post.Moment==NoMoment||Post.Moment>=Praise)continue;
        const bool ByNeed=Post.Moment==BadUnmet||Post.Moment==BadFar||(Post.Moment==BadPrice&&!Post.Place);
        const int Info=ByNeed?Post.Info:-1;
        auto* Same=Out.FindByPredicate([&](const FGripe& Known){return Known.Moment==Post.Moment&&Known.Place==Post.Place&&Known.Info==Info&&Known.Island==Post.Island;});
        if(!Same){Same=&Out.AddDefaulted_GetRef();Same->Moment=Post.Moment;Same->Info=Info;Same->Place=Post.Place;Same->Kind=Post.Kind;Same->Island=Post.Island;}
        ++Same->People;
    }
    Out.StableSort([](const FGripe& A,const FGripe& B){return A.People>B.People;});
    return Out;
}
void AverageReviews(FTISession& S){Average(S);}
void PostReview(FSim& G,FTIReview Post)
{
    auto& V=G.S.VisitorBook;auto& Posts=V.Posts;
    Post.Id=++V.Reviews;++V.Unread;
    V.Told.SetNumZeroed(CountMoments);Post.Line=V.Told[Post.Moment]++;
    Posts.Insert(Post,0);if(Posts.Num()>120)Posts.SetNum(120);
    Average(G.S);
    G.Emit(EHappen::Reviewed,Post.Moment,Post.Stars,Post.Id,G.S.Lands[Post.Island].Dock,Post.Island);
}
static void Finish(FSim& G,FTILand& L,FTIGuest& Guest)
{
    // Somebody boards the boat home. This is where word gets around.
    auto& S=G.S;auto& Posts=S.VisitorBook.Posts;
    if(L.Clean<60){Feel(Guest,-4);Remember(Guest,BadDirt,L.Clean<40?12:7);}
    else if(L.Clean>92&&Guest.Id%4==0)Remember(Guest,GoodClean,5);
    const int Score=Stars(Guest.Mood);
    Book(G,L.Id).Spent+=Guest.Spent;
    if(Guest.Party){S.Happenings.Party+=Guest.Size;S.Happenings.PartyMood+=Guest.Mood*Guest.Size;}
    if(Guest.Regular)RegularLeaves(G,Guest,Score);
    const int Chance=Guest.Regular||Guest.Type==Blogger?100:Score==1||Score==5?70:35;
    if(G.Roll(100)>=Chance)return;
    FTIReview Post;
    Post.Id=S.VisitorBook.Reviews+1;Post.Day=S.Day;Post.Minute=S.Minute;Post.Island=L.Id;Post.Type=Guest.Type;Post.Look=Guest.Look;Post.Stars=Score;Post.Regular=Guest.Regular;
    const bool Complain=Score<=2||(Score==3&&Guest.BadWeight>Guest.GoodWeight)||(Score==4&&!Guest.Good);
    Post.Moment=Complain?Guest.Bad:Guest.Good;Post.Info=Complain?Guest.BadInfo:Guest.GoodInfo;Post.Place=Complain?Guest.BadPlace:Guest.GoodPlace;
    if(const auto* Place=L.ById(Post.Place))Post.Kind=Place->Kind;
    PostReview(G,Post);
    if(Guest.Invited)
    {
        // Paid visit: the video goes out whatever it shows.
        const int Gain=Score>=5?9:Score==4?6:Score==3?1:Score==2?-5:-8;G.Award(0,Gain);
        G.Log(Gain>=6?FString::Printf(TEXT("博主发布了视频，人气 +%d"),Gain):Gain>0?FString(TEXT("博主发布了视频，人气 +1")):FString::Printf(TEXT("博主发布了差评视频，人气 %d"),Gain),true);
    }
    else if(Guest.Type==Blogger&&Score!=3)Buzz(G,Score>=4?2:-2);
    else if(Score==5&&G.Roll(100)<30)Buzz(G,1);
    else if(Score==1&&G.Roll(100)<30)Buzz(G,-1);
}
static void Serve(FSim& G,FTILand& L,FTIPlace& B,FTIGuest& Guest)
{
    auto& S=G.S;auto* Shop=ShopOf(S,B);
    if(!Shop){Guest.State=GuestIdle;Guest.Until=S.Minute;return;}
    bool Dear=false,Empty=false;
    const int Purse=PurseFor(Guest,Guest.Need);
    const int Product=Offers(G,L,*Shop,Guest.Need,Purse,Dear,Empty);
    if(Product<0)
    {
        for(int I=0;I<Guest.Size;++I)Lose(G,L,*Shop,Dear?LossPrice:Empty?LossStock:LossMenu);
        Feel(Guest,Dear?-5:-7);Remember(Guest,Dear?BadPrice:BadStock,Dear?8:11,B.Id,Guest.Need);Note(G,Guest,Dear?Harbor::Coin:Harbor::Crate,true);
        Guest.Wants[Guest.Need]=FMath::Max(0,Guest.Wants[Guest.Need]-25);Guest.Seen.AddUnique(B.Id);
        Guest.State=GuestIdle;Guest.Until=S.Minute;return;
    }
    const auto& P=Products[Product];
    const int Portions=Guest.Need==NeedBuy?1+int(Guest.Size>2):Guest.Size,Price=PriceOf(*Shop,Product)*Portions;
    const bool Home=Ingredients(G,L,*Shop,Product,Portions);
    Ring(G,L,*Shop,Product,Portions,Price);Shop->Abroad+=Price;
    Guest.Budget=FMath::Max(0,Guest.Budget-Price);Guest.Spent+=Price;
    const auto* Manager=Shop->Manager?L.Person(Shop->Manager):nullptr;
    const int Talent=Manager&&Manager->Work==B.Id&&!Manager->Resting?TalentOf(*Manager):-1;
    double Joy=2.+P.Appeal*1.6+(B.Level-1)*1.8+(Home&&P.ItemA>=0?1.:0.);
    if(Talent==TalentCook&&(P.Need==NeedEat||P.Need==NeedDrink))Joy+=2.;
    if(Talent==TalentTidy)Joy+=1.;
    if(Talent==TalentEnglish&&(Guest.Type==Worker||Guest.Type==Remote))Joy+=2.;
    if((Shop->AddOns&1<<AddCooling)&&(S.Weather==Heat||S.Season()==1))Joy+=2.;
    if((Shop->AddOns&1<<AddSeats)&&S.Weather==Sunny)Joy+=1.;
    if((Shop->AddOns&1<<AddLights)&&S.Minute>=18*60)Joy+=2.;
    if(B.Combo&1<<FreshCatch)Joy+=1.6;
    if(B.Combo&1<<KidsCorner&&Guest.Type==Family)Joy+=2.5;
    if(Shop->Cut)Joy+=1.5;
    static const int PriceJoy[5]={3,1,0,-4,-10};
    Joy+=PriceJoy[FMath::Clamp(Shop->Step,0,4)];
    if(Guest.Waited>20)Joy-=(Guest.Waited-20)*.2;
    if(Guest.Seen.Contains(B.Id))Joy*=.6;
    RateShop(*Shop,3.25+(Joy-6.)*.17);
    Feel(Guest,Joy);
    if(Joy>=8.)Note(G,Guest,Guest.Mood>=82?Harbor::Love:Harbor::Heart,false);else if(Joy<1.)Note(G,Guest,Harbor::Angry,true);
    if(Shop->Step>=3&&Joy<6)Remember(Guest,BadPrice,Shop->Step==4?12:7,B.Id,Product);
    if(Guest.Waited>=30)Remember(Guest,BadQueue,6+Guest.Waited/10,B.Id,Guest.Waited);
    if(Joy>=8.)Remember(Guest,P.Need==NeedPlay?GoodPlay:GoodProduct,int(Joy)+(P.Tags&Tag::Photo?2:0),B.Id,Product);
    else if(Shop->Step<=1)Remember(Guest,GoodCheap,7,B.Id,Product);
    const int Filled=P.Need==NeedEat?(P.Tags&Tag::Meal?85:50):P.Need==NeedPlay?60:75;
    Guest.Wants[P.Need]=FMath::Max(0,Guest.Wants[P.Need]-Filled);
    if(P.Need==NeedEat&&P.Tags&Tag::Meal)Guest.Wants[NeedDrink]=FMath::Min(100,Guest.Wants[NeedDrink]+12);
    if(B.Kind==Cafe)Guest.Wants[NeedRest]=FMath::Max(0,Guest.Wants[NeedRest]-60);
    Guest.Seen.AddUnique(B.Id);
    Guest.State=GuestInside;Guest.Until=S.Minute+FMath::Max(5,P.Stay);Guest.Waited=0;
    G.Emit(EHappen::ShopSale,Product,Price,B.Id,B.Cell,L.Id);
}
void ThinkGuests(FSim& G,FTILand& L)
{
    auto& S=G.S;auto& Guests=S.VisitorBook.Guests;
    for(int I=S.VisitorBook.Boats.Num()-1;I>=0;--I)
    {
        const auto Boat=S.VisitorBook.Boats[I];
        if(Boat.Island!=L.Id||Boat.Minute>S.Minute)continue;
        S.VisitorBook.Boats.RemoveAt(I);
        if(Boat.Stay){Settle(G,L,Boat.People);continue;}
        Land_(G,L,Boat.People,Boat.Type,Boat.By);
        G.Emit(EHappen::BoatIn,-1,Boat.People,0,Landing(G,L),L.Id);
    }
    if(Guests.IsEmpty())return;
    TMap<int,int> Queues;TMap<int,double> Rates;
    for(const auto& Guest:Guests)if(Guest.Island==L.Id&&(Guest.State==GuestQueue||Guest.State==GuestWalking)&&Guest.Place)Queues.FindOrAdd(Guest.Place)+=Guest.Size;
    for(const auto& B:L.Places)if(Sells(B.Kind)&&!Lodging(B.Kind)&&B.Ready())Rates.Add(B.Id,ServiceRate(G,L,B));
    const bool Shelter=L.Id==0&&StormIndoors(S);const int Calm=int(G.Bonus(EBonus::Patience,-1,L.Id));
    for(auto& Guest:Guests)
    {
        if(Guest.Island!=L.Id)continue;
        if(Shelter){if(Guest.State!=GuestAsleep){Guest.State=GuestAsleep;Guest.Place=Guest.Room;Guest.Waited=0;}continue;} // everybody sits inside and listens to the wind
        if(Guest.State==GuestAsleep)
        {
            if(S.Minute>=7*60+(Guest.Id%7)*15&&S.Minute<21*60){Guest.State=GuestIdle;Guest.Until=S.Minute;Guest.Place=0;}
            continue;
        }
        for(int Need=0;Need<CountNeeds;++Need)
        {
            int Tenths=Growth[Need]+(Need==NeedDrink&&(S.Weather==Heat||S.Season()==1)?6:0);
            Guest.Wants[Need]=FMath::Min(100,Guest.Wants[Need]+Tenths/10+int((S.Minute/5+Guest.Id+Need)%10<Tenths%10));
        }
        if(Guest.State==GuestInside||Guest.State==GuestLooking)
        {
            if(Guest.Until>S.Minute)continue;
            Guest.State=GuestIdle;Guest.Place=0;
        }
        if(Guest.State==GuestQueue)
        {
            Guest.Waited+=5;
            auto* Place=L.ById(Guest.Place);auto* Shop=Place?ShopOf(S,*Place):nullptr;
            const bool Shut=!Place||!Shop||!Trading(G,L,*Place,S.Minute);
            if(Shut||Guest.Waited>GuestTypes[Guest.Type].Patience+Calm)
            {
                if(Shop)for(int K=0;K<Guest.Size;++K)Lose(G,L,*Shop,Shut?LossClosed:LossQueue);
                if(Shop&&!Shut)RateShop(*Shop,1.4);
                Feel(Guest,Shut?-5:-9);Remember(Guest,Shut?BadClosed:BadQueue,Shut?7:12,Guest.Place,Shut?Guest.Need:Guest.Waited);
                Guest.Wants[Guest.Need]=FMath::Max(0,Guest.Wants[Guest.Need]-20);
                Guest.Seen.AddUnique(Guest.Place);Guest.Waited=0;Guest.State=GuestIdle;Guest.Place=0;
            }
        }
        if(Guest.State==GuestIdle&&Guest.Until<=S.Minute)
        {
            const int Before=Guest.Place;(void)Before;
            Decide(G,L,Guest,Queues,Rates);
            if(Guest.State==GuestWalking)Queues.FindOrAdd(Guest.Place)+=Guest.Size;
        }
    }
    // Counters work through their queues, longest wait first.
    for(auto& B:L.Places)
    {
        const double* Rate=Rates.Find(B.Id);if(!Rate)continue;
        auto* Shop=ShopOf(S,B);if(!Shop)continue;
        if(!Trading(G,L,B,S.Minute)){Shop->Credit=0;continue;}
        Shop->Credit=FMath::Min(Shop->Credit+*Rate/12.,FMath::Max(5.,*Rate/5.));
        for(;;)
        {
            FTIGuest* Next=nullptr;
            for(auto& Guest:Guests)if(Guest.Island==L.Id&&Guest.State==GuestQueue&&Guest.Place==B.Id&&(!Next||Guest.Waited>Next->Waited||(Guest.Waited==Next->Waited&&Guest.Id<Next->Id)))Next=&Guest;
            if(!Next||Shop->Credit<Next->Size)break;
            Shop->Credit-=Next->Size;Serve(G,L,B,*Next);
        }
    }
    // Line up in front of the door.
    for(const auto& B:L.Places)if(Rates.Contains(B.Id))
    {
        TArray<FTIGuest*> Line;for(auto& Guest:Guests)if(Guest.Island==L.Id&&Guest.State==GuestQueue&&Guest.Place==B.Id)Line.Add(&Guest);
        if(Line.IsEmpty())continue;
        Line.Sort([](const FTIGuest& A,const FTIGuest& C){return A.Waited!=C.Waited?A.Waited>C.Waited:A.Id<C.Id;});
        const FIntPoint Door=DoorOf(G.Maps[L.Id],B);
        const FVector2D Out=OpenTile(B.Kind)?FVector2D(-1,0):(Pt(Door)-Pt(B.Cell)).GetSafeNormal(),Side(-Out.Y,Out.X);
        for(int I=0;I<Line.Num();++I)
        {
            const int Row=I/5,Col=Row%2?4-I%5:I%5;
            Line[I]->Spot=Pt(Door)-Out*(.3-Row*.2)+Side*((Col-2)*.2);
        }
    }
}
void MoveGuests(FSim& G,FTILand& L,double Minutes)
{
    const auto& M=G.Maps[L.Id];auto& Guests=G.S.VisitorBook.Guests;
    for(int I=Guests.Num()-1;I>=0;--I)
    {
        auto& Guest=Guests[I];
        if(Guest.Island!=L.Id||Guest.State==GuestAsleep||Guest.State==GuestInside)continue;
        double Left=Minutes*(Guest.Type==Retired6?.8:1.);
        const auto& Way=M.Flow(Guest.Goal);
        for(int Guard=0;Left>1.e-5&&Guard<64;++Guard)
        {
            const FIntPoint Here=Cell(Guest.Position);
            FVector2D Aim=Guest.Spot;
            if(Here!=Guest.Goal)
            {
                FIntPoint Next=Here;int Best=FMap::Inside(Here)?Way[FMap::Id(Here)]:MAX_uint16;
                for(const auto& Step:Cardinal)
                {
                    const FIntPoint Try=Here+Step;
                    if(!FMap::Inside(Try)||!M.Walk(Try))continue;
                    const int Value=Way[FMap::Id(Try)];
                    if(Value<Best){Best=Value;Next=Try;}
                }
                if(Next==Here){Guest.Position=Guest.Spot;break;} // walled in by a new building: step aside
                const FVector2D Dir=Pt(Next)-Pt(Here);
                Aim=Pt(Next)+FVector2D(-Dir.Y,Dir.X)*(.12+(Guest.Id%5)*.05); // keep to one side of the street
            }
            const double Rate=FMap::Inside(Here)&&M.Cost[FMap::Id(Here)]<10?.62:.42;
            const FVector2D Gap=Aim-Guest.Position;const double Dist=Gap.Size();
            if(Dist<=Rate*Left)
            {
                Guest.Position=Aim;Left-=Dist/Rate;
                if(const FIntPoint Now=Cell(Aim);Now!=Here&&FMap::Inside(Now)){if(L.Steps.Num()!=FMap::Size)L.Steps.SetNumZeroed(FMap::Size);++L.Steps[FMap::Id(Now)];}
                if(Here==Guest.Goal){Left=0;break;}
            }
            else {Guest.Position+=Gap*(Rate*Left/Dist);Left=0;}
        }
        if(Cell(Guest.Position)!=Guest.Goal||FVector2D::Distance(Guest.Position,Guest.Spot)>.06)continue;
        if(Guest.State==GuestLeaving){Finish(G,L,Guest);Guests.RemoveAt(I);continue;}
        if(Guest.State!=GuestWalking)continue;
        const auto* Place=L.ById(Guest.Place);
        if(!Place||!Place->Ready()){Guest.State=GuestIdle;Guest.Until=G.S.Minute;Guest.Place=0;continue;}
        if(Guest.Need==NeedSleep){Guest.State=GuestAsleep;continue;}
        if(Sells(Place->Kind)&&!Lodging(Place->Kind)&&!FreeWorth(Place->Kind,Guest.Need)){Guest.State=GuestQueue;Guest.Waited=0;continue;}
        const int Worth=FreeWorth(Place->Kind,Guest.Need);
        const bool Known=Guest.Seen.Contains(Place->Id);
        Guest.State=GuestLooking;Guest.Until=G.S.Minute+(Guest.Need==NeedRest?10:20);
        Guest.Wants[Guest.Need]=FMath::Max(0,Guest.Wants[Guest.Need]-(Guest.Need==NeedSee?50:Guest.Need==NeedRest&&Place->Kind!=Toilet?40:70));
        if(Guest.Need==NeedRest&&Place->Kind!=Toilet&&!L.Built(Toilet)&&(Guest.Id+G.S.Minute/5)%4==0){Feel(Guest,-4);Remember(Guest,BadToilet,8);}
        Feel(Guest,Known?1:Worth+(Guest.Type==Blogger?2:0));
        if(Guest.Need==NeedSee&&!Known)Remember(Guest,GoodView,Worth*2,Place->Id,Place->Kind);
        Guest.Seen.AddUnique(Place->Id);
    }
}
void SettleGuests(FSim& G,FTILand& L)
{
    auto& S=G.S;auto& Guests=S.VisitorBook.Guests;
    L.Booking=0;
    for(int I=Guests.Num()-1;I>=0;--I)
    {
        auto& Guest=Guests[I];
        if(Guest.Island!=L.Id)continue;
        auto* Room=Guest.Room?L.ById(Guest.Room):nullptr;
        const bool Stranded=CutOff(G,L)&&S.Day>=Guest.LastDay,Storm=S.Storm.Lands==S.Day&&S.Storm.Turn==TurnHit&&L.Id==0;
        if(!Room&&Stranded&&FindRoom(G,L,Guest)){Room=L.ById(Guest.Room);Guest.LastDay=S.Day+1;}
        if(!Room)
        {
            // A night on the office floor. With food and company it makes a good story.
            if(Stranded&&Storm&&S.Storm.Guard&1<<GuardSupplies)Remember(Guest,GoodStorm,17);
            else if(Stranded){Feel(Guest,-15);Remember(Guest,BadStorm,15);}
            Finish(G,L,Guest);Guests.RemoveAt(I);continue;
        }
        if(Guest.LastDay<=S.Day)Guest.LastDay=S.Day+1;
        const int Product=ShopKindProducts(Room->Kind,0);
        auto& Shop=OpenShop(G,L.Id,*Room);
        const int Price=PriceOf(Shop,Product)*Guest.Size;
        Ingredients(G,L,Shop,Product,Guest.Size);Ring(G,L,Shop,Product,Guest.Size,Price);Shop.Abroad+=Price;
        Guest.Spent+=Price;L.Booking+=Guest.Size;S.TotalGuests+=Guest.Size;
        double Joy=3.+Products[Product].Appeal*1.2+(Room->Level-1)*2.;
        bool Quiet=true;
        for(const auto& B:L.Places)if(B.Ready()&&(B.Kind==Cannery||B.Kind==Workshop||B.Kind==Loom||B.Kind==Barbecue||B.Kind==Wind)&&Range(B.Cell,Room->Cell)<=4){Quiet=false;break;}
        if(!Quiet){Joy-=7.;Remember(Guest,BadNoise,10,Room->Id);}
        if(Guest.Type==Remote&&!L.Built(Mast)){Joy-=4.;Remember(Guest,BadSignal,9,Room->Id);}
        if(L.Thirst>0||L.Demand>L.Power)Joy-=4.;
        static const int PriceJoy[5]={3,1,0,-3,-8};Joy+=PriceJoy[FMath::Clamp(Shop.Step,0,4)];
        if(Coast(L.Id,Pt(Room->Cell))<4.)Joy+=2.;
        RateShop(Shop,3.3+(Joy-6.)*.17);Feel(Guest,Joy);
        if(Joy>=8.)Remember(Guest,GoodRoom,int(Joy)+2,Room->Id);
        Guest.State=GuestAsleep;Guest.Place=Room->Id;Guest.Goal=DoorOf(G.Maps[L.Id],*Room);Guest.Position=Guest.Spot=Pt(Guest.Goal);
        const auto& Type=GuestTypes[Guest.Type];
        Guest.Budget=FMath::RoundToInt(Type.Budget*Guest.Size*(Rich(Guest)?3:1)*(80+G.Roll(51))/100*(1.+G.Bonus(EBonus::GuestMoney,-1,L.Id)));
        Guest.Wants={55,40,55,50,20,0,40};
        if(Guest.Seen.Num()>8)Guest.Seen.RemoveAt(0,Guest.Seen.Num()-8);
        Guest.Waited=0;Guest.Until=0;
    }
}
void Locals(FSim& G,FTILand& L,int Hour)
{
    // People who live here eat and drink out too. That keeps the shops going on quiet weekdays.
    const int Need=Hour==19?NeedPlay:Hour==15||Hour==10?NeedDrink:NeedEat;
    const int Chance=Hour==8?28:Hour==10?16:Hour==12?46:Hour==15?24:Hour==18?40:Hour==19?22:Hour==20?14:0;
    if(!Chance)return;
    TMap<int,int> Served;
    for(auto& Person:L.People)
    {
        if(!Person.Adult()||G.Roll(100)>=Chance)continue;
        const int Purse=FMath::Min(110*G.S.Treasury.Prices/1000,Person.Balance*10/6);
        FTIShop* Best=nullptr;int Product=-1;double Score=-1.e9;
        const auto* House=L.ById(Person.Home);
        for(auto& Shop:G.S.Market.Shops)
        {
            if(Shop.Island!=L.Id)continue;
            const auto* Place=L.ById(Shop.Place);
            if(!Place||!Trading(G,L,*Place,G.S.Minute)||Served.FindRef(Shop.Place)>=ServiceRate(G,L,*Place)*.6)continue;
            bool Dear=false,Empty=false;const int Item=Offers(G,L,Shop,Need,Purse,Dear,Empty);
            if(Item<0)continue;
            const double Value=Products[Item].Appeal*6.+(Shop.Stars?(Shop.Stars-300)*.05:0.)-PriceOf(Shop,Item)*220./FMath::Max(200,G.S.Treasury.Prices)-(House?Range(House->Cell,Place->Cell)*1.1:0.)+(Shop.AddOns&1<<AddMember?9.:0.)+G.Roll(12);
            if(Value>Score){Score=Value;Best=&Shop;Product=Item;}
        }
        if(!Best||Score<-14.)continue;
        const int Price=PriceOf(*Best,Product);
        Ingredients(G,L,*Best,Product,1);Ring(G,L,*Best,Product,1,Price);
        ++Served.FindOrAdd(Best->Place);Best->Credit-=1.; // guests wait while the regulars are served
        Person.Balance=FMath::Max(0,Person.Balance-FMath::Max(1,FMath::RoundToInt(Price*.1)));
        Person.Hunger=FMath::Min(100,Person.Hunger+(Need==NeedEat?(Products[Product].Tags&Tag::Meal?38:22):6));
        Person.Mood=FMath::Min(100,Person.Mood+(Products[Product].Appeal>=4?2:1));
        if(Need==NeedEat)G.RecordCommunityUse(ECommunityUse::SharedMeals,L.Id,1);
    }
}

struct FVisitorModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Visitors");}
    void Morning(FSim& G)override
    {
        // Fame fades unless something new keeps people talking.
        G.S.VisitorBook.Buzz=0;
        if(G.S.Fame>12){const int Loss=(G.S.Fame-10)*3;G.S.Fame-=Loss/100+int(G.Roll(100)<Loss%100);}
    }
    bool Valid(const FTISession& S)const override
    {
        const auto& V=S.VisitorBook;
        if(V.Rating<0||V.Rating>50||V.Guests.Num()>1200||V.Posts.Num()>120||V.Boats.Num()>40)return false;
        TSet<int> Ids;
        for(const auto& Guest:V.Guests)
        {
            if(!S.Lands.IsValidIndex(Guest.Island)||!S.Lands[Guest.Island].Owned||Ids.Contains(Guest.Id)||Guest.Type<0||Guest.Type>=CountGuestTypes||Guest.Size<1||Guest.Size>6)return false;
            if(Guest.State<0||Guest.State>GuestAsleep||Guest.Mood<0||Guest.Mood>100||Guest.Wants.Num()!=CountNeeds||Guest.Position.ContainsNaN()||!FMap::Inside(Cell(Guest.Position))||!FMap::Inside(Guest.Goal))return false;
            Ids.Add(Guest.Id);
        }
        for(const auto& Post:V.Posts)if(Post.Stars<1||Post.Stars>5||Post.Moment<0||Post.Moment>=CountMoments||Post.Type<0||Post.Type>=CountGuestTypes)return false;
        for(const auto& Boat:V.Boats)if(!S.Lands.IsValidIndex(Boat.Island)||Boat.People<1||Boat.People>1000)return false;
        return true;
    }
};
FModule& VisitorModule()
{
    static FVisitorModule Module;
    return Module;
}
}
