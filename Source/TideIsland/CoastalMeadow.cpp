#include "CoastalScene.h"
#include "HarborFishing.h"
#include "IslandClay.h"
#include "IslandFlora.h"
#include "IslandAmbientArt.h"
#include "IslandCommunityArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TideIsland.h"
using namespace Tide;
using namespace Tide::Clay;

// Plants, rocks and ground cover are instanced by UIslandFlora (IslandFlora.cpp).
// What is left here are one-off meshes: keepsakes and the few natural sites that are not plants. Small islands: IslandHarbour.cpp.
void ACoastalScene::RefreshMeadow(const Tide::FSim& Sim)
{
    if(!Flora)Flora=UIslandFlora::Start(*this);
    if(DecorationKey==MAX_uint32){Flora->Clear();Flora->ReadGround(GroundLayer);}
    Flora->Refresh(Sim);
    uint32 Key=HashCombine(uint32(Sim.S.Local*77+Sim.S.Season()),uint32(Sim.S.WeatherSeed));
    const auto& Land=Sim.Here();
    for(const auto& Site:Land.Places)
        Key=HashCombine(Key,uint32(Site.Kind*727+FMap::Id(Site.Cell)*9349));
    for(const auto& Resident:Land.People)Key=HashCombine(Key,uint32((Resident.StoryArc+1)*31+Resident.StoryStage));
    if(Key==DecorationKey)return;
    DecorationKey=Key;
    Batch Scenery;Scenery.SeasonId=Season;Scenery.Detail=0;
    Scenery.Set(V::ZeroVector);Scenery.Reserve(40000);
    CommunityKeepsakes(Scenery,Sim);
    Scenery.Bake(MeadowLayer,Base,0,true);
}
void ACoastalScene::RefreshWild(const Tide::FSim& Sim)
{
    const auto& L=Sim.Here();
    Tide::Flora::FSprig Plant;
    uint32 Key=HashCombine(uint32(Island*7+Season+1),uint32(Sim.Low()));
    for(const auto& N:L.Nodes)if(!Tide::Flora::NodeSprig(N,Island,Season,Sim.S.Day,Plant))Key=HashCombine(Key,uint32(FMap::Id(N.Cell)*8+(N.Kind==Tide::Pool&&Harbor::SignAway(N.Cell))*4+(N.RestUntil>Sim.S.Day)*2+N.Found));
    for(const auto& Project:Sim.S.CommunityProjects)Key=HashCombine(Key,uint32(Project.Id*4096+Project.Stage*512+Project.Funded*256+Project.HoursRemaining));
    if(Key==this->Flora->Others)return;
    this->Flora->Others=Key;
    Batch Wild;Wild.SeasonId=Season;Wild.Reserve(60000);
    for(const auto& N:L.Nodes)
    {
        bool Landmark=N.Kind==Tide::Pool&&Harbor::SignAway(N.Cell); // somebody fishes there, the sign would be in the picture
        if(N.Kind==Vista)for(const auto& Project:Sim.S.CommunityProjects)
        {
            const auto* Definition=CommunityProjectDefinition(Project.Id);
            if(Definition&&Definition->Island==Island&&Definition->VistaVariant==N.Variant&&(Project.Stage>0||Project.Funded))
            {
                Landmark=true;break; // RefreshTown draws it with the buildings
            }
        }
        if(!Landmark&&!Tide::Flora::NodeSprig(N,Island,Season,Sim.S.Day,Plant))Wild.Object(N,Island,Sim.S.Day,Sim.Low());
    }
    Wild.Bake(WildLayer,Base);
}
