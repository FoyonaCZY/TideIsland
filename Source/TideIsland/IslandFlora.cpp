#include "IslandFlora.h"
#include "IslandFestivalSite.h"
#include "CoastalScene.h"
#include "IslandCommunityArt.h"
#include "IslandCaptain.h"
#include "IslandFx.h"
#include "IslandRoads.h"
#include "IslandHarbour.h"
#include "TideIsland.h"
#include "Async/ParallelFor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"

// Where every plant and rock stands, and the instanced components that draw them.
// One component per plant mesh covers the whole island: the GPU culls and picks the level of detail per instance.
using namespace Tide;
using namespace Tide::Flora;
using Tide::Clay::P;
using Tide::Clay::V;

namespace Tide::Flora
{
using namespace Clay;
namespace
{
constexpr int Fine=4;                 // ground colour samples per tile
constexpr int Floats=6;               // instance data, see Scripts/Materials/foliage.py
constexpr double WindX=.9,WindY=.436,WindYaw=25.8;     // same direction as the rest of the weather
constexpr double Slab=230.;            // streets bring their own numbers, see Clay::Roads

enum class EPaintwork : uint8 {Grass,Leaf,Clay};
struct FHabit {EPaintwork Paint;double Near,Far;bool Shadow;};
// Material, the camera distances where the mesh gets simpler, and whether it casts a shadow.
FHabit Habit(uint32 Id)
{
    switch(KindOf(Id))
    {
    case EPlant::Lawn:case EPlant::Clover:case EPlant::Fallen:case EPlant::Creeper:case EPlant::Wrack:return {EPaintwork::Grass,2900,8200,false};
    case EPlant::Meadow:case EPlant::Tall:case EPlant::Bloom:case EPlant::Fern:case EPlant::Dune:return {EPaintwork::Grass,3300,9400,false};
    case EPlant::Crop:return {EPaintwork::Grass,3500,9800,VariantOf(Id)/4>Carrot};
    case EPlant::Reed:case EPlant::Bouquet:return {EPaintwork::Grass,3500,9800,false};
    case EPlant::Tree:return {EPaintwork::Leaf,4000,12200,true};
    case EPlant::Shrub:case EPlant::Hedge:case EPlant::Bedding:case EPlant::Berry:return {EPaintwork::Leaf,3500,10200,true};
    case EPlant::Pebble:case EPlant::Grate:case EPlant::Basin:return {EPaintwork::Clay,3000,8000,false};
    case EPlant::Toadstool:case EPlant::Shell:case EPlant::Litter:return {EPaintwork::Clay,2600,7000,false};
    default:return {EPaintwork::Clay,3600,11000,true};
    }
}

// Hands finished geometry straight to the renderer. Levels[0] is the closest one.
UStaticMesh* Solidify(UObject* Outer,TConstArrayView<FShape> Levels,UMaterialInterface* Material,const FHabit& How)
{
    auto* Mesh=NewObject<UStaticMesh>(Outer);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Plant")));Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f); // the stand-alone game asks for it
    Mesh->NeverStream=true;Mesh->bDoFastBuild=true;Mesh->bSupportRayTracing=false;
    Mesh->SetRenderData(MakeUnique<FStaticMeshRenderData>());
    auto* Data=Mesh->GetRenderData();
    Data->AllocateLODResources(Levels.Num());
    FBox Box(ForceInit);double Radius=0;
    const int Channels=How.Paint==EPaintwork::Leaf?3:1;
    for(int L=0;L<Levels.Num();++L)
    {
        const auto& Shape=Levels[L];const auto& B=Shape.B;
        auto& Out=Data->LODResources[L];
        const int N=B.Pos.Num();
        TArray<FStaticMeshBuildVertex> Points;Points.SetNumZeroed(N);
        for(int I=0;I<N;++I)
        {
            auto& X=Points[I];
            X.Position=FVector3f(B.Pos[I]);X.Color=B.Col[I];
            const FVector3f Normal(B.Nrm[I].GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector));
            const FVector3f Tangent=FVector3f::CrossProduct(FMath::Abs(Normal.Z)>.9f?FVector3f::RightVector:FVector3f::UpVector,Normal).GetSafeNormal();
            X.TangentX=Tangent;X.TangentY=FVector3f::CrossProduct(Normal,Tangent);X.TangentZ=Normal;
            X.UVs[0]=FVector2f(B.UV[I]);
            if(Channels>1&&Shape.Hinge.IsValidIndex(I)){const auto& H=Shape.Hinge[I];X.UVs[1]=FVector2f(H.X,H.Y);X.UVs[2]=FVector2f(H.Z,H.W);}
            Box+=B.Pos[I];
        }
        TArray<uint32> Index;Index.Reserve(B.Ind.Num()+Shape.Thin.Num());
        for(int I:B.Ind)Index.Add(uint32(I));
        for(int I:Shape.Thin)Index.Add(uint32(I));
        Out.VertexBuffers.PositionVertexBuffer.Init(Points,true);
        Out.VertexBuffers.StaticMeshVertexBuffer.Init(Points,Channels,true);
        Out.VertexBuffers.ColorVertexBuffer.Init(Points,true);
        Out.bHasColorVertexData=true;
        auto& Section=Out.Sections.AddDefaulted_GetRef();
        Section.FirstIndex=0;Section.NumTriangles=Index.Num()/3;Section.MinVertexIndex=0;Section.MaxVertexIndex=FMath::Max(0,N-1);
        Section.MaterialIndex=0;Section.bEnableCollision=false;Section.bCastShadow=true;
        const auto Stride=N>65535?EIndexBufferStride::Force32Bit:EIndexBufferStride::Force16Bit;
        Out.IndexBuffer.SetIndices(Index,Stride);
        Out.DepthOnlyIndexBuffer.SetIndices(Index,Stride);
        Out.bHasDepthOnlyIndices=true;Out.DepthOnlyNumTriangles=Index.Num()/3;
    }
    Mesh->InitResources();
    // Room for wind, so nothing is culled while it leans into the picture.
    Box=Box.ExpandBy(How.Paint==EPaintwork::Clay?2.:FMath::Min(30.,Box.GetExtent().GetMax()*.18));
    Data->Bounds=FBoxSphereBounds(Box);Radius=Box.GetExtent().Size();
    Mesh->CalculateExtendedBounds();
    // Distances are meant for the classic 55 degree lens at 16:9. Screen size keeps them right for any lens.
    const double Reach=2.*.5*(16./9.)/FMath::Tan(FMath::DegreesToRadians(27.5))*Radius;
    const double Switch[]={0,How.Near,How.Far};
    for(int L=0;L<Levels.Num();++L)Data->ScreenSize[L].Default=L==0?1.f:float(Reach/Switch[FMath::Min(L,2)]);
    Mesh->CreateBodySetup();
    return Mesh;
}

// ---------------------------------------------------------------- who stands where

struct FBlock {P C,H;double Round;uint8 Type;const FLotPlan* Plan=nullptr;};      // something plants keep away from, in cm around the tile being planted
enum : uint8 {Paved,Wall,Soil,Trunk,Boulders,Rail,Post,Cropped,Yard};             // Yard: a lot whose open ground is known
double Distance(const FBlock& B,const P& Q)
{
    const P D(FMath::Abs(Q.X-B.C.X)-B.H.X,FMath::Abs(Q.Y-B.C.Y)-B.H.Y);
    return P(FMath::Max(D.X,0.),FMath::Max(D.Y,0.)).Size()+FMath::Min(FMath::Max(D.X,D.Y),0.)-B.Round;
}
using FBlocks=TArray<FBlock,TInlineAllocator<40>>;

struct FSurvey
{
    const FTILand& L;int Island,Season,Day;
    TArray<FIntPoint> Marks; // tiles where a joint project stands
    TArray<int16> Place,Node;TArray<uint8> Near;TArray<uint32> Code;TArray<uint8> Shade;
    TArray<Clay::Roads::FTread> Trodden;TMap<int,TArray<int>> TrodOn;   // worn paths, by tile
    TMap<int,TArray<P>> Boarded;                                        // boards on the beach, by tile, in cm from its middle
    TArray<Clay::Roads::FTread> Short;TMap<int,TArray<int>> ShortOn;    // kept short for a festival
    const TMap<int32,FLotPlan>& Lots;
    explicit FSurvey(const FSim& Sim,const TMap<int32,FLotPlan>& Known):L(Sim.Here()),Island(Sim.S.Local),Season(Sim.S.Season()),Day(Sim.S.Day),Lots(Known)
    {
        Place.Init(-1,FMap::Size);Node.Init(-1,FMap::Size);Near.Init(9,FMap::Size);Code.Init(LandStamp(Sim.S.Local)*97u,FMap::Size);
        for(int I=0;I<L.Nodes.Num();++I)if(FMap::Inside(L.Nodes[I].Cell))
        {
            const auto& N=L.Nodes[I];const int Id=FMap::Id(N.Cell);
            Node[Id]=int16(I);Code[Id]=5000+N.Kind*8+N.Variant*101+(N.RestUntil>Day?1:0);
        }
        for(const auto& B:Clay::Landmarks(Sim,Island))if(FMap::Inside(B.Cell)){Marks.Add(B.Cell);Code[FMap::Id(B.Cell)]+=7;}
        for(int I=0;I<L.Places.Num();++I)if(FMap::Inside(L.Places[I].Cell))
        {
            const auto& B=L.Places[I];const int Id=FMap::Id(B.Cell);
            Place[Id]=int16(I);Code[Id]=20000+B.Kind*16+B.Turn*4+(B.Hours>0&&!B.Upgrade?1:0)+(B.Kind==Garden?B.Id%4*4000:0)+(Treed(B.Kind)?(B.Level*8+B.Style)*30000:0);
            if(const auto* Plan=PlanOf(B))Code[Id]=HashCombine(Code[Id],Plan->Stamp);
            if(Large(B.Kind))ForCells(B,[&](FIntPoint Q)
            {
                if(!FMap::Inside(Q))return;Place[FMap::Id(Q)]=int16(I);Code[FMap::Id(Q)]=Code[Id];
                for(int X=-6;X<=6;++X)for(int Y=-6;Y<=6;++Y)if(const FIntPoint T=Q+FIntPoint(X,Y);FMap::Inside(T)){auto& Dist=Near[FMap::Id(T)];Dist=FMath::Min(Dist,uint8(FMath::Max(FMath::Abs(X),FMath::Abs(Y))));}
            });
            if(B.Kind==Grove)continue;
            for(int X=-6;X<=6;++X)for(int Y=-6;Y<=6;++Y)
            {
                const FIntPoint T=B.Cell+FIntPoint(X,Y);
                if(FMap::Inside(T)){auto& D=Near[FMap::Id(T)];D=FMath::Min(D,uint8(FMath::Max(FMath::Abs(X),FMath::Abs(Y))));}
            }
        }
        // The shape of a street tile depends on neighbours further away than the grass beside it looks.
        for(const auto& B:L.Places)if(IsRoad(B.Kind)&&FMap::Inside(B.Cell))
        {
            const auto Tile=Clay::Roads::Look([&](FIntPoint Q){return PlaceAt(Q);},B.Cell);
            Code[FMap::Id(B.Cell)]+=uint32(Tile.Mask|Tile.Front<<4|Tile.Door<<8|Tile.Corner<<12)*40000u;
        }
        Clay::Roads::Treads(L,[&](FIntPoint Q){return PlaceAt(Q);},Trodden);
        for(int I=0;I<Trodden.Num();++I)
        {
            const auto& X=Trodden[I];const int Id=FMap::Id(X.Cell);TrodOn.FindOrAdd(Id).Add(I);
            Code[Id]=HashCombine(Code[Id],uint32(FMath::RoundToInt(X.At.X+500)*1009+FMath::RoundToInt(X.At.Y+500)*7+FMath::RoundToInt(X.Half)));
        }
        Fest::Mown(Sim,Short);for(int I=0;I<Short.Num();++I){const int Id=FMap::Id(Short[I].Cell);ShortOn.FindOrAdd(Id).Add(I);Code[Id]=HashCombine(Code[Id],uint32(FMath::RoundToInt(Short[I].At.X+500)*1013+FMath::RoundToInt(Short[I].At.Y+500)*11));}
        TArray<Clay::Harbour::FPlank> Planks;Clay::Harbour::Boards(L,Island,Planks);
        for(int I=0;I<Planks.Num();I+=2)
        {
            const FIntPoint T=Cell(Planks[I].At);if(!FMap::Inside(T))continue;const P At=(Planks[I].At-Pt(T))*Unit;
            Boarded.FindOrAdd(FMap::Id(T)).Add(At);auto& Hash=Code[FMap::Id(T)];Hash=HashCombine(Hash,uint32(FMath::RoundToInt(At.X+500)*1009+FMath::RoundToInt(At.Y+500)*7));
        }
    }
    const FTIPlace* PlaceAt(FIntPoint T)const{if(!FMap::Inside(T))return nullptr;const int I=Place[FMap::Id(T)];return I<0?nullptr:&L.Places[I];}
    const FTINode* NodeAt(FIntPoint T)const{if(!FMap::Inside(T))return nullptr;const int I=Node[FMap::Id(T)];return I<0?nullptr:&L.Nodes[I];}
    bool Road(FIntPoint T)const{const auto* B=PlaceAt(T);return B&&IsRoad(B->Kind);}
    const FLotPlan* PlanOf(const FTIPlace& B)const{return IsRoad(B.Kind)||Planted(B.Kind)?nullptr:Lots.Find(B.Id);}
};

uint32 Mixed(FIntPoint T,int Salt){uint32 A=uint32(T.X+64)*73856093u^uint32(T.Y+64)*19349663u^uint32(Salt)*83492791u;A^=A>>13;A*=0x5bd1e995u;return A^(A>>15);}
double Fbm(const P& Q,double F,double Salt){return FMath::PerlinNoise2D(Q*F+P(Salt,Salt*1.7))+.5*FMath::PerlinNoise2D(Q*F*2.13+P(Salt*2.1,Salt));}

}
double Bald(int Island,const P& Q){return Fbm(Q,.43,Island*4.3+23.)-.60+.10*FMath::PerlinNoise2D(Q*3.3+P(7.1,1.9))-.30*FMath::SmoothStep(3.,2.,Coast(Island,Q));}
double Veld(int Island,const P& Q){const double A=Fbm(Q,.082,Island*1.9+17.)+.22*FMath::PerlinNoise2D(Q*.61+P(2.2,8.4));return FMath::Sign(A)*FMath::SmoothStep(.10,.52,FMath::Abs(A));}
uint8 FLotPlan::At(const FVector2D& World)const
{
    const double A=FMath::DegreesToRadians(Turn);const P D=World-Mid,Q(D.X*FMath::Cos(A)+D.Y*FMath::Sin(A),D.Y*FMath::Cos(A)-D.X*FMath::Sin(A));
    const int X=FMath::FloorToInt32(Q.X/25.+NX*.5),Y=FMath::FloorToInt32(Q.Y/25.+NY*.5);return X<0||Y<0||X>=NX||Y>=NY?0:Cover[X*NY+Y];
}
namespace
{
P Wander(const FTINode& N,int Island)
{
    // Nature does not stand on a grid. Stay close enough that the click target still fits.
    const uint32 H=Mixed(N.Cell,Island+5);
    return P(int(H%41)-20,int(H/41%41)-20)/Unit;
}
ESpecies SpeciesOf(const FTINode& N,int Island)
{
    const P Q=Pt(N.Cell);const double Sea=Coast(Island,Q);const uint32 H=Mixed(N.Cell,17);
    if(Sea<3.1){const int Pick=int(H%10);return Island==2?(Pick<7?ESpecies::Palm:ESpecies::Pandanus):Pick<4?ESpecies::Palm:Pick<6?ESpecies::Pandanus:ESpecies::Pine;}
    if(N.Variant%5==2)return ESpecies::Citrus;
    if(N.Variant%5==4)return ESpecies::Cherry;
    const double G=Fbm(Q,.17,Island*3.7+1.3);
    if(H%9==0)return ESpecies(H/9%4);
    if(H%12==5)return ESpecies::Frangipani;
    return G>.24?ESpecies::Birch:G<-.20?ESpecies::Pine:H%3==1?ESpecies::Breadfruit:ESpecies::Camphor;
}

void KeepOut(const FSurvey& W,FIntPoint T,const P& O,FBlocks& Out)
{
    auto Box=[&](double X,double Y,double HX,double HY,uint8 Type,double Turn=0){const bool Swap=int(Turn)%2!=0;const V R=FRotator(0,Turn*90.,0).RotateVector(V(X,Y,0));Out.Add({O+P(R.X,R.Y),Swap?P(HY,HX):P(HX,HY),0,Type});};
    auto Disc=[&](double X,double Y,double R,uint8 Type,double Turn=0){const V Q=FRotator(0,Turn*90.,0).RotateVector(V(X,Y,0));Out.Add({O+P(Q.X,Q.Y),P::ZeroVector,R,Type});};
    // Wherever PlantPlot really put the trees.
    auto Trunks=[&](const FTIPlace& B,double R){TArray<FSprig> Rows;PlantPlot(B,W.Season,Rows);for(const auto& Q:Rows)if(KindOf(Q.Id)==EPlant::Tree)Disc(Q.At.X,Q.At.Y,R,Trunk,B.Turn);};
    if(const auto* B=W.PlaceAt(T))
    {
        const int K=B->Kind;const double Turn=B->Turn;
        if(const auto* Plan=W.PlanOf(*B)){Box(0,0,Large(K)?250:Slab,Large(K)?250:Slab,Yard);Out.Last().Plan=Plan;return;}
        if(Large(K)){Box(0,0,250,250,Wall);return;}          // no seams with weeds between the cells of one lot
        if(B->Hours>0&&!B->Upgrade){Box(0,0,205,205,Wall);return;}
        if(IsRoad(K))
        {
            const auto Tile=Clay::Roads::Look([&](FIntPoint Q){return W.PlaceAt(Q);},T);
            Clay::Roads::Cover(Tile,[&](P C0,P H,double Round){Out.Add({O+C0,H,Round,Paved});});
            if(K==Lamp){const P Pole=Clay::Roads::PostAt(Tile,K).At;Disc(Pole.X,Pole.Y,20,Post);}
        }
        else if(K==Field)Box(0,0,226,226,Soil);
        else if(K==Garden)Box(0,0,B->Id%4==0?0:210,B->Id%4==0?0:210,Soil),Out.Last().Round=B->Id%4==0?211:6;
        else if(K==Orchard)for(int I=0;I<4;++I)Box(0,-159+I*106.,204,40,Soil,Turn);
        else if(K==Park)
        {
            Disc(0,0,106,Paved);Box(-178,0,74,46,Paved,Turn);Box(0,178,46,74,Paved,Turn);
            Trunks(*B,16);Box(226,0,20,196,Rail,Turn);
        }
        else if(K==Grove)Trunks(*B,12);
        else if(K==Fence)Box(0,0,6,238,Rail,Turn);
        else if(K==Beach||K==Pier)Box(0,0,250,250,Wall);
        else if(K==Camp)Box(0,0,205,205,Wall);
        else Box(0,0,Slab,Slab,Wall);
        return;
    }
    if(const auto* N=W.NodeAt(T))
    {
        const P At=Wander(*N,W.Island)*Unit;const bool Rest=N->RestUntil>W.Day;
        if(N->Kind==Tree)Disc(At.X,At.Y,Rest?26:18,Trunk);
        else if(N->Kind==Boulder)Disc(At.X,At.Y,Rest?26:72,Boulders);
        else if(N->Kind==Fruit)Disc(At.X,At.Y,52,Rail);
        else if(N->Kind==Wildflower)Disc(At.X,At.Y,34,Rail);
        else if(N->Kind==Vista&&W.Marks.Contains(T))Box(0,0,Slab,Slab,Wall);
        else if(N->Kind==Vista)Disc(0,0,52,Post);
        else Disc(0,0,46,Post);
    }
    if(const auto* Dabs=W.TrodOn.Find(FMap::Id(T)))for(int I:*Dabs)Disc(W.Trodden[I].At.X,W.Trodden[I].At.Y,W.Trodden[I].Half,Soil);
    if(const auto* Planks=W.Boarded.Find(FMap::Id(T)))for(const P& Q:*Planks)Disc(Q.X,Q.Y,64,Paved);
    if(const auto* Dabs=W.ShortOn.Find(FMap::Id(T)))for(int I:*Dabs)Disc(W.Short[I].At.X,W.Short[I].At.Y,W.Short[I].Half,Cropped);
}

// Grass, flowers and small things on one tile. Spot numbers stay the same from one visit to the next,
// so only what really changed is touched.
struct FSeedling {FSprig Sprig;int Spot=0;};
void CoverTile(const FSurvey& W,FIntPoint T,TFunctionRef<FLinearColor(P)> Earth,TArray<FSeedling>& Out)
{
    FRandomStream R(int32(Mixed(T,W.Island*7+3)));
    FBlocks Blocks;
    for(int X=-1;X<=1;++X)for(int Y=-1;Y<=1;++Y)KeepOut(W,T+FIntPoint(X,Y),P(X,Y)*Unit,Blocks);
    const auto* Own=W.PlaceAt(T);const auto* Wild=W.NodeAt(T);
    const bool Forest=Own&&Own->Kind==Grove;
    const int Term=W.Season;
    ESpecies Above=ESpecies::Camphor;bool Canopy=false,Drops=false;
    if(Wild&&Wild->Kind==Tree&&Wild->RestUntil<=W.Day){Above=SpeciesOf(*Wild,W.Island);Canopy=true;Drops=Above!=ESpecies::Pine&&Above<ESpecies::Palm&&Above!=ESpecies::Citrus;}
    constexpr int N=12;constexpr double Step=Unit/N;
    // Gardens are narrow and full of things: a second round fills the strips between a wall and a path.
    const int Rounds=Own&&W.PlanOf(*Own)?2:1;
    for(int Again=0;Again<Rounds;++Again)for(int I=0;I<N;++I)for(int J=0;J<N;++J)
    {
        const P Off((I+(Again?1.:.5))*Step-250.+R.FRandRange(-18.f,18.f),(J+(Again?1.:.5))*Step-250.+R.FRandRange(-18.f,18.f));
        const double Pick=R.FRand(),Roll=R.FRand(),Yaw=R.FRand()*360.,Size=R.FRandRange(.86f,1.16f),Hue=R.FRandRange(-1.f,1.f),Lot=R.FRand();
        const P Q=Pt(T)+Off/Unit;
        const double Sea=Coast(W.Island,Q);
        if(Sea<.34)continue;
        double Edge=1e9,Trunks=1e9,Rocks=1e9,Rails=1e9,Any=1e9,Beds=1e9;bool Party=false;
        const FLotPlan* Within=nullptr;int Open=0;
        for(const auto& B:Blocks)if(B.Type==Yard&&B.Plan&&Distance(B,Off)<0){Within=B.Plan;Open=B.Plan->At(Q*Unit);}
        if(Open==2||Again&&!Within)continue;
        for(const auto& B:Blocks)
        {
            const double D=Distance(B,Off);
            if(B.Type==Yard){if(B.Plan!=Within){Any=FMath::Min(Any,D);Edge=FMath::Min(Edge,D);}continue;}if(B.Type==Cropped){Party|=D<0;continue;}Any=FMath::Min(Any,D);
            if(B.Type==Paved||B.Type==Wall)Edge=FMath::Min(Edge,D);
            else if(B.Type==Soil)Beds=FMath::Min(Beds,D);
            else if(B.Type==Trunk)Trunks=FMath::Min(Trunks,D);
            else if(B.Type==Boulders)Rocks=FMath::Min(Rocks,D);
            else Rails=FMath::Min(Rails,D);
        }
        if(Any<4)continue;
        const double Tight=FMath::Min(Edge,Beds);
        if(Tight<13)continue;
        FSeedling S;S.Spot=(Again*N+I)*N+J;
        auto& G=S.Sprig;double Deep=1.;
        auto Take=[&](EPlant Kind,int Variant,double Scale,double Dry,double High=1.)
        {
            G.Id=Key(Kind,Variant,Term);G.Yaw=Yaw;G.Size=V(Scale*Size,Scale*Size,Scale*Size*High);G.Dry=float(FMath::Clamp(Dry,-1.,1.));Deep=Kind==EPlant::Tall||Kind==EPlant::Reed?.80:Kind==EPlant::Meadow||Kind==EPlant::Fern||Kind==EPlant::Bloom?.90:.97;
        };
        const double Patch=Fbm(Q,.21,W.Island*5.1+.7),Dry=Fbm(Q,.13,W.Island*2.3+9.1),Small=FMath::PerlinNoise2D(Q*1.9+P(3.3,7.7));
        const double Kind0=Veld(W.Island,Q),Bare=Forest?-1.:Bald(W.Island,Q);
        const double Tone=Dry*.62+Hue*.17+Kind0*(Kind0>0?.34:.50);
        // Shells and weed where the last high tide turned round, a bough now and then above it.
        if(Sea<1.05)
        {
            const double Up=Ground(W.Island,Q),Line=FMath::Abs(Up-18.-Small*4.);
            auto Along=[&]{const double E=.12;return FMath::RadiansToDegrees(FMath::Atan2(Coast(W.Island,Q+P(E,0))-Coast(W.Island,Q-P(E,0)),-(Coast(W.Island,Q+P(0,E))-Coast(W.Island,Q-P(0,E)))));};
            int Find=0;
            if(Line<5.&&Pick<.05+.22*FMath::Max(0.,Patch+.35)){Take(EPlant::Wrack,int(Lot*4),.95,0);G.Yaw=Along()+Hue*14.;Find=1;}
            else if(Up<34.&&Pick>.972){Take(EPlant::Shell,int(Lot*4),.92,0);Find=1;}
            else if(Up>19.&&Pick>.9655&&Pick<.9685&&Any>90){Take(EPlant::Driftwood,int(Lot*3),.92,0);G.Yaw=Along()+Hue*40.;Find=1;}
            if(Find){G.At=WorldAt(W.Island,Q,.5);G.Tint=Earth(Q);Out.Add(MoveTemp(S));continue;}
            if(Sea<.58)continue;
        }
        // Sand first: marram, creepers, pebbles.
        if(Sea<1.72)
        {
            const double Green=FMath::SmoothStep(.95,1.72,Sea+Small*.26);
            if(Party){if(Pick>Green*.95)continue;Take(EPlant::Lawn,0,.62,.2+Tone*.4);}   // short to the edge of the sand
            else if(Sea<1.2)
            {
                if(Pick<.030+.13*FMath::Max(0.,Small))Take(EPlant::Dune,0,.85,Tone*.4);
                else if(Pick<.10&&Patch>.18&&Term!=3)Take(EPlant::Creeper,0,1.,0);
                else if(Pick>.988)Take(EPlant::Pebble,int(Lot*4),.9,0);
                else continue;
            }
            else if(Pick<Green*.95)
            {
                if(Roll<.52)Take(EPlant::Dune,0,1.,Tone*.4);
                else if(Roll<.60&&Patch>.05)Take(EPlant::Reed,0,.70,Tone*.3);
                else Take(EPlant::Meadow,int(Lot*2),.78,.30+Tone);
            }
            else continue;
        }
        else
        {
            // Mown verge along streets and houses, wild meadow behind it.
            const double Verge=178.+Small*46.;
            const bool Mown=!Forest&&(Party||Edge<Verge||Beds<52||(Own&&(Own->Kind==Park||Own->Kind==Orchard)));
            const bool Sparse=Term==3;
            // Bald spots: earth, a few stones, tired grass round the rim.
            if(Bare>-.02&&!Within)
            {
                if(Pick>.985)Take(EPlant::Litter,Lot<.5?0:3,.9,0);
                else if(Pick>.90)Take(EPlant::Pebble,int(Lot*4),.62+.5*Roll,0);
                else if(Pick<.10&&!Sparse)Take(EPlant::Meadow,0,.46,.55);
                else continue;
            }
            else if(Bare>-.16&&!Within&&Pick<.34){if(Sparse)continue;Take(EPlant::Lawn,0,.74,.50+Tone*.3);}
            else if(Within)
            {
                // The garden: short all over, a longer fringe where the mower does not get, along walls, hedges and posts.
                if(Sparse&&Pick>.55)continue;
                if(Open==1){if(Roll<.30&&!Sparse)Take(EPlant::Meadow,0,.40,Tone*.5);else if(Roll<.36&&!Sparse)Take(EPlant::Bloom,int(Lot*2),.40,0);else Take(EPlant::Lawn,0,.80,Tone*.4+Hue*.30,1.15);}
                else if(Pick>.978&&Term<2)Take(EPlant::Clover,0,.78,-.1);
                else if(Pick>.958&&!Sparse)Take(EPlant::Bloom,int(Lot*2),.46,0);
                else Take(EPlant::Lawn,0,1.02,Tone*.45-.06+Hue*.34,1.12);
                Deep=1.06-.26*Lot;                                   // no two tufts of one green, or short grass melts into the ground
            }
            else if(Mown)
            {
                if(Sparse&&Pick>.62)continue;
                const double Trim=FMath::Clamp((Tight-14.)/34.,.62,1.);
                const bool Combed=FMath::Sin(Q.X*PI*2.)>0;    // mower stripes, half a tile wide
                if(Pick>.985&&Term<2)Take(EPlant::Clover,0,.9*Trim,-.1);
                else if(Pick>.962&&!Sparse)Take(EPlant::Bloom,int(Lot*2),.52*Trim,0);
                else if(Edge<34&&Roll<.10&&!Sparse)Take(EPlant::Meadow,0,.62,Tone);
                else {Take(EPlant::Lawn,0,Trim*1.04,(Combed?-.40:.04)+Tone*.52+Hue*.26,1.10);Deep=(Combed?.92:1.08)-.20*Lot;}
            }
            else if(Trunks<130||Forest)
            {
                // Shade: ferns, soft short grass, what fell from the crown.
                const double Fallen=Canopy&&Drops?(Term==2?.34:Term==0&&Above==ESpecies::Cherry?.40:0.):Canopy&&Above==ESpecies::Frangipani&&Term<2?.24:Canopy&&Term==2?.10:0.;
                if(Trunks<14)continue;
                if(Pick<Fallen)Take(EPlant::Fallen,Above==ESpecies::Frangipani?4:Term==2?(Above==ESpecies::Birch?1:Lot<.6?0:1):2,1.,0);
                else if(Pick>.982)Take(EPlant::Toadstool,int(Lot*3),.72,0);
                else if(Pick>.93&&Trunks<150)Take(EPlant::Litter,Above==ESpecies::Pine?1:Above==ESpecies::Palm?2:Lot<.7?0:3,.95,0);
                else if(Pick<Fallen+(Sparse?.05:.17))Take(EPlant::Fern,0,.92,-.2+Tone);
                else if(Sparse&&Pick>.70)continue;
                else if(Forest&&Roll<.25)Take(EPlant::Tall,0,.85,-.3+Tone);
                else Take(Trunks<46?EPlant::Meadow:Roll<.45?EPlant::Lawn:EPlant::Meadow,0,Trunks<46?.92:.80,-.38+Tone*.6);
            }
            else if(Rocks<44||Rails<26)
            {
                if(Sparse&&Pick>.75)continue;
                if(Roll<.14)Take(EPlant::Fern,0,.85,-.15);
                else if(Roll<.22&&!Sparse)Take(EPlant::Bloom,int(Lot*5),.95,0);
                else Take(Roll<.72?EPlant::Tall:EPlant::Meadow,0,Roll<.72?.80:1.05,Tone);
            }
            else
            {
                // Drifts: each flower keeps to its own ground.
                int Kind=-1;double Best=.30;
                for(int F=0;F<5;++F){const double D=Fbm(Q,.36,F*11.3+W.Island*3.1+Term*1.7);if(D>Best){Best=D;Kind=F;}}
                const double Bloom=Kind<0||Sparse&&Kind!=0?0.:FMath::SmoothStep(.30,.62,Best)*.62;
                const double Shore=1.-FMath::SmoothStep(1.8,3.4,Sea);
                if(Sparse&&Pick>.60)continue;
                if(Pick<Bloom)Take(EPlant::Bloom,Kind,1.02,0,1.+.2*Patch);
                else if(Shore>0&&Patch>.12&&Roll<.30*Shore)Take(EPlant::Reed,0,.86,Tone*.4);
                else if(Patch>.13-.14*Shore)Take(Roll<.72?EPlant::Tall:EPlant::Meadow,0,Roll<.72?.82+.42*FMath::Clamp(Patch,0.,.7):1.12,Tone-.10);
                else if(Patch>-.22)
                {
                    const bool Low=Roll<.10&&Term<2,Frond=Roll>=.10&&Roll<(Sparse?.115:.14);
                    Take(Low?EPlant::Clover:Frond?EPlant::Fern:EPlant::Meadow,0,Low||Frond?.9:.96+.4*FMath::Max(-.2,Patch),Tone,1.+.35*Patch);
                }
                else
                {
                    // Open ground: short, but never bald. A little clover between two lengths of grass.
                    const bool Low=Roll<.15&&Term<2;
                    Take(Low?EPlant::Clover:Roll<.70?EPlant::Meadow:EPlant::Lawn,0,Low?1.05:Roll<.70?.84+.10*Small:1.22,Tone+.08);
                    if(!Low)Deep=Roll<.70?.86:.92;
                }
            }
        }
        G.At=WorldAt(W.Island,Q,.5);G.Tint=Earth(Q)*float(Deep);
        Out.Add(MoveTemp(S));
    }
}

// Palms at an even pace along the sand, where the town looks at the sea.
const TArray<P>& Promenade(int Island)
{
    static TArray<P> Lists[Islands];
    auto& Out=Lists[Island];
    if(Out.Num())return Out;
    const P Center(Island==0?8.:5.,Island==1?-1.5:0.);
    P Before;double Run=0;
    for(int I=0;I<=900;++I)
    {
        const double A=I*2*PI/900;const P D(FMath::Cos(A),FMath::Sin(A));
        double Low=2,High=27;
        for(int J=0;J<18;++J){const double Mid=(Low+High)*.5;(Coast(Island,Center+D*Mid)>1.78?Low:High)=Mid;}
        const P Q=Center+D*Low;
        if(I)Run+=P::Distance(Q,Before);
        if(Run>2.25){Out.Add(Q);Run=0;}
        Before=Q;
    }
    return Out;
}
FLinearColor Vary(uint32 H)
{
    auto One=[&](int Shift,float Wide){return 1.f+Wide*(float(H>>Shift&255)/127.5f-1.f);};
    return FLinearColor(One(0,.09f),One(8,.06f),One(16,.08f));
}
uint32 ThingCode(const FSurvey& W,FIntPoint T)
{
    uint32 H=17;
    for(int X=-1;X<=1;++X)for(int Y=-1;Y<=1;++Y){const FIntPoint Q=T+FIntPoint(X,Y);H=HashCombine(H,FMap::Inside(Q)?W.Code[FMap::Id(Q)]:0u);}
    if(const auto* B=W.PlaceAt(T))
    {
        H=HashCombine(H,uint32(B->Id*7+B->Style));
        if(B->Kind==CoconutGrove||B->Kind==CaneField)H=HashCombine(H,uint32(B->Level*2+(B->Hours>0)));
        if(B->Kind==Field||B->Kind==Farm||B->Kind==Greenhouse)
        {
            const int Type=FMath::Clamp(B->Crop,0,5);
            H=HashCombine(H,uint32((B->Crop+1)*64+CropStage(Type,B->Growth)*8+(B->WaterDay>=0?1:0)));
            H=HashCombine(H,uint32(FMath::Min(16,B->Growth*8/GrowHours[Type])));
        }
    }
    if(const auto* N=W.NodeAt(T))H=HashCombine(H,uint32(FMath::Clamp(N->RestUntil-W.Day,0,3)));
    return HashCombine(H,uint32(W.Near[FMap::Id(T)]<=5));
}
void ThingTile(const FSurvey& W,FIntPoint T,TFunctionRef<FLinearColor(P)> Earth,TArray<FSeedling>& Out)
{
    const uint32 H=Mixed(T,29);
    auto Add=[&](uint32 Id,P Q,double Z,double Yaw,double Size,FLinearColor Tint=FLinearColor::White)
    {
        FSeedling S;S.Spot=Out.Num();S.Sprig.Id=Id;S.Sprig.At=WorldAt(W.Island,Q,Z);S.Sprig.Yaw=Yaw;S.Sprig.Size=V(Size);S.Sprig.Tint=Tint;Out.Add(MoveTemp(S));
    };
    if(const auto* N=W.NodeAt(T))
    {
        FSeedling S;
        if(NodeSprig(*N,W.Island,W.Season,W.Day,S.Sprig))
        {
            if(Habit(S.Sprig.Id).Paint==EPaintwork::Grass)S.Sprig.Tint=Earth(Pt(T));const EPlant What=KindOf(S.Sprig.Id);const P Foot=Pt(T)+Wander(*N,W.Island);Out.Add(MoveTemp(S));
            // A skirt of grass, so that trunks and boulders stand in the ground and not on it.
            const bool Rocky=What==EPlant::Rock,Sandy=Coast(W.Island,Foot)<1.6;
            if((Rocky||What==EPlant::Tree||What==EPlant::Stump)&&W.Season!=3)for(int I=0,Count=Rocky?11:5;I<Count;++I)
            {
                const double A=I*2*PI/Count+(H>>I&3)*.22,R=(Rocky?76.+int(H>>(I+3)&7)*3.4:30.+int(H>>(I+3)&7)*2.6)/Unit;const V D=Rad(A,R);const P Q=Foot+P(D.X,D.Y);
                Add(Key(Sandy?EPlant::Dune:Rocky&&I%4==1?EPlant::Fern:I%3==2?EPlant::Lawn:EPlant::Meadow,0,W.Season),Q,.5,(H>>I)%360,Sandy?.7:Rocky?(I%4==1?.72:.86):.62,Earth(Q));Out.Last().Sprig.Dry=float(-.30+.5*Veld(W.Island,Q));
            }
        }
        else if(N->Kind==TidePool)Add(Key(EPlant::Basin,H%3,W.Season),Pt(T),-3,H%360,1.);
        return;
    }
    const auto* B=W.PlaceAt(T);
    if(!B)
    {
        const double Sea=Coast(W.Island,Pt(T));
        if(W.Near[FMap::Id(T)]>=2&&Sea>2.3&&H%100<30)
        {
            // Undergrowth in loose company, one sort to a neighbourhood.
            constexpr int Sorts=7;const int Sort=int(FMath::Clamp((Fbm(Pt(T),.21,41.)+.6)*5.9,0.,Sorts-1.));
            const P Heart=Pt(T)+P(int(H>>3&31)-15.5,int(H>>9&31)-15.5)/60.;
            for(int I=0;I<1+int(H>>14&3);++I){const V D=Rad(I*2.4+(H&7),I?.13+.03*I:0.);const P Q=Heart+P(D.X,D.Y);Add(Key(EPlant::Shrub,I==2?(Sort+1)%Sorts:Sort,W.Season),Q,-2,(H>>4)%360+I*97.,I?.72+.12*(H>>I&3):1.12,Vary(H+I*77));}
            if(H>>17&1)Add(Key(EPlant::Pebble,H&3,W.Season),Heart+P(.17,-.09),-1,H%360,1.7);
        }
        // Somebody has bananas behind the house.
        else if(W.Near[FMap::Id(T)]==1&&Sea>2.4&&H%100<26&&[&]{for(const auto& Step:Cardinal)if(const auto* Next=W.PlaceAt(T+Step);Next&&IsHome(Next->Kind))return true;return false;}()&&!W.TrodOn.Contains(FMap::Id(T))&&!W.Marks.Contains(T))
            Add(TreeKey(ESpecies::Banana,H>>5&3,W.Season),Pt(T)+P(int(H>>3&15)-7.5,int(H>>9&15)-7.5)/50.,-2,H%360,.80+.16*(H>>13&15)/15.,Vary(H));
        if(W.Near[FMap::Id(T)]<=5)for(const P& Q:Promenade(W.Island))if(Cell(Q)==T)
        {
            Add(TreeKey(ESpecies::Palm,H%TreeShapes,W.Season,true),Q,0,H%360,.90+.12*(H>>9&15)/15.,Vary(H));
            Add(Key(EPlant::Kerb),Q,-1,0,1.);
        }
        return;
    }
    if(Planted(B->Kind)||Treed(B->Kind))
    {
        if(T!=B->Cell)return;                    // a large lot is planted once, from the cell it is anchored to
        TArray<FSprig> List;if(Treed(B->Kind))LotTrees(*B,W.Season,List);else PlantPlot(*B,W.Season,List);
        const FTransform Frame=Treed(B->Kind)?LotRoot(W.Island,*B):FTransform(FRotator(0,B->Turn*90.,0),WorldAt(W.Island,Pt(T),2));
        for(auto& Q:List)
        {
            FSeedling S;S.Spot=Out.Num();S.Sprig=Q;
            S.Sprig.At=Frame.TransformPosition(Q.At);S.Sprig.Yaw=Q.Yaw+B->Turn*90.;
            if(!Q.Flat)S.Sprig.At.Z=Ground(W.Island,P(S.Sprig.At.X,S.Sprig.At.Y)/Unit)+Q.At.Z;
            if(KindOf(Q.Id)==EPlant::Tree||KindOf(Q.Id)==EPlant::Shrub)S.Sprig.Tint=Vary(Mixed(T,S.Spot+3));
            Out.Add(MoveTemp(S));
        }
        return;
    }
    if(B->Hours>0)return;
    if(B->Kind==Road)
    {
        // Street planting on straight stretches: trees in iron grates, a precast planter in between.
        for(int Axis=0;Axis<2;++Axis)
        {
            const FIntPoint Along=Cardinal[Axis];
            if(!W.Road(T+Along)||!W.Road(T-Along))continue;
            for(int S:{-1,1})
            {
                const FIntPoint Side=Cardinal[1-Axis]*S;
                if(W.Road(T+Side)||W.Road(T+Along+Side))continue;
                bool Crowded=false;
                for(const FIntPoint Q:{T+Side,T+Along+Side})if(const auto* N=W.NodeAt(Q))Crowded|=N->Kind==Tree||N->Kind==Boulder||N->Kind==Vista;
                if(const auto* Next=W.PlaceAt(T+Along))Crowded|=Next->Kind==Stop;
                if(Crowded)continue;
                const P Q=Pt(T)+Pt(Along)*.5+Pt(Side)*(Clay::Roads::Strip/Unit);
                const int Count=Axis==0?T.X:T.Y,Row=Axis==0?T.Y:T.X;
                const uint32 Street1=Mixed(FIntPoint(Axis,Row),91),Here=Mixed(T,S+77);
                if(((Count+(S>0))&1)==0)
                {
                    const ESpecies Kind=Coast(W.Island,Q)<3.2?ESpecies::Palm:Street1%3==2?ESpecies::Cherry:Street1%6==1?ESpecies::Frangipani:Street1%6==3?ESpecies::Breadfruit:ESpecies::Camphor;
                    Add(TreeKey(Kind,Street1%2+Here%2,W.Season,true),Q,0,Here%360,(Kind==ESpecies::Palm?.70:.66)+.06*(Here>>8&15)/15.,Vary(Here));
                    Add(Key(EPlant::Grate),Q,5,Axis*90.,.70);
                }
                else if(Here%5<3)
                {
                    const double Turn=Axis*90.;const V Arm=FRotator(0,Turn,0).RotateVector(V(34,0,0));
                    Add(Key(EPlant::Planter,Street1%2),Q,0,Turn,1.);
                    if(Here>>6&1)for(int J=-1;J<=1;++J)Add(Key(EPlant::Bedding,J?Street1%8:1,W.Season),Q+P(Arm.X,Arm.Y)*J/Unit,38,Here%360+J*50,.78);
                    else {Add(Key(EPlant::Shrub,Here%4,W.Season),Q+P(Arm.X,Arm.Y)*.5/Unit,38,Here%360,.62,Vary(Here));Add(Key(EPlant::Bedding,Street1%8,W.Season),Q-P(Arm.X,Arm.Y)/Unit,38,Here%360,.80);}
                }
            }
        }
        return;
    }
    const bool Tidy=IsHome(B->Kind)||B->Kind==Inn||B->Kind==Clinic||B->Kind==School||B->Kind==Hall||B->Kind==Museum||B->Kind==Cafe||B->Kind==Bakery||B->Kind==Market;
    if(!Tidy)return;
    for(int I=0;I<3;++I)
    {
        // Clipped hedges where a garden side meets open lawn. The front stays free.
        const FVector D=FRotator(0,B->Turn*90.+(I==0?0.:I==1?90.:-90.),0).RotateVector(V(1,0,0));
        const FIntPoint Side(FMath::RoundToInt32(D.X),FMath::RoundToInt32(D.Y));
        if(W.PlaceAt(T+Side)||!FMap::Inside(T+Side)||(Mixed(T,I+61)%100)>62)continue;
        const FIntPoint Run(Side.Y,Side.X);const int Look=Mixed(T,I+11)%3==0?1:0;
        for(int J=-1;J<=1;++J)Add(Key(EPlant::Hedge,Look,W.Season),Pt(T)+Pt(Side)*.484+Pt(Run)*(J*.25),-1,Side.X?90:0,.97);
    }
}
}

bool NodeSprig(const FTINode& N,int Island,int Term,int Day,FSprig& Out)
{
    const uint32 H=Mixed(N.Cell,Island*3+1);const int Rest=N.RestUntil-Day;
    Out=FSprig();
    Out.At=WorldAt(Island,Pt(N.Cell)+Wander(N,Island),-2);Out.Yaw=H%360;Out.Tint=Vary(H);
    switch(N.Kind)
    {
    case Tide::Tree:
    {
        const ESpecies Kind=SpeciesOf(N,Island);const int Shape=H/7%TreeShapes;
        if(Rest>=2){Out.Id=Key(EPlant::Stump,int(H/5%3)*2+(Rest==2?1:0),Term);Out.Size=V(.95);return true;}
        if(Kind==ESpecies::Pine)Out.Yaw=WindYaw+int(H%44)-22;
        Out.Id=TreeKey(Kind,Shape,Term);Out.Size=V((.93+.032*FMath::Clamp(N.Variant,0,5))*(Rest==1?.46:1.));
        return true;
    }
    case Boulder:Out.Id=Key(Rest>0?EPlant::Rubble:EPlant::Rock,H/3%5,Term);Out.Size=V(.92+.16*(H>>12&15)/15.);return true;
    case Fruit:Out.Id=Key(EPlant::Berry,Rest>0?1:0,Term);Out.Size=V(1.02);return true;
    case Wildflower:Out.Id=Rest>0?Key(EPlant::Meadow,0,Term):Key(EPlant::Bouquet,H%3,Term);Out.Size=V(1.05);return true;
    default:return false;
    }
}
void Crowns(const FSim& Sim,TArray<FVector2D>& Out)
{
    TArray<FCanopy> List;Canopies(Sim,List);for(const auto& X:List)Out.Add(FVector2D(X.At.X,X.At.Y)/Unit);
    for(const P& Q:Promenade(Sim.S.Local))for(const auto& B:Sim.Here().Places)if(FMath::Max(FMath::Abs(B.Cell.X-Q.X),FMath::Abs(B.Cell.Y-Q.Y))<=6.){Out.Add(Q);break;}
}
void Canopies(const FSim& Sim,TArray<FCanopy>& Out)
{
    const int Term=Sim.S.Season(),Island=Sim.S.Local;
    auto Add=[&](const FSprig& Q)
    {
        if(KindOf(Q.Id)!=EPlant::Tree)return;
        const int Variant=VariantOf(Q.Id);FCanopy X;X.Species=ESpecies(Variant/16);
        const bool Drops=X.Species==ESpecies::Birch||X.Species==ESpecies::Cherry||(X.Species==ESpecies::Camphor&&(Variant&7)!=0);
        X.At=Q.At;X.Radius=((Variant&Street)?130.:185.)*Q.Size.X;X.Height=410.*Q.Size.Z;X.Leaf=LeafPaint(X.Species,Variant&7,Term);
        X.Bare=Term==3&&Drops;X.Bloom=Term==0&&X.Species==ESpecies::Cherry;Out.Add(X);
    };
    FSprig Q;
    for(const auto& N:Sim.Here().Nodes)if(N.Kind==Tide::Tree&&NodeSprig(N,Island,Term,Sim.S.Day,Q))Add(Q);
    for(const auto& B:Sim.Here().Places)if(B.Kind==Grove||B.Kind==Park)
    {
        TArray<FSprig> List;PlantPlot(B,Term,List);
        const FTransform Frame(FRotator(0,B.Turn*90.,0),WorldAt(Island,Pt(B.Cell),2));
        for(auto& X:List){X.At=Frame.TransformPosition(X.At);Add(X);}
    }
}
}

// ---------------------------------------------------------------- instancing

UIslandFlora* UIslandFlora::Start(ACoastalScene& Scene)
{
    auto* F=NewObject<UIslandFlora>(&Scene);
    auto Paint=[&](const TCHAR* Path)
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,Path);
        if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material %s"),Path);
        return UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),F);
    };
    F->Clay=Scene.Base;
    F->Grass=Paint(TEXT("/Game/Materials/M_Grass.M_Grass"));
    F->Leaf=Paint(TEXT("/Game/Materials/M_Leaf.M_Leaf"));
    return F;
}
double UIslandFlora::Clock()const{const auto* World=GetWorld();return World?World->GetTimeSeconds():0.;}
int UIslandFlora::Instances()const{int N=0;for(const auto& X:Beds)if(X.Value)N+=X.Value->GetInstanceCount();return N;}
void UIslandFlora::Clear()
{
    for(auto& X:Beds)if(X.Value)X.Value->DestroyComponent();
    for(auto& X:Felled)if(X)X->DestroyComponent();
    Beds.Reset();Felled.Reset();Falls.Reset();Free.Reset();Bulk.Reset();Fading.Reset();Tiles.Reset();Others=0;
}
bool UIslandFlora::Survey(const FTIPlace& B,int OnIsland,const Clay::Batch& Built,const FTransform& Root)
{
    const FVector Mid=Root.GetLocation();const double Turn=Root.Rotator().Yaw;FBox2D Area(ForceInit);ForCells(B,[&](FIntPoint Q){const FVector D=Root.InverseTransformPosition(FVector(Q.X*Unit,Q.Y*Unit,Mid.Z));Area+=P(D.X-250,D.Y-250);Area+=P(D.X+250,D.Y+250);});
    FLotPlan Plan;Plan.Mid=P(Mid.X,Mid.Y);Plan.Turn=Turn;Plan.NX=FMath::CeilToInt(Area.GetSize().X/25.);Plan.NY=FMath::CeilToInt(Area.GetSize().Y/25.);Plan.Cover.Init(0,Plan.NX*Plan.NY);
    const auto& Land=Clay::Roads::Relief(OnIsland);const double A=FMath::DegreesToRadians(Turn),Cs=FMath::Cos(A),Sn=FMath::Sin(A);
    // Only what is near the ground counts: a canopy or a balcony lets the grass be.
    TArray<FVector3f> Local;Local.SetNumUninitialized(Built.Pos.Num());
    for(int I=0;I<Local.Num();++I){const FVector& Q=Built.Pos[I];const P D(Q.X-Mid.X,Q.Y-Mid.Y);Local[I]=FVector3f(float(D.X*Cs+D.Y*Sn),float(D.Y*Cs-D.X*Sn),float(Q.Z-Mid.Z<90.?Q.Z-Land.At(P(Q)/Unit):999.));}
    auto Mark=[&](const FVector3f& Q){const int X=FMath::FloorToInt32(Q.X/25.+Plan.NX*.5),Y=FMath::FloorToInt32(Q.Y/25.+Plan.NY*.5);if(X>=0&&Y>=0&&X<Plan.NX&&Y<Plan.NY)Plan.Cover[X*Plan.NY+Y]=2;};
    for(int I=0;I+2<Built.Ind.Num();I+=3)
    {
        const FVector3f &Q0=Local[Built.Ind[I]],E=Local[Built.Ind[I+1]]-Q0,F=Local[Built.Ind[I+2]]-Q0;
        if(FMath::Min3(Q0.Z,Q0.Z+E.Z,Q0.Z+F.Z)>30.f||FMath::Max3(Q0.Z,Q0.Z+E.Z,Q0.Z+F.Z)<-4.f)continue;
        const int Steps=FMath::Clamp(int(FMath::Max3(E.Size2D(),F.Size2D(),(E-F).Size2D())/14.f)+1,1,72);
        for(int J=0;J<=Steps;++J)for(int K=0;K<=Steps-J;++K){const FVector3f Q=Q0+E*(float(J)/Steps)+F*(float(K)/Steps);if(Q.Z<34.f)Mark(Q);}
    }
    for(int X=0;X<Plan.NX;++X)for(int Y=0;Y<Plan.NY;++Y)if(uint8& Here=Plan.Cover[X*Plan.NY+Y];Here==0)
        for(int U=-1;U<=1&&!Here;++U)for(int W=-1;W<=1;++W)if(X+U>=0&&Y+W>=0&&X+U<Plan.NX&&Y+W<Plan.NY&&Plan.Cover[(X+U)*Plan.NY+Y+W]==2){Here=1;break;}
    Plan.Stamp=FCrc::MemCrc32(Plan.Cover.GetData(),Plan.Cover.Num(),uint32(Plan.NX*977+B.Turn))|1u;
    auto& Known=Lots.FindOrAdd(B.Id);if(Known.Stamp==Plan.Stamp&&Known.Mid.Equals(Plan.Mid,1.))return false;
    Known=MoveTemp(Plan);return true;
}
void UIslandFlora::ReadGround(const UProceduralMeshComponent* Terrain)
{
    constexpr int Side=FMap::Side*Fine;
    Paint.Reset();
    auto* Section=Terrain?const_cast<UProceduralMeshComponent*>(Terrain)->GetProcMeshSection(0):nullptr;
    if(!Section)return;
    TArray<FVector4f> Sum;Sum.SetNumZeroed(Side*Side);
    for(const auto& X:Section->ProcVertexBuffer)
    {
        const int I=FMath::RoundToInt32((X.Position.X/Unit+32.)*Fine),J=FMath::RoundToInt32((X.Position.Y/Unit+32.)*Fine);
        if(I<0||J<0||I>=Side||J>=Side)continue;
        Sum[I*Side+J]+=FVector4f(X.Color.R/255.f,X.Color.G/255.f,X.Color.B/255.f,1.f);
    }
    Paint.SetNumZeroed(Side*Side);
    FVector4f Last(.27f,.52f,.11f,1.f);
    for(int I=0;I<Sum.Num();++I){if(Sum[I].W>0)Last=Sum[I]/Sum[I].W;Paint[I]=FVector3f(Last.X,Last.Y,Last.Z);}
}
FLinearColor UIslandFlora::GroundAt(FVector2D Tile)const
{
    constexpr int Side=FMap::Side*Fine;
    if(Paint.IsEmpty())return FLinearColor(.27f,.52f,.11f);
    const double X=FMath::Clamp((Tile.X+32.)*Fine,0.,Side-2.),Y=FMath::Clamp((Tile.Y+32.)*Fine,0.,Side-2.);
    const int I=int(X),J=int(Y);const float U=float(X-I),V0=float(Y-J);
    const FVector3f C0=FMath::Lerp(FMath::Lerp(Paint[I*Side+J],Paint[(I+1)*Side+J],U),FMath::Lerp(Paint[I*Side+J+1],Paint[(I+1)*Side+J+1],U),V0);
    return FLinearColor(C0.X,C0.Y,C0.Z);
}
UStaticMesh* UIslandFlora::Mesh(uint32 Id,TArray<FShape>* Ready)
{
    if(const auto* Known=Meshes.Find(Id))return *Known;
    const auto How=Habit(Id);
    TArray<FShape> Levels;
    if(Ready)Levels=MoveTemp(*Ready);
    else {Levels.SetNum(3);for(int L=0;L<3;++L)Grow(Levels[L],Id,L);}
    while(Levels.Num()&&Levels.Last().B.Pos.IsEmpty())Levels.Pop();
    if(Levels.IsEmpty())return nullptr;
    auto* Made=Solidify(this,Levels,How.Paint==EPaintwork::Grass?Grass.Get():How.Paint==EPaintwork::Leaf?Leaf.Get():Clay.Get(),How);
    Meshes.Add(Id,Made);
    return Made;
}
UInstancedStaticMeshComponent* UIslandFlora::Bed(uint32 Id)
{
    if(const auto* Known=Beds.Find(Id))return *Known;
    auto* Scene=CastChecked<ACoastalScene>(GetOuter());
    const auto How=Habit(Id);
    auto* Part=NewObject<UInstancedStaticMeshComponent>(Scene);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetupAttachment(Scene->GetRootComponent());
    Part->SetStaticMesh(Mesh(Id));
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
    Part->SetNumCustomDataFloats(Floats);
    Part->SetCastShadow(How.Shadow);Part->SetCastContactShadow(How.Shadow&&How.Paint!=EPaintwork::Grass);
    Part->bReceivesDecals=false;
    Beds.Add(Id,Part);
    return Part;
}
void UIslandFlora::Hide(const FSlot& Slot)
{
    if(auto* Part=Beds.FindRef(Slot.Id).Get())
    {
        Part->UpdateInstanceTransform(Slot.Index,FTransform(FQuat::Identity,FVector(0,0,-9000),FVector(.001)),false,false,true);
        Part->MarkRenderInstancesDirty();
    }
    Free.FindOrAdd(Slot.Id).Add(Slot.Index);
}
void UIslandFlora::Replant(TArray<FSlot>& Slots,const TArray<FSprig>& Sprigs,const TArray<int32>& Spots,bool Lively)
{
    const float Now=float(Clock());
    TArray<FSlot> Next;Next.Reserve(Sprigs.Num());
    TArray<bool> Kept;Kept.Init(false,Slots.Num());
    int Guess=0;
    for(int I=0;I<Sprigs.Num();++I)
    {
        const auto& Q=Sprigs[I];
        const FTransform At(FRotator(0,Q.Yaw,0),Q.At,Q.Size);
        float Data[Floats]={Q.Tint.R,Q.Tint.G,Q.Tint.B,Q.Dry,0.f,1.f};
        // Same plant on the same spot: leave it, or let it grow into its new size.
        int Same=-1;
        while(Guess<Slots.Num()&&Slots[Guess].Spot<Spots[I])++Guess;
        for(int J=Guess;J<Slots.Num()&&Slots[J].Spot==Spots[I];++J)if(!Kept[J]&&Slots[J].Id==Q.Id){Same=J;break;}
        if(Same>=0)
        {
            Kept[Same]=true;FSlot S=Slots[Same];
            if(!S.Size.Equals(Q.Size,.004)||!S.At.Equals(Q.At,.5))
            {
                auto* Part=Bed(Q.Id);
                Data[4]=Now;Data[5]=float(FMath::Clamp(S.Size.Z/FMath::Max(.01,Q.Size.Z),.2,1.6));
                Part->UpdateInstanceTransform(S.Index,At,false,false,true);Part->SetCustomData(S.Index,MakeArrayView(Data,Floats));Part->MarkRenderInstancesDirty();
                S.Size=Q.Size;S.At=Q.At;
            }
            Next.Add(S);continue;
        }
        if(Lively){Data[4]=Now;Data[5]=.05f;}
        FSlot S;S.Id=Q.Id;S.Spot=Spots[I];S.Size=Q.Size;S.At=Q.At;
        if(Filling)
        {
            auto& Heap=Bulk.FindOrAdd(Q.Id);
            S.Index=Bed(Q.Id)->GetInstanceCount()+Heap.Key.Num();
            Heap.Key.Add(At);Heap.Value.Append(Data,Floats);
        }
        else
        {
            auto* Part=Bed(Q.Id);auto* Spare=Free.Find(Q.Id);
            if(Spare&&Spare->Num()){S.Index=Spare->Pop(EAllowShrinking::No);Part->UpdateInstanceTransform(S.Index,At,false,false,true);}
            else S.Index=Part->AddInstance(At,false);
            Part->SetCustomData(S.Index,MakeArrayView(Data,Floats));
            if(!Part->IsRegistered())Part->RegisterComponent();
            Part->MarkRenderInstancesDirty();
        }
        Next.Add(S);
    }
    for(int J=0;J<Slots.Num();++J)if(!Kept[J])
    {
        const FSlot& S=Slots[J];
        if(!Lively){Hide(S);continue;}
        if(KindOf(S.Id)==EPlant::Tree&&!(VariantOf(S.Id)&Street)&&Sprigs.Num()&&KindOf(Sprigs[0].Id)==EPlant::Stump){Topple(S);Hide(S);continue;}
        if(auto* Part=Beds.FindRef(S.Id).Get()){Part->SetCustomDataValue(S.Index,4,-FMath::Max(.01f,Now));Part->MarkRenderInstancesDirty();}
        Fading.Add({S,Now+.34});
    }
    Slots=MoveTemp(Next);
}
void UIslandFlora::Topple(const FSlot& Slot)
{
    // A felled tree goes over in one piece, hits the grass, then is gone.
    auto* Scene=CastChecked<ACoastalScene>(GetOuter());
    auto* Part=NewObject<UStaticMeshComponent>(Scene);
    Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(Scene->GetRootComponent());
    Part->SetStaticMesh(Mesh(Slot.Id));Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetWorldTransform(FTransform(FRotator(0,FMath::Frac(Slot.At.X*.013)*360.,0),Slot.At,Slot.Size));
    Part->RegisterComponent();
    Felled.Add(Part);Falls.Add({0.,FMath::Frac(Slot.At.Y*.017)*360.});
}
void UIslandFlora::Refresh(const FSim& Sim)
{
    if(Sim.S.Local!=Island||Sim.S.Season()!=Season)
    {
        if(Sim.S.Season()!=Season)Meshes.Reset();
        Clear();Island=Sim.S.Local;Season=Sim.S.Season();
    }
    const double Began=FPlatformTime::Seconds();
    const FSurvey W(Sim,Lots);
    const bool First=Tiles.IsEmpty();
    if(First)Tiles.SetNum(FMap::Size);
    Filling=First;
    struct FJob {FIntPoint T;bool Cover=false,Things=false;TArray<FSeedling> A,B;};
    TArray<FJob> Queue;
    for(int I=0;I<FMap::Size;++I)
    {
        const FIntPoint T=FMap::Coords(I);
        if(!FMap::Inside(T)||Coast(Island,Pt(T))<-.3)continue;
        uint32 Cover=uint32(T.X*911+T.Y)+uint32(Season)*77u;
        for(int X=-1;X<=1;++X)for(int Y=-1;Y<=1;++Y){const FIntPoint Q=T+FIntPoint(X,Y);Cover=HashCombine(Cover,FMap::Inside(Q)?W.Code[FMap::Id(Q)]:0u);}
        const uint32 Things=ThingCode(W,T)|1u;Cover|=1u;
        auto& Tile=Tiles[I];
        if(Tile.CoverKey==Cover&&Tile.ThingKey==Things)continue;
        FJob Job;Job.T=T;Job.Cover=Tile.CoverKey!=Cover;Job.Things=Tile.ThingKey!=Things;
        Tile.CoverKey=Cover;Tile.ThingKey=Things;
        Queue.Add(MoveTemp(Job));
    }
    if(Queue.IsEmpty())return;
    Promenade(Island);
    auto Earth=[this](P Q){return GroundAt(Q);};
    ParallelFor(Queue.Num(),[&](int I)
    {
        auto& Job=Queue[I];
        if(Job.Cover)CoverTile(W,Job.T,Earth,Job.A);
        if(Job.Things)ThingTile(W,Job.T,Earth,Job.B);
    });
    {
        // Every sort that is new here, grown on all cores at once.
        TSet<uint32> New;for(const auto& Job:Queue)for(const auto* List:{&Job.A,&Job.B})for(const auto& S:*List)if(!Meshes.Contains(S.Sprig.Id))New.Add(S.Sprig.Id);
        const TArray<uint32> Ids=New.Array();TArray<TArray<FShape>> Grown;Grown.SetNum(Ids.Num());for(auto& X:Grown)X.SetNum(3);
        if(Ids.Num()>1)ParallelFor(Ids.Num()*3,[&](int I){Grow(Grown[I/3][I%3],Ids[I/3],I%3);});
        if(Ids.Num()>1)for(int I=0;I<Ids.Num();++I)Mesh(Ids[I],&Grown[I]);
    }
    TArray<FSprig> Sprigs;TArray<int32> Spots;
    auto Settle=[&](const TArray<FSeedling>& From,TArray<FSlot>& Slots)
    {
        Sprigs.Reset();Spots.Reset();
        for(const auto& S:From){Sprigs.Add(S.Sprig);Spots.Add(S.Spot);}
        Replant(Slots,Sprigs,Spots,!First);
    };
    for(auto& Job:Queue)
    {
        auto& Tile=Tiles[FMap::Id(Job.T)];
        if(Job.Cover)Settle(Job.A,Tile.Cover);
        if(Job.Things)Settle(Job.B,Tile.Things);
    }
    if(Filling)
    {
        for(auto& Heap:Bulk)
        {
            auto* Part=Bed(Heap.Key);const int From=Part->GetInstanceCount(),Count=Heap.Value.Key.Num();
            if(!Count)continue;
            Part->AddInstances(Heap.Value.Key,false,false,false);
            Part->SetCustomData(From,From+Count-1,Heap.Value.Value);
            if(!Part->IsRegistered())Part->RegisterComponent();
        }
        Bulk.Reset();Filling=false;
        UE_LOG(LogTideIsland,Display,TEXT("Flora: %d instances of %d plants on %d tiles in %.1f ms"),Instances(),Beds.Num(),Queue.Num(),(FPlatformTime::Seconds()-Began)*1000.);
    }
}
#if TIDE_TOOLS
void UIslandFlora::Parade(int Set,FVector2D Origin)
{
    // One of everything in rows, for looking at shapes side by side.
    TArray<uint32> Ids;int Columns=6;double Gap=.62;
    if(Set==4){Columns=7;Gap=.44;for(int I=0;I<7;++I)Ids.Add(Key(EPlant::Shrub,I,Season));for(int I=0;I<3;++I)Ids.Add(Key(EPlant::Basin,I,Season));for(int I=0;I<3;++I)Ids.Add(Key(EPlant::Toadstool,I,Season));for(int I=0;I<4;++I)Ids.Add(Key(EPlant::Shell,I,Season));for(int I=0;I<3;++I)Ids.Add(Key(EPlant::Driftwood,I,Season));Ids.Add(Key(EPlant::Wrack,0,Season));for(int I=0;I<4;++I)Ids.Add(Key(EPlant::Litter,I,Season));Ids.Add(Key(EPlant::Fallen,4,Season));for(int I=0;I<6;++I)Ids.Add(Key(EPlant::Potted,I*4+I%4,Season));}
    else if(Set==0){Columns=3;Gap=1.05;for(int K=0;K<int(ESpecies::Count);++K)for(int I=0;I<3;++I)Ids.Add(TreeKey(ESpecies(K),I,Season));}
    else if(Set==1)
    {
        for(int I=0;I<6;++I)Ids.Add(TreeKey(I%3==0?ESpecies::Camphor:I%3==1?ESpecies::Cherry:ESpecies::Palm,I/3,Season,true));
        for(int I=0;I<4;++I)Ids.Add(Key(EPlant::Shrub,I,Season));Ids.Add(Key(EPlant::Berry,0,Season));Ids.Add(Key(EPlant::Bouquet,0,Season));
        for(int I=0;I<5;++I)Ids.Add(Key(EPlant::Rock,I,Season));Ids.Add(Key(EPlant::Rubble,0,Season));
        for(int I=0;I<3;++I)Ids.Add(Key(EPlant::Stump,I*2+(I>0),Season));Ids.Add(Key(EPlant::Hedge,0,Season));Ids.Add(Key(EPlant::Hedge,1,Season));Ids.Add(Key(EPlant::Planter));
    }
    else if(Set==2)
    {
        Gap=.24;Columns=8;
        for(auto K:{EPlant::Lawn,EPlant::Meadow,EPlant::Tall,EPlant::Clover,EPlant::Fern,EPlant::Reed,EPlant::Dune,EPlant::Creeper})Ids.Add(Key(K,0,Season));
        for(int I=0;I<5;++I)Ids.Add(Key(EPlant::Bloom,I,Season));for(int I=0;I<3;++I)Ids.Add(Key(EPlant::Fallen,I,Season));
        for(int I=0;I<8;++I)Ids.Add(Key(EPlant::Bedding,I,Season));
    }
    else {Gap=.42;Columns=4;for(int K=0;K<6;++K)for(int I=0;I<4;++I)Ids.Add(CropKey(K,I));}
    TArray<FSprig> Row;TArray<int32> Spots;TArray<FSlot> Slots;
    for(int I=0;I<Ids.Num();++I)
    {
        FSprig Q;Q.Id=Ids[I];const P Where=Origin+P(I/Columns,I%Columns-(Columns-1)*.5)*Gap;
        Q.At=WorldAt(Island,Where,KindOf(Q.Id)==EPlant::Crop?6:0);Q.Tint=Habit(Q.Id).Paint==EPaintwork::Grass?GroundAt(Where):FLinearColor::White;
        if(KindOf(Q.Id)==EPlant::Tree&&VariantOf(Q.Id)/16==int(ESpecies::Pine))Q.Yaw=WindYaw;
        Row.Add(Q);Spots.Add(I);
    }
    Replant(Slots,Row,Spots,false);
    int Total[3]={0,0,0};
    for(uint32 Id:Ids)
    {
        FString Line;const auto* Data=Mesh(Id)->GetRenderData();
        for(int L=0;L<Data->LODResources.Num();++L){const int N=Data->LODResources[L].GetNumTriangles();Total[L]+=N;Line+=FString::Printf(TEXT(" %d"),N);}
        UE_LOG(LogTideIsland,Display,TEXT("Plant %d.%d.%d triangles%s radius %.0f"),int(KindOf(Id)),VariantOf(Id),int(Id&3),*Line,FMath::Max(Data->Bounds.BoxExtent.X+FMath::Abs(Data->Bounds.Origin.X),Data->Bounds.BoxExtent.Y+FMath::Abs(Data->Bounds.Origin.Y)));
    }
}
static FAutoConsoleCommandWithWorldAndArgs GParade(TEXT("Tide.Parade"),TEXT("Tide.Parade <0 trees|1 shrubs and rocks|2 ground cover|3 crops> <x> <y>: one of every plant in rows."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Flora)It->Flora->Parade(Args.Num()?FCString::Atoi(*Args[0]):0,P(Args.Num()>1?FCString::Atod(*Args[1]):4.,Args.Num()>2?FCString::Atod(*Args[2]):0.));
    }));
#endif
double UIslandFlora::Gust(FVector World)const
{
    // Same waves as FAir.gust in Scripts/Materials/foliage.py.
    const double T=World.X*WindX+World.Y*WindY-Travel,C0=-World.X*WindY+World.Y*WindX,Now=Clock();
    const double Warp=FMath::Sin(C0*.0017+Now*.13)*210.+FMath::Sin(C0*.0046+T*.0009)*80.;
    const double F=FMath::Clamp(FMath::Sin((T+Warp)*.0041)*.62+FMath::Sin((T*1.37+Warp*1.6+C0*.7)*.0079+1.3)*.38,0.,1.);
    return F*F*(.35+.65*(.5+.5*FMath::Sin(T*.00087+C0*.00061)));
}
void UIslandFlora::Shake(FVector2D Tile,double Radius)
{
    const FLinearColor J(float(Tile.X*Unit),float(Tile.Y*Unit),float(Radius),float(Clock()));
    static const FName Jolts[]={TEXT("Jolt0"),TEXT("Jolt1"),TEXT("Jolt2")};
    for(auto* M:{Grass.Get(),Leaf.Get()})M->SetVectorParameterValue(Jolts[NextJolt],J);
    NextJolt=(NextJolt+1)%3;
}
void UIslandFlora::Breathe(const AIslandCaptain& Captain,double Dt)
{
    const auto& S=Captain.Game.S;
    static const FName Walkers[]={TEXT("Walker0"),TEXT("Walker1"),TEXT("Walker2"),TEXT("Walker3"),TEXT("Walker4"),TEXT("Walker5")};
    constexpr double Blow[]={.55,.78,1.20,.34,2.35};
    const auto* Fx=CastChecked<ACoastalScene>(GetOuter())->Fx.Get();const double Gust=Fx?FMath::Pow(Fx->Gusting(),1.6):1.;
    Strength=FMath::Lerp(Strength,Blow[FMath::Clamp(S.Weather,0,4)]*Gust,1.-FMath::Exp(-Dt*(Gust>1.01?2.6:.9)));
    Travel+=Dt*(250.+Strength*340.);
    const FVector2D Way=Fx?Fx->Way():FVector2D(WindX,WindY);const FLinearColor Air{float(Way.X),float(Way.Y),float(Strength),float(Travel)};
    // Light follows the plain clay material, so plants and houses always share one mood.
    for(auto* M:{Grass.Get(),Leaf.Get()})
    {
        M->SetVectorParameterValue(TEXT("Breeze"),Air);
        if(!Clay)continue;
        float A=0,D=0;FLinearColor X,Y;
        for(const auto& Value:Clay->ScalarParameterValues)
            if(M->GetScalarParameterValue(Value.ParameterInfo,A)&&Clay->GetScalarParameterValue(Value.ParameterInfo,D)&&!FMath::IsNearlyEqual(A,D))M->SetScalarParameterValueByInfo(Value.ParameterInfo,D);
        for(const auto& Value:Clay->VectorParameterValues)
            if(M->GetVectorParameterValue(Value.ParameterInfo,X)&&Clay->GetVectorParameterValue(Value.ParameterInfo,Y)&&!X.Equals(Y,.0005f))M->SetVectorParameterValueByInfo(Value.ParameterInfo,Y);
    }
    // Grass parts around whoever walks through it.
    const bool Out=Captain.IsPlaying;
    const FVector Hero=WorldAt(S.Local,S.Player,0);
    Grass->SetVectorParameterValue(Walkers[0],FLinearColor(float(Hero.X),float(Hero.Y),Out&&Captain.Afoot()?(Captain.Moving?1.f:.72f):0.f,82.f));
    if(const auto* Scene=Cast<ACoastalScene>(GetOuter()))
    {
        TArray<TPair<double,P>,TInlineAllocator<64>> Near;
        for(const auto& R:Scene->RenderPos)Near.Add({P::DistSquared(R.Value,Captain.Cam),R.Value});
        Near.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
        for(int I=0;I<5;++I)Grass->SetVectorParameterValue(Walkers[I+1],I<Near.Num()?FLinearColor(float(Near[I].Value.X*Unit),float(Near[I].Value.Y*Unit),.75f,72.f):FLinearColor(0,0,0,1));
    }
    const bool See=Out&&(Captain.Page==EPage::Play||Captain.Page==EPage::Fishing);
    Leaf->SetVectorParameterValue(TEXT("Hero"),FLinearColor(float(Hero.X),float(Hero.Y),float(Hero.Z)+105.f,See&&Captain.Afoot()?165.f:0.f));
    // Autumn crowns thin out day by day, spring buds fill in.
    const int Into=(S.Day-1)%SeasonDays;
    Leaf->SetScalarParameterValue(TEXT("Shed"),float(S.Season()==2?FMath::SmoothStep(3.,14.,double(Into))*.62:0.));
    // What happened in the simulation shivers through the plants.
    int Latest=LastEvent;
    for(const auto& E:Captain.Game.Recent)if(E.Serial>LastEvent)
    {
        Latest=FMath::Max(Latest,E.Serial);
        if(LastEvent<=0||E.Island!=S.Local)continue;
        const double Wide=E.Kind==EHappen::Gathered?300:E.Kind==EHappen::Harvested?270:E.Kind==EHappen::Watered?230:E.Kind==EHappen::Planted?170:E.Kind==EHappen::BuildDone?620:0;
        if(Wide>0)Shake(Pt(E.At),Wide);
    }
    LastEvent=FMath::Max(1,Latest);
    const double Now=Clock();
    for(int I=Fading.Num()-1;I>=0;--I)if(Now>Fading[I].Until){Hide(Fading[I].Slot);Fading.RemoveAtSwap(I,EAllowShrinking::No);}
    for(int I=Felled.Num()-1;I>=0;--I)
    {
        auto& F=Falls[I];F.Age+=Dt;auto* Part=Felled[I].Get();
        const double Fall=FMath::Clamp(F.Age/.85,0.,1.),Rest=FMath::Clamp((F.Age-.85)/.35,0.,1.),Gone=FMath::Clamp((F.Age-1.15)/.35,0.,1.);
        const double Lean=(Fall<1?86.*Fall*Fall*Fall:86.-7.*FMath::Sin(Rest*PI)*(1.-Rest));
        const FQuat Tip(FRotator(0,F.Way,0).RotateVector(FVector::RightVector),FMath::DegreesToRadians(Lean));
        const FTransform T=Part->GetComponentTransform();
        const FQuat Yaw(FVector::UpVector,FMath::DegreesToRadians(FMath::Frac(T.GetLocation().X*.013)*360.));
        Part->SetWorldRotation(Tip*Yaw);
        if(Gone>0)Part->SetWorldScale3D(FVector(FMath::Max(.01,1.-Gone*Gone)));
        if(Gone>=1.){Part->DestroyComponent();Felled.RemoveAt(I);Falls.RemoveAt(I);}
    }
}
bool UIslandFlora::Trace(const FTIPlace& Plot,int OnIsland,int InSeason,const FVector& From,const FVector& Along,double& Hit)const
{
    TArray<FSprig> List;PlantPlot(Plot,InSeason,List);
    const FTransform Frame(FRotator(0,Plot.Turn*90.,0),WorldAt(OnIsland,Pt(Plot.Cell),2));
    bool Any=false;Hit=DBL_MAX;
    for(const auto& Q:List)
    {
        const auto& Shape=Cached(Q.Id,2);
        const FTransform At=FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size)*Frame;
        const FVector O=At.InverseTransformPosition(From),D=At.InverseTransformVector(Along);
        auto Scan=[&](const TArray<int32>& Index)
        {
            for(int I=0;I+2<Index.Num();I+=3)
            {
                const FVector &A=Shape.B.Pos[Index[I]],E=Shape.B.Pos[Index[I+1]]-A,F=Shape.B.Pos[Index[I+2]]-A;
                const FVector C0=FVector::CrossProduct(D,F);const double Det=FVector::DotProduct(E,C0);
                if(FMath::Abs(Det)<1e-9)continue;
                const FVector R=O-A;const double U=FVector::DotProduct(R,C0)/Det;if(U<0||U>1)continue;
                const FVector X=FVector::CrossProduct(R,E);const double V0=FVector::DotProduct(D,X)/Det;if(V0<0||U+V0>1)continue;
                const double T=FVector::DotProduct(F,X)/Det;
                if(T>0&&T<Hit){Hit=T;Any=true;}
            }
        };
        Scan(Shape.B.Ind);Scan(Shape.Thin);
    }
    return Any;
}
