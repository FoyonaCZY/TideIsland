#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IslandSim.h"
#include "CoastalScene.generated.h"

class AIslandCaptain;
class UProceduralMeshComponent;
class ADirectionalLight;
class UPointLightComponent;
class UMaterialInstanceDynamic;
namespace Tide::Clay {struct Batch;}

UCLASS()
class TIDEISLAND_API ACoastalScene : public AActor
{
    GENERATED_BODY()
public:
    ACoastalScene();
    virtual void BeginPlay() override;
    void Sync(AIslandCaptain& Captain,float Dt);
    void RebuildIsland(const Tide::FSim& Sim);
    void RefreshTown(const Tide::FSim& Sim);
    void Animate(AIslandCaptain& Captain,float Dt);
    void Preview(AIslandCaptain& Captain);
    void Light(const Tide::FSim& Sim,float Dt,bool Menu);
    void AddLife(AIslandCaptain& Captain, Tide::Clay::Batch& B,double Time);
    void NudgeOcclusion(AIslandCaptain& Captain);
    void ResizeTown(int Count);
    UProceduralMeshComponent* MakeLayer(FName Name=NAME_None);
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Base;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Sea;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glow;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glass;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GroundLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> OceanLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> WildLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> WeatherLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CloudLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PeopleLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> MotionLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> LightsLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CursorLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GlassLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GridLayer;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PlayerLayer;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Houses;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TObjectPtr<ADirectionalLight> Sun;
    UPROPERTY() TObjectPtr<ADirectionalLight> Fill;
    TArray<int> Keys;
    int Island=-1, Revision=-1, SceneRevision=-1, Season=-1, Day=-1, Mode=-1, LastPlan=-9, LastState=0, LastMinute=-1;
    FIntPoint LastCell=FIntPoint(-99,-99);
    double TimeSince=0, LightTick=0, PeopleTick=0, WorldTime=0, WaterHeight=0;
    bool LastLow=false, GridOn=false;
    TMap<int,FVector2D> RenderPos;
    TMap<int,double> RenderYaw;
};


