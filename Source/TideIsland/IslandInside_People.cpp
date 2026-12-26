#include "IslandInsideStage.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandFx.h"
#include "IslandModules.h"
#include "IslandSim.h"
#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "IslandVisitors.h"

// The people in an open shop. The simulation says who works here, who queues, who has been served and who gave up. This file gives
// them a place in the room and lets the goods and the money cross the counter. Nothing in here changes the simulation.
using namespace Tide;
using Tide::Clay::Noise;using Tide::Clay::Kit::FYard;
using FBody=FIslandStage::FBody;
using FLot=FIslandStage::FLot;

namespace Tide::Inside
{
namespace
{
struct FSold {int Place=0,Product=-1;double At=0;};
struct FCrossing {int Place=0,Product=-1;double Start=-1;};       // seconds of the drawing clock, set when it is first drawn
struct FTrade {TArray<FSold> Sold;TArray<FCrossing> Crossing;int Heard=-1;double Now=0;} Trade;
constexpr double Flight=.52;
double Soft01(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3-2*T);}
int Dice(int A,int B){return int(Noise(A,B,53)*9973);}
double Heading(const P& D){return FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));}
// One thing for a while, then the next, everybody at their own moment.
EAct Choose(TArrayView<const EAct> From,int Seed,double Time,double Every){const int Turn=FMath::FloorToInt(Time/Every+Noise(Seed,3,71)*7);return From[FMath::Min(From.Num()-1,int(Noise(Turn,Seed,77)*From.Num()))];}
Folk::EHold InHand(int Product)
{
    using Folk::EHold;
    switch(Product)
    {
    case 9:case 10:case 11:case 45:return EHold::Tea;case 12:return EHold::IceCream;case 13:case 14:return EHold::Coffee;case 23:return EHold::Beer;case 21:case 22:case 44:return EHold::Skewer;
    case 6:case 7:case 8:case 15:case 16:case 46:case 47:return EHold::PaperBag;case 31:case 32:return EHold::Board;case 33:case 35:case 37:case 17:case 18:case 19:case 20:return EHold::None;
    default:return Product<0?EHold::None:EHold::ShopBag;
    }
}
bool Strolls(int Kind){return Kind==Market||Kind==GiftShop||Kind==Museum||Kind==SurfShop||Kind==ParcelStation;}  // people walk round in there, they do not sit down
}

void Listen(AIslandCaptain& Who)
{
    const auto& G=Who.Game;Trade.Now+=1./60;int Last=Trade.Heard;
    for(const auto& E:G.Recent)if(E.Serial>Trade.Heard){Last=FMath::Max(Last,E.Serial);if(Trade.Heard>=0&&E.Kind==EHappen::ShopSale&&Stamp(E.Id))Trade.Sold.Add({E.Id,E.A,Trade.Now});}
    if(G.Recent.Num()&&G.Recent.Last().Serial<Trade.Heard)Last=G.Recent.Last().Serial;Trade.Heard=FMath::Max(0,Last);
    if(Trade.Sold.Num()>24)Trade.Sold.RemoveAt(0,Trade.Sold.Num()-24);
}
int NextSale(int Place){for(int I=0;I<Trade.Sold.Num();++I)if(Trade.Sold[I].Place==Place){const int Product=Trade.Sold[I].Product;Trade.Sold.RemoveAt(I);return Product;}return -1;}
void HandOver(ACoastalScene& Scene,int Place,int Product)
{
    Trade.Crossing.Add({Place,Product,-1});const auto* R=RoomOf(Place);if(!R)return;
    if(auto* Ear=UIslandSound::Live();Ear&&Scene.Fx){const auto* B=Scene.Fx?&R->Place:nullptr;if(B)Ear->Clink(FTransform(FRotator(0,B->Turn*90.,0),WorldAt(R->Island,Pt(B->Cell),2)).TransformPosition(R->Till),1,.30);}
}
void HandsBusy(Clay::Batch& M,const FRoom& R,double Time)
{
    using namespace Clay;const FTransform Root=M.Frame;
    for(int I=Trade.Crossing.Num()-1;I>=0;--I)
    {
        auto& X=Trade.Crossing[I];if(X.Place!=R.Place.Id)continue;if(X.Start<0||Time<X.Start)X.Start=Time;const double T=Time-X.Start;if(T>1.15){Trade.Crossing.RemoveAt(I);continue;}
        const double A=FMath::DegreesToRadians(R.TakeYaw);const V Hand=R.At(R.Take.X+FMath::Cos(A)*25,R.Take.Y+FMath::Sin(A)*25,94),From=R.Over.IsZero()?Hand+V(40,0,0):R.Over;
        if(T<Flight&&X.Product>=0)
        {
            const double Q=Soft01(T/Flight),Pop=1+.35*FMath::Sin(PI*FMath::Min(1.,T/Flight*1.15));V At=FMath::Lerp(From,Hand-V(0,0,6),Q);At.Z+=66*FMath::Sin(PI*Q);M.Frame=Root;Ware(M,X.Product,At,FMath::Min(1.5,17./FMath::Max(9.,WareWide(X.Product)))*Pop,R.Yaw(R.TakeYaw)+180);
        }
        if(T>.18&&T<1.05&&!R.Till.IsZero())
        {
            // One coin, large enough to be seen: up, over, and into the till.
            const double Q=FMath::Clamp((T-.18)/.62,0.,1.),Gone=FMath::Clamp((T-.86)/.19,0.,1.);V At=FMath::Lerp(Hand+V(0,0,16),R.Till+V(0,0,34),Q);At.Z+=84*FMath::Sin(PI*Q);M.Frame=Root;
            const FSpot Coin0(M,At,FRotator(90,Time*640,0),1-Gone*.9);const FSkin Gold(M,ESurf::Glow);Lathe(M,V(0,0,-1.6),{{0,0,0xffd24a},{8.4,0,0xffd24a},{9.4,.8,0xffb52e},{9.4,2.4,0xffb52e},{8.4,3.2,0xffd24a},{6,3.2,0xffe89a},{0,3.2,0xffe89a}},16);
        }
    }
    M.Frame=Root;
}
// What is hot sends up a little cloud now and then. Thrown one by one, so nothing goes on when the roof is back.
void Breathe(ACoastalScene& Scene,const FRoom& R,const FTransform& Root,double Time,double Step)
{
    if(!Scene.Fx)return;
    for(int I=0;I<R.Vents.Num();++I)
    {
        const auto& Q=R.Vents[I];const double Every=.42,Beat=Time/Every+I*.37;if(FMath::FloorToInt(Beat)==FMath::FloorToInt(Beat-Step/Every))continue;const int K=FMath::FloorToInt(Beat);
        Fx::FMote M;M.Look=float(Fx::Steam+Fx::Loose);M.Tint=float(0xffffff);M.Life=1.9f;M.Speed=FVector3f(float(Noise(K,I,5)-.5)*9,float(Noise(K,I,7)-.5)*9,float(38+20*Noise(K,I,9)));M.Drag=.5f;M.From=float(9*Q.Size/.4);M.To=float(34*Q.Size/.4);M.Power=.62f;M.Wind=.12f;M.Spin=.4f;M.Sway=float(5*Q.Size/.4);M.Spread=float(5*Q.Size/.4);
        Scene.Fx->Throw(M,Root.TransformPosition(Q.At));
    }
}
namespace
{
bool Long(Folk::EHair K){using Folk::EHair;return K==EHair::Long||K==EHair::Wavy||K==EHair::Ponytail||K==EHair::Twins||K==EHair::Curtain;}
// Flat on the back, tucked in, breathing. Local X runs from the head to the feet.
void Sleeper(Batch& M,const FRoom& R,const FBedAt& Bed,const Folk::FLook& Who,double Size,int Seed,double Time)
{
    const double Breath=.5+.5*FMath::Sin(Time*1.45+Seed*2.1),Tilt=(Noise(Seed,1,3)-.5)*26;const C Skin0=Who[Folk::ESlot::Skin],Hair0=Who[Folk::ESlot::Hair];const FTransform Old=M.Frame;
    {
        const FSpot Lie(M,R.At(Bed.Head.X+1,Bed.Head.Y,50),FRotator(0,R.Yaw(180),Tilt),Size);const FSkin Flesh(M,ESurf::Skin);M.Oval(V::ZeroVector,V(13,13.6,12.6),Skin0,14,8);for(double E:{-1.,1.})Ball(M,V(-.4,E*13.4,-1),V(3,1.8,3.6),Skin0,6,4);
        if(Who.Hair!=Folk::EHair::Bald){const FSkin Hair1(M,ESurf::Hair);M.Oval(V(-4.4,0,-1.8),V(13,15,13.2),Hair0,14,8);if(Long(Who.Hair))M.Oval(V(-7,0,-6.4),V(16,20,4.6),Shade(Hair0,.94),14,4);if(Who.Hair==Folk::EHair::Bun)Ball(M,V(-17,0,0),V(6),Hair0,8,5);}
        const FSkin Face0(M,ESurf::Paint);for(double E:{-1.,1.}){Worm(M,{{V(3.4,E*3,11.9),.5,Ink},{V(4.6,E*5,11.5),.62,Ink},{V(3.4,E*7,10.4),.5,Ink}},4);M.Oval(V(7,E*7.2,8.2),V(2,2.4,1.1),Mix(Skin0,0xff7f6a,.45),7,3);}M.Oval(V(9.2,0,8.9),V(.8,1.7,.8),0x9c4038,6,3);
    }
    M.Frame=Old;const FSkin Cloth0(M,ESurf::Cloth);const double L=Bed.Long*.62;M.Oval(R.At(Bed.Head.X-16-L*.5,Bed.Head.Y,34),V(L*.56,17*Size,10.5+Breath*1.7),Shade(Bed.Cover,1.06),14,6);M.Frame=Old;
}
}
void Tuck(AIslandCaptain& Who,Batch& M,const FRoom& R,double Time)
{
    if(R.Beds.IsEmpty())return;int Bed=0;for(const auto& Q:Who.Game.S.VisitorBook.Guests)
    {
        if(Q.State!=GuestAsleep||Q.Place!=R.Place.Id||Q.Island!=R.Island)continue;
        for(int I=0;I<Q.Size&&Bed<R.Beds.Num();++I){auto Look=Folk::LookOf(Q,I);Sleeper(M,R,R.Beds[Bed++],Look,Q.Type==Family&&I>=2?.8:1,Q.Id+I*7,Time);}
    }
}
void Whoosh(ACoastalScene& Scene,const V& At,bool Up)
{
    using namespace Tide::Sound;auto* Ear=UIslandSound::Live();
    if(Up){if(Ear){Ear->ShootAt(Clips::rustle_0,At,.30f,.62f,.05f);Ear->ShootAt(Clips::pop_table,At,.20f,.8f,.12f);}}
    else {if(Ear){Ear->ShootAt(Clips::rustle_1,At,.24f,.58f,.02f);Ear->ShootAt(Clips::box_heavy,At,.26f,.92f,.38f);}if(Scene.Fx)for(int I=0;I<4;++I){const double A=I*PI*.5+PI*.25;Scene.Fx->Dust(At+V(FMath::Cos(A)*190,FMath::Sin(A)*190,10),40,3,34,0xe9dcc0,.40,70);}}
}
void Huff(ACoastalScene& Scene,const FVector2D& At){if(Scene.Fx)Scene.Fx->Icons(Fx::Grump,WorldAt(Scene.Island,At,236),1,0xffd9c4,0xe2553f,74,2.2,30);}
}

// ---------------------------------------------------------------- the room as the stage sees it

void FIslandStage::Fit(const FTIPlace& B,FLot& L)const
{
    const auto* R=Tide::Inside::RoomOf(B.Id);if(!R)return;const double Turn=B.Turn*90.,Z=L.Root.GetTranslation().Z;
    auto Tile=[&](const P& Q){const V A=L.Root.TransformPosition(V(Q.X,Q.Y*R->Y,0));return P(A.X,A.Y)/Unit;};
    auto Spot=[&](const Tide::Inside::FStand& Q,EUse What){FSeat S;S.At=Tile(Q.At);S.Yaw=R->Yaw(Q.Yaw)+Turn;S.High=0;S.Floor=Z+R->F+1;S.What=What;return S;};
    L.Bare=true;L.Place=B.Id;L.Gives=FMath::Clamp(R->Gives,0,FMath::Max(0,R->Work.Num()-1));L.Hall=FBox2D(ForceInit);for(const FBox& H:R->Halls){L.Hall+=P(H.Min.X,H.Min.Y);L.Hall+=P(H.Max.X,H.Max.Y);}
    auto Indoors=[&](const FSeat& S){return L.Within(S.At);};L.Seats.RemoveAll(Indoors);L.Tables.RemoveAll(Indoors);L.Seats.RemoveAll([&](const FSeat& S){for(const P& Q:R->Lost){const V A=L.Root.TransformPosition(V(Q.X,Q.Y,0));if((S.At-P(A.X,A.Y)/Unit).SizeSquared()<.0004)return true;}return false;});L.Open.RemoveAll([&](const P& Q){return L.Within(Q);});
    for(const auto& Q:R->Seats){FSeat S;S.At=Tile(Q.At);S.Yaw=R->Yaw(Q.Yaw)+Turn;S.High=Q.High;S.Floor=Z+(Q.Ground>=0?Q.Ground:R->F+1);S.What=Q.What;L.Seats.Add(S);}
    L.Posts.Reset();L.Duties.Reset();for(const auto& Q:R->Work){L.Posts.Add(Spot(Q,EUse::Till));L.Duties.Add(Q.Do);}
    for(const auto& Q:R->Serve)L.Tables.Add(Spot(Q,EUse::Table));
    L.Browse.Reset();L.Pastimes.Reset();for(const auto& Q:R->Browse){L.Browse.Add(Spot(Q,EUse::Table));L.Pastimes.Add(Q.Do);}
    L.Head=R->Yaw(R->Queue)+Turn;L.TakeYaw=R->Yaw(R->TakeYaw)+Turn;L.Take=Tile(R->Take);L.Way.Reset();for(const P& Q:R->Out)L.Way.Add(Tile(Q));
}

// ---------------------------------------------------------------- behind the counter

void FIslandStage::Attend(const FTIPerson& R,FBody& B,int Rank,FLot& L)
{
    const int N=L.Posts.Num();B.Away=false;B.Mate=0;B.Hand=B.Other=EHold::None;if(!N){B.Away=true;return;}
    int Crew=0,Line=0;for(const auto& Q:Captain->Game.Here().People)Crew+=Q.Destination==R.Destination&&(Q.Mode==Working||Q.Mode==Merchant);for(const auto& Q:Captain->Game.S.VisitorBook.Guests)Line+=Q.State==GuestQueue&&Q.Place==L.Place;
    const bool Handing=Time>=L.Sale&&Time<L.Sale+.85;
    if(Rank>=2&&L.Tables.Num()&&(L.Kind==Cafe||L.Kind==Kitchen||L.Kind==Barbecue||L.Kind==Bakery||L.Kind==JuiceBar))
    {
        // From the third pair of hands on, somebody carries things to the tables, those with people first.
        const double Round=Time/9.+Noise(R.Id,8,3)*4;const int Turn0=FMath::FloorToInt(Round);const bool Loaded=FMath::Frac(Round)<.62;
        if(Loaded||L.Posts.Num()<4)
        {
            int Best=0;double Most=-1e9;for(int I=0;I<L.Tables.Num();++I)
            {
                double Score=Noise(Turn0,I*7+R.Id,13)*.9;for(const auto& Q:L.Seats)if(Q.By&&(Q.At-L.Tables[I].At).Size()*Unit<150)Score+=1;
                for(const auto& O:Residents)if(O.Key!=R.Id&&(O.Value.Goal-L.Tables[I].At).Size()<.1)Score-=9;if(Score>Most){Most=Score;Best=I;}
            }
            const auto& S=L.Tables[Best];B.Hand=EHold::Tray;Go(B,S.At,S.Yaw,EAct::Serve,&L);B.Cruise=330;return;
        }
    }
    int J=Rank;
    if(Crew<2&&N>1){if(Handing||Time<L.Busy+.3)J=L.Gives;else if(FMath::Frac(Time/(Line?5.4:11.)+Noise(R.Id,4,9))>.55)J=1+FMath::FloorToInt(Time/11.)%(N-1);}       // on their own: take the order, make it, back again
    else if(Rank>1&&N>3)J=2+(Rank-2+FMath::FloorToInt(Time/14.))%(N-2);                                                                            // the others change places now and then
    if(J>=N)
    {
        // More hands than places: somebody always has a box to carry.
        const bool There=FMath::FloorToInt(Time/6.+Noise(R.Id,8,3)*4)&1;const auto& Shelf=L.Browse;if(Shelf.IsEmpty()){J=N-1;}
        else {const int K=(J*3+FMath::FloorToInt(Time/12.))%Shelf.Num();B.Hand=There?EHold::Box:EHold::None;Go(B,Shelf[K].At,Shelf[K].Yaw,There?EAct::Stack:EAct::Check,&L);return;}
    }
    const auto& S=L.Posts[J];const auto& Do=L.Duties[J];
    if(Tide::Inside::Openness(L.Place)<.3&&(B.At-S.At).Size()>.05&&(L.Within(B.At)||B.Size<.5)){B.At=B.Flow=S.At;B.Trail.Reset();B.Goal=S.At;B.Yaw=B.Way=S.Yaw;B.Speed=0;B.Feet=0;}   // nobody could see where they stood under the roof
    EAct Act0=Do.Num()?Tide::Inside::Choose(Do,B.Seed,Time,7):EAct::Idle;
    if(J==0&&!Line&&Time>L.Busy+4)Act0=Tide::Inside::Choose(MakeArrayView<const EAct>({EAct::Wipe,EAct::Wipe,EAct::Idle,EAct::Phone,EAct::Wipe,EAct::LookAround}),B.Seed,Time,8);
    if(Handing&&J==L.Gives){Act0=EAct::Give;if(B.Now==EAct::Give&&B.Began<L.Sale-.05)B.Began=L.Sale;}
    Go(B,S.At,S.Yaw,Act0,&L);B.Cruise=300;
}

// ---------------------------------------------------------------- in front of it

bool FIslandStage::Visit(FParty& T,FBody& B,int I,int N,const FTIGuest& Q,FLot& L)
{
    if(Q.State!=GuestInside)return false;if(B.Hand==EHold::Board||B.Hand==EHold::Rod){B.Hand=EHold::None;B.Other=EHold::None;}   // long things wait outside
    if(I==0&&T.Served<T.Since)
    {
        // Sales come in handfuls, every five minutes of the island. The counter takes them one after the other.
        const bool Now=Time-T.Since<.5&&Tide::Inside::Openness(L.Place)>.5;T.Product=Now?Tide::Inside::NextSale(L.Place):-1;T.Given=!Now;T.Served=Now?FMath::Max(Time,L.Busy):Time-9;if(Now)L.Busy=T.Served+.72;
        for(auto& X:T.Who)X.Nook=X.Stop=-1;
    }
    const double Since=Time-T.Served;auto& First=T.Who[0];B.Blue=false;
    if(Since<0){B.Then=EAct::Wait;return true;}                                   // their turn comes in a moment
    if(!T.Given||Since<1.05)
    {
        if(I==0)
        {
            Go(B,L.Take,L.TakeYaw,Since>.1?EAct::Pay:EAct::Idle,&L);B.Cruise=360;
            if(!T.Given&&((B.At-L.Take).Size()<.03||Since>.8))
            {
                T.Given=true;L.Sale=Time;T.Served=Time-.02;L.Busy=FMath::Max(L.Busy,Time+.55);if(auto* S=Cast<ACoastalScene>(Captain->Scene.Get()))Tide::Inside::HandOver(*S,L.Place,T.Product);
            }
        }
        else {B.Then=EAct::Wait;}
        if(T.Given&&Since>Tide::Inside::Flight-.02&&T.Bought==EHold::None){T.Bought=Tide::Inside::InHand(T.Product);T.Until=Time+80;}
        if(!T.Given||Since<.85||I)return true;
    }
    if(T.Product>=0&&T.Bought==EHold::None&&Since<30){T.Bought=Tide::Inside::InHand(T.Product);T.Until=Time+80;}
    // To a table, if this is a place with tables, or once round the shelves.
    const int Kind=L.Kind;const bool Hidden=B.Size<.05||B.Away;B.Away=false;
    const bool Meal=T.Product==2||T.Product==47||T.Product==3,Wants=!Tide::Inside::Strolls(Kind)||Meal||(T.Product<0&&Tide::Inside::Dice(Q.Id,5)%3==0);
    if(Wants)
    {
        static const EAct Drinks[]={EAct::SitSip,EAct::SitChat,EAct::SitPhone,EAct::SitSip},Meals[]={EAct::SitEat,EAct::SitEat,EAct::SitChat,EAct::SitSip};
        const EAct Does=Q.Type==Remote&&(Kind==Cafe||Kind==JuiceBar)?EAct::SitLaptop:Tide::Inside::Choose(Kind==Kitchen||Kind==Barbecue||Kind==Bakery||Kind==Market?MakeArrayView(Meals):MakeArrayView(Drinks),B.Seed,Time,8);
        const P Near=I?First.Goal:L.Way.Num()?L.Way[0]:B.At;const bool Was=B.Sits;
        if(Sit(B,L,Does,&Near)){if(Hidden&&!Was){B.At=B.Goal;B.Trail.Reset();B.Yaw=B.Way=B.Seat.Yaw;B.Down=1;B.Feet=0;}else if(!Was)B.Cruise=300;return true;}
    }
    if(L.Browse.Num())
    {
        const int Round=Tide::Inside::Strolls(Kind)?FMath::FloorToInt(Since/6.2+Noise(Q.Id,3,7)*.7):0;
        if(B.Nook<0||B.Stop!=Round||B.Nook>=L.Browse.Num())
        {
            auto Taken=[&](int J){for(const auto& X:Parties)if(X.Value.Place==L.Place)for(const auto& O:X.Value.Who)if(O.Key!=B.Key&&!O.Sits&&(O.Goal-L.Browse[J].At).SizeSquared()<.002)return true;return false;};
            int Best=-1;double Least=1e9;for(int J=0;J<L.Browse.Num();++J)if(!Taken(J)){const double D=I?(L.Browse[J].At-First.Goal).Size():Noise(Q.Id*7+Round,J,5);if(D<Least){Least=D;Best=J;}}
            B.Nook=Best;B.Stop=Round;
        }
        if(B.Nook>=0)
        {
            const auto& S=L.Browse[B.Nook];const auto& Do=L.Pastimes[B.Nook];Go(B,S.At,S.Yaw,Do.Num()?Tide::Inside::Choose(Do,B.Seed,Time,6):EAct::Browse,&L);if(Hidden){B.At=B.Flow=S.At;B.Trail.Reset();B.Yaw=B.Way=S.Yaw;B.Feet=0;}else B.Cruise=280;return true;
        }
    }
    // Full house: in front of the door with what they bought.
    const P At=L.Open.Num()?L.Open[(Tide::Inside::Dice(Q.Id,3)+I)%L.Open.Num()]:L.Way.Num()?L.Way.Last():B.At;
    static const EAct Out[]={EAct::Sip,EAct::Phone,EAct::Idle,EAct::LookAround};
    Go(B,At,N>1?Tide::Inside::Heading(T.Who[(I+1)%N].At-At):L.DoorYaw+180,T.Bought==EHold::Tea||T.Bought==EHold::Coffee?Tide::Inside::Choose(MakeArrayView(Out),B.Seed,Time,7):Tide::Inside::Choose(MakeArrayView(Out+1,3),B.Seed,Time,7),&L);if(Hidden){B.At=B.Flow=At;B.Trail.Reset();}return true;
}
bool FIslandStage::Depart(FBody& B,double Dt)
{
    const auto* L=Under(B.At);if(!L||!L->Bare||L->Way.IsEmpty())return false;const P Door=L->Way.Last();
    if(!L->Within(B.At)&&(B.Goal-Door).SizeSquared()>1e-6)return false;
    if((B.At-Door).Size()<.06)return false;
    B.Away=false;Go(B,Door,1e9,EAct::Idle,L);B.Cruise=340;Move(B,Dt);return true;
}

// ---------------------------------------------------------------- reviews: a full shop on demand

#if TIDE_TOOLS
namespace Tide::Inside
{
bool Stagehand(AIslandCaptain& Who,FName Id,int A,int B)
{
    auto& G=Who.Game;auto& L=G.Here();auto* Place=L.ById(Watched());if(!Place)return false;auto& Guests=G.S.VisitorBook.Guests;
    auto Line=[&]{TArray<FTIGuest*> Q;for(auto& X:Guests)if(X.Island==L.Id&&X.State==GuestQueue&&X.Place==Place->Id)Q.Add(&X);Q.Sort([](const FTIGuest& X,const FTIGuest& Y){return X.Waited!=Y.Waited?X.Waited>Y.Waited:X.Id<Y.Id;});return Q;};
    auto Come=[&](int Type,int Size,int State)
    {
        const int New=LandGuest(G,L,Type,Size);auto& X=Guests.Last();check(X.Id==New);X.State=State;X.Place=Place->Id;X.Until=G.S.Minute+40;const auto* Till=ShopOf(G.S,*Place);X.Need=State==GuestAsleep?int(NeedSleep):Till&&Till->Menu.Num()?Products[Till->Menu[0]].Need:int(NeedSee);X.Look=int(Noise(New,1,3)*99999);X.Waited=State==GuestQueue?FMath::Max(0,30-Guests.Num()%30):0;
        const V Out=FRotator(0,Place->Turn*90.,0).RotateVector(V(-330,0,0));X.Position=X.Spot=Pt(Place->Cell)+P(Out.X,Out.Y)/Unit;X.Goal=Cell(X.Position);
    };
    static constexpr int Types[]={Couple,Student,Worker,Couple,Surfer,Student,Worker,Couple};
    if(Id==TEXT("InsideQueue")){for(auto& X:Guests)if(X.Place==Place->Id&&X.State==GuestQueue){X.State=GuestIdle;X.Place=0;}for(int I=0,Left=A;Left>0;++I){const int Size=FMath::Min(Left,Types[I%8]==Couple?2:1);Come(Types[I%8],Size,GuestQueue);Left-=Size;}return true;}
    if(Id==TEXT("InsideGuests")){for(int I=0,Left=A;Left>0;++I){const int T=Types[(I*3+1)%8],Size=FMath::Min(Left,T==Couple?2:1);Come(T,Size,GuestInside);Left-=Size;}return true;}
    if(Id==TEXT("InsideSale")){auto Q=Line();const auto* Shop=ShopOf(G.S,*Place);if(Q.Num()&&Shop&&Shop->Menu.Num()){auto& X=*Q[0];X.State=GuestInside;X.Until=G.S.Minute+30;G.Emit(EHappen::ShopSale,Shop->Menu[FMath::Clamp(A,0,Shop->Menu.Num()-1)],B>0?B:22,Place->Id,Place->Cell,L.Id);}return true;}
    if(Id==TEXT("InsideAngry")){auto Q=Line();if(Q.Num()){auto& X=*Q[FMath::Min(A,Q.Num()-1)];X.State=GuestIdle;X.Place=0;X.Until=G.S.Minute+20;}return true;}
    if(Id==TEXT("InsideAsleep")){for(int I=0,Left=A;Left>0;++I){const int T=Types[(I*3)%8],Size=FMath::Min(Left,T==Couple?2:1);Come(T,Size,GuestAsleep);Guests.Last().Room=Place->Id;Left-=Size;}return true;}
    if(Id==TEXT("InsideStaff"))
    {
        // Lends grown-ups from the island to this shop for the picture. Below zero: nobody works here any more.
        if(A<0){for(auto& R:L.People)if(R.Work==Place->Id){R.Work=0;R.Destination=R.Home;R.Mode=Off;R.Path.Reset();}return true;}
        int N=0;for(auto& R:L.People)if(R.Work==Place->Id&&R.Mode==Working)++N;for(auto& R:L.People)if(N<A&&R.Age>=18&&R.Work!=Place->Id&&R.Mode!=Working){R.Work=R.Destination=Place->Id;R.Mode=Working;R.Path.Reset();R.Resting=false;R.Position=Pt(Place->Cell)-P(FRotator(0,Place->Turn*90.,0).Vector())*.55;++N;}
        return true;
    }
    return false;
}
}
#endif
