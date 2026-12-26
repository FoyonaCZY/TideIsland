#pragma once
#include "IslandFair.h"
#include "IslandFairArt.h"
#include "IslandFlora.h"
#include "IslandRoads.h"
#include "IslandSim.h"

// The sheet of paper a layout is drawn on: a frame, the ground under it, what is still free. Used by IslandFairPlans.cpp only.
namespace Tide::Fest
{
using Clay::V;using Clay::P;using Clay::C;using Clay::Batch;
extern int32 GWhyNot;                                                    // Tide.FairWhy 1: writes into the log what had no room, and because of what
struct FPool {P At;double R=200;C Tint=0xffcf8a;double Power=.6;};
void Pools(Batch& M,const TArray<FPool>& All);                  // lamplight on the ground, for PoolMaterial
struct FPlot
{
    UIslandFair& Fair;const FSim& G;FTransform Frame;FWhen Now;bool Ready[3];FRandomStream Dice;int Count=0;
    TArray<P> Trunks;TArray<TPair<P,double>> Used;TArray<FPool> Lit;
    FPlot(UIslandFair& F,const FSim& Sim,const FWhen& When):Fair(F),G(Sim),Now(When),Dice(When.Festival*977+31){for(int I=0;I<3;++I)Ready[I]=FestivalReady(Sim,When.Festival,I);Flora::Crowns(Sim,Trunks);}
    double Yaw(double A=0)const{return Frame.Rotator().Yaw+A;}
    P Tile(double X,double Y)const{const V Q=Frame.TransformPosition(V(X,Y,0));return P(Q.X,Q.Y)/Unit;}
    V At(double X,double Y,double Up=0)const{const P T=Tile(X,Y);return V(T.X*Unit,T.Y*Unit,Clay::Roads::Relief(0).At(T)+Up);}
    double Soil(P Tile)const;                                      // height for somebody's feet, pavement and asphalt included
    // Is a circle free? Then it is taken. Shade: a crown above does not matter. X and Y in the frame, Free in the world.
    bool Room(double X,double Y,double R,bool Shade=false,bool Take=true){const P T=Tile(X,Y);return Free(V(T.X*Unit,T.Y*Unit,0),R,Shade,Take);}
    bool Free(V World,double R,bool Shade=false,bool Take=true)
    {
        const P T=P(World.X,World.Y)/Unit;const double Wide=R/Unit;auto No=[&](int Reason){if(GWhyNot&&Take)WhyNot(World,R,Reason);return false;};if(Coast(0,T)<.22)return No(0);if(!Clear(G,T,Wide))return No(1);
        for(const P& Q:Trunks)if(P::DistSquared(Q,T)<FMath::Square((Shade?.09:.2)+Wide))return No(2);
        for(const auto& Q:Used)if(P::DistSquared(Q.Key,T)<FMath::Square(Q.Value+Wide))return No(3);
        if(Take)Used.Add({T,Wide});return true;
    }
    void WhyNot(V World,double R,int Reason)const;
    double Edge(double Y)const;                                    // on the beach: how far inland the water reaches at Y, against the middle
    void Add(V Anchor,TFunction<void(Batch&)> Draw,double Soft=.7,bool Shadow=true){Fair.Chunks.Add({Anchor,MoveTemp(Draw),Soft,Shadow});}
    void Shy(){Fair.Chunks.Last().Shy=true;}                       // the piece added last
    // Somebody. Local is relative to a thing that stands at Spot and looks along Turn (world).
    FPart& Someone(EDuty Duty,V Spot,double Turn,V Local=V::ZeroVector,double Face=0){auto& A=Fair.Parts.AddDefaulted_GetRef();A.At=Spot+FRotator(0,Turn,0).RotateVector(Local);A.Yaw=Turn+Face;A.Duty=Duty;return A;}
    FPart& Visitor(EDuty Duty,V Spot,double Turn,int Rank,int From=0,int Until=24*60){auto& A=Someone(Duty,Spot,Turn);A.Rank=Rank;A.From=From;A.Until=Until;return A;}
    int Index(const FPart& A)const{return int(&A-Fair.Parts.GetData());}
    // The same thing many times, as instances. And ways to walk: along a line, or through the town on its pavements. -1 when there is none.
    void Put(FName Name,TFunction<void(Batch&)> Draw,const FTransform& T){auto& X=Fair.Stock.FindOrAdd(Name);if(!X.Draw)X.Draw=MoveTemp(Draw);X.At.Add(T);}
    int Lay(TArray<P> Tiles,int Round,bool Ring);
    int Walkway(FIntPoint From,FIntPoint To,double Side,const V* First=nullptr);
    const FRoute& Route(int I)const;int Toy(const FToy& T);bool Paved(P Tile)const;
    // Light bulbs on a cable. They glow after dark, and light the ground in the middle.
    void String(V A,V B,double Drop,double Gap=46,float Power=.8f)
    {
        const int N=FMath::Clamp(int(V::Dist(A,B)/Gap),4,26);const V Mid=(A+B)*.5;Add(Mid,[=](Batch& M){Clay::Fair::Bulbs(M,A,B,Drop,N);},0,false);
        for(int I=0;I<N;++I){const double T=(I+.5)/N;Fair.Sparks.Add({FMath::Lerp(A,B,T)-V(0,0,Drop*4*T*(1-T)+8),0xffc46a});}if(Power>0)Lamp(Mid-V(0,0,Drop+30),0xffcf8a,Power,640,0);
        const int Steps=FMath::Max(1,int(V::Dist2D(A,B)/260));for(int I=0;I<Steps;++I)Pool(FMath::Lerp(A,B,(I+.5)/Steps),250,0xffc983,.42);
    }
    void Pool(V Spot,double R,C Tint=0xffcf8a,double Power=.6){Lit.Add({P(Spot.X,Spot.Y)/Unit,R,Tint,Power});}
    void Finish(){if(Lit.Num()){const V Mid(Lit[0].At.X*Unit,Lit[0].At.Y*Unit,0);Fair.Chunks.Add({Mid,[All=Lit](Batch& M){Pools(M,All);},0,false,true});}}
    void Lamp(V Spot,C Tint,float Power,float Range,float Pool,int Beat=0){Fair.Glows.Add({Spot,Tint,Power,Range,Pool,Beat});}
    void Mark(V Spot){Fair.Marks.Add(Spot);}                        // a place that belongs to it although nobody stands there
    void Smoke(V Spot,double Size,int Kind,int From,int Until){Fair.Plumes.Add({Spot,Size,Kind,From,Until});}
    // A stall with whoever works there, its lamp, and a queue if there is one.
    void Trade(V Spot,double Turn,int What,int Line,int FirstRank)
    {
        const int Seed=++Count;Add(Spot,[=](Batch& M){Clay::Fair::Stall(M,Spot,Turn,What,Seed);});
        auto& A=Someone(What==Clay::Fair::SellSkewers||What==Clay::Fair::SellSquid||What==Clay::Fair::SellRice?EDuty::Cook:EDuty::Till,Spot,Turn,V(What==Clay::Fair::SellSkewers?-84:-4,What==Clay::Fair::SellSkewers?30:0,0),180);A.Group=What;A.Kind=What==Clay::Fair::SellRice?int(Kitchen):What==Clay::Fair::SellSkewers||What==Clay::Fair::SellSquid?int(Barbecue):What==Clay::Fair::SellMerch?int(GiftShop):int(JuiceBar);A.From=10*60;A.Until=23*60;
        Lamp(Spot+FRotator(0,Turn,0).RotateVector(V(-60,0,170)),0xffe2b0,.8f,520,230);
        if(What==Clay::Fair::SellRice)Smoke(Spot+FRotator(0,Turn,0).RotateVector(V(-66,-26,118)),.7,0,7*60,22*60);
        if(What==Clay::Fair::SellSkewers||What==Clay::Fair::SellSquid)Smoke(Spot+FRotator(0,Turn,0).RotateVector(V(What==Clay::Fair::SellSkewers?-132:-64,What==Clay::Fair::SellSkewers?30:-20,96)),What==Clay::Fair::SellSkewers?.9:.55,What==Clay::Fair::SellSkewers?2:0,11*60,22*60+30);
        for(int I=0;I<Line;++I){auto& Q=Visitor(EDuty::Queue,Spot+FRotator(0,Turn,0).RotateVector(V(-190-I*62,(What==Clay::Fair::SellSkewers?52:10)+Dice.FRandRange(-9.f,9.f),0)),Turn,FirstRank+I*2,11*60,22*60);Q.At.Z=Clay::Roads::Relief(0).At(P(Q.At.X,Q.At.Y)/Unit);Q.Group=Count;}
    }
};
inline double Seen(double Yaw,double Most=34){return Yaw+FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,26.),-Most,Most);}    // a sign turns its face to the usual camera, as far as it may
// What more than one festival puts up: IslandFairPlans.cpp and IslandFairTown.cpp.
void Crew(FPlot& Q,double X,double Y,V Work,double WorkYaw,bool Hammers,std::initializer_list<V> Via={});   // whoever puts it up or takes it down, with their van
void Sweepers(FPlot& Q,double X,double Y,double Wide,int Count);
void Entrance(FPlot& Q,const TCHAR* Text,C K,C K2,C Shine,C Ground);  // a mown path with small lamps from the next street, a gate on it. For the beach
struct FQuay {V Gate=V::ZeroVector,Name=V::ZeroVector;FIntPoint Ashore=FIntPoint::ZeroValue;double Side=1,Yaw=0;int Lanes=0,In=-1;};   // In: the way from the bridge into town
FQuay Landing(FPlot& Q,int Most,C K,bool Voice,const TCHAR* Text);     // barriers and a queue at the landing stage. Leaves the frame there
void QuayCrew(FPlot& Q,const FQuay& Quay);
bool Stretch(FPlot& Q,double X0,double X1,double Y0,double Y1,double Side,double R,double Half,double Front,P& Out);
void Walkers(FPlot& Q,int Route,int Count,int FirstRank,double Luggage,Folk::EHold Toy);
void Tourists(FPlot& Q,int Route,int Count,int FirstRank);
void Troughs(FPlot& Q,C Box,C Flower,C Flower2,int Most);
void Shuttle(FPlot& Q,double Side);
bool Portrait(FPlot& Q,const V& At,double Yaw,const TCHAR* Text,double Size,int FirstRank);
void KiteSpot(FPlot& Q,double X,double Y,double Wind,double High,int FirstRank,int Seed);
// For those who play a part: IslandFairCast.cpp, IslandFairActs.cpp and the file of each festival.
inline double Luck(int A,int B){return Clay::Noise(A,B,83);}          // 0..1, always the same for the same two
inline double Gently(double From,double To,double X){return FMath::SmoothStep(From,To,X);}
Folk::EAct Pick(std::initializer_list<Folk::EAct> Row,int Seed,double Time,double Long);
void CopyArms(Folk::FPose& Q,const Folk::FPose& From);
void HandAt(Folk::FPose& Q,int S,const V& To,double Elbow);           // S -1 left, 1 right. The wrist, on the resting figure
void PalmAt(Folk::FPose& Q,int S,double Pitch,double Roll=0);
void FootAt(Folk::FPose& Q,int S,double X,double Y,double Z=0,double Pitch=0,double Yaw=0);
void Follow(FTurn& X,const FAction& Day,double Much);                 // head and shoulders turn to where it happens
void Glasses(Folk::FPose& Q,const Folk::FLook& L);                    // binoculars at the eyes
void Compete(Folk::FLook& L,C Dye,int No);                            // sportswear with a number, barefoot
void Limber(Folk::FPose& Q,int Which,double Time);
void YearLook(FPart& A);                                              // on the stage at the turn of the year
void CrewLook(FPart& A,const FTINation& Ours);                       // the six of a canoe, in the colours of their country
Folk::FPose SurfStance(int Lead,double Fold,double Time);
void PaddlePose(Folk::FPose& Q,double Time,double Much);
void CarryBoard(Folk::FPose& Q);
void PlanMusic(FPlot& Q,const FSea& Sea);
void PlanSurf(FPlot& Q,const FSea& Sea);
void PlanRun(FPlot& Q,const FLawn& Green);
void PlanNational(FPlot& Q,const FSea& Sea,const FLawn& Green);
void PlanMay(FPlot& Q,const FLawn& Green);
void PlanBeer(FPlot& Q,const FLawn& Green);
void PlanCanoe(FPlot& Q,const FSea& Sea);
void PlanYear(FPlot& Q,const FSea& Sea);
// A closed way round the island on free water, from the point next to Start. Lie: where ships lie, Z is how far (cm) one stays away from the middle of each point. Half: half as wide as what goes along it, in tiles.
bool CanoeCourse(const P& Start,TArrayView<const V> Lie,double Half,FRoute& Out);
}
