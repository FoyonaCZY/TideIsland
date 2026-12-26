#pragma once
#include "IslandClay.h"

class UProceduralMeshComponent;

// A breaking wave as geometry, with a lip that really hangs over. The surfing contest rides on it (HarborSurf.cpp).
// Metres. L runs along the crest, the way the ride goes, T forwards, the way the wave travels, Z up from the flat sea.
// The surfer is at L=0. The foam follows behind him, at a small L.
namespace Tide::Clay
{
struct FBreaker
{
    struct FStretch {double From=0,To=0,Much=0;};            // between two places on L. Much 0..1: how far it has come out
    double Tall=2.5;                                         // from the trough to the lip
    double Grow=1;                                           // 0 a low swell far out, 1 the whole wave
    double Swell=1;                                          // 0 a flat sea: a wave that runs out
    double Shown=1;                                          // 0: only the sea is left
    double Breaks=1;                                         // 0 nothing falls yet, 1 it breaks
    double Foam=-4;                                          // where the white water begins
    double Along=0,Time=0;                                   // L=0 is this far along the crest: what is painted on the water stays with the water
    double Above=0;                                          // 1: seen from the island. The white water thins out behind, instead of ending like a sheet of paper
    double Side=1;                                           // 1: the ride goes to local +Y, -1: to local -Y
    TArray<FStretch,TInlineAllocator<4>> Tubes,Ramps,Steeps;

    // The profile at one place. X forwards, Y up.
    struct FCut
    {
        double High=1,Wide=1,Break=0,White=0,Crest=0;        // height, width scale, 0 smooth .. 1 thrown, 0 green .. 1 foam, how white the lip is
        P Foot,Low,Up,Lip;                                   // the face, a curve from the trough to the lip
        P Throw=P::ZeroVector;double Fly=0,Thick=0;          // what comes over: speed, for how long, how thick at its root
        P Back1,Back2,End;
        P Face(double Q)const;                               // 0 trough .. 1 lip
        P At(double U)const;                                 // 0..1 flat water in front, 1..2 the face, 2..3 under the lip, 3..4 on top of it, 4..5 the back
    };
    FCut Cut(double L)const;
    static constexpr double Front=11;                        // the sheet reaches this far forwards
    // On the face, in metres. High 0..1 as in the rules. Out points away from the water, Up along the face towards the lip.
    V Face(double L,double High,V* Out=nullptr,V* Up=nullptr)const;
    double Water(double L,double T,V* Out=nullptr)const;      // how high the water stands at a place, from above
    V Local(const V& LTZ)const{return V(LTZ.Y,LTZ.X*Side,LTZ.Z)*100.;}       // to the space of the component: X forwards, cm
    void Draw(UProceduralMeshComponent* Target,class UMaterialInterface* Paint)const;
};
}
