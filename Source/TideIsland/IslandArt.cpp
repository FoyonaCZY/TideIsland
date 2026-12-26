#include "IslandArt.h"
#include "IslandCaptain.h"
#include "CoastalScene.h"
#include "IslandClay.h"
#include "IslandBuildKit.h"
#include "IslandAvatar.h"
#include "IslandPose.h"
#include "IslandCommunityArt.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "IslandModules.h"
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
#if TIDE_TOOLS
    constexpr int PortraitCount=PortraitVariants;
    constexpr int WardrobeCount=96;
    constexpr int BuildCount=CountKinds*3; // every kind at levels 1, 2 and 3
    const bool Plant=Captain.CaptureMode==TEXT("Plants");
    const bool Community=Captain.CaptureMode==TEXT("CommunityArt");
    const bool Activity=Captain.CaptureMode==TEXT("Activities");
    FString SheetId;const auto* Owner=Captain.CaptureMode.Split(TEXT(":"),nullptr,&SheetId)?ModuleById(SheetId):nullptr;
    if(!Owner&&Captain.CaptureMode.StartsWith(TEXT("Sprites"))){UE_LOG(LogTideIsland,Error,TEXT("Unknown sprite module %s"),*SheetId);return false;}
    const int Total=Owner?Owner->Sprites():Activity?64:Community?24:Plant?192:BuildCount+PortraitCount+WardrobeCount;
    if(Index>=Total)return false;
    const bool Player=!Owner&&!Activity&&!Community&&!Plant&&Index>=BuildCount+PortraitCount;
    const bool Portrait=!Owner&&!Activity&&!Community&&!Plant&&!Player&&Index>=BuildCount;
    const bool Character=Portrait||Player||Activity;
    const int Id=Player?Index-BuildCount-PortraitCount:Portrait?Index-BuildCount:Activity||Community||Plant||Owner?Index:Index%CountKinds;
    auto* World=Captain.GetWorld();
    if(!World||!Captain.Scene)return false;
    const FVector Origin(250000,250000,1000);
    auto* Display=World->SpawnActor<AActor>();
    auto* Mesh=NewObject<UProceduralMeshComponent>(Display);
    Display->SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->RegisterComponent();
    Clay::Batch Art;Art.Detail=1;Art.SeasonId=0;Art.TileSeed=Id+73;
    if(Owner)
    {
        Art.Set(FVector::ZeroVector);Owner->Sprite(Index,Art);
        for(auto& V:Art.Pos)V+=Origin;
    }
    else if(Activity)
    {
        // Eight views of eight things people do, for judging held objects.
        static const Folk::EAct Acts[]={Folk::EAct::Serve,Folk::EAct::Sip,Folk::EAct::Phone,Folk::EAct::Hammer,Folk::EAct::Wok,Folk::EAct::Read,Folk::EAct::Carry,Folk::EAct::Photo};
        Art.Set(FVector::ZeroVector);
        Folk::DrawCharacter(Art,Folk::PortraitLook(8+Index/8*17),Folk::Act(Acts[Index/8],2.3,Index/8),FTransform::Identity);
        for(auto& V:Art.Pos)V+=Origin;
    }
    else if(Community)
    {
        const int Stage=Index%4;
        Clay::CommunityLandmark(Art,FVector::ZeroVector,Index/4,Stage,Stage==0,Stage==0?3:0,0);   // the site picture shows walls going up
        if(Stage){FTIPlace Mark;Mark.Id=Clay::Kit::LandmarkId+Index/4;Mark.Kind=Clay::Kit::LandmarkKind+Index/4;Mark.Level=Stage;Art.Set(FVector::ZeroVector);Clay::Kit::Moving(Art,Mark,1.);}
        for(auto& V:Art.Pos)V+=Origin;
    }
    else if(Plant)
    {
        Art.Set(FVector::ZeroVector);Art.SeasonId=Index/48;
        Art.TreeModel(FVector::ZeroVector,1.,(Index%48)/8,3);
        for(auto& V:Art.Pos)V+=Origin;
    }
    else if(Character)
    {
        Art.Set(FVector::ZeroVector);
        Folk::DrawCharacter(Art,Player?Folk::PlayerLook(Id/16,(Id/4)%4,Id%4):Folk::PortraitLook(Id),Folk::Still(Player?-1:Id),FTransform::Identity);
        for(auto& V:Art.Pos)V+=Origin;
    }
    else
    {
        FTIPlace B;B.Kind=Id;B.Cell={0,0};B.Level=1+Index/CountKinds;B.Style=0;B.Id=Id+73;B.Crop=Grain;B.Growth=99;B.Online=true;B.WaterDay=1;
        Art.Build(B,0,15);
        Clay::Kit::Moving(Art,B,1.);
        const FVector Offset=Origin-LotRoot(0,B).GetLocation();
        for(auto& V:Art.Pos)V+=Offset;
    }
    Art.Bake(Mesh,Captain.Scene->Base,0,true);
    FBox Bounds(ForceInit);for(auto& V:Art.Pos)Bounds+=V;
    // Children have larger heads: the frame grows with the head, so every face is about the same size.
    const Folk::FLook Sitter=Portrait?Folk::PortraitLook(Id):Folk::FLook();const double PortraitScale=double(Sitter.Tall)*(1+(Sitter.Head-1)*.72),FaceHeight=(119+28.*Sitter.Head)*Sitter.Tall;
    const FVector Center=Activity?Origin+FVector(0,0,93):Player?Origin+FVector(0,0,101.5):Portrait?Origin+FVector(0,0,FaceHeight):Bounds.GetCenter();
    auto* Camera=World->SpawnActor<ASceneCapture2D>();
    auto* Capture=Camera->GetCaptureComponent2D();
    auto* Texture=NewObject<UTextureRenderTarget2D>(Camera);
    constexpr int Resolution=768;
    Texture->ClearColor=FLinearColor::Black;
    Texture->InitCustomFormat(Resolution,Resolution,PF_B8G8R8A8,false);
    Texture->UpdateResourceImmediate(true);
    Capture->TextureTarget=Texture;
    Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;
    Capture->bAlwaysPersistRenderingState=true; // the finishing pass needs a view state
    Capture->CaptureSource=SCS_FinalColorLDR;
    Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Capture->ShowOnlyComponent(Mesh);
    // A very long lens: looks flat like an icon, but highlights and reflections still know where the eye is.
    constexpr double Narrow=8.;
    const double Width=Activity?240.f:Player?216.f:Portrait?float(128.*PortraitScale):float(FMath::Max3(Bounds.GetSize().X,Bounds.GetSize().Y,Bounds.GetSize().Z)*1.45+42.);
    const double Away=Width*.5/FMath::Tan(FMath::DegreesToRadians(Narrow*.5));
    Capture->ProjectionType=ECameraProjectionMode::Perspective;Capture->FOVAngle=float(Narrow);
    Capture->ShowFlags.SetAtmosphere(false);Capture->ShowFlags.SetFog(false);
    Capture->ShowFlags.SetMotionBlur(false);Capture->ShowFlags.SetBloom(false);
    Capture->ShowFlags.SetAntiAliasing(false);
    Capture->ShowFlags.SetContactShadows(false);
    Capture->ShowFlags.SetPostProcessing(true);
    Capture->PostProcessSettings=Captain.Lens->PostProcessSettings;
    Capture->PostProcessSettings.bOverride_VignetteIntensity=true;
    Capture->PostProcessSettings.VignetteIntensity=0;
    Capture->PostProcessBlendWeight=1;
    const FRotator R(Character?-8.:-26.,Activity?Index%8*45.:Player?150.:Character?156.:Plant?Index%8*45.:43.,0);
    Camera->SetActorLocationAndRotation(Center-R.Vector()*Away,R);
    Captain.Scene->Studio(true,float(Away+Width));
    if(Character)
    {
        // Faces get open light: the shadows of hats and hair stay, but soft.
        Captain.Scene->Sun->SetActorRotation(FRotator(-43,156,0));
        CastChecked<UDirectionalLightComponent>(Captain.Scene->Sun->GetLightComponent())->SetShadowAmount(.38f);
    }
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
        const FString File=Dir/(Owner?FString(Owner->Id())+TEXT("_"):Activity?FString(TEXT("Activity_")):Community?FString(TEXT("Community_")):Plant?FString(TEXT("Plant_")):Player?FString(TEXT("Wardrobe_")):Portrait?FString(TEXT("Portrait_")):FString(TEXT("Building_")))+FString::Printf(TEXT("%02d.png"),Player||Portrait?Id:Index);
        if(!FFileHelper::SaveArrayToFile(Png,*File)){UE_LOG(LogTideIsland,Error,TEXT("Art bake failed %s"),*File);}
        else {UE_LOG(LogTideIsland,Display,TEXT("Art bake %d/%d %s"),Index+1,Total,*File);}
    }
    Captain.Scene->Studio(false);
    Camera->Destroy();Display->Destroy();
    return true;
#else
    return false;
#endif
}
}
