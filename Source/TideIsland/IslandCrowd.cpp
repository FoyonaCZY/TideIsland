#include "IslandCrowd.h"
#include "CoastalScene.h"
#include "IslandStage.h"
#include "TideIsland.h"
#include "Async/ParallelFor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StaticMeshResources.h"
#include "TextureResource.h"

// Instances and bone rows. Who stands where and does what is in IslandStage.cpp.
using namespace Tide;
using namespace Tide::Folk;

namespace
{
constexpr int Most=512,Texels=128,PaintAt=96;          // rows per half, texels per row, first paint. Same numbers in crowd.py
constexpr double Loose=240.;                           // how far somebody may walk away from their instance before it follows
constexpr double Closer=2600.,Farther=8000.;           // zoom where the simpler meshes take over

UStaticMesh* Press(UObject* Outer,uint16 Id,UMaterialInterface* Material)
{
    auto* Mesh=NewObject<UStaticMesh>(Outer);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Folk")));Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f); // the stand-alone game asks for it
    Mesh->NeverStream=true;Mesh->bDoFastBuild=true;Mesh->bSupportRayTracing=false;
    Mesh->SetRenderData(MakeUnique<FStaticMeshRenderData>());
    auto* Data=Mesh->GetRenderData();
    Data->AllocateLODResources(Lods);
    for(int L=0;L<Lods;++L)
    {
        const FPart& Part=PartMesh(Id,L);auto& Out=Data->LODResources[L];
        const int N=FMath::Max(3,Part.Points.Num());
        TArray<FStaticMeshBuildVertex> Points;Points.SetNumZeroed(N);
        for(int I=0;I<Part.Points.Num();++I)
        {
            const auto& Q=Part.Points[I];auto& X=Points[I];
            X.Position=Q.At;X.TangentZ=Q.Out;
            X.TangentX=FVector3f::CrossProduct(FMath::Abs(Q.Out.Z)>.9f?FVector3f::RightVector:FVector3f::UpVector,Q.Out).GetSafeNormal();X.TangentY=FVector3f::CrossProduct(Q.Out,X.TangentX);
            const FVector3f Ink=Q.Slot?Q.Ink*.5f:Q.Ink;
            X.Color=FLinearColor(FMath::Min(1.f,Ink.X),FMath::Min(1.f,Ink.Y),FMath::Min(1.f,Ink.Z)).ToFColor(false);X.Color.A=uint8(FMath::Clamp(Q.Open*255.f,0.f,255.f));
            X.UVs[0]=FVector2f(float(Q.Surf+32*Q.Slot),Q.Sway);X.UVs[1]=FVector2f(float(Q.Rig.A+32*Q.Rig.B),float(Q.Rig.D));X.UVs[2]=FVector2f(Q.Rig.WA,Q.Rig.WB);
        }
        TArray<uint32> Index;Index.Reserve(Part.Faces.Num());
        for(int I=0;I+2<Part.Faces.Num();I+=3){Index.Add(uint32(Part.Faces[I]));Index.Add(uint32(Part.Faces[I+2]));Index.Add(uint32(Part.Faces[I+1]));} // the renderer wants them clockwise
        if(Index.IsEmpty())Index={0,1,2};
        Out.VertexBuffers.PositionVertexBuffer.Init(Points,true);
        Out.VertexBuffers.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(true);
        Out.VertexBuffers.StaticMeshVertexBuffer.Init(Points,3,true);
        Out.VertexBuffers.ColorVertexBuffer.Init(Points,true);
        Out.bHasColorVertexData=true;
        auto& Section=Out.Sections.AddDefaulted_GetRef();
        Section.FirstIndex=0;Section.NumTriangles=Index.Num()/3;Section.MinVertexIndex=0;Section.MaxVertexIndex=N-1;
        Section.MaterialIndex=0;Section.bEnableCollision=false;Section.bCastShadow=true;
        Out.IndexBuffer.SetIndices(Index,EIndexBufferStride::Force16Bit);Out.DepthOnlyIndexBuffer.SetIndices(Index,EIndexBufferStride::Force16Bit);
        Out.bHasDepthOnlyIndices=true;Out.DepthOnlyNumTriangles=Index.Num()/3;
    }
    Mesh->InitResources();
    // The same room for every part: any pose, plus the distance somebody may be away from the instance.
    const bool Held=EGroup(Id>>8)==EGroup::Hold;const double Side=(Held?170.:105.)+Loose,High=Held?330.:235.;
    const FBox Box(FVector(-Side,-Side,-60),FVector(Side,Side,High));
    Data->Bounds=FBoxSphereBounds(Box);Mesh->CalculateExtendedBounds();
    // The engine scales every screen size by the lens against its own default: 36 degrees of 90.
    const double Lens=36./90.,Reach=(16./9.)/FMath::Tan(FMath::DegreesToRadians(27.5))*Box.GetExtent().Size()/Lens;
    const double Switch[]={0,Closer,Farther};
    for(int L=0;L<Lods;++L)Data->ScreenSize[L].Default=L==0?7.f:float(Reach/Switch[L]);
    Mesh->CreateBodySetup();
    return Mesh;
}
void Bump(double& Mean,double Since){Mean+=((FPlatformTime::Seconds()-Since)*1000.-Mean)*.05;}
}

UIslandCrowd* UIslandCrowd::Start(ACoastalScene& Scene)
{
    auto* C0=NewObject<UIslandCrowd>(&Scene);
    auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Crowd.M_Crowd"));
    if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material M_Crowd"));
    C0->Paint=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),C0);
    auto* T=UTexture2D::CreateTransient(Texels,Most*2,PF_A32B32G32R32F,TEXT("CrowdBones"));
    T->SRGB=false;T->Filter=TF_Nearest;T->AddressX=T->AddressY=TA_Clamp;T->CompressionSettings=TC_HDR;T->NeverStream=true;
    if(void* Block=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE)){FMemory::Memzero(Block,Texels*Most*2*sizeof(FVector4f));T->GetPlatformData()->Mips[0].BulkData.Unlock();}
    T->UpdateResource();
    C0->Bones=T;C0->Paint->SetTextureParameterValue(TEXT("Bones"),T);
    C0->Figures.SetNum(1);                             // row 0 stays empty
    return C0;
}
UStaticMesh* UIslandCrowd::Mesh(uint16 Id)
{
    if(const auto* Known=Meshes.Find(Id))return *Known;
    const double Began=FPlatformTime::Seconds();auto* Made=Press(this,Id,Paint);Meshes.Add(Id,Made);
    const double Took=(FPlatformTime::Seconds()-Began)*1000;Pressed+=Took;Pressing+=Took;
    return Made;
}
UInstancedStaticMeshComponent* UIslandCrowd::Rack(uint16 Id)
{
    if(const auto* Known=Racks.Find(Id))return *Known;
    auto* Scene=CastChecked<ACoastalScene>(GetOuter());
    UStaticMesh* Made=Mesh(Id);
    auto* Part=NewObject<UInstancedStaticMeshComponent>(Scene);
    Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(Scene->GetRootComponent());
    Part->SetStaticMesh(Made);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
    Part->SetNumCustomDataFloats(1);Part->bReceivesDecals=false;Part->SetCastContactShadow(false);
    const EGroup G=EGroup(Id>>8);Part->SetCastShadow(G!=EGroup::Wear&&G!=EGroup::Number&&!(G==EGroup::Over&&(Id&255)==int(EOver::Lanyard)));
    Racks.Add(Id,Part);
    return Part;
}
void UIslandCrowd::Drop(const FWorn& Part)
{
    if(auto* R=Racks.FindRef(Part.Id).Get())
    {
        R->SetCustomDataValue(Part.Index,0,0.f);
        R->UpdateInstanceTransform(Part.Index,FTransform(FQuat::Identity,FVector(0,0,-9000),FVector(.001)),false,false,true);
        Touched.Add(Part.Id);
    }
    Free.FindOrAdd(Part.Id).Add(Part.Index);
}
void UIslandCrowd::Clear()
{
    for(auto& R:Racks)if(R.Value)R.Value->DestroyComponent();
    Racks.Reset();Free.Reset();Rows.Reset();Spare.Reset();Figures.Reset();Figures.SetNum(1);Touched.Reset();
}
void UIslandCrowd::Show(int64 Key,const FLook& Look,const FPose& Pose,const FTransform& At)
{
    if(Room>0&&Key!=Host&&FVector::DistSquared2D(At.GetLocation(),Clearing)<Room*Room)return;
    int Row=0;
    if(const int32* Known=Rows.Find(Key))Row=*Known;
    else
    {
        if(Spare.Num())Row=Spare.Pop(EAllowShrinking::No);
        else {if(Figures.Num()>=Most)return;Row=Figures.AddDefaulted();}
        Rows.Add(Key,Row);
        auto& F=Figures[Row];F=FFigure();F.Key=Key;F.Used=F.Fresh=true;F.Anchor=At.GetLocation();
    }
    auto& F=Figures[Row];F.Look=Look;F.Pose=Pose;F.At=At;F.Seen=Frame;
}
void UIslandCrowd::First(int64 Key,const FVector& At)
{
    if(Rows.Contains(Key)||Spare.Num()||Figures.Num()<Most)return;
    int Far=0;double Off=FMath::Square(2600.);
    for(int Row=1;Row<Figures.Num();++Row)if(const auto& F=Figures[Row];F.Used&&F.Seen<Frame&&F.Key!=Host)if(const double D=FVector::DistSquared2D(F.Anchor,At);D>Off){Off=D;Far=Row;}
    if(!Far)return;auto& F=Figures[Far];for(const auto& P0:F.Parts)Drop(P0);Rows.Remove(F.Key);F=FFigure();Spare.Add(Far);
}
void UIslandCrowd::Finish(const UMaterialInstanceDynamic* Mood)
{
    double Began=FPlatformTime::Seconds();
    // Everybody on the same beat, so the components are touched in one frame out of six instead of in all of them.
    const bool Beat=Frame%6==0;
    for(int Row=1;Row<Figures.Num();++Row)
    {
        auto& F=Figures[Row];if(!F.Used)continue;
        if(F.Seen!=Frame)
        {
            for(const auto& P0:F.Parts)Drop(P0);
            Rows.Remove(F.Key);F=FFigure();Spare.Add(Row);continue;
        }
        const double Off=FVector::DistSquared(F.Anchor,F.At.GetLocation());
        const bool Follow=Off>FMath::Square(Beat?Loose*.55:Loose);
        if(Follow)F.Anchor=F.At.GetLocation();
        FParts Want;PartsOf(F.Look,F.Pose,Want);
        bool Same=Want.Num()==F.Parts.Num();
        for(int I=0;Same&&I<Want.Num();++I)Same=Want[I]==F.Parts[I].Id;
        if(!Same)
        {
            TArray<FWorn,TInlineAllocator<12>> Next;
            for(uint16 Id:Want)
            {
                const int Kept=F.Parts.IndexOfByPredicate([&](const FWorn& W){return W.Id==Id;});
                if(Kept>=0){Next.Add(F.Parts[Kept]);F.Parts.RemoveAtSwap(Kept,EAllowShrinking::No);continue;}
                auto* R=Rack(Id);auto* Old=Free.Find(Id);FWorn W;W.Id=Id;
                if(Old&&Old->Num()){W.Index=Old->Pop(EAllowShrinking::No);R->UpdateInstanceTransform(W.Index,FTransform(F.Anchor),false,false,true);}
                else W.Index=R->AddInstance(FTransform(F.Anchor),false);
                R->SetCustomDataValue(W.Index,0,float(Row));
                if(!R->IsRegistered())R->RegisterComponent();
                Touched.Add(Id);Next.Add(W);
            }
            for(const auto& P0:F.Parts)Drop(P0);
            F.Parts=MoveTemp(Next);
        }
        if(Follow)for(const auto& W:F.Parts){Rack(W.Id)->UpdateInstanceTransform(W.Index,FTransform(F.Anchor),false,false,true);Touched.Add(W.Id);}
    }
    // The rest of the wardrobe, a mesh at a time while nothing else is going on: a full boat must not stall the game.
    if(const auto& All=AllParts();Pressing<=0&&Frame>20)while(Ready<All.Num()&&Pressing<=0)Mesh(All[Ready++]);
    if(Frame>20)Slowest=FMath::Max(Slowest,Pressing);Pressing=0;
    for(uint16 Id:Touched)if(auto* R=Racks.FindRef(Id).Get())R->MarkRenderInstancesDirty();
    Touched.Reset();
    Bump(Cost[0],Began);Began=FPlatformTime::Seconds();
    // Bones and paints, straight into the block that goes to the renderer.
    const int N=Figures.Num();
    auto* Block=static_cast<FVector4f*>(FMemory::Malloc(N*Texels*sizeof(FVector4f)));
    ParallelFor(TEXT("Folk"),N,16,[&](int Row)
    {
        FVector4f* Line=Block+Row*Texels;const auto& F=Figures[Row];
        if(!F.Used){FMemory::Memzero(Line,Texels*sizeof(FVector4f));return;}
        static_assert(sizeof(FSkeleton)==PaintAt*sizeof(FVector4f));
        FSkeleton& S=*reinterpret_cast<FSkeleton*>(Line);
        Solve(S,F.Look,F.Pose,FTransform(F.At.GetRotation(),F.At.GetTranslation(),F.At.GetScale3D()*double(F.Look.Tall)));
        for(int I=0;I<SlotCount;++I){const FLinearColor K=I?Clay::RGB(F.Look.Ink[I]):FLinearColor::White;Line[PaintAt+I]=FVector4f(K.R,K.G,K.B,1);}
        FMemory::Memzero(Line+PaintAt+SlotCount,(Texels-PaintAt-SlotCount)*sizeof(FVector4f));
    });
    Bump(Cost[1],Began);Began=FPlatformTime::Seconds();
    Half^=1;
    TArray<FUpdateTextureRegion2D> Regions;Regions.Add(FUpdateTextureRegion2D(0,Half*Most,0,0,Texels,N));
    // Somebody who was not there a frame ago has no motion yet.
    for(int Row=1;Row<N;++Row)if(Figures[Row].Fresh){Figures[Row].Fresh=false;Regions.Add(FUpdateTextureRegion2D(0,(1-Half)*Most+Row,0,Row,Texels,1));}
    const int Count=Regions.Num();auto* List=new FUpdateTextureRegion2D[Count];FMemory::Memcpy(List,Regions.GetData(),Count*sizeof(FUpdateTextureRegion2D));
    Bones->UpdateTextureRegions(0,Count,List,Texels*sizeof(FVector4f),sizeof(FVector4f),reinterpret_cast<uint8*>(Block),[](uint8* Data,const FUpdateTextureRegion2D* Areas){FMemory::Free(Data);delete[] Areas;});
    Paint->SetScalarParameterValue(TEXT("Half"),float(Half));Paint->SetScalarParameterValue(TEXT("Before"),float(1-Half));
    if(Mood){float Now=0,Then=0;if(Mood->GetScalarParameterValue(TEXT("Wind"),Now)&&Paint->GetScalarParameterValue(TEXT("Wind"),Then)&&!FMath::IsNearlyEqual(Now,Then,.004f))Paint->SetScalarParameterValue(TEXT("Wind"),Now);}
    ++Frame;
    Bump(Cost[2],Began);
}
void UIslandCrowd::Report()const
{
    int Total[Lods]={};int Instances=0;
    for(const auto& M:Meshes)
    {
        FString Line;const auto* Data=M.Value->GetRenderData();const auto* R=Racks.FindRef(M.Key).Get();const int Count=R?R->GetInstanceCount()-(Free.Contains(uint16(M.Key))?Free[uint16(M.Key)].Num():0):0;Instances+=Count;
        for(int L=0;L<Lods;++L){const int T=Data->LODResources[L].GetNumTriangles();Total[L]+=T*Count;Line+=FString::Printf(TEXT(" %d"),T);}
        UE_LOG(LogTideIsland,Display,TEXT("Folk part %d.%d x%d triangles%s"),M.Key>>8,M.Key&255,Count,*Line);
    }
    UE_LOG(LogTideIsland,Display,TEXT("Folk: %d people, %d parts in %d meshes, triangles if all near %d, middle %d, far %d. Game thread ms: %.3f in all, of that instances %.3f, bones %.3f, upload %.3f. Building %d meshes took %.1f, the worst frame after the start %.2f"),
        People(),Instances,Racks.Num(),Total[0],Total[1],Total[2],Acting,Cost[0],Cost[1],Cost[2],Meshes.Num(),Pressed,Slowest);
}
#if TIDE_TOOLS
static FAutoConsoleCommandWithWorld GReport(TEXT("Tide.CrowdStats"),TEXT("Meshes, triangles and timings of everybody on the island, into the log."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Crowd){It->Crowd->Report();if(It->Stage)It->Stage->Report();}}));
#endif
