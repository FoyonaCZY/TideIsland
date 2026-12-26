#pragma once
#include "IslandClay.h"
#include "IslandFestivalSite.h"
#include "IslandPose.h"
#include "IslandFair.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMeshComponent;

// The festivals as they stand in the town: scenery, lamps and people for the evening before, the days themselves and the morning after.
//   IslandFestivalSite   where: a stretch of beach, a free lawn
//   IslandFairArt        the things that are put up
//   IslandFairPlans.cpp  one layout per festival. A new festival is a new function there
//   IslandFair.cpp       builds, moves and lights what the layout asks for, one piece at a time so that nobody notices
//   IslandFairCast.cpp   who is there and what they do
// Nothing here changes the simulation.
namespace Tide::Fest
{
enum class EDuty : uint8 {Fan,Bench,Ground,Queue,Stand,Toast,Watch,Pose,Tour,Cook,Till,Mixer,Waiter,Carry,Hammer,Drill,Foreman,Sweep,Line,Guide,Follow,Arrive,Cheer,Parent,Kid,Flyer,Helper,Guard,
    Tier,Judge,Rider,Warm,Lens,Wax,Starter,Winner,Fire,Runner,Pacer,Water,Class,Paddler,Drummer,Wisher};              // from here on: IslandFairSurf.cpp and the other files of one festival each, see Perform
struct FPart                               // somebody who is not in the simulation
{
    FVector At=FVector::ZeroVector;double Yaw=0,High=0;EDuty Duty=EDuty::Stand;
    int Rank=-1;                           // visitors: the lower, the earlier they come. -1 works here
    int From=0,Until=24*60;                // minutes of the day
    TArray<FVector,TInlineAllocator<4>> Way;// for whoever walks: from here to there and back. Points above the ground are kept, that is how one gets onto the stage
    int Group=0;                           // table or queue
    int Kind=-1;                           // building kind whose working clothes they wear
    int Type=-1,Seed=0,Member=0;           // kind of guest (EGuestType), whose family, who of them. -1: somebody
    int Route=-1;double Off=0,Pace=0,Side=0,Back=0; // whoever goes along a route: start 0..1 or place in the line, cm/s, cm to the right, cm behind the others
    Folk::EHold Thing=Folk::EHold::None;
    double Size=0;Folk::FLook Look;
    int Guest=0;bool Here=false;Folk::FLook Own;   // a real guest has this place. Here: arrived, and looks like Own
};
struct FGlow {FVector At=FVector::ZeroVector;uint32 Tint=0xffd9a0;float Power=1,Range=700,Pool=300;int Beat=0;};   // Beat above 0: follows the music
struct FPlume {FVector At=FVector::ZeroVector;double Size=1;int Kind=0;int From=0,Until=24*60;};                  // Kind as in Kit::EVent
struct FChunk {FVector Anchor=FVector::ZeroVector;TFunction<void(Clay::Batch&)> Draw;double Soft=.7;bool Shadow=true,Pool=false,Shy=false;}; // draws in world space. Pool: lamplight on the ground, only there after dark. Shy: steps aside while the boss works the lamp
struct FRoute                              // a way through the town, on the pavement where there is one
{
    TArray<FVector> Way;TArray<double> Far;    // Far: cm from the start
    double Long()const{return Far.Num()?Far.Last():0.;}
    FVector At(double S,FVector& Along)const;
};
enum EToy : int {ToyBall,ToyKite,ToyCrowd};
struct FToy {int Kind=ToyBall;FVector At=FVector::ZeroVector;double Yaw=0,Size=1;int Seed=0;};    // a ball between two people, a kite with somebody below it, a big ball over the heads of an audience
struct FPlay {FVector Ball=FVector::ZeroVector,Kid=FVector::ZeroVector;double Roll=0,KidYaw=0,KidPace=0,Gone=0,Kick=0,Low=0,Hold=0,Catch=0;}; // Hold and Catch: how much the kid and the parent have the ball in their hands
FPlay Play(const FToy& Toy,double Time);
struct FSail {FVector At=FVector::ZeroVector;FRotator Turn=FRotator::ZeroRotator;double Up=0;};
FSail Sail(const FToy& Toy,double Time);
enum ENews : int {NewsToast,NewsFlash,NewsCatch,NewsPaper,NewsSplash,NewsPuff};  // something just happened that one should notice from afar, for the effects
struct FNews {FVector At=FVector::ZeroVector;int What=0;};
struct FStock {TFunction<void(Clay::Batch&)> Draw;TArray<FTransform> At;};     // the same thing many times
struct FShow                               // what happens on the stage right now
{
    bool Lit=false,Band=false,Playing=false,ByHand=false;double Drive=0,Chorus=0;uint32 Paint=0xff5b6e;FVector2D Singer=FVector2D::ZeroVector;double Pace=0,Turned=0;
};
struct FAction                             // what happens on this day again and again, and what everybody looks at
{
    int Round=-1;bool On=false;double T=0,Long=1;            // the how manieth time, is it on, seconds since it began
    double Cheer=0,Gasp=0,Hush=0,Ola=-9;                     // what the people who watch make of it, 0..1. Ola: seconds since a wave started to go through the rows
    double Side=1;                                           // 1: the usual camera looks along the ground from its -Y, -1 from the other side
    FVector Eye=FVector::ZeroVector;                         // where they look
    TArray<FVector> Spots;                                   // points of the layout the programme needs
    int Told=0;                                              // what has been reported of this round, one bit each
    int Way=-1,Packs=0;double Gap=0,Wet[2]={-1,-1};          // the run: its route, how many groups, seconds between two of them, where there is water (below 0: on the left)
};
enum EProp : int {PropHorn,PropLens,PropTrophy};
struct FProp {int Kind=0;FVector At=FVector::ZeroVector;FRotator Turn=FRotator::ZeroRotator;double Size=1;uint32 Tint=0;};   // what somebody holds or uses that moves with them
struct FTurn                               // one person in one frame
{
    Folk::FPose Q;FVector Feet=FVector::ZeroVector;double Yaw=0,Whole=1;const Folk::FLook* L=nullptr;Folk::FLook Own;
    FTransform Root;bool Lies=false;                         // Lies: Root says how the whole body lies, instead of feet and yaw
};
struct FStick {FVector At=FVector::ZeroVector,Up=FVector::UpVector;uint32 Tint=0;double Floor=-1.e9;};   // the light of a glow stick, larger than the thing itself. Floor: how high the ground is that it lights up
struct FBoat                                // one of the six in the canoe race, bow at local -X
{
    int Who=0,Rank=0,No=1;double Off=0,Pace=1,Sway[2]={0,0};   // whose (0 ours, then ECountry+1), how it ends, cm to the seaward side of the course
    FVector Slot=FVector::ZeroVector;FRoute Home;               // where it lies on the sand, and the way there from the finish
    FTransform At;double Speed=0,Aboard=0,Beat=0,Lands=0;bool Rows=false,Moves=false;   // Aboard: 0 they stand beside it, 1 all six sit. Lands: minutes after the start when it is ashore again
};
constexpr double Phrase=7.62;               // seconds, sixteen beats. The acts of the band count the same way, see EAct::Sing
struct FPlot;
}

UCLASS()
class TIDEISLAND_API UIslandFair : public UObject
{
    GENERATED_BODY()
public:
    static UIslandFair* Of(ACoastalScene& Scene);                          // made when somebody first asks
    void Move(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time); // 30 times a second
    void Cast(AIslandCaptain& Captain,double Time);                        // every frame
    Tide::Fest::FWhen Now;                                                 // what stands there at the moment
    Tide::Fest::FSea Sea;Tide::Fest::FLawn Green;
    Tide::Fest::FShow Show;
    Tide::Fest::FAction Action;
    TArray<Tide::Fest::FPlume> Plumes;                                     // smoke and steam, thrown by the effects
    TArray<TPair<FVector,uint32>> Sparks;                                  // light bulbs that glow after dark, drawn by the effects
    TArray<FVector> Pops;                                                  // where paper and balloons go up now and then, thrown by the effects
    TArray<Tide::Fest::FNews> News;                                        // emptied by the effects
    // Real guests at the festival get places in the layout: seats at one table, spots next to each other in the audience. Whoever stood in for
    // them makes room, and from then on they do what everybody there does. Null: nothing free for this one.
    const Tide::Fest::FPart* Host(const struct FTIGuest& Guest,int Member,int Minute);
    void Arrived(const Tide::Fest::FPart& Place,const Tide::Folk::FLook& Look); // every frame while they are there
    // The canoe race. Whoever has the right of way elsewhere asks whether the six come past there within so many minutes. Radius in cm.
    bool Passing(const FVector& At,double Radius,double Ahead)const;
    TArray<Tide::Fest::FBoat> Boats;double RaceT=-1.e4;TArray<double> RaceClock;int CourseAt=-1; // RaceT: minutes since the horn of the race that is on or next. RaceClock: when the pack is where on the course
    int AddRoute(const Tide::Fest::FRoute& R);
    double RaceRun(double T)const;                                         // cm since the line, for a boat of pace 1
    uint32 Paper()const{return Key;}                                       // changes with every new layout
    double Took=0,Acting=0;                                                // smoothed ms per frame: scenery, people
    void Report()const;
    void Meet()const;                                                      // review: real guests in the crowd, into the log

    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Coming;           // the next set, still out of sight
    UPROPERTY() TMap<FName,TObjectPtr<UInstancedStaticMeshComponent>> Rows;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rays;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Beam;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Swell;                // the wave of the surfing contest, drawn like the one in the game
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SwellPaint;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Halo;                 // light in the air, see Glimmer
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HaloPaint;
private:
    friend struct Tide::Fest::FPlot;
    ACoastalScene* Scene()const;
    void Clear();
    void Refresh(AIslandCaptain& Captain);
    void Build(int Piece);
    void Dress(AIslandCaptain& Captain);                                   // flags on every lamp post of the town
    void Direct(AIslandCaptain& Captain,double Dt);                        // the programme on the stage
    void Stage(Tide::Clay::Batch& Live,double Time);
    void Lights(AIslandCaptain& Captain,double Time);
    void Band(AIslandCaptain& Captain,double Time);
    // The programme of a festival that has one: what happens now, what of it moves, and what one person has to do with it. False: not there.
    void Direct2(AIslandCaptain& Captain,double Time,double Dt);
    void Live2(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    bool Perform(AIslandCaptain& Captain,Tide::Fest::FPart& A,int I,Tide::Fest::FTurn& X,double Time,double Dt);
    void SurfDirect(AIslandCaptain& Captain,double Time);
    void SurfLive(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    bool SurfTurn(AIslandCaptain& Captain,Tide::Fest::FPart& A,int I,Tide::Fest::FTurn& X,double Time);
    void SurfWave();                                                       // moves the wave with whoever is on it, every frame
    void RunDirect(AIslandCaptain& Captain,double Time);
    void RunLive(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    bool RunTurn(AIslandCaptain& Captain,Tide::Fest::FPart& A,int I,Tide::Fest::FTurn& X,double Time);
    Tide::Fest::FAction RunWatch(const FVector& From)const;
    TArray<FVector> Pack;                                                  // everybody who runs right now
    void CanoeDirect(AIslandCaptain& Captain,double Time);
    void CanoeSail(AIslandCaptain& Captain,double Time,double Dt);         // where every boat is, every frame
    void CanoeLive(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    bool CanoeTurn(AIslandCaptain& Captain,Tide::Fest::FPart& A,int I,Tide::Fest::FTurn& X,double Time);
    void NationDirect(AIslandCaptain& Captain,double Time);
    void NationLive(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    void YearDirect(AIslandCaptain& Captain,double Time);
    void YearLive(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    bool YearTurn(AIslandCaptain& Captain,Tide::Fest::FPart& A,int I,Tide::Fest::FTurn& X,double Time);
    void Swim(std::initializer_list<const TCHAR*> Names,int Numbered,double Time,double Lean,double High);   // whatever floats goes up and down a little. Numbered: Name_1 to Name_N
public:
    TArray<int> Senders;                                                    // who puts lights on the water at the turn of the year, index into Parts
private:
    int RaceNo=-1,Drum=0,Dips[6]={};FTransform Escort[2];                   // which race the ranks were drawn for, the last beat of the drum, the last stroke of each boat, the boat ahead and the one behind
    double Rose=-1,Fell=-1;                                                // when the lights over the sea took off, and when they were called home
    double Soil(FVector2D Tile)const;                                      // height for somebody's feet, pavement and asphalt included
    void Sound(int Clip,const FVector& At,float Gain,float Pitch=1,float Delay=0);
    void Beats(double Time,double Long);                                    // which round, and how far into it
    void Prop(int Kind,const FVector& At,const FRotator& Turn,double Size=1,uint32 Tint=0){Props.Add({Kind,At,Turn,Size,Tint});}
    TArray<Tide::Fest::FProp> Props;
    // Light in the air, collected during a tick and drawn as one mesh with M_Beam: round and turned to the eye, lying in a plane, or a beam.
    void Glimmer(const FVector& At,double R,uint32 K,double Power);
    void Glimmer(const FVector& At,const FVector& A,const FVector& B,uint32 K,double Power);
    void Shaft(const FVector& From,const FVector& To,double Thin,double Thick,uint32 K,double Power);
    void DrawAir();
    Tide::Clay::Batch AirMesh;FVector Sight=FVector(.6,.3,-.74),Beside=FVector::RightVector,Above=FVector::UpVector;                                 // Sight and so on: how the player looks at it
    bool Tick(int Bit){if(Action.Told>>Bit&1)return false;Action.Told|=1<<Bit;return true;} // the first time in this round
    void Wardrobe(AIslandCaptain& Captain);                                // who everybody is
    UInstancedStaticMeshComponent* Row(FName Name,TFunctionRef<void(Tide::Clay::Batch&)> Draw,const TArray<FTransform>& At,bool Shadow=true);
    TArray<Tide::Fest::FChunk> Chunks;
    TArray<Tide::Fest::FPart> Parts;
    TArray<Tide::Fest::FGlow> Glows;
    TArray<Tide::Fest::FRoute> Routes;
    TArray<Tide::Fest::FToy> Toys;
    TMap<FName,Tide::Fest::FStock> Stock;
    TArray<FVector> Marks;                                                 // a few points of the layout, to know when it is in the picture
    void Toy(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    void Tell(FVector At,int What){if(News.Num()<40)News.Add({At,What});}
    TArray<Tide::Fest::FStick> Sticks,Horns;                               // Horns: megaphones at a mouth. Up is where they point, Tint their size in percent
    TMap<int,TArray<int,TInlineAllocator<6>>> Hosted;TMap<int,double> Asked; // places of a party, and when it was last seen here
    TArray<FVector2D> Real;                                                // drawn guests close by, in cm
    int Told=-1;double ToldAt=-9;
    uint32 Key=0,LampKey=0;int Next=0,Epoch=-1,Grown=0,Corners=0,Drawn=0,Company=0,Shown=-1;double Checked=-9,Last=0,Before=0,Born=0,Counted=-9;bool Calm=false,Near=false,Snap=false,Laced=false;   // Laced: the tents are tied down for the wind
};
