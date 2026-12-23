#include "IslandArt.h"
#include "IslandCaptain.h"
#include "CoastalScene.h"
#include "IslandClay.h"
#include "IslandAvatar.h"
#include "Engine/DirectionalLight.h"
#include "TideIsland.h"
#include "Engine/SceneCapture2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "Camera/CameraComponent.h"

namespace Tide
{
bool BakeIllustration(AIslandCaptain& Captain,int Index)
{
#if !UE_BUILD_SHIPPING
    constexpr int PortraitCount=PortraitVariants;
    constexpr int WardrobeCount=96;
    const bool Plant=Captain.CaptureMode==TEXT("Plants");
    const int Total=Plant?192:CountKinds+PortraitCount+WardrobeCount;
    if(Index>=Total)return false;
    const bool Player=!Plant&&Index>=CountKinds+PortraitCount;
    const bool Portrait=!Plant&&!Player&&Index>=CountKinds;
    const bool Character=Portrait||Player;
    const int Id=Player?Index-CountKinds-PortraitCount:Portrait?Index-CountKinds:Index;
    auto* World=Captain.GetWorld();
    if(!World||!Captain.Scene)return false;
    const FVector Origin(250000,250000,1000);
    auto* Display=World->SpawnActor<AActor>();
    auto* Mesh=NewObject<UProceduralMeshComponent>(Display);
    Display->SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->RegisterComponent();
    Clay::Batch Art;Art.Detail=1;Art.SeasonId=0;Art.TileSeed=Id+73;
    if(Plant)
    {
        Art.Set(FVector::ZeroVector);Art.Detail=0;Art.SeasonId=Index/48;
        Art.TreeModel(FVector::ZeroVector,1.,(Index%48)/8,3);
        for(auto& V:Art.Pos)V+=Origin;
    }
    else if(Character)
    {
        Art.Set(FVector::ZeroVector);
        const auto Look=Avatar(Id);
        Art.Person(FVector::ZeroVector,0,0,0,Player?0:Look.Skin,Player?Id/16:Look.Coat,Player?(Id/4)%4:Look.Hair,Player?Id%4:Look.Hat,Player?25:Look.Age,Player,0);
        for(auto& V:Art.Pos)V+=Origin;
    }
    else
    {
        FTIPlace B;B.Kind=Id;B.Cell={0,0};B.Level=1;B.Style=0;B.Id=Id+73;B.Crop=Grain;B.Growth=99;B.Online=true;B.WaterDay=1;
        Art.Build(B,0,15);
        if(Id==Mill)Art.Fan({-127,0,312},25,184,true);
        if(Id==Wind)Art.Fan({-60,0,576},25,239,false);
        const FVector Offset=Origin-WorldAt(0,{0,0},2);
        for(auto& V:Art.Pos)V+=Offset;
    }
    Art.Bake(Mesh,Captain.Scene->Base,0,true);
    FBox Bounds(ForceInit);for(auto& V:Art.Pos)Bounds+=V;
    const double PortraitScale=Portrait?(Avatar(Id).Age<18?.74:Avatar(Id).Age>67?.94:1.):1.;
    const FVector Center=Player?Origin+FVector(0,0,99):Portrait?Origin+FVector(0,0,131*PortraitScale):Bounds.GetCenter();
    const FRotator OldSun=Captain.Scene->Sun->GetActorRotation();
    if(Character)Captain.Scene->Sun->SetActorRotation(FRotator(-43,156,0));
    auto* Camera=World->SpawnActor<ASceneCapture2D>();
    auto* Capture=Camera->GetCaptureComponent2D();
    auto* Texture=NewObject<UTextureRenderTarget2D>(Camera);
    constexpr int Resolution=768;
    Texture->ClearColor=FLinearColor::Black;
    Texture->InitCustomFormat(Resolution,Resolution,PF_B8G8R8A8,false);
    Texture->UpdateResourceImmediate(true);
    Capture->TextureTarget=Texture;
    Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;
    Capture->bAlwaysPersistRenderingState=false;
    Capture->CaptureSource=SCS_FinalColorLDR;
    Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Capture->ShowOnlyComponent(Mesh);
    Capture->ProjectionType=ECameraProjectionMode::Orthographic;
    Capture->OrthoWidth=Player?250.f:Portrait?float(155.*PortraitScale):float(FMath::Max3(Bounds.GetSize().X,Bounds.GetSize().Y,Bounds.GetSize().Z)*1.45+42.);
    Capture->bAutoCalculateOrthoPlanes=true;
    Capture->ShowFlags.SetAtmosphere(false);Capture->ShowFlags.SetFog(false);
    Capture->ShowFlags.SetMotionBlur(false);Capture->ShowFlags.SetBloom(false);
    Capture->ShowFlags.SetAntiAliasing(false);
    Capture->ShowFlags.SetContactShadows(false);
    Capture->ShowFlags.SetPostProcessing(true);
    Capture->PostProcessSettings=Captain.Lens->PostProcessSettings;
    Capture->PostProcessSettings.bOverride_VignetteIntensity=true;
    Capture->PostProcessSettings.VignetteIntensity=0;
    Capture->PostProcessBlendWeight=1;
    const FRotator R(Character?-8.:-26.,Character?156.:Plant?Index%8*45.:43.,0);
    Camera->SetActorLocationAndRotation(Center-R.Vector()*1700.,R);
    FlushRenderingCommands();
    Capture->CaptureScene();
    FlushRenderingCommands();
    TArray<FColor> Pixels;
    FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);
    const bool Read=Texture->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);
    if(Read)
    {
        auto* AlphaTarget=NewObject<UTextureRenderTarget2D>(Camera);
        AlphaTarget->ClearColor=FLinearColor(0,0,0,1);
        AlphaTarget->InitCustomFormat(Resolution,Resolution,PF_FloatRGBA,true);
        AlphaTarget->UpdateResourceImmediate(true);
        Capture->TextureTarget=AlphaTarget;Capture->CaptureSource=SCS_SceneColorHDR;
        Capture->CaptureScene();FlushRenderingCommands();
        TArray<FLinearColor> Mask;
        const bool HasMask=AlphaTarget->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Mask);
        for(int I=0;I<Pixels.Num();I++)
        {
            Pixels[I].A=HasMask&&Mask.IsValidIndex(I)?uint8(FMath::Clamp(1.f-Mask[I].A,0.f,1.f)*255.f):0;
            if(!Pixels[I].A)Pixels[I]=FColor::Transparent;
        }
        TArray64<uint8> Png;
        FImageUtils::PNGCompressImageArray(Resolution,Resolution,Pixels,Png);
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("ArtBake");
        IFileManager::Get().MakeDirectory(*Dir,true);
        const FString File=Dir/(Plant?FString(TEXT("Plant_")):Player?FString(TEXT("Wardrobe_")):Portrait?FString(TEXT("Portrait_")):FString(TEXT("Building_")))+FString::Printf(TEXT("%02d.png"),Plant?Index:Id);
        if(!FFileHelper::SaveArrayToFile(Png,*File)){UE_LOG(LogTideIsland,Error,TEXT("Art bake failed %s"),*File);}
        else {UE_LOG(LogTideIsland,Display,TEXT("Art bake %d/%d %s"),Index+1,Total,*File);}
    }
    Captain.Scene->Sun->SetActorRotation(OldSun);
    Camera->Destroy();Display->Destroy();
    return true;
#else
    return false;
#endif
}
}
