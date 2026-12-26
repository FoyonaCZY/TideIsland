#pragma once
#include "IslandBuildProps.h"

// Bodies of everything on wheels. A coach is drawn from cross sections along X: door panels, a crease, shoulders and a deck, with real openings
// over the wheels. Whatever sits on it (windows, seams, handles, lamps) asks the body where its skin is, so nothing floats and nothing sinks in.
// Local -X is the front, Z=0 the road. Used by IslandBuildVehicles.cpp for what parks and by IslandFleet.cpp for what drives.
namespace Tide::Clay::Kit
{
constexpr C Rubber0=0x2a3138,Shadow0=0x171d22,Smoked=0x86bfd6,Chrome=0xdfe6e9,Amber=0xffa733,LampRed=0xe5412f,LampWhite=0xfff2c8,BeaconBlue=0x2f86ff;

struct FCoach
{
    double X0=-104,X1=100,Half=46;               // front, back, half the width at the crease
    double Sill=16,Waist=43,Top=55;              // lower edge of the doors, crease, deck
    double Nose=22,Tail=15,Corner=10;            // how far the rounding of both ends reaches, and how much narrower the ends are
    double Lean=3,Edge=6,Crown=2;                // the side falls in above the crease, radius of the shoulder, arch of the deck
    double Rake=0,Back=0;                        // how far the front and the back lean in at the top
    double Droop=0,Bonnet=0;                     // the deck falls by Droop towards the nose, from Bonnet on
    double Hub=18,Arch=23;TArray<double,TInlineAllocator<4>> Axles;
    C Side=White,Skirt=White,Lid=White,Lip=Rubber0;   // above and below the crease, deck, rim of the arches

    double Low(double X) const;                                   // lower edge of the body
    V Rib(double X,int Row) const;                                // point of a cross section on the +Y side, 0 lower edge .. 6 middle of the deck
    V On(double X,double Z,double E,double Out=0) const;          // on the flank, E is the side
    V Ahead(double Y,double Z,double Out=0) const;                // on the front
    V Behind(double Y,double Z,double Out=0) const;               // on the back
    V Above(double X,double Y,double Out=0) const;                // on the deck

    void Body(Batch& M) const;                                    // skin, arches with their dark inside, rims, floor, sills
    void Wheels(Batch& M,double R,double W,C Hub0=Alu) const;
    void Glass(Batch& M,double E,double A0,double A1,double Z0,double Z1,double Slope0=0,double Slope1=0,int Seats=1) const; // window in the flank. Slope: how far its upper corners lean in
    void Panel(Batch& M,double E,double A0,double A1,double Z0,double Z1,double Round,double Up,C K) const;
    void Cut(Batch& M,double E,std::initializer_list<P> Path,double Wide=1.3,C K=Shadow0,double Up=.3) const;   // seam in the flank through points (X,Z)
    void Handle(Batch& M,double E,double X,double Z,C K=Rubber0) const;
    void Stripe(Batch& M,double Z0,double Z1,C K,double Up=.5) const;   // band all around, follows the skin
private:
    double Station(double X,double Z) const;
    TArray<double> Stations() const;
};
// Upper half of a car: rounded pillars, windows on four sides, a roof with a drip rail.
// The front of a lorry as in Truck(): cab from X -118 to -52 with its face, wheels included. And the frame behind it, with guards, tank and double wheels.
void LorryFront(Batch& M,C Cab,double Tall=100,bool Visor=true);
void LorryFrame(Batch& M,double X0,double X1,std::initializer_list<double> Axles,double Half,bool Covered=true);
void LorryTail(Batch& M,double X,double Half);
struct FCabin
{
    double F0=-52,B0=92,W0=40.5,Z0=55, F1=-22,B1=74,W1=34,Z1=83,Round=13;C Paint=White,Roof=White;
    V Flank(double U,double T,double E,double Out=0) const {return V(FMath::Lerp(FMath::Lerp(F0,B0,U),FMath::Lerp(F1,B1,U),T),E*(FMath::Lerp(W0,W1,T)+Out),FMath::Lerp(Z0,Z1,T));}
    V Fore(double S,double T,double Out=0) const {return V(FMath::Lerp(F0,F1,T)-Out,S*FMath::Lerp(W0,W1,T),FMath::Lerp(Z0,Z1,T));}
    V Aft(double S,double T,double Out=0) const {return V(FMath::Lerp(B0,B1,T)+Out,S*FMath::Lerp(W0,W1,T),FMath::Lerp(Z0,Z1,T));}
    void Draw(Batch& M,std::initializer_list<double> Posts) const;                                // Posts: where the pillars between the side windows stand, 0..1
};
// Fittings. Out is the way they look.
void Windscreen(Batch& M,V A,V B,V D,V E,V Out,int Seats,bool Wheel0=false,double Round=6);    // rubber, glass and what one sees behind it. A-B is the lower edge
void HeadLamp(Batch& M,V Mid,V Out,double Wide,double High,C Lens=LampWhite);
void TailLamp(Batch& M,V Mid,V Out,double Wide,double High);
void NumberPlate(Batch& M,V Mid,V Out,double Wide=26);
void Grille(Batch& M,V Mid,V Out,double Wide,double High,int Bars,C Bar=Chrome);
void WingMirror(Batch& M,V Foot,double E,C K,double Size=1);
void MudFlap(Batch& M,V Top,double Wide,double High);
void SpinLight(Batch& M,V At,C K,double R=8);                                                  // orange or blue lamp in its cage
}
