#pragma once
#include "IslandInside.h"
#include "IslandInsideKit.h"
#include "IslandStage.h"

// What the crowd and the open rooms tell each other. The rooms know where one can stand, sit and queue, the stage knows who is there.
namespace Tide::Inside
{
const FRoom* RoomOf(int Place);                                  // null while its roof is on
uint32 Stamp(int Place);                                         // 0 while its roof is on, another number whenever something in the room moves
double Openness(int Place);
#if TIDE_TOOLS
bool Stagehand(AIslandCaptain& P,FName Id,int A,int B);          // review commands
#endif
void Listen(AIslandCaptain& P);                                  // what was sold in the open room since the last frame
int NextSale(int Place);                                         // the product of the next sale nobody has seen handed over yet, -1 none
void HandOver(ACoastalScene& Scene,int Place,int Product);       // it goes across the counter now, and the money the other way
void HandsBusy(Clay::Batch& M,const FRoom& R,double Dt);         // draws what is on its way. The frame of the batch is the lot
void Huff(ACoastalScene& Scene,const FVector2D& At);             // somebody has waited long enough
void Breathe(ACoastalScene& Scene,const FRoom& R,const FTransform& Root,double Time,double Step);   // steam from whatever is hot
void Tuck(AIslandCaptain& P,Clay::Batch& M,const FRoom& R,double Time);                              // who stays the night lies in the beds
void Whoosh(ACoastalScene& Scene,const V& At,bool Up);           // the sound of a roof that comes off, or lands
}
