#include "IslandFx.h"
#include "CoastalScene.h"
#include "IslandBuildKit.h"
#include "IslandCaptain.h"
#include "IslandRoads.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Building mode. The house in the player's hand is the real one: it hangs a little above the lot, swings after the pointer,
// turns with a spring and shakes its head when the lot will not do. A picked building gets a frame that breathes.
using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Fx;

namespace
{
constexpr C ZoneTints[]={0x99bfa0,0x46c08d,0xd8c23c,0x4aa8ea,0xf09a4a};
// A thin sheet that follows the ground, a little larger than the lot. Its picture comes from M_Plate.
void Sheet(Batch& M,int Island,P Middle,double Turn,P Size)
{
    const auto& Land=Roads::Relief(Island);constexpr int N=8;const P Half=Size*250.+P(150,150);const int First=M.Pos.Num();const FRotator R(0,Turn,0);
    for(int X=0;X<=N;++X)for(int Y=0;Y<=N;++Y)
    {
        const P Q((double(X)/N*2-1)*Half.X,(double(Y)/N*2-1)*Half.Y);const V W=R.RotateVector(V(Q.X,Q.Y,0));
        M.Vertex(Land.World(Middle+P(W.X,W.Y)/Unit,32),V::UpVector,0xffffff,{Q.X/(Size.X*500.)+.5,Q.Y/(Size.Y*500.)+.5});
        if(X&&Y){const int I=First+X*(N+1)+Y;M.TriangleIndex(I-N-2,I-1,I);M.TriangleIndex(I-N-2,I,I-N-1);}
    }
}
}

void UIslandFx::Plan(AIslandCaptain& Captain,double Dt)
{
    auto* S=Scene();auto& G=Captain.Game;const auto& L=G.Here();const double Now=Clock();
    if(!Ghost)
    {
        Ghost=S->MakeLayer(TEXT("Plan"));Ground=S->MakeLayer(TEXT("Lot"));
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Silhouette.M_Silhouette"));Stain=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),this);
    }
    auto Put=[&](FVector At){return FLinearColor(float(At.X),float(At.Y),float(At.Z),1);};(void)Put;
    auto Hide=[&]{if(Held.Live){Held=FPlan();Ghost->ClearAllMeshSections();Ground->ClearAllMeshSections();}};
    if(!Captain.Designing()||Epoch!=Captain.Epoch||!(GTideFx&16)){Hide();return;}
    const bool Tool=Captain.Planning();const FTIPlace* Picked=Tool?nullptr:L.ById(Captain.Chosen);
    const FIntPoint Spot=Tool?Tide::Cell(Captain.Point):Picked?Picked->Cell:FIntPoint(-99,-99);
    if(!FMap::Inside(Spot)||(Tool&&!Captain.MouseOK)){Hide();return;}
    const int Code=Tool?Captain.BuildCode():-3;const auto* There=L.At(Spot);const auto* Lifted=Tool?L.ById(Captain.Carry):nullptr;
    if(Code==-2&&!There){Hide();return;}                     // nothing here to pull down, let the dust be seen
    bool Good=true;
    if(Code==-2)Good=false;
    else if(Code>=1000)Good=Coast(Island,Pt(Spot))>.75;
    else if(Lifted)Good=(Lifted->Cell==Spot&&Lifted->Turn==(Captain.Rotate&3))||G.Quote(Code,Spot,true,Captain.Rotate&3,Lifted->Id).Valid();
    else if(Tool)Good=G.Quote(Code,Spot,false,Captain.Rotate&3).Valid();
    // What was put down a moment ago needs no second house on top of it.
    const bool Mine=Tool&&Code>=0&&Code<1000&&There&&G.History.Num()&&G.History.Last().Id==There->Id&&(!Lifted||There->Id!=Lifted->Id||There->Cell!=Spot);
    const int Turn0=Picked?Picked->Turn:Captain.Rotate&3,Level=Lifted?Lifted->Level:1;
    int Mask=0;if(Code>=0&&Code<CountKinds&&IsRoad(Code))for(int I=0;I<4;++I)if(const auto* Next=L.At(Spot+Cardinal[I]);Next&&IsRoad(Next->Kind))Mask|=1<<I;
    uint32 Key=HashCombine(uint32(FMap::Id(Spot)*97+Code+7),uint32(Captain.Style*64+Level*16+Turn0*1024+Mask*4096+(Mine?1:0)+(Code==-2&&There?There->Id*8192:0)));Key=HashCombine(Key,uint32(G.S.Season()+(Picked?Picked->Id*8:0)));
    FTIPlace Site0;Site0.Kind=Picked?Picked->Kind:Code>=0&&Code<CountKinds?Code:int(Road);Site0.Cell=Spot;Site0.Turn=Turn0;
    const P Centre=MiddleOf(Site0);const V Mid=LotRoot(Island,Site0).GetLocation();
    if(Key!=Held.Key)
    {
        const bool Arrived=!Held.Live;Held.Key=Key;Batch Lot0;Lot0.RawUV=true;Sheet(Lot0,Island,Centre,Turn0*90.,HalfOf(Site0.Kind)*2.);Lot0.Bake(Ground,Plate,0,false);
        Batch House;
        if(Code>=0&&Code<CountKinds&&!Mine)
        {
            FTIPlace Fake;Fake.Id=0;Fake.Kind=Captain.Plan;Fake.Cell=Spot;Fake.Style=Captain.Style;Fake.Level=Level;Fake.Turn=Turn0;Fake.Crop=-1;
            House.SeasonId=Season;House.TileSeed=1;House.Set(V::ZeroVector);House.Build(Fake,Island,Mask);
            if(!IsRoad(Fake.Kind)){House.Set(Mid,Turn0*90.);Kit::Moving(House,Fake,1.);}
        }
        else if(Code==-2&&There)
        {
            // The one that would be pulled down turns red where it stands.
            const int I=L.Places.IndexOfByPredicate([&](const FTIPlace& B){return B.Id==There->Id;});
            if(S->Houses.IsValidIndex(I)&&S->Houses[I])if(const auto* Part=S->Houses[I]->GetProcMeshSection(0))
            {
                House.Pos.Reserve(Part->ProcVertexBuffer.Num());for(const auto& X:Part->ProcVertexBuffer){House.Pos.Add(X.Position);House.Nrm.Add(X.Normal);House.UV.Add(X.UV0);House.Col.Add(FColor::White);}for(uint32 X:Part->ProcIndexBuffer)House.Ind.Add(int(X));
            }
        }
        const bool Real=Code>=0;if(Real)House.Bake(Ghost,S->Base,0,true);else Ghost->ClearMeshSection(0);
        for(auto& X:House.Col)X=FColor(255,74,58,255);House.Tangents.Reset();House.Bake(Ghost,Stain,1,true);
        // The spring keeps swinging from where the old house hung.
        if(Arrived){Held.At=Mid;Held.Speed=V::ZeroVector;Held.Yaw=Turn0*90.;Held.Spin=0;Held.Shown=Now;}
        else if(Spot!=Held.Cell&&(Held.At-Mid).Size2D()>4200.){Held.At=Mid;Held.Speed=V::ZeroVector;}
        if(!Good&&!Mine&&Tool&&Code>=0&&Spot!=Held.Cell)Held.Shake=Now;
        Held.Live=true;Held.Cell=Spot;Held.Turn=Turn0;
    }
    if(G.AlertId!=Held.Alert){Held.Alert=G.AlertId;if(!G.GoodNews&&Tool&&!Mine)Held.Shake=Now;}
    // Follow the pointer with a spring, a little under critical, in two steps so it is steady at low frame rates.
    const double Step=FMath::Min(Dt,.05)*.5;const double Goal=Turn0*90.;
    for(int I=0;I<2;++I)
    {
        Held.Speed+=((Mid-Held.At)*300.-Held.Speed*27.)*Step;Held.At+=Held.Speed*Step;
        Held.Spin+=(FMath::FindDeltaAngleDegrees(Held.Yaw,Goal)*330.-Held.Spin*17.)*Step;Held.Yaw+=Held.Spin*Step;
    }
    if(Calm){Held.At=FMath::Lerp(Held.At,Mid,FMath::Min(1.,Dt*22.));Held.Speed=V::ZeroVector;Held.Yaw=Goal;Held.Spin=0;}
    const bool Flat0=Code>=1000||Code==-2||(Code>=0&&Code<CountKinds&&IsRoad(Code))||!Tool;
    const double In=FMath::Clamp((Now-Held.Shown)/.22,0.,1.),Grow=Calm?1.:1.+2.2*FMath::Pow(In-1.,3.)+1.2*FMath::Square(In-1.);
    const double Lift=Flat0||Calm?0.:50.+FMath::Sin(Now*2.5)*6.,Away=Now-Held.Shake,No=Calm||Away>.6?0.:FMath::Sin(Away*52.)*15.*FMath::Exp(-7.*Away);
    const double Look=FMath::DegreesToRadians(Captain.LiveYaw);const V Sideways(-FMath::Sin(Look),FMath::Cos(Look),0);
    const double Fast=Held.Speed.Size2D();const FVector Axis=Fast>1.?FVector::CrossProduct(V::UpVector,Held.Speed.GetSafeNormal2D()):V::RightVector;
    const FQuat Lean(Axis,Flat0||Calm?0.:-FMath::DegreesToRadians(FMath::Min(11.,Fast*.0062))),Yaw(V::UpVector,FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Goal,Held.Yaw)));
    const V Hang=Held.At-Mid+V(0,0,Lift)+Sideways*No;
    Ghost->SetWorldTransform(FTransform(-Mid)*FTransform(Lean*Yaw,V::ZeroVector,V(FMath::Max(.05,Code==-2?1.:Grow)))*FTransform(Mid+(Code==-2?V::ZeroVector:Hang)));
    Ground->SetWorldTransform(FTransform(-Mid)*FTransform(Yaw)*FTransform(Mid+V(Held.At.X-Mid.X,Held.At.Y-Mid.Y,Held.At.Z-Mid.Z)));
    const bool Red=Tool&&!Good&&!Mine;Ghost->SetMeshSectionVisible(1,Red);Ghost->SetVisibility(!Mine);Ground->SetVisibility(true);
    Stain->SetScalarParameterValue(TEXT("Opacity"),Code==-2?float(.58+(Calm?0.:.12*FMath::Sin(Now*5.))):.42f);Stain->SetScalarParameterValue(TEXT("Ambient"),1.05f);
    Held.Red=FMath::Lerp(Held.Red,Red?1.:0.,Calm?1.:FMath::Min(1.,Dt*16.));
    const FLinearColor Tint=RGB(Code>=1000?ZoneTints[FMath::Clamp(Code-1000,0,4)]:C(0x12b5a6));
    Plate->SetVectorParameterValue(TEXT("Good"),Tint);Plate->SetScalarParameterValue(TEXT("Bad"),float(Held.Red));
    Plate->SetScalarParameterValue(TEXT("Arrow"),Code>=0&&Code<CountKinds&&!IsRoad(Code)&&!Mine?1.f:0.f);Plate->SetScalarParameterValue(TEXT("Amount"),float((Mine?.35:1.)*In));
    Plate->SetScalarParameterValue(TEXT("Breath"),Calm?0.f:Picked?1.f:.35f);
}
