#pragma once
#include "CoreMinimal.h"
#include "IslandClay.h"
#include "IslandFlora.h"
#include "IslandFx.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMesh;
struct FTIPlace;
extern int32 GTideFx;

namespace Tide {struct FSim;struct FTideEvent;}
// Effects. Whatever happens is thrown into pools of instances that run by themselves on the graphics card, so a
// particle costs one write when it is born and nothing afterwards.
//   IslandFx.cpp         pools, thrown things, answers to events
//   IslandFxShops.cpp    what goes on all the time: steam, smoke, bubbles, cinema, festivals, rubbish, power cuts
//   IslandFxWeather.cpp  rain, drips, showers and what they leave, gale, typhoon and its eye, blossom and falling leaves
//   IslandFxLife.cpp     gulls, sparrows, crabs, chickens, cows, the cat
//   IslandFxPlan.cpp     the building in the player's hand and the frame around a picked one
//   IslandFxAlarms.cpp   houses on fire and what is left of them, police, ambulance and fogger, fireworks and crowds for good news
//   IslandFxTide.cpp     the king tide in the streets, the colour of the reef
namespace Tide::Fx
{
// Pictures of the soft sprites, numbers as in Scripts/Materials/fx.py.
enum ELook : int {Puff,Steam,Ring,Glow,Spark,Twinkle,Star,Drop,Bubble,Note,Heart,Smell,Grump,Splash,Gust,Streak,Blaze,Fly,Firefly,Dab,Spotlight,Foam,Veil,Arc,Bank,Flame,Mirror,Bow};
// How a sprite stands and moves: rolls towards the lens, points along its path, lies on the ground, pops up like an icon, stands over the whole picture, and so on.
enum EWay : int {Loose=0,Along=32,Flat=64,Icon=96,Rainfall=128,Arch=160,Wander=192,Drip=224,Rim=256};
// Small solid things and the way they move.
enum class EBit : uint8 {Paper,Petal,Leaf,Coin,Clod,Chip,Parcel,Grain,Carrot,Tomato,Cotton,Pumpkin,Melon,Fish,Log,Stone,Berry,Shell,Balloon,Butterfly,Bag,Twig,Board,Count};
enum EToss : int {Flutter,Bounce,Leap,ToPlayer,Hover,Storm,Tumble,Flit};
constexpr int Floats=24;
struct FMote                    // instance data, in the order the shader reads it
{
    float Birth=0,Life=1,Look=0,Tint=float(0xffffff);
    FVector3f Speed=FVector3f::ZeroVector;float Drag=0;
    float Weight=0,From=10,To=10,Spin=0;      // Weight pulls down in cm/s², sizes are radii in cm (solids: a factor)
    float Floor=-1.e6f,Wind=0,Tint2=0,Seed=0;
    float Until=0,Spread=0,Sway=0,Power=1;    // Until: absolute time, keeps starting over until then
    float Rest=0,Aspect=1,SpareA=0,SpareB=0;  // Rest is worked out by Throw. SpareA: share of a round in which nothing shows
    FVector Path(double T)const;              // where it is T seconds after its start, relative to the start, without wind
};
static_assert(sizeof(FMote)==Floats*sizeof(float));
enum EShell : int {Peony,Halo,Willow,Posy,Palms,HeartShell,FishShell,Crown,Shells};      // a ball with a second colour inside, a ring, gold rain, small flowers, ...
enum EScar : int {Whole,Alight,Ablaze,Soaking,Sooty,Ashes};                              // what a fire has done to a house. Soaking: just put out, Ashes: nothing is left
double TideRise(const FSim& G,double Minute);  // cm that a king tide stands above the usual sea at this minute of the day
double SeaRise(const FSim& G,double Minute);   // the part of it that the open sea shows
struct FBill {FVector At;uint32 Tint;float Power,Range,Pool;double Start,Life;};       // a flash of light on the surroundings
void Model(Clay::Batch& M,EBit Kind);        // geometry of a small solid
Clay::C BrandOf(const FTIPlace& Place);      // the colour a building is known by
Clay::C Festive(int I);                      // bright party colours in turn
EBit BitOf(int Item);                        // what a good looks like when it flies through the air
void Beast(Clay::Batch& M,int Type);         // a hen (3), a white cow (0) or a brown one (1) that stands still, in the frame of the batch
}

UCLASS()
class TIDEISLAND_API UIslandFx : public UObject
{
    GENERATED_BODY()
public:
    static UIslandFx* Start(ACoastalScene& Scene);
    void Before(AIslandCaptain& Captain);                    // before the town is drawn again: keeps the house that is about to go
    void Tick(AIslandCaptain& Captain,double Dt);            // every frame, before the lamps
    void Shed();                                             // at the pace of the lamps: the light effects throw
    void Clear();                                            // new island, new game, loaded game
    void Strike(bool Real=false);                            // lightning, now. Real: the bolt itself comes down in the picture
    double Gusting()const{return Blowing;}                   // what a gust does to the wind just now, 1 = nothing. Trees, sea, awnings and sound ask
    FVector2D Way()const{return Blows;}                      // where the wind goes. A storm turns it across the picture, so that rain, trees, smoke and sea agree
    double Gloom()const{return Fury*.17+(Fury<.1?Wall*.07:0.);} // darker corners in a typhoon, a little in its eye
    FRotator Tremble()const;                                 // how the camera shivers in a typhoon, a pixel or two
    void Tempt();                                            // the next gull goes for somebody's snack, now
    void Hop();                                              // a fish jumps, now
    // Animals that somebody else directs, each for this picture only: the opening film
    void Gull(const FVector& At,const FRotator& Lie,double Beat,double Force); // on the wing. Beat: phase of the wings, Force 0 glides
    void Cat(const FVector& At,double Heads,double Gait);     // walks. Gait: radians, 9.6 a second at 52 cm
    int GullCount=-1;                                         // the opening film says how many gulls there are, -1 as always
    double Clock()const;
    double Zoom()const{return Closeness;}                    // 1 in the normal play view, less up close
    bool Calm=false;                                         // the player asked for less motion

    // Throwing things
    void Throw(Tide::Fx::FMote M,const FVector& At,double Delay=0);                              // a sprite
    void Throw(Tide::Fx::EBit Kind,Tide::Fx::FMote M,const FVector& At,double Delay=0);          // a solid
    void Light(const FVector& At,uint32 Tint,double Life,float Power=1,float Range=900,float Pool=600,double Delay=0);
    void Dust(const FVector& At,double Radius,int Count,double Size,uint32 Tint=0xd3bd92,double Delay=0,double Speed=150);
    void Shock(const FVector& At,double Radius,uint32 Tint,double Life=.55,double Delay=0,double Power=.8);
    void Confetti(const FVector& At,int Count,uint32 Brand,double Power=420,double Wide=.55,double Delay=0);
    void Sparkle(const FVector& At,double Radius,int Count,uint32 Tint=0xffe28a,double Size=16,double Delay=0,double Life=.8);
    void Icons(Tide::Fx::ELook Look,const FVector& At,int Count,uint32 Tint,uint32 Rim,double Size,double Life=1.6,double Rise=46,double Wide=60,double Delay=0);
    void Firework(const FVector& From,double High,uint32 Tint,int Type,double Delay=0,double Size=1); // shapes: see EShell
    void Reflect(const FVector& At,double Wide,uint32 Tint,double Life,double Delay=0,double Power=1); // the image of a light on the sea
    void Coins(const FVector& From,const FVector& Way,int Count,double Delay=0);

    // A house and its fire. The scene asks when it draws the house, see CoastalScene.cpp
    int Scar(const Tide::FSim& G,const FTIPlace& Place)const;                // Tide::Fx::EScar
    void Char(Tide::Clay::Batch& House,const FTIPlace& Place,int Scar);      // blackens finished geometry and remembers its windows
    void Ruin(Tide::Clay::Batch& M,const FTIPlace& Place)const;              // instead of the house
    void Troupe(AIslandCaptain& Captain,double Time);                        // fire crew, police, neighbours, the crowd after an election. Every frame, before the crowd is drawn
    // Places
    double Top(FVector2D World)const;                        // the highest surface at a point: roof, awning or ground
    const FTIPlace* Lot(const Tide::FSim& G,int Id)const;
    FVector Front(const FTIPlace& Place,double Out=205,double Up=0)const;   // a point before the door
    FVector Middle(const FTIPlace& Place,double Up=0)const;
    double Tall(const FTIPlace& Place)const;                 // roof height above the lot
    bool Seen(const FVector& At,double Margin=1.15)const;    // roughly inside the picture
    FVector2D Screen(const FVector& At)const;                // where in the picture: -1..1 to the right and up

    // Steady things that go on until nobody asks for them any more. Ask in every survey.
    bool Steady(uint32 Key);                                 // false the first time: then set it up with Keep
    void Keep(Tide::Fx::FMote M,const FVector& At,double Phase=0);
    void Keep(Tide::Fx::EBit Kind,Tide::Fx::FMote M,const FVector& At,double Phase=0);

    // The building in the player's hand, the lot under it and the frame around a picked one.
    void Plan(AIslandCaptain& Captain,double Dt);

    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Air;    // sprites
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Bits;   // solids
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Fur;    // animals
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Wet;    // rain and storm leaves have their own wind
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Blown;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Movie;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Shaft;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Plate;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Props;  // the few things that are drawn afresh: the ribbon
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Screens;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wrecks;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ghost;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ground;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Stain;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Bolt;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Skin;   // water in the streets
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkinPaint;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Guards;   // fire engines beside the runway
    float Grid=1;                                            // 1 = the lights burn, less while the power is short, next to nothing when the line is down
    float Flood=0;                                           // how much water runs down the streets
    void Cost(int Layer,double Ms){Spent[Layer]+=Ms;}

private:
    friend struct FFxLife;
    struct FGuest {int Kind;FVector At;FRotator Lie;double Size;float Joint[7];};
    TArray<FGuest> Guests;
    ACoastalScene* Scene()const;
    struct FPool {int Part=-1,Next=0,Live=0;double Until=0;TArray<double> Ends;TArray<int> Free;bool Shown=false,Loops=false;};
    struct FRun {TArray<TPair<int,int>> Slots;double Life=1;bool Wanted=true;double Ended=-1;};
    struct FPop {int Id=0;double Start=0;int Kind=0;FVector From=FVector::ZeroVector;};
    struct FWreck {double Start=0;FVector At=FVector::ZeroVector;int Kind=0;};
    struct FRibbon {int Id=0;double Start=0;uint32 Tint=0;};
    struct FRoof {int Key=0;FVector2D Low=FVector2D::ZeroVector,Step=FVector2D(25,25);TArray<float> Z;float Peak=0;};
    struct FSale {double Next=0;int Yuan=0;};
    struct FPlan {FVector At=FVector::ZeroVector,Speed=FVector::ZeroVector;double Yaw=0,Spin=0,Shake=-9,Shown=0,Red=0;uint32 Key=0;FIntPoint Cell=FIntPoint(-99,-99);int Turn=0,Alert=0;bool Live=false;};
    int MakePart(UStaticMesh* Mesh,int Capacity,bool Shadow);
    UStaticMesh* Solidify(const Tide::Clay::Batch& B,UMaterialInterface* Material,double Reach,const TArray<TArray<FVector2f>>* Extra=nullptr);
    void Write(int Pool,int Slot,const Tide::Fx::FMote& M,const FVector& At);
    int Take(int Pool,double Ends);
    void Settle(int Pool);
    void Play(AIslandCaptain& Captain,const Tide::FTideEvent& E);
    void Bounce(AIslandCaptain& Captain);
    void Ribbons(AIslandCaptain& Captain,Tide::Clay::Batch& M);
    void Watch(AIslandCaptain& Captain);                     // events since the last frame
    void Arch(AIslandCaptain& Captain);                      // the island run: paper for whoever comes through, a wave from every door that got its parcel
    void Survey(AIslandCaptain& Captain);                    // twice a second: which steady things go on
    void Shops(AIslandCaptain& Captain);
    void Festival(AIslandCaptain& Captain,double Dt);
    void Cinema(AIslandCaptain& Captain);
    void Weather(AIslandCaptain& Captain,double Dt);
    void Trees(AIslandCaptain& Captain);
    void Nature(AIslandCaptain& Captain);
    void FillSky();
    void Gusts(AIslandCaptain& Captain,double Dt);           // when the storm leans in and when it draws breath
    void Tempest(AIslandCaptain& Captain,double Dt);         // curtains of rain, spray, lightning
    void Lull(AIslandCaptain& Captain);                      // the quiet in the eye
    void Steaming(double Much);                              // warm asphalt after rain
    void Debris(int Count);                                  // what nobody tied down
    void Fork(const FVector& Foot);
    void Candles(AIslandCaptain& Captain);                   // when the typhoon took the line down
    FVector Anywhere();                                      // a random spot on the ground of the picture
    void Blazes(AIslandCaptain& Captain);                    // flames and smoke that go on, asked for in every survey
    void Alarm(AIslandCaptain& Captain,double Dt);           // who comes to help, and with what
    void Jet(const FVector& From,const FVector& To,double Strength,double Dt,double& Owed,const FVector& Hit); // water from a hose. Hit: away from the wall
    void Hoses(AIslandCaptain& Captain,Tide::Clay::Batch& M,double Dt);
    bool Fetch(AIslandCaptain& Captain,const FTIPlace& Place);              // the ambulance
    void Welcome(AIslandCaptain& Captain,int Country);       // a new airline: its first aeroplane rolls through a gate of water
    void Baptism(AIslandCaptain& Captain,double Dt);
    void Alert();                                            // people have fallen ill
    void Patrol(AIslandCaptain& Captain,const FTIPlace& Place,bool Got);    // the police, for a minute. Got: they have the thief
    void Salute(AIslandCaptain& Captain,int Service,int Level);             // Tide::EService got better
    void Cheers(AIslandCaptain& Captain);                    // the president stays
    void ClearTrouble();
    void Flooding(AIslandCaptain& Captain,double Dt);
    void Shores(const Tide::FSim& G,double Level);
    void TickLife(AIslandCaptain& Captain,double Dt);
    void ClearLife();
    void Roofs(AIslandCaptain& Captain);
    void Report(const AIslandCaptain& Captain);

    TArray<FPool> Pools;
    TMap<uint32,FRun> Runs;
    FRun* Filling=nullptr;
    int Basin=1;                                             // the pool Keep() draws sprites from: 1 everything, 2 fires, so that a wet day cannot leave them without
    TSharedPtr<struct FFxTrouble> Trouble;double JetDue[2]={0,0};
    uint32 TideKey=0;TSet<FIntPoint> SkinCells;double Reef=-1,ReefShown=-1,NextWade=0,NextShore=0;
    TArray<FPop> Pops;
    TArray<FWreck> Falls;
    TArray<FRibbon> Cuts;
    TArray<Tide::Fx::FBill> Flashes;
    TArray<Tide::Fx::FBill> Suns;                            // fireworks light up the whole town for a moment
    TMap<int,Tide::Fx::FBill> Shining;                       // lamps that stay on: the film, stage lights
    TMap<int,FRoof> Tops;
    TMap<int,FSale> Sales;
    TMap<int,int> Hours;                                     // building work: hours left when last seen
    TSet<int> Mending;                                       // places the storm broke. A repair is no grand opening
    TArray<int> Lots;                                        // place id of every house layer as last drawn
    TArray<Tide::FTideEvent> Waiting;                        // answers for the boss that would be lost behind an open page
    double NextAnswer=0;int Through=0,Handed=0;               // runners who have finished, parcels handed over
    TSet<int> Tilted;
    FPlan Held;
    FRandomStream Dice;
    TSharedPtr<struct FFxLife> Life;
    FVector Focus=FVector::ZeroVector,Drift=FVector::ZeroVector,Storm=FVector::ZeroVector;
    double Closeness=1,Slope=.325,LastSale=-9,NextSurvey=0,NextShow=0,NextBolt=0,BoltAt=-9;
    double Rain=0,Rainbow=0,Sheets=0,Pending=0,NextGust=0,NextWork=0,Brown=-9,RoadLate=0,LastRoad=-9,LastGoods=-9,LastReview=-9;
    FVector2D Leeward=FVector2D::ZeroVector,Lee=FVector2D(1,0),Blows=FVector2D(.9,.436);  // Lee: where the storm drives everything, across the picture
    double Fury=0,Squall=0,Blowing=1,Damp=0,Wall=0;         // typhoon, gust, wind factor, how wet roofs still are, cloud around the picture
    double LastConfetti=-99;                                 // when the paper cannons last went off at a festival
    double SquallAt=-9,SquallLong=1,SquallTop=1,NextSquall=0,NextVeil=0,NextSpray=0,NextSteam=0,KickAt=-9,Rumble=-1;
    FVector Sight=FVector(0,0,-1);                           // where the camera looks
    TArray<TPair<int,FVector>> Wicks;                        // candles that burn while the power is out, by place id
    enum ESky : int {SkyRain=3,SkyLeaf=4};                   // pools that fill the air around the camera
    int LastEvent=0,Epoch=-1,Island=-1,Season=-1,CanopyKey=-1,Turn=0,Show=0,LotsKey=MIN_int32,RoofTurn=0,Tidy=0,Layers=0;
    double Leaning=1;                                        // the side of the picture the rain drives to
    bool Fresh=true,SkyFresh=true,Fresh0=true;
    uint32 ScreenKey=0;
    TArray<int32> LotAt;                                     // place id per cell, negative on streets
    TArray<Tide::Flora::FCanopy> Crowns;
    TArray<FVector> Reels;                                   // lawns in front of running films
    // Cost of this layer on the game thread, in milliseconds. Tide.FxCost 1 logs it.
    double Spent[6]={0,0,0,0,0,0};
    TArray<float> History[6];
};
