#pragma once
#include "CoreMinimal.h"
#include "IslandPose.h"
#include "IslandCrowd.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UTexture2D;

// Draws everybody. Each body part is one instanced mesh for the whole island, and the vertex shader bends it with the bones of
// whoever wears it (Scripts/Materials/crowd.py). A person costs one pose and 2 KB of texture per frame, no mesh work at all.
//
//   Crowd->Show(UIslandCrowd::Extra(12,3),Look,Pose,FTransform(FRotator(0,Yaw,0),Feet));   // every frame while they should be seen
//
// Whoever is not shown again disappears. IslandStage.cpp decides what residents, guests and the boss are doing.
UCLASS()
class TIDEISLAND_API UIslandCrowd : public UObject
{
    GENERATED_BODY()
public:
    static UIslandCrowd* Start(ACoastalScene& Scene);
    void Clear();                                                                  // new island: everybody off
    void Show(int64 Key,const Tide::Folk::FLook& Look,const Tide::Folk::FPose& Pose,const FTransform& At);
    void First(int64 Key,const FVector& At);        // before Show: when every row is taken, whoever is furthest away from this place makes room
    void Finish(const UMaterialInstanceDynamic* Mood);                             // once per frame, after the last Show
    // Keys: residents, guests and the boss use their own ranges. Features take Extra(any number of their own, member).
    static int64 Resident(int Id){return int64(1)<<40|int64(Id);}
    static int64 Guest(int Id,int Member){return int64(2)<<40|int64(Id)<<4|int64(Member);}
    static int64 Boss(){return int64(3)<<40;}
    static int64 Extra(int Feature,int Member){return int64(4)<<40|int64(Feature)<<16|int64(Member);}
    int People()const{return Rows.Num();}
    bool Where(int64 Key,FVector& Feet)const{const int32* Row=Rows.Find(Key);if(!Row||!Figures[*Row].Used)return false;Feet=Figures[*Row].At.GetLocation();return true;} // somebody who is drawn right now
    void Everybody(TFunctionRef<void(int64,const FVector&)> Each)const{for(const auto& F:Figures)if(F.Used)Each(F.Key,F.At.GetLocation());} // whoever is drawn right now
    FVector Clearing=FVector::ZeroVector;double Room=0;int64 Host=0;                // nobody but the host is drawn this close to a place, for close-ups
    double Acting=0;                                                               // smoothed ms of everything about people, stage included
    void Report()const;                                                            // meshes, triangles and timings into the log

    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Paint;
    UPROPERTY() TObjectPtr<UTexture2D> Bones;
    UPROPERTY() TMap<int32,TObjectPtr<UStaticMesh>> Meshes;
    UPROPERTY() TMap<int32,TObjectPtr<UInstancedStaticMeshComponent>> Racks;
private:
    struct FWorn {uint16 Id=0;int32 Index=-1;};
    struct FFigure                                                                 // its place in the array is its texture row
    {
        int64 Key=0;Tide::Folk::FLook Look;Tide::Folk::FPose Pose;FTransform At;
        FVector Anchor=FVector::ZeroVector;TArray<FWorn,TInlineAllocator<12>> Parts;
        uint32 Seen=0;bool Used=false,Fresh=false;
    };
    UInstancedStaticMeshComponent* Rack(uint16 Id);
    void Drop(const FWorn& Part);
    TArray<FFigure> Figures;
    TMap<int64,int32> Rows;
    TArray<int32> Spare;
    TMap<uint16,TArray<int32>> Free;
    TSet<uint16> Touched;
    uint32 Frame=1;
    int Half=0;
    double Cost[3]={0,0,0};                                                        // smoothed ms: instances, bones, upload
    UStaticMesh* Mesh(uint16 Id);
    double Pressed=0,Pressing=0,Slowest=0;                                         // ms spent on building meshes: all together, this frame, the worst frame
    int Ready=0;                                                                   // how much of the wardrobe is built ahead of time
};
