#include "IslandBuildings.h"
#include "IslandSim.h"

namespace Tide::Clay::Kit
{
FFace InnerWall(V Lo,V Hi,int Dir)
{
    // The face of the opposite outer side, moved onto this wall.
    FFace F;
    switch(Dir)
    {
    case Back:F=SideOf(V(Hi.X,Lo.Y,Lo.Z),V(Hi.X+1,Hi.Y,Hi.Z),Front);break;
    case Front:F=SideOf(V(Lo.X-1,Lo.Y,Lo.Z),V(Lo.X,Hi.Y,Hi.Z),Back);break;
    case Left:F=SideOf(V(Lo.X,Lo.Y-1,Lo.Z),V(Hi.X,Lo.Y,Hi.Z),Right);break;
    default:F=SideOf(V(Lo.X,Hi.Y,Lo.Z),V(Hi.X,Hi.Y+1,Hi.Z),Left);break;
    }
    return F;
}
void Terrace(FSite& S,V Lo,V Hi,int Rails,C Rail,int Sets,C K,C K2)
{
    if(!S.Done())return;Batch& M=S.M;Deck(S,Lo,V(Hi.X,Hi.Y,Lo.Z+5),Decking,(Hi.Y-Lo.Y)>(Hi.X-Lo.X));const double Z=Lo.Z+5;
    const V Q[4]={V(Lo.X+3,Lo.Y+3,Z),V(Hi.X-3,Lo.Y+3,Z),V(Hi.X-3,Hi.Y-3,Z),V(Lo.X+3,Hi.Y-3,Z)};
    auto Run=[&](int A,int B){Railing(M,Q[A],Q[B],54,Rail,FMath::Max(2,int((Q[A]-Q[B]).Size()/70)),0xb7dfec);};
    if(Rails>>Front&1)Run(3,0);if(Rails>>Back&1)Run(1,2);if(Rails>>Left&1)Run(0,1);if(Rails>>Right&1)Run(2,3);
    const bool Wide=(Hi.Y-Lo.Y)>(Hi.X-Lo.X);
    for(int I=0;I<Sets;++I)
    {
        const double T=(I+.5)/Sets;const V At=Wide?V((Lo.X+Hi.X)*.5,FMath::Lerp(Lo.Y+20,Hi.Y-20,T),Z):V(FMath::Lerp(Lo.X+20,Hi.X-20,T),(Lo.Y+Hi.Y)*.5,Z);
        // Chairs line up with the long side, so none ends up outside the railing.
        const FSpot Snug(M,At,Wide?90+I*14-7:I*14-7,.86);TableSet(M,V::ZeroVector,0,White,I%2?K:K2,2);if(I%2==0||Sets<3)Parasol(M,V(4,6,0),64,166,K,K2);
    }
}
void Storey(FSite& S,V Lo,V Hi,EWall Skin,C Wall,EHole Kind,int Across,double Sill,double High)
{
    FMass Q(Lo,Hi,Skin,Wall,S.Look.Frame);const double WY=(Hi.Y-Lo.Y)/Across;
    for(int I=0;I<Across;++I)Q.Holes[Front].Add({Lo.Y+WY*(I+.5),Sill,WY*(Kind==EHole::Slide?.78:.62),High,Kind});
    const int Deep=FMath::Max(1,int((Hi.X-Lo.X)/105));const double WX=(Hi.X-Lo.X)/Deep;
    for(int Dir:{Left,Right})for(int I=0;I<Deep;++I)Q.Holes[Dir].Add({Lo.X+WX*(I+.5),FMath::Max(Sill,46.),FMath::Min(70.,WX*.56),FMath::Min(High,68.),EHole::Window});
    for(int I=0;I<FMath::Max(1,Across-1);++I)Q.Holes[Back].Add({FMath::Lerp(Lo.Y,Hi.Y,(I+.5)/FMath::Max(1,Across-1)),52,62,58,EHole::Window});
    Raise(S,Q);
    // Wall lights between the windows keep the upper floor readable at night.
    if(S.Trace)for(int I=1;I<Across;++I){const FFace F=SideOf(Lo,Hi,Front);Sconce(S,F,F.Map(Lo.Y+WY*I),(Hi.Z-Lo.Z)*.56,S.Look.Frame);}
}

void Bay(FSite& S,double Y,double Wide,double X0,double X1)
{
    // Painted loading bay with striped bumpers at the door.
    for(double E:{-.5,.5})Marks(S,V(X0,Y+E*Wide,0),V(X1,Y+E*Wide,0),6,LineYellow);Marks(S,V(X0,Y-Wide*.5,0),V(X0,Y+Wide*.5,0),6,LineYellow);
    if(!S.Done())return;const FSkin Shell(S.M,ESurf::Plastic);for(double E:{-.5,.5}){const V Q=S.Floor(X1+4,Y+E*(Wide+4),4);for(int I=0;I<4;++I)Lathe(S.M,Q+V(0,0,I*13),{{7,0,I%2?Ink:Hazard},{7,13,I%2?Ink:Hazard}},8);Ball(S.M,Q+V(0,0,52),V(7,7,3),Hazard,8,4);}
}
void DoorLamp(FSite& S,const FFace& F,double A,double Z,C K)
{
    if(!S.Done())return;Batch& M=S.M;const FSkin Shell(M,ESurf::Plastic);Pipe(M,{F.At(A,Z,1),F.At(A,Z+10,9),F.At(A,Z+9,20),F.At(A,Z+2,25)},1.8,K,5);Lathe(M,F.At(A,Z-9,25),{{12,0,K},{4,10,K},{0,12,K}},10);const FSkin Shine(M,ESurf::Glow);Spark(M,F.At(A,Z-9,25),6,LampWarm);
}
// Roof signs stand on a low lit plinth.
void Plinth(FSite& S,V Mid,double Deep,double Wide,C K)
{
    const FSkin Shell(S.M,ESurf::Plastic);RoundBox(S.M,Mid-V(Deep*.5,Wide*.5,0),Mid+V(Deep*.5,Wide*.5,14),10,3,K,Shade(K,1.05));const FSkin Shine(S.M,ESurf::Glow);Loop(S.M,Mid-V(Deep*.5,Wide*.5,-3),Mid+V(Deep*.5,Wide*.5,7),10,1.2,1,LampWarm,LampWarm);
}

// ---------------------------------------------------------------- every kind by its plain index

static void ClosedSign(FSite& S)
{
    // Two posts and a striped bar across the front.
    Batch& M=S.M;const FSkin Shell(M,ESurf::Plastic);
    for(double Y:{-96.,96.})Lathe(M,S.Floor(-228,Y),{{0,0,Ink},{16,0,Ink},{15,5,Ink},{4,7,White},{4,62,White},{0,64,White}},8);
    for(int I=0;I<8;++I)Soft(M,S.Floor(-228,-84+I*24.,52),{6,24,13},I%2?White:Coral,FRotator::ZeroRotator,1.4);
}
static void Groundworks(FSite& S)
{
    // Streets, beds and fields while they are laid out: tape, cones, a heap of soil, a wheelbarrow, slabs on a pallet.
    Batch& M=S.M;const double Y=S.Side;Pad(S,-238,238,-238,238,0xa58560,ESurf::Soil,16);const P Pegs[]={{-206,-206},{0,-214},{206,-206},{214,0},{206,206},{0,214},{-206,206},{-214,0}};
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<8;++I){const V A=S.Floor(Pegs[I].X,Pegs[I].Y,0),B=S.Floor(Pegs[(I+1)%8].X,Pegs[(I+1)%8].Y,0);Rod(M,A,A+V(0,0,58),2.6,White,5);for(int J=0;J<8;++J){const V P0=FMath::Lerp(A,B,J/8.)+V(0,0,52-FMath::Sin(J/8.*PI)*6),P1=FMath::Lerp(A,B,(J+1)/8.)+V(0,0,52-FMath::Sin((J+1)/8.*PI)*6);Flap(M,P0,P1,P1-V(0,0,7),P0-V(0,0,7),J%2?C(White):C(Coral),.06,.06);}}
     for(int I=0;I<4;++I){const V Q=S.Floor(-120+I*74,-Y*(120-I%2*30),4);Soft(M,Q,{26,26,4},Coral,FRotator::ZeroRotator,1.4);Lathe(M,Q,{{10,2,Coral},{7.4,12,Coral},{7.4,12,White},{5.4,22,White},{5.4,22,Coral},{2.6,34,Coral},{0,35,Coral}},10);}}
    {const FSkin Earth(M,ESurf::Soil);M.Oval(S.Floor(96,Y*110,4),V(62,54,38),0x8a6646,10,6,.12);M.Oval(S.Floor(48,Y*140,2),V(36,32,20),0x96724f,8,5,.12);}
    {const FSpot Barrow(M,S.Floor(-20,Y*96,4),200);Wheel(M,V(-46,0,11),11,6);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-34,-20,20),V(24,20,40),7,3,Teal,0x7a5a40);for(double E:{-1.,1.}){Rod(M,V(-46,E*6,12),V(62,E*18,38),2,Steel,4);Rod(M,V(16,E*16,20),V(20,E*16,0),2,Steel,4);}}
    {const V Q=S.Floor(-110,Y*20,4);Pallet(M,Q,6);const FSkin Slab0(M,ESurf::Concrete);for(int I=0;I<4;++I)Soft(M,Q+V(0,0,20+I*9),{82-I%2*6.,78,8},Vary(Paving,I,1,S.Seed,.04),FRotator(0,6+I%2*4,0),1.6);}ABoard(M,S.Floor(-204,-Y*60,4),0,Yellow,22);
}
bool Construct(FSite& S)
{
    using FDraw=void(*)(FSite&);
    static const TMap<int32,FDraw> Book={
        {Market,&ConvenienceStore},{JuiceBar,&TeaShop},{Bakery,&BakeryShop},{Cafe,&CoffeeShop},{Kitchen,&SeafoodDiner},{GiftShop,&GiftStore},{Barbecue,&GrillStand},
        {Home,&SmallHouse},{Apt,&ApartmentBlock},
        {Inn,&GuestHouse},{Hotel,&SeaViewHotel},{Museum,&OceanPark},{Beach,&BathingBeach},{Camp,&Campsite},{SurfShop,&SurfClub},{Cinema,&StarCinema},{Ferris,&BigWheel},
        {Warehouse,&StorageShed},{Mill,&FlourMill},{Creamery,&CheeseStudio},{Loom,&ClothStudio},{Workshop,&WoodStudio},{Cannery,&SeafoodPlant},
        {Farm,&CropFarm},{Coop,&HenHouse},{Ranch,&DairyBarn},{Orchard,&BerryFarm},{Hive,&BeeYard},{Greenhouse,&GlassHouse},{Park,&PlayCorner},
        {School,&BrightSchool},{Clinic,&HealthClinic},{Hall,&TownOffice},{Toilet,&PublicToilet},{Vending,&VendingCorner},{EbikeDock,&BikeDock},{PhotoSign,&PhotoSpot},{Duck,&DuckPond},{Court,&BallCourtLot},{Fountain,&MusicFountain},{Fence,&RailFence},
        {Well,&WaterStation},{Recycle,&SortingDepot},{Wind,&WindTurbine},{Solar,&SolarField},{Mast,&SignalMast},{ParcelStation,&ParcelPoint},
        {Fishery,&FishingDock},{Pier,&SeaWalk},{Beacon,&Lighthouse},{Station,&FerryTerminal},
        {Airport,&IntlAirport},{ControlTower,&RadarTower},{CargoPort,&FreightPort},{BoxYard,&ContainerYard},{CruisePier,&LinerPier},{Shipyard,&DockYard},{Patrol,&CoastGuard},{CableStation,&CableLanding},{LaunchPad,&RocketSite},{GasStation,&FuelStop},
        {Tide::Capitol,&ParliamentHouse},{Tide::Hospital,&WardHospital},{Tide::College,&CollegeCampus},{Tide::Stadium,&StadiumBowl},{Tide::Police,&PoliceStation},{Tide::FireHouse,&FireStation},{Tide::PostOffice,&StampOffice},{Tide::TvStation,&TvStudio},{Tide::NationalMuseum,&CanoeMuseum},
        {Tide::Assembly,&GatherHall},{Tide::CentralBank,&CoinBank},{Tide::Embassy,&EmbassyVilla},{Tide::BankHouse,&PiggyBank},{Tide::Offices,&GlassOffices},{Tide::Statue,&TownStatue},{Tide::FlagPole,&TallFlag},{Tide::SeaWall,&SeaWallPath},{Tide::Mangrove,&MangroveClump},{Tide::Landfill,&LandfillWork},
        {HighRise,&ResidenceTower},{Social,&SocialHousing},{Villa,&BeachVilla},{Bazaar,&CoveredMarket},{Mall,&ShoppingMall},{Overwater,&WaterBungalow},{DiveShop,&DiveCentre},{Casino,&GoldCasino},
        {CoconutGrove,&PalmGrove},{VanillaFarm,&VanillaShade},{PearlFarm,&PearlRafts},{CaneField,&CaneRows},
        {SugarMill,&SugarWorks},{OilMill,&CoconutPress},{FishCannery,&TinFactory},{Bottler,&BottlePlant},{CementWorks,&CementPlant},{Phosphate,&PhosphatePit},{Diesel,&DieselStation},{Desal,&DesalPlant},{Sewage,&SewagePlant},{DataCentre,&DataHall},
        {LandmarkKind,&WaitingHall},{LandmarkKind+1,&CommunityHouse},{LandmarkKind+2,&SharedKitchen},{LandmarkKind+3,&SmartWater},{LandmarkKind+4,&ColdStore},{LandmarkKind+5,&ShoreWalk}};
    const FDraw* Draw=Book.Find(S.Kind);if(!Draw&&S.Kind>=HighRise&&S.Kind<CountKinds){static const FDraw Plain=&PlainBlock;Draw=&Plain;}
    if(!Draw){if(S.Done())return false;Groundworks(S);return true;}
    const int From=S.M.Pos.Num();(*Draw)(S);
    const bool Extending=S.Done()&&S.Place.Hours>0;
    if((!S.Done()||Extending)&&S.Bulk.IsValid)
    {
        const V High(S.Bulk.Max.X,S.Bulk.Max.Y,S.Done()?S.Bulk.Max.Z:FMath::Clamp(S.Cut,60.,S.Bulk.Max.Z));
        Scaffold(S,V(S.Bulk.Min.X,S.Bulk.Min.Y,FMath::Max(0.,S.Bulk.Min.Z)),High);
        if(S.Done())for(int I=From;I<S.M.Pos.Num();++I)S.Tall=FMath::Max(S.Tall,S.M.Pos[I].Z-S.Root.GetLocation().Z);   // roof signs count too
        BuildSite(S);
    }
    if(S.Done()&&!S.Place.Online)ClosedSign(S);
    // Last guard: nothing may reach into the neighbour's lot.
    for(int I=From;I<S.M.Pos.Num();++I)
    {
        V Q=S.Root.InverseTransformPosition(S.M.Pos[I]);S.Life.Yard.Note(Q,S.M.Nrm[I].Z);if(FMath::Abs(Q.X)<S.HX-1.&&FMath::Abs(Q.Y)<S.HY-1.)continue;
        Q.X=FMath::Clamp(Q.X,1.-S.HX,S.HX-1.);Q.Y=FMath::Clamp(Q.Y,1.-S.HY,S.HY-1.);S.M.Pos[I]=S.Root.TransformPosition(Q);
    }
    for(int I=From;I<S.M.Pos.Num();++I)S.Life.High=FMath::Max(S.Life.High,S.M.Pos[I].Z-S.Root.GetLocation().Z);
    // An L or a ring of a house has a yard inside its outline, so there every wing counts for itself.
    if(S.Kind==Home&&S.Life.Halls.Num()>1){for(const FBox& Q:S.Life.Halls)S.Life.Yard.Fill(Q.Min,Q.Max);}
    else if(S.Bulk.IsValid)S.Life.Yard.Fill(S.Bulk.Min,S.Bulk.Max);
    return true;
}
void Moving(Batch& M,const FTIPlace& Place,double Time)
{
    if(const auto* Plan=CommunityProjectDefinition(Place.Id-LandmarkId)){FSite S(M,Place,Plan->Island,Place.Kind);LandmarkMoving(S,Time);return;}
    const int Kind=KindOf(Place);
    switch(Kind)
    {
    case Ferris:WheelMoving(M,FMath::Clamp(Place.Level,1,3),Time);break;
    case Mill:case Cannery:case Workshop:{FSite S(M,Place,0,Kind);WorksMoving(S,Time);break;}
    case Fishery:{FSite S(M,Place,0,Kind);PortMoving(S,Time);break;}
    case Museum:{FSite S(M,Place,0,Kind);OceanLife(S,Time);break;}
    case Duck:case Fountain:{FSite S(M,Place,0,Kind);CivicMoving(S,Time);break;}
    case Wind:case Recycle:case ParcelStation:case Well:{FSite S(M,Place,0,Kind);UtilityMoving(S,Time);break;}
    case Farm:case Coop:case Greenhouse:case Park:{FSite S(M,Place,0,Kind);FarmsMoving(S,Time);break;}
    case Airport:case ControlTower:case CargoPort:case BoxYard:case Shipyard:case Patrol:case CableStation:case LaunchPad:{FSite S(M,Place,0,Kind);TransportMoving(S,Time);break;}
    case Tide::Capitol:case Tide::Police:case Tide::TvStation:case Tide::Embassy:case Tide::FlagPole:{FSite S(M,Place,0,Kind);StateMoving(S,Time);break;}
    case Casino:{FSite S(M,Place,0,Kind);CityMoving(S,Time);break;}
    case PearlFarm:{FSite S(M,Place,0,Kind);FieldsMoving(S,Time);break;}
    case SugarMill:case OilMill:case FishCannery:case Bottler:case CementWorks:case Phosphate:case Diesel:case DataCentre:case Sewage:{FSite S(M,Place,0,Kind);IndustryMoving(S,Time);break;}
    default:break;
    }
}
}
