#pragma once
#include "CoreMinimal.h"

struct FTIPlace;
namespace Tide
{
struct FSim;
// Riding through the town by hand: parcels to front doors on the delivery scooter, or the island run on foot. The roads are the player's own.
// Pure rules, no drawing. Lives with the captain, never in a save.
struct FDrop {int Place=0,Person=0;FVector2D At=FVector2D::ZeroVector;double Yaw=0;bool Done=false;double Took=0;int Tip=0;}; // Tip in yuan
struct FRunner {double Way=0,Pace=2,Sway=0,Home=0;int Look=0;};  // Way in tiles along the course, Home when they finished
struct FObstacle {FVector2D At=FVector2D::ZeroVector,Along=FVector2D(1,0);double Half=0,Wide=0;};   // somebody else's car: middle, direction, half length and half width in tiles
struct FErrand
{
    enum EMode : int { Parcels, Race, Ice };
    static constexpr double CountIn=3;
    int Mode=Parcels,Stage=0;           // 0 off, 1 counting in, 2 going, 3 finished
    int Place=0;                        // the parcel station
    double Clock=0,Limit=90;
    FVector2D At=FVector2D::ZeroVector,Way=FVector2D::ZeroVector; // tiles, tiles per second
    double Yaw=0,Lean=0,Battery=1,Shake=0,Ring=-9;
    bool Boost=false,Paved=true;
    int Bumps=0,Last=-1;                // Last: the drop made most recently
    int Knocks=0;bool Hard=false;       // of the bumps, how many were into a car, and whether the last one was
    TArray<FObstacle> Cars;             // what drives there now, told by the scene every frame
    TArray<FDrop> Drops;
    // The run
    TArray<FVector2D> Course;TArray<double> Far;TArray<FRunner> Field;
    double Mine=0,Home=0;
    bool Going()const{return Stage==1||Stage==2;}
    double Left()const{return FMath::Max(0.,Limit-Clock);}
    int Made()const{int N=0;for(const auto& Drop:Drops)N+=Drop.Done;return N;}
    int Tips()const{int N=0;for(const auto& Drop:Drops)N+=Drop.Tip;return N;}
    int Rank()const;                    // 1 = leading
    int Stars()const;
    int Nearest()const;                 // drop to head for, -1 when all are done
    FVector2D Along(double Tiles)const; // a place on the course
    void Tick(const FSim& G,FVector2D Steer,bool Fast,double Dt);
};
struct FErrandPay {int Yuan=0,Fame=0;};
FString ErrandIssue(const FSim& G,int Place);  // why it cannot start now, empty when it can
bool OpenErrand(FSim& G,int Place,FErrand& R);
FString RaceIssue(const FSim& G);
bool OpenRace(FSim& G,FErrand& R);
FString RestockIssue(const FSim& G);
bool OpenRestock(FSim& G,FErrand& R);          // ice from the warehouse to the shops on the busiest days
FErrandPay CloseErrand(FSim& G,FErrand& R);
}
