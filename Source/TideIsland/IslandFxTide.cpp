#include "IslandFx.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandHarbour.h"
#include "IslandRoads.h"
#include "IslandSea.h"
#include "IslandTraffic.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// The king tide, and the colour of the reef.
// The sea of M_Lagoon simply stands higher for some hours. On sand that is all there is to it. Streets, lots and lawns that go under get a
// sheet of their own (M_Flood) through which one still sees the paving, and there the sea underneath is held down so that it does not cover them.
// Behind a sea wall both stay as low as ever.
using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Fx;

namespace
{
inline float Paint(C K){return float(K&0xffffff);}
constexpr double Reaches=46;                     // cm the open sea rises at most: decks over the water stay dry
}
namespace Tide::Fx
{
// Cm that the king tide adds to the sea at a minute of the day. High water comes when ACoastalScene::Animate says so, every twelve hours, 49 minutes later each day.
double TideRise(const FSim& G,double Minute)
{
    const double Level=FloodLevel(G,G.S.Day);if(Level<=0)return 0;
    double High=FMath::Fmod(165.-(G.S.Day-1)*49.,720.);if(High<0)High+=720.;
    double Most=0;for(double At=High-720.;At<1500.;At+=720.)Most=FMath::Max(Most,1.-FMath::SmoothStep(72.,136.,FMath::Abs(Minute-At)));
    return Most*Level;
}
double SeaRise(const FSim& G,double Minute){return FMath::Min(Reaches,TideRise(G,Minute));}
}

void UIslandFx::Flooding(AIslandCaptain& Captain,double Dt)
{
    const auto& G=Captain.Game;auto* S=Scene();const double Now=Clock(),Minute=G.S.Minute+Captain.ClockDelta,Level=FloodLevel(G,G.S.Day);const bool On=Captain.IsPlaying&&Level>0;
    // Coral pales and recovers over days. A moment of blending hides the step from one evening to the next.
    const double Health=G.S.Sea.Reef*.01;Reef=Reef<0?Health:FMath::FInterpTo(Reef,Health,Dt,.35);
    if(FMath::Abs(Reef-ReefShown)>.0008){ReefShown=Reef;S->Sea->SetVectorParameterValue(TEXT("Reef"),FLinearColor(float(Reef),1,0,0));}
    if(!On){if(Skin&&Skin->IsVisible()){Skin->SetVisibility(false);S->Sea->SetScalarParameterValue(TEXT("Surge"),0);}TideKey=0;return;}
    if(!TideKey||!Skin||Now>=NextShore)          // has somebody built at the shore?
    {
        NextShore=Now+.4;const auto& L=G.Here();uint32 Key=HashCombine(uint32(G.S.Day*8+Island+1),HashCombine(LandStamp(Island),uint32(G.SceneRevision*13+S->Season)));
        for(const auto& B:L.Places)if(Coast(Island,Pt(B.Cell))<6.)Key=HashCombine(Key,uint32(FMap::Id(B.Cell)*256+B.Kind)*2u+(B.Ready()?1u:0u));
        if(Key!=TideKey){TideKey=Key;Shores(G,Level);}
    }
    const double Rise=TideRise(G,Minute),Sea0=SeaRise(G,Minute);
    // Once it has been here, puddles stay for some hours.
    double High=FMath::Fmod(165.-(G.S.Day-1)*49.,720.);if(High<0)High+=720.;double Wet0=0;
    for(double At=High-720.;At<Minute;At+=720.)Wet0=FMath::Max(Wet0,1.-FMath::SmoothStep(130.,420.,Minute-At));
    S->Sea->SetScalarParameterValue(TEXT("Surge"),float(Sea0));SkinPaint->SetScalarParameterValue(TEXT("Surge"),float(Rise));SkinPaint->SetScalarParameterValue(TEXT("Level"),float(S->WaterHeight+Rise-Sea0));SkinPaint->SetScalarParameterValue(TEXT("Damp"),float(Wet0));
    const bool Shown=SkinCells.Num()&&(Rise>.5||Wet0>.01);if(Skin->IsVisible()!=Shown)Skin->SetVisibility(Shown);
    if(!Shown||Rise<6||Now<NextWade)return;
    // Whoever wades leaves rings behind, wheels throw the water up.
    NextWade=Now+(Calm?.5:.16);const double Big=FMath::Pow(Closeness,.5),Top0=S->WaterHeight+Rise-Sea0;
    auto Deep=[&](const V& At){const FIntPoint Q=Cell(P(At)/Unit);return SkinCells.Contains(Q)?Top0-Roads::Relief(Island).At(P(At)/Unit):-1.;};
    auto Ring=[&](const V& At,double Wide,double Power){FMote M;M.Look=float(Fx::Foam+Fx::Flat);M.Life=float(1.1+Dice.FRand()*.5);M.Tint=Paint(0xffffff);M.From=float(Wide*.3);M.To=float(Wide);M.Power=float(Power);Throw(M,V(At.X,At.Y,Top0+3));};
    TArray<V,TInlineAllocator<16>> Feet;for(const TMap<int,FVector2D>* List:{&S->RenderPos,&S->GuestPos})for(const auto& Q:*List){if(Feet.Num()>=16)break;const V At(Q.Value.X*Unit,Q.Value.Y*Unit,0);if(Deep(At)>3&&Seen(At))Feet.Add(At);}
    if(Feet.Num())Ring(Feet[Dice.RandRange(0,Feet.Num()-1)],46*Big,.5);
    if(S->Traffic)for(int K=0;K<=int(Fleet::EModel::LastOnRoad);++K)S->Traffic->Each(Fleet::EModel(K),[&](const FTransform& Body,double Speed)
    {
        const V At=Body.GetLocation();if(Speed<90||Deep(At)<3||!Seen(At))return;
        for(double E:{-1.,1.}){const V Wheel0=Body.TransformPosition(V(-70,E*46,8));Ring(Wheel0,90,.6);for(int I=0;I<(Calm?1:4);++I){FMote M;M.Look=float(Fx::Drop+Fx::Along);M.Life=.5f;M.Tint=Paint(0xd6f1f6);M.Speed=FVector3f(Body.TransformVectorNoScale(V(-Speed*.25,E*(90+Dice.FRand()*110),0))+V(0,0,130+Dice.FRand()*150));M.Weight=900;M.From=float((5+Dice.FRand()*5)*Big);M.To=M.From*.6f;Throw(M,Wheel0,Dice.FRand()*.12);}}
    });
}
// Where the sheet lies and how far the sea may rise. Once a day, and when somebody builds at the shore.
void UIslandFx::Shores(const FSim& G,double Level)
{
    auto* S=Scene();const auto& L=G.Here();const auto& Land=Roads::Relief(Island);SkinCells.Reset();
    if(!Skin)
    {
        Skin=S->MakeLayer(TEXT("Flood"));Skin->SetTranslucentSortPriority(-4);
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Flood.M_Flood"));SkinPaint=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),this);
    }
    // How much of the tide gets to a cell: nothing behind a wall, less behind mangroves. The same rule as Tide::Floods.
    constexpr int N=FMap::Side;TArray<float> Free;Free.Init(1,FMap::Size);TArray<uint8> Lot0;Lot0.Init(0,FMap::Size);
    TArray<FIntPoint> Walls,Trees;for(const auto& B:L.Places)
    {
        if(B.Kind==SeaWall&&B.Ready())Walls.Add(B.Cell);else if(B.Kind==Mangrove&&B.Ready())Trees.Add(B.Cell);
        const int Site=Plans[B.Kind].Site;if(Site==OnWater||Site==OnQuay||B.Kind==Pier||B.Kind==SeaWall)continue;ForCells(B,[&](FIntPoint Q){if(FMap::Inside(Q))Lot0[FMap::Id(Q)]=1;});
    }
    TArray<Harbour::FPlank> Planks;Harbour::Boards(L,Island,Planks);for(const auto& X:Planks)if(const FIntPoint Q=Cell(X.At);FMap::Inside(Q))Lot0[FMap::Id(Q)]=1;
    for(int I=0;I<FMap::Size;++I)
    {
        const FIntPoint Q=FMap::Coords(I);const double D=Coast(Island,Pt(Q));if(D<.65||D>7.)continue;
        double Back=0;for(const FIntPoint& W:Walls)if(Range(W,Q)<=2)Back=1e3;for(const FIntPoint& W:Trees)if(Range(W,Q)<=4)Back+=5;
        Free[I]=float(Back>=1e3?0.:1.-FMath::Min(20.,Back)/Level);
    }
    auto Share=[&](const P& Q)
    {
        const double D=Coast(Island,Q);if(D<.42)return 1.;
        const double X=Q.X-FMath::FloorToDouble(Q.X),Y=Q.Y-FMath::FloorToDouble(Q.Y);const FIntPoint A(FMath::FloorToInt32(Q.X),FMath::FloorToInt32(Q.Y));auto At=[&](int I,int J){const FIntPoint K=A+FIntPoint(I,J);return FMap::Inside(K)?double(Free[FMap::Id(K)]):1.;};
        const double Much=FMath::Lerp(FMath::Lerp(At(0,0),At(1,0),X),FMath::Lerp(At(0,1),At(1,1),X),Y);return FMath::Lerp(1.,Much,FMath::SmoothStep(.42,.70,D));
    };
    // The sheet: every cell under water that is not bare sand.
    for(int I=0;I<FMap::Size;++I)
    {
        const FIntPoint Q=FMap::Coords(I);if(!Floods(G,L,Q,Level))continue;
        if(Lot0[I]||Coast(Island,Pt(Q))>1.28||Tide::Ground(Island,Pt(Q))>Reaches-4)SkinCells.Add(Q);
    }
    // And whatever is paved and has a corner in the water, even if it does not count as flooded.
    for(int I=0;I<FMap::Size;++I)if(Lot0[I])
    {
        const FIntPoint Q=FMap::Coords(I);const double D=Coast(Island,Pt(Q));if(D>4.||D<-1.||Free[I]<=0.f)continue;
        double Low=1e9;for(double X:{-.45,0.,.45})for(double Y:{-.45,0.,.45})Low=FMath::Min(Low,Land.At(Pt(Q)+P(X,Y)));if(Low<Level+4)SkinCells.Add(Q);
    }
    auto Covered=[&](const P& Q,double Room0)    // 1 on such a cell, down to 0 this far away from it
    {
        double Best=0;const FIntPoint A=Cell(Q);for(int X=-1;X<=1;++X)for(int Y=-1;Y<=1;++Y)if(SkinCells.Contains(A+FIntPoint(X,Y))){const P D=(Q-Pt(A+FIntPoint(X,Y))).GetAbs()-P(.5,.5);Best=FMath::Max(Best,1.-P(FMath::Max(0.,D.X),FMath::Max(0.,D.Y)).Size()/Room0);}
        return FMath::Max(0.,Best);
    };
    // Where the open sea is next door the sheet ends a little inside its cell, and the sea comes that far.
    auto Inland=[&](const P& Q)
    {
        double Best=9;const FIntPoint A=Cell(Q);for(int X=-1;X<=1;++X)for(int Y=-1;Y<=1;++Y)
        {
            const FIntPoint K=A+FIntPoint(X,Y);if(SkinCells.Contains(K)||(Coast(Island,Pt(K))>=.65&&!Floods(G,L,K,Level)))continue;
            const P D=(Q-Pt(K)).GetAbs()-P(.5,.5);Best=FMath::Min(Best,P(FMath::Max(0.,D.X),FMath::Max(0.,D.Y)).Size());
        }
        return Best;
    };
    constexpr int Fine=8;constexpr double Rim=.30;TMap<FIntPoint,int> Known;Batch M;M.RawUV=true;
    auto Corner=[&](FIntPoint K)
    {
        if(const int* Old=Known.Find(K))return *Old;const P Q(double(K.X)/Fine,double(K.Y)/Fine);
        const int I=M.Vertex(V(Q.X*Unit,Q.Y*Unit,0),V::UpVector,0xffffff,P(Covered(Q,Rim)*FMath::SmoothStep(.0,.20,Inland(Q)),Land.At(Q)));M.Col[I].A=uint8(FMath::Clamp(Share(Q),0.,1.)*255.);Known.Add(K,I);return I;
    };
    TSet<FIntPoint> Laid;
    for(const FIntPoint& Q:SkinCells)for(int X=-Fine/2-3;X<Fine/2+3;++X)for(int Y=-Fine/2-3;Y<Fine/2+3;++Y)
    {
        const FIntPoint K(Q.X*Fine+X,Q.Y*Fine+Y);bool Old=false;Laid.Add(K,&Old);if(Old||Covered(P((K.X+.5)/Fine,(K.Y+.5)/Fine),Rim+.1)<=0)continue;
        const int A=Corner(K),B=Corner(K+FIntPoint(1,0)),D=Corner(K+FIntPoint(1,1)),E=Corner(K+FIntPoint(0,1));M.TriangleIndex(A,B,D);M.TriangleIndex(A,D,E);
    }
    if(M.Pos.Num()){M.Bake(Skin.Get(),SkinPaint.Get(),0,false);Skin->SetBoundsScale(1.2f);}else Skin->ClearAllMeshSections();
    // The sea below it learns where it has to stay down.
    if(const auto* Part=S->OceanLayer->GetProcMeshSection(0))
    {
        const auto& Old=Part->ProcVertexBuffer;TArray<V> Pos,Nrm;TArray<P> Uv;TArray<FColor> Col;Pos.Reserve(Old.Num());Nrm.Reserve(Old.Num());Uv.Reserve(Old.Num());Col.Reserve(Old.Num());
        for(const auto& X:Old)
        {
            Pos.Add(X.Position);Nrm.Add(X.Normal);Uv.Add(X.UV0);FColor K=X.Color;const P Q=P(X.Position)/Unit;
            K.A=X.UV0.X<.40||X.UV0.X>8.||X.Position.Z>1.?255:uint8(FMath::Clamp(Share(Q)*(1.-Covered(Q,.12)*FMath::SmoothStep(.02,.24,Inland(Q))),0.,1.)*255.);Col.Add(K);
        }
        S->OceanLayer->UpdateMeshSection(0,Pos,Nrm,Uv,Col,TArray<FProcMeshTangent>());
    }
}
