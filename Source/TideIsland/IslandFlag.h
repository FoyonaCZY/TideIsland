#pragma once
#include "IslandBuildKit.h"
#include "IslandNation.h"

// Everything that shows a flag draws it from here: the interface, cloth on a pole, a stamp on a wall, a stripe on a ship.
// A flag is a short list of coloured shapes, X from 0 at the hoist to Aspect at the fly, Y from 0 at the top to 1 at the bottom.
class AHarborHUD;
namespace Tide
{
struct FFlagPiece
{
    enum EForm : uint8 {Convex,Fan,Strip} Form=Convex;          // Fan: every point sees Core. Strip: first half runs along one side, the rest back along the other
    TArray<FVector2D,TInlineAllocator<24>> Edge;FVector2D Core=FVector2D::ZeroVector;uint32 Paint=0;int Layer=0;
};
const TArray<FFlagPiece>& FlagPieces(const FTINation& N,double Aspect=1.5,int Detail=1);   // 0 small cloth far away, 1 a big one, 2 round edges stay round when the flag fills the screen
FTINation ForeignFlag(int Country);                             // order of ECountry
FTINation DefaultFlag();                                        // the country as it comes out of the box
extern const TCHAR* FlagPatternNames[FlagPatterns];
extern const TCHAR* FlagEmblemNames[FlagEmblems];
}
namespace Harbor
{
// Sharp at any size. Wave: 0 lies flat, 1 blows on a pole. X, Y: upper corner at the hoist.
void DrawFlag(AHarborHUD& UI,double X,double Y,double W,double H,const FTINation& N,double Wave=0);
}
namespace Tide::Clay::Kit
{
// The flag the buildings fly. The scene tells the kit once a frame, true when it is another one than before.
bool Hoist(const FTINation& N);
const FTINation& Flying();
uint32 FlagStamp();                                             // changes with the flag, for whoever bakes it into something

// Cloth from the hoist at Top along local +Y. Time below zero: baked, folds stand still and the wind of the material moves it.
void Banner(Batch& M,V Top,double Wide,double High,const FTINation& N,double Time);
// Flat on a wall, a hull or a tail plane. A, Z: middle of the picture, D: how far it stands off.
void FlagPlate(Batch& M,const FFace& F,double A,double Z,double Wide,double High,double D,const FTINation& N,bool Mirror=false);
// Onto any surface: At maps a point of the flag (X 0..1 from the hoist, Y 0..1 down) and a small distance off the surface to space.
void PaintFlag(Batch& M,const FTINation& N,double Aspect,int Strips,TFunctionRef<V(P At,double Off)> At,bool Both=false,double Step=.35,int Detail=1);
// Pole with a base and a ball. Returns the point where the cloth begins, ready for Banner.
V FlagMast(Batch& M,V At,double High,double Thick=1);
// Which way the cloth blows from a pole on this lot, as local yaw: across the screen, and never over the edge of the lot.
double Lee(const FSite& S,V At,double Wide);
void Fly(FSite& S,V At,double High,double Wide,const FTINation& N);                     // a whole pole with baked cloth
void FlyMoving(FSite& S,V At,double High,double Wide,const FTINation& N,double Time);  // only the cloth of a pole like that, for Moving()
}
