#include "CoastalScene.h"
#include "IslandClimate.h"
#include "IslandCrowd.h"
#include "IslandStage.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "IslandBuildKit.h"
#include "IslandFlag.h"
#include "IslandCommunityArt.h"
#include "IslandFlora.h"
#include "IslandFx.h"
#include "IslandHarbour.h"
#include "IslandInside.h"
#include "IslandLines.h"
#include "IslandRoads.h"
#include "IslandTraffic.h"
#include "TideIsland.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

using namespace Tide;
using namespace Tide::Clay;
ACoastalScene::ACoastalScene()
{
    PrimaryActorTick.bCanEverTick=false;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Shore"));
    auto Layer=[this](const TCHAR* Name)
    {
        auto* Part=CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        Part->SetupAttachment(RootComponent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        return Part;
    };
    GroundLayer=Layer(TEXT("Grassland"));OceanLayer=Layer(TEXT("Ocean"));WildLayer=Layer(TEXT("Wild"));
    MeadowLayer=Layer(TEXT("Meadow"));
    PeopleLayer=Layer(TEXT("Neighbors"));MotionLayer=Layer(TEXT("Boats"));LightsLayer=Layer(TEXT("Lanterns"));
    CursorLayer=Layer(TEXT("Cursor"));GridLayer=Layer(TEXT("Parcels"));PlayerLayer=Layer(TEXT("Captain"));
    WeatherLayer=Layer(TEXT("Weather"));CloudLayer=Layer(TEXT("Clouds"));GlassLayer=Layer(TEXT("Ghost"));
    FeatureLayer=Layer(TEXT("Features"));FeatureMotion=Layer(TEXT("FeatureMotion"));
}
UProceduralMeshComponent* ACoastalScene::MakeLayer(FName Name)
{
    auto* Part=NewObject<UProceduralMeshComponent>(this,Name);
    Part->SetupAttachment(RootComponent);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
    Part->RegisterComponent();
    return Part;
}
void ACoastalScene::BeginPlay()
{
    Super::BeginPlay();
    auto Material=[&](const TCHAR* Path)
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,Path);
        if(!M){UE_LOG(LogTideIsland,Error,TEXT("Missing material %s"),Path);M=UMaterial::GetDefaultMaterial(MD_Surface);}
        return UMaterialInstanceDynamic::Create(M,this);
    };
    Base=Material(TEXT("/Game/Materials/M_Clay.M_Clay"));
    Sea=Material(TEXT("/Game/Materials/M_Lagoon.M_Lagoon"));
    Glow=Material(TEXT("/Game/Materials/M_Lantern.M_Lantern"));
    Glass=Material(TEXT("/Game/Materials/M_Silhouette.M_Silhouette"));
    CloudMaterial=Material(TEXT("/Game/Materials/M_Cloud.M_Cloud"));
    SetupLight();
    Fx=UIslandFx::Start(*this);
}
void ACoastalScene::RebuildIsland(const Tide::FSim& Sim)
{
    Island=Sim.S.Local;Season=Sim.S.Season();Day=-1;Revision=-1;LastMinute=-1;
    SceneRevision=Sim.SceneRevision;LastPlan=-8;LastState=0;Keys.Reset();Shady.Reset();
    if(Crowd)Crowd->Clear();if(Stage)Stage->Clear();RenderPos.Reset();Staged=false;RenderYaw.Reset();RenderGait.Reset();GuestPos.Reset();GuestYaw.Reset();GuestGait.Reset();DecorationKey=MAX_uint32;PlanningGridKey=MAX_uint32;
    const double Began=FPlatformTime::Seconds();
    BuildShore(Sim);
    BuildClouds();
    LastLow=Sim.Low();
    CursorLayer->ClearAllMeshSections();GlassLayer->ClearAllMeshSections();GridLayer->ClearAllMeshSections();
    GridOn=false;
    const double Coast0=FPlatformTime::Seconds();RefreshTown(Sim);
    UE_LOG(LogTideIsland,Display,TEXT("Island built: %d places, shore %.0f ms, town %.0f ms"),Sim.Here().Places.Num(),(Coast0-Began)*1000.,(FPlatformTime::Seconds()-Coast0)*1000.);
}
void ACoastalScene::ResizeTown(int Count)
{
    while(Houses.Num()<Count)Houses.Add(MakeLayer());
    for(int i=Count;i<Houses.Num();i++){Houses[i]->SetVisibility(false);Houses[i]->ClearAllMeshSections();}
    Keys.SetNumZeroed(Count);
}
bool ACoastalScene::RefreshHouse(const Tide::FSim& Sim,int i,bool Again)
{
    const auto& B=Sim.Here().Places[i];const bool Shut=Furled(Sim,Island,uint32(B.Id));
    int Code=int(uint32(B.Id)*72677u+uint32(B.Kind)*1411u+uint32(B.Hours*73+B.Level*311+B.Turn*17+B.Style+B.Online*17+(B.Kind==Field?Flora::CropStage(B.Crop,B.Growth):B.Growth)*41+(B.Crop+1)*1105+B.WaterDay*59+Season*11003)+uint32(FMap::Id(B.Cell))*7907u);
    {const P Mid=MiddleOf(B);for(double X:{-.45,0.,.45})for(double Y:{-.45,.45})Code=Code*31+FMath::RoundToInt32(Ground(Island,Mid+P(X,Y)));}   // the land around it may have been levelled
    Code+=int(Kit::FlagStamp()*40961u);
    if(Shut&&Shady.Contains(B.Id))Code+=50021;
    const int Scar=Fx?Fx->Scar(Sim,B):0;Code+=Scar*90001;           // a fire: black walls, or only ash
    Kit::Joins=0;
    if(B.Kind==Pier&&Coast(Island,Pt(B.Cell))<.6)
    {
        // A boardwalk goes on towards every neighbour one can walk to: more boards, a bungalow, a quay, the beach. Bits as in Kit::ESide.
        constexpr int Ways[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
        for(int I=0;I<4;++I){const FIntPoint Q=B.Cell+QuarterTurn({Ways[I][0],Ways[I][1]},B.Turn);const auto* Next=Sim.Here().At(Q);const int Site=Next?Plans[Next->Kind].Site:-1;if(Next?Next->Kind==Pier||(Next->Kind!=Landfill&&Next->Kind!=Mangrove&&(Site!=OnWater||Next->Cell+QuarterTurn({-1,0},Next->Turn)==B.Cell)):Coast(Island,Pt(Q))>.45)Kit::Joins|=1<<I;}
        Code=Code*17+Kit::Joins;
    }
    if(Keys[i]==Code&&Code&&!Again)return false;
    Batch Plot;
    Plot.SeasonId=Season;Plot.TileSeed=B.Id;Plot.Instanced=true;Plot.Furled=Shut;
    if(Scar==Fx::Ashes){Kit::DropLife(B);Fx->Ruin(Plot,B);}
    else if(Scar==Fx::Soaking){FTIPlace Bare=B;Bare.Hours=0;Plot.Build(Bare,Island,0);}     // no scaffold while the hoses are still out
    else Plot.Build(B,Island,0);
    if(Plot.Shades&&!Shady.Contains(B.Id)){Shady.Add(B.Id);if(Shut)Code+=50021;}
    Keys[i]=Code;
    if(!OpenTile(B.Kind)&&!Flora::Planted(B.Kind)&&Flora)Trimmed|=Flora->Survey(B,Island,Plot,LotRoot(Island,B));
    if(Kit::LifeOf(B))Plot.Occlude(.75,LotRoot(Island,B).GetLocation().Z-2.);
    if(Scar&&Scar!=Fx::Ashes)Fx->Char(Plot,B,Scar);
    Houses[i]->SetVisibility(true);
    Plot.Bake(Houses[i],Base,0,true);
    return true;
}
// Before the wind comes the shades of the town go down one after the other, and up again when it is over. One house a frame.
void ACoastalScene::Shades(const Tide::FSim& Sim)
{
    const int Turn=FurlTurn(Sim,Island);if(Turn==Furl)return;
    const auto& L=Sim.Here();for(int i=0;i<L.Places.Num()&&i<Keys.Num();i++)if(Shady.Contains(L.Places[i].Id)&&RefreshHouse(Sim,i))return;
    Furl=Turn;
}
void ACoastalScene::RefreshTown(const Tide::FSim& Sim)
{
    auto& L=Sim.Here();
    // At the start of an island the meadow waits until the houses have said what they leave open. Later it only looks again when one of them changed.
    const bool Early=DecorationKey!=MAX_uint32;if(Early)RefreshMeadow(Sim);else if(!Flora)Flora=UIslandFlora::Start(*this);Trimmed=false;
    if(!Streets)Streets=UIslandStreets::Start(*this);
    Streets->Refresh(Sim);
    PaintWear(Sim);
    if(!Harbour)Harbour=UIslandHarbour::Start(*this);
    Harbour->Refresh(Sim);
    if(!Traffic)Traffic=UIslandTraffic::Start(*this);
    Traffic->Refresh(Sim);
    if(!Lines)Lines=UIslandLines::Start(*this);
    const auto Marks=Landmarks(Sim,Island);
    int n=L.Places.Num();ResizeTown(n+Marks.Num());
    for(int i=0;i<n;i++)
    {
        auto& B=L.Places[i];
        // Streets are drawn by the district, see IslandRoads.cpp.
        if(IsRoad(B.Kind)){if(Keys[i]!=1){Keys[i]=1;Kit::DropLife(B);Houses[i]->SetVisibility(false);Houses[i]->ClearAllMeshSections();}continue;}
        RefreshHouse(Sim,i);
    }
    if(!Early||Trimmed)RefreshMeadow(Sim);
    Lines->Refresh(Sim);                                    // after the houses: it asks how high the roofs are
    Furl=FurlTurn(Sim,Island);
    // Joint projects follow the places, one layer each.
    for(int i=0;i<Marks.Num();++i)
    {
        const auto& B=Marks[i];const auto& Project=Sim.S.CommunityProjects[B.Kind-Kit::LandmarkKind];
        const bool Shut=Furled(Sim,Island,uint32(B.Id));const int Code=B.Id*64+Project.Stage*8+Project.Funded+Project.HoursRemaining*4096+Shut*77003;
        if(Keys[n+i]==Code)continue;
        Keys[n+i]=Code;
        Batch Mark;Mark.Instanced=true;Mark.Furled=Shut;CommunityLandmark(Mark,WorldAt(Island,Pt(B.Cell),2),Project.Id,Project.Stage,Project.Funded,Project.HoursRemaining,Season);
        Houses[n+i]->SetVisibility(true);Mark.Bake(Houses[n+i],Base,0,true);
    }
    RefreshWild(Sim);
    Batch Features;Features.SeasonId=Season;
    for(auto* Module:Modules()){Features.Set(V::ZeroVector);Features.Surf=ESurf::Paint;Features.Sway=0;Module->Decorate(Sim,Features);}
    Features.Bake(FeatureLayer,Base);
    Day=Sim.S.Day;LastLow=Sim.Low();Revision=Sim.Revision;
    LastState=-1;LastPlan=-8;
}
void ACoastalScene::Sync(AIslandCaptain& Captain,float Dt)
{
    auto& G=Captain.Game;
    if(Fx)Fx->Before(Captain);
    if(Kit::Hoist(G.S.Nation))Revision=-1;   // another flag: whoever has it on the wall or on a pole is built again
    if(SceneRevision!=G.SceneRevision||Island!=G.S.Local||Season!=G.S.Season())RebuildIsland(G);
    else if(Revision!=G.Revision||Day!=G.S.Day||LastLow!=G.Low()){if(Shaped!=LandStamp(Island))BuildShore(G);RefreshTown(G);}
    else Shades(G);
    Light(G,Dt,!Captain.IsPlaying,Captain.Designing());
    DressLens(Captain,Dt);
    Animate(Captain,Dt);
    NudgeOcclusion(Captain);
    Preview(Captain,Dt);
}
void ACoastalScene::NudgeOcclusion(AIslandCaptain& Cpt)
{
    auto& L=Cpt.Game.Here();
    P F= P(FMath::Cos(Cpt.LiveYaw*PI/180.),FMath::Sin(Cpt.LiveYaw*PI/180.));
    for(int i=0;i<L.Places.Num();i++)
    {
        auto& B=L.Places[i];
        if(OpenTile(B.Kind)||B.Kind==Fence)continue;
        P R=Pt(B.Cell)-Cpt.Game.S.Player;
        double Back=-FVector2D::DotProduct(R,F);
        bool Hidden=Cpt.IsPlaying&&Cpt.Page==EPage::Play&&Back>0.12&&Back<Kit::HidesBehind(B)&&FMath::Abs(F.X*R.Y-F.Y*R.X)<.45;
        Hidden|=Cpt.Planning()&&Cpt.Carry==B.Id; // it hangs on the pointer now
        auto* Thin=Tide::Inside::Coat(B.Id); // dissolves while somebody looks into the shop behind it
        Houses[i]->SetMaterial(0,Thin?Thin:Hidden?static_cast<UMaterialInterface*>(Glass.Get()):Base.Get());
    }
    const auto Marks=Landmarks(Cpt.Game,Island);
    for(int i=0;i<Marks.Num()&&L.Places.Num()+i<Houses.Num();i++)
    {
        const P R=Pt(Marks[i].Cell)-Cpt.Game.S.Player;const double Back=-FVector2D::DotProduct(R,F);
        const bool Hidden=Cpt.IsPlaying&&Cpt.Page==EPage::Play&&Back>0.12&&Back<Kit::HidesBehind(Marks[i])&&FMath::Abs(F.X*R.Y-F.Y*R.X)<.45;
        Houses[L.Places.Num()+i]->SetMaterial(0,Hidden?Glass.Get():Base.Get());
    }
}
