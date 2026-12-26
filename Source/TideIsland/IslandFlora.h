#pragma once
#include "CoreMinimal.h"
#include "IslandClay.h"
#include "IslandFlora.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

namespace Tide {struct FSim;}
// Plants, rocks and planted plots. Geometry lives in IslandPlants.cpp, plots and crops in IslandPlots.cpp,
// placement and instancing in IslandFlora.cpp.
namespace Tide::Flora
{
enum class EPlant : uint8
{
    // ground cover, drawn with M_Grass
    Lawn, Meadow, Tall, Clover, Bloom, Fern, Reed, Dune, Creeper, Fallen, Bouquet, Crop,
    // woody plants, drawn with M_Leaf
    Tree, Shrub, Hedge, Bedding, Berry,
    // rigid things, drawn with M_Clay
    Rock, Pebble, Rubble, Basin, Stump, Grate, Planter, Kerb,
    // small finds: mushrooms, shells, driftwood, weed the tide has left, twigs and cones under trees
    Toadstool, Shell, Driftwood, Wrack, Litter,
    // plants for tubs and window sills, only ever stamped into other meshes. Variant: PottedKind * 4 + look
    Potted, Count
};
enum EPotted : int {PotShrub, PotBloom, PotPalm, PotBlades, PotReeds, PotTrail};
enum class ESpecies : uint8 {Camphor, Pine, Citrus, Birch, Cherry, Palm, Pandanus, Frangipani, Breadfruit, Banana, Count};   // from Palm on they are evergreens of the south
constexpr int Street=8;       // added to a tree variant: clear straight trunk, tidy crown, whitewashed foot
constexpr int TreeShapes=3;   // variants per species
inline uint32 Key(EPlant Kind,int Variant=0,int Term=0){return uint32(Kind)<<16|uint32(Variant&255)<<8|uint32(Term&3);}
inline EPlant KindOf(uint32 Id){return EPlant(Id>>16);}
inline int VariantOf(uint32 Id){return int(Id>>8&255);}
inline uint32 TreeKey(ESpecies Species,int Shape,int Term,bool InStreet=false){return Key(EPlant::Tree,int(Species)*16+Shape%TreeShapes+(InStreet?Street:0),Term);}
constexpr int CaneCrop=6;     // a crop type of its own after the six that are planted by hand
inline uint32 CropKey(int Type,int Stage,int Term=0){return Key(EPlant::Crop,Type*4+Stage,Term);}
int CropStage(int Type,int Growth);           // 0 seedling, 1 growing, 2 flowering or heading, 3 ripe

// Geometry of one plant at one level of detail, plus what the leaf shader needs.
struct FShape
{
    Clay::Batch B;
    TArray<int32> Thin;            // triangles that must be seen from both sides
    TArray<FVector4f> Hinge;       // xyz: vertex minus leaf hinge, w: drop order (1 = never falls)
};
void Grow(FShape& Out,uint32 Id,int Lod);                 // builds geometry, 0 = close, 1 = play view, 2 = overview
const FShape& Cached(uint32 Id,int Lod);                  // the same, remembered
// Bakes a plant into an ordinary mesh drawn with a one-sided material (thumbnails, previews, islets, picking).
// Petal repaints the blossom of a potted plant.
void Stamp(Clay::Batch& Into,uint32 Id,const FTransform& At,int Lod=1,Clay::C Petal=0);
// Flowers of any colour for window boxes, pots and beds in ordinary meshes.
void Posy(Clay::Batch& Into,FVector At,double Size,Clay::C Petal,int Seed);

// One plant standing somewhere.
struct FSprig
{
    uint32 Id=0;
    FVector At=FVector::ZeroVector,Size=FVector::OneVector;
    double Yaw=0;
    FLinearColor Tint=FLinearColor::White;     // ground colour for M_Grass, multiplier for M_Leaf
    float Dry=0;
    bool Flat=false;                           // keep the plot's own height instead of following the terrain
};
// What grows on a planted plot, in the plot's own space (before its turn).
void PlantPlot(const FTIPlace& B,int Term,TArray<FSprig>& Out);
inline bool Planted(int Kind){return Kind==Field||Kind==Farm||Kind==Greenhouse||Kind==Garden||Kind==Grove||Kind==Orchard||Kind==Park||Kind==CoconutGrove||Kind==CaneField;}
// Trees of parliament, college, stadium and the like. In town they are planted like all the others, pictures get them stamped in.
bool Treed(int Kind);
void LotTrees(const FTIPlace& B,int Term,TArray<FSprig>& Out);  // around the middle of the lot, before its turn
// A finished lot seen from above in squares of 25 cm: what stands on it and what is paved. Lawn grows on the rest.
struct FLotPlan
{
    uint32 Stamp=0;FVector2D Mid=FVector2D::ZeroVector;double Turn=0;int NX=0,NY=0;TArray<uint8> Cover;   // 0 open, 1 open beside something, 2 taken
    uint8 At(const FVector2D& World)const;                       // cm
};
// Where nothing wants to grow, above 0 the earth shows. And which grass it is: below 0 deep and damp, above 0 dry and golden.
double Bald(int Island,const FVector2D& Tile);
double Veld(int Island,const FVector2D& Tile);
// Rigid parts of planted plots: soil, edging, irrigation, paths, benches. Plants are stamped in unless M.Instanced.
void FieldPlot(Clay::Batch& M,const FTIPlace& B);
void GardenPlot(Clay::Batch& M,const FTIPlace& B);
void GrovePlot(Clay::Batch& M,const FTIPlace& B);
void OrchardPlot(Clay::Batch& M,const FTIPlace& B);
void ParkPlot(Clay::Batch& M,const FTIPlace& B);
void ExportPlot(Clay::Batch& M,const FTIPlace& B);        // coconut palms and cane, only for pictures: in town they are instances

// Where a wild tree, rock or bush really stands, and which mesh it uses today. False when it is drawn elsewhere.
bool NodeSprig(const FTINode& N,int Island,int Term,int Day,FSprig& Out);
// Every crown on the island, for falling leaves, petals, birds and cicadas.
struct FCanopy {FVector At=FVector::ZeroVector;double Radius=0,Height=0;ESpecies Species=ESpecies::Camphor;Clay::C Leaf=0;bool Bare=false,Bloom=false;};
void Canopies(const FSim& Sim,TArray<FCanopy>& Out);
void Crowns(const FSim& Sim,TArray<FVector2D>& Out);        // tiles of all trees, the palms along the beach included
Clay::C LeafPaint(ESpecies Species,int Shape,int Term);
}

// Draws all vegetation as instances and re-plants only the tiles that changed.
UCLASS()
class TIDEISLAND_API UIslandFlora : public UObject
{
    GENERATED_BODY()
public:
    static UIslandFlora* Start(ACoastalScene& Scene);
    void Clear();                                                  // new island or season
    void ReadGround(const UProceduralMeshComponent* Terrain);      // grass takes its root colour from the terrain
    void Refresh(const Tide::FSim& Sim);
    void Breathe(const AIslandCaptain& Captain,double Dt);         // wind, wake, see-through crowns, light
    void Shake(FVector2D Tile,double Radius=260.);                 // one short shiver, for chopping, picking and landing
    double Gust(FVector World)const;                               // 0..1, the same waves the meadow shows
    bool Trace(const FTIPlace& Plot,int OnIsland,int Term,const FVector& From,const FVector& Along,double& Hit)const;
    int Instances()const;
    bool Survey(const FTIPlace& B,int OnIsland,const Tide::Clay::Batch& Built,const FTransform& Root);   // a house was built: note what it leaves open. True when that is news
    void Parade(int Set,FVector2D Origin);                         // review only: one of every plant in rows
    uint32 Others=0;                                               // key of the hand-baked natural sites, see RefreshWild

    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Grass;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Leaf;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Clay;
    UPROPERTY() TMap<uint32,TObjectPtr<UStaticMesh>> Meshes;
    UPROPERTY() TMap<uint32,TObjectPtr<UInstancedStaticMeshComponent>> Beds;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Felled;
private:
    struct FSlot {uint32 Id=0;int32 Index=-1,Spot=0;FVector Size=FVector::OneVector,At=FVector::ZeroVector;};
    struct FTilePlants {uint32 CoverKey=0,ThingKey=0;TArray<FSlot> Cover,Things;};
    struct FFading {FSlot Slot;double Until=0;};
    struct FFall {double Age=0,Way=0;};
    UStaticMesh* Mesh(uint32 Id,TArray<Tide::Flora::FShape>* Ready=nullptr);
    UInstancedStaticMeshComponent* Bed(uint32 Id);
    void Replant(TArray<FSlot>& Slots,const TArray<Tide::Flora::FSprig>& Sprigs,const TArray<int32>& Spots,bool Lively);
    void Hide(const FSlot& Slot);
    void Topple(const FSlot& Slot);
    FLinearColor GroundAt(FVector2D Tile)const;
    double Clock()const;
    TMap<uint32,TArray<int32>> Free;
    TMap<uint32,TPair<TArray<FTransform>,TArray<float>>> Bulk;
    TArray<FTilePlants> Tiles;
    TArray<FFading> Fading;
    TArray<FFall> Falls;
    TArray<FVector3f> Paint;
    TMap<int32,Tide::Flora::FLotPlan> Lots;
    int Island=-1,Season=-1,LastEvent=0,NextJolt=0;
    double Travel=0,Strength=.6;
    bool Filling=false;
};
