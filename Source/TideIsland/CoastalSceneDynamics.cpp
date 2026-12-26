#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "IslandBuildKit.h"
#include "IslandAvatar.h"
#include "IslandAmbientArt.h"
#include "IslandFlora.h"
#include "IslandFx.h"
#include "IslandHarbour.h"
#include "IslandLines.h"
#include "IslandRoads.h"
#include "IslandTraffic.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Tide;
using namespace Tide::Clay;

void ACoastalScene::Animate(AIslandCaptain& Captain,float Delta)
{
    WorldTime+=Delta;PeopleTick+=Delta;
    if(Flora)Flora->Breathe(Captain,Delta);
    const double Phase=FMath::Fmod(Captain.Game.S.Minute+Captain.ClockDelta+(Captain.Game.S.Day-1)*49.,720.);
    const double TargetWater=-2.-10.*FMath::Cos((Phase-525.)*(2.*PI/720.))+Fx::SeaRise(Captain.Game,Captain.Game.S.Minute+Captain.ClockDelta);
    WaterHeight=FMath::Lerp(WaterHeight,TargetWater,1.-FMath::Exp(-Delta*1.8));
    OceanLayer->SetWorldLocation(V(0,0,WaterHeight));
    if(Soil)Soil->SetScalarParameterValue(TEXT("Level"),float(WaterHeight));
    if(CloudLayer)CloudLayer->SetWorldLocation(FVector(FMath::Sin(WorldTime*.008)*420.,0,FMath::Sin(WorldTime*.003)*28.));
    PlayerLayer->SetWorldLocationAndRotation(WorldAt(Captain.Game.S.Local,Captain.Game.S.Player,8),FRotator(0,Captain.Heading,0));
    if(Traffic)Traffic->Move(Captain,Delta,WorldTime);      // first: whoever rides along stands in the same crowd
    if(Lines)Lines->Move(Captain,Delta,WorldTime);
    if(Harbour)Harbour->Bathe(Captain,WorldTime);
    if(Fx)Fx->Troupe(Captain,WorldTime);
    AnimatePeople(Captain,FMath::Min(.1f,Delta));
    if(Fx)Fx->Tick(Captain,Delta);      // after the people: gulls and flashes look for them where they are drawn now
    if(PeopleTick<1./30.)return;
    PeopleTick=0;
    auto& G=Captain.Game;auto& S=G.S;
    // Machines that turn. A whole town of them seen from high above takes long, and nobody can tell then whether it is done thirty or twelve times a second.
    const double Began=FPlatformTime::Seconds();
    if(LifeAt<0||Began-LifeAt>=FMath::Clamp(LifeCost*.0125,1./31.,.1))
    {
        Batch Life;Life.Deform=true;Life.SeasonId=Season;Life.Reserve(24000);Life.Set(V::ZeroVector);
        if(GTideFx&32)AddLife(Captain,Life,WorldTime);
        Life.Bake(MotionLayer,Base,0,true);LifeAt=Began;const double Took=(FPlatformTime::Seconds()-Began)*1000.;LifeCost=FMath::Lerp(LifeCost,Took,.3);
        if(Fx)Fx->Cost(5,Took);
    }
    if(Fx)Fx->Shed();
    AnimateLamps(Captain);
    if(Streets)Streets->Glow(Nightfall());
    if(Harbour)Harbour->Move(Captain,WorldTime);
    Batch Features;Features.Deform=true;Features.SeasonId=Season;
    for(auto* Module:Modules()){Features.Set(V::ZeroVector);Features.Surf=ESurf::Paint;Features.Sway=0;Module->Animate(Captain,Features,WorldTime);}
    Features.Bake(FeatureMotion,Base,0,true);
}

void ACoastalScene::Preview(AIslandCaptain& Captain,double Dt)
{
    if(Fx)Fx->Plan(Captain,Dt);
    if(!Captain.Designing())
    {
        if(GridOn){CursorLayer->ClearMeshSection(0);GridLayer->ClearAllMeshSections();GridOn=false;PlanningGridKey=MAX_uint32;}
        Batch Cursor;Cursor.Set(V::ZeroVector);Cursor.Reserve(400);
        if(Captain.Page==EPage::Play&&Captain.MouseOK&&Captain.Hover.P!=FIntPoint(-99,-99))
        {
            const auto& Hover=Captain.Hover;
            const bool Target=Hover.Person||Hover.Node>=0||Hover.Place;
            if(Target)
            {
                P At=Pt(Hover.P);
                if(const auto* Resident=Captain.Game.Here().Person(Hover.Person))At=Resident->Position;
                Cursor.Ring(WorldAt(Island,At,3),Hover.Person?69.:143.,3.5,0xc8e2b0,40,0,2*PI);
            }
        }
        if(Captain.Page==EPage::Play&&Captain.Moving&&!Captain.Route.IsEmpty())
        {
            const auto End=Captain.Route.Last();
            const V At=WorldAt(Island,Pt(End),3);
            Cursor.Ring(At,39+FMath::Sin(WorldTime*4)*4,3,0xffd783,28);
            for(int I=0;I<Captain.Route.Num();I+=2)Cursor.Disk(WorldAt(Island,Pt(Captain.Route[I]),2),5,0xdfe4bf,8);
        }
        Cursor.Bake(CursorLayer,Glow,0,false);
        return;
    }
    GridOn=true;FIntPoint Cell=Captain.Hover.P;if(!FMap::Inside(Cell))return;
    const FIntPoint CenterTile=Tide::Cell(Captain.Offset);
    const uint32 GridKey=HashCombine(uint32(FMap::Id(CenterTile)),uint32(Captain.Game.Revision*131+Captain.Zone*17+int(Captain.Remove)));
    if(GridKey!=PlanningGridKey)
    {
        PlanningGridKey=GridKey;
        Batch Boxes;Boxes.Set(V::ZeroVector);Boxes.Reserve(24000);
        const C ZoneColors[]={0x99bfa0,0x8bcdb4,0xd2cf78,0x92c4d0,0xebbc8d};
        for(int X=-7;X<=7;X++)for(int Y=-7;Y<=7;Y++)
        {
            const FIntPoint Tile=CenterTile+FIntPoint(X,Y);
            if(!FMap::Inside(Tile)||Coast(Island,Pt(Tile))<.7)continue;
            const auto* Existing=Captain.Game.Here().At(Tile);
            const int Zone=Captain.Game.Here().Zone(Tile);
            const C Color=Existing?0x7f9e8d:ZoneColors[FMath::Clamp(Zone,0,4)];
            const P Q=Pt(Tile);
            const P A=Q+P(-.48,-.48),B=Q+P(.48,-.48),D=Q+P(.48,.48),E=Q+P(-.48,.48);
            for(const auto& Edge:TArray<TPair<P,P>>{{A,B},{B,D},{D,E},{E,A}})
                Boxes.Tube(WorldAt(Island,Edge.Key,2.6),WorldAt(Island,Edge.Value,2.6),.85,.85,Color,3,false);
            if(Zone&&!Existing)
            {
                Boxes.Quad(WorldAt(Island,A,1.8),WorldAt(Island,B,1.8),WorldAt(Island,D,1.8),WorldAt(Island,E,1.8),ZoneColors[FMath::Clamp(Zone,0,4)]);
            }
        }
        Boxes.Bake(GridLayer,Glass,0,false);
    }
    Batch Mark;Mark.Set(V::ZeroVector);Mark.Reserve(900);
    if(!Captain.Planning())
    {
        // Nothing in hand: a frame around the building under the pointer. The one that was picked has its own, in IslandFxPlan.cpp.
        auto Frame=[&](const FTIPlace& B,C Paint,double Thick)
        {
            const V M=LotRoot(Island,B).GetLocation()+V(0,0,22);const P Half=(B.Turn&1?P(HalfOf(B.Kind).Y,HalfOf(B.Kind).X):HalfOf(B.Kind))*Unit+P(12,12);
            for(int I=0;I<4;++I)for(double Side:{-1.,1.})
            {
                const V Dir(Cardinal[I].X,Cardinal[I].Y,0),Way(-Dir.Y,Dir.X,0);const bool Along=FMath::Abs(Dir.X)>.5;
                Mark.Box(M+Dir*(Along?Half.X:Half.Y)+Way*Side*((Along?Half.Y:Half.X)-62.),Along?V(Thick,124,9):V(124,Thick,9),Paint);
            }
        };
        const auto& Land=Captain.Game.Here();
        if(const auto* B=Land.At(Cell);B&&B->Id!=Captain.Chosen&&Captain.MouseOK)Frame(*B,0xffffff,9);
    }
    Mark.Bake(CursorLayer,Glow,0,false);
}
