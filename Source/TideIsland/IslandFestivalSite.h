#pragma once
#include "IslandHarbour.h"
#include "IslandRoads.h"

namespace Tide {struct FSim;TArray<FVector2D> RaceCourse(const FSim& G,FString* Why=nullptr);}   // IslandErrand.cpp: a loop along the outermost streets, in tiles, that begins between two tiles of a straight street near the festival lawn. Empty when there are not enough streets
// Where a festival takes place. Geometry only: worked out once per town and festival, read by the scenery (IslandFair), by the
// game of the boss (HarborParty) and by guests who have nothing to do. Everything is on the main island.
namespace Tide::Fest
{
// The evening before from three o'clock, the days themselves, the morning after until half past ten.
enum EPhase : int {Quiet,SetUp,Open,Over};
struct FWhen {int Festival=-1,Phase=Quiet,Nth=0,Days=0;bool Last()const{return Nth==Days;}};
FWhen When(int Day,int Minute);
constexpr int SetUpFrom=15*60,OverUntil=10*60+30;

// The stage on the water and the beach in front of it.
constexpr double StageUp=96,StageWide=430,StageDeep=230;        // cm: height of the boards, half width and half depth in use
constexpr double StageOut=865;                                  // cm from the waterline to the middle of the boards
struct FSea
{
    Clay::Harbour::FShore Shore;
    FVector2D On(double X,double Y)const{return Shore.Tile((X+.42)*Unit,-Y*Unit);} // tiles: X inland from the edge of the sand, Y to the right for whoever looks at the sea
    FVector Stage(FVector2D At,double Up=0)const{return Shore.Frame().TransformPosition(FVector(-StageOut-At.Y*StageDeep*2.,-At.X*StageWide,StageUp+Up));} // X -1..1 to the right for the audience, Y -.4...4 to the back
};
// A quiet, straight stretch of beach with nothing between the audience and the sea. New Year likes the lights of the mainland behind it.
const FSea& Waterside(const FSim& G,int Festival);

// Room on the grass next to the festival ground, as large as there is. Local -X is the front, like the buildings. Wide runs along Y, both in tiles.
struct FLawn
{
    FVector2D Mid=FVector2D::ZeroVector;int Turn=0,Wide=0,Deep=0;
    double Yaw()const{return Turn*90.;}
    FTransform Frame(double Z=0)const{return FTransform(FRotator(0,Yaw(),0),FVector(Mid.X*Unit,Mid.Y*Unit,Z));}
    FVector2D Tile(double X,double Y)const{const FVector Q=Frame().TransformPosition(FVector(X,Y,0));return FVector2D(Q.X,Q.Y)/Unit;}
};
const FLawn& Lawn(const FSim& G,int Festival);
const TArray<FVector2D>& Track(const FSim& G);                   // the course of the island run, see RaceCourse in IslandErrand.h. Worked out once per town

// Nothing stands within Radius (tiles) of a point: no lot, no street, no tree, no rock. Paths: worn paths to the doors count as well.
bool Clear(const FSim& G,FVector2D Tile,double Radius,bool Paths=true);
uint32 Around(const FSim& G,FVector2D Tile,double Radius);    // changes when something is built or cleared nearby
bool OnBeach(int Festival);
bool OnLawn(int Festival);
TArray<FVector2D> Trail(const FSim& G,int Festival);           // the way from a beach festival back to the next street
void Mown(const FSim& G,TArray<Clay::Roads::FTread>& Out);     // where the grass is kept short for it, for the meadow
// Guests with nothing to do for Spare minutes walk over and look. Spot: where this one likes to stand, or the street when it is time to go back. False when there is nothing to see or no time.
bool Stroll(const FSim& G,int Who,FIntPoint From,int Spare,FVector2D& Spot);
bool Visit(const FSim& G,int Who,FIntPoint From,int Spare,FVector2D& Spot,bool Stays=false); // only the way there: somebody who wants to see something, or who would go to bed otherwise. Stays: until the end, there is no way back to think of
extern bool Strolling;extern int Surveys;                       // for the tests: no walks, and how often the town was surveyed from scratch
// Somebody who stands about at At: are they at the festival, and where do they look?
bool Watches(const FSim& G,FVector2D At,FVector2D& Eye);
}
