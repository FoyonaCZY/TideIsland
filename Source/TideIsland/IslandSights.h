#pragma once
#include "CoreMinimal.h"
#include "IslandClay.h"
#include "IslandFairPlot.h"
#include "IslandPose.h"
#include "IslandSights.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FTIPlace;
namespace Tide {struct FSim;}

// What there is to see on some days and is no festival: whales that pass by, and the match in the stadium.
//   IslandSights.cpp        the whales, the boat that keeps its distance
//   IslandSightsMatch.cpp   the stands, the fourteen and their ball, training in the morning
namespace Tide::Sight
{
using V=Clay::V;using P=Clay::P;
struct FWhale {double Long=820,Lag=0,Side=0,Bow=0;int Rolls=3;double Dive=0;bool Calf=false;};       // Dive: where on its way it goes down for good, cm. Lag: seconds behind the first
struct FSpine {V At,Fore,Up;};
constexpr double WhaleRound=40,WhalePace=190;                                                          // seconds from one breath to the next long dive, cm a second
// The course of a pod: water where nothing lies, nothing passes and nobody lives. Empty when there is none.
bool WhaleWater(TArrayView<const V> Lie,TArrayView<const V> Ways,P Near,Fest::FRoute& Out);
const FTIPlace* Arena(const FSim& G);                    // a stadium that is finished
bool Playing(const FSim& G);                             // there is a match on the grass just now
struct FSeat {FTransform At;double Rank=0,Size=0;int Block=0,Fan=0,Index=0,Now=0;bool Stands=false,Low=false,Fresh=false;};    // Now: 0 empty, 1 sits, 2 on their feet. Low: under the roof, nobody can get up there
// The fourteen. Places on the pitch in cm, X across, Y along. 0 to 6 are ours and run towards +Y.
struct FPack
{
    P At[14],Go[14],Goal[14];double Turn[14]={},Step[14]={},Fell[14]={};V Ball=V::ZeroVector,From=V::ZeroVector;
    double Since=0,NextPass=1.5,Held=0,Flies=0,Flown=0,High=0,Spin=0;int Phase=9,Attack=0,Has=3,To=0,Hero=0,Told=0;          // Phase: 0 before the kick, 1 open play, 2 a heap, 3 over the line, 9 nobody has started. Told: day and minute of the last try that was acted
};
}

UCLASS()
class TIDEISLAND_API UIslandSights : public UObject
{
    GENERATED_BODY()
public:
    static UIslandSights* Of(ACoastalScene& Scene);
    void Move(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);     // thirty times a second
    void Cast(AIslandCaptain& Captain,double Time);                             // every frame
    void Report()const;

    // The whales
    Tide::Fest::FRoute Lane,Trip;                                                // their water, and the way of the boat
    TArray<Tide::Sight::FWhale> Pod;
    double Shift=0;                                                              // review: seconds added to their clock
    double Leaps=-1;                                                             // review: every how many rounds one of them jumps, -1 as it comes
private:
    void Whales(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time);
    void Chart(AIslandCaptain& Captain);                                         // where they swim today
    void Guests(AIslandCaptain& Captain,double Time);
    void Burst(const FVector& At,const FVector& Way,double Size,bool Fell);
    void Sound(int Clip,const FVector& At,float Gain,float Pitch=1,float Delay=0);
    ACoastalScene* Scene()const;
    // The match
    void Match(AIslandCaptain& Captain,Tide::Clay::Batch& Live,double Time,double Dt);
    void Players(AIslandCaptain& Captain,double Time,double Dt);
    void Fill(AIslandCaptain& Captain,const FTIPlace& Where);
    void Sew();
    void Undress();
    void Kickoff(int Side);
    void Run(double Dt,double Time,int Due=-1,double Left=99,bool Free=true); // Due: who scores next and in how many seconds. Free: nobody has decided anything, let them
    void Shout(int How,float Gain);
    void Glare(const FVector& At,double R,uint32 K,double Power);
    void Beam(const FVector& From,const FVector& To,double Thin,double Thick,uint32 K,double Power);
    void DrawAir();
    TArray<Tide::Sight::FSeat> Seated;Tide::Sight::FPack Ruck;uint32 Stadium=0,Dyes[2]={0,0};double Heat[2]={0,0},NextOla=0,Ola=-99,Ended=-1,Last=0,Drawn=0,UmpireGone=0;
    int Sewn=0;double Parts[3]={0,0,0};bool Crowded=false,Shown=true,Watching=false;int Game=0,GameWas=-1;FTransform Field,Flagger[4];FVector2D Umpire=FVector2D(-120,0);   // Game: 1 on, 2 before and after it, 3 training
    FVector Sight=FVector::ForwardVector,Beside=FVector::RightVector,Above=FVector::UpVector;Tide::Clay::Batch Air;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Stands;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cloths;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Oval;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Halo;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HaloPaint;
    uint32 Charted=0;double Asked=-1,Took=0,Took0=-99,Acting=0;int Day=0,Told[8]={};double Foamed[8]={};FTransform Boat;bool Sails=false;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tender;
};
