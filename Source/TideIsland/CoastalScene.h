#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IslandSim.h"
#include "CoastalScene.generated.h"

class AIslandCaptain;
class UProceduralMeshComponent;
class ADirectionalLight;
class UIslandSky;
class UMaterialParameterCollection;
struct FIslandLight;
struct FIslandStage;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UIslandFlora;
class UIslandCrowd;
class UIslandStreets;
class UIslandFx;
class UIslandFair;
class UIslandSights;
class UIslandHarbour;
class UIslandTraffic;
class UIslandLines;
class UTexture2D;
namespace Tide::Clay {struct Batch;}
namespace Tide {struct FMood;}

UCLASS()
class TIDEISLAND_API ACoastalScene : public AActor
{
    GENERATED_BODY()
public:
    ACoastalScene();
    virtual void BeginPlay() override;
    void Sync(AIslandCaptain& Captain,float Dt);
    void RebuildIsland(const Tide::FSim& Sim);
    bool RefreshHouse(const Tide::FSim& Sim,int Index,bool Again=false); // false when it stands there as it should
    void Shades(const Tide::FSim& Sim);
    void RefreshTown(const Tide::FSim& Sim);
    void Animate(AIslandCaptain& Captain,float Dt);
    void Preview(AIslandCaptain& Captain,double Dt);
    void Light(const Tide::FSim& Sim,float Dt,bool Menu,bool Plan=false);   // Plan: always a clear afternoon, so that a building site can be judged
    void AddLife(AIslandCaptain& Captain, Tide::Clay::Batch& B,double Time);
    void NudgeOcclusion(AIslandCaptain& Captain);
    void ResizeTown(int Count);
    // Light and sky: IslandLight.cpp
    void SetupLight();
    void BuildClouds();
    void AnimateLamps(AIslandCaptain& Captain);
    void LightTown(AIslandCaptain& Captain);
    void ApplyMood(const Tide::FMood& Mood);
    void DressLens(AIslandCaptain& Captain,float Dt); // every frame, after the camera moved
    void Studio(bool On,float Range=4000);             // plain light for art bakes, shadows up to Range from the lens
    void ShowSurfaces(bool On);                        // review board with every ESurf
    void Shine(int Id,const FVector& At,uint32 Tint,float Power=.6f,float Range=600,float Pool=0); // a lamp that is not a building

    uint32 Shaped=0;                                 // Tide::LandStamp the shore was built for
    // Terrain and sea: IslandShore.cpp
    void BuildShore(const Tide::FSim& Sim);
    void PaintWear(const Tide::FSim& Sim);             // paths trodden into the lawn, shade beside walls
    float Nightfall()const; // how far the lamps of the town are on: 0 by day, 1 at night

    // Plants, rocks and ground cover: CoastalMeadow.cpp
    void RefreshMeadow(const Tide::FSim& Sim);
    void RefreshWild(const Tide::FSim& Sim);

    // People: who does what in IslandStage.cpp, drawing in IslandCrowd.cpp
    void AnimatePeople(AIslandCaptain& Captain,double Dt);

    UProceduralMeshComponent* MakeLayer(FName Name=NAME_None);
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Base;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Sea;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Soil;
    UPROPERTY() TObjectPtr<UTexture2D> WearMap;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glow;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glass;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudMaterial;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GroundLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> OceanLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> WildLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> MeadowLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> WeatherLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CloudLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PeopleLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> MotionLayer;
    double LifeAt=-1,LifeCost=0;                                   // when the machines were last drawn, and the milliseconds it takes
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> LightsLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CursorLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GlassLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GridLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PlayerLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FeatureLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FeatureMotion;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Houses;
    UPROPERTY() TObjectPtr<UIslandFlora> Flora;
    UPROPERTY() TObjectPtr<UIslandCrowd> Crowd;
    UPROPERTY() TObjectPtr<UIslandStreets> Streets;
    UPROPERTY() TObjectPtr<UIslandFx> Fx;          // everything that flies, falls, drips and flutters
    UPROPERTY() TObjectPtr<UIslandHarbour> Harbour;
    UPROPERTY() TObjectPtr<UIslandFair> Fair;      // what a festival puts up, see IslandFair.h
    UPROPERTY() TObjectPtr<UIslandSights> Sights;  // whales, the match, see IslandSights.h
    UPROPERTY() TObjectPtr<UIslandTraffic> Traffic;
    UPROPERTY() TObjectPtr<UIslandLines> Lines;    // aeroplanes, freighters, cruise ship, rocket
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TObjectPtr<ADirectionalLight> Sun;
    UPROPERTY() TObjectPtr<UIslandSky> PaintedSky;
    UPROPERTY() TObjectPtr<UMaterialParameterCollection> MoodValues;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> AirPass;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FinishPass;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BeamMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PoolMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PaneMaterial;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> DomeLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> BeamLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PoolLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GuestPools;
    UPROPERTY() TObjectPtr<UPointLightComponent> Candle; // fill for faces at night
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SampleLayer;
    TSharedPtr<FIslandLight> LightState;
    TSharedPtr<FIslandStage> Stage;
    TArray<int> Keys;
    uint32 DecorationKey=MAX_uint32,PlanningGridKey=MAX_uint32,WearKey=0;
    int Island=-1, Revision=-1, SceneRevision=-1, Season=-1, Day=-1, Mode=-1, LastPlan=-9, LastState=0, LastMinute=-1;
    FIntPoint LastCell=FIntPoint(-99,-99);
    double TimeSince=0, LightTick=0, PeopleTick=0, WorldTime=0, WaterHeight=0;
    bool LastLow=false, GridOn=false, Trimmed=false;   // Trimmed: a house changed what its garden looks like
    TMap<int,FVector2D> RenderPos;
    bool Staged=false;             // the crowd has been directed at least once
    bool Seen(int Person)const{return !Staged||RenderPos.Contains(Person);} // indoors, on a course on the mainland, sheltering from a typhoon: not in RenderPos
    TMap<int,double> RenderYaw;
    TMap<int,double> RenderGait;
    TSet<int> Shady;int Furl=-1;   // places with parasols, awnings or sails, and when somebody last looked whether they should be folded
    TMap<int,FVector2D> GuestPos;  // where the first member of a guest party is drawn, by FTIGuest::Id
    TMap<int,double> GuestYaw,GuestGait;
};
