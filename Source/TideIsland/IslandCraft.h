#pragma once
#include "IslandBuildProps.h"

// Ships, aeroplanes, containers, cranes and the vehicles around them, and the few measures that buildings and moving things share.
// Buildings use the parts in IslandBuildings_Transport.cpp, IslandLines.cpp turns whole craft into static meshes and moves them.
namespace Tide::Clay::Craft
{
using namespace Kit;
// ---- Containers. The foot is the point, the long side lies along X. ----
constexpr double BoxLong=238,BoxWide=98,BoxHigh=106;
C Dye(int I);
void Box(Batch& M,V At,double Yaw,C K,bool Cold=false);          // Cold: white, with a cooling unit at its -X end
void ReachStacker(Batch& M,V At,double Yaw,C Load);
void TractorUnit(Batch& M,V At,double Yaw,C Cab,C Load);         // lorry with a box on its trailer, Load 0 = empty

// ---- Aeroplanes. Nose at local -X, wheels on Z=0, turns about the origin. Size as in FTIRoute: 0 propeller, 1 narrow, 2 wide. ----
struct FPlane {double Long,Span,Wide,Tall,Mid,Door,Sill;};       // Wide, Tall: half the body. Mid: height of its middle. Door: X of the front door. Sill: its floor
const FPlane& PlaneOf(int Size);
struct FLivery {C Main,Second;int Icon;};
const FLivery& LiveryOf(int Country);                            // Tide::ECountry
void PlaneBody(Batch& M,int Size);
void PlaneDress(Batch& M,int Size,int Country);                  // fin, engines, stripe: what differs from airline to airline
void PlaneGear(Batch& M,int Size);
void Propeller(Batch& M);                                        // turns about local X
V PropAt(int I);                                                 // two of them, on size 0
void TinyJet(Batch& M);                                          // for eleven kilometres up
// Around them, front at -X.
void StairTruck(Batch& M,V At,double Yaw,double High);           // the platform is at its -X end, High above the ground
void Tug(Batch& M,V At,double Yaw);
void BagTrain(Batch& M,V At,double Yaw,int Carts,int Seed);
void FuelTruck(Batch& M,V At,double Yaw);
void FireTender(Batch& M,V At,double Yaw);
void GolfCart(Batch& M,V At,double Yaw,C K);
void Windsock(Batch& M,V At,double High,double Yaw);

// ---- Ships. Bow at local -X, water at Z=0. ----
enum class EShip : uint8 {Feeder,Boxes,BoxesBig,Bulk,Cars,Crude,Tanker,Cruise,Patrol,Count};
void Ship(Batch& M,EShip Kind);
struct FHullSize {double Long,Wide,High;};                       // overall, for wakes and for the pointer
FHullSize SizeOf(EShip Kind);
void PatrolBoat(Batch& M,V At,FRotator Turn,double Size);
constexpr double FeederDeck=78;                                  // where her boxes stand, above the water

// ---- Rocket. Foot at Z=0. ----
constexpr double RocketHigh=1010;
void Rocket(Batch& M,V At,int Level);
void RocketFire(Batch& M);                                       // hangs from Z=0 down, along the axis

// ---- What the parts of a building are doing just now. IslandLines.cpp sets it, Kit::Moving() draws it. ----
struct FDuty
{
    double Boom[2]={1,1};                                        // cargo cranes: 1 raised, 0 out over the ship
    double Reach[2]={-60,-60},Drop[2]={0,0};                     // trolley along X, cm the spreader hangs below its rest
    C Load[2]={0,0};
    double Arm[3]={0,0,0},Way[3]={1,1,1},ArmLong[3]={370,370,370},Door[3]={120,120,120},DoorY[3]={310,310,310};  // jet bridges: 0 folded, 1 at the door. Way: which way the planes look along Y
    bool Gone=false;                                             // the rocket has left its pad
};
FDuty& DutyOf(int Place);
const FDuty* FindDuty(int Place);
void ForgetDuties();

// ---- Cargo port, lot space ----
constexpr double QuayX=300,ShipX=482,RailA=40,RailB=268,HingeX=286;
inline int Cranes(int Level){return Level<2?1:2;}
inline double CraneY(int Level,int I){return Level<2?0.:I?330.:-330.;}
inline double GirderZ(int Level){return Level<3?540.:620.;}
inline double RestDrop(){return 74;}                             // the spreader at rest hangs this far below the girder
V ShipSlot(int I);                                               // six boxes on board under each crane, lot space at Z of the quay, Y from the crane
V QuaySlot(int Set,int I);                                       // two sets of six on land
void CraneBase(Batch& M,int Level);                              // legs, girder, machine house. Y=0 is its middle, X as in the lot
void CraneArm(Batch& M,int Level,double Up,double Reach,double Drop,C Load); // boom, trolley, spreader

// ---- Airport, lot space ----
constexpr double RunX=545,RunHalf=118,StandX=-60,GateX=-425,PivotX=-386;
inline int Stands(int Level){return FMath::Clamp(Level,1,3);}
inline double StandY(int Level,int I){return Level<2?0.:Level<3?(I?700.:-700.):(I-1)*1250.;}
void StandWay(double Along,double Y,double Side,P& At,P& Way);     // from the runway to a stand, cm along the yellow line. Side: which way the planes look along Y
constexpr double StandLong=PI*(RunX-StandX)*.5;
void JetBridge(Batch& M,double Y,double Out,double Way,double Long,double Door,double DoorY);

// ---- Cruise pier and launch pad, lot space ----
constexpr double PierEnd=745,LinerX=1010;
constexpr double PadX=130,PadZ=64;                               // middle and height of the launch table
}
