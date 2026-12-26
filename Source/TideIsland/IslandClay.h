#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "IslandData.h"

class UStaticMesh;
class UMaterialInterface;

namespace Tide::Clay
{
using V=FVector;
using P=FVector2D;
using C=uint32;
inline C Mix(C A,C B,double T)
{
    T=FMath::Clamp(T,0.,1.);
    int r=int((A>>16&255)*(1-T)+(B>>16&255)*T);
    int g=int((A>>8&255)*(1-T)+(B>>8&255)*T);
    int b=int((A&255)*(1-T)+(B&255)*T);
    return (r<<16)|(g<<8)|b;
}
inline C Shade(C A,double T){return T<1?Mix(A,0x182942,1.-T):Mix(A,0xfff0cf,T-1.);}
inline FLinearColor RGB(C A){return FLinearColor::FromSRGBColor(FColor(uint8(A>>16),uint8(A>>8),uint8(A),255));}
inline V Rad(double A,double R=1.,double H=0.){return V(R*FMath::Cos(A),R*FMath::Sin(A),H);}
inline double Noise(int X,int Y,int Salt)
{
    uint32 A=uint32(X)*34793u+uint32(Y)*84521u+uint32(Salt)*185273u;
    A=(A^(A>>16))*0x7feb352du; A=(A^(A>>15))*0x846ca68bu;
    return double((A^(A>>16))&65535)/65535.;
}
constexpr C Chalk=0xfff0cc, TimberBrown=0x875439, Wood=0xc6874e, Dark=0x34394b, Board=0xe5b078, Sail=0xfff7dc, TileRed=0xd45439, Blue=0x317087, Green=0x719e3b, Pine=0x297462, Saffron=0xffb73e, Glass=0x468c9e;
constexpr C Coats[]={0xe95738,0x1c7c91,0xeab543,0x729d56,0x8267a6,0xd76580,0x445675,0xf0d7a9,0x369e90,0xa85347,0xe68139,0x4974b8};
// What a surface is made of. Written to UV0.x so one material can paint wood, stone and cloth differently.
// Glow is anything that shines by itself after dark (neon, LED, lit signs). Glass shows sky by day and a lit room at night.
// Ribbed is corrugated painted steel: the ribs run along Grain.
enum class ESurf : uint8 { Paint, Wood, Stone, Cloth, Metal, Leaf, Soil, Skin, Tile, Brick, Straw, Hair, Fur, Glow,
    Glass, Asphalt, Solar, Plastic, Concrete, Ribbed, Count };
// Vertex layout shared by every solid mesh:
//   Color.rgb  pigment,  Color.a  baked ambient occlusion (255 = open),
//   UV0.x      ESurf,    UV0.y    wind weight 0..1 (0 = rigid, 1 = leaf tip),
//   Tangent    direction of the grain (planks, brushed metal, ribs). Static batches only.
// Set Surf/Sway before adding geometry. RawUV keeps explicit texture coordinates instead (water).
struct Batch
{
    TArray<V> Pos,Nrm;
    TArray<int32> Ind;
    TArray<FVector2D> UV;
    TArray<FColor> Col;
    TArray<FProcMeshTangent> Tangents;
    FTransform Frame=FTransform::Identity;
    int Detail=1;
    bool Deform=false;
    bool Plain=false;      // far away: round things keep the few sides they ask for
    int SeasonId=0;
    int TileSeed=1;
    bool Furled=false;     // wind is coming: parasols, awnings and sails are drawn folded and tied, see IslandClimate.h
    int Shades=0;          // how many of them were drawn
    ESurf Surf=ESurf::Paint;
    double Sway=0;
    V Grain=V::ZeroVector; // zero = automatic: Box, Beam and Tube use their long axis, everything else runs level
    bool RawUV=false;
    bool Instanced=false; // the meadow draws the plants, so planted plots only bake their rigid parts
    void Reserve(int N);
    void Bake(UProceduralMeshComponent* Target,UMaterialInterface* Mat,int Section=0,bool Shadows=true);
    void Set(V At,double Yaw=0.,double Scale=1.);
    // Bakes soft contact shadows into vertex alpha with a small voxel grid. Call once after a mesh is complete.
    void Occlude(double Strength=.75,double GroundZ=-1.e9,int From=0);
    void Append(const Batch& Other,const FTransform& At);
    void Local(V At,FRotator Rot=FRotator::ZeroRotator,double Size=1.);
    void Tri(V A,V B,V D,C K);
    void Gradient(V A,V B,V D,C CA,C CB,C CD,V U=V::ZeroVector);
    void Quad(V A,V B,V D,V E,C K);
    void Box(V Center,V Size,C K,FRotator Rot=FRotator::ZeroRotator);
    void Beam(V A,V B,double Width,double Depth,C K);
    void Tube(V A,V B,double R0,double R1,C K,int Steps=8,bool Cap=true);
    void Drum(V Base,double R0,double R1,double H,C K,int Seg=10);
    void Oval(V Center,V Radius,C K,int Steps=7,int Rings=4,double Jitter=0);
    void Disk(V At,double Radius,C K,int Seg=18);
    void Ring(V At,double R,double Width,C K,int Steps=40,double StartA=0,double EndA=2*PI);
    void TriangleIndex(int A,int B,int D);
    int Vertex(V A,V N,C K,P Tex=P::ZeroVector);
    void TreeModel(V O,double Size,int Type,int Var);
    void Grass(V O,double Size,int Var);
    void Flowers(V O,double Size,C K,int Var);
    void Stone(V O,double Size,int Var);
    void FenceModel(V A,V B,int Count=4,C Paint=Board);
    void Lantern(V P0,double Scale=1);
    void Barrel(V O,double Scale=1);
    void Crate(V O,double Scale=1,C FruitColor=0);
    void Bench(V O,double Scale=1);
    void Arch(V O,double W,double H,C Paint);
    void Umbrella(V O,double Size,C K);
    void Boat(V O,double Size,C K,bool HasSail);
    void Crop(V O,int Type,double Phase,int Seed);
    void Build(const FTIPlace& B,int Island,int RoadMask);
    void Person(V Base,double Yaw,double Walk,double Power,int Skin,int Coat,int Hair,int Hat,int Age,bool Hero,double Activity);
    void Animal(V Base,double Yaw,int Type,double Walk);
    void Object(const FTINode& N,int I,int Day,bool Low);
};
// Sides of something round of this radius: never fewer than asked for, and enough that no corner shows. Four or less are meant to be corners,
// and what moves every frame keeps what it asked for.
inline int Rounded(const Batch& M,double Radius,int Least)
{
    return M.Deform||M.Plain||!M.Detail||Least<=4?Least:FMath::Max(Least,FMath::Min(44,FMath::CeilToInt(3.3*FMath::Sqrt(FMath::Abs(Radius*M.Frame.GetScale3D().X)))));
}
// Turns finished geometry into a runtime static mesh, for instancing. Keeps the vertex layout above.
UStaticMesh* MakeStaticMesh(UObject* Outer,const Batch& Source,UMaterialInterface* Material);
}
