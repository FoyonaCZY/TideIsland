#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "IslandClimate.h"
#include "IslandCost.h"
#include "IslandFlora.h"
#include "IslandHarbour.h"
#include "IslandRoads.h"
#include "TideIsland.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"

// Terrain, sand and sea. The shapes are built once per island and season, everything that moves happens in
// M_Ground and M_Lagoon (Scripts/Materials/ground.py and water.py), which share one swell (Scripts/Waves.py).
using namespace Tide;
using namespace Tide::Clay;

void ACoastalScene::BuildShore(const Tide::FSim& Sim)
{
    (void)Sim;Shaped=LandStamp(Island);
    Batch GroundMesh,Ocean;GroundMesh.RawUV=Ocean.RawUV=true;
    GroundMesh.SeasonId=Season;GroundMesh.Surf=ESurf::Soil;
    GroundMesh.Reserve(178000); Ocean.Reserve(85000);
    const C Greens[]={0x91bf5e,0x7fb953,0xb9b457,0x9aa592};
    C Turf=Island==1?Mix(Greens[Season],0xcbbc52,.28):Island==2?Mix(Greens[Season],0x4ca393,.27):Greens[Season];
    if(Season==3)Turf=0xd8e1d8;
    auto VertexData=[&](P Q,C& Color,P& Uv)
    {
        const double D=Coast(Island,Q),Pattern=FMath::PerlinNoise2D(Q*.42)+FMath::PerlinNoise2D(Q*1.17)*.33;
        Uv=P(D,Pattern*.145+.027*FMath::Sin(Q.X*7+Q.Y*3));
        // Only grass roots read this colour (UIslandFlora::ReadGround). The ground itself is painted per pixel.
        const C Land=Shade(Turf,1.+Uv.Y);
        Color=D>1.1?Mix(0xeed397,Land,FMath::SmoothStep(1.12,1.60,D+Pattern*.18)):C(0xf0d9a6);
        return WorldAt(Island,Q);
    };
    constexpr int Res=4;
    constexpr int Span=52*Res;
    for(int x=0;x<=Span;++x)
    for(int y=0;y<=Span;++y)
    {
        P Q(x/double(Res)-19.,y/double(Res)-26.),Uv;
        C K;
        auto W=VertexData(Q,K,Uv);
        const P Ex(.025,0),Ey(0,.025);
        const V Nx=WorldAt(Island,Q+Ex)-WorldAt(Island,Q-Ex),Ny=WorldAt(Island,Q+Ey)-WorldAt(Island,Q-Ey);
        int i=GroundMesh.Vertex(W,V::CrossProduct(Nx,Ny).GetSafeNormal(),K,Uv);
        // The last tiles before the open sea run out to its depth, so there is no edge to be seen.
        const double Rim=FMath::Min(FMath::Min(x,Span-x),FMath::Min(y,Span-y))/double(Res),Off=(1.-FMath::SmoothStep(0.,7.,Rim))*(1.-FMath::SmoothStep(-5.,-1.5,Uv.X));
        Ocean.Vertex({W.X,W.Y,0},V::UpVector,0x2cc0c6,{FMath::Lerp(Uv.X,FMath::Min(Uv.X,-16.),Off),W.Z});
        if(x&&y)
        {
            int a=i-Span-2,b=i-1,c=i,d=i-Span-1;
            if(Uv.X>-2.)
            {
                GroundMesh.TriangleIndex(a,b,c);
                GroundMesh.TriangleIndex(a,c,d);
            }
            if(Uv.X<2.5)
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
        for(V W:{V(X,Y,0),V(A,Y,0),V(A,B,0),V(X,B,0)})Ocean.Vertex(W,V::UpVector,0x235e8c,{-16,-160});
        Ocean.TriangleIndex(n,n+1,n+2);Ocean.TriangleIndex(n,n+2,n+3);
    };
    Deep(-bound,-bound,x0,bound);Deep(x1,-bound,bound,bound);
    Deep(x0,-bound,x1,y0);Deep(x0,y1,x1,bound);
    Harbour::Lagoons(Ocean);
    if(!Soil)
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Ground.M_Ground"));
        if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material M_Ground"));
        Soil=UMaterialInstanceDynamic::Create(M?M:Base->GetMaterial(),this);
    }
    Soil->SetVectorParameterValue(TEXT("Turf"),RGB(Turf));Soil->SetScalarParameterValue(TEXT("Snow"),SnowLies(Season)?1.f:0.f);
    // Middle and radii of the island as in Coast(), in cm: footprints follow the shore with them.
    Soil->SetVectorParameterValue(TEXT("Isle"),FLinearColor((Island==0?8.f:5.f)*Unit,(Island==1?-1.5f:0.f)*Unit,(Island==0?15.5f:11.8f)*Unit,(Island==2?14.5f:18.5f)*Unit));
    GroundMesh.Bake(GroundLayer,Soil,0,false);Ocean.Bake(OceanLayer,Sea,0,false);
    OceanLayer->SetBoundsScale(1.f);WearKey=0;
}
// A picture of the island seen from above: what feet and walls do to the lawn. Drawn again only when the town changed.
void ACoastalScene::PaintWear(const Tide::FSim& Sim)
{
    if(!Soil||!Streets)return;
    const Cost::FScope Watch(Cost::WearWork);
    const auto& L=Sim.Here();
    TArray<int16> Index;Index.Init(-1,FMap::Size);for(int I=0;I<L.Places.Num();++I)ForCells(L.Places[I],[&](FIntPoint Q){if(FMap::Inside(Q))Index[FMap::Id(Q)]=int16(I);});
    auto At=[&](FIntPoint T)->const FTIPlace*{if(!FMap::Inside(T))return nullptr;const int I=Index[FMap::Id(T)];return I<0?nullptr:&L.Places[I];};
    TArray<Roads::FTread> Dabs;Roads::Treads(L,At,Dabs);
    uint32 Key=uint32(Island+3);
    for(const auto& X:Dabs)Key=HashCombine(Key,uint32(FMap::Id(X.Cell)*4096+int(X.At.X+X.At.Y*3+2000)));
    for(const auto& B:L.Places)Key=HashCombine(Key,uint32(FMap::Id(B.Cell)*64+(IsRoad(B.Kind)?1:OpenTile(B.Kind)?2:3)+(Large(B.Kind)?4+B.Turn+B.Kind*8:0)));
    if(Key==WearKey)return;
    WearKey=Key;
    constexpr int Side=1024,Cell0=Side/FMap::Side;constexpr double Pixel=Unit/Cell0;
    TArray<float> Path,Dim;Path.Init(0,Side*Side);Dim.Init(0,Side*Side);
    auto Spread=[&](P Middle,double Reach,TFunctionRef<void(int,P)> Put)       // Middle in cm from tile (-32,-32), minus half a tile
    {
        const int X0=FMath::Max(0,int((Middle.X-Reach)/Pixel)),X1=FMath::Min(Side-1,int((Middle.X+Reach)/Pixel)+1),Y0=FMath::Max(0,int((Middle.Y-Reach)/Pixel)),Y1=FMath::Min(Side-1,int((Middle.Y+Reach)/Pixel)+1);
        for(int Y=Y0;Y<=Y1;++Y)for(int X=X0;X<=X1;++X)Put(Y*Side+X,P((X+.5)*Pixel,(Y+.5)*Pixel)-Middle);
    };
    auto Base0=[](FIntPoint T){return P(T.X+32.5,T.Y+32.5)*Unit;};
    for(const auto& X:Dabs)Spread(Base0(X.Cell)+X.At,X.Half+42,[&](int I,P D){Path[I]=FMath::Max(Path[I],float(1.-FMath::SmoothStep(X.Half*.35,X.Half+38.,D.Size())));});
    // Where lawn meets pavement somebody always cuts the corner: a worn spot here and there, more of them beside doors.
    for(const auto& B:L.Places)if(IsRoad(B.Kind))
    {
        const auto Tile=Roads::Look(At,B.Cell);
        for(int J=0;J<4;++J)
        {
            if(Tile.Mask>>J&1||Tile.Front>>J&1)continue;const P Out=Pt(Cardinal[J]),Way(-Out.Y,Out.X);const int Seed=FMap::Id(B.Cell)*4+J;
            for(int K=0;K<4;++K)if(Noise(K,Seed,51)<.34)
            {
                const double R=22+Noise(K,Seed,52)*34,Power=.55+.45*Noise(K,Seed,55);const P Q=Base0(B.Cell)+Out*(Roads::Walk+R*.35)+Way*((Noise(K,Seed,53)-.5)*430);
                Spread(Q,R*1.7,[&](int I,P D){const double U=P::DotProduct(D,Way)/(R*1.6),W=P::DotProduct(D,Out)/R;Path[I]=FMath::Max(Path[I],float(Power*(1.-FMath::SmoothStep(.25,1.,FMath::Sqrt(U*U+W*W)))));});
            }
        }
    }
    // Under the old trees the lawn is thin.
    for(const auto& N:L.Nodes)if((N.Kind==Tree||N.Kind==Fruit)&&FMap::Inside(N.Cell))Spread(Base0(N.Cell),82,[&](int I,P D){Path[I]=FMath::Max(Path[I],float(.52*(1.-FMath::SmoothStep(18.,80.,D.Size()))));});
    for(const auto& B:L.Places)
    {
        if(OpenTile(B.Kind))continue;                       // streets, lawns and fields lie flat
        ForCells(B,[&](FIntPoint Q0){Spread(Base0(Q0),330,[&](int I,P D){const P Q(FMath::Abs(D.X)-226,FMath::Abs(D.Y)-226);const double Away=P(FMath::Max(0.,Q.X),FMath::Max(0.,Q.Y)).Size();Dim[I]=FMath::Max(Dim[I],float(1.-FMath::SmoothStep(0.,92.,Away)));});});
    }
    // Bald spots and the lie of the grasses belong to the island, not to the town. IslandFlora.cpp plants by the same two functions.
    static TArray<FVector2f> Land;static int32 Land0=-1;
    if(const int32 Now=int32(LandStamp(Island)*31u+uint32(Island));Land0!=Now||Land.IsEmpty())
    {
        Land0=Now;Land.SetNumUninitialized(Side*Side);
        ParallelFor(Side,[&](int Y){for(int X=0;X<Side;++X){const P Q=P((X+.5)*Pixel,(Y+.5)*Pixel)/Unit-P(32.5,32.5);Land[Y*Side+X]=FVector2f(float(FMath::SmoothStep(-.14,.16,Flora::Bald(Island,Q))),float(.5+.5*Flora::Veld(Island,Q)));}});
    }
    if(!WearMap)
    {
        WearMap=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,TEXT("IslandWear"));
        WearMap->Filter=TF_Bilinear;WearMap->AddressX=WearMap->AddressY=TA_Clamp;WearMap->SRGB=true;WearMap->NeverStream=true;
        Soil->SetTextureParameterValue(TEXT("Wear"),WearMap);
    }
    auto& Mip=WearMap->GetPlatformData()->Mips[0];
    auto* Out=static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
    ParallelFor(Side,[&](int Y){for(int X=0;X<Side;++X){const int I=Y*Side+X;Out[I]=FLinearColor(Path[I],Dim[I],Land[I].X,Land[I].Y).ToFColor(true);}});
    Mip.BulkData.Unlock();WearMap->UpdateResource();
}
float ACoastalScene::Nightfall()const{return PoolMaterial?PoolMaterial->K2_GetScalarParameterValue(TEXT("Amount")):0.f;}
