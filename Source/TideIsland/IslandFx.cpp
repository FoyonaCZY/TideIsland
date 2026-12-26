#include "IslandFx.h"
#include "CoastalScene.h"
#include "IslandBuildProps.h"
#include "IslandAlarms.h"
#include "IslandCaptain.h"
#include "IslandFestival.h"
#include "IslandFestivalSite.h"
#include "IslandFlora.h"
#include "IslandInside.h"
#include "IslandRoads.h"
#include "IslandShops.h"
#include "IslandSound.h"
#include "IslandStorm.h"
#include "IslandTown.h"
#include "IslandTraffic.h"
#include "TideIsland.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"

// Pools of particles that run on the graphics card, and what the town answers when something happens.
using namespace Tide;
using namespace Tide::Clay;

int32 GTideFx=255;
static int32 GTideFxCost=0;
static FAutoConsoleVariableRef CTideFx(TEXT("Tide.Fx"),GTideFx,TEXT("Effect layers: 1 events, 2 shops and festivals, 4 weather, 8 animals, 16 plan, 32 machines. 255 all, 0 none."));
static FAutoConsoleVariableRef CTideFxCost(TEXT("Tide.FxCost"),GTideFxCost,TEXT("1 logs what the effects cost on the game thread every 300 frames."));

namespace
{
enum EPool : int {PAir,PSteady,PBlaze,PRain,PStorm,PBits,PLoops=PBits+int(Fx::EBit::Count),PoolCount=PLoops+int(Fx::EBit::Count)};
constexpr double Everlasting=1.e7;
inline float Paint(C K){return float(K&0xffffff);}
inline double Ease(double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);}
// How much a strip of colour differs from strip to strip: brand, its light and dark relatives, white and yellow.
C PaperTint(C Brand,int I)
{
    switch(I%6){case 0:case 3:return Brand;case 1:return Mix(Brand,0xffffff,.55);case 2:return 0xffffff;case 4:return 0xffc53d;default:return Mix(Brand,0x1b2f4a,.25);}
}
}

namespace Tide::Fx
{
C Festive(int I){static constexpr C Party[]={0xff5b6e,0xffc53d,0x2fd0b8,0x4a9bff,0xb884ff,0xff8a3a};return Party[((I%6)+6)%6];}
EBit BitOf(int Item)
{
    switch(Item)
    {
    case Tide::Grain:return EBit::Grain;case Tide::Carrot:return EBit::Carrot;case Tide::Tomato:return EBit::Tomato;case Tide::Cotton:return EBit::Cotton;case Tide::Pumpkin:return EBit::Pumpkin;case Tide::Melon:return EBit::Melon;
    case Tide::Fish:return EBit::Fish;case Tide::Crab:case Tide::Shell:case Tide::Pearl:return EBit::Shell;case Tide::Timber:return EBit::Log;case Tide::Rock:return EBit::Stone;case Tide::Berry:return EBit::Berry;
    default:return EBit::Parcel;
    }
}
FVector FMote::Path(double T)const
{
    const double E=Drag>.01f?(1.-FMath::Exp(-Drag*T))/Drag:T;
    FVector Q=FVector(Speed)*E;Q.Z-=Drag>.01f?Weight/Drag*(T-E):.5*Weight*T*T;return Q;
}
C BrandOf(const FTIPlace& B)
{
    // The same choice the building kit makes for signs and awnings.
    const int Brand=((B.Cell.X+B.Cell.Y*2)%3+3)%3;
    static constexpr C Bread[]={Kit::Yellow,Kit::Coral,Kit::Teal},Cup[]={0x1f9b77,0xb8693c,0x3f6fc4},Crab0[]={0xf0483e,0x2f74d8,0xff8a2e},Gift[]={Kit::Coral,Kit::Teal,0x8a74e0},Fire[]={0xff6a2b,0xffb02e,0xe8443a};
    switch(B.Kind)
    {
    case Bakery:return Bread[Brand];case Cafe:return Cup[Brand];case Kitchen:return Crab0[Brand];case GiftShop:return Gift[Brand];case Barbecue:return Fire[Brand];
    case JuiceBar:return 0xff8fb4;case Market:return 0xff7a2f;case Inn:case Hotel:return 0x3d8bff;case Museum:case Pier:case Fishery:case Station:return 0x2c9fd8;case SurfShop:case Beach:return 0x12b5a6;
    case Cinema:return 0xee4335;case Ferris:return 0xff6b9d;case School:return 0xffc53d;case Clinic:return 0x35c3a2;case Farm:case Field:case Greenhouse:case Orchard:case Ranch:case Coop:case Hive:return 0x7fbf4d;
    default:return Kit::Teal;
    }
}
// Little things with a real shape. Modelled in cm at the size they usually have, white parts take the tint.
void Model(Batch& M,EBit Kind)
{
    using namespace Kit;
    constexpr C W=0xffffff;
    auto Bent=[&](double Wide,double Long,double Curl,int Steps)
    {
        for(int I=0;I<Steps;++I)
        {
            const double A=(double(I)/Steps-.5)*Long,B=(double(I+1)/Steps-.5)*Long,Za=Curl*FMath::Square(2.*A/Long),Zb=Curl*FMath::Square(2.*B/Long);
            M.Quad({A,-Wide*.5,Za},{B,-Wide*.5,Zb},{B,Wide*.5,Zb},{A,Wide*.5,Za},W);
        }
    };
    switch(Kind)
    {
    case EBit::Paper:Bent(11,27,5,3);break;
    case EBit::Petal:
    {
        // A petal: narrow where it sat, round and notched at the end, a shallow boat.
        const V Q[]={V(-9,0,1.6),V(-4,-4.4,1.4),V(3,-6.6,2.4),V(8.6,-4.4,3.6),V(7.2,0,1.8),V(8.6,4.4,3.6),V(3,6.6,2.4),V(-4,4.4,1.4)};for(int I=0;I<8;++I)M.Gradient(V(1,0,0),Q[I],Q[(I+1)%8],0xf7dfe5,I==0?0xeec2cd:W,I==7?0xeec2cd:W);break;
    }
    case EBit::Leaf:
        // Folded along the rib, with a stalk.
        for(double E:{-1.,1.}){const V Q[]={V(-12,0,0),V(-6,E*5.4,2.6),V(1.5,E*7.4,4),V(8.5,E*4.6,3.6),V(14.5,0,2.4)};for(int I=0;I<4;++I){const C K0=E<0?C(W):C(0xdadada);if(E<0)M.Gradient(V(1,0,.6),Q[I],Q[I+1],0xd2d2d2,K0,K0);else M.Gradient(V(1,0,.6),Q[I+1],Q[I],0xc4c4c4,K0,K0);}}M.Tri(V(-12,-.7,0),V(-18,0,1),V(-12,.7,0),0xb8a890);break;
    case EBit::Coin:
    {
        const FSkin Gold(M,ESurf::Metal);const FSpot Edge(M,V(0,0,0),FRotator(0,0,0));
        Lathe(M,V(0,0,-2.6),{{0,0,0xffd35c},{15,0,0xffd35c},{19,0,0xffc233},{20,1.2,0xf0a51e},{20,4,0xf0a51e},{19,5.2,0xffc233},{15,5.2,0xffd35c},{14.4,4.3,0xf7b52c},{0,4.3,0xffcf52}},18);
        const FSkin Mark0(M,ESurf::Metal);for(double E:{-1.,1.})Soft(M,V(-5,E*3.6,2.2),{10,2.6,2},0xfff0b0,FRotator(0,E*32,0),.6);Soft(M,V(4,0,2.2),{13,2.8,2},0xfff0b0,FRotator::ZeroRotator,.6);for(double X:{0.,5.})Soft(M,V(X,0,2.2),{2.6,11,2},0xfff0b0,FRotator::ZeroRotator,.6);break;
    }
    case EBit::Clod:M.Surf=ESurf::Soil;M.TileSeed=5;M.Oval(V::ZeroVector,V(8,6.5,5.5),W,6,4,.35);break;
    case EBit::Chip:M.Surf=ESurf::Wood;Soft(M,V::ZeroVector,{17,6,3},W,FRotator::ZeroRotator,.8);break;
    case EBit::Parcel:
        M.Surf=ESurf::Plastic;Soft(M,V(0,0,15),{38,32,30},0xd3a469,FRotator::ZeroRotator,1.6);Soft(M,V(0,0,15.4),{38.6,7,30.4},0xf0dcb4,FRotator::ZeroRotator,1);Soft(M,V(-19.2,9,19),{.8,11,9},W,FRotator::ZeroRotator,.3);Soft(M,V(8,-9,30.3),{12,9,.8},Teal,FRotator::ZeroRotator,.3);break;
    case EBit::Grain:for(int I=0;I<5;++I)WheatEar(M,V((I-2)*1.6,FMath::Abs(I-2)*-1.,-19),V((I-2)*6.,(I%2-.5)*5,8),.62,I%2?0xf0bd45:0xe2a832);{const FSkin Band0(M,ESurf::Cloth);Lathe(M,V(0,0,-10),{{5,0,Coral},{5,4,Coral}},8);}break;
    case EBit::Carrot:Lathe(M,V(0,0,-20),{{.4,0,0xe8691d},{5,9,0xf47b22},{8,24,0xff8d2e},{7,29,0xff8d2e},{0,31,0xe07a22}},9);for(int I=0;I<5;++I)Worm(M,{{V(0,0,10),1.6,0x4f9c3a},{Rad(I*1.257,4,20),1.8,0x63b545},{Rad(I*1.257,8,28),.2,0x7cc95a}},4);break;
    case EBit::Tomato:M.Oval(V::ZeroVector,V(12,12,10.5),0xe8402f,10,7);for(int I=0;I<5;++I)M.Tri(V(0,0,11),Rad(I*1.257-.3,3,10.6),Rad(I*1.257,9,9),0x4f9c3a);Kit::Spark(M,V(0,0,12),1.6,0x4f9c3a);break;
    case EBit::Cotton:M.Surf=ESurf::Cloth;for(int I=0;I<4;++I)M.Oval(Rad(I*PI*.5,6,2),V(8,8,7.5),0xfbfaf4,7,5);M.Oval(V(0,0,7),V(7,7,6),0xffffff,7,5);for(int I=0;I<4;++I)M.Tri(V(0,0,-7),Rad(I*PI*.5+.5,12,0),Rad(I*PI*.5+1.1,12,0),0x7a5a3c);break;
    case EBit::Pumpkin:for(int I=0;I<7;++I)M.Oval(Rad(I*PI/3.5,7,0),V(9,9,11),I%2?0xf28a1f:0xff9a2c,7,6);Worm(M,{{V(0,0,8),3,0x5f8f3a},{V(1,1,15),2.2,0x5f8f3a},{V(4,2,18),1.6,0x7aa84a}},5);break;
    case EBit::Melon:M.Oval(V::ZeroVector,V(14,14,13),0xd9d68a,11,8);for(int I=0;I<6;++I)M.Oval(Rad(I*PI/3,3.2,0),V(11.6,11.6,12.7),0xc6cf79,8,6);Worm(M,{{V(0,0,12),1.8,0x6f8f3a},{V(3,0,18),1.4,0x6f8f3a}},4);break;
    case EBit::Fish:
        M.Surf=ESurf::Plastic;Worm(M,{{V(-24,0,0),.4,0xc4d6de},{V(-15,0,0),7,0x6fa9c8},{V(0,0,0),9.4,0x4f93bb},{V(15,0,0),5,0x6fa9c8},{V(22,0,0),1.6,0x8fc0d6}},8,V(1,.62,1.12));
        M.Tri(V(20,0,0),V(33,0,11),V(29,0,0),0x3f7fa6);M.Tri(V(20,0,0),V(29,0,0),V(33,0,-11),0x3f7fa6);M.Tri(V(-4,0,9),V(9,0,14),V(9,0,6),0x3f7fa6);for(double E:{-1.,1.}){Kit::Spark(M,V(-17,E*4.2,2.4),1.9,0xffffff);Kit::Spark(M,V(-17.6,E*5.1,2.5),1.2,0x17212a);M.Tri(V(-6,E*5.6,0),V(4,E*11,-3),V(3,E*5,-3),0x8fc0d6);}break;
    case EBit::Log:M.Surf=ESurf::Wood;M.Tube(V(-19,0,0),V(19,0,0),7,7,0x9a6a42,9);for(double E:{-1.,1.})M.Tube(V(E*19,0,0),V(E*19.6,0,0),5.6,5.6,0xe2b888,9);break;
    case EBit::Stone:M.Surf=ESurf::Stone;M.TileSeed=11;M.Oval(V::ZeroVector,V(11,9,8),0xa9b0b4,7,5,.3);break;
    case EBit::Berry:for(int I=0;I<3;++I)M.Oval(Rad(I*2.094,5,I*1.4),V(6.2,6.2,6),I%2?0x4a63c8:0x3b4fb0,8,6);for(int I=0;I<2;++I)M.Tri(V(0,0,5),V(4+I*3,8,9),V(9,2+I*5,8),0x63b545);break;
    case EBit::Shell:for(int I=0;I<7;++I){const double A=(I-3)*.34;Worm(M,{{V(-8,0,0),1.2,0xf6d9c4},{V(FMath::Cos(A)*5-2,FMath::Sin(A)*9,3),2.9,C(I%2?0xffe9da:0xf3bfa2)},{V(FMath::Cos(A)*12-4,FMath::Sin(A)*15,1),2.2,C(I%2?0xfff4ea:0xf0a98c)}},5);}break;
    case EBit::Balloon:M.Surf=ESurf::Plastic;Lathe(M,V(0,0,0),{{0,-34,W},{7,-31,W},{20,-14,W},{24,2,W},{20,18,W},{11,27,W},{0,30,W}},12);Lathe(M,V(0,0,-39),{{3.4,0,W},{1.2,5,W}},6);Worm(M,{{V(0,0,-39),.6,0xe9eef0},{V(3,1,-62),.6,0xe9eef0},{V(-2,0,-86),.6,0xe9eef0}},3);break;
    case EBit::Butterfly:
        Worm(M,{{V(-7,0,0),.3,0x2b2f3a},{V(-3,0,0),1.5,0x2b2f3a},{V(4,0,0),1.2,0x3b4150},{V(8,0,0),.2,0x3b4150}},4);
        for(double E:{-1.,1.}){M.Gradient({5,E*.6,0},{13,E*15,0},{-1,E*11,0},W,W,0x3a3f4c);M.Gradient({5,E*.6,0},{-1,E*11,0},{-5,E*.6,0},W,W,W);M.Gradient({-1,E*.6,0},{-1,E*10,0},{-12,E*9,0},W,0xe8e8e8,0x3a3f4c);}
        break;
    case EBit::Bag:                                          // a shopping bag full of wind
        M.Surf=ESurf::Plastic;M.TileSeed=3;M.Oval(V(0,0,0),V(15,10,16),W,9,7,.16);M.Oval(V(0,0,1),V(8,10.4,7.4),0xf0564a,8,5,.05);
        for(double E:{-1.,1.}){Worm(M,{{V(-9,E*4,12),2.4,W},{V(-8,E*5,22),1.8,0xf1f4f5},{V(0,E*5.5,28),1.5,0xf1f4f5},{V(8,E*5,22),1.8,0xf1f4f5},{V(9,E*4,12),2.4,W}},5);}break;
    case EBit::Twig:                                         // torn off a tree with its leaves on
        M.Surf=ESurf::Wood;Worm(M,{{V(-24,0,0),2.1,0x8a6242},{V(-6,2,1),1.7,0x8a6242},{V(12,-1,0),1.1,0x9a7250},{V(25,3,2),.3,0x9a7250}},5);Worm(M,{{V(-6,2,1),1.2,0x9a7250},{V(5,13,3),.3,0x9a7250}},4);M.Surf=ESurf::Leaf;
        for(int I=0;I<7;++I){const double A=I*2.4+.4;const V At0=I<4?V(-4+I*8.,1+(I%2?1:-1)*2.,1):V(1+(I-4)*2.4,8+(I-4)*3.,2);const V Out(FMath::Cos(A)*4+7,FMath::Sin(A)*12,3+I%3*2.),Side0=V(-Out.Y,Out.X,0).GetSafeNormal()*4.6;M.Tri(At0,At0+Out*.5+Side0,At0+Out,I%2?0x6fa53f:0x8cbf4c);M.Tri(At0,At0+Out,At0+Out*.5-Side0,I%2?0x5f9336:0x7cb043);}break;
    case EBit::Board:                                        // a shop sign with what is left of its brackets
        M.Surf=ESurf::Plastic;Soft(M,V(0,0,0),{104,7,42},W,FRotator::ZeroRotator,2.4);Soft(M,V(0,-4,0),{92,1.2,31},0xffffff,FRotator::ZeroRotator,.5);for(int I=0;I<3;++I)Soft(M,V(-24+I*24.,-4.9,0),{16,1,16},0xe9eef0,FRotator::ZeroRotator,.4);
        M.Surf=ESurf::Metal;for(double E:{-1.,1.})Worm(M,{{V(E*36,4,14),1.7,0x9aa5ad},{V(E*37,13,16),1.7,0x9aa5ad},{V(E*31,19,22),.4,0x9aa5ad}},5);break;
    default:break;
    }
}
}
using namespace Tide::Fx;

// ---------------------------------------------------------------- pools

ACoastalScene* UIslandFx::Scene()const{return CastChecked<ACoastalScene>(GetOuter());}
double UIslandFx::Clock()const{const auto* World=GetWorld();return World?World->GetTimeSeconds():0.;}
UStaticMesh* UIslandFx::Solidify(const Batch& B,UMaterialInterface* Material,double Reach,const TArray<TArray<FVector2f>>* Extra)
{
    auto* Mesh=NewObject<UStaticMesh>(this);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Fx")));Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f); // the stand-alone game asks for it
    Mesh->NeverStream=true;Mesh->bDoFastBuild=true;Mesh->bSupportRayTracing=false;
    Mesh->SetRenderData(MakeUnique<FStaticMeshRenderData>());
    auto* Data=Mesh->GetRenderData();Data->AllocateLODResources(1);
    auto& Out=Data->LODResources[0];const int N=B.Pos.Num(),Channels=1+(Extra?Extra->Num():0);
    FBox Box(ForceInit);TArray<FStaticMeshBuildVertex> Points;Points.SetNumZeroed(N);
    for(int I=0;I<N;++I)
    {
        auto& X=Points[I];X.Position=FVector3f(B.Pos[I]);X.Color=B.Col[I];
        const FVector3f Normal(B.Nrm[I].GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector));
        const FVector3f Tangent=FVector3f::CrossProduct(FMath::Abs(Normal.Z)>.9f?FVector3f::RightVector:FVector3f::UpVector,Normal).GetSafeNormal();
        X.TangentX=Tangent;X.TangentY=FVector3f::CrossProduct(Normal,Tangent);X.TangentZ=Normal;X.UVs[0]=FVector2f(B.UV[I]);
        for(int Q=1;Q<Channels;++Q)X.UVs[Q]=(*Extra)[Q-1][I];
        Box+=B.Pos[I];
    }
    TArray<uint32> Index;Index.Reserve(B.Ind.Num());for(int I:B.Ind)Index.Add(uint32(I));
    Out.VertexBuffers.PositionVertexBuffer.Init(Points,true);Out.VertexBuffers.StaticMeshVertexBuffer.Init(Points,Channels,true);
    Out.VertexBuffers.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(true);
    Out.VertexBuffers.StaticMeshVertexBuffer.Init(Points,Channels,true);Out.VertexBuffers.ColorVertexBuffer.Init(Points,true);Out.bHasColorVertexData=true;
    auto& Section=Out.Sections.AddDefaulted_GetRef();
    Section.FirstIndex=0;Section.NumTriangles=Index.Num()/3;Section.MinVertexIndex=0;Section.MaxVertexIndex=FMath::Max(0,N-1);Section.MaterialIndex=0;Section.bEnableCollision=false;Section.bCastShadow=true;
    Out.IndexBuffer.SetIndices(Index,EIndexBufferStride::Force16Bit);Out.DepthOnlyIndexBuffer.SetIndices(Index,EIndexBufferStride::Force16Bit);
    Out.bHasDepthOnlyIndices=true;Out.DepthOnlyNumTriangles=Index.Num()/3;
    Mesh->InitResources();
    // The shader moves things away from where they were thrown. Bounds with room keep them from being culled on the way.
    Data->Bounds=FBoxSphereBounds(Box.ExpandBy(Reach));Mesh->CalculateExtendedBounds();Data->ScreenSize[0].Default=1.f;Mesh->CreateBodySetup();
    Shapes.Add(Mesh);return Mesh;
}
int UIslandFx::MakePart(UStaticMesh* Mesh,int Capacity,bool Shadow)
{
    auto* S=Scene();auto* Part=NewObject<UInstancedStaticMeshComponent>(S);
    Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(S->GetRootComponent());Part->SetStaticMesh(Mesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
    Part->SetNumCustomDataFloats(Floats);Part->SetCastShadow(Shadow);Part->bReceivesDecals=false;Part->SetUseConservativeBounds(true);
    TArray<FTransform> Away;Away.Init(FTransform(FVector(0,0,-9000)),Capacity);Part->AddInstances(Away,false,false,false);
    FMote Gone;Gone.Birth=-1.e6f;Gone.Life=.01f;TArray<float> Data;Data.Reserve(Capacity*Floats);
    for(int I=0;I<Capacity;++I)Data.Append(reinterpret_cast<const float*>(&Gone),Floats);
    Part->SetCustomData(0,Capacity-1,Data);
    Part->SetVisibility(false);Part->RegisterComponent();
    return Parts.Add(Part);
}
UIslandFx* UIslandFx::Start(ACoastalScene& Scene)
{
    auto* F=NewObject<UIslandFx>(&Scene);
    auto Material=[&](const TCHAR* Name)
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Materials/%s.%s"),Name,Name));
        if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material %s"),Name);
        return UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),F);
    };
    F->Air=Material(TEXT("M_Mote"));F->Bits=Material(TEXT("M_Bit"));F->Fur=Material(TEXT("M_Critter"));F->Movie=Material(TEXT("M_Movie"));F->Wet=Material(TEXT("M_Mote"));F->Blown=Material(TEXT("M_Bit"));F->Plate=Material(TEXT("M_Plate"));
    F->Dice.Initialize(90125);
    Batch Card;Card.RawUV=true;Card.Set(V::ZeroVector);
    Card.Vertex({-1,-1,0},V::UpVector,0xffffff,{0,0});Card.Vertex({1,-1,0},V::UpVector,0xffffff,{1,0});Card.Vertex({1,1,0},V::UpVector,0xffffff,{1,1});Card.Vertex({-1,1,0},V::UpVector,0xffffff,{0,1});
    Card.TriangleIndex(0,1,2);Card.TriangleIndex(0,2,3);
    auto* Near=F->Solidify(Card,F->Air,420);auto* Wide=F->Solidify(Card,F->Air,60000);
    F->Pools.SetNum(PoolCount);
    auto Make=[&](int Pool,UStaticMesh* Mesh,int Capacity){auto& P0=F->Pools[Pool];P0.Part=F->MakePart(Mesh,Capacity,false);P0.Ends.Init(0,Capacity);};
    Make(PAir,Near,4200);Make(PSteady,Near,1600);Make(PBlaze,Near,1100);Make(PRain,Wide,3600);
    for(int I=0;I<int(EBit::Count);++I)
    {
        const EBit Kind=EBit(I);if(Kind==EBit::Butterfly)continue;
        Batch M;M.Set(V::ZeroVector);Fx::Model(M,Kind);
        Make(PBits+I,F->Solidify(M,F->Bits,520),Kind==EBit::Paper?480:Kind==EBit::Leaf||Kind==EBit::Petal?160:Kind==EBit::Coin||Kind==EBit::Clod||Kind==EBit::Chip||Kind==EBit::Twig?90:Kind==EBit::Bag||Kind==EBit::Board?10:36);
    }
    Batch Storm0;Storm0.Set(V::ZeroVector);Fx::Model(Storm0,EBit::Leaf);Make(PStorm,F->Solidify(Storm0,F->Bits,60000),420);
    F->FillSky();
    F->Props=Scene.MakeLayer(TEXT("Props"));F->Screens=Scene.MakeLayer(TEXT("Screens"));
    F->Bolt=NewObject<UDirectionalLightComponent>(&Scene,TEXT("Bolt"));
    F->Bolt->SetupAttachment(Scene.GetRootComponent());F->Bolt->SetMobility(EComponentMobility::Movable);F->Bolt->SetCastShadows(false);F->Bolt->SetLightColor(FLinearColor(.72f,.84f,1.f));
    F->Bolt->SetIntensity(0);F->Bolt->SetVisibility(false);F->Bolt->ForwardShadingPriority=0;F->Bolt->SetAtmosphereSunLight(false);F->Bolt->SetWorldRotation(FRotator(-52,140,0));F->Bolt->RegisterComponent();
    return F;
}
int UIslandFx::Take(int Pool,double Ends)
{
    auto& P0=Pools[Pool];const int N=P0.Ends.Num();if(!N)return -1;
    const double Now=Clock();int Slot=P0.Next%N;
    for(int I=0;I<12;++I){const int J=(P0.Next+I)%N;if(P0.Ends[J]<=Now){Slot=J;break;}}
    P0.Next=(Slot+1)%N;P0.Ends[Slot]=Ends;P0.Until=FMath::Max(P0.Until,Ends);
    return Slot;
}
void UIslandFx::Write(int Pool,int Slot,const FMote& M,const FVector& At)
{
    auto& P0=Pools[Pool];auto* Part=Parts[P0.Part].Get();
    if(!P0.Shown){P0.Shown=true;Part->SetVisibility(true);}
    Part->UpdateInstanceTransform(Slot,FTransform(At),false,false,true);
    Part->SetCustomData(Slot,MakeArrayView(reinterpret_cast<const float*>(&M),Floats));
    Part->MarkRenderInstancesDirty();
}
void UIslandFx::Settle(int Pool)
{
    // A pool nobody has used for a while leaves the scene.
    auto& P0=Pools[Pool];if(!P0.Shown||P0.Part<0)return;
    if(Clock()>P0.Until+5.){P0.Shown=false;Parts[P0.Part]->SetVisibility(false);}
}
void UIslandFx::Throw(FMote M,const FVector& At,double Delay)
{
    const double Now=Clock();M.Birth=float(Now+Delay);if(M.Seed==0)M.Seed=Dice.FRandRange(.001f,.999f);
    const int Slot=Take(PAir,Now+Delay+M.Life);if(Slot>=0)Write(PAir,Slot,M,At);
}
void UIslandFx::Throw(EBit Kind,FMote M,const FVector& At,double Delay)
{
    const int Pool=PBits+int(Kind);if(Pools[Pool].Part<0)return;
    const double Now=Clock();M.Birth=float(Now+Delay);if(M.Seed==0)M.Seed=Dice.FRandRange(.001f,.999f);
    if(int(M.Look)==Flutter&&M.Rest<=0)
    {
        // Find what it falls on and when, so the shader can lay it down flat there.
        double T=0;const double Step=.06;FVector Q=At;
        for(T=.12;T<M.Life;T+=Step){Q=At+M.Path(T);if(Q.Z<At.Z+60.&&T>.3){const double Under=Top(FVector2D(Q));if(Q.Z<=Under+1.){M.Floor=float(Under);break;}}}
        M.Rest=float(T);
    }
    const int Slot=Take(Pool,Now+Delay+M.Life);if(Slot>=0)Write(Pool,Slot,M,At);
}
bool UIslandFx::Steady(uint32 Key)
{
    if(auto* Run=Runs.Find(Key))
    {
        Run->Wanted=true;
        if(Run->Ended<0)return true;
        for(const auto& X:Run->Slots)if(auto* Part=Parts[Pools[X.Key].Part].Get()){Part->SetCustomDataValue(X.Value,16,float(Everlasting));Part->MarkRenderInstancesDirty();}
        Run->Ended=-1;return true;
    }
    Filling=&Runs.Add(Key);return false;
}
void UIslandFx::Keep(FMote M,const FVector& At,double Phase)
{
    auto& P0=Pools[Basin];if(!Filling)return;
    int Slot=-1;if(P0.Free.Num())Slot=P0.Free.Pop(EAllowShrinking::No);else if(P0.Live<P0.Ends.Num())Slot=P0.Live++;
    if(Slot<0)return;
    M.Birth=float(Clock()-(Fresh?1.-Phase:-Phase)*M.Life);M.Until=float(Everlasting);if(M.Seed==0)M.Seed=Dice.FRandRange(.001f,.999f);
    P0.Until=Everlasting;Write(Basin,Slot,M,At);Filling->Slots.Add({Basin,Slot});Filling->Life=FMath::Max(Filling->Life,double(M.Life));
}
void UIslandFx::Keep(EBit Kind,FMote M,const FVector& At,double Phase)
{
    const int Pool=PLoops+int(Kind);auto& P0=Pools[Pool];if(!Filling)return;
    if(P0.Part<0)
    {
        const int Capacity=Kind==EBit::Petal||Kind==EBit::Leaf?1100:Kind==EBit::Butterfly?90:60;
        Batch B;B.Set(V::ZeroVector);Fx::Model(B,Kind);P0.Part=MakePart(Solidify(B,Bits,640),Capacity,false);P0.Ends.Init(0,Capacity);
    }
    int Slot=-1;if(P0.Free.Num())Slot=P0.Free.Pop(EAllowShrinking::No);else if(P0.Live<P0.Ends.Num())Slot=P0.Live++;
    if(Slot<0)return;
    M.Birth=float(Clock()-(Fresh?1.-Phase:-Phase)*M.Life);M.Until=float(Everlasting);if(M.Seed==0)M.Seed=Dice.FRandRange(.001f,.999f);
    if(int(M.Look)==Flutter&&M.Rest<=0&&M.Floor>-9.e5f){double T=.2;for(;T<M.Life;T+=.08)if(At.Z+M.Path(T).Z<=M.Floor)break;M.Rest=float(T);}
    P0.Until=Everlasting;Write(Pool,Slot,M,At);Filling->Slots.Add({Pool,Slot});Filling->Life=FMath::Max(Filling->Life,double(M.Life));
}

// ---------------------------------------------------------------- the lie of the land

bool UIslandFx::Seen(const FVector& At,double Margin)const
{
    const FVector D=At-Focus;const double A=FMath::DegreesToRadians(double(Turn)*.01),Reach=Closeness*8571.*Margin;
    const double Along=D.X*FMath::Cos(A)+D.Y*FMath::Sin(A),Aside=-D.X*FMath::Sin(A)+D.Y*FMath::Cos(A);
    return FMath::Abs(Aside)<Reach*(.36+Along/FMath::Max(1.,Reach)*.28)&&Along<Reach*.44&&Along>-Reach*.32;
}
FVector2D UIslandFx::Screen(const FVector& At)const
{
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Sight).GetSafeNormal(),Up=FVector::CrossProduct(Sight,Right),D=At-(Focus-Sight*(Closeness*8571.));
    const double Deep=FMath::Max(1.,FVector::DotProduct(D,Sight));return FVector2D(FVector::DotProduct(D,Right),FVector::DotProduct(D,Up)*16./9.)/(Deep*Slope);
}
const FTIPlace* UIslandFx::Lot(const FSim& G,int Id)const{return Id?G.Here().ById(Id):nullptr;}
FVector UIslandFx::Middle(const FTIPlace& B,double Up)const{return LotRoot(Island,B).GetLocation()+FVector(0,0,Up);}
FVector UIslandFx::Front(const FTIPlace& B,double Out,double Up)const
{
    const FVector D=FRotator(0,B.Turn*90.,0).RotateVector(FVector(-Out,0,0));
    return WorldAt(Island,Pt(B.Cell)+P(D.X,D.Y)/Unit,Up);
}
double UIslandFx::Tall(const FTIPlace& B)const
{
    if(const auto* Roof=Tops.Find(B.Id))return Roof->Peak;
    if(const auto* Known=Kit::LifeOf(B);Known&&Known->High>0)return Known->High;
    return OpenTile(B.Kind)?20:240;
}
constexpr int RoofCells=20;
double UIslandFx::Top(FVector2D World)const
{
    const FVector2D T=World/Unit;const double Bare=Clay::Roads::Relief(FMath::Max(0,Island)).At(T);
    const FIntPoint Q=Cell(T);const int Id=FMap::Inside(Q)&&LotAt.Num()?LotAt[FMap::Id(Q)]:0;
    if(Id<0)return Bare+9;                               // a street
    const auto* Roof=Id?Tops.Find(Id):nullptr;if(!Roof||Roof->Z.Num()<RoofCells*RoofCells)return Bare; /* not measured yet */
    const int I=FMath::Clamp(int((World.X-Roof->Low.X)/Roof->Step.X),0,RoofCells-1),J=FMath::Clamp(int((World.Y-Roof->Low.Y)/Roof->Step.Y),0,RoofCells-1);
    return FMath::Max(Bare,double(Roof->Z[I*RoofCells+J]));
}
void UIslandFx::Roofs(AIslandCaptain& Captain)
{
    auto& G=Captain.Game;const auto& L=G.Here();auto* S=Scene();
    if(LotsKey!=S->Revision||Lots.Num()!=L.Places.Num())
    {
        LotsKey=S->Revision;Lots.SetNum(L.Places.Num());LotAt.Init(0,FMap::Size);
        for(int I=0;I<L.Places.Num();++I){const auto& B=L.Places[I];Lots[I]=B.Id;ForCells(B,[&](FIntPoint P){if(FMap::Inside(P))LotAt[FMap::Id(P)]=IsRoad(B.Kind)?-B.Id:B.Id;});}
    }
    // One lot per frame: the finished house is drawn from above into a small height map.
    const int N=L.Places.Num();if(!N)return;
    for(int Try=0;Try<12;++Try)
    {
        RoofTurn=(RoofTurn+1)%N;const auto& B=L.Places[RoofTurn];
        if(IsRoad(B.Kind)||!S->Houses.IsValidIndex(RoofTurn)||!S->Keys.IsValidIndex(RoofTurn))continue;
        const auto* Mesh=S->Houses[RoofTurn]?S->Houses[RoofTurn]->GetProcMeshSection(0):nullptr;if(!Mesh)continue;
        auto& Roof=Tops.FindOrAdd(B.Id);const int Key=S->Keys[RoofTurn]^FMap::Id(B.Cell)*7;
        if(Roof.Key==Key&&Roof.Z.Num())continue;
        Roof.Key=Key;const FVector Foot=LotRoot(Island,B).GetLocation();const P Lot0=B.Turn&1?P(HalfOf(B.Kind).Y,HalfOf(B.Kind).X):HalfOf(B.Kind);Roof.Low=(MiddleOf(B)-Lot0)*Unit;Roof.Step=Lot0*(2.*Unit/RoofCells);
        Roof.Z.Init(-1.e5f,RoofCells*RoofCells);Roof.Peak=0;const P Side=Roof.Step;
        const auto& At=Mesh->ProcVertexBuffer;const auto& Index=Mesh->ProcIndexBuffer;
        for(int T=0;T+2<Index.Num();T+=3)
        {
            const FVector A=At[Index[T]].Position,E=At[Index[T+1]].Position,F=At[Index[T+2]].Position;
            const double Area=FMath::Abs((E.X-A.X)*(F.Y-A.Y)-(F.X-A.X)*(E.Y-A.Y))*.5;if(Area<9.)continue;       // upright walls
            const double Longest=FMath::Sqrt(FMath::Max3((E-A).SizeSquared(),(F-A).SizeSquared(),(F-E).SizeSquared()));
            if(2.*Area/Longest<3.2)continue;                                                                      // cables and rods carry nobody
            const double High=FMath::Max3(A.Z,E.Z,F.Z);Roof.Peak=FMath::Max(Roof.Peak,float(High-Foot.Z));
            const int I0=FMath::Clamp(int((FMath::Min3(A.X,E.X,F.X)-Roof.Low.X)/Side.X),0,RoofCells-1),I1=FMath::Clamp(int((FMath::Max3(A.X,E.X,F.X)-Roof.Low.X)/Side.X),0,RoofCells-1);
            const int J0=FMath::Clamp(int((FMath::Min3(A.Y,E.Y,F.Y)-Roof.Low.Y)/Side.Y),0,RoofCells-1),J1=FMath::Clamp(int((FMath::Max3(A.Y,E.Y,F.Y)-Roof.Low.Y)/Side.Y),0,RoofCells-1);
            const double Whole=(E.X-A.X)*(F.Y-A.Y)-(F.X-A.X)*(E.Y-A.Y);
            for(int I=I0;I<=I1;++I)for(int J=J0;J<=J1;++J)
            {
                const double X=Roof.Low.X+(I+.5)*Side.X,Y=Roof.Low.Y+(J+.5)*Side.Y;
                const double U=((X-A.X)*(F.Y-A.Y)-(F.X-A.X)*(Y-A.Y))/Whole,W=((E.X-A.X)*(Y-A.Y)-(X-A.X)*(E.Y-A.Y))/Whole;
                float& Z=Roof.Z[I*RoofCells+J];
                if(U>=-.02&&W>=-.02&&U+W<=1.04)Z=FMath::Max(Z,float(A.Z+(E.Z-A.Z)*U+(F.Z-A.Z)*W));
                else if(I0==I1&&J0==J1)Z=FMath::Max(Z,float((A.Z+E.Z+F.Z)/3.));
            }
        }
        return;
    }
}

// ---------------------------------------------------------------- things to throw

void UIslandFx::Light(const FVector& At,uint32 Tint,double LifeTime,float Power,float Range,float Pool,double Delay)
{
    if(Calm)Power*=.4f;
    Flashes.Add({At,Tint,Power,Range,Pool,Clock()+Delay,LifeTime});
}
void UIslandFx::Dust(const FVector& At,double Radius,int Count,double Size,uint32 Tint,double Delay,double Speed)
{
    const double Big=FMath::Pow(Closeness,.5);if(Calm)Count=Count/2+1;
    for(int I=0;I<Count;++I)
    {
        const double A=(I+Dice.FRand()*.8)*2.*PI/Count;const FVector D(FMath::Cos(A),FMath::Sin(A),0);
        // Along the edge of a square lot rather than on a circle.
        const double Edge=Radius/FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))*.96;FMote M;
        M.Look=Fx::Puff+Loose;M.Life=float(.75+Dice.FRand()*.55);M.Tint=Paint(Mix(Tint,0xffffff,Dice.FRand()*.16));M.Speed=FVector3f(D*(Speed*(.6+Dice.FRand()*.8)))+FVector3f(0,0,float(26+Dice.FRand()*46));
        M.Drag=2.6f;M.Weight=-14;const double S=Size*(.90+Dice.FRand()*.62)*Big;M.From=float(S*.42);M.To=float(S*1.25);M.Spin=float(Dice.FRandRange(-.8f,.8f));M.Wind=.35f;M.Power=.88f;
        Throw(M,At+D*Edge*(.72+Dice.FRand()*.28)+FVector(0,0,S*.30),Delay+Dice.FRand()*.07);
    }
}
void UIslandFx::Shock(const FVector& At,double Radius,uint32 Tint,double LifeTime,double Delay,double Power)
{
    FMote M;M.Look=Fx::Ring+Flat;M.Life=float(LifeTime);M.Tint=Paint(Tint);M.From=float(Radius*.45);M.To=float(Radius);M.Power=float(Power*(Calm?.5:1.));Throw(M,At+FVector(0,0,8),Delay);
}
void UIslandFx::Confetti(const FVector& At,int Count,uint32 Brand,double Power,double Wide,double Delay)
{
    if(Calm)Count/=4;const double Big=FMath::Pow(Closeness,.45);
    for(int I=0;I<Count;++I)
    {
        const double A=Dice.FRand()*2*PI,Out=FMath::Sqrt(Dice.FRand())*Wide,Force=Power*(.55+Dice.FRand()*.75);FMote M;
        M.Look=Flutter;M.Life=float(3.4+Dice.FRand()*1.8);M.Tint=Paint(PaperTint(Brand,Dice.RandRange(0,5)));M.Speed=FVector3f(FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,1).GetSafeNormal()*Force);
        M.Drag=float(2.1+Dice.FRand()*.8);M.Weight=float(300+Dice.FRand()*160);M.From=M.To=float((1.15+Dice.FRand()*.55)*Big);M.Spin=float(Dice.FRandRange(4.f,11.f));M.Wind=.35f;M.Sway=float(14+Dice.FRand()*16);
        Throw(EBit::Paper,M,At+FVector(FMath::Cos(A),FMath::Sin(A),0)*Dice.FRand()*16.,Delay+Dice.FRand()*.10);
    }
}
void UIslandFx::Sparkle(const FVector& At,double Radius,int Count,uint32 Tint,double Size,double Delay,double LifeTime)
{
    const double Big=FMath::Pow(Closeness,.6);if(Calm)Count=Count/2+1;
    for(int I=0;I<Count;++I)
    {
        const FVector D=Dice.GetUnitVector()*Radius*(.45+Dice.FRand()*.6);FMote M;M.Look=Fx::Twinkle+Loose;M.Life=float(LifeTime*(.6+Dice.FRand()*.7));M.Tint=Paint(Tint);
        M.From=float(1.75*Size*(.7+Dice.FRand()*.8)*Big);M.To=M.From*.7f;M.Speed=FVector3f(0,0,float(18+Dice.FRand()*20));M.Spin=float(Dice.FRandRange(-.7f,.7f));M.Power=1.2f;
        Throw(M,At+FVector(D.X,D.Y,FMath::Abs(D.Z)*.8),Delay+Dice.FRand()*LifeTime*.7);
    }
}
void UIslandFx::Icons(ELook Look,const FVector& At,int Count,uint32 Tint,uint32 Rim,double Size,double LifeTime,double Rise,double Wide,double Delay)
{
    // A row that fans out in an arc, one after the other. The row runs across the picture.
    const double Big=FMath::Pow(Closeness,.7),A=FMath::DegreesToRadians(double(Turn)*.01);const FVector Side(-FMath::Sin(A),FMath::Cos(A),0);
    for(int I=0;I<Count;++I)
    {
        const double X=Count>1?I-(Count-1)*.5:0;FMote M;M.Look=Look+Icon;M.Life=float(LifeTime-I*.05);M.Tint=Paint(Tint);M.Tint2=Paint(Rim);M.From=M.To=float(Size*Big);
        M.Speed=FVector3f(0,0,float(Rise*3.));M.Drag=3.f;M.Spin=Calm?0.f:.16f;Throw(M,At+Side*(X*Wide*Big)+FVector(0,0,-X*X*Wide*.10*Big),Delay+I*.09);
    }
}
void UIslandFx::Coins(const FVector& From,const FVector& Way,int Count,double Delay)
{
    if(auto* Ear=UIslandSound::Live())Ear->Clink(From,Count,Delay);
    const double Big=FMath::Pow(Closeness,.62);const FVector Dir=Way.GetSafeNormal2D(),Side(-Dir.Y,Dir.X,0);
    for(int I=0;I<Count;++I)
    {
        FMote M;M.Look=Fx::Bounce;M.Life=1.55f;const double Aside=(I-(Count-1)*.5)*70.+Dice.FRandRange(-26.f,26.f);
        M.Speed=FVector3f(Dir*(150.+Dice.FRand()*46.)+Side*Aside+FVector(0,0,Calm?160.:330.+Dice.FRand()*60.));M.Weight=1050;M.From=M.To=float(Big*(1.40+Dice.FRand()*.18));M.Spin=float(Dice.FRandRange(5.f,9.f));
        const FVector Land=From+FVector(M.Speed.X,M.Speed.Y,0)*.72;M.Floor=float(Clay::Roads::Relief(Island).At(FVector2D(Land)/Unit)+12);
        Throw(EBit::Coin,M,From,Delay+I*.11);
        FMote T;T.Look=Fx::Twinkle+Loose;T.Life=.36f;T.Tint=Paint(0xffe28a);T.From=float(36*Big);T.To=float(22*Big);T.Power=1.2f;Throw(T,FVector(Land.X,Land.Y,M.Floor+16),Delay+I*.11+1.32);
    }
}
void UIslandFx::Reflect(const FVector& At,double Wide,uint32 Tint,double LifeTime,double Delay,double Power)
{
    // Where the eye would meet the mirrored light on the water. If that spot is dry, the nearest water on the way to the viewer takes it.
    const double Sea=Scene()->WaterHeight;const FVector Lens=Focus-Sight*(Closeness*8571.),Under(At.X,At.Y,2.*Sea-At.Z);if(Lens.Z<Sea+50)return;
    FVector W=FMath::Lerp(Lens,Under,(Lens.Z-Sea)/FMath::Max(1.,Lens.Z-Under.Z));const FVector Near=(FVector(Lens.X,Lens.Y,Sea)-W).GetSafeNormal2D();bool Wet0=false;
    for(int I=0;I<14&&!Wet0;++I){if(Coast(Island,FVector2D(W)/Unit)<-.25)Wet0=true;else W+=Near*(Closeness*330.);}
    if(!Wet0||!Seen(W,1.25))return;
    const double A=double(Turn)*.01-90.;FMote M;M.Look=Fx::Mirror+Flat;M.Life=float(LifeTime);M.Tint=Paint(Tint);M.From=float(Wide*.55);M.To=float(Wide);M.Aspect=2.3f;M.Power=float(Power);M.Seed=float(FMath::Frac(A/360.+2.));if(M.Seed<.0005f)M.Seed=.0005f;
    Throw(M,FVector(W.X,W.Y,Sea+6),Delay);
}
void UIslandFx::Firework(const FVector& From,double High,uint32 Tint,int Type,double Delay,double Size)
{
    if(Calm)Size*=.6;Size*=FMath::Pow(FMath::Max(.6,Closeness),.85);
    const double Rise=.95;const FVector At=From+FVector(Dice.FRandRange(-60.f,60.f),Dice.FRandRange(-60.f,60.f),High);
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Sight).GetSafeNormal(),Up=FVector::CrossProduct(Sight,Right).GetSafeNormal();
    auto Fire=[&](const FVector& Q,double Later,const FVector& Speed,double Drag,double Weight,double LifeTime,double Radius,C A,C B,int Look,double Power,double Tail)
    {
        FMote M;M.Look=Look+(Tail>0?Along:Loose);M.Life=float(LifeTime);M.Tint=Paint(A);M.Tint2=Paint(B);M.Speed=FVector3f(Speed);M.Drag=float(Drag);M.Weight=float(Weight);M.From=float(Radius);M.To=float(Radius*.55);M.Power=float(Power);if(Tail>0)M.Aspect=float(Tail);
        Throw(M,Q,Later);
    };
    if(auto* Ear=UIslandSound::Live())Ear->Rocket(From,At,Delay,Rise,Type%Shells,Size);
    // The rocket climbs and leaves a thread of sparks.
    Fire(From,Delay,FVector(0,0,High/Rise*1.35),.62,60,Rise,20*Size,0xffe6b0,0xff9a4a,Fx::Spark,1.8,4.);
    for(int I=0;I<16;++I)Fire(FMath::Lerp(From,At,1.-FMath::Square(1.-I/16.)),Delay+I/16.*Rise*.92,FVector(Dice.FRandRange(-22.f,22.f),Dice.FRandRange(-22.f,22.f),-30),1.5,40,.55+Dice.FRand()*.45,11*Size,0xffd9a0,0xff7a3a,Fx::Dab,1.1,0);
    const double Burst=Delay+Rise;static constexpr C Pairs[]={0xff5b6e,0xffc53d,0x3fd6ff,0x7dff9a,0xc07bff,0xffffff};const C Second=Pairs[(Tint/7+Type)%6],Ash=Mix(Tint,0x5a2a7a,.35);
    // A star that flies outwards: a glowing head, behind it a tail that thins out.
    auto Star0=[&](const FVector& D,double Force,double Drag,double Weight,double LifeTime,double Radius,C K,C End,double Tail,double Later=0)
    {
        Fire(At,Burst+Later,D*Force,Drag,Weight,LifeTime,Radius*1.15,K,End,Fx::Dab,1.9,0);if(Tail>0)Fire(At,Burst+Later,D*Force*.965,Drag,Weight,LifeTime*.94,Radius*.86,K,End,Fx::Spark,1.25,Tail);
    };
    auto Ball=[&](int I,int Count){const double Z0=1.-2.*(I+.5)/Count,A=I*2.399963,R0=FMath::Sqrt(1.-Z0*Z0);return FVector(FMath::Cos(A)*R0,FMath::Sin(A)*R0,Z0);};
    switch(Type%Shells)
    {
    case Halo:
        for(int I=0;I<44;++I){const double B=I*2.*PI/44;Star0((Right*FMath::Cos(B)+Up*FMath::Sin(B)*.42+Sight*FMath::Sin(B)*.6).GetSafeNormal(),1820*Size,2.1,110,1.8+Dice.FRand()*.2,22*Size,Tint,Ash,I%2?3.4:0);}
        for(int I=0;I<34;++I)Star0(Ball(I,34),760*Size,2.1,110,1.7+Dice.FRand()*.3,20*Size,Second,Tint,0);break;
    case Willow:
        for(int I=0;I<72;++I){FVector D=Ball(I,72);D.Z=D.Z*.8+.25;Star0(D,(1080+Dice.FRand()*300)*Size,1.12,300,2.9+Dice.FRand()*.8,15*Size,0xffc65a,0xff6a22,5.2);}
        for(int I=0;I<30;++I)Fire(At+Ball(I,30)*(420+Dice.FRand()*420)*Size-FVector(0,0,Dice.FRand()*520*Size),Burst+1.1+Dice.FRand()*1.5,FVector(0,0,-90),.6,60,.5,24*Size,0xffe2a0,0xffa040,Fx::Twinkle,1.5,0);break;
    case Posy:
        for(int I=0;I<26;++I)Star0(Ball(I,26),820*Size,2.3,90,.9,17*Size,Tint,Ash,2.4);
        for(int J=0;J<8;++J)
        {
            const FVector Q=At+Ball(J,8)*620.*Size;const C K=Pairs[J%5];const double Late=Burst+.55+J*.07;
            for(int I=0;I<15;++I)Fire(Q,Late,Ball(I,15)*690.*Size,2.3,80,1.05,18*Size,K,0xffffff,I%3?Fx::Dab:Fx::Spark,1.8,I%3?0:2.6);
        }
        break;
    case Palms:
        for(int I=0;I<11;++I){const double A=I*2.*PI/11+.2;FVector D(FMath::Cos(A),FMath::Sin(A),.42+.35*(I%2));D.Normalize();for(int J=0;J<7;++J)Star0(D+Dice.GetUnitVector()*.05,(1750-J*165)*Size,1.75,330,2.1+Dice.FRand()*.25,(25-J*2)*Size,J<2?C(0xfff0c0):Tint,Ash,4.2);}
        break;
    case HeartShell:
        for(int Row=0;Row<2;++Row)for(int I=0;I<(Row?22:40);++I){const double T=I*2.*PI/(Row?22:40),X=16*FMath::Pow(FMath::Sin(T),3.),Y=13*FMath::Cos(T)-5*FMath::Cos(2*T)-2*FMath::Cos(3*T)-FMath::Cos(4*T);Star0((Right*X+Up*(Y+2))/17.,(Row?1050:1850)*Size,2.1,70,2.1+Dice.FRand()*.15,23*Size,Row?C(0xffffff):C(0xff4f74),0xff9ab0,0);}break;
    case FishShell:
    {
        // The island's own: a fish with an eye and a tail.
        auto Dot=[&](double X,double Y,C K,double Radius=21){Star0(Right*X+Up*Y,1850*Size,2.1,70,2.15+Dice.FRand()*.15,Radius*Size,K,Ash,0);};
        for(int I=0;I<34;++I){const double T=(I+.5)/34*2*PI*.86+.44;Dot(FMath::Cos(T)*.78-.16,FMath::Sin(T)*.46,Tint);}
        for(int I=0;I<7;++I){const double T=I/6.;Dot(.50+T*.50,.06+T*.44,Second);Dot(.50+T*.50,-.06-T*.44,Second);if(I&&I<6)Dot(1.-FMath::Sin(T*PI)*.16,.50-T,Second);}
        Dot(-.60,.12,0xffffff,34);for(int I=0;I<5;++I)Dot(-.30+I*.02,-.20+I*.10,Second,16);break;
    }
    case Crown:
        for(int I=0;I<96;++I)Star0(Ball(I,96),(1500+Dice.FRand()*330)*Size,1.7,190,2.5+Dice.FRand()*.5,17*Size,0xffd36a,0xff8a2a,I%2?4.4:0);
        for(int I=0;I<54;++I)Fire(At+Ball(I,54)*(560+Dice.FRand()*330)*Size-FVector(0,0,60),Burst+.75+Dice.FRand()*1.6,FVector(0,0,-50),.8,60,.26+Dice.FRand()*.2,(30+Dice.FRand()*20)*Size,0xfff6dc,0xffffff,Fx::Twinkle,2.,0);break;
    default:
        for(int I=0;I<86;++I)Star0(Ball(I,86),(1640+Dice.FRand()*190)*Size,2.1,120,1.85+Dice.FRand()*.4,21*Size,Tint,Ash,I%3==0?3.6:0);
        for(int I=0;I<30;++I)Star0(Ball(I,30),800*Size,2.1,120,1.75+Dice.FRand()*.35,21*Size,Second,Tint,0);
        // The tips crackle when the rest has gone out.
        if(!Calm)for(int I=0;I<22;++I)Fire(At+Ball(I,22)*770.*Size-FVector(0,0,90),Burst+1.05+Dice.FRand()*.7,FVector::ZeroVector,0,0,.28,48*Size,0xfff3d0,0xffffff,Fx::Twinkle,1.9,0);break;
    }
    // A flash in the smoke, light on roofs and streets, its image on the water.
    const C Shine=Type%Shells==Willow||Type%Shells==Crown?C(0xffc46a):Type%Shells==HeartShell?C(0xff6a88):C(Tint);
    FMote G;G.Look=Fx::Glow+Loose;G.Life=.42f;G.Tint=Paint(Mix(Shine,0xffffff,.25));G.From=float(300*Size);G.To=float(820*Size);G.Power=.30f;Throw(G,At,Burst);
    for(int I=0;I<6;++I){FMote M;M.Look=Fx::Puff+Loose;M.Life=3.2f;M.Tint=Paint(Mix(0xb9c2d6,Shine,.3));M.From=float(130*Size);M.To=float(420*Size);M.Speed=FVector3f(Dice.GetUnitVector()*130.);M.Drag=1;M.Wind=.9f;M.Power=.11f;Throw(M,At,Burst+.2);}
    Light(FVector(At.X,At.Y,From.Z+420),Shine,1.2,float(1.7*FMath::Min(1.6,Size)),3200,1700,Burst);if(Suns.Num()<24)Suns.Add({At,Shine,float(FMath::Min(1.5,Size*(Calm?.35:1.))),0,0,Clock()+Burst,1.3});
    Reflect(At,620*Size,Shine,2.1,Burst+.05,1.);
}

// ---------------------------------------------------------------- every frame

void UIslandFx::Clear()
{
    const double Now=Clock();FMote Gone;Gone.Birth=-1.e6f;Gone.Life=.01f;
    for(int I=0;I<Pools.Num();++I)
    {
        auto& P0=Pools[I];if(P0.Part<0||(I>=PRain&&I<=PStorm))continue;auto* Part=Parts[P0.Part].Get();
        if(P0.Shown)
        {
            TArray<float> Data;const int N=P0.Ends.Num();Data.Reserve(N*Floats);for(int J=0;J<N;++J)Data.Append(reinterpret_cast<const float*>(&Gone),Floats);
            Part->SetCustomData(0,N-1,Data);Part->MarkRenderInstancesDirty();Part->SetVisibility(false);P0.Shown=false;
        }
        for(auto& X:P0.Ends)X=0;P0.Free.Reset();P0.Live=P0.Next=0;P0.Until=0;
    }
    Runs.Reset();Filling=nullptr;Waiting.Reset();Through=Handed=0;Pops.Reset();Cuts.Reset();Flashes.Reset();Tops.Reset();Sales.Reset();Hours.Reset();Mending.Reset();Lots.Reset();LotAt.Reset();LotsKey=MIN_int32;
    for(auto& W:Wrecks)if(W)W->DestroyComponent();Wrecks.Reset();Falls.Reset();
    for(int I:Tilted)if(auto* S=Scene();S->Houses.IsValidIndex(I)&&S->Houses[I])S->Houses[I]->SetWorldTransform(FTransform::Identity);Tilted.Reset();
    if(Props)Props->ClearAllMeshSections();if(Screens)Screens->ClearAllMeshSections();
    Fresh=SkyFresh=Fresh0=true;NextSurvey=0;NextShow=NextWork=NextGust=Now;CanopyKey=-1;ScreenKey=0;Reels.Reset();LastSale=LastGoods=LastReview=LastRoad=Brown=-9;Wicks.Reset();ClearLife();ClearTrouble();
}
void UIslandFx::Before(AIslandCaptain& Captain)
{
    const auto& G=Captain.Game;auto* S=Scene();
    if(!(GTideFx&1)||Epoch!=Captain.Epoch||Island!=G.S.Local||Calm)return;
    for(const auto& E:G.Recent)if(E.Serial>LastEvent&&E.Kind==EHappen::Demolished&&E.Island==Island&&!IsRoad(E.A)&&!G.Here().ById(E.Id))
    {
        // The house layer is taken out of the town and left to collapse. A new one takes its place.
        const int I=Lots.IndexOfByKey(E.Id);if(!S->Houses.IsValidIndex(I)||!S->Houses[I]||!S->Houses[I]->GetNumSections())continue;
        Wrecks.Add(S->Houses[I]);Falls.Add({Clock(),WorldAt(Island,Pt(E.At),2),E.A});
        S->Houses[I]=S->MakeLayer();if(S->Keys.IsValidIndex(I))S->Keys[I]=0;Lots[I]=0;Tilted.Remove(I);
    }
}
void UIslandFx::Bounce(AIslandCaptain& Captain)
{
    auto* S=Scene();const double Now=Clock();const auto& L=Captain.Game.Here();
    TSet<int> Still=MoveTemp(Tilted);Tilted.Reset();
    for(int K=Pops.Num()-1;K>=0;--K)
    {
        const auto& Q=Pops[K];const double T=Now-Q.Start;static const double Length[]={.85,.45,1.1,1.2,1.3};
        const int I=L.Places.IndexOfByPredicate([&](const FTIPlace& B){return B.Id==Q.Id;});
        if(T>Length[Q.Kind]||!S->Houses.IsValidIndex(I)||Calm){Pops.RemoveAt(K);continue;}
        if(T<0||Tilted.Contains(I))continue;
        const V Mid=LotRoot(Island,L.Places[I]).GetLocation();V Off=V::ZeroVector;double Sz=1,Sx=1;FRotator Lean=FRotator::ZeroRotator;
        // Squash and settle: a damped swing in height, width answers the other way.
        auto Swing=[&](double Time,double Much,double Fast){const double W=Much*FMath::Exp(-6.2*Time)*FMath::Cos(Fast*Time);Sz=1.-W;Sx=1.+W*.45;};
        switch(Q.Kind)
        {
        case 0:if(T<.17){Off.Z=150.*(1.-FMath::Square(T/.17));Sz=1.08;Sx=.97;}else Swing(T-.17,.24,20.);break;            // put down
        case 1:Swing(T,.07,17.);break;                                                                                    // one step taller
        case 2:Swing(T,.22,18.);break;                                                                                    // finished
        case 3:if(T<.22){const double A=T/.22;Sz=1.-.12*FMath::Sin(A*PI*.5);Sx=1.+.05*A;}else Swing(T-.22,-.20,17.);break; // crouches, then shoots up
        default:                                                                                                          // carried over from another lot
            if(T<.50){const double A=Ease(T/.50);Off=(Q.From-Mid)*(1.-A)+V(0,0,330.*4.*A*(1.-A)*.5+190.*FMath::Sin(A*PI));Sz=1.05;Lean.Pitch=float(FMath::Sin(A*PI*2.)*5.);Lean.Roll=float(FMath::Sin(A*PI*2.)*4.);}
            else Swing(T-.50,.26,19.);break;
        }
        const FTransform Pose(Lean.Quaternion(),V::ZeroVector,V(Sx,Sx,Sz));
        S->Houses[I]->SetWorldTransform(FTransform(-Mid)*Pose*FTransform(Mid+Off));Tilted.Add(I);
    }
    for(int I:Still)if(!Tilted.Contains(I)&&S->Houses.IsValidIndex(I)&&S->Houses[I])S->Houses[I]->SetWorldTransform(FTransform::Identity);
    for(int K=Wrecks.Num()-1;K>=0;--K)
    {
        // It shivers, sinks into its own dust and is gone.
        const double T=(Now-Falls[K].Start)/.62;auto* Part=Wrecks[K].Get();
        if(T>=1.||!Part){if(Part)Part->DestroyComponent();Wrecks.RemoveAt(K);Falls.RemoveAt(K);continue;}
        const double Down=FMath::Square(FMath::Clamp((T-.18)/.82,0.,1.)),Jig=FMath::Sin(Now*75.)*(1.-T);
        const FTransform Pose(FRotator(Jig*1.1,0,FMath::Cos(Now*63.)*(1.-T)*1.1).Quaternion(),V::ZeroVector,V(1.+Down*.10,1.+Down*.10,FMath::Max(.02,1.-Down)));
        Part->SetWorldTransform(FTransform(-Falls[K].At)*Pose*FTransform(Falls[K].At+V(Jig*3.,0,0)));
    }
}
void UIslandFx::Ribbons(AIslandCaptain& Captain,Batch& M)
{
    const double Now=Clock();using namespace Kit;
    for(int K=Cuts.Num()-1;K>=0;--K)
    {
        const auto& Q=Cuts[K];const double T=Now-Q.Start;const auto* B=Lot(Captain.Game,Q.Id);
        if(T>3.4||!B){Cuts.RemoveAt(K);continue;}if(T<0)continue;
        constexpr double Snip=1.18,Half=172,High=128,X=-262;
        const double In=Ease(T/.3),Out=Ease((T-2.9)/.4),Up=In*(1.-Out);if(Up<=.01)continue;
        M.Set(WorldAt(Island,Pt(B->Cell),2),B->Turn*90.);const FTransform Lot0=M.Frame;
        // Two posts with a gold knob.
        for(double E:{-1.,1.}){const FSpot Post(M,V(X,E*Half,0),0,Up);const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{0,0,0xf4b63a},{25,0,0xf4b63a},{24,6,0xf4b63a},{5.4,11,0xffd978},{5.4,High,0xffd978}},12);M.Oval(V(0,0,High+9),V(11,11,11),0xffcf52,10,7);}
        const C Silk=Q.Tint,Edge=Mix(Q.Tint,0xffffff,.28);const FSkin Cloth0(M,ESurf::Cloth);
        for(double E:{-1.,1.})
        {
            // Each half hangs from its post. After the cut it swings down like a whip, the free end late.
            V Last(X,E*Half,High);constexpr int N=8;const double Piece=Half/N;
            for(int I=0;I<N;++I)
            {
                const double S=T-Snip-I*.035,Fall=S>0?(1.-FMath::Exp(-4.2*S)*FMath::Cos(8.5*S))*PI*.5:0.,Sag=FMath::Sin((I+.5)/N*PI*.5+PI*.5)*-.22,Dip=S>0?0:Sag+FMath::Sin(Now*2.6+I*.7)*.03;
                const double A=Fall+FMath::Max(0.,-Dip);const V Step(FMath::Sin(Now*3.+I)*(S>0?5.*FMath::Exp(-1.6*S):.6),-E*FMath::Cos(A)*Piece*In,-FMath::Sin(A)*Piece);
                const V Next=Last+Step,W(0,E*FMath::Sin(A)*13.,FMath::Cos(A)*13.);
                Flap(M,Last+W,Next+W,Next-W,Last-W,I%2?Silk:Edge);Last=Next;
            }
            if(T<Snip&&E>0)
            {
                // The bow in the middle.
                const FSpot Bow(M,V(X-5,0,Last.Z),0,.86*In*(1.+.06*FMath::Sin(T*9.)));GiantBow(M,V(0,0,-22),1.,0,Silk);
            }
        }
        if(T>=Snip&&T<Snip+1.5){const double S=T-Snip,Z=FMath::Max(12.,106.-560.*S*S);const FSpot Bow(M,V(X-5-S*34.,0,Z),FRotator(FMath::Min(80.,S*190.),S*60.,0),.86*(1.-Ease((S-1.1)/.4)));GiantBow(M,V(0,0,-22),1.,0,Silk);}
        // Scissors the size of a child, snipping twice.
        if(T>.45&&T<Snip+.55)
        {
            const double A=T-.45,Come=Ease(A/.32),Go=Ease((T-Snip-.16)/.35),Open=T<Snip?20.+16.*FMath::Abs(FMath::Sin(A*8.)):2.;
            // Held flat towards the lens: cut the proper way they would only show their edge.
            const FSpot Tool(M,V(X-92-(1.-Come)*130.-Go*150.,0,150+(1.-Come)*90.+Go*170.),FRotator(-12,0,0),(2.1*Come)*(1.-Go));
            for(double E:{-1.,1.}){const FSpot Arm(M,V::ZeroVector,E*Open*.5);{const FSkin Steel0(M,ESurf::Metal);Soft(M,V(22,E*2,0),{50,7,2.6},0xe8eef1,FRotator::ZeroRotator,1);M.Tri(V(47,E*5.4,0),V(60,0,0),V(47,-E*1.4,0),0xe8eef1);}const FSkin Grip(M,ESurf::Plastic);M.Ring(V(-24,-E*9,1.4),13,5,Q.Tint,14);M.Ring(V(-24,-E*9,-1.4),13,5,Q.Tint,14);Soft(M,V(-8,-E*3,0),{22,6,4},Q.Tint,FRotator(0,E*16,0),1);}
        }
        M.Frame=Lot0;
    }
}
// What concerns the boss or somebody the boss is talking to. It often happens on a page that covers the town.
static bool Personal(EHappen K)
{
    switch(K)
    {
    case EHappen::PerkLearned:case EHappen::PhotoPosted:case EHappen::ErrandDone:case EHappen::PartyDone:case EHappen::Medal:case EHappen::CommissionDone:case EHappen::Ranked:case EHappen::LevelUp:
    case EHappen::Trained:case EHappen::Stayed:case EHappen::WantsOut:case EHappen::Gifted:case EHappen::Befriended:case EHappen::LevelRaised:case EHappen::Elected:return true;
    default:return false;
    }
}
void UIslandFx::Watch(AIslandCaptain& Captain)
{
    const auto& G=Captain.Game;int Done=0;const double Now=Clock();
    const bool Behind=Captain.IsPlaying&&Captain.Page!=EPage::Play&&Captain.Page!=EPage::Errand&&Captain.Page!=EPage::Fishing&&Captain.Page!=EPage::Postcard;
    // What happened behind a page is answered when it closes, one after the other.
    if(!Behind&&Waiting.Num()&&Now>=NextAnswer){const auto E=Waiting[0];Waiting.RemoveAt(0);NextAnswer=Now+.8;Play(Captain,E);}
    for(int I=0;I<G.Recent.Num();++I)
    {
        const auto E=G.Recent[I];if(E.Serial<=LastEvent)continue;
        LastEvent=E.Serial;
        // A skipped evening brings dozens at once. A few of them are enough.
        if(E.Island!=Island)continue;
        // After a game the camera is still on its way back to the boss. What it does not see yet has to wait as well.
        const bool Cut=E.Kind==EHappen::PartyDone||E.Kind==EHappen::ErrandDone;
        if((Behind||Cut)&&Personal(E.Kind)){Waiting.RemoveAll([&](const FTideEvent& X){return X.Kind==E.Kind&&X.Id==E.Id;});if(Waiting.Num()>3)Waiting.RemoveAt(0);Waiting.Add(E);NextAnswer=Now+(Cut?.55:.25);continue;}
        if(++Done<=26)Play(Captain,E);
    }
}
void UIslandFx::Play(AIslandCaptain& Captain,const FTideEvent& E)
{
    if(Captain.Audio)Captain.Audio->Hear(Captain,E);
    auto& G=Captain.Game;const auto& L=G.Here();const double Now=Clock();const auto* B=Lot(G,E.Id);auto* S=Scene();
    const bool Placed=FMap::Inside(E.At);const V Here=Placed?WorldAt(Island,Pt(E.At),4):V::ZeroVector;
    const V Me=WorldAt(Island,G.S.Player,8);const double Big=FMath::Pow(Closeness,.5);
    auto PersonAt=[&](int Id){const auto* R=L.Person(Id);const auto* Q=S->RenderPos.Find(Id);return R?WorldAt(Island,Q?*Q:R->Position,8):V::ZeroVector;};
    auto ToMe=[&](EBit Kind,const V& From,int Count,double Wide,double Delay=0)
    {
        for(int I=0;I<FMath::Clamp(Count,1,8);++I)
        {
            FMote M;M.Look=ToPlayer;M.Life=float(.66+I*.05+Dice.FRand()*.12);M.Weight=float(150+Dice.FRand()*90);M.From=float(1.70*Big);M.To=float(.60*Big);M.Spread=float(Wide);M.Spin=float(Dice.FRandRange(-4.f,4.f));
            Throw(Kind,M,From,Delay+I*.075);
        }
    };
    auto Splash=[&](const V& At,double Size,int Drops)
    {
        for(int I=0;I<3;++I){FMote R;R.Look=Fx::Foam+Flat;R.Life=float(.9+I*.25);R.Tint=Paint(0xf4fdff);R.From=float(Size*.2);R.To=float(Size*(.9+I*.45));R.Power=float(.9-I*.2);Throw(R,At+V(0,0,3),I*.13);}
        for(int I=0;I<Drops;++I){const double A=Dice.FRand()*2*PI,F=.35+Dice.FRand()*.65;FMote M;M.Look=Fx::Drop+Along;M.Life=.62f;M.Tint=Paint(0xa9e4f4);M.Speed=FVector3f(V(FMath::Cos(A)*F*Size*1.5,FMath::Sin(A)*F*Size*1.5,Size*(2.8+Dice.FRand()*2.6)));M.Weight=980;M.From=float((4+Dice.FRand()*4)*Big);M.To=M.From*.6f;Throw(M,At+V(0,0,4),Dice.FRand()*.05);}
    };
    auto Bits0=[&](EBit Kind,const V& At,int Count,C Tint,double Power,double Size,double LifeTime=1.5)
    {
        for(int I=0;I<Count;++I){const double A=Dice.FRand()*2*PI;FMote M;M.Look=Flutter;M.Life=float(LifeTime*(.8+Dice.FRand()*.4));M.Tint=Paint(Mix(Tint,Dice.FRand()<.5?0xffffff:0x2b2118,Dice.FRand()*.22));M.Speed=FVector3f(V(FMath::Cos(A)*(.3+Dice.FRand()*.6),FMath::Sin(A)*(.3+Dice.FRand()*.6),1)*Power*(.6+Dice.FRand()*.6));M.Drag=.7f;M.Weight=900;M.From=M.To=float(Size*(.7+Dice.FRand()*.6)*Big);M.Spin=float(Dice.FRandRange(6.f,14.f));Throw(Kind,M,At,Dice.FRand()*.06);}
    };
    auto Leaves0=[&](const V& At,int Count,C Tint,double Power,EBit Kind=EBit::Leaf)
    {
        for(int I=0;I<Count;++I){const double A=Dice.FRand()*2*PI;FMote M;M.Look=Flutter;M.Life=float(2.6+Dice.FRand()*1.4);M.Tint=Paint(Mix(Tint,0xffffff,Dice.FRand()*.25));M.Speed=FVector3f(V(FMath::Cos(A),FMath::Sin(A),.9+Dice.FRand()*.8)*Power*(.4+Dice.FRand()*.7));M.Drag=2.4f;M.Weight=230;M.From=M.To=float((.9+Dice.FRand()*.5)*Big);M.Spin=float(Dice.FRandRange(3.f,7.f));M.Sway=22;M.Wind=.5f;Throw(Kind,M,At+V(FMath::Cos(A)*20,FMath::Sin(A)*20,Dice.FRand()*30),Dice.FRand()*.12);}
    };
    switch(E.Kind)
    {
    // ---- building
    case EHappen::BuildStarted:
        if(!B||IsRoad(B->Kind)){Dust(Here,190,7,46);Shock(Here,260,0xf2e6cd);break;}
        Hours.Add(E.Id,B->Hours);Pops.Add({E.Id,Now,B->Upgrade?1:0});
        Dust(Here,230,16,74,0xd3bd92,B->Upgrade?0:.16);Shock(Here,390,0xfff3da,.5,.16);
        Bits0(EBit::Clod,Here+V(0,0,20),B->Upgrade?6:14,0x9a7450,430,1.1);Bits0(EBit::Chip,Here+V(0,0,30),8,0xe0b577,470,1.);
        break;
    case EHappen::BuildDone:case EHappen::Upgraded:
    {
        if(!B)break;
        if(Mending.Remove(E.Id))
        {
            // Mended, not new: the scaffold comes down, it shakes itself once, and the glass shines.
            const V Mid0=Middle(*B);Hours.Remove(E.Id);Pops.Add({E.Id,Now,2});Dust(Mid0,235,10,56,0xdac6a0,0,120);Sparkle(Mid0+V(0,0,FMath::Clamp(Tall(*B),60.,500.)*.6),230,9,0xe8fbff,24,.25,.9);break;
        }
        const bool Up=E.Kind==EHappen::Upgraded;const C Brand=BrandOf(*B);const double High=FMath::Clamp(Tall(*B),60.,900.);const V Mid=Middle(*B);Hours.Remove(E.Id);
        if(OpenTile(B->Kind)||B->Kind==Grove||B->Kind==Fence){Dust(Mid,220,9,52);if(B->Kind==Garden||B->Kind==Park||B->Kind==Grove)Leaves0(Mid+V(0,0,40),16,B->Kind==Garden?0xff9fc0:0x8fcf5a,320,B->Kind==Garden?EBit::Petal:EBit::Leaf);Sparkle(Mid+V(0,0,50),190,8);break;}
        Pops.Add({E.Id,Now,Up?3:2});Dust(Mid,240,20,86,0xdac6a0,Up?.2:0.,190);Shock(Mid,Up?470:430,Brand,.6,Up?.2:0.);
        if(Up)
        {
            // Light climbs around the house in a spiral, then paper from the roof.
            for(int I=0;I<36;++I){const double T=I/36.,A=T*4.4*PI;FMote M;M.Look=Fx::Twinkle+Loose;M.Life=.70f;M.Tint=Paint(I%2?0xffe28a:Mix(Brand,0xffffff,.4));M.From=float(62*Big);M.To=float(30*Big);M.Speed=FVector3f(0,0,60);M.Power=1.4f;Throw(M,Mid+V(FMath::Cos(A)*285,FMath::Sin(A)*285,20+T*High),.2+T*.55);}
            for(int I=0;I<3&&!Calm;++I){FMote M;M.Look=Fx::Ring+Flat;M.Life=.85f;M.Tint=Paint(I%2?C(0xffe28a):Mix(Brand,0xffffff,.45));M.From=300;M.To=400;M.Speed=FVector3f(0,0,float(High/.62));M.Drag=.5f;M.Power=.62f;Throw(M,Mid+V(0,0,10),.2+I*.13);}
            Light(Mid+V(0,0,High),0xffe28a,1.1,1.3f,1100,520,.45);
            Confetti(Mid+V(0,0,High+20),54,Brand,560,.9,.72);Icons(Fx::Star,Mid+V(0,0,High+150),FMath::Clamp(B->Level,1,3),0xffc93c,0xe08a12,82,2.3,40,176,.6);
        }
        else if(Sells(B->Kind)||Plans[B->Kind].Group>=4)
        {
            Cuts.Add({E.Id,Now+.35,Brand});const double Snip=.35+1.18;const V Door=Front(*B,262,70);const V Side0=FRotator(0,B->Turn*90.,0).RotateVector(V(0,205,0));
            Sparkle(Door+V(0,0,40),30,5,0xffffff,40,Snip-.05,.4);Confetti(Door-Side0,46,Brand,640,.42,Snip);Confetti(Door+Side0,46,Brand,640,.42,Snip);Confetti(Mid+V(0,0,High+10),48,Brand,470,.9,Snip+.12);
        }
        else Confetti(Mid+V(0,0,High+10),26,Brand,420,.8,.08);
        break;
    }
    case EHappen::RoadDone:
    {
        // Fresh asphalt: low dust to both sides, a run of light over the surface, a little steam.
        const double Late=FMath::Fmod(RoadLate,1.2);RoadLate=Now-LastRoad<.25?RoadLate+.07:0;LastRoad=Now;
        Dust(Here,215,8,44,0xd6d2c6,Late,110);Shock(Here+V(0,0,8),300,0xffffff,.45,Late,.55);
        for(int I=0;I<3;++I){FMote M;M.Look=Fx::Steam+Loose;M.Life=1.8f;M.Tint=Paint(0xffffff);M.Speed=FVector3f(0,0,46);M.Drag=.6f;M.From=26;M.To=float(70*Big);M.Power=.28f;M.Wind=.5f;Throw(M,Here+V(Dice.FRandRange(-120.f,120.f),Dice.FRandRange(-120.f,120.f),14),Late+.2+I*.25);}
        break;
    }
    case EHappen::Demolished:
        if(B&&B->Cell!=E.At)
        {
            // It moved: dust where it stood, a flight, and a thump where it lands.
            Pops.Add({E.Id,Now,4,WorldAt(Island,Pt(E.At),2)});Dust(Here,210,12,58);const V To=Middle(*B);
            Dust(To,240,20,82,0xd6c39b,Calm?0.:.50,210);Shock(To,440,0xfff3da,.5,Calm?0.:.50);Bits0(EBit::Clod,To+V(0,0,12),0,0x9a7450,300,1.);
            if(S->Flora)S->Flora->Shake(Pt(B->Cell),520);break;
        }
        if(IsRoad(E.A)||OpenTile(E.A)){Dust(Here,200,9,54);Bits0(EBit::Stone,Here+V(0,0,10),7,0xffffff,330,.55);break;}
        Dust(Here,215,14,88,0xcdbd9c,.10,190);Dust(Here,120,6,112,0xdccdb0,.30,150);Dust(Here,60,3,74,0xc4b393,.46,80);Bits0(EBit::Stone,Here+V(0,0,60),12,0xffffff,430,.7,2.);Bits0(EBit::Chip,Here+V(0,0,70),12,0xd9a869,430,1.4,2.);Shock(Here,400,0xe9dcc2,.6,.42,.6);
        break;
    // ---- trade
    case EHappen::ShopSale:
    {
        if(!B||Inside::Bare(B->Id))break;auto& Sale=Sales.FindOrAdd(E.Id);Sale.Yuan+=E.B; // with the roof off one sees the counter itself
        const V Door=Front(*B,70,95);if(Now<Sale.Next||Now-LastSale<.24||!Seen(Door))break;
        const int Count=Sale.Yuan>=320?3:Sale.Yuan>=110?2:1;Sale.Yuan=0;Sale.Next=Now+1.7+Dice.FRand()*1.1;LastSale=Now;
        V From=Door;if(const auto* Known=Kit::LifeOf(*B);Known&&Known->Lamps.Num()){const V Q=Known->Lamps[0].At;From=Middle(*B)+FRotator(0,B->Turn*90.,0).RotateVector(V(Q.X+26,Q.Y*.8,88));}
        Coins(From,FRotator(0,B->Turn*90.,0).RotateVector(V(-1,0,0)),Count);break;
    }
    case EHappen::ProductionDone:
    {
        if(!B||Now-LastGoods<.5||!Seen(Middle(*B)))break;LastGoods=Now;
        const V From=Front(*B,150,70),To=Front(*B,238,6);FMote M;M.Look=Leap;M.Life=1.5f;M.Speed=FVector3f(To-From);M.Rest=.46f;M.Weight=70;M.From=M.To=float(.95*Big);
        Throw(BitOf(E.A),M,From);Dust(To,18,4,20,0xdac6a0,.46,60);break;
    }
    case EHappen::CargoArrived:case EHappen::ShipArrived:
        if(const auto* Depot=L.ById(L.Nearest(Warehouse,L.Dock));Depot&&Depot->Ready())
        {
            // The drone lets go of its parcel right here.
            const UStaticMeshComponent* Flyer=nullptr;
            if(S->Traffic)for(const auto& X:S->Traffic->Afloat)if(X.Value&&X.Value->IsVisible()&&X.Key.GetPlainNameString()==TEXT("Drone")&&FVector::Dist2D(X.Value->GetComponentLocation(),Middle(*Depot))<900.)Flyer=X.Value.Get();
            if(Flyer)
            {
                const V From=Flyer->GetComponentLocation()-V(0,0,52),To=Front(*Depot,205,6);FMote M;M.Look=Leap;M.Life=4.2f;M.Speed=FVector3f(To-From);M.Rest=.46f;M.Weight=22;M.From=M.To=float(1.7*Big);M.Spin=.35f;
                Throw(EBit::Parcel,M,From);Dust(To,30,8,34,0xdac6a0,.46,95);Shock(To,120,0xfff3da,.35,.46,.5);break;
            }
        }
        if(const auto* Depot=L.ById(L.Nearest(Warehouse,L.Dock));Depot&&Depot->Ready())
            for(int I=0;I<3;++I){const V From=Front(*Depot,120,60),To=Front(*Depot,205+I*14,6)+FRotator(0,Depot->Turn*90.,0).RotateVector(V(0,(I-1)*54.,0));FMote M;M.Look=Leap;M.Life=2.6f;M.Speed=FVector3f(To-From);M.Rest=.42f;M.Weight=80;M.From=M.To=float(.95*Big);Throw(EBit::Parcel,M,From,I*.18);Dust(To,20,4,22,0xdac6a0,I*.18+.42,60);}
        break;
    case EHappen::Exported:case EHappen::OrderDone:
        if(const auto* Office=L.ById(L.Nearest(Hall,Cell(G.S.Player))))Coins(Front(*Office,90,90),Front(*Office,200)-Front(*Office,90),3);
        break;
    // ---- guests
    case EHappen::BoatIn:
    {
        // Two short blasts of the horn.
        const V Out=(Here-WorldAt(Island,P(Island==0?8:5,0),0)).GetSafeNormal2D();V At=Here+Out*430.+V(0,0,330);
        if(S->Traffic)if(const auto* Ship=S->Traffic->Afloat.FindRef(TEXT("Ferry")).Get();Ship&&Ship->IsVisible())At=Ship->GetComponentTransform().TransformPosition(V(-47,0,446));
        for(int J=0;J<2;++J)
        {
            for(int I=0;I<5;++I){FMote M;M.Look=Fx::Steam+Loose;M.Life=float(1.5+Dice.FRand()*.5);M.Tint=Paint(0xffffff);M.Speed=FVector3f(Dice.FRandRange(-26.f,26.f),Dice.FRandRange(-26.f,26.f),float(190-I*22));M.Drag=1.7f;M.From=float(30*Big);M.To=float((104+I*12)*Big);M.Power=1;M.Wind=.6f;Throw(M,At,J*.55+I*.045);}
            if(!Calm)for(int I=0;I<2;++I){FMote R;R.Look=Fx::Ring+Loose;R.Life=.6f;R.Tint=Paint(0xffffff);R.From=float(30*Big);R.To=float(170*Big);R.Power=.16f;Throw(R,At,J*.55+I*.13);}
        }
        break;
    }
    case EHappen::Reviewed:
    {
        const auto* Post=G.S.VisitorBook.Posts.FindByPredicate([&](const FTIReview& R){return R.Id==E.Id;});const auto* Spot=Post?Lot(G,Post->Place):L.At(E.At);
        if(Now-LastReview<.6||(E.B>1&&E.B<5))break;LastReview=Now;
        const V Over=Spot?Middle(*Spot,Tall(*Spot)+90):Placed?Here+V(0,0,240):Me+V(0,0,260);
        if(E.B>=5){Icons(Fx::Star,Over,5,0xffc93c,0xe08a12,50,2.4,30,98);Sparkle(Over+V(0,0,20),230,10,0xfff0b8,22,.35,.8);}
        else {FMote M;M.Look=Fx::Grump+Icon;M.Life=2.9f;M.Tint=Paint(0xaeb8c2);M.Tint2=Paint(0x6b7783);M.From=M.To=float(96*FMath::Pow(Closeness,.7));M.Speed=FVector3f(0,0,60);M.Drag=2.6f;M.Spin=Calm?0.f:.05f;Throw(M,Over);}
        break;
    }
    // ---- progress, from a small ring to fireworks
    case EHappen::Ranked:
        if(E.A<E.B){Shock(Me,330,0xffd65a,.7);Icons(Fx::Star,Me+V(0,0,270),FMath::Clamp(E.B-E.A,1,5),0xffc93c,0xe08a12,52,2.4,40,104);Confetti(Me+V(0,0,60),40,0xffc53d,620,.6);if(E.A<=5)for(int I=0;I<3;++I)Firework(Me+V(Dice.FRandRange(-600.f,600.f),Dice.FRandRange(-600.f,600.f),0),760,I%2?0xffd65a:0xff6b5b,I%3,.3+I*.45,.8);}
        else {FMote M;M.Look=Fx::Grump+Icon;M.Life=2.6f;M.Tint=Paint(0xb7c0c9);M.Tint2=Paint(0x6b7783);M.From=M.To=float(78*FMath::Pow(Closeness,.7));M.Speed=FVector3f(0,0,60);M.Drag=2.6f;Throw(M,Me+V(0,0,270));}
        break;
    case EHappen::Chapter:
        for(int I=0;I<4;++I){const double A=I*PI*.5+.6;const V At=Me+V(FMath::Cos(A)*430,FMath::Sin(A)*430,20);Confetti(At,46,I%2?0x12b5a6:0xff6b5b,900,.35,I*.16);Dust(At,20,4,26,0xffffff,I*.16,60);}
        for(int I=0;I<8;++I)Firework(Me+V(Dice.FRandRange(-1100.f,1100.f),Dice.FRandRange(-900.f,1300.f),0),820+Dice.FRand()*260,Festive(I),I%4,.35+I*.38,.95);
        for(int I=0;I<9;++I){FMote M;M.Look=Hover;M.Life=float(6.5+Dice.FRand()*2);M.Tint=Paint(Festive(I));M.Speed=FVector3f(Dice.FRandRange(-22.f,22.f),Dice.FRandRange(-22.f,22.f),float(150+Dice.FRand()*70));M.From=M.To=float(1.05*Big);M.Sway=9;M.Wind=.3f;Throw(EBit::Balloon,M,Me+V(Dice.FRandRange(-420.f,420.f),Dice.FRandRange(-420.f,420.f),40),I*.14);}
        break;
    case EHappen::CommunityDone:
        {const V At=Placed?Here:Me;for(int I=0;I<4;++I)Firework(At+V(Dice.FRandRange(-500.f,500.f),Dice.FRandRange(-500.f,500.f),0),820,Festive(I+2),I%4,I*.4,.9);Confetti(At+V(0,0,120),60,0x12b5a6,760,.6);}break;
    case EHappen::LevelUp:
        for(int I=0;I<3;++I){FMote R;R.Look=Fx::Ring+Flat;R.Life=.85f;R.Tint=Paint(I%2?0xffe28a:0x7ff0dc);R.From=float(40);R.To=float(170+I*30);R.Speed=FVector3f(0,0,150);R.Drag=.8f;R.Power=.85f;Throw(R,Me+V(0,0,6),I*.16);}
        Sparkle(Me+V(0,0,90),130,20,0xfff0b8,20,.05,1.1);Icons(Fx::Star,Me+V(0,0,290),3,0xffc93c,0xe08a12,54,2.1,40,112,.15);Light(Me+V(0,0,160),0xffe28a,.9,1.2f,800,420);break;
    case EHappen::PerkLearned:
    {
        // Between the boss and nobody else: a thread of light winds up from the feet, in the colour of the line. The sixth step earns a little more.
        static constexpr C Lines[]={0xffc93c,0x2fd0b8,0xff7a9a,0x5aa6ff};const C K=Lines[FMath::Clamp(E.A,0,3)];const bool Last=E.B>=6;const int N=Calm?12:20+FMath::Clamp(E.B,1,6)*3;
        for(int I=0;I<N;++I){const double T=double(I)/N,A=T*(2.4+E.B*.25)*2*PI;FMote M;M.Look=(I%2?Fx::Dab:Fx::Twinkle)+Loose;M.Life=.85f;M.Tint=Paint(I%6?K:C(0xffffff));M.Tint2=Paint(K);M.From=float((I%2?34:66)*Big);M.To=float((I%2?16:28)*Big);M.Speed=FVector3f(0,0,46);M.Power=I%2?1.5f:1.25f;Throw(M,Me+V(FMath::Cos(A),FMath::Sin(A),0)*FMath::Lerp(96.,40.,T)+V(0,0,10+T*205),T*.65);}
        Shock(Me,Last?270:180,K,.6);Icons(Fx::Star,Me+V(0,0,288),1,K,Mix(K,0x1b2f4a,.45),Last?68:52,1.9,44,60,.55);Light(Me+V(0,0,150),K,.9,.9f,620,300,.3);if(Last)Confetti(Me+V(0,0,110),24,K,460,.5,.6);break;
    }
    case EHappen::ErrandDone:
    {
        // Back from the round with the parcels: a star for every one the ride was worth. After the run: gold, silver, bronze, or paper for everybody else.
        const bool Race=E.A>=10;const int Rank=Race?E.A-10:0,Good=Race?FMath::Clamp(4-Rank,0,3):FMath::Clamp(E.A,0,3);static constexpr C Cup0[]={0xffc93c,0xc9d5de,0xe39a5c};
        const C Metal0=Race&&Rank>=1&&Rank<=3?Cup0[Rank-1]:C(0xffc93c);Shock(Me,Good>=3?330:240,Metal0,.65);Sparkle(Me+V(0,0,110),120,6+Good*5,Mix(Metal0,0xffffff,.35),20,.05,1.);
        if(Good)Icons(Fx::Star,Me+V(0,0,285),Good,Metal0,Mix(Metal0,0x5a3208,.45),54,2.4,42,112,.15);
        else for(int I=0;I<3;++I){FMote M;M.Look=Fx::Steam+Loose;M.Life=1.1f;M.Tint=Paint(0xffffff);M.Speed=FVector3f(Dice.FRandRange(-40.f,40.f),Dice.FRandRange(-40.f,40.f),56);M.Drag=1.6f;M.From=float(12*Big);M.To=float(38*Big);M.Power=.7f;Throw(M,Me+V(0,0,170),I*.22);}      // out of breath
        if(Good>=2||Race)Confetti(Me+V(0,0,90),Good>=3?64:Good==2?36:18,Race?Metal0:C(0xff6b5b),620,.58,.15);
        if(Race&&Rank==1&&!Calm)for(int I=0;I<3;++I)Firework(Me+V(Dice.FRandRange(-520.f,520.f),Dice.FRandRange(-420.f,620.f),0),820,I%2?0xff6b5b:0xffc53d,I,.35+I*.4,.85);
        if(!Race&&E.B>0)Coins(Me+V(0,0,95),Me-Focus+V(1,0,0),FMath::Clamp(E.B,1,3),.35);
        break;
    }
    case EHappen::PartyDone:
    {
        // Where the boss lent a hand: paper in the colours of the day, balloons when it went well. The stars are on the card already.
        const int Good=FMath::Clamp(E.B,0,3);const FTIPlace* Spot=nullptr;V At=Me;
        if(E.A==NationalDay)Spot=Lot(G,Captain.Party.Place);
        else if(E.A==BeerFest){Spot=L.ById(L.Nearest(Barbecue,Cell(G.S.Player)));if(!Spot)Spot=L.ById(L.Nearest(Kitchen,Cell(G.S.Player)));}
        if(Spot)At=Middle(*Spot,FMath::Clamp(Tall(*Spot),40.,520.));else if(E.A==MusicFest||E.A==CanoeRace||E.A==NewYear)At=Fest::Waterside(G,E.A).Shore.Frame().TransformPosition(V(260,0,60));
        for(int Round=0;Round<2;++Round)
        {
            // If nobody can see the place from here, the boss gets it instead.
            if(Round&&Seen(At,.95))break;const V Here0=Round?Me+V(0,0,90):At;if(!Good){Dust(Here0,40,5,34,0xffffff,0,40);continue;}
            Confetti(Here0,14+Good*18,Festive(E.A),430.+Good*70.,.85);Confetti(Here0,8+Good*8,Festive(E.A+2),520.+Good*60.,.5,.22);Sparkle(Here0+V(0,0,30),150,4+Good*4,0xfff0b8,20,.1,1.);
            if(Good==3)for(int I=0;I<(Calm?2:6);++I){FMote M;M.Look=Hover;M.Life=float(6.+Dice.FRand()*2.);M.Tint=Paint(Festive(I+E.A));M.Speed=FVector3f(Dice.FRandRange(-26.f,26.f),Dice.FRandRange(-26.f,26.f),float(150+Dice.FRand()*60));M.From=M.To=float(1.05*Big);M.Sway=9;M.Wind=.3f;Throw(EBit::Balloon,M,Here0+V(Dice.FRandRange(-190.f,190.f),Dice.FRandRange(-190.f,190.f),20),I*.12);}
        }
        break;
    }
    case EHappen::PhotoPosted:
    {
        // Somebody out there likes it. The better the picture, the more hearts climb past the phone, each a little to the other side.
        const int N=FMath::Clamp(E.B/14,1,7);const double Size=46*FMath::Pow(Closeness,.7);{FMote M;M.Look=Fx::Twinkle+Loose;M.Life=.26f;M.Tint=Paint(0xffffff);M.From=float(110*Big);M.To=float(60*Big);M.Power=2.2f;Throw(M,Me+V(0,0,140));}
        const double A0=FMath::DegreesToRadians(double(Turn)*.01);const V Side0(-FMath::Sin(A0),FMath::Cos(A0),0);
        for(int I=0;I<N;++I){FMote M;M.Look=Fx::Heart+Icon;M.Life=float(1.9+Dice.FRand()*.5);M.Tint=Paint(I%3==1?0xff7d9c:0xff3f63);M.Tint2=Paint(0xffffff);M.From=M.To=float(Size*(.72+.5*Dice.FRand()));M.Speed=FVector3f(Side0*((I%2?1.:-1.)*(50.+Dice.FRand()*90.))+V(0,0,270+Dice.FRand()*110));M.Drag=.85f;M.Sway=float(12+Dice.FRand()*10);M.Spin=Calm?0.f:.16f;Throw(M,Me+Side0*((I%2?1.:-1.)*26.)+V(0,0,190),.12+I*.17);}
        if(E.B>=85)Sparkle(Me+V(0,0,170),130,9,0xffd0dc,20,.3,1.);break;
    }
    case EHappen::Medal:case EHappen::CommissionDone:
        Shock(Me,250,0xffd65a,.6);Sparkle(Me+V(0,0,110),110,13,0xffe28a,18);Confetti(Me+V(0,0,90),18,0xffc53d,480,.55,.05);break;
    case EHappen::ComboMade:
    {
        // Everybody who belongs to it lights up, and sparks hop from door to door.
        TArray<V> Doors;for(const auto& X:L.Places)if(X.Combo>>E.A&1&&X.Ready())Doors.Add(Middle(X,FMath::Clamp(Tall(X),20.,420.)*.5+40));
        if(Doors.IsEmpty())Doors.Add(Me+V(0,0,120));
        for(int I=0;I<FMath::Min(Doors.Num(),7);++I)
        {
            Shock(FVector(Doors[I].X,Doors[I].Y,Top(FVector2D(Doors[I]))*0+WorldAt(Island,P(Doors[I].X,Doors[I].Y)/Unit,8).Z),360,0x37e0c8,.8,I*.22);Sparkle(Doors[I]+V(0,0,40),200,9,0x9ff5e6,22,I*.22,.9);
            if(I+1<FMath::Min(Doors.Num(),7))for(int J=0;J<10;++J){const V Way=Doors[I+1]-Doors[I];FMote M;M.Look=Fx::Twinkle+Loose;M.Life=.7f;M.Tint=Paint(J%2?0xffe28a:0x7ff0dc);M.From=float(52*Big);M.To=float(22*Big);M.Power=1.4f;const double T=(J+.5)/10.;Throw(M,Doors[I]+Way*T+V(0,0,FMath::Sin(T*PI)*210),I*.22+T*.4);}
        }
        break;
    }
    case EHappen::Trending:
    {
        // Phones go up all over town.
        int Count=0;for(const auto& Q:S->GuestPos)if(Count<26){const V At=WorldAt(Island,Q.Value,150);if(!Seen(At))continue;const double T=Dice.FRand()*2.4;FMote M;M.Look=Fx::Twinkle+Loose;M.Life=.22f;M.Tint=Paint(0xffffff);M.From=float(84*Big);M.To=float(44*Big);M.Power=2.4f;Throw(M,At,T);if(Count%3==0)Icons(Fx::Heart,At+V(0,0,90),1,0xff5b77,0xffffff,36,1.5,60,40,T+.1);++Count;}
        Confetti(Me+V(0,0,90),30,0xff5b77,620,.6);Icons(Fx::Heart,Me+V(0,0,280),3,0xff5b77,0xffffff,52,2.2,46,116);break;
    }
    case EHappen::FestivalStart:Show=1;Confetti(Me+V(0,0,90),36,0xff6b5b,640,.6);break;
    // ---- people
    case EHappen::Gifted:case EHappen::Befriended:case EHappen::Married:case EHappen::StoryDone:
        if(const V At=PersonAt(E.Id);!At.IsZero())
        {
            const bool Much=E.Kind!=EHappen::Gifted;Icons(Fx::Heart,At+V(0,0,245),Much?3:1,0xff4d6d,0xffffff,Much?52:50,1.9,50,108);
            if(Much)Sparkle(At+V(0,0,120),90,8,0xffd0dc,14);if(E.Kind==EHappen::Married||E.Kind==EHappen::StoryDone)Leaves0(At+V(0,0,170),22,0xffa9c4,260,EBit::Petal);
        }
        break;
    case EHappen::MovedIn:case EHappen::Born:
        if(Placed){Confetti(Here+V(0,0,240),20,0xffc53d,380,.7);Icons(Fx::Heart,Here+V(0,0,350),1,0xff7a8f,0xffffff,46,1.9,46);}break;
    // ---- the boss at work
    case EHappen::Planted:Bits0(EBit::Clod,Here+V(0,0,12),12,0x8a6246,300,.9);Dust(Here,110,5,30,0xb89a78);break;
    case EHappen::Watered:
    {
        // A fan of water from the hose, a splash where every drop lands, a veil of spray over the bed.
        const V Hand=Me+(Here-Me).GetSafeNormal2D()*45.+V(0,0,112);
        for(int I=0;I<(Calm?26:54);++I)
        {
            const V Aim=Here+V(Dice.FRandRange(-205.f,205.f),Dice.FRandRange(-205.f,205.f),6);const double T=.46+Dice.FRand()*.20;FMote M;M.Look=Fx::Drop+Along;M.Life=float(T);M.Tint=Paint(I%3?0x7fd8ff:0xc9f2ff);
            M.Speed=FVector3f((Aim-Hand)/T+V(0,0,490*T));M.Weight=980;M.From=float((7.5+Dice.FRand()*5.5)*Big);M.To=M.From;M.Aspect=1.25f;const double Late=I*.013;Throw(M,Hand,Late);
            if(I%2==0){FMote R;R.Look=Fx::Splash+Icon;R.Life=.42f;R.Tint=Paint(0xd6f5ff);R.From=R.To=float(30*Big);Throw(R,Aim+V(0,0,20),Late+T);}
        }
        for(int I=0;I<7;++I){FMote M;M.Look=Fx::Steam+Loose;M.Life=1.5f;M.Tint=Paint(0xe2f7ff);M.Speed=FVector3f(Dice.FRandRange(-26.f,26.f),Dice.FRandRange(-26.f,26.f),34);M.Drag=1;M.From=float(50*Big);M.To=float(135*Big);M.Power=.42f;M.Wind=.4f;Throw(M,Here+V(Dice.FRandRange(-150.f,150.f),Dice.FRandRange(-150.f,150.f),40),.40+I*.07);}
        Sparkle(Here+V(0,0,30),190,8,0xe8fbff,15,.75,.7);break;
    }
    case EHappen::Harvested:ToMe(BitOf(E.A),Here+V(0,0,40),E.B,150);Leaves0(Here+V(0,0,40),9,E.A==Tide::Grain?0xe8c465:0x86c455,220);Sparkle(Here+V(0,0,50),150,6);break;
    case EHappen::Gathered:
        if(E.A==Timber){Leaves0(Here+V(0,0,260),20,0x86c455,240);Bits0(EBit::Chip,Here+V(0,0,60),10,0xe2b57a,380,1.);ToMe(EBit::Log,Here+V(0,0,60),E.B,70,.15);}
        else if(E.A==Rock){Bits0(EBit::Stone,Here+V(0,0,40),12,0xffffff,420,.6);Dust(Here,80,8,40,0xd6d6d2);ToMe(EBit::Stone,Here+V(0,0,40),E.B,60,.12);}
        else {Leaves0(Here+V(0,0,60),9,E.A==Honey?0xffc9d8:0x86c455,200,E.A==Honey?EBit::Petal:EBit::Leaf);ToMe(BitOf(E.A),Here+V(0,0,50),E.B,60);}
        break;
    case EHappen::Discovered:Sparkle(Here+V(0,0,70),120,14,0xfff0b8,22);Shock(Here,240,0xffe28a);break;
    case EHappen::Cleaned:Dust(Here,40,7,34,0xf4f6f6);Sparkle(Here+V(0,0,40),80,8,0xe8fbff,18,.1);break;
    case EHappen::FishCast:if(Captain.Page==EPage::Fishing)break;Splash(V(Here.X,Here.Y,S->WaterHeight+4),42,10);break;
    case EHappen::FishCaught:if(Captain.Page==EPage::Fishing)break;Splash(V(Here.X,Here.Y,S->WaterHeight+4),78,22);ToMe(EBit::Fish,V(Here.X,Here.Y,S->WaterHeight+10),1,10,.05);Sparkle(Me+V(0,0,120),70,7,0xe8fbff,16,.6);break;
    case EHappen::FishLost:if(Captain.Page==EPage::Fishing)break;Splash(V(Here.X,Here.Y,S->WaterHeight+4),50,8);break;
    case EHappen::Cooked:for(int I=0;I<5;++I){FMote M;M.Look=Fx::Steam+Loose;M.Life=1.4f;M.Tint=Paint(0xffffff);M.Speed=FVector3f(0,0,90);M.Drag=1;M.From=float(12*Big);M.To=float(44*Big);M.Power=.8f;Throw(M,Me+V(Dice.FRandRange(-16.f,16.f),Dice.FRandRange(-16.f,16.f),110),I*.12);}break;
    case EHappen::Ate:Icons(Fx::Heart,Me+V(0,0,235),1,0xff7a6b,0xffffff,30,1.3,50);break;
    case EHappen::StormNear:if(!Calm){Debris(E.A<=1?9:5);if(S->Flora)S->Flora->Shake(FVector2D(Focus)/Unit,2600);}break;      // the first gust, days before the rest
    case EHappen::StormDamage:
    {
        // Something gives way: splinters, a shower of sparks, and the sign sails off across the street.
        const V Mid=B?Middle(*B):Here,Way(Lee.X,Lee.Y,0);const double High=B?FMath::Clamp(Tall(*B),70.,460.):120.;const V Edge=Mid+V(0,0,High*.8);if(B)Pops.Add({E.Id,Now,3});
        for(int I=0;I<26;++I){const double A=Dice.FRand()*2*PI;FMote M;M.Look=Tumble;M.Life=float(1.5+Dice.FRand()*1.3);M.Tint=Paint(Mix(I%3?0xd9a869:0xeef1f2,0x2b2118,Dice.FRand()*.2));M.Speed=FVector3f(Way*(340.+Dice.FRand()*620.)+V(FMath::Cos(A)*190,FMath::Sin(A)*190,210+Dice.FRand()*260));M.Weight=520;M.Sway=float(8+Dice.FRand()*26);M.Spin=float(7+Dice.FRand()*8);M.From=M.To=float((3.+Dice.FRand()*3.)*Big);Throw(EBit::Chip,M,Edge+V(FMath::Cos(A)*150,FMath::Sin(A)*150,0),Dice.FRand()*.22);}
        {FMote M;M.Look=Tumble;M.Life=4.4f;M.Tint=Paint(B?BrandOf(*B):C(0xf0483e));M.Speed=FVector3f(Way*1080.+V(0,0,170));M.Weight=62;M.Sway=float(80);M.Spin=4.4f;M.From=M.To=float(2.35*Big);Throw(EBit::Board,M,B?Front(*B,150,High*.62):Edge,.12);}
        for(int I=0;I<16;++I){const V D=Dice.GetUnitVector();FMote M;M.Look=Fx::Spark+Along;M.Life=float(.4+Dice.FRand()*.4);M.Tint=Paint(0xfff1c0);M.Tint2=Paint(0xff8a2a);M.Speed=FVector3f(D*230.+V(0,0,130));M.Weight=820;M.From=float(8*Big);M.To=float(3*Big);M.Power=1.7f;M.Aspect=1.6f;Throw(M,Edge,.05+Dice.FRand()*.3);}
        Light(Edge,0xffd8a0,.5,1.8f,900,420,.06);Dust(Mid,210,9,66,0xc9ccc8,.1,170);Leaves0(Edge,16,0x9ab06a,460);KickAt=Now;break;
    }
    case EHappen::Shortage:if(E.A==1)Brown=Now+6.;break;
    // ---- behind the counter, and the staff
    case EHappen::StoodIn:
        if(B&&E.A>0){const V Over=Middle(*B,Tall(*B)+110);Icons(Fx::Star,Over,FMath::Clamp(E.A,1,5),0xffc93c,0xe08a12,46,2.2,30,92);if(E.A>=4){Sparkle(Over,190,10,0xfff0b8,20,.3);Confetti(Front(*B,120,90),24,BrandOf(*B),460,.6,.2);}}break;
    case EHappen::Trained:if(const V At=PersonAt(E.Id);!At.IsZero()){Icons(Fx::Star,At+V(0,0,250),FMath::Clamp(E.B,1,5),0xffc93c,0xe08a12,50,2.3,46,98);Sparkle(At+V(0,0,130),110,10,0xfff0b8,19);}break;
    case EHappen::Stayed:if(const V At=PersonAt(E.Id);!At.IsZero()){Icons(Fx::Heart,At+V(0,0,255),1,0xff4d6d,0xffffff,58,2.1,50);Icons(Fx::Heart,At+V(0,0,215),2,0xff7d9c,0xffffff,24,1.5,86,150,.18);}break;
    case EHappen::WantsOut:
        if(const V At=PersonAt(E.Id);!At.IsZero()){
            // A small cloud of their own, and it rains on nobody else.
            const double Size=92*FMath::Pow(Closeness,.7);FMote M;M.Look=Fx::Grump+Icon;M.Life=3.6f;M.Tint=Paint(0x9aa6b3);M.Tint2=Paint(0x4f5c69);M.From=M.To=float(Size);M.Speed=FVector3f(0,0,30);M.Drag=2.6f;M.Spin=Calm?0.f:.05f;Throw(M,At+V(0,0,262));
            const double A0=FMath::DegreesToRadians(double(Turn)*.01);const V Side0(-FMath::Sin(A0),FMath::Cos(A0),0);
            for(int I=0;I<16;++I){FMote D;D.Look=Fx::Drop+Along;D.Life=.44f;D.Tint=Paint(0x7fc4ee);D.Speed=FVector3f(0,0,-70);D.Weight=560;D.From=float(9*FMath::Pow(Closeness,.6));D.To=D.From;D.Power=1;Throw(D,At+Side0*(((I*5)%7-3)*.21*Size)+V(0,0,262-Size*.28),.45+I*.17);}
        }break;
    // ---- the typhoon
    case EHappen::StormEye:
        if(E.A==1){if(Captain.Audio)Captain.Audio->Gull();break;}    // the quiet speaks for itself, and so do the gulls
        for(int I=0;I<(Calm?6:18);++I){const V At=Me+V(Dice.FRandRange(-1500.f,1500.f),Dice.FRandRange(-1500.f,1500.f),0);Leaves0(V(At.X,At.Y,Top(FVector2D(At))+40),3,0x9ab06a,520);}
        if(S->Flora)S->Flora->Shake(G.S.Player,2200);Debris(Calm?6:20);NextSquall=Now;Strike(true);break;
    // ---- the country. Fires look after themselves, see Alarm()
    case EHappen::CrimeDone:if(B)Patrol(Captain,*B,E.A==1);break;
    case EHappen::RouteOpened:Welcome(Captain,E.A);break;
    case EHappen::Outbreak:Alert();if(B)Fetch(Captain,*B);break;
    case EHappen::LevelRaised:Salute(Captain,E.A,E.B);break;
    case EHappen::Elected:if(E.A==1)Cheers(Captain);break;
    case EHappen::StormPassed:if(E.A!=TurnHit||E.B==0){Sparkle(Me+V(0,0,120),160,14,0xfff0b8,20);Confetti(Me+V(0,0,90),26,0xffc53d,560,.6);}break;
    default:break;
    }
}
void UIslandFx::Arch(AIslandCaptain& Captain)
{
    const auto& R=Captain.Errand;if(!R.Stage){Through=Handed=0;return;}
    const auto Around=[&](FVector2D Tile,double Up){return WorldAt(Island,Tile,Up);};
    if(R.Mode==FErrand::Parcels)
    {
        // A door got its parcel: a heart from whoever opened it, coins for the tip.
        const int N=R.Made();if(N<=Handed){Handed=FMath::Min(Handed,N);return;}Handed=N;
        if(R.Drops.IsValidIndex(R.Last))
        {
            const auto& Drop=R.Drops[R.Last];const double A=FMath::DegreesToRadians(Drop.Yaw);const V At=Around(Drop.At,8),In(FMath::Cos(A),FMath::Sin(A),0);
            Icons(Fx::Heart,At+In*85.+V(0,0,250),1,0xff4d6d,0xffffff,58,1.7,52);Sparkle(At+V(0,0,90),110,8,0xffe28a,18);Coins(At+In*60.+V(0,0,100),In*-1.,FMath::Clamp(Drop.Tip/25,1,3),.1);
        }
        return;
    }
    if(R.Course.Num()<3)return;
    // The clock stops a few steps before the arch. The paper waits until the boss is under it.
    const bool Boss=R.Home>0&&(FVector2D::Distance(R.At,R.Course[0])<.75||R.Clock>R.Home+1.1);
    int Home=Boss?8:0;for(const auto& One:R.Field)Home+=One.Home>0;                                                  // eight: that one was the boss
    if(Home<=Through){Through=FMath::Min(Through,Home);return;}
    const bool Mine=Boss&&Through<8;const int First=(Home%8)==1&&Through==0?1:0;Through=Home;
    // Paper out of both posts and off the bar, in towards the middle, so that whoever comes through runs into it.
    const V Mid=Around(R.Course[0],8),Way=(Around(R.Along(1.),8)-Mid).GetSafeNormal2D(),Side(-Way.Y,Way.X,0);const int Much=Mine?46:First?34:16;
    for(double E:{-1.,1.})Confetti(Mid+Side*(E*190.)+V(0,0,170),Much,E>0?0xffc53d:0xff6b5b,560,.5,E>0?.05:0.);
    Confetti(Mid+V(0,0,330),Much/2,0x2fd0b8,260,1.1,.08);
    if(Mine){Shock(Mid,380,0xffd65a,.55);Sparkle(Mid+V(0,0,240),240,16,0xfff0b8,24,.05,1.);Icons(Fx::Star,Mid+V(0,0,430),1,0xffc93c,0xe08a12,72,1.8,40);}
}
void UIslandFx::Tick(AIslandCaptain& Captain,double Dt)
{
    auto& G=Captain.Game;auto* S=Scene();const double Now=Clock();
    if(Captain.Lens){Sight=Captain.Lens->GetForwardVector();Slope=FMath::Tan(FMath::DegreesToRadians(Captain.Lens->FieldOfView*.5));}
    Calm=Captain.Subtle;Closeness=FMath::Clamp(Captain.LensReach/8571.,.30,2.4);Focus=Captain.LookAt;Turn=int(FMath::Fmod(Captain.LiveYaw,360.)*100.);
    if(Epoch!=Captain.Epoch||Island!=G.S.Local||Season!=G.S.Season())
    {
        Clear();Epoch=Captain.Epoch;Island=G.S.Local;Season=G.S.Season();LastEvent=G.EventSerial;
        const bool Zero=Island==0;const FLinearColor Outline(float((Zero?8.:5.)*Unit),float((Island==1?-1.5:0.)*Unit),float((Zero?15.5:11.8)*Unit),float((Island==2?14.5:18.5)*Unit));
        for(auto* M:{Air.Get(),Bits.Get()}){M->SetVectorParameterValue(TEXT("Isle"),Outline);M->SetScalarParameterValue(TEXT("Which"),float(Island));}
    }
    if(Layers!=GTideFx)
    {
        // A layer was switched on or off: start clean, so that nothing of it keeps running. Comparisons are only fair this way.
        Layers=GTideFx;Clear();LastEvent=G.EventSerial;Rain=Rainbow=Sheets=0;BoltAt=-9;Bolt->SetVisibility(false);
        for(int I=PRain;I<=PStorm;++I){Pools[I].Shown=false;Parts[Pools[I].Part]->SetVisibility(false);}
    }
    double Began=FPlatformTime::Seconds();auto Lap=[&](int I){const double T=FPlatformTime::Seconds();Spent[I]+=(T-Began)*1000.;Began=T;};
    {const V Hand=WorldAt(Island,G.S.Player,105);Bits->SetVectorParameterValue(TEXT("Hero"),FLinearColor(float(Hand.X),float(Hand.Y),float(Hand.Z),1));}
    Roofs(Captain);
    if(GTideFx&1)
    {
        Watch(Captain);Arch(Captain);
        // Work goes on: every finished stage settles with a small bump.
        for(const auto& B:G.Here().Places)if(B.Hours>0&&!IsRoad(B.Kind))
        {
            if(B.Repair)Mending.Add(B.Id);
            int& Left=Hours.FindOrAdd(B.Id,B.Hours);if(Left==B.Hours)continue;
            Left=B.Hours;Pops.Add({B.Id,Now,1});if(Seen(Middle(B)))Dust(Middle(B),225,7,42,0xd3bd92,0,90);
        }
        Bounce(Captain);
    }
    else LastEvent=G.EventSerial;
    Lap(0);
    if(GTideFx&2)
    {
        if(Now>=NextSurvey){NextSurvey=Now+.5;Survey(Captain);}
        Festival(Captain,Dt);
    }
    if(GTideFx&1){Alarm(Captain,Dt);Flooding(Captain,Dt);}
    Lap(1);
    if(GTideFx&4)Weather(Captain,Dt);
    Lap(2);
    if(GTideFx&8)TickLife(Captain,Dt);
    Lap(3);
    // The few things that are drawn afresh while they last.
    Batch Drawn;Drawn.Deform=true;
    if(GTideFx&1){Ribbons(Captain,Drawn);Drawn.Set(V::ZeroVector);Hoses(Captain,Drawn,Dt);}
    if(Drawn.Pos.Num()||Props->GetNumSections())Drawn.Bake(Props,S->Base,0,true);
    if(!(GTideFx&2)&&Grid!=1){Grid=1;S->Base->SetScalarParameterValue(TEXT("Power"),1);}
    if((++Tidy&63)==0)for(int I=0;I<Pools.Num();++I)if(I<PRain||I>PStorm)Settle(I);
    Lap(4);
    Report(Captain);
}
void UIslandFx::Shed()
{
    // Everything here that throws light on the street says so at the pace the lamps are worked out.
    auto* S=Scene();const double Now=Clock();
    for(int I=Flashes.Num()-1;I>=0;--I)
    {
        const auto& F=Flashes[I];const double T=(Now-F.Start)/F.Life;if(T>=1.){Flashes.RemoveAtSwap(I);continue;}
        if(T>=0.){const double Fade=FMath::Square(1.-T);S->Shine(1700000+I,F.At,F.Tint,float(F.Power*Fade),F.Range,F.Pool);}
    }
    for(const auto& X:Shining)S->Shine(X.Key,X.Value.At,X.Value.Tint,X.Value.Power,X.Value.Range,X.Value.Pool);
}
void UIslandFx::Report(const AIslandCaptain& Captain)
{
    // Tide.FxCost 1: mean and 95th percentile per layer, so the effects can be judged without the crowd.
    if(!GTideFxCost){for(double& X:Spent)X=0;return;}
    for(int I=0;I<6;++I){History[I].Add(float(Spent[I]));Spent[I]=0;}
    if(History[0].Num()<300)return;
    static const TCHAR* Names0[]={TEXT("events"),TEXT("shops"),TEXT("weather"),TEXT("animals"),TEXT("props"),TEXT("machines")};
    FString Line;TArray<float> Whole;Whole.SetNumZeroed(300);
    for(int I=0;I<6;++I){double Sum=0;for(int J=0;J<300;++J){Sum+=History[I][J];Whole[J]+=History[I][J];}History[I].Sort();Line+=FString::Printf(TEXT(" %s %.3f/%.3f"),Names0[I],Sum/300.,History[I][285]);History[I].Reset();}
    double Sum=0;for(float X:Whole)Sum+=X;Whole.Sort();
    int Alive=0,Shown=0;for(const auto& P0:Pools){Shown+=P0.Shown;for(double X:P0.Ends)Alive+=X>Clock();Alive+=P0.Live-P0.Free.Num();}
    UE_LOG(LogTideIsland,Display,TEXT("FX COST mean %.3f p95 %.3f max %.3f ms |%s | %d particles in %d pools, %d steady, weather %d"),Sum/300.,Whole[285],Whole[299],*Line,Alive,Shown,Runs.Num(),Captain.Game.S.Weather);
}

#if TIDE_TOOLS
// Review only: Tide.Happen <event number> <A> <B> [building kind]. The event lands at the nearest building of that kind, else at the player.
static FAutoConsoleCommandWithWorldAndArgs GTideHappen(TEXT("Tide.Happen"),TEXT("Tide.Happen <event> <A> <B> [kind]: pretend that something happened, to look at its effect."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        auto* P0=World&&World->GetFirstPlayerController()?Cast<AIslandCaptain>(World->GetFirstPlayerController()->GetPawn()):nullptr;if(!P0||Args.IsEmpty())return;
        if(Args[0]==TEXT("bolt")){if(P0->Scene&&P0->Scene->Fx)P0->Scene->Fx->Strike(true);return;}
        if(Args[0]==TEXT("thief")){if(P0->Scene&&P0->Scene->Fx)P0->Scene->Fx->Tempt();return;}
        if(Args[0]==TEXT("fish")){if(P0->Scene&&P0->Scene->Fx)P0->Scene->Fx->Hop();return;}
        if(Args[0]==TEXT("dark")){P0->Game.S.Storm.Dark=P0->Game.S.Minute+90;return;}
        if(Args[0]==TEXT("hurt")){for(const auto& B:P0->Game.Here().Places)if(B.Repair)UE_LOG(LogTideIsland,Display,TEXT("HURT kind %d at %d %d, %d hours to go, day %d %d:%02d"),B.Kind,B.Cell.X,B.Cell.Y,B.Hours,P0->Game.S.Day,P0->Game.S.Minute/60,P0->Game.S.Minute%60);return;}
        // Trouble for reviews, written straight into this game: burn <kind> [hours], quench <1 saved, 0 lost>, fever <days> [sprayed], reef <percent>, rise <mm>,
        // crime <kind> <caught>, level <service> <level>, elected.
        const auto Arg=[&](int I,int Default){return Args.IsValidIndex(I)?FCString::Atoi(*Args[I]):Default;};
        if(Args[0]==TEXT("burn")||Args[0]==TEXT("quench"))
        {
            auto& G=P0->Game;auto& L=G.Here();auto& Q=G.S.Alarms;
            if(Args[0]==TEXT("burn")){if(auto* B=L.ById(L.Nearest(Arg(1,0),Cell(P0->Lensing.Camera?P0->Lensing.Look:G.S.Player)))){Q.Fires.RemoveAll([&](const FTIFire& F){return F.Place==B->Id;});FTIFire F;F.Island=L.Id;F.Place=B->Id;F.Hours=Arg(2,0);Q.Fires.Add(F);UE_LOG(LogTideIsland,Display,TEXT("BURN %d at %d %d, engine %d"),B->Id,B->Cell.X,B->Cell.Y,int(EngineFor(G,L.Id,B->Cell)!=nullptr));}}
            else {for(const auto& F:Q.Fires)if(auto* B=L.ById(F.Place)){if(Arg(1,1)){B->Repair=B->Upgrade=true;B->Hours=3+B->Level;B->Status=TEXT("维修中");}else {B->Hours=FMath::Max(4,Plans[B->Kind].Hours*2/3);B->Upgrade=B->Repair=false;B->Level=1;B->Status=TEXT("重建中");}}Q.Fires.Reset();}
            ++G.Revision;return;
        }
        if(Args[0]==TEXT("fever")){P0->Game.S.Alarms.Fever=Arg(1,5);P0->Game.S.Alarms.Sprayed=Arg(2,0)!=0;return;}
        if(Args[0]==TEXT("reef")){P0->Game.S.Sea.Reef=Arg(1,80);return;}
        if(Args[0]==TEXT("rise")){P0->Game.S.Sea.Rise=Arg(1,0);return;}
        if(Args[0]==TEXT("cat")){P0->Game.S.Happenings.Cat=P0->Game.S.Happenings.Badge=true;return;}
        auto Num=[&](int I,int Default){return Args.IsValidIndex(I)?FCString::Atoi(*Args[I]):Default;};
        auto& G=P0->Game;const auto& L=G.Here();FTideEvent E;E.Kind=EHappen(FMath::Clamp(Num(0,0),0,int(EHappen::Count)-1));E.A=Num(1,-1);E.B=Num(2,0);E.Island=G.S.Local;E.At=Cell(G.S.Player);E.Day=G.S.Day;E.Minute=G.S.Minute;
        if(Num(3,-1)>=0)if(const auto* B=L.ById(L.Nearest(Num(3,0),Cell(P0->Lensing.Camera?P0->Lensing.Look:G.S.Player)))){E.Id=B->Id;E.At=B->Cell;}
        if(E.Kind==EHappen::Trained||E.Kind==EHappen::Stayed||E.Kind==EHappen::WantsOut||E.Kind==EHappen::Gifted||E.Kind==EHappen::Befriended||E.Kind==EHappen::Married)
        {
            // Whoever is drawn nearest to the middle of the picture.
            const FVector2D Look=P0->Lensing.Camera?P0->Lensing.Look:G.S.Player;double Least=1.e9;
            if(P0->Scene)for(const auto& Q:P0->Scene->RenderPos)if(const double D=FVector2D::DistSquared(Q.Value,Look);D<Least&&L.Person(Q.Key)){Least=D;E.Id=Q.Key;}
        }
        if(Args[0]==TEXT("crime")){E.Kind=EHappen::CrimeDone;E.B=300;if(const auto* B=L.ById(L.Nearest(Arg(1,0),Cell(P0->Lensing.Camera?P0->Lensing.Look:G.S.Player)))){E.Id=B->Id;E.At=B->Cell;}E.A=Arg(2,1);}
        if(Args[0]==TEXT("sick")){E.Kind=EHappen::Outbreak;if(const auto* B=L.ById(L.Nearest(Arg(1,2),Cell(P0->Lensing.Camera?P0->Lensing.Look:G.S.Player)))){E.Id=B->Id;E.At=B->Cell;}G.S.Alarms.Fever=FMath::Max(3,G.S.Alarms.Fever);}
        if(Args[0]==TEXT("route")){E.Kind=EHappen::RouteOpened;E.A=Arg(1,0);}
        if(Args[0]==TEXT("level")){E.Kind=EHappen::LevelRaised;E.A=Arg(1,0);E.B=Arg(2,2);}
        if(Args[0]==TEXT("elected")){E.Kind=EHappen::Elected;E.A=1;}
        E.Serial=++G.EventSerial;G.Recent.Add(E);
    }));
#endif
