#pragma once
#include "CoreMinimal.h"
#include "IslandClay.h"
#include "IslandRoads.generated.h"

class ACoastalScene;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMesh;

namespace Tide {struct FSim;}
// Streets: asphalt, kerbs, pavements, markings, street furniture, lamps and bus stops.
// The town is drawn in districts of 8 x 8 tiles, so kerbs, joints and lines run on from one tile to the next.
// Only districts that changed are built again. Furniture is instanced.
namespace Tide::Clay::Roads
{
// The cross section of every street, in cm from its middle line. A tile is 500 wide.
// IslandFlora.cpp keeps grass and trees away with these numbers, IslandTraffic.cpp drives by them.
constexpr double Lane=118;      // middle line to kerb: one lane. Everybody drives on the right
constexpr double KerbWide=12;
constexpr double Walk=188;      // pavement ends here where nothing opens onto the street, then comes a green verge
constexpr double Lot=250;       // pavement runs on to the lot where a shop opens onto the street
constexpr double Strip=214;     // middle of the strip for trees, lamps, benches and bins
constexpr double Stroll=158;    // where people walk
constexpr double Bay=132;       // a dead end is a rounded end a little wider than the street: its radius
constexpr double BayX=-40;      // its middle, away from the open side
constexpr double Gutter=11;     // channel of small stones along the kerb
constexpr double Fillet=58;     // kerb radius at junctions
constexpr double Low=3.2,Rise=6;// asphalt above the terrain, pavement above the asphalt
constexpr double ZebraFrom=174,ZebraTo=234; // crossing on the arm of a junction, from its middle

// What a road tile needs to know about its four sides. Bits follow Tide::Cardinal.
struct FTile
{
    int Mask=0,Front=0,Door=0;  // the street goes on, paved up to a shop, a door opens here
    int Corner=0;               // bit I: a shop stands at the corner between side I and I+1, so the corner is paved out to its lot
};
enum class EForm : uint8 {Plaza,End,Straight,Bend,Tee,Cross};
struct FForm {EForm Kind=EForm::Plaza;int Turn=0;}; // canonical shapes: End opens to +X, Bend joins +X and +Y, Tee lacks -Y
using FFinder=TFunctionRef<const FTIPlace*(FIntPoint)>;
FTile Look(FFinder At,FIntPoint Cell);
FForm FormOf(int Mask);
inline bool Junction(int Mask){return FMath::CountBits64(uint64(Mask))>2;}
// Everything the pavement covers, as rounded boxes around the tile's middle, in cm. Grass stays outside.
void Cover(const FTile& Tile,TFunctionRef<void(FVector2D Centre,FVector2D Half,double Round)> Add);
// Where a street lamp or a bus shelter stands on its tile, in cm, and which way it faces (its local -X looks at the street).
struct FPost {FVector2D At=FVector2D::ZeroVector;double Yaw=0;};
FPost PostAt(const FTile& Tile,int PlaceKind);

// Grass worn down by everybody who takes the short way from a door to the next street: dabs along smooth curves.
struct FTread {FIntPoint Cell;FVector2D At;float Half;};        // At: cm from the middle of Cell, Half: half the width in cm
void Treads(const FTILand& Land,FFinder At,TArray<FTread>& Out);

// Ground height with fast lookup. Everything that follows the terrain reads this, so parts always meet.
struct FRelief
{
    static constexpr int Fine=8,Side=64*Fine+1;
    TArray<float> Z;
    double At(FVector2D Tile)const;
    FVector Up(FVector2D Tile)const;
    FVector World(FVector2D Tile,double High=0)const{return FVector(Tile.X*Unit,Tile.Y*Unit,At(Tile)+High);}
};
const FRelief& Relief(int Island);

// One street tile on its own, for previews and thumbnails. World space, whatever the batch frame says.
void Single(Batch& M,const FTIPlace& Place,int Island,int Mask);

// Characters painted or built from strokes: 0..100 box, y up. Used on asphalt and for the big harbour letters.
using FStroke=TArray<FVector2D>;
const TArray<FStroke>& Glyph(TCHAR Letter);

enum class EGear : uint8 {Lamp,Twin,Shelter,Pole,Seat,Bins,Bollard,Bikes,Rack,Cabinet,Hydrant,Crossing,Finger,PostBox,Cone,Barrier,Roller,Heap,Bed,Tuft,Trough,Count};
void Model(Batch& M,EGear Gear);
}

UCLASS()
class TIDEISLAND_API UIslandStreets : public UObject
{
    GENERATED_BODY()
public:
    static UIslandStreets* Start(ACoastalScene& Scene);
    void Clear();                                   // new island or season
    void Refresh(const Tide::FSim& Sim);
    void Glow(float Night);                         // lamplight on the street and in the air, 0 by day
    // Where to draw somebody whose simulated position is on a street: on the pavement, or on the crossing at a junction.
    // Heading is the way they walk. For a queue it points from the street to the shop door.
    FVector2D OnFoot(FVector2D Where,FVector2D Heading,int Salt,bool Queue=false)const;
    const Tide::Clay::Roads::FTile* TileAt(FIntPoint Cell)const; // null off the streets
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Paint;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Haze;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Cones;
    UPROPERTY() TMap<int32,TObjectPtr<UStaticMesh>> Models;
    UPROPERTY() TMap<int32,TObjectPtr<UInstancedStaticMeshComponent>> Gear;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Ground;
private:
    struct FThing {Tide::Clay::Roads::EGear Gear;FTransform At;};
    struct FDistrict {uint32 Key=0;TArray<FThing> Things;};
    TArray<FDistrict> Districts;
    TArray<Tide::Clay::Roads::FTile> Tiles;
    TArray<bool> Streets;
    int Island=-1,Season=-1;
    float Shining=-1;
};
