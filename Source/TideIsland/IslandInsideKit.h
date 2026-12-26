#pragma once
#include "IslandBuildings.h"
#include "IslandPose.h"
#include "IslandShops.h"

class AIslandCaptain;
struct FIslandStage;

// A building without its roof. IslandInside.cpp takes the house apart, moves the camera and keeps the time.
//   IslandInside_Kit.cpp     walls, floors, counters, machines and furniture that only exist indoors
//   IslandInside_Goods.cpp   everything on a menu, as a thing one can put on a shelf
//   IslandInside_Shops.cpp   tea shop, convenience store, gift shop, and everything that moves by itself
//   IslandInside_Food.cpp    bakery, cafe, seafood diner, grill
//   IslandInside_Stays.cpp   lodging, surfing, aquarium, parcels
//   IslandInside_People.cpp  who stands where, who hands what to whom
//
// Lot space, like the building kit, but mirrored lots are straightened out: X runs from the street to the back, W along the
// front. The camera always stands at the front on the side of negative W, so tall things belong at the back and at positive W.
namespace Tide::Inside
{
using namespace Clay;
using namespace Clay::Kit;
using Folk::EAct;

constexpr double Thick=12;                                       // of a wall
struct FStand {P At;double Yaw=0;TArray<EAct,TInlineAllocator<4>> Do;};   // X,W and which way to look: 0 to the back, 180 to the street, 90 to positive W
struct FSeatAt {P At;double Yaw=0,High=44;EUse What=EUse::Chair;double Ground=-1;};   // Ground: of a seat outside, above the lot
struct FBedAt {P Head;double Long;C Cover;};
enum class EGo : uint8 {Seal,Pearls,Stir,Flame,Wok,Fish,Belt,Juice,Pour,Disc,Press,Bubbles,Oven,Claw};
struct FGo {EGo What;V At;double Yaw=0,Size=1;C Paint=White;int Seed=0;};  // runs while the shop is open. Drawn thirty times a second, so keep them small
struct FPort {bool Back;double At,Z,Wide,High;C Frame;};          // a window in one of the two walls that stay, by its middle
enum class EDado : uint8 {Plain,Tiles,Boards,Subway};            // what the lower half of the walls is made of

struct FRoom
{
    // What the simulation says
    FTIPlace Place;TArray<int> Menu;TArray<bool> Stocked;int AddOns=0,Special=-1,Island=0,Staff=0;bool Shut=false;TArray<FIntPoint> Fish;
    // The walls
    int Kind=0,Level=1,Style=0;double Y=1,F=6,High=188;          // F: floor above the lot, High: walls above the floor
    double X0=0,X1=0,W0=0,W1=0,Round=7,Slope=46;                 // the outside of the walls, the radius of their corners, and how fast the walls that stay come down to the ones that are cut
    C Main=Teal,Second=Yellow,Wall=White,Band=Mint,Trim=White,Cap=0xfbfaf6,Skin=White;   // Wall and Band: upper and lower half of the walls inside. Cap: where they are cut. Skin: the outside
    double Dado=70;EDado Lower=EDado::Plain;                     // height and make of the lower half
    TArray<FPort> Ports;
    TArray<FBox> Halls;                                          // all rooms that stand on the ground, lot space
    // Where people go
    TArray<FStand> Work,Browse;TArray<P> Line;TArray<FSeatAt> Seats;TArray<FBedAt> Beds;TArray<FStand> Serve;TArray<P> Lost;TArray<P> Out;   // Out: from the middle of the shop through the door. Serve: where somebody with a tray stands. Lost: seats outside that went with a wall, lot space
    double Queue=90,TakeYaw=90;P Take=P::ZeroVector;             // which way the head of the queue looks. Take: one step on, where the bag is handed over
    int Gives=0;                                                 // which of the Work places hands things over
    V Over=V::ZeroVector,Till=V::ZeroVector;                     // lot space: where things change hands, and where the coin lands
    FYard Yard;                                                  // only the part under the roof counts
    // What moves, shines and steams
    TArray<FGo> Runs;TArray<FLamp> Lamps;TArray<FVent> Vents;

    FSite* S=nullptr;Batch* Mesh=nullptr;
    Batch& M()const{return *Mesh;}
    double In0()const{return X0+Thick;}
    double In1()const{return X1-Thick;}
    double Near()const{return W0+Thick;}
    double Far()const{return W1-Thick;}
    V At(double X,double W,double Z=0)const{return V(X,Y*W,F+Z);}
    double Yaw(double Degrees)const{return Y*Degrees;}
    int Brand(int N)const{return ((Place.Cell.X+Place.Cell.Y*2)%N+N)%N;}   // the same as outside, see FSite
    int Pick(int Salt,int N)const{return FMath::Min(N-1,int(Noise(Salt,Place.Cell.X*31+Place.Cell.Y*7,91)*N));}
    bool Sells(int Product)const{return Menu.Contains(Product);}
    bool Has(int Product)const{const int I=Menu.Find(Product);return I>=0&&Stocked[I];}
    bool Extra(int AddOn)const{return (AddOns>>AddOn&1)!=0;}

    // Solid things. Ranges may come either way round.
    void Slab(double XA,double XB,double WA,double WB,double ZA,double ZB,C K,double Bevel=1.6)const;
    void Block(double XA,double XB,double WA,double WB,double ZA,double ZB,double Round,C Side,C Top,double Bevel=2)const;
    void Mark(double XA,double XB,double WA,double WB);          // nobody walks here
    void Clear(double XA,double XB,double WA,double WB);
    FFace Back(double In=0)const;                                // the wall at the back and the one at positive W, seen from inside. In: in front of the wall
    FFace Side(double In=0)const;
    P Along(const FFace& Q,double A,double B)const;              // two building coordinates (W on the back wall, X on the side wall) as a range of the face
    double Along(const FFace& Q,double A)const{return Q.Map(FMath::Abs(Q.U.X)>.5?A:Y*A);}

    void Stand(double X,double W,double Degrees,std::initializer_list<EAct> Do){FStand Q;Q.At=P(X,W);Q.Yaw=Degrees;Q.Do.Append(Do.begin(),int32(Do.size()));Work.Add(Q);}
    void Look(double X,double W,double Degrees,std::initializer_list<EAct> Do={EAct::Browse}){FStand Q;Q.At=P(X,W);Q.Yaw=Degrees;Q.Do.Append(Do.begin(),int32(Do.size()));Browse.Add(Q);}
    void Seat(double X,double W,double Degrees,double SeatHigh,EUse What=EUse::Chair){Seats.Add({P(X,W),Degrees,SeatHigh,What});}
    void Light(double X,double W,double Z,C K=LampWarm,double Power=1){Lamps.Add({At(X,W,Z),K,Power});}
    void Steam(double X,double W,double Z,double Size=.4){Vents.Add({At(X,W,Z),Size,Clay::Kit::Steam});}
    void Go(EGo What,double X,double W,double Z,double Degrees=0,double Size=1,C K=White){Runs.Add({What,At(X,W,Z),Yaw(Degrees),Size,K,Runs.Num()});}
};
void Furnish(FRoom& R);                                          // floor, walls and everything in between, into R.Mesh
void Running(Batch& M,const FRoom& R,double Time);               // the moving parts. The frame of the batch is the lot
bool Known(int Kind);

void Bakery0(FRoom& R);void Cafe0(FRoom& R);void Diner0(FRoom& R);void Grill0(FRoom& R);void Surf0(FRoom& R);void Parcel0(FRoom& R);void Inn0(FRoom& R);void Hotel0(FRoom& R);void Aquarium0(FRoom& R);
// ---- IslandInside_Goods.cpp. Stands on At and shows its face to local -X. Size 1 is what people carry around, shelves and samples use more
void Ware(Batch& M,int Product,V At,double Size=1,double Yaw=0);
double WareWide(int Product);                                    // at size 1
// ---- IslandInside_Kit.cpp
struct FGap {double At,Wide;};                                   // a door in a wall, by its middle
enum class EFloor : uint8 {Tiles,Checker,Boards,Terrazzo,Slabs,Diamond};
void Floors(FRoom& R,double XA,double XB,double WA,double WB,EFloor How,C K,C K2,double Tile=32);
void Shell(FRoom& R,std::initializer_list<FGap> Front,std::initializer_list<FGap> Side={});     // the two walls at the back with the ports, and what is left of the two in front
FFace Plane(const FRoom& R,double XA,double XB,double WA,double WB,double ZA,double ZB,int Dir);  // one side of a box, ESide in room terms: Left is negative W
void Partition(FRoom& R,double XA,double XB,double WA,double WB,double High,C K);               // a thin wall between two rooms, along X or along W
void DoorIn(FRoom& R,bool OnBack,double At,double Wide,C K,double High=146);
void CounterIn(FRoom& R,double XA,double XB,double WA,double WB,double High,C Front,C Top,int Lit=0,int Slats=0);  // Lit: which side carries the light line and the slats, ESide in room terms (Left is negative W)
void Cabinet(FRoom& R,double XA,double XB,double WA,double WB,double High,C K,C Top,int Doors,int Open=0);         // kitchen units along a wall. Open: the side with the doors
void MenuBoard(FRoom& R,bool OnBack,double A,double B,double ZA,double ZB,C Ground,C Card);       // everything on the menu with its price in dots, sold out things are greyed
void ShelfIn(FRoom& R,bool OnBack,double A,double B,double Z,double Deep,C K);
void Cooler(FRoom& R,bool OnBack,double A,double B,double High,C Head,TArrayView<const int> Products);  // glass doors, light inside
void Picture(FRoom& R,bool OnBack,double At,double Z,double Wide,double High,C Frame,C Ground,int Icon,C K);
void NeonIcon(FRoom& R,bool OnBack,double At,double Z,double Size,int Icon,C K);
void Clock(FRoom& R,bool OnBack,double At,double Z,double Size,C K);
void Mat(FRoom& R,double X,double W,double Deep,double Wide,C K,C Rim);
void Rug(FRoom& R,double X,double W,double Size,C K,C K2);
void Screen(Batch& M,V At,double Yaw,C K);                       // till with two screens
void Kiosk(Batch& M,V At,double Yaw,C K,TArrayView<const int> Menu);                               // the big screen one orders at
void MemberBoard(Batch& M,V At,double Yaw,C K);
void Cooling(FRoom& R,bool OnBack,double At,double Z);
void Cups(Batch& M,V At,int Stacks,C K,double High=26);
void Bottles(FRoom& R,const FFace& Q,double A0,double A1,double Z,double D,int Seed);              // syrup and spirits in rows
void Jars(FRoom& R,const FFace& Q,double A0,double A1,double Z,double D,int Seed);
void Sofa(FRoom& R,double X,double W,double Degrees,double Long,C K,C Cushion);
void TableIn(FRoom& R,double X,double W,double Size,C Top,int What=0);                              // round, 70 high
void LowTable(FRoom& R,double X,double W,double Size,C Top);                                         // for a sofa
void ChairIn(FRoom& R,double X,double W,double Degrees,C K,int Type=0);                             // 0 moulded, 1 stool, 2 high stool, 3 armchair
void WallBench(FRoom& R,bool OnBack,double A,double B,C K,C Cushion,C Base);                        // built in, with a padded back. Seats look away from the wall
void HangingPlant(Batch& M,V At,double Size,int Seed);                                              // hangs from At+24
void Hang(FRoom& R,bool OnBack,double A,double Z,double Out,C K);                                   // a bracket in the wall whose tip is at Z, Out in front of it
void Lantern(Batch& M,V At,double Size,C K);
void Curtain(FRoom& R,double XA,double XB,double W,double ZA,double ZB,C K);
void PotIn(FRoom& R,double X,double W,double Size,C Pot,int Kind);
void ExtraSeats(FRoom& R);                                                                          // one more table in the yard, where there is room for it
void WallLights(FRoom& R,C K=LampWarm);                                                             // the string of lights somebody bought
}
