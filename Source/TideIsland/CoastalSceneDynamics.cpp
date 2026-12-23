#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
using namespace Tide;
using namespace Tide::Clay;
void ACoastalScene::Animate(AIslandCaptain& Captain,float Delta)
{
    PeopleTick+=Delta;WorldTime+=Delta;if(PeopleTick<.14)return;PeopleTick=0;
    if(CloudLayer)
    {
        const float Drift=FMath::Sin(WorldTime*.008f)*420.f;
        CloudLayer->SetWorldLocation(FVector(Drift,0,FMath::Sin(WorldTime*.003f)*28.f));
    }
    Batch Hero;Hero.SeasonId=Season;Hero.TileSeed=Captain.Game.S.Seed;Hero.Reserve(500);
    Hero.Person(WorldAt(Captain.Game.S.Local,Captain.Game.S.Player,8),Captain.Heading,Captain.Gait,Captain.Moving?1.:.12,Captain.Game.S.Color,Captain.Game.S.Hair,Captain.Game.S.Hat,Captain.Game.S.Hair,25,true,Captain.Moving?1.:0.);
    Hero.Bake(PlayerLayer,Base,0,true);
    if(LastState!=Captain.Game.S.Minute/30||LastPlan!=Captain.Rotate)
    {
        LastState=Captain.Game.S.Minute/30;LastPlan=Captain.Rotate;
        Batch Birds;Birds.Set(FVector::ZeroVector);Birds.Reserve(400);
        int Count=Captain.Game.S.Weather==Sunny?5:3;
        for(int i=0;i<Count;i++)
        {
            double A=WorldTime*.11+i*2*PI/Count;
            FVector At=WorldAt(Island,FVector2D(13+3*FMath::Cos(A),8+3*FMath::Sin(A)),255+15*FMath::Sin(A*2));
            Birds.Tube(At,At+FVector(14,0,1),1.5,0,Chalk,5,false);
            Birds.Tube(At,At+FVector(-12,0,0),1.5,0,Chalk,5,false);
        }
        Birds.Bake(MotionLayer,Base,0,false);
    }
}
void ACoastalScene::Preview(AIslandCaptain& Captain)
{
    if(!Captain.Planning())
    {if(GridOn){GlassLayer->ClearMeshSection(0);CursorLayer->ClearMeshSection(0);GridOn=false;}return;}
    GridOn=true;FIntPoint Cell=Captain.Hover.P;if(!FMap::Inside(Cell))return;
    Batch Ghost;Ghost.Set(FVector::ZeroVector);Ghost.Reserve(200);auto Q=Captain.Game.Quote(Captain.BuildCode(),Cell);
    C Tint=Q.Valid()?0x58b999:0xdb5e4b;V Center=WorldAt(Captain.Game.S.Local,Pt(Cell),10);
    Ghost.Box(Center,V(486,486,9),Tint);
    if(Captain.BuildCode()>=0&&Q.Valid())
    {
        FTIPlace Fake;Fake.Kind=Captain.Plan;Fake.Cell=Cell;Fake.Style=Captain.Style;Fake.Level=1;Fake.Turn=Captain.Rotate;
        Ghost.Build(Fake,Captain.Game.S.Local,0);
    }
    Ghost.Bake(GlassLayer,Glass,0,false);
}
void ACoastalScene::AddLife(AIslandCaptain&,Tide::Clay::Batch&,double){}
