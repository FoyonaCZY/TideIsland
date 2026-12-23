#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "TideIsland.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/TextureCube.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

using namespace Tide;
using namespace Tide::Clay;
ACoastalScene::ACoastalScene()
{
    PrimaryActorTick.bCanEverTick=false;
    static ConstructorHelpers::FObjectFinder<UTextureCube> SkyCube(TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap.DaylightAmbientCubemap"));
    SkyTexture=SkyCube.Object;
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
    AmbientSky=GetWorld()->SpawnActor<ASkyLight>();
    auto* Ambient=AmbientSky->GetLightComponent();
    Ambient->SetMobility(EComponentMobility::Movable);
    Ambient->SourceType=SLS_SpecifiedCubemap;
    Ambient->SetCubemap(SkyTexture);
    Ambient->SetIntensity(.48f);
    Ambient->bLowerHemisphereIsBlack=true;
    Ambient->SetLowerHemisphereColor(FLinearColor(.15f,.18f,.15f));
    Base->SetVectorParameterValue(TEXT("Tint"),FLinearColor::White);
    Glass->SetScalarParameterValue(TEXT("Opacity"),.39f);
    Sun=GetWorld()->SpawnActor<ADirectionalLight>(V::ZeroVector,FRotator(-44,-19,0));
    Fill=GetWorld()->SpawnActor<ADirectionalLight>(V::ZeroVector,FRotator(-55,144,0));
    for(auto* Light:{Sun.Get(),Fill.Get()})
    {
        auto* Direction=CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
        Direction->SetMobility(EComponentMobility::Movable);
        Direction->SetCastShadows(Light==Sun);
        Direction->SetDynamicShadowDistanceMovableLight(23000);
        Direction->SetDynamicShadowCascades(3);
        Direction->SetLightSourceAngle(4.2);
        Direction->ShadowSharpen=.18f;
        Direction->ContactShadowLength=.09f;
        Direction->ForwardShadingPriority = Light==Sun ? 1 : 0;
    }
    for(int i=0;i<15;i++)
    {
        auto* LampLight=NewObject<UPointLightComponent>(this);
        LampLight->SetupAttachment(RootComponent);
        LampLight->SetVisibility(false);
        LampLight->SetCastShadows(false);
        LampLight->SetLightColor(FLinearColor(1,.52,.21));
        LampLight->SetIntensity(950.f);LampLight->SetAttenuationRadius(510.f);LampLight->RegisterComponent();
        Lamps.Add(LampLight);
    }
}
void ACoastalScene::Light(const Tide::FSim& Sim,float Dt,bool Menu)
{
    LightTick+=Dt;
    auto& S=Sim.S;
    int Minute=Menu?565:S.Minute;
    if(Minute==LastMinute&&LightTick<.38)return;
    LastMinute=Minute;LightTick=0;
    double W=Menu?1.:S.Weather==Gale?.40:S.Weather==Showers?.56:S.Weather==Cloudy?.79:1.;
    double h=Minute/60.;
    double DayFactor=FMath::Clamp(.54+.66*FMath::Cos((h-12.45)*.306),0.,1.);
    const double p=DayFactor*W;
    double Sunset=FMath::Exp(-FMath::Square((h-18.15)/1.38))*.91;
    Sun->SetActorRotation(FRotator(-27.-32.*DayFactor,-45.+(h-6)*9.5,0));
    auto* KeyLight=Sun->GetLightComponent();
    KeyLight->SetIntensity(float(.13+p*3.6));
    KeyLight->SetLightColor(FLinearColor::LerpUsingHSV(RGB(0xbfcfff),RGB(0xffefd3),DayFactor)*(1.-Sunset)+RGB(0xffb06b)*Sunset);
    Fill->GetLightComponent()->SetIntensity(float(.11+.17*W));
    Fill->GetLightComponent()->SetLightColor(FLinearColor(.56f,.75f,1.f));
    Base->SetScalarParameterValue(TEXT("Ambient"),float(.022+DayFactor*.057));
    Base->SetScalarParameterValue(TEXT("Wind"),float(S.Weather==Gale?2.6:S.Weather==Showers?1.4:.7));
    AmbientSky->GetLightComponent()->SetIntensity(float(.11+.36*DayFactor*W));
    AmbientSky->GetLightComponent()->SetLightColor(FLinearColor::LerpUsingHSV(RGB(0x90acdb),RGB(0xfff2d7),DayFactor));
    CloudMaterial->SetScalarParameterValue(TEXT("Ambient"),float(.26+DayFactor*.74));
    CloudMaterial->SetScalarParameterValue(TEXT("Opacity"),float(Menu?.14:S.Weather==Gale?.38:S.Weather==Showers?.29:.17));
    Sea->SetScalarParameterValue(TEXT("Sun"),float(.18+DayFactor*(.56+.30*W)));
    Sea->SetScalarParameterValue(TEXT("SunGlow"),float(.18+DayFactor*.88));
    Glow->SetScalarParameterValue(TEXT("Ambient"),float(2.4-DayFactor*1.25));
    for(int i=0;i<Lamps.Num();++i)
    {
        Lamps[i]->SetVisibility(false);
        Lamps[i]->SetIntensity(float(3900.*(1.-DayFactor)));
    }
    if(h>17.55||h<6.6)
    {
        int n=0;
        for(auto& B:Sim.Here().Places)if(B.Ready()&&(B.Kind==Lamp||B.Kind==Market||B.Kind==Home||B.Kind==Inn||B.Kind==Beacon||B.Kind==Cafe||B.Kind==Hall))
        {
            auto* LightPtr=Lamps[n++].Get();
            V Q=WorldAt(Island,Pt(B.Cell),169)+FRotator(0,B.Turn*90.,0).RotateVector({-172,0,0});
            LightPtr->SetWorldLocation(Q);
            LightPtr->SetVisibility(true);
            if(n>=Lamps.Num())break;
        }
    }
}
void ACoastalScene::RebuildIsland(const Tide::FSim& Sim)
{
    Island=Sim.S.Local;Season=Sim.S.Season();Day=-1;Revision=-1;LastMinute=-1;
    SceneRevision=Sim.SceneRevision;LastPlan=-8;LastState=0;Keys.Reset();
    RenderPos.Reset();RenderYaw.Reset();RenderGait.Reset();DecorationKey=MAX_uint32;
    Batch GroundMesh,Ocean;
    GroundMesh.SeasonId=Season;
    GroundMesh.Reserve(178000); Ocean.Reserve(85000);
    const C Greens[]={0x91bf5e,0x7fb953,0xb9b457,0x9aa592};
    C Turf=Island==1?Mix(Greens[Season],0xcbbc52,.28):Island==2?Mix(Greens[Season],0x4ca393,.27):Greens[Season];
    if(Season==3)Turf=0xd8e1d8;
    auto VertexData=[&](P Q,C& Color,double& Depth)
    {
        double d=Coast(Island,Q);
        double Pattern=FMath::PerlinNoise2D(Q*.42)+FMath::PerlinNoise2D(Q*1.17)*.33;
        Depth=FMath::Max(0.,-d);
        C Land=Shade(Turf,1.+Pattern*.145+.027*FMath::Sin(Q.X*7+Q.Y*3));
        if(d>1.1)Land=Mix(0xeed397,Land,FMath::SmoothStep(1.12,1.85,d+Pattern*.18));
        else Land=Mix(0xf6dfad,0xdcb678,FMath::SmoothStep(.6,-.04,d)*.61);
        Color=Land;
        return WorldAt(Island,Q);
    };
    constexpr int Res=4;
    constexpr int Span=52*Res;
    for(int x=0;x<=Span;++x)
    for(int y=0;y<=Span;++y)
    {
        P Q(x/double(Res)-19.,y/double(Res)-26.);
        C K;
        double D;
        auto W=VertexData(Q,K,D);
        const P Ex(.025,0),Ey(0,.025);
        const V Nx=WorldAt(Island,Q+Ex)-WorldAt(Island,Q-Ex),Ny=WorldAt(Island,Q+Ey)-WorldAt(Island,Q-Ey);
        int i=GroundMesh.Vertex(W,V::CrossProduct(Nx,Ny).GetSafeNormal(),K);
        double WaterNoise=FMath::PerlinNoise2D(Q*.36)*.5;
        C Aqua=Mix(0x83e0cf,0x1bb2b6,FMath::SmoothStep(0.,2.65,D+WaterNoise*.45));
        Aqua=Mix(Aqua,0x187c9f,FMath::SmoothStep(1.4,6.8,D+WaterNoise*.8));
        Aqua=Mix(Aqua,0x235e8c,FMath::SmoothStep(5.,12.,D+WaterNoise));
        Ocean.Vertex({W.X,W.Y,0},V::UpVector,Aqua,{D,0});
        if(x&&y)
        {
            int a=i-Span-2,b=i-1,c=i,d=i-Span-1;
            if(D<2.)
            {
                GroundMesh.TriangleIndex(a,b,c);
                GroundMesh.TriangleIndex(a,c,d);
            }
            if(Coast(Island,Q)<2.5)
            {
                Ocean.TriangleIndex(a,b,c);Ocean.TriangleIndex(a,c,d);
            }
        }
    }
    // Extend the ocean outside the elevation mesh, keeping the contour pass local.
    const double x0=-19*Unit,x1=33*Unit,y0=-26*Unit,y1=26*Unit,bound=140000.;
    auto Deep=[&](double X,double Y,double A,double B)
    {
        int n=Ocean.Pos.Num();
        for(V W:{V(X,Y,0),V(A,Y,0),V(A,B,0),V(X,B,0)})Ocean.Vertex(W,V::UpVector,0x235e8c,{16,0});
        Ocean.TriangleIndex(n,n+1,n+2);Ocean.TriangleIndex(n,n+2,n+3);
    };
    Deep(-bound,-bound,x0,bound);Deep(x1,-bound,bound,bound);
    Deep(x0,-bound,x1,y0);Deep(x0,y1,x1,bound);
    GroundMesh.Bake(GroundLayer,Base,0,false);Ocean.Bake(OceanLayer,Sea,0,false);
    Batch Clouds;Clouds.Set(V::ZeroVector);Clouds.Reserve(13000);
    const P Positions[]={{-10,-18},{24,-21},{29,13},{-13,18},{8,25}};
    for(int I=0;I<UE_ARRAY_COUNT(Positions);I++)
    {
        const V At=WorldAt(Island,Positions[I],2700.+I%2*230.);
        const double Scale=.72+.17*(I%3);
        for(int J=0;J<7;J++)
        {
            const double A=J*2.39996;
            const V Offset(FMath::Cos(A)*(J?350.:0.),FMath::Sin(A)*225.,J%3*63.);
            Clouds.Oval(At+Offset*Scale,V(450.+J%3*58.,307.+J%2*75.,170.+J%3*39.)*Scale,J%2?0xe9eeea:0xf8f5e8,16,9,.035);
        }
    }
    Clouds.Bake(CloudLayer,CloudMaterial,0,false);
    LastLow=Sim.Low();
    CursorLayer->ClearAllMeshSections();GlassLayer->ClearAllMeshSections();GridLayer->ClearAllMeshSections();
    GridOn=false;
    RefreshTown(Sim);
}
void ACoastalScene::ResizeTown(int Count)
{
    while(Houses.Num()<Count)Houses.Add(MakeLayer());
    for(int i=Count;i<Houses.Num();i++){Houses[i]->SetVisibility(false);Houses[i]->ClearAllMeshSections();}
    Keys.SetNumZeroed(Count);
}
void ACoastalScene::RefreshTown(const Tide::FSim& Sim)
{
    auto& L=Sim.Here();
    RefreshMeadow(Sim);
    int n=L.Places.Num();ResizeTown(n);
    for(int i=0;i<n;i++)
    {
        auto& B=L.Places[i];
        int RoadMask=0;
        if(IsRoad(B.Kind))for(int d=0;d<4;++d)
        {
            auto* Other=L.At(B.Cell+Cardinal[d]);
            if(Other&&IsRoad(Other->Kind))RoadMask|=(1<<d);
        }
        int Code=int(uint32(B.Id)*72677u+uint32(B.Kind)*1411u+uint32(B.Hours*73+B.Level*311+B.Turn*17+B.Style+B.Online*17+B.Growth*41+(B.Crop+1)*1105+RoadMask*547+B.WaterDay*59+Season*11003));
        if(Keys[i]==Code&&Code)continue;
        Keys[i]=Code;
        Batch Plot;
        Plot.SeasonId=Season;Plot.TileSeed=B.Id;
        Plot.Build(B,Island,RoadMask);
        Houses[i]->SetVisibility(true);
        Plot.Bake(Houses[i],Base,0,!IsRoad(B.Kind)||B.Kind==Lamp);
    }
    Batch Wild;Wild.SeasonId=Season;Wild.Detail=0;Wild.Reserve(210000);
    for(auto& N:L.Nodes)Wild.Object(N,Island,Sim.S.Day,Sim.Low());
    Wild.Bake(WildLayer,Base);
    Day=Sim.S.Day;LastLow=Sim.Low();Revision=Sim.Revision;
    LastState=-1;LastPlan=-8;
}
void ACoastalScene::Sync(AIslandCaptain& Captain,float Dt)
{
    auto& G=Captain.Game;
    if(SceneRevision!=G.SceneRevision||Island!=G.S.Local||Season!=G.S.Season())RebuildIsland(G);
    else if(Revision!=G.Revision||Day!=G.S.Day||LastLow!=G.Low())RefreshTown(G);
    Light(G,Dt,!Captain.IsPlaying);
    Animate(Captain,Dt);
    NudgeOcclusion(Captain);
    Preview(Captain);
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
        bool Hidden=Cpt.IsPlaying&&Cpt.Page==EPage::Play&&Back>0.12&&Back<(B.Kind==Mill||B.Kind==Beacon||B.Kind==Apt?1.57:.96)&&FMath::Abs(F.X*R.Y-F.Y*R.X)<.45;
        Houses[i]->SetMaterial(0,Hidden?Glass.Get():Base.Get());
    }
}
