#pragma once
#include "IslandBuildKit.h"

// Modern street furniture, machines, goods and vehicles, plus the giant shop signs.
// All stand on the point they are given, face local -X, and only need a Batch.
namespace Tide::Clay::Kit
{
// ---- Joinery, IslandBuildParts.cpp ----
void Sew(Batch& M,int A,int B,int D,int E);                                                    // joins four vertices that exist, facing the way their normals look
// Raised panel with round corners on any quad. In: margin to its edges, From..Up: how far it stands out, Shine: one normal for the whole face, Out: which way it looks
void Plaque(Batch& M,V A,V B,V D,V E,double Round,double In,double From,double Up,double Bevel,C K,const V* Shine=nullptr,V Out=V::ZeroVector);
void Plaque(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Round,double From,double Up,double Bevel,C K);
void Seam(Batch& M,TArrayView<const V> Path,V Out,double Wide,C K);                            // a dark line where two sheets meet, a painted line, a strip
inline void Seam(Batch& M,std::initializer_list<V> Path,V Out,double Wide,C K){Seam(M,MakeArrayView(Path.begin(),int32(Path.size())),Out,Wide,K);}
struct FTier {double X0,X1,Y0,Y1,Round,Z;C K;};
void Stack(Batch& M,TArrayView<const FTier> Tiers,bool Floor=false,int Least=2);                // Lathe for things with a rounded rectangle as their plan. Repeat a tier for a crease
inline void Stack(Batch& M,std::initializer_list<FTier> T,bool Floor=false,int Least=2){Stack(M,MakeArrayView(T.begin(),int32(T.size())),Floor,Least);}
void Flange(Batch& M,V At,double R,double Pole,C K,int Bolts=4);                                // foot plate of a post with collar and nuts
void Screws(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,double R=1.1,C K=Steel);   // four heads in the corners
void Louvres(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,int Count,C K,C Dark0=0x1f262b);
// Cloth: a sheet with two faces and an edge, given as a surface. S runs down, U across. Out is the side that is lit as the front.
void Sheet(Batch& M,int Rows,int Cuts,TFunctionRef<V(double S,double U)> On,TFunctionRef<C(double S,double U)> Dye,V Out,double Thick=.8,double SwayTop=0,double SwayLow=0);
void Hinge(Batch& M,V At,double High=7,C K=Steel);
void Padlock(Batch& M,const FFace& F,double A,double Z,double D);
// ---- Working lots, IslandBuildYard.cpp ----
void YardFloor(FSite& S,double X0,double X1,double Y0,double Y1,C K,ESurf Surf=ESurf::Concrete); // Pad() with bays, joints, edge stones, a gully and stains
void Platform(Batch& M,V Lo,V Hi,double Round,C K,double Tile=120,C Edge=0);                   // raised slab with a lip and joints: quays, loading floors, foundations
void Cabinet(Batch& M,V Lo,V Hi,int Dir,C K,int Doors,int Icon=0,C Mark=Yellow);               // steel cabinet, doors on side Dir
void Canopy(Batch& M,V Lo,V Hi,double Round,C Edge,C Line);                                    // flat roof on posts, lamps underneath
void LadderUp(Batch& M,V Foot,V Top,V Out,C K=Yellow,bool Hoops=true);                         // Out points away from the wall
void Patch(FSite& S,V At,double Long,double Wide,C K,int Salt);                                 // sand or earth that thins out towards the lawn
void Bale(Batch& M,V At,double Yaw,V Size,C K,int Seed);                                       // pressed rubbish in its wires
void Ripples(Batch& M,V Lo,V Hi,int Count,C K,int Seed);                                       // arcs of light on still water
void Moored(Batch& M,V At,C K);                                                                // bollard with a coil of rope beside it
void Tyre(Batch& M,V At,V Out,double R);                                                       // old tyre on two chains, against a quay
void RoofSheet(Batch& M,double X0,double X1,double Y0,double Y1,TFunctionRef<double(double,double)> High,double Thick,C Edge); // seams, rolled edge and purlins of a curved roof
void Panelled(Batch& M,V Lo,V Hi,double Round,C K,double Step=60,C Band=0);                    // sheet steel housing: joints, flanged lid, bolts
void RoadGate(Batch& M,V At,double Side0,double Long,bool Open);                               // post with a boom along Y
void Suitcase(Batch& M,V At,double Yaw,double High,C K);
void BoxGear(Batch& M,double Long,double Wide,double High,C K,double End);                     // frame, castings and doors of a container
// ---- Plants ----
enum EPlant : int {Shrub,Blades,Bloom,Palm,Reeds};
void Plant(Batch& M,V At,double Size,int Kind,int Seed,C Flower=Coral);
void Planter(Batch& M,V At,V Size,double Yaw,C K,int Kind,int Seed,C Flower=Coral);           // trough: Size is long, wide, high
void PotPlant(Batch& M,V At,double Size,C K,int Kind,int Seed);
// ---- Street ----
void LitterBin(Batch& M,V At,double Yaw,C K);
void SortBins(Batch& M,V At,double Yaw,int Count);
void Bollard(Batch& M,V At,C K=Ink);
void BenchSeat(Batch& M,V At,double Yaw,C Seat,C Frame=Ink);
void ABoard(Batch& M,V At,double Yaw,C K,int Icon);
void QueueRail(Batch& M,TArrayView<const V> Path,C Belt);
void Parasol(Batch& M,V At,double R,double High,C K,C K2,double Tilt=0);
// ---- Seats and tables ----
void CafeTable(Batch& M,V At,C Top,int Cups=2);
void CafeChair(Batch& M,V At,double Yaw,C K);
void HighTable(Batch& M,V At,C Top);
void BarStool(Batch& M,V At,C K);
void PlasticStool(Batch& M,V At,C K);
void RoundTable(Batch& M,V At,double R,C Cloth,int Dishes,int Seed);
void TableSet(Batch& M,V At,double Yaw,C Top,C Seats,int Chairs,int Cups=2);                  // table with chairs around it
void Lounger(Batch& M,V At,double Yaw,C K,C Frame=White);
// ---- Machines ----
void VendingMachine(Batch& M,V At,double Yaw,C K,int Seed);
void IceFreezer(Batch& M,V At,double Yaw,C K);
void LiveTank(Batch& M,V At,double Yaw,V Size,int Tiers,int Seed);                            // stacked seafood tanks, lit water
void Grill(Batch& M,V At,double Yaw,double Long,int Seed);
void Hood(Batch& M,V At,V Size,double Flue);
void Register(Batch& M,V At,double Yaw);
void CoffeeMachine(Batch& M,V At,double Yaw);
void Counter(Batch& M,V Lo,V Hi,C Front,C Top);
// ---- Goods ----
void Goods(Batch& M,const FFace& F,double A0,double A1,double Z,double D,int Seed,double Size=1);
void Gondola(Batch& M,V At,double Yaw,double Long,int Rows,int Seed);                         // shop shelf, stocked on both sides from four rows up
void WallShelf(Batch& M,const FFace& F,double A0,double A1,double Z0,int Rows,double Step,int Seed,double Size=1,C K=White);
void ChillerWall(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,int Seed);
void Loaves(Batch& M,V At,double Yaw,double Long,int Count,int Kind,int Seed);                // 0 buns, 1 baguettes, 2 croissants, 3 cakes
void PlasticCrate(Batch& M,V At,double Yaw,C K,C Fill,int Seed);
void Carton(Batch& M,V At,V Size,double Yaw,C K=0xcf9f66);
void Pallet(Batch& M,V At,double Yaw);
void GasBottle(Batch& M,V At,C K=0x5fa7b8);
void Bucket(Batch& M,V At,C K,double Size=1);
void Plush(Batch& M,V At,double Yaw,double Size,C K);                                         // toy bear
void CardRack(Batch& M,V At,double Yaw,int Seed);
void Cat(Batch& M,V At,double Yaw,C K,bool Asleep);
void BeanBag(Batch& M,V At,double Yaw,C K);
// ---- Vehicles ----
void Wheel(Batch& M,V At,double R,double W,C Hub=Alu);                                        // axle along Y
void Scooter(Batch& M,V At,double Yaw,C K,C Box=0);                                           // delivery box when Box is set
void EBike(Batch& M,V At,double Yaw,C K);
// IslandBuildVehicles.cpp. All point at local -X.
void Car(Batch& M,V At,double Yaw,C K,int Type=0);                                            // 0 hatchback, 1 open beach buggy
void Van(Batch& M,V At,double Yaw,C K,C Stripe,int Icon=0,bool Camper=false);
void Truck(Batch& M,V At,double Yaw,C Cab,C Load,int Type=0,int Icon=0);                      // 0 box, 1 refuse, 2 chiller
void Forklift(Batch& M,V At,double Yaw,C K,bool Loaded=true);
void Tractor(Batch& M,V At,double Yaw,C K);
void Excavator(Batch& M,V At,double Yaw,double Swing,double Dip,double Size,C K);             // Dip 0..1 lifts arm and bucket
void PoliceCar(Batch& M,V At,double Yaw);
void Ambulance(Batch& M,V At,double Yaw);
void FireEngine(Batch& M,V At,double Yaw,double Up=0);                                        // Up: how far the ladder is raised, degrees
void SpeedBoat(Batch& M,V At,double Yaw,double Size,C K,C Trim);
// ---- Lived in ----
void Garment(Batch& M,V Top,int Kind,C K,double Yaw=0,double Size=1);                         // 0 T-shirt, 1 trousers, 2 towel, 3 swimsuit
void Laundry(Batch& M,V A,V B,double High,int Seed);
void Mailbox(Batch& M,V At,double Yaw,C K);
void SurfBoard(Batch& M,V Foot,double Long,FRotator Lean,C K,C Stripe);
void BalconyLife(FSite& S,double W,double D,int Seed);                                        // fills a balcony whose floor is the frame's Z=0, wall at X=D
void Mannequin(Batch& M,V At,double Yaw,C Top,C Low);
void SewingTable(Batch& M,V At,double Yaw,C Cloth);
void ClothRail(Batch& M,V At,double Yaw,double Long,int Seed);
void FabricRolls(Batch& M,V At,double Yaw,int Count,int Seed);
void Vat(Batch& M,V At,double R,double High);
void CheeseWheel(Batch& M,V At,double R,double High,C K);
void MilkCan(Batch& M,V At,double Size=1);
void Sack(Batch& M,V At,double Yaw,double Size,C Band);
void PalletStack(Batch& M,V At,double Yaw,int Layers,int What,int Seed);                      // 0 cartons, 1 flour sacks, 2 tins
void PlankStack(Batch& M,V At,double Yaw,double Long,int Rows,int Seed);
void Workbench(Batch& M,V At,double Yaw,int Seed);
void BeeHive(Batch& M,V At,double Yaw,int Boxes,C K,C Lid);
void HayBale(Batch& M,V At,double Yaw,double Size=1);                                         // round bale in white film or straw
void EggTrays(Batch& M,V At,double Yaw,int Layers);
void FeedBin(Batch& M,V At,double R,double High,C Band);
void Drone(Batch& M,V At,double Yaw,double Time,C K);
void Pool(Batch& M,V Lo,V Hi,double Round,C Rim=White);                                       // lit water inside a rim, Lo.Z ground to Hi.Z rim
void RubberRing(Batch& M,V At,double R,double Tube,C K,C K2,FRotator Turn=FRotator::ZeroRotator);
void DomeTent(Batch& M,V At,double Yaw,double R,C K,C K2);
void CampChair(Batch& M,V At,double Yaw,C K);
void FireBowl(FSite& S,V At);
void LifeguardTower(FSite& S,V At,double Yaw);
void Hedge(Batch& M,V A,V B,double High,double Thick,int Seed);
void Charger(Batch& M,V At,double Yaw,C K);
// ---- Giant 3D signs, roughly 200 high at Size 1 ----
void GiantTea(Batch& M,V At,double Size,double Yaw,C Lid,C Straw);
void GiantCroissant(Batch& M,V At,double Size,double Yaw);
void GiantCoffee(Batch& M,V At,double Size,double Yaw,C Cup,C Band);
void GiantCrab(Batch& M,V At,double Size,double Yaw,C K);
void GiantFish(Batch& M,V At,double Size,double Yaw,C K,C Belly);
void GiantBow(Batch& M,V At,double Size,double Yaw,C K);
void GiantSkewer(Batch& M,V At,double Size,double Yaw);
void GiantBasket(Batch& M,V At,double Size,double Yaw,C K);
void GiantKey(Batch& M,V At,double Size,double Yaw,C K,C Tag);
void GiantStar(Batch& M,V At,double Size,double Yaw,C K);
void GiantWhale(Batch& M,V At,double Size,double Yaw,C K);
void GiantWave(Batch& M,V At,double Size,double Yaw,C K,C Deep);
void GiantPopcorn(Batch& M,V At,double Size,double Yaw);
void WheatEar(Batch& M,V Foot,V Top,double Size,C K);
void GiantFlour(Batch& M,V At,double Size,double Yaw);
void GiantCheese(Batch& M,V At,double Size,double Yaw);
void GiantShirt(Batch& M,V At,double Size,double Yaw,C K,C Print);
void GiantTin(Batch& M,V At,double Size,double Yaw,C Label);
void GiantMilk(Batch& M,V At,double Size,double Yaw);
void GiantEgg(Batch& M,V At,double Size,double Yaw);
void GiantHoney(Batch& M,V At,double Size,double Yaw);
void GiantBerries(Batch& M,V At,double Size,double Yaw);
void GiantAnchor(Batch& M,V At,double Size,double Yaw,C K);
void GiantCrop(Batch& M,V At,double Size,double Yaw,int Crop);                                 // wheat, carrot, tomato, cotton, pumpkin, melon
void SawBlade(Batch& M,V At,double R,double Angle);                                           // disc in the YZ plane, for Moving()
void SignPosts(Batch& M,V A,V B,double High,C K=Steel);                                       // braced frame that carries a roof sign
}
