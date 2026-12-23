#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "TideIsland.h"
#include "Engine/DirectionalLight.h"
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
        Direction->SetLightSourceAngle(2.6);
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
    KeyLight->SetIntensity(float(.29+p*3.15));
    KeyLight->SetLightColor(FLinearColor::LerpUsingHSV(RGB(0xbfcfff),RGB(0xffefd3),DayFactor)*(1.-Sunset)+RGB(0xffb06b)*Sunset);
    Fill->GetLightComponent()->SetIntensity(float(.45+.32*W));
    Fill->GetLightComponent()->SetLightColor(FLinearColor(.56f,.75f,1.f));
    Base->SetScalarParameterValue(TEXT("Ambient"),float(.135+DayFactor*.28));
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
    RenderPos.Reset();RenderYaw.Reset();
    Batch GroundMesh,Ocean,Scenery;
    GroundMesh.SeasonId=Scenery.SeasonId=Season;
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
        int i=GroundMesh.Vertex(W,V::UpVector,K);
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
    Batch Foam;Foam.Set(FVector::ZeroVector);Foam.SeasonId=Season;Foam.Reserve(2400);
    for(int I=0;I<36;I++)
    {
        double A=2*PI*I/36.;P Shore=FVector2D(8.0+13.0*FMath::Cos(A),16.5*FMath::Sin(A));
        if(Coast(Island,Shore)<.25)continue;
        Foam.Ring(WorldAt(Island,Shore,2),90.+14.*FMath::Sin(I*1.7),15,0xf4f0d3,8,A,A+1.55);
    }
    Foam.Bake(WeatherLayer,Base,0,false);
    Batch Clouds;Clouds.Set(FVector::ZeroVector);Clouds.Reserve(1600);
    for(int I=0;I<9;I++)
    {
        double A=2*PI*I/9.;P TilePos(6+FMath::Cos(A)*(15+I%3),FMath::Sin(A)*(14+I%4));
        V Cloud=WorldAt(Island,TilePos,1480.+I%3*90.);
        Clouds.Oval(Cloud,V(720.+I%3*90,340.+I%2*80,95.+I%3*35),0xf7fbf3,10,4,.18);
        Clouds.Oval(Cloud+V(370,-90,40),V(430,250,75),0xf7fbf3,9,3,.17);
    }
    Clouds.Bake(CloudLayer,Glass,0,false);
    // Vegetation and driftwood are embedded on the permanent terrain layer.
    FRandomStream R(9357+Island*17);
    Scenery.Set(V::ZeroVector);
    for(int i=0;i<9500;i++)
    {
        P Q(R.FRandRange(-10.f,26.f),R.FRandRange(-21.f,21.f));
        double D=Coast(Island,Q);
        if(D<.24)continue;
        P Dxy=Q-Pt(Cell(Q));
        if(FMath::Max(FMath::Abs(Dxy.X),FMath::Abs(Dxy.Y))<.414)continue;
        V At=WorldAt(Island,Q,1.5);
        if(D<1.34)
        {
            if(i%3==0)Scenery.Oval(At,{15.,10.,5.},i%2?0xffedc7:0xd6a67f,5,2);
            else if(i%5==0)Scenery.Stone(At,.31,i%9);
        }
        else if(i%16==0&&Season!=3)
            Scenery.Flowers(At,R.FRandRange(.37f,.73f),i%3==0?0xffc453:i%3==1?0xf4eada:0xe68867,i%5);
        else if(i%3==0&&Season!=3)Scenery.Grass(At,.63,i%7);
        else
        {
            const C K=Shade(Turf,.89+R.FRand()*.23);
            Scenery.Tri(At+V(-12,10,0),At+V(6,-21,0),At+V(10,8,0),K);
        }
    }
    for(int i=0;i<18;i++)
    {
        double a=2*PI*i/18;
        V At=Rad(a,R.FRandRange(16400.f,22300.f),-74)+V(3000,0,0);
        Scenery.Set(At,i*37.);
        Scenery.Oval({0,0,-91},{1120,865,225},0xf1d6a5,13,5,.46);
        Scenery.Oval({0,0,13},{880,655,214},Island==1?0x9ead68:0x65a979,12,4,.24);
        Scenery.Stone({206,63,135},6.2,i);
        Scenery.TreeModel({-227,172,169},.93,5,3);
        Scenery.TreeModel({-313,-86,151},1.38,1,4);
    }
    Scenery.Bake(GroundLayer,Base,1,true);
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




