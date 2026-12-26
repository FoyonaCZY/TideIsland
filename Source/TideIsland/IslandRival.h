#pragma once
#include "CoreMinimal.h"
#include "IslandClay.h"
#include "IslandRival.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

// 金沙湾, the famous resort across the water, on the horizon behind the sea. Rich, crowded and a little too much, so that our own
// island looks small and calm. Scenery only: nothing in the simulation knows about it. Where everything stands and what it looks
// like is in IslandRivalArt.cpp, this class keeps it in the scene.
//
// It is one place for every distance. From the island it lies in the haze, 750 metres away. The opening film (HarborIntro.cpp)
// goes over there, so there are sunbeds, bathers and barriers too: they come into the scene with Approach() and only show up close.
namespace Tide::Clay::GoldBay
{
constexpr double Alley=96;                                      // height of the promenade
FTransform Frame();                                             // local -X looks out to our islands, +Y is right for whoever comes from there, 0,0 is the middle of the beach
double Edge(double Y);                                          // X of the waterline
double Walk(double Y);                                          // X where the sand ends and the promenade begins
constexpr double WheelY=-7300,WheelZ=2950,WheelR=2450;          // the big wheel turns about local X
double WheelX();
struct FRound {V Mid;double A=1000,B=600,Pace=.2,Phase=0,Yaw=0;int Kind=0,Paint=0;double Size=1;}; // a boat on its round
enum EBoat : int {Racer,Ski,Raft,Yacht,Cat,Boats};              // speedboat, jet ski, banana boat, sail, fast ferry
TArrayView<const FRound> Rounds();
struct FTrack {TArray<V> At,Up;TArray<double> Far;double Long=0;void Place(double S,V& Where,V& Ahead,V& Over)const;};
const FTrack& Coaster();                                        // the way of the roller coaster
const FTrack& Ropeway();                                        // up the hill and down again
constexpr int Cars=6,Cabins=16,Gondolas=26;
// What is made of what. All in the space of Frame()
void Land(Batch& M,int Term);                                   // hills, sand, promenade, quays
void City(Batch& M);                                            // the town behind the hotels
void Hotels(Batch& M);
void Sights(Batch& M);                                          // sail tower, slides, pier, stage, cruise liner, marina, coaster track, wheel stand
void Shades(Batch& M);                                          // the sunshades
void Rim(Batch& M);                                             // wheel, about its hub
void Gondola(Batch& M,C K);
void Car(Batch& M,bool First);
void Cabin(Batch& M,C K);
void Boat(Batch& M,int Kind,int Paint);
void Wash(Batch& M,double Long,double Wide,double Power);       // foam behind a boat, for M_Wake
void Balloon(Batch& M,int I);
void Blimp(Batch& M);
void Chute(Batch& M,C K);                                       // parasailing: canopy, lines and a passenger, the rope runs down to 0,0,0
void Shaft(Batch& M,C K);                                       // a searchlight beam along +X, for M_Beam
void Bay(Batch& M);                                             // shallow water in front of the beach, texture coordinates as M_Lagoon wants them
void Palm(Batch& M,int I);
void Tree(Batch& M,int I);
void Bed(Batch& M,int I);                                       // pole, two sunbeds, towels, whoever lies there
void Bather(Batch& M,int I);                                    // one person on the beach
void Swimmer(Batch& M,int I);
constexpr int Beds=8,Bathers=20,Swimmers=5,Palms=3,Trees=2;
struct FSpread {TArray<FTransform> Palms[3],Trees[2],Beds[8],Bathers[20],Swimmers[5];};
const FSpread& Spread();
}

UCLASS()
class TIDEISLAND_API UIslandRival : public UObject
{
    GENERATED_BODY()
public:
    static UIslandRival* Start(ACoastalScene& Scene);
    void Refresh(int Season);                                   // hills change their colour
    void Approach();                                            // builds what is only seen from close by, a piece per call. The film asks for it
    bool Close()const{return NearAt>=NearSteps;}
    void Move(AIslandCaptain& Captain,double Time);             // every frame
    double Party=-1;                                            // the film says how much is going on: 0..1, -1 as the hour wants it
    double Clock=-1;                                            // and which second it is for boats, wheel and coaster, so that every film looks the same. -1: they run
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Paint;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Foam;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Light;
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TMap<FName,TObjectPtr<UInstancedStaticMeshComponent>> Rows;
private:
    ACoastalScene* Scene()const;
    UStaticMesh* Press(const Tide::Clay::Batch& B,UMaterialInterface* Material);
    UStaticMeshComponent* Part(FName Name,const Tide::Clay::Batch& Shape,UMaterialInterface* Material,bool Shadow=true);
    UInstancedStaticMeshComponent* Row(FName Name,const Tide::Clay::Batch& Shape,UMaterialInterface* Material,const TArray<FTransform>& At,bool Shadow=true);
    void Show(FName Name,bool On);
    void Fires(AIslandCaptain& Captain,double Dt);              // small fireworks after dark
    static constexpr int NearSteps=33;
    int Term=-1,NearAt=0,Shots=0;
    double Last=0,Next=9,Shown=0;                               // Shown: Party, smoothed
    bool Seen=false,Fresh=true;
};
