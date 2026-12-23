#include "CoastalScene.h"
#include "IslandClay.h"
using namespace Tide;
using namespace Tide::Clay;

void ACoastalScene::RefreshMeadow(const Tide::FSim& Sim)
{
    uint32 Key=HashCombine(uint32(Sim.S.Local*77+Sim.S.Season()),uint32(Sim.S.WeatherSeed));
    const auto& Land=Sim.Here();
    for(const auto& Site:Land.Places)
        Key=HashCombine(Key,uint32(Site.Kind*727+FMap::Id(Site.Cell)*9349));
    if(Key==DecorationKey)return;
    DecorationKey=Key;
    Batch Scenery;Scenery.SeasonId=Season;Scenery.Detail=0;
    Scenery.Set(V::ZeroVector);Scenery.Reserve(225000);
    FRandomStream R(9357+Island*17);
    const C Greens[]={0x91bf5e,0x7fb953,0xb9b457,0xc7d3c3};
    const C Turf=Greens[Season];
    for(int I=0;I<20500;I++)
    {
        P Q(R.FRandRange(-10.f,26.f),R.FRandRange(-21.f,21.f));
        const double Distance=Coast(Island,Q);
        if(Distance<.21)continue;
        const P InCell=Q-Pt(Cell(Q));
        const auto* Place=Land.At(Cell(Q));
        if(Place)
        {
            const double Margin=IsRoad(Place->Kind)?.31:.47;
            if(FMath::Max(FMath::Abs(InCell.X),FMath::Abs(InCell.Y))<Margin)continue;
            if(Place->Kind==Garden||Place->Kind==Orchard||Place->Kind==Grove||Place->Kind==Park)continue;
        }
        V At=WorldAt(Island,Q,1.2);
        if(Distance<1.34)
        {
            if(I%4==0)Scenery.Oval(At,{13.,9.,4.},I%2?0xe6d4ad:0xcaa58c,6,3);
            else if(I%11==0)Scenery.Stone(At,.15+.03*(I%4),I%9);
            if(Distance>.8&&I%7==0)Scenery.Grass(At,.55,I%7);
        }
        else if(Season!=3)
        {
            const double Meadow=FMath::PerlinNoise2D(Q*.75);
            bool NearRoad=false;
            for(const auto& D:Cardinal)if(const auto* Adjacent=Land.At(Cell(Q)+D))if(IsRoad(Adjacent->Kind)){NearRoad=true;break;}
            if(Meadow>.09&&I%11==0)
                Scenery.Flowers(At,R.FRandRange(.62f,1.06f),I%4==0?0xf4df9d:I%4==1?0xe8e7ce:I%4==2?0xd99b8a:0xc0b3bf,I%11);
            else if(I%2==0||Meadow>.08)
                Scenery.Grass(At,(NearRoad?R.FRandRange(.51f,.92f):R.FRandRange(.92f,1.58f)),I%9);
            else if(I%7==0)
            {
                C K=Shade(Turf,.91+R.FRand()*.13);
                Scenery.Tri(At+V(-15,9,0),At+V(5,-18,0),At+V(17,7,0),K);
            }
        }
        else if(I%5==0)Scenery.Grass(At,.42,I%7);
    }
    Scenery.Detail=1;
    for(const auto& Site:Land.Places)if(Site.Ready()&&(IsHome(Site.Kind)||Site.Kind==Market||Site.Kind==Clinic||Site.Kind==Inn))
    {
        const FRotator Rotation(0,Site.Turn*90.,0);
        auto Position=[&](V Local){return Pt(Site.Cell)+P(Rotation.RotateVector(Local))/Unit;};
        const auto FrontCell=Cell(Position({-500,0,0}));
        if(const auto* Front=Land.At(FrontCell);Front&&IsRoad(Front->Kind))
        {
            for(int J=0;J<5;J++)
            {
                const P Tile=Position({-183.-J*24.,(J%2?1.:-1.)*7.,0});
                Scenery.Set(WorldAt(Island,Tile,2.));
                Scenery.Oval({0,0,0},{17.+J%2*2.,22.,3.},J%2?0xc9bd9f:0xd8ceb0,8,4,.06);
            }
        }
        Scenery.Set(V::ZeroVector);
        for(int J=0;J<3;J++)
        {
            P Tile=Position({203.-J*65,217.,0});
            if(Coast(Island,Tile)<1.8)continue;
            V At=WorldAt(Island,Tile,0);
            Scenery.Oval(At+V(0,0,11),{29,24,18},Shade(Island==2?0x547d63:0x709149,.93+J*.04),9,5,.09);
            if(J==1)Scenery.Flowers(At+V(0,0,19),.64,Season==2?0xe8c886:0xeecbb5,Site.Id);
        }
    }
    Scenery.Set(V::ZeroVector);Scenery.Detail=0;
    for(const auto& Node:Land.Nodes)if(Node.Kind==Tree)
    {
        for(int J=0;J<7;J++)
        {
            const double A=J*2.39996+Node.Variant;
            const P Tile=Pt(Node.Cell)+P(FMath::Cos(A),FMath::Sin(A))*(.18+.027*J);
            const V At=WorldAt(Island,Tile,1.7);
            if(J%2==0)Scenery.Grass(At,.72+.09*J,Node.Variant+J);
            else
            {
                const C Color=Season==2?J%3?0xc19754:0xb8753e:Season==3?0xc8d2ba:0x85965b;
                Scenery.Oval(At,{12.+J%3*2,7.,1.7},Color,6,3,.11);
            }
        }
    }
    // A few irregular offshore groups give the coastline depth without surrounding it in a repeated ring.
    const V Islets[]={{-12800,-11900,-90},{21800,-12500,-105},{24500,10500,-112},{16000,17200,-96},{-11200,13800,-120},{-6500,-19000,-115}};
    for(int I=0;I<UE_ARRAY_COUNT(Islets);I++)
    {
        Scenery.Set(Islets[I],I*73.+19.);
        const double Size=.66+(I%3)*.23;
        Scenery.Local(V::ZeroVector,FRotator::ZeroRotator,Size);
        Scenery.Oval({0,0,-113},{980.+I%2*200.,660.+I%3*75.,206},0xe0c698,15,7,.17);
        Scenery.Oval({16,-32,5},{760.+I%3*40,526,192},Island==1?0x9ca36d:0x709b75,14,7,.14);
        Scenery.Stone({252,63,111},3.1+I%3*.25,I);
        Scenery.Stone({-354,-176,45},2.3,I+3);
        if(I!=4)
        {
            Scenery.TreeModel({-136,101,137},.93,I==1?5:1,I);
            Scenery.TreeModel({-313,-91,94},.76,I==1?5:0,I+2);
        }
        for(int J=0;J<8;J++)Scenery.Grass({FMath::Sin(J*2.4)*421,FMath::Cos(J*1.7)*269,155},1.8,J);
    }
    Scenery.Bake(MeadowLayer,Base,0,true);
}
