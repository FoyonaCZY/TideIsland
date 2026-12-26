#include "IslandShift.h"
#include "HarborShift.h"
#include "IslandAvatar.h"
#include "IslandFestival.h"
#include "IslandModules.h"
#include "IslandParty.h"
#include "IslandShops.h"
#include "IslandSim.h"

namespace Tide
{
bool CanStandIn(int Kind){return Kind==Kitchen||Kind==Bakery||Kind==Cafe||Kind==JuiceBar||Kind==Barbecue||Kind==Market||Kind==GiftShop;}
int FRushRival::Points(double T)const{const double K=FMath::Clamp(T/FRush::Length,0.,1.);return FMath::FloorToInt(Goal*FMath::Clamp(K*.82+K*K*.18+.02*FMath::Sin(T*.45+Sway)*K,0.,1.));}
int FRush::Stars()const
{
    if(Contest()){const int Place_=Rank();return Served<4?0:Place_==1?3:Place_==2?2:Place_==3?1:0;}
    const int All=Served+Lost;if(All<4)return 0;
    const double Share=double(Served)/All;
    return Share>=.9&&Goldens>=6?3:Share>=.75?2:Share>=.45?1:0;
}
void FRush::Arrive()
{
    int Seat=-1;for(int Try=0;Try<12&&Seat<0;++Try){const int S=Dice.RandRange(0,Places-1);if(!Line[S].Id)Seat=S;}
    if(Seat<0)return;
    auto& Guest=Line[Seat];Guest=FRushGuest();Guest.Id=++LastId;Guest.Look=Dice.RandRange(0,99999);Guest.Born=Clock;
    // Easy at first: one thing, plenty of time.
    const double Heat=FMath::Clamp(Clock/45.,0.,1.);
    const int Roll=Dice.RandRange(0,99),Count=Roll<70-Heat*45?1:Roll<100-Heat*28?2:3;
    double Work=0;
    for(int I=0;I<Count;++I){const int Slot=Dice.RandRange(0,Menu.Num()-1);Guest.Wants.Add(Slot);Guest.Got.Add(false);Work+=Make[Slot];}
    Guest.Patience=Guest.Left=9.5-Heat*2.+Work*1.15+Count*1.6;
    // Something may already be waiting on the shelf.
    // Only for what is still open: a second portion nobody wants goes straight back to the shelf, and this would never end.
    auto Asks=[&](int Slot){for(int I=0;I<Guest.Wants.Num();++I)if(Guest.Wants[I]==Slot&&!Guest.Got[I])return true;return false;};
    for(int I=0;I<Ready.Num();){const auto Item=Ready[I];if(Asks(Item.Slot)){Ready.RemoveAt(I);Hand(Item.Slot,Item.Golden,-1);}else ++I;}
}
void FRush::Hand(int Slot,bool Golden,int Burner)
{
    // Whoever has waited longest for this gets it.
    FRushGuest* To=nullptr;int Want=-1,Seat=-1;
    for(int S=0;S<Places;++S)
    {
        auto& Guest=Line[S];if(!Guest.Id||Guest.Gone>=0||(To&&Guest.Born>=To->Born))continue;
        for(int I=0;I<Guest.Wants.Num();++I)if(Guest.Wants[I]==Slot&&!Guest.Got[I]){To=&Guest;Want=I;Seat=S;break;}
    }
    if(!To)
    {
        if(Ready.Num()>=Shelf){Notes.Add({FRushNote::Waste,Clock,-1,Burner,Ready[0].Slot});Ready.RemoveAt(0);++Wasted;Combo=0;}
        Ready.Add({Slot,9.,Golden});return;
    }
    To->Got[Want]=true;++Sold[Slot];
    const int Price=Products[Menu[Slot]].Price;Sales+=Price;To->Paid+=Price;
    if(Golden)To->Tip+=2+Price/25;
    Notes.Add({FRushNote::Serve,Clock,Seat,Burner,Slot});
    if(To->Open())return;
    To->Happy=true;To->Gone=Clock;++Served;++Combo;Best=FMath::Max(Best,Combo);
    To->Tip+=FMath::RoundToInt((To->Left/To->Patience>.45?.12:.05)*To->Paid)+FMath::Min(Combo,12)/2;
    Tips+=To->Tip;Notes.Add({FRushNote::Money,Clock,Seat,-1,To->Paid+To->Tip});
    if(Combo==5||Combo==10||Combo==15)Notes.Add({FRushNote::Combo,Clock,Seat,-1,Combo});
}
bool FRush::Start(int Slot)
{
    if(Stage!=2||!Menu.IsValidIndex(Slot))return false;
    for(auto& Burner:Burners)if(Burner.Slot<0){Burner.Slot=Slot;Burner.T=0;Burner.Need=Make[Slot];Burner.Hit=false;return true;}
    return false;
}
bool FRush::Hit()
{
    if(Stage!=2)return false;
    int Best_=-1;
    for(int I=0;I<Burners.Num();++I)if(Burners[I].Slot>=0&&!Burners[I].Hit&&Burners[I].T/Burners[I].Need>=Window&&(Best_<0||Burners[I].T/Burners[I].Need>Burners[Best_].T/Burners[Best_].Need))Best_=I;
    if(Best_<0){Notes.Add({FRushNote::Miss,Clock,-1,-1,0});Combo=FMath::Max(0,Combo-2);return false;}
    auto& Burner=Burners[Best_];Burner.Hit=true;Burner.T=Burner.Need;Burner.Flash=1;++Goldens;
    Notes.Add({FRushNote::Golden,Clock,-1,Best_,0});return true;
}
void FRush::Tick(double Dt)
{
    if(Stage==1){Clock+=Dt;if(Clock>=CountIn){Clock=0;Next=.2;Stage=2;}return;}
    if(Stage!=2)return;
    Clock+=Dt;
    for(int I=0;I<Burners.Num();++I)
    {
        auto& Burner=Burners[I];Burner.Flash=FMath::Max(0.,Burner.Flash-Dt*2.6);
        if(Burner.Slot<0)continue;
        Burner.T+=Dt;
        if(Burner.T>=Burner.Need){const int Slot=Burner.Slot;const bool Golden=Burner.Hit;Burner.Slot=-1;Hand(Slot,Golden,I);}
    }
    for(int I=Ready.Num()-1;I>=0;--I)if((Ready[I].Left-=Dt)<=0){Notes.Add({FRushNote::Waste,Clock,-1,-1,Ready[I].Slot});Ready.RemoveAt(I);++Wasted;Combo=0;}
    for(int S=0;S<Places;++S)
    {
        auto& Guest=Line[S];if(!Guest.Id)continue;
        if(Guest.Gone>=0){if(Clock-Guest.Gone>1.1)Guest=FRushGuest();continue;}
        Guest.Left-=Dt;
        if(Guest.Left<=0){Guest.Gone=Clock;++Lost;Combo=0;Notes.Add({FRushNote::Walkout,Clock,S,-1,0});}
    }
    Next-=Dt;
    if(Next<=0&&Clock<Length-6){Arrive();Next=FMath::Lerp(3.7,1.95,FMath::Clamp(Clock/42.,0.,1.))/Pace*(.85+Dice.FRand()*.3);}
    Notes.RemoveAll([&](const FRushNote& Note){return Clock-Note.Born>2.2;});
    bool Waiting=false;for(const auto& Guest:Line)Waiting|=Guest.Id&&Guest.Gone<0;
    if(Clock>=Length||(Clock>Length-5&&!Waiting))Stage=3;
}
bool OpenRush(FSim& G,int Id,FRush& R)
{
    const auto* Place=G.Here().ById(Id);
    if(!Place||!CanStandIn(Place->Kind))return G.Fail(TEXT("无需帮忙"));
    if(Place->Owner)return G.Fail(TEXT("私有店铺"));
    if(!Place->Ready())return G.Fail(TEXT("已停业"));
    if(G.S.Minute>=21*60)return G.Fail(TEXT("21:00 后停止"));
    if(G.S.Energy<14)return G.Fail(TEXT("体力不足"));
    auto& Shop=OpenShop(G,G.S.Local,*Place);
    if(Shop.Cover>G.S.Minute)return G.Fail(TEXT("1 小时后可用"));
    R=FRush();R.Place=Id;R.Kind=Place->Kind;R.Pace=1.+FMath::Min(.35,G.S.Market.StoodIn*.025);R.Window=1.-.24*(1.+G.Bonus(EBonus::CounterCalm));R.Dice.Initialize(G.S.Day*977+G.S.Minute*31+Id);
    for(int Product:Shop.Menu)if(R.Menu.Num()<5)R.Menu.Add(Product);
    for(int I=0;R.Menu.Num()<3;++I){const int Product=ShopKindProducts(Place->Kind,I);if(Product<0)break;R.Menu.AddUnique(Product);}
    if(R.Menu.IsEmpty())return G.Fail(TEXT("菜单为空"));
    for(int Product:R.Menu)
    {
        const auto& P=Products[Product];
        R.Make.Add(P.Tags&Tag::Meal?3.1:P.Need==NeedBuy?1.1:P.Need==NeedDrink?1.8:P.Tags&Tag::Sweet?2.4:1.6);
        R.Sold.Add(0);
    }
    R.Burners.SetNum(2+Place->Level);R.Line.SetNum(FRush::Places);
    R.Stage=1;return true;
}
bool OpenContest(FSim& G,FRush& R)
{
    if(const FString Issue=PartyIssue(G);!Issue.IsEmpty())return G.Fail(Issue);
    const FTIPlace* Grill=nullptr;for(int Kind:{Barbecue,Kitchen})for(const auto& B:G.Here().Places)if(!Grill&&B.Kind==Kind&&B.Ready()&&!B.Owner)Grill=&B;
    if(!Grill)return G.Fail(TEXT("需烧烤摊或大排档"));
    R=FRush();R.Place=Grill->Id;R.Kind=Barbecue;R.Pace=1.22;R.Window=1.-.24*(1.+G.Bonus(EBonus::CounterCalm));R.Dice.Initialize(G.S.Day*977+11);
    for(int Product:{21,22,23,44}){R.Menu.Add(Product);R.Make.Add(Product==23?1.2:Product==44?1.9:2.7);R.Sold.Add(0);}
    R.Burners.SetNum(4);R.Line.SetNum(FRush::Places);
    const FTIPerson* Cook=nullptr;for(const auto& P:G.Here().People)if(P.StoryArc==0)Cook=&P;
    R.Rivals={{Cook?*Cook->Name:TEXT("金沙国老周"),Cook?PortraitIndex(*Cook):37,62,.4},{TEXT("鲸湾小丁"),44,50,2.},{TEXT("新手摊主"),23,33,4.1}};
    R.Stage=1;return true;
}
FRushPay CloseRush(FSim& G,FRush& R)
{
    FRushPay Pay;auto& L=G.Here();auto* Place=L.ById(R.Place);
    if(R.Contest())
    {
        if(R.Stage!=3){R.Stage=0;return Pay;}
        static const int Prize[]={0,800,400,200,60};const int Rank=R.Rank();Pay.Tips=PartyReward(G,BeerFest,R.Stars(),Prize[FMath::Clamp(Rank,1,4)]).Yuan;Pay.Speed=Rank;
        R.Stage=0;++G.Revision;return Pay;
    }
    if(!Place||R.Stage!=3){R.Stage=0;return Pay;}
    auto& Shop=OpenShop(G,G.S.Local,*Place);
    for(int Slot=0;Slot<R.Menu.Num();++Slot)if(R.Sold[Slot]>0)
    {
        const int Price=PriceOf(Shop,R.Menu[Slot]);
        Ingredients(G,L,Shop,R.Menu[Slot],R.Sold[Slot]);Ring(G,L,Shop,R.Menu[Slot],R.Sold[Slot],Price*R.Sold[Slot]);
        Pay.Sales+=Price*R.Sold[Slot];
    }
    Shop.Till+=R.Tips;Shop.Today.Revenue+=R.Tips;Pay.Tips=R.Tips;
    const int All=FMath::Max(1,R.Served+R.Lost);const double Share=double(R.Served)/All;
    Pay.Speed=6+FMath::RoundToInt(Share*18);
    Shop.Cover=G.S.Minute+60;Shop.Help=Pay.Speed;
    for(int I=0;I<3;++I)RateShop(Shop,2.6+R.Stars()*.8);
    for(auto& Person:L.People)if(Person.Work==Place->Id){Person.Mood=FMath::Min(100,Person.Mood+3);Person.Affinity=FMath::Min(100,Person.Affinity+1);}
    G.S.Energy=FMath::Max(0,G.S.Energy-14);++G.S.Market.StoodIn;G.S.Market.BestRush=FMath::Max(G.S.Market.BestRush,R.Served);
    G.Award(6+R.Stars()*4,R.Stars()==3?1:0);
    G.Emit(EHappen::StoodIn,R.Stars(),R.Served,R.Place,Place->Cell);
    R.Stage=0;++G.Revision;return Pay;
}
struct FShiftModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Shift");}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::ShiftCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::ShiftPages(UI,Page);}
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::ShiftTick(P,Dt);}
    void Cast(AIslandCaptain& P,double Time)override{Harbor::ShiftCast(P,Time);}
};
FModule& ShiftModule()
{
    static FShiftModule Module;
    return Module;
}
}
