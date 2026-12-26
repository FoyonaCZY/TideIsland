#pragma once
#include "IslandBuildProps.h"
struct FTINation;

// What a town puts up for a few days: stage, stalls, beer tables, flags, barriers, arches. Everything stands on the point it is
// given, faces local -X like the buildings and only needs a Batch. IslandFair.cpp decides where it goes.
namespace Tide::Clay::Fair
{
using namespace Kit;
constexpr C Party[]={0xff6b5b,0xffc53d,0x12b5a6,0x3d8bff,0xff8fb8,0x8b6fe0};

// ---- Lettering in the font of the interface, see Scripts/Letters.py. Read from local -X, centred, the foot of the characters at At. ----
double TextWide(const TCHAR* Text,double Size);
void Letters(Batch& M,V At,const TCHAR* Text,double Size,double Deep,C Face0,C Side0);          // solid, the face shines after dark
void Print(Batch& M,V At,const TCHAR* Text,double Size,C K,ESurf Surf=ESurf::Paint);            // flat, on a board or a banner
void PrintDown(Batch& M,V Top,const TCHAR* Text,double Size,C K,ESurf Surf=ESurf::Paint);       // one below the other

// ---- Cloth and light ----
void Feather(Batch& M,V At,double Yaw,double High,C K,C K2,const TCHAR* Text=nullptr);         // beach flag on a bent pole
void Pennants(Batch& M,V A,V B,double Drop,int Count,int Seed=0);                              // small triangles on a string
void Bulbs(Batch& M,V A,V B,double Drop,int Count,C K=LampWarm);                               // light bulbs on a cable
void Pole(Batch& M,V At,double High,C K=White);                                                // weighted foot, for strings
void Banner(Batch& M,V At,double Yaw,double Wide,double High,double Foot,C K,C Rim,const TCHAR* Text,C Ink0=White); // between two posts, Foot above the ground
void PostFlags(Batch& M,double High,C K,C K2);                                                 // a pair of banners on a lamp post, post in the middle

// ---- Barriers and arches ----
void Barrier(Batch& M,V At,double Yaw);                                                          // steel crowd barrier, 210 wide
void Gate(Batch& M,V At,double Yaw,double Wide,double High,const TCHAR* Text,C K,C K2,bool Both=true); // truss gate with solid letters
void Balloons(Batch& M,V At,double Size,int Count,int Seed);                                   // a bunch on a weight

// ---- Trade ----
enum EStall : int {SellSkewers,SellTea,SellBeer,SellSquid,SellIce,SellMerch,SellRice,Stalls};
extern const TCHAR* StallNames[Stalls];
void Marquee(Batch& M,V At,double Yaw,V Size,C K,C K2);                                        // pop-up roof on four legs. Size: deep, wide, height of the eaves
void Stall(Batch& M,V At,double Yaw,int What,int Seed);                                        // 300 wide, 220 deep. Whoever sells stands at local X=+30
void BeerTruck(Batch& M,V At,double Yaw,bool Kegs);                                            // hatch to local -X, 360 long. Whoever sells stands at local X=+10, 34 above the ground
void LongTable(Batch& M,V At,double Yaw,int Seed,int Laid);                                    // with two benches, 250 long along Y. Laid 0 bare, 1 glasses, 2 a feast
void HighMug(Batch& M,V At,double Yaw,double Size);                                            // inflatable glass of beer, 320 high at size 1
void KegHeap(Batch& M,V At,double Yaw,int Count);
void Loo(Batch& M,V At,double Yaw,C K);                                                        // portable toilet
void LooSign(Batch& M,V At,double Yaw);
void Mat(Batch& M,V At,double Yaw,C K,C K2,int Seed);                                          // picnic blanket with a cool box
void Tent(Batch& M,V At,double Yaw,C K,C K2);                                                  // two crossed poles, a door to local -X, 230 x 200
void Stake(Batch& M,V At,C K=LampWarm);                                                        // small lamp beside a path
void BarrelTable(Batch& M,V At,int Seed);                                                      // people stand around it

// ---- Stage ----
void Truss(Batch& M,V A,V B,double Wide,C K=Alu);
void FlightCase(Batch& M,V At,double Yaw,V Size);
void StageFloor(Batch& M,double W,double D,double Up);                                         // boards on floats, +-W along Y, +-D along X, front at +X
void StageFrame(Batch& M,double W,double D,double Up,double High,double Share=1);              // towers, beams, lamps, speakers. Share: how much of it is up already
void StageGear(Batch& M,double W,double D,double Up);                                          // drums, keyboard, amplifiers, monitors, where the hands of EAct::Drum and Keys reach
constexpr double Riser=18;                                                                     // the drummer sits this much higher
void Gangway(Batch& M,V A,V B,double Wide);
void DeskTent(Batch& M,V At,double Yaw);                                                       // where the sound is mixed
void LampTower(Batch& M,V At,double Yaw,double High,const TCHAR* Text,C K);

// ---- The long weekend in May ----
void Arch(Batch& M,V At,double Yaw,double Wide,double High,const TCHAR* Text,C K,C K2);       // blown up, letters on top read from both sides
void Welcome(Batch& M,V At,double Yaw,const TCHAR* Text,double Size);                         // big letters to be photographed with
void HelpTent(Batch& M,V At,double Yaw);                                                       // maps and water, 300 wide. Whoever helps stands at local X=+10
void PickUp(Batch& M,V At,double Yaw,const TCHAR* Text,C K);                                   // sign on a post, for a stop or a car park
void Trough(Batch& M,C K,C Flower,C Flower2);                                                  // flowers along a kerb, 96 long along Y
void Horn(Batch& M,V At,FRotator Turn,double Size);                                            // megaphone, the grip at At
void Kite(Batch& M,V At,FRotator Turn,int Seed,double Time);
void BeachBall(Batch& M,V At,double R,FRotator Turn,int Seed);

// ---- The surfing contest, IslandFairSurf.cpp ----
constexpr double TierLow=26,TierUp=40,TierDeep=74,TierSeat=56,TierHigh=44,TierGap=84;          // the stand: first floor, step, depth of a row, seat behind its front edge and above its floor, aisle in the middle
void Stand(Batch& M,V At,double Yaw,double Wide,int Rows,double Share,C K,C K2);                // tiers of benches on scaffolding. At: middle of the front edge. Share: how much of it is up already
constexpr double TowerUp=236,BoardMid=150,BoardHigh=126;                                        // the judges' floor, the board below it
void JudgeTower(Batch& M,V At,double Yaw,double Share,double Side,C K);                         // looks to local -X. Side +-1: the board hangs on that side of Y
void Scores(Batch& M,V At,double Yaw,double Side,const C (&Dye)[4],const int (&No)[4],const double (&Score)[4],int Now0,double Time);
void BoardRack(Batch& M,V At,double Yaw,int Count,int Seed);
void WaxTent(Batch& M,V At,double Yaw,int Seed);                                                // 340 wide. Whoever waxes stands at local X=-96, Y=-46
constexpr double PodiumStep=104;
void Podium(Batch& M,V At,double Yaw,double Share,C K);                                         // second, first and third from the left, 72, 42 and 28 high
void LongLens(Batch& M,V At,double Yaw,double Pitch);                                           // camera on three legs, looks along local -X
void AirHorn(Batch& M,V At,double Yaw);
void Trophy(Batch& M,V At,double Size,C K);
void LogFire(Batch& M,V At);
void Flames(Batch& M,V At,double Time,double Size,bool Calm);
void FlatArch(Batch& M,V At,double Yaw,double Wide,C K,C K2);                                   // an inflatable without air, with its fan

// ---- The run around the island, IslandFairRun.cpp ----
void TimingMat(Batch& M,V At,double Yaw,double Wide);                                           // across the road, which runs along local X
constexpr double ClockUp=196;
void RaceClock(Batch& M,V At,double Yaw);
void Watch(Batch& M,V At,double Yaw,double Seconds,C K);                                        // its numbers
void RoadArrow(Batch& M);
void TurnBoard(Batch& M,V At,double Yaw,int Way,C K);                                           // Way +-1: to the right, to the left
void WaterTable(Batch& M,V At,double Yaw,int Seed);                                             // 270 long, the road at local -X
void SpentCups(Batch& M);
void MedalRack(Batch& M,V At,double Yaw);
void BigMedal(Batch& M,V At,double Yaw);                                                        // 330 high, to be photographed with
void BagDrop(Batch& M,V At,double Yaw,int Seed);                                                // 320 wide. Whoever helps stands at local X=-34
void AidTent(Batch& M,V At,double Yaw);                                                         // 310 wide, a stretcher, a stool at local X=-72, Y=104

// ---- National Day, IslandFairNation.cpp ----
void RoundBed(Batch& M,V At,double R,int Seed);                                                 // rings of flowers, a basket in the middle
void IceCart(Batch& M,V At,double Yaw,C K,int Seed);                                            // whoever sells stands at local X=+66
void DoorFlag(Batch& M,double High);
void Bunting(Batch& M,V A,V B,double Drop,int Count,C K,C K2);                                  // small flags in two colours on a line over the street
void Suitcases(Batch& M,V At,double Yaw,int Count,int Seed);
void FlightMat(Batch& M,V At,double Yaw);                                                       // 320 x 320

// ---- The canoe race, IslandFairCanoe.cpp ----
constexpr double CanoeSeat0=-226,CanoeSeat=84,CanoeFloor=14;                                    // local X of the first of six seats, from one to the next, and the floor above the water
void RaceCanoe(Batch& M,const FTINation& N,int No,int Bow,bool Ours);                           // bow at local -X, water at Z=0, the float at +Y
void CanoePaddle(Batch& M);                                                                     // grip at the origin, blade 118 below it, flat side to X
void DrumRaft(Batch& M,C K,C K2);                                                               // two drummers stand at local (30,+-86)
void RaceBuoy(Batch& M,C K);                                                                    // as high as somebody standing, for the ends of the line
void LaneBuoy(Batch& M,C K);
void PaddleRack(Batch& M,V At,double Yaw,int Count);

// ---- The day before and the day after ----
void Crates(Batch& M,V At,double Yaw,int Seed);
void Folded(Batch& M,V At,double Yaw,int Count);                                               // tables and benches in a pile
void Bags(Batch& M,V At,int Count,int Seed);                                                   // rubbish, tied up
}
