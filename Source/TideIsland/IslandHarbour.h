#pragma once
#include "CoreMinimal.h"
#include "IslandClay.h"
#include "IslandHarbour.generated.h"

struct FTISession;

class ACoastalScene;
class AIslandCaptain;
class UIslandRival;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FTILand;
namespace Tide {struct FSim;}

// The water's edge: landing stage, breakwater with the name of the island, crane and containers, boardwalk, sunshades,
// swimmers and buoys, small islands around and the resort on the horizon. Scenery only. It keeps off every lot and
// stays below Coast .40 or flat on the sand, so nobody's way is blocked.
namespace Tide::Clay::Harbour
{
// A point on the mean waterline. Local -X looks out to sea, +Y runs to the right for somebody who comes from the sea.
struct FShore
{
    FVector2D At=FVector2D::ZeroVector;double Yaw=0;
    FTransform Frame(double Z=0)const{return FTransform(FRotator(0,Yaw,0),FVector(At.X*Unit,At.Y*Unit,Z));}
    FVector2D Tile(double X,double Y)const{const FVector Q=Frame().TransformPosition(FVector(X,Y,0));return FVector2D(Q.X,Q.Y)/Unit;}
};
FShore Shore(int Island,FVector2D Near,double Along=0);         // Along in tiles, to the right
struct FLayout
{
    FShore Berth,Quay;                                          // where the ferry lands, where crane and breakwater stand
    double Side=1;                                              // the ferry comes in from this side, the breakwater lies on the other
    FVector2D Door=FVector2D::ZeroVector;bool Terminal=false;   // door of the ferry terminal, when there is one
    double Gate=258;bool Indoors=false;                         // inland end of the bridge, local to Berth. Indoors: it leads straight into the terminal
};
FLayout Layout(const FTILand& Land,int Island);
bool Occupied(const FLayout& Plan,FVector2D At);                // landing stage, quay or breakwater stand here
bool Rough(const FTISession& S);                                // no boat goes out: a gale, or the quiet hours in the eye of a typhoon
bool Shut(const FTISession& S);                                 // the beach is cleared: rough sea, or a typhoon that comes tomorrow
struct FCourse {FVector2D At,Way;};
FCourse Approach(double Side,double Run);                       // the ferry's way in, local to Berth. Run: cm to go until she is alongside
FCourse Leave(double Side,double Run);                          // and out again. Run: cm since she cast off
constexpr double BerthX=-884;                                   // middle line of a ferry alongside, local to Berth
constexpr double PierTop=39;                                    // deck of the landing stage above the water
// One character as a solid sign that is read from local -X, foot at At. The face is lit after dark. Knows the characters in Roads::Glyph.
void Letter(Batch& M,TCHAR What,V At,double Size,double Deep,C Face,C Side,double Turn=0);
void Mooring(Batch& M,V At);                                    // bollard for a big rope
void Fender(Batch& M,V At,double High);
void Floodlight(Batch& M,V At,double Yaw,double High);          // shines towards local -X
void Lagoons(Batch& Ocean);                                     // turquoise rings and surf around the small islands
// Boards along the top of the beach and from the terminal to the landing stage. Plants keep off them.
struct FPlank {FVector2D At;float Yaw,Wide;};
void Boards(const FTILand& Land,int Island,TArray<FPlank>& Out);
}

UCLASS()
class TIDEISLAND_API UIslandHarbour : public UObject
{
    GENERATED_BODY()
public:
    static UIslandHarbour* Start(ACoastalScene& Scene);
    void Clear();                                   // new island or season
    void Refresh(const Tide::FSim& Sim);
    void Move(AIslandCaptain& Captain,double Time); // crane, floats, turbines, lights mirrored in the water
    void Stow(const Tide::FSim& Sim);               // sunshades fold before the wind comes, one after the other
    void Bathe(AIslandCaptain& Captain,double Time);// swimmers and sunbathers. Every frame, before the crowd is drawn
    Tide::Clay::Harbour::FLayout Now;
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TMap<FName,TObjectPtr<UInstancedStaticMeshComponent>> Rows;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Shimmer;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShimmerPaint;
    UPROPERTY() TObjectPtr<UIslandRival> Rival;     // the famous resort across the water, IslandRival.h
private:
    ACoastalScene* Scene()const;
    UStaticMeshComponent* Part(FName Name,Tide::Clay::Batch& Shape,bool Shadow=true,double Soft=.7);
    UInstancedStaticMeshComponent* Row(FName Name,TFunctionRef<void(Tide::Clay::Batch&)> Draw,const TArray<FTransform>& At,bool Shadow=true);
    struct FFloat {FTransform At;double Phase;};
    struct FGleam {FVector At;uint32 Paint;float Power;};       // a light close enough to the sea to be mirrored
    TArray<FFloat> Swimmers,Buoys,Loungers;
    TArray<FTransform> Stands[3];int Stowed=-1;     // places of the sunshades, by their looks
    TArray<FGleam> Gleams;
    TArray<FVector> Rotors;
    uint32 HarbourKey=0,BeachKey=0,GleamKey=0;
    int Island=-1,Season=-1;
};
