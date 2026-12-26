#pragma once
#include "IslandBuildProps.h"

// One function per kind. Pattern: ground, walls, roofs, then "if(!S.Done())return;", then everything that is only there once it is open.
namespace Tide::Clay::Kit
{
// Shared compositions.
void Terrace(FSite& S,V Lo,V Hi,int Rails,C Rail,int Sets,C K,C K2);                    // roof deck: Rails is a bit per ESide, Sets of tables with parasols
void Storey(FSite& S,V Lo,V Hi,EWall Skin,C Wall,EHole Kind,int Across,double Sill,double High);   // upper floor with windows on all sides
FFace InnerWall(V Lo,V Hi,int Dir);                                                       // wall of a room seen from inside

// Shops: IslandBuildings_Shops.cpp
void ConvenienceStore(FSite& S);void TeaShop(FSite& S);void BakeryShop(FSite& S);void CoffeeShop(FSite& S);
void SeafoodDiner(FSite& S);void GiftStore(FSite& S);void GrillStand(FSite& S);
// Homes: IslandBuildings_Homes.cpp
void SmallHouse(FSite& S);void ApartmentBlock(FSite& S);
void Balcony(FSite& S,double Half,double D,double Fin,int Kind,C Panel0,C Rail,C Side0,C Side1);   // slab, railing (0 bars, 1 panels, 2 glass) and screens Fin high. Frame at its outer edge, the wall at X=D
void Clipped(Batch& M,V A,V B,double High,double Thick,int Seed,C Flower=0);           // clipped hedge with leaves on it, costs about 7 vertices a centimetre

// Lodging and fun: IslandBuildings_Leisure.cpp
void GuestHouse(FSite& S);void SeaViewHotel(FSite& S);void OceanPark(FSite& S);void OceanLife(FSite& S,double Time);void BathingBeach(FSite& S);void Campsite(FSite& S);void SurfClub(FSite& S);void StarCinema(FSite& S);void BigWheel(FSite& S);
// Works: IslandBuildings_Works.cpp
void StorageShed(FSite& S);void FlourMill(FSite& S);void CheeseStudio(FSite& S);void ClothStudio(FSite& S);void WoodStudio(FSite& S);void SeafoodPlant(FSite& S);
// Farms: IslandBuildings_Farms.cpp
void CropFarm(FSite& S);void HenHouse(FSite& S);void DairyBarn(FSite& S);void BerryFarm(FSite& S);void BeeYard(FSite& S);void GlassHouse(FSite& S);void PlayCorner(FSite& S);
// Civic: IslandBuildings_Civic.cpp
void BrightSchool(FSite& S);void HealthClinic(FSite& S);void TownOffice(FSite& S);void PublicToilet(FSite& S);void VendingCorner(FSite& S);void BikeDock(FSite& S);void PhotoSpot(FSite& S);void DuckPond(FSite& S);void BallCourtLot(FSite& S);void MusicFountain(FSite& S);void RailFence(FSite& S);
// Utilities: IslandBuildings_Utility.cpp
void WaterStation(FSite& S);void SortingDepot(FSite& S);void WindTurbine(FSite& S);void SolarField(FSite& S);void SignalMast(FSite& S);void ParcelPoint(FSite& S);
// Waterfront: IslandBuildings_Port.cpp
void FishingDock(FSite& S);void SeaWalk(FSite& S);void Lighthouse(FSite& S);void FerryTerminal(FSite& S);
// Airport, ports, shipyard, launch pad: IslandBuildings_Transport.cpp
void IntlAirport(FSite& S);void RadarTower(FSite& S);void FreightPort(FSite& S);void ContainerYard(FSite& S);void LinerPier(FSite& S);void DockYard(FSite& S);void CoastGuard(FSite& S);void CableLanding(FSite& S);void RocketSite(FSite& S);void FuelStop(FSite& S);void TransportMoving(FSite& S,double Time);
// Homes, trade and fun of the nation: IslandBuildings_City.cpp
void ResidenceTower(FSite& S);void SocialHousing(FSite& S);void BeachVilla(FSite& S);void CoveredMarket(FSite& S);void ShoppingMall(FSite& S);void GoldCasino(FSite& S);void WaterBungalow(FSite& S);void DiveCentre(FSite& S);
// Plantations: IslandBuildings_Fields.cpp
void PalmGrove(FSite& S);void VanillaShade(FSite& S);void PearlRafts(FSite& S);void CaneRows(FSite& S);
// Industry, heavy power and water: IslandBuildings_Industry.cpp
void SugarWorks(FSite& S);void CoconutPress(FSite& S);void TinFactory(FSite& S);void BottlePlant(FSite& S);void CementPlant(FSite& S);void PhosphatePit(FSite& S);
void DieselStation(FSite& S);void DesalPlant(FSite& S);void SewagePlant(FSite& S);void DataHall(FSite& S);
// Stands in for whatever has no building of its own yet: IslandBuildings_Nation.cpp
void PlainBlock(FSite& S);
// The state: IslandBuildings_State.cpp, _StateTown.cpp and _StateOpen.cpp, what they share is in IslandBuildState.h
void ParliamentHouse(FSite& S);void WardHospital(FSite& S);void CollegeCampus(FSite& S);void StadiumBowl(FSite& S);void PoliceStation(FSite& S);void FireStation(FSite& S);void StampOffice(FSite& S);void TvStudio(FSite& S);void CanoeMuseum(FSite& S);
void GatherHall(FSite& S);void CoinBank(FSite& S);void EmbassyVilla(FSite& S);void PiggyBank(FSite& S);void GlassOffices(FSite& S);void TownStatue(FSite& S);void TallFlag(FSite& S);void SeaWallPath(FSite& S);void MangroveClump(FSite& S);void LandfillWork(FSite& S);
void StateMoving(FSite& S,double Time);void StateTownMoving(FSite& S,double Time);void StateOpenMoving(FSite& S,double Time);
// The pitch of a stadium in world space: four corners, short side first (X), at the height of the grass. Try lines lie 66 inside its ends along Y.
void PitchCorners(const FTIPlace& Place,int Island,V Corner[4]);
// Joint projects: IslandCommunityArt.cpp
void WaitingHall(FSite& S);void CommunityHouse(FSite& S);void SharedKitchen(FSite& S);void SmartWater(FSite& S);void ColdStore(FSite& S);void ShoreWalk(FSite& S);void LandmarkMoving(FSite& S,double Time);
// Parts several of them share.
constexpr C Hazard=0xffc53d;
void Bay(FSite& S,double Y,double Wide,double X0,double X1);                // painted loading bay with bumpers at the door
void DoorLamp(FSite& S,const FFace& F,double A,double Z,C K=Ink);
void Plinth(FSite& S,V Mid,double Deep,double Wide,C K);                    // low lit base for a roof sign
void Flush(Batch& M,const FFace& F,double A,double Z,double W,double H,C Frame,int Panes=1);   // light window that sits on the wall, for towers with a hundred of them. A: its middle
void Column(Batch& M,V Foot,double High,double R,C K,int Seg=8);
void Stilts(FSite& S,std::initializer_list<P> At,double R,C K);             // piles from the deck at Z=0 down into the sea bed
// Turning and running parts, redrawn every tick into the motion mesh. Keep them small.
void WheelMoving(Batch& M,int Level,double Time);void WorksMoving(FSite& S,double Time);void FarmsMoving(FSite& S,double Time);void CivicMoving(FSite& S,double Time);void UtilityMoving(FSite& S,double Time);void PortMoving(FSite& S,double Time);
void CityMoving(FSite& S,double Time);void FieldsMoving(FSite& S,double Time);void IndustryMoving(FSite& S,double Time);
}
