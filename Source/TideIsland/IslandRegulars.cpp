#include "IslandRegulars.h"
#include "IslandGroup.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandVisitors.h"

// Rules for the ten guests who keep coming back. What they say stands in IslandRegularTexts.cpp.
namespace Tide
{
namespace
{
constexpr int LastBoat=15*60;       // nobody comes for the day after that
uint32 Dice(const FSim& G,int Salt){uint32 H=uint32(G.S.Day)*2654435761u^uint32(Salt)*40503u^uint32(G.S.TotalVisitors+7)*2246822519u;H^=H>>13;H*=3266489917u;return H^H>>16;} // not the dice of the island
FTIRegular* StateOf(FTISession& S,int Who){return S.Regulars.All.IsValidIndex(Who)?&S.Regulars.All[Who]:nullptr;}
const FTIRegular* StateOf(const FTISession& S,int Who){return S.Regulars.All.IsValidIndex(Who)?&S.Regulars.All[Who]:nullptr;}
FTIGuest* GuestOf(FSim& G,int Who){const auto* X=StateOf(G.S,Who);return X&&X->Guest?G.S.VisitorBook.Guests.FindByPredicate([&](const FTIGuest& Q){return Q.Id==X->Guest;}):nullptr;}
void Closer(FSim& G,int Who,int By)
{
    auto& X=*StateOf(G.S,Who);const int Before=X.Bond;X.Bond=FMath::Clamp(X.Bond+By,0,100);
    if(auto* Guest=GuestOf(G,Who))Guest->Mood=FMath::Clamp(Guest->Mood+By/2,0,100);
    if(Before<BondFriend&&X.Bond>=BondFriend)
    {
        G.Log(FString(Regulars[Who].Name)+TEXT("成为老朋友  ")+Regulars[Who].Perk);
        G.Emit(EHappen::Befriended,-1,X.Bond,0,FIntPoint(-99,-99),0);
    }
}
bool Pays(FSim& G,int Yuan)
{
    if(Yuan>0&&G.S.Wallet<FMath::DivideAndRoundUp(Yuan,10))return false;
    if(const int Tens=Yuan>0?FMath::Max(1,FMath::RoundToInt(Yuan*.1)):-FMath::RoundToInt(-Yuan*.1))G.Change(Yuan>0?Events:Guests,-Tens);
    return true;
}
const FTIShop* SellerOf(const FSim& G,int Product)
{
    // Somebody who has it on the menu, preferably one who is open right now.
    const auto& L=G.S.Lands[0];const FTIShop* Any=nullptr;
    for(const auto& Shop:G.S.Market.Shops)if(Shop.Island==0&&Shop.Menu.Contains(Product))if(const auto* B=L.ById(Shop.Place);B&&B->Ready()&&!B->Owner)
    {
        if(CanServe(L,Shop,Product)&&Trading(G,L,*B,G.S.Minute))return &Shop;
        if(!Any)Any=&Shop;
    }
    return Any;
}
}
int RegularBy(const FTISession& S,int Guest)
{
    if(Guest>0)for(int I=0;I<S.Regulars.All.Num();++I)if(S.Regulars.All[I].Guest==Guest)return I;
    return -1;
}
const FTIGuest* RegularGuest(const FSim& G,int Who){return GuestOf(const_cast<FSim&>(G),Who);}
bool RegularMet(const FTISession& S,int Who){const auto* X=StateOf(S,Who);return X&&X->Greeted==S.Day;}
bool WishGranted(const FSim& G,const FRegularWish& Wish)
{
    const auto& L=G.S.Lands[0];
    if(Wish.Kind==WishBuild)return L.Built(Wish.Arg)>0;
    for(const auto& Shop:G.S.Market.Shops)if(Shop.Island==0)if(const auto* B=L.ById(Shop.Place);B&&B->Ready()&&!B->Owner)
    {
        if(Wish.Kind==WishSell){if(Shop.Menu.Contains(Wish.Arg))return true;continue;}
        if(B->Kind!=Wish.Arg)continue;
        if(Wish.Kind==WishCheap&&Shop.Step<=1)return true;
        if(Wish.Kind==WishNoon&&OnShift(G.S,*B,12))return true;
        if(Wish.Kind==WishLate&&OnShift(G.S,*B,20))return true;
    }
    return false;
}
int NextWish(const FSim& G,int Who)
{
    const auto* X=StateOf(G.S,Who);if(!X||X->Wish>=0)return -1;
    for(int I=0;I<4;++I)if(!(X->Granted&1<<I)&&!WishGranted(G,Regulars[Who].Wishes[I]))
    {
        // Nobody asks about opening hours of a shop that does not exist.
        const auto& Wish=Regulars[Who].Wishes[I];
        if((Wish.Kind==WishCheap||Wish.Kind==WishNoon||Wish.Kind==WishLate)&&!G.S.Lands[0].Built(Wish.Arg))continue;
        if(Wish.Kind==WishSell&&!G.S.Lands[0].Built(Products[Wish.Arg].Kind)&&G.Locked(Products[Wish.Arg].Kind))continue;
        if(Wish.Kind==WishBuild&&G.Locked(Wish.Arg))continue;
        return I;
    }
    return -1;
}
bool StoryPending(const FSim& G,int Who)
{
    const auto* X=StateOf(G.S,Who);if(!X||X->Step>=4||X->Told==G.S.Day)return false;
    const int Needs=Regulars[Who].Visits[X->Step].Needs;return Needs<0||G.S.Lands[0].Built(Needs)>0;
}
FString RegularHello(const FSim& G,int Who,bool Again)
{
    const auto* X=StateOf(G.S,Who);if(!X)return FString();const auto& R=Regulars[Who];FString Out;
    auto Add=[&](const FString& Text){if(!Out.IsEmpty())Out+=TEXT("\n\n");Out+=Text;};
    // First the promise. Then what happened since.
    if(Again&&!StoryPending(G,Who))return R.Later[(X->Visits+Who+1)%4];
    if(Again){}
    else if(X->Kept&&R.Wishes[FMath::Clamp(X->KeptWish,0,3)].Ask)Add(X->Kept>0?R.Wishes[X->KeptWish].Thanks:R.Wishes[X->KeptWish].Sigh);
    else if(X->Missed>=1&&X->Visits>1&&StoryPending(G,Who)&&X->Step>0)Add(TEXT("“上回来没见着您，最近忙什么呢？”"));
    if(StoryPending(G,Who))Add(R.Visits[X->Step].Hello);
    else if(!X->Kept||Again)Add(R.Later[(X->Visits+Who)%4]);
    return Out;
}
bool GreetRegular(FSim& G,int Who)
{
    auto* X=StateOf(G.S,Who);auto* Guest=GuestOf(G,Who);if(!X||!Guest)return false;
    if(X->Greeted==G.S.Day)return true;
    X->Greeted=G.S.Day;X->Kept=0;X->KeptWish=-1;
    if(X->Wish>=0)
    {
        // They look around before they say hello.
        const bool Done=WishGranted(G,Regulars[Who].Wishes[X->Wish]);X->Kept=Done?1:-1;X->KeptWish=X->Wish;
        if(Done){X->Granted|=1<<X->Wish;X->Wish=-1;X->Broken=0;Closer(G,Who,16);if(G.S.Fame<100)G.Award(0,1);}
        else if(++X->Broken>=2){X->Wish=-1;X->Broken=0;Closer(G,Who,-8);}
        else Closer(G,Who,-3);
    }
    else Closer(G,Who,X->Step>=4||!StoryPending(G,Who)?5:2);
    G.Emit(EHappen::Talked,-1,X->Bond,0,Cell(Guest->Position),0);
    return true;
}
bool AnswerRegular(FSim& G,int Who,int Choice,FString& Reply)
{
    auto* X=StateOf(G.S,Who);if(!X||!GuestOf(G,Who)||!StoryPending(G,Who))return false;
    const auto& Visit=Regulars[Who].Visits[X->Step];const auto& Pick=Choice?Visit.B:Visit.A;
    if(!Pays(G,Pick.Yuan))return G.Fail(TEXT("余额不足"));
    Reply=Pick.Answer;const int Part=X->Step++;if(Choice)X->Choices|=1<<Part;X->Told=G.S.Day;X->Missed=0;
    Closer(G,Who,Pick.Bond);
    // Some answers have consequences beyond a warm feeling.
    auto& S=G.S;auto& L=S.Lands[0];
    auto Boat=[&](int People,int Type){FTIBoat B;B.Island=0;B.Minute=FMath::Min(S.Minute+60,17*60);B.People=People;B.Type=Type;S.VisitorBook.Boats.Add(B);};
    if(Who==RegTeacher&&Part==1)Boat(24,Family);                                  // the class is two boats behind
    if(Who==RegAunt&&Part==3)S.Regulars.All[Who].Next=S.Day+6;                    // the whole group next week
    if(Who==RegVlog&&Part==1&&S.Fame<100)G.Award(0,3);
    if(Who==RegVlog&&Part==3&&Choice==0&&S.Fame<100)G.Award(0,2);
    if(Who==RegPair&&Part==3){G.Change(Guests,600);G.Log(TEXT("婚礼定金 +6,000"));}
    if(Who==RegTang&&Part==3)Boat(16,Worker);
    if((Who==RegGu||Who==RegSurfer)&&Part==3&&Choice==0)
    {
        int House=0;for(const auto& B:L.Places)if(IsHome(B.Kind)&&B.Ready()&&!B.Owner&&L.Occupants(B.Id)<B.Capacity()){House=B.Id;break;}
        const int Count=L.People.Num();
        if(House)G.AddImmigrant(L,House,Who==RegGu?31:26);
        if(L.People.Num()>Count)
        {
            // They stay for good, with the same face.
            auto& R=L.People.Last();R.Name=Regulars[Who].Name;R.Face=Regulars[Who].Face;R.Affinity=FMath::Max(R.Affinity,45);R.Mood=88;R.Skill=FMath::Max(R.Skill,4);X->Lives=R.Id;
            if(auto* Guest=GuestOf(G,Who)){R.Position=Guest->Position;const int Id=Guest->Id;S.VisitorBook.Guests.RemoveAll([Id](const FTIGuest& Q){return Q.Id==Id;});}
            X->Guest=0;X->Next=0;G.Assign(L);G.Log(R.Name+TEXT("入住"));G.Emit(EHappen::MovedIn,-1,0,R.Id,Cell(R.Position),0);
        }
        else {--X->Step;X->Told=S.Day;Reply=TEXT("“真有？……一间空的都没有啊。”\n\n他说不急，等你盖好了他再来问一遍。");}
    }
    ++G.Revision;
    return true;
}
FString TreatIssue(const FSim& G,int Who)
{
    const auto* X=StateOf(G.S,Who);if(!X||!RegularGuest(G,Who))return TEXT("不在岛上");
    if(X->Treated==G.S.Day)return TEXT("今日已请");
    const auto& P=Products[Regulars[Who].Love];const auto* Shop=SellerOf(G,Regulars[Who].Love);
    if(!Shop)return G.S.Lands[0].Built(P.Kind)?TEXT("未上架"):FString(TEXT("需要"))+Plans[P.Kind].Label;
    if(!CanServe(G.S.Lands[0],*Shop,Regulars[Who].Love))return TEXT("已售罄");
    if(G.S.Wallet<FMath::DivideAndRoundUp(P.Price,10))return TEXT("余额不足");
    return FString();
}
bool TreatRegular(FSim& G,int Who,FString& Reply)
{
    if(const FString Why=TreatIssue(G,Who);!Why.IsEmpty())return G.Fail(Why+TEXT("。"));
    auto& X=*StateOf(G.S,Who);const auto& R=Regulars[Who];auto* Guest=GuestOf(G,Who);
    if(!Pays(G,Products[R.Love].Price*FMath::Max(1,FMath::Min(2,Guest->Size))))return G.Fail(TEXT("余额不足"));
    X.Treated=G.S.Day;Reply=R.Treat;Closer(G,Who,10);
    const int Need=Products[R.Love].Need;if(Guest->Wants.IsValidIndex(Need))Guest->Wants[Need]=FMath::Max(0,Guest->Wants[Need]-50);
    G.Emit(EHappen::Gifted,-1,X.Bond,0,Cell(Guest->Position),0);
    return true;
}
bool PromiseRegular(FSim& G,int Who,int Wish)
{
    auto* X=StateOf(G.S,Who);if(!X||X->Wish>=0||Wish<0||Wish>3||X->Granted&1<<Wish)return false;
    X->Wish=Wish;X->Broken=0;Closer(G,Who,3);return true;
}
FString RegularNext(const FSim& G,int Who)
{
    const auto* X=StateOf(G.S,Who);if(!X||X->Lives)return FString();
    if(RegularGuest(G,Who))return TEXT("在岛上");
    const int Days=X->Next-G.S.Day;
    if(!X->Visits)return FString();
    if(Regulars[Who].Needs>=0&&!G.S.Lands[0].Built(Regulars[Who].Needs))return FString(TEXT("需要"))+Plans[Regulars[Who].Needs].Label;
    return Days<=0?FString(TEXT("即将到访")):Days==1?FString(TEXT("明天到访")):FString::Printf(TEXT("%d 天后到访"),Days);
}
void CallOver(FSim& G,int Who)
{
    auto* Guest=GuestOf(G,Who);if(!Guest||Guest->State==GuestQueue)return; // nobody gives up their place in a queue
    if(Guest->State==GuestLeaving&&G.S.Minute>=Guest->LeaveAt)Guest->LeaveAt=G.S.Minute+20;
    Guest->State=GuestIdle;Guest->Place=0;Guest->Until=G.S.Minute+20;Guest->Spot=Guest->Position;Guest->Goal=Cell(Guest->Position);
}
static bool Land(FSim& G,int Who)
{
    auto& S=G.S;auto& X=*StateOf(S,Who);const auto& R=Regulars[Who];const auto& Visit=R.Visits[FMath::Min(X.Step,3)];
    const int Id=LandGuest(G,S.Lands[0],R.Type,FMath::Max(1,Visit.Size));if(!Id)return false;
    auto* Guest=S.VisitorBook.Guests.FindByPredicate([Id](const FTIGuest& Q){return Q.Id==Id;});
    Guest->Regular=Who+1;Guest->LeaveAt=20*60;Guest->Mood=FMath::Clamp(56+X.Bond/8,0,80);Guest->Expect/=2; // they know what they come for
    X.Guest=Id;++X.Visits;++X.Missed;
    // Friends come along once somebody is a regular.
    if(X.Bond>=BondRegular)for(int Left=2+X.Bond/25;Left>0;)
    {
        const int Friend=LandGuest(G,S.Lands[0],R.Type,FMath::Min(Left,FMath::Max(1,GuestTypes[R.Type].Least)));if(!Friend)break;
        const auto* Q=S.VisitorBook.Guests.FindByPredicate([Friend](const FTIGuest& O){return O.Id==Friend;});Left-=Q?Q->Size:Left;
    }
    if(X.Visits>1)if(const int Teller=MainVillager(G,R.Teller))Say(G,Teller,R.Gossip);
    G.Emit(EHappen::RegularIn,Who,X.Visits,Id,Cell(Guest->Position),0);
    return true;
}
bool InviteRegular(FSim& G,int Who)
{
    auto* X=StateOf(G.S,Who);if(!X||X->Lives)return false;
    return RegularGuest(G,Who)||Land(G,Who);
}
void RegularLeaves(FSim& G,const FTIGuest& Guest,int Stars)
{
    const int Who=Guest.Regular-1;auto* X=StateOf(G.S,Who);if(!X)return;
    X->Guest=0;X->Stars=Stars;X->Kept=0;
    // A good day brings them back sooner, a bad one takes a while to forget.
    const int Every=Regulars[Who].Every;X->Next=FMath::Max(X->Next,G.S.Day+FMath::Max(4,Every+(Stars>=5?-2:Stars>=4?-1:Stars<=2?5:0)-(X->Bond>=BondFriend?1:0)));
}
struct FRegularModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Regulars");}
    void Begin(FSim& G)override
    {
        auto& X=G.S.Regulars;X.All.SetNum(CountRegulars);
        if(!X.Started){X.Started=G.S.Day;for(int I=0;I<CountRegulars;++I){X.All[I]=FTIRegular();X.All[I].Next=FMath::Max(Regulars[I].First,G.S.Day>3?G.S.Day+1+I*2:0);}}
    }
    void Morning(FSim& G)override
    {
        // Somebody who slept through their boat home, or whose guest is gone for another reason.
        for(int I=0;I<G.S.Regulars.All.Num();++I){auto& X=G.S.Regulars.All[I];if(X.Guest&&!RegularGuest(G,I)){X.Guest=0;X.Next=FMath::Max(X.Next,G.S.Day+4);}}
    }
    void React(FSim& G,const FTideEvent& E)override
    {
        if(E.Kind!=EHappen::BoatIn||E.Island!=0||G.S.Minute>LastBoat||G.S.Regulars.All.Num()!=CountRegulars)return;
        int Here=0,Best=-1,Longest=-1;
        for(int I=0;I<CountRegulars;++I)
        {
            const auto& X=G.S.Regulars.All[I];if(X.Guest){++Here;continue;}
            if(X.Lives||X.Next>G.S.Day||Regulars[I].Needs>=0&&!G.S.Lands[0].Built(Regulars[I].Needs))continue;
            const int Waiting=(G.S.Day-X.Next)*8+int(Dice(G,I)%8);if(Waiting>Longest){Longest=Waiting;Best=I;}
        }
        if(Best>=0&&Here<2)Land(G,Best);
    }
    double Bonus(const FSim& G,EBonus Kind,int A,int Island)const override
    {
        (void)A;if(Island>0||G.S.Regulars.All.Num()!=CountRegulars)return 0;
        double Sum=0;for(int I=0;I<CountRegulars;++I)if(Regulars[I].Bonus==Kind&&G.S.Regulars.All[I].Bond>=BondFriend)Sum+=Regulars[I].Value;
        return Sum;
    }
    bool Valid(const FTISession& S)const override
    {
        if(S.Regulars.All.Num()!=0&&S.Regulars.All.Num()!=CountRegulars)return false;
        for(const auto& X:S.Regulars.All)if(X.Bond<0||X.Bond>100||X.Step<0||X.Step>4||X.Wish<-1||X.Wish>3||X.KeptWish<-1||X.KeptWish>3||X.Visits<0||X.Granted<0||X.Granted>15)return false;
        return true;
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override;
    void Nearest(const AIslandCaptain& P,FVector2D Where,FActionTile& Best,double& BestDistance)const override;
    FString Prompt(const AIslandCaptain& P,const FActionTile& Target)const override;
    bool Execute(AIslandCaptain& P,const FActionTile& Target)override;
    void Tick(AIslandCaptain& P,float Dt)override;
    void Signs(AHarborHUD& UI)override;
    bool Screen(AHarborHUD& UI,EPage Page)override;
    bool Launcher(const FSim& G,FLauncher& Out)const override;
};
FModule& RegularModule(){static FRegularModule Module;return Module;}
}
#include "HarborRegulars.h"
#include "IslandCaptain.h"
namespace Tide
{
bool FRegularModule::Command(AIslandCaptain& P,FName Command,int A,int B){return Harbor::RegularCommand(P,Command,A,B);}
void FRegularModule::Tick(AIslandCaptain& P,float Dt){Harbor::RegularTick(P,Dt);}
void FRegularModule::Signs(AHarborHUD& UI){Harbor::RegularSigns(UI);}
bool FRegularModule::Screen(AHarborHUD& UI,EPage Page){return Harbor::RegularPages(UI,Page);}
bool FRegularModule::Launcher(const FSim& G,FLauncher& Out)const{return Harbor::RegularLauncher(G,Out);}
void FRegularModule::Nearest(const AIslandCaptain& P,FVector2D Where,FActionTile& Best,double& BestDistance)const
{
    if(P.Game.S.Local!=0)return;
    for(int I=0;I<P.Game.S.Regulars.All.Num();++I)if(const auto* Guest=RegularGuest(P.Game,I);Guest&&GuestVisible(P.Game,*Guest))OfferThing(*this,I,Guest->Position,Where,Best,BestDistance);
}
FString FRegularModule::Prompt(const AIslandCaptain& P,const FActionTile& Target)const
{
    if(Target.Thing<0||Target.Thing>=CountRegulars)return FString();
    return FString(TEXT("与"))+Regulars[Target.Thing].Name+TEXT("交谈");
}
bool FRegularModule::Execute(AIslandCaptain& P,const FActionTile& Target){return Harbor::MeetRegular(P,Target.Thing);}
}
