#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "IslandBuildKit.h"
#include "IslandInside.h"
#include "IslandCommunityArt.h"

// Machines that turn and the line of somebody who fishes. Everything that flies, falls or walks on four legs: IslandFx*.cpp.
using namespace Tide;
using namespace Tide::Clay;

void ACoastalScene::AddLife(AIslandCaptain& Captain,Batch& B,double Time)
{
    const auto& S=Captain.Game.S;
    auto& L=Captain.Game.Here();
    // Only what the camera can see: a lot is a ball of a certain size, the picture a cone around the line of sight.
    V Eye=V::ZeroVector,Ahead=V::ForwardVector;double Cone=PI;
    if(const auto* PC=Captain.GetWorld()->GetFirstPlayerController())if(const auto* View=PC->PlayerCameraManager.Get())
    {
        Eye=View->GetCameraLocation();Ahead=View->GetCameraRotation().Vector();const double Half=FMath::Tan(FMath::DegreesToRadians(View->GetFOVAngle()*.5));Cone=FMath::Atan(Half*1.16)+.05; // to the corner of a wide picture
    }
    auto Shown=[&](const V& At,double Radius){const V To=At-Eye;const double Far=To.Size();return Far<Radius*2||FMath::Acos(FMath::Clamp(FVector::DotProduct(To,Ahead)/Far,-1.,1.))<Cone+FMath::Asin(FMath::Min(.99,Radius/Far));};
    for(const auto& Site:Landmarks(Captain.Game,Island))if(Site.Ready()){B.Set(WorldAt(Island,Pt(Site.Cell),2));Kit::Moving(B,Site,Time);}   // sprinklers and crabs of the joint projects
    for(const auto& Site:L.Places)if(Site.Ready()&&!IsRoad(Site.Kind)&&!Inside::Bare(Site.Id)&&Shown(LotRoot(Island,Site).GetLocation(),Large(Site.Kind)?1400:620)) // what moves in and on an open house is drawn by the room
    {
        B.Set(LotRoot(Island,Site).GetLocation(),Site.Turn*90.);
        Kit::Moving(B,Site,Site.Online?Time:0.);   // a wheel without power stands still, it does not vanish
    }
    B.Set(V::ZeroVector);
}
