#pragma once
#include "IslandBuildings.h"
#include "IslandFlag.h"
#include "IslandFlora.h"

// What the public buildings share: blocks of several storeys, glass domes, landing pads, trees, and the parts they are known by.
namespace Tide::Clay::Kit
{
// Small things far from the eye are turned with fewer corners while this lives.
struct FCoarse {Batch& M;int Old;FCoarse(Batch& B):M(B),Old(B.Detail){B.Detail=0;}~FCoarse(){M.Detail=Old;}};
constexpr C Navy=0x24476f,Bronze=0xb07a45,Gold=0xffc64a,StoneWarm=0xe6dccb,Slate=0x3f4b55,Turf=0x5fb352;
struct FBlock
{
    V Lo,Hi;int Floors=2;double First=130,High=112;             // Hi.Z does not matter, the floors make the height
    EWall Skin=EWall::Render,Skin2=EWall::Render;C Wall=White,Wall2=White,Frame=Ink;
    int Across=4,Deep=3,Rear=3;EHole Kind=EHole::Window;double Share=.64,Sill=34,Tall=60;
    double Round=7,Over=8;int Skip=0;C Belt=0,Rim=0,Deck=0xccd3d4;
    double Band=0;C BandPaint=0;
    bool Own=false;FHoles Ground;                               // Own: the ground floor front has these openings instead of the row above
    bool Roofed=true;
};
double Rise(FSite& S,const FBlock& Q);                          // raises it, closes the roof, returns the height of the roof deck
void SlabRoof(FSite& S,V Lo,V Hi,double Out,double Thick,double Round,C Edge,C Top);           // flat roof that stands out over its walls, lit from below
void GlassDome(FSite& S,V At,double R,double High,int Ribs,C Rim);
void HeliPad(FSite& S,V At,double R,double High);
void Helicopter(Batch& M,V At,double Yaw,C K,C Stripe,double Blades=0);
void Trees(FSite& S);                                           // those of Flora::LotTrees, for pictures. In town the meadow plants them
void Tree(FSite& S,V At,double Size,Flora::ESpecies What,int Shape=0,int Lod=2);
void Trough(Batch& M,V At,double Long,double Yaw,C K,int Seed,C Flower=0);   // planter with a clipped hedge, a fifth of what Planter costs
void LampPost(FSite& S,V At,double High,double Yaw,C K=White);
void NoticeBoard(Batch& M,V At,double Yaw,C K,int Seed);
void Kiosk(Batch& M,V At,double Yaw,C K,int Icon);              // small upright sign with a lit picture
void PicketFence(Batch& M,V A,V B,double High,C K);
// Signs of the state.
void GiantCap(Batch& M,V At,double Size,double Yaw,C K,C Tassel);
void GiantHelmet(Batch& M,V At,double Size,double Yaw,C K,C Crest);
void GiantSiren(Batch& M,V At,double Size,C K,double Time=-1);  // Time from Moving: only the light that goes round
void GiantCoin(Batch& M,V At,double Size,double Yaw,C K,C Rim);
void GiantPig(Batch& M,V At,double Size,double Yaw,C K);
void GiantStamp(Batch& M,V At,double Size,double Yaw,C Rim,const FTINation& N);
void GiantBall(Batch& M,V At,double Size,double Yaw,C K);       // for rugby
}
