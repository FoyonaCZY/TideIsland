#pragma once
#include "IslandClay.h"

// Everything the modern buildings are made of. Three layers:
//   IslandBuildKit.cpp    walls with openings, glazing, roofs, paving, building work, night lights
//   IslandBuildProps.cpp  street furniture, machines, vehicles, goods
//   IslandBuildSigns.cpp  the giant 3D shop signs
// Each building is one function on an FSite in IslandBuildings_*.cpp, chosen by plain kind index in Construct().
//
// Everything draws in the current Batch frame. Fronts face local -X, a lot is +-250 wide, a person is 190 tall.
// Parts that only take a Batch work anywhere, so stalls, festivals and landmarks can use them too.
// ESurf::Glass and ESurf::Glow light up after dark inside M_Clay, nothing has to be drawn twice for the night.
namespace Tide::Clay::Kit
{
constexpr C White=0xf7f8f6,Pale=0xdde2e4,Mint=0xbfe6da,Blush=0xff8a75,Lemon=0xffd65a,SkyBlue=0x8ccbf2,Concrete=0xb9bec0,Panel=0xc99a67,Clinker=0xc4674b,
    Pane=0x9fd3e6,Ink=0x2f3b45,Tarmac=0x4a5159,Kerb=0xd9dddf,Paving=0xcfd5d6,LineWhite=0xf4f6f6,LineYellow=0xf6c744,
    Teal=0x12b5a6,Coral=0xff6b5b,Yellow=0xffc53d,Azure=0x3d8bff,HiVis=0xd7f04a,Leafy=0x6fae4c,Fern=0x4f9468,
    Alu=0xc3ccd0,Steel=0x7b8890,Rubber=0x39424a,Decking=0xcf9f6d,Snow=0xf1f6f8,LampWarm=0xffd9a0;

constexpr int KitKinds=CountKinds;                              // every Tide::Kind has a kit building or a planted plot
// The six joint projects are drawn like buildings: kind LandmarkKind+project, id LandmarkId+project. See Landmarks() in IslandCommunityArt.h.
constexpr int LandmarkKind=1000,LandmarkId=1000000;

// Surface id, wind weight and grain for a scope.
struct FSkin
{
    Batch& M;ESurf Old;double Wind;V Fibre;
    FSkin(Batch& B,ESurf Surf,double Sway=0,V Grain=V::ZeroVector):M(B),Old(B.Surf),Wind(B.Sway),Fibre(B.Grain){B.Surf=Surf;B.Sway=Sway;B.Grain=Grain;}
    ~FSkin(){M.Surf=Old;M.Sway=Wind;M.Grain=Fibre;}
};
// When Notes is set, a building writes down which vertices belong together, for whoever takes it apart. See IslandInside.cpp
struct FNotes {TArray<FIntPoint> Things,Rooms,Strings,Aloft;TArray<FIntVector> Walls;};   // one machine, one parasol, one table with its chairs. Strings: of lights. Aloft: goes with the roof, like a sign tower. Walls: from, to and ESide of those that stand on the ground
inline FNotes* Notes=nullptr;
inline int Joins=0;                                              // for a boardwalk over water: a bit per ESide where the way goes on. Set by the scene before it is built
// Drawing frame for a scope.
struct FSpot
{
    Batch& M;FTransform Old;int From;
    FSpot(Batch& B,V At,double Yaw=0,double Size=1):M(B),Old(B.Frame),From(B.Pos.Num()){B.Local(At,FRotator(0,Yaw,0),Size);}
    FSpot(Batch& B,V At,FRotator Turn,double Size=1):M(B),Old(B.Frame),From(B.Pos.Num()){B.Local(At,Turn,Size);}
    ~FSpot(){M.Frame=Old;if(Notes)Notes->Things.Add({From,M.Pos.Num()});}
};

// ---- Solids. Vertices are shared and normals bend at the edges: rounded look, low cost. ----
struct FTurn {double R,Z;C K;};
struct FKnot {V At;double R;C K;};
C Vary(C K,int I,int J,int Seed,double Amount=.05);
void Face(Batch& M,V A,V B,V D,V E,C KA,C KB,C KD,C KE);                                     // quad with a colour per corner
inline void Face(Batch& M,V A,V B,V D,V E,C K){Face(M,A,B,D,E,K,K,K,K);}
void Soft(Batch& M,V Center,V Size,C K,FRotator Rot=FRotator::ZeroRotator,double Bevel=2.4);  // rounded box, 24 vertices (Batch::Box needs 96)
void RoundBox(Batch& M,V Lo,V Hi,double Round,double Bevel,C Side,C Top,int Arc=3);           // rounded plan and bevelled top: kiosks, counters, canopies, cars
void Skirt(Batch& M,V Lo,V Hi,double Round,C Low,C High,int Arc=3);                           // only the wall of a rounded box, for floors that have a slab above and below
void Loop(Batch& M,V Lo,V Hi,double Round,double Out,double In,C Side,C Top);                 // band around a rounded rectangle: fascias, copings, LED lines
void Lathe(Batch& M,V At,TArrayView<const FTurn> Turns,int Seg=10,V Stretch=V(1));            // turned shape, repeat a point for a crease
inline void Lathe(Batch& M,V At,std::initializer_list<FTurn> T,int Seg=10,V Stretch=V(1)){Lathe(M,At,MakeArrayView(T.begin(),int32(T.size())),Seg,Stretch);}
void Worm(Batch& M,TArrayView<const FKnot> Knots,int Seg=8,V Squash=V(1));                    // tube whose radius and colour change along the way
TArray<FKnot> Curve(std::initializer_list<FKnot> T,int Between=3);                             // smooth curve through a few knots, for Worm
inline void Worm(Batch& M,std::initializer_list<FKnot> T,int Seg=8,V Squash=V(1)){Worm(M,MakeArrayView(T.begin(),int32(T.size())),Seg,Squash);}
void Pipe(Batch& M,TArrayView<const V> Path,double R,C K,int Seg=5,double End=-1);
inline void Pipe(Batch& M,std::initializer_list<V> Path,double R,C K,int Seg=5,double End=-1){Pipe(M,MakeArrayView(Path.begin(),int32(Path.size())),R,K,Seg,End);}
void Rod(Batch& M,V A,V B,double R,C K,int Seg=4,double End=-1);
void Cord(Batch& M,V A,V B,double Drop,double R,C K,int Steps=5);
void Sweep(Batch& M,TArrayView<const V> Path,double Wide,double High,C Side,C Top);           // gutters, kerbs, belts
void Flap(Batch& M,V A,V B,V D,V E,C K,double SwayTop=0,double SwayLow=0);                    // two sided cloth, A-B is the upper edge
void Ball(Batch& M,V At,V Radius,C K,int Seg=8,int Rings=5);
void Spark(Batch& M,V At,double R,C K);                                                       // 6 vertex bead for bulbs, berries, pebbles

// ---- Walls ----
struct FFace                                                    // a wall plane: A runs along it, Z up, D outwards
{
    V O=V::ZeroVector,U=-V::RightVector,N=-V::ForwardVector;    // U x Up = N, seen from outside
    V At(double A,double Z,double D=0) const {return O+U*A+N*D+V(0,0,Z);}
    double Map(double Q) const {return FMath::Abs(U.X)>.5?(Q-O.X)*U.X:(Q-O.Y)*U.Y;}    // building coordinate to A
    double Yaw() const {return FMath::RadiansToDegrees(FMath::Atan2(U.Y,U.X));}
};
enum ESide : int {Front,Back,Left,Right};                       // -X, +X, -Y, +Y
FFace SideOf(V Lo,V Hi,int Dir,double* Length=nullptr);
void Pillow(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D0,double D1,double Bevel,C K,double Puff=.2); // raised panel, 8 vertices. Puff 0 flat, .2 soft
void PlateOn(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,C K);   // flat quad on a face
void Frame(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Wide,double D0,double D1,double Bevel,C K);   // four raised bars around a rectangle
void Rosette(Batch& M,const FFace& F,double A,double Z,double D,double R,double High,C K,C Top,int Seg=10);                    // round boss on a wall
// Profiles: points (out, up) from the back at the top, outwards and down. Along a wall, round its rounded edge, all round a building.
void Moulding(Batch& M,const FFace& F,double A0,double A1,TArrayView<const P> Shape,C K,bool Caps=true);
inline void Moulding(Batch& M,const FFace& F,double A0,double A1,std::initializer_list<P> T,C K,bool Caps=true){Moulding(M,F,A0,A1,MakeArrayView(T.begin(),int32(T.size())),K,Caps);}
void Corner(Batch& M,V Mid,double From,double Round,TArrayView<const P> Shape,C K,int Fan=5);
void Band(Batch& M,V Lo,V Hi,double Round,TArrayView<const P> Shape,C K);
inline void Band(Batch& M,V Lo,V Hi,double Round,std::initializer_list<P> T,C K){Band(M,Lo,Hi,Round,MakeArrayView(T.begin(),int32(T.size())),K);}
void Lap(Batch& M,V A,V B,double Wide,double High,C K);         // low strip lying on a level surface: laps, cover strips, ducts
void Spokes(Batch& M,V Mid,double R0,double R1,double Z,int Count,double Wide,C K,double Drop=0);   // joints between the stones of a round step or rim, Drop: also down its outside
void GlassRail(Batch& M,V Lo,V Hi,double Round,C Clear,C Rail,int Skip=0);       // glass balustrade round a rounded floor, Lo.Z to Hi.Z. Skip: a bit per ESide without joints
// Window glass that knows its opening (Whole): the shader puts a furnished room with curtains behind it. Pane is the part drawn.
struct FSpan2 {double A0,A1,Z0,Z1;};
void Glazing(Batch& M,const FFace& F,const FSpan2& Pane,const FSpan2& Whole,double D,int Seed);
// Small things that live on walls.
void Louvre(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,C K,double Slat=3.4);     // framed grille
void Shutters(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Wide,C K);               // a pair of louvred leaves, open, either side of A0..A1
void FlowerBox(Batch& M,const FFace& F,double A0,double A1,double Z,C K,int Seed,C Flower);
void MeterBox(Batch& M,const FFace& F,double A,double Z,double Top);                                           // electricity cabinet with its conduit up to Top
void HoseReel(Batch& M,const FFace& F,double A,double Z);
void Score(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,C Wall);                   // a joint in render, upright or level: the longer side counts

enum class EWall : uint8 {Render,Tile,Concrete,Brick,Board,Sheet};
// Window, Slide and Door sit in the wall. Store is big open glazing with a door, pair it with Room(). Open is just the hole.
enum class EHole : uint8 {Window,Slide,Store,Door,GlassDoor,Shutter,Open};
// At: centre along the wall in building space (Y on front and back, X on the sides). Z: sill above the floor.
// Extra dresses a window up: shutters beside it, a flower box under it, both, or a small hood over it.
enum EExtra : int {Plain,Shuttered,Flowered,Cosy,Hooded};
struct FHole {double At,Z,W,H;EHole Kind=EHole::Window;C Paint=0;double Door=1.e9;int Extra=Plain;};          // Door: where the leaves are in a Store, building space
using FHoles=TArray<FHole,TInlineAllocator<8>>;
struct FLook {EWall Skin;C Wall;EWall Skin2;C Wall2;C Frame,Trim,Door,Rim;};                  // the five looks, colour block picked by seed

struct FLamp {V At;C Paint;double Power;};                      // where a building throws light on the street at night, lot space
struct FBlink {V At;double R;C Paint;double Phase;};            // small bulbs that chase or flicker, lot space
enum EVent : int {Steam,Smoke,GrillSmoke};
struct FVent {V At;double Size;int Kind;};                      // where steam or smoke leaves a building, lot space. Effects draw the puffs
// Where people fit in. Furniture notes its own seats and working places while it is drawn, walls note their doors, see IslandStage.cpp.
enum class EUse : uint8 {Chair,Stool,HighStool,Bench,Lounge,Bean,Till,Stove,Desk,Table};
struct FUse {V At;double Yaw,High;EUse What;};                  // lot space. Yaw is where the person looks, High the seat above its floor
struct FDoor {V At,Out;double Wide;bool Hatch;double Top=200;}; // ground floor openings. A hatch is a window things are sold through. Top: its upper edge
struct FYard                                                    // the lot in 20 x 20 squares: what stands in the way, and how high the floor is
{
    static constexpr int N=20;uint8 Full[N*N]={},Floor[N*N]={};
    static int Id(double X,double Y){return FMath::Clamp(int((X+250)/25),0,N-1)*N+FMath::Clamp(int((Y+250)/25),0,N-1);}
    void Fill(V Lo,V Hi)                                        // walls around what is indoors
    {
        const int A=Id(Lo.X,Lo.Y),B=Id(Hi.X-1,Hi.Y-1);for(int X=A/N;X<=B/N;++X)for(int Y=A%N;Y<=B%N;++Y)if(auto& F=Full[X*N+Y];X==A/N||X==B/N||Y==A%N||Y==B%N)F=1;else if(!F)F=2;
    }
    void Note(const V& Q,double Up){if(Q.Z>16&&Q.Z<150)Full[Id(Q.X,Q.Y)]=1;else if(Up>.8&&Q.Z>=0&&Q.Z<=30){auto& F=Floor[Id(Q.X,Q.Y)];F=FMath::Max(F,uint8(Q.Z));}}
};
struct FLife {TArray<FLamp> Lamps;TArray<FBlink> Blinks;TArray<FVent> Vents;V Gift=V::ZeroVector;double High=0;TArray<FUse> Uses;TArray<FDoor> Doors;FYard Yard;TArray<FBox> Halls;};   // Gift: free floor where a finished story leaves its keepsake. Halls: walls that stand on the ground, the main one first
struct FSite
{
    Batch& M;const FTIPlace& Place;FTransform Root;
    int Kind=0,Island=0,Seed=1,Style=0,Level=1,Side=1;          // Side is +-1 and flips from lot to lot, multiply Y by it so neighbours are not twins
    int Stage=3;double Grow=1,Cut=1.e9;                         // 0 footing, 1 walls, 2 roof frame, 3 finished
    double HX=250,HY=250;                                       // half the lot: X from the middle to the front, Y along it. 250 for one cell
    double Tall=0;                                              // full height once Reach was called, the site crane stands above it
    bool Homely=false;                                          // somebody lives here: hoses, washing, things on the wall
    C Trace=LampWarm;                                           // LED line under every parapet, so dark looks keep their outline at night. 0 for none
    FLook Look;FLife Life;FBox Bulk=FBox(ForceInit);          // Bulk grows with every wall raised, scaffolding goes around it
    FSite(Batch& B,const FTIPlace& Site,int IslandId,int KindId);
    bool Done() const {return Stage>=3;}
    void Progress(double Part){Stage=Part<.2?0:Part<.75?1:2;Grow=Stage==0?0.:Stage==1?FMath::GetRangePct(P(.0,.75),Part):1.;}   // building work, Part 0..1
    void Reach(double Top){Tall=Top;if(!Done())Cut=FMath::Lerp(22.,Top,Grow);}   // call first with the full wall height
    double R(int I) const {return Noise(I,Seed%977,Seed/977+31);}       // stable 0..1 per lot
    int Pick(int I,int N) const {return FMath::Min(N-1,int(R(I)*N));}
    bool Odds(int I,double Share) const {return R(I)<Share;}
    int Brand(int N) const {return ((Place.Cell.X+Place.Cell.Y*2)%N+N)%N;}   // 0..N-1, never the same on two neighbouring lots
    double Lift(double X,double Y) const;                       // terrain under a point of the lot, relative to its centre
    V Floor(double X,double Y,double Z=0) const {return V(X,Y,Lift(X,Y)+Z);}
    void Lamp(V At,C Paint=LampWarm,double Power=1);            // current frame
    void Blink(V At,double R,C Paint,double Phase);
    void Vent(V At,int VentKind=Steam,double Size=1);           // steam or smoke rises here
    void Gift(V At){Life.Gift=Root.InverseTransformPosition(M.Frame.TransformPosition(At));}
    void Indoors(int From,double Bright=1);                     // turns everything drawn since vertex From into a lit interior
};
struct FMass                                                    // one storey or block
{
    V Lo,Hi;EWall Skin=EWall::Render;C Paint=White,Trim=Ink;
    double Band=0;C BandPaint=0;                                // painted lower band
    double Round=7;                                             // radius of the upright edges of render, tile and concrete
    double Gable=0;int Ridge=1;                                 // rise of the end walls under a pitched roof, ridge along Y (1) or X (0)
    int Skip=0;                                                 // bit per side that is not built
    FHoles Holes[4];                                            // indexed by ESide
    FMass(){}
    FMass(V A,V B,EWall S0,C K,C T):Lo(A),Hi(B),Skin(S0),Paint(K),Trim(T){}
};
void Raise(FSite& S,const FMass& Q);
void Opening(FSite& S,const FFace& F,const FHole& H,C Trim,EWall Skin,C Wall);
void Room(FSite& S,V Lo,V Hi,C Wall,C Floor,TFunctionRef<void()> Furnish);                     // interior seen through a Store front, lit after dark
void Footing(FSite& S,V Lo,V Hi,double Out,C K=Concrete);       // slab whose skirt reaches down into sloping ground

// ---- Roofs and shade ----
void Slope(FSite& S,V A,V B,V Rise,C Paint);                    // ribbed metal, eaves A-B left to right from outside, up by Rise
void SheetRoof(FSite& S,V At,double Wide,double Deep,double Rise,C Paint,C Edge,double Yaw=0);
void Vault(FSite& S,V Lo,V Hi,double Rise,C Paint,C End,bool Open=false);        // barrel roof, axis along X. Lo.Z is the eaves height, ends closed in End, the front stays open if asked
void Sawtooth(FSite& S,V Lo,V Hi,int Teeth,double Rise,C Paint,C Frame);   // factory roof, glass teeth look at the street
void Parapet(FSite& S,V Lo,V Hi,double Rim,C Wall,C Cap,C Floor,double Round=7);               // Hi.Z is the top of the parapet, the deck lies Rim lower
void Canopy(FSite& S,V Lo,V Hi,C Edge,C Top,double Round=8,C Led=0);                           // slab with an LED line under its edge
void Awning(FSite& S,V A,V B,double Out,double Drop,C K,C K2,int Stripes);
void ShadeSail(Batch& M,V A,V B,V D,V E,double Sag,C K);        // corners counter-clockwise from above
void Deck(FSite& S,V Lo,V Hi,C K,bool Across=false);            // timber boards with a dark edge

// ---- Signs and light ----
void LightBox(FSite& S,const FFace& F,double A,double Z,double W,double H,C K,C Edge,int Icon=0);   // Icon: see SignIcon
// Flat pictograms, no text: 1 drink, 2 loaf, 3 fish, 4 gift, 5 flame, 6 wave, 7 cross, 8 parcel, 9 bolt, 10 signal, 11 heart, 12 arrow, 13 ice lolly,
// 14 restroom, 15 snowflake, 16 honeycomb, 17 T-shirt, 18 drop, 19 pick-up, 20 star, 21 music, 22 hammer, 23 egg, 24 leaf, 25 berries, 26 ferry
void SignIcon(Batch& M,const FFace& F,double A,double Z,double D,double Size,int Icon,C K);
TArray<P> Rounded2(std::initializer_list<P> Corners,double R,int Steps=4);                       // outline with round corners, for Cushion
void Cushion(Batch& M,const FFace& F,TArrayView<const P> Outline,double D0,double D1,double Edge,C Side,C Top,bool Both=false);   // outline with thickness and round shoulders, Both: free standing
void Neon(Batch& M,TArrayView<const V> Path,double R,C K);
inline void Neon(Batch& M,std::initializer_list<V> Path,double R,C K){Neon(M,MakeArrayView(Path.begin(),int32(Path.size())),R,K);}
void StringLights(FSite& S,V A,V B,double Drop,int Count,C K=LampWarm);
void Sconce(FSite& S,const FFace& F,double A,double Z,C K=Ink);  // up and down wall light
void Fascia(FSite& S,V Lo,V Hi,double Out,std::initializer_list<C> Bands,double Round=9);     // striped, lit band around a shop

// ---- Services, access ----
void AirCon(Batch& M,const FFace& F,double A,double Z);
void Downpipe(Batch& M,const FFace& F,double A,double Top,C K=White);
void Steps(FSite& S,const FFace& F,double A,double Wide,int Count,double Rise,double Run,C K=Concrete);
void Stairs(Batch& M,V Low,V High,double Wide,C K,C Rail);      // open steel flight
void Railing(Batch& M,V A,V B,double High,C K,int Posts,C Glass=0);
void Condenser(Batch& M,V At,double Yaw=0,double Size=1);
void Duct(Batch& M,TArrayView<const V> Path,double R,C K=Alu);
void WaterTank(Batch& M,V At,double Size=1);
void SolarPanel(Batch& M,V At,double Wide,double Deep,double Yaw,double Tilt=22);
void Skylight(Batch& M,V Lo,V Hi);
void Dish(Batch& M,V At,double Yaw,double Size=1);
void RoofGear(FSite& S,V Lo,V Hi,int Salt,int Pieces);          // scatters condensers, ducts, panels and skylights over a roof area
void FlatTop(FSite& S,V Lo,V Hi,double Round,C Top,int Gear=0);  // what lies on a flat slab with its top at Hi.Z: folded edge, welded widths, outlet. Gear: 0 bare, 1 vents, 2 also a hatch
void RoofHatch(Batch& M,V At,double Yaw=0);
void VentStack(Batch& M,V At,int Count,int Seed);               // pipes through the roof with their collars, along Y
void CableTray(Batch& M,V A,V B);
void SunHeater(Batch& M,V At,double Yaw,double Size=1);         // solar water heater: collector and lying tank
void Gutter(Batch& M,V A,V B,C K);                              // open channel under an eaves line, left to right from outside
void TurbineVent(Batch& M,V At,double Size=1);                  // wind-driven ventilator on a ridge
void Silo(Batch& M,V At,double R,double High,C Band);
void Chimney(FSite& S,V At,double R,double High,C Band,int Smokes=1);  // 0 clean, 1 smokes
void Tank(Batch& M,V A,V B,double R,C K,C Band);                // lying steel tank on two saddles
void Conveyor(Batch& M,V A,V B,double Wide,C K,double GroundZ=0);
enum EFreight : int {Sacks,Tins,Eggs,Parcels};
void BeltGoods(Batch& M,V A,V B,int Count,double Time,int What); // what rides on it, for Moving()

// ---- Ground and building work ----
void Pad(FSite& S,double X0,double X1,double Y0,double Y1,C K,ESurf Surf=ESurf::Concrete,double Ragged=0);                 // draped over the terrain, rim under the grass
void Lawn(FSite& S,double X0,double X1,double Y0,double Y1,double Ragged=0);                                               // the island's own turf in town, bare earth while building, a green base in pictures
void Pavement(FSite& S,double X0,double X1,double Y0,double Y1,C K=Paving,C K2=0,int Pattern=0,double Tile=40);            // slabs with joints. Pattern 0 plain, 1 border, 2 checker, 3 stripes
void Marks(FSite& S,V A,V B,double Wide,C K=LineWhite);         // a painted line on the ground
void Scaffold(FSite& S,V Lo,V Hi);                              // steel tube, plank decks and green safety net
void BuildSite(FSite& S);                                       // hoarding, mixer, pallets, a small crane

// ---- What a finished building gives to light and effects ----
// Lamps, blinking bulbs and smoke outlets in lot space, before Turn. Null until Batch::Build has drawn that building once.
const FLife* LifeOf(const FTIPlace& Place);
double HidesBehind(const FTIPlace& Place);                      // tiles behind the building that the camera cannot see
void KeepLife(const FSite& S);                                  // Batch::Build stores them here
void Use(Batch& M,V At,double Yaw,double High,EUse What);       // somebody can sit or work here, in the current frame
void DropLife(const FTIPlace& Place);                           // a lot that is no kit building must not inherit the lamps of an older place with its id
void DrawBlinks(Batch& Glow,const FTIPlace& Place,double Time); // chasing bulbs, for the lamp mesh. Set Glow's frame to the lot first

// ---- Kinds ----
int KindOf(const FTIPlace& Place);                              // plain kind index
bool Construct(FSite& S);                                       // false when no kit building exists for the kind
void Moving(Batch& M,const FTIPlace& Place,double Time);        // turning wheels, belts and jets. Set the frame to the lot first
// Farm, greenhouse, berry farm and park: the kit draws the buildings, the plot code goes on to draw what grows there.
bool Shared(int Kind);
constexpr double FarmYard=26;                                   // crops on the farm grow in front of this X, barn and silo stand behind it
}
