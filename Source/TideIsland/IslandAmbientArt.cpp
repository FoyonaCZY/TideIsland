#include "IslandAmbientArt.h"
#include "IslandMold.h"
#include "IslandBuildKit.h"
#include "IslandSim.h"
#if TIDE_TOOLS
#include "HAL/IConsoleManager.h"
#endif

namespace Tide::Clay
{
namespace AmbientArt
{
constexpr C Canvas=0xd5b98e,SeaGreen=0x6a968b,ClayPink=0xd7a08d,LeafPaint=0x809c64,CoralPaint=0xcb8266;

static void Basket(Batch& M,V At,bool Produce,double Size=1.)
{
    const auto Saved=M.Frame;M.Local(At,FRotator::ZeroRotator,Size);
    M.Box({0,0,12},{23,31,21},0xb98c55);
    for(int I=0;I<3;++I)M.Box({0,0,5.+I*7},{25+I*1.,33+I*1.,2.5},I%2?Board:Wood);
    for(double Y:{-16.,16.})for(int I=-1;I<=1;++I)M.Box({I*8.,Y,12},{2,3,20},0xcba16c);
    for(int I=0;I<6;++I)
    {
        const double A=PI*I/6.,B=PI*(I+1)/6.;
        M.Tube({0,18*FMath::Cos(A),21+22*FMath::Sin(A)},{0,18*FMath::Cos(B),21+22*FMath::Sin(B)},1.6,1.6,TimberBrown,4,false);
    }
    if(Produce)
    {
        M.Oval({-5,-7,25},{7,7,6},0xd99c55,6,3);M.Oval({5,5,25},{7,7,6},0x8ba568,6,3);
        M.Oval({4,-8,28},{5,5,5},0xc77d65,6,3);
    }
    M.Frame=Saved;
}

static void OpenBook(Batch& M,V At,double Size,C Cover,bool Map=false)
{
    const auto Saved=M.Frame;M.Local(At,FRotator(0,0,-8),Size);
    M.Box({0,-10,-1},{29,21,3},Cover,FRotator(0,0,-7));M.Box({0,10,-1},{29,21,3},Cover,FRotator(0,0,7));
    M.Box({0,-10,1},{26,18,2},Chalk,FRotator(0,0,-7));M.Box({0,10,1},{26,18,2},Sail,FRotator(0,0,7));
    M.Tube({-14,0,1},{14,0,1},1.1,1.1,TimberBrown,5,false);
    if(Map)
    {
        M.Oval({-2,-9,3},{8,6,1},0x8aa175,6,2);M.Oval({6,9,3},{6,5,1},0x9aaf82,6,2);
        M.Tube({-8,-8,4},{4,-5,4},.7,.7,SeaGreen,4,false);M.Tube({4,-5,4},{9,8,4},.7,.7,SeaGreen,4,false);
    }
    else for(int I=-2;I<=2;++I)for(double Y:{-10.,10.})M.Box({I*4.,Y,3},{1,12-I%2*3.,.7},0xb8ae8c);
    M.Frame=Saved;
}

static void SmallTable(Batch& M,V At,double Width=90,double Depth=60)
{
    for(double X:{-Depth*.36,Depth*.36})for(double Y:{-Width*.36,Width*.36})M.Box(At+V(X,Y,27),{6,6,54},TimberBrown);
    for(int I=-1;I<=1;++I)M.Box(At+V(I*Depth/3.,0,57),{Depth/3.-1.2,Width,7},I%2?Board:0xd2a674);
    M.Beam(At+V(-Depth*.36,-Width*.36,15),At+V(Depth*.36,Width*.36,43),4,5,Wood);
}

static void Seat(Batch& M,V At,double Angle,C Cloth)
{
    const auto Saved=M.Frame;M.Local(At,FRotator(0,Angle,0));
    for(double X:{-17.,17.})for(double Y:{-16.,16.})M.Beam({X,Y,0},{X*.8,Y*.8,33},5,5,TimberBrown);
    M.Box({0,0,35},{40,40,7},Board);M.Box({-2,0,42},{35,36,6},Cloth);
    for(double Y:{-16.,16.})M.Beam({16,Y,31},{22,Y,76},5,5,TimberBrown);
    for(double Z:{55.,71.})M.Box({20+(Z-55)*.12,0,Z},{5,39,10},Board);
    M.Frame=Saved;
}

static void WelcomeBasket(Batch& M)
{
    SmallTable(M,{-130,-229,9},27,96);
    Basket(M,{-154,-229,70},true,.72);
    for(int I=0;I<2;++I)
    {
        M.Drum({-122.+I*23,-229,70},7,7,17,I%2?0x7b9d91:0xd5a272,9);
        M.Drum({-122.+I*23,-229,87},7.5,7.5,3,Chalk,9);
    }
    M.Box({-152,-229,88},{10,19,3},Sail,FRotator(0,0,-15));
    M.Box({-131,-243,54},{23,3,16},0x9db19b);
}

static void ShellBox(Batch& M)
{
    SmallTable(M,{-126,-77,17},91,67);
    M.Crate({-126,-77,79},.81);
    M.Box({-112,-77,121},{5,61,35},Wood,FRotator(0,0,-15));
    for(int I=0;I<5;++I)
    {
        const V At(-128+(I%2)*13.,-101.+I*12.,116);
        M.Oval(At,{8,6,3},I%2?0xdab499:Chalk,7,3);
        M.Tube(At+V(-6,0,2),At+V(6,0,2),.7,.7,0xb7aa8b,4,false);
    }
}

static void WeatherJournal(Batch& M)
{
    const auto Saved=M.Frame;M.Local({-28,0,0});
    SmallTable(M,{-173,-99,8},103,65);
    OpenBook(M,{-173,-102,70},1.48,0x749a8d);
    M.Tube({-167,-77,76},{-178,-83,76},1.2,1.2,TimberBrown,5);
    M.Oval({-171,-132,73},{9,7,5},0x9fa695,7,4,.07);
    M.Drum({-177,-64,69},8,9,14,Chalk,10);M.Drum({-177,-64,83},8,8,1,0xae8d57,10);
    M.Box({-175,-100,54},{9,86,3},ClayPink);
    M.Frame=Saved;
}

static void GuestChairs(Batch& M)
{
    Seat(M,{-174,-82,9},0,0x91afa2);Seat(M,{-174,-146,9},0,0xd5b697);
    M.Box({-153,-147,67},{4,34,28},0xe2cfaa,FRotator(0,0,7));
    for(int I=-1;I<=1;++I)M.Box({-156,-147+I*9.,67},{2,2,26},0xa7b39a,FRotator(0,0,7));
    M.Drum({-174,-113,9},5,5,44,TimberBrown,7);M.Drum({-174,-113,56},18,18,5,Board,12);
    M.Drum({-174,-113,62},7,8,12,Chalk,9);
}

static void Breakfast(Batch& M)
{
    SmallTable(M,{38,-210,8},45,89);
    for(int I=0;I<2;++I)
    {
        const double X=17+I*40.;
        M.Drum({X,-210,70},15,15,3,Chalk,12);
        M.Box({X,-210,77},{22,17,5},0xd8a564,FRotator(0,13+I*17.,0));
        M.Box({X,-210,81},{20,15,3},0x9db56d,FRotator(0,13+I*17.,0));
        M.Box({X,-210,85},{22,17,5},0xe6bf76,FRotator(0,13+I*17.,0));
    }
    M.Drum({39,-207,70},5,6,13,0xe3c99f,9);
    M.Box({1,-210,70},{12,21,2},0xc3c8ac);
}

static void SharedMap(Batch& M)
{
    const auto Saved=M.Frame;M.Local({0,-18,0});
    SmallTable(M,{112,-145,7},79,100);
    M.Box({112,-145,71},{88,67,4},TimberBrown);
    M.Box({112,-145,74},{82,61,2},Chalk);
    const V Isles[]={V(94,-157,77),V(126,-137,77),V(110,-124,77)};
    for(int I=0;I<3;++I)M.Oval(Isles[I],V(12-I*2.,8+I,1.2),I%2?0x91aa77:0x7fa891,7,3);
    M.Tube({91,-158,79},{124,-139,79},.9,.9,SeaGreen,4,false);
    M.Tube({124,-139,79},{110,-126,79},.9,.9,SeaGreen,4,false);
    for(int I=0;I<3;++I)M.Drum(Isles[I]+V(0,0,3),1.7,1.7,6,CoralPaint,5);
    M.Oval({75,-169,77},{7,6,4},0x9b9c88,7,4);M.Oval({151,-121,77},{7,5,4},0xb5aa91,7,4);
    M.Tube({144,-160,77},{155,-163,77},1.2,1.2,TimberBrown,5);
    M.Frame=Saved;
}

static const FTIPlace* Facility(const FTILand& Land,int KindIndex)
{
    const FTIPlace* Found=nullptr;
    for(const auto& Place:Land.Places)if(Place.Kind==KindIndex&&Place.Ready()&&(!Found||Place.Id<Found->Id))Found=&Place;
    return Found;
}
}

void CommunityKeepsakes(Batch& Mesh,const Tide::FSim& Game)
{
    if(!Game.S.Lands.IsValidIndex(Game.S.Local))return;
    const auto& Land=Game.Here();
    bool Complete[6]={};
    for(const auto& Person:Land.People)if(Person.StoryArc>=0&&Person.StoryArc<6&&Person.StoryStage>=3)Complete[Person.StoryArc]=true;
    const int Facilities[]={Greenhouse,Pier,Museum,Inn,Cafe,Camp};
    const auto Saved=Mesh.Frame;
    for(int Arc=0;Arc<6;++Arc)if(Complete[Arc])
    {
        const auto* Place=AmbientArt::Facility(Land,Facilities[Arc]);if(!Place)continue;
        Mesh.Set(WorldAt(Land.Id,Pt(Place->Cell),2),Place->Turn*90.);
        // Buildings say where they left free floor. The keepsakes below are drawn around these spots.
        static const V Home[6]={V(-130,-229,9),V(-126,-77,17),V(-201,-99,8),V(-174,-114,9),V(38,-210,8),V(112,-163,7)};
        if(const auto* Life=Kit::LifeOf(*Place);Life&&!Life->Gift.IsZero())Mesh.Local(Life->Gift-Home[Arc]);
        switch(Arc)
        {
        case 0:AmbientArt::WelcomeBasket(Mesh);break;
        case 1:AmbientArt::ShellBox(Mesh);break;
        case 2:AmbientArt::WeatherJournal(Mesh);break;
        case 3:AmbientArt::GuestChairs(Mesh);break;
        case 4:AmbientArt::Breakfast(Mesh);break;
        case 5:AmbientArt::SharedMap(Mesh);break;
        default:break;
        }
    }
    Mesh.Frame=Saved;
}

#if TIDE_TOOLS
static FAutoConsoleCommand GAmbientGeometryProbe(
    TEXT("Tide.ProbeAmbientArt"),
    TEXT("Measure story keepsakes without mutating simulation state."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        int Failures=0;
        Tide::FSim Game;Game.StartGame(0,173,0);auto& Land=Game.Here();Land.Places.Empty();Land.People.Empty();
        const int Facilities[]={Greenhouse,Pier,Museum,Inn,Cafe,Camp};
        int PeakKeepsake=0;
        for(int Arc=0;Arc<6;++Arc)
        {
            FTIPerson Person;Person.StoryArc=Arc;Person.StoryStage=3;Land.People={Person};
            FTIPlace Place;Place.Id=100+Arc;Place.Kind=Facilities[Arc];Place.Cell=FIntPoint(0,0);Land.Places={Place};
            Batch Mesh;Mesh.Set({711,-93,21},31.,.82);const FTransform Saved=Mesh.Frame;
            CommunityKeepsakes(Mesh,Game);FBox Bounds(ForceInit);const V Origin=WorldAt(Land.Id,Pt(Place.Cell),2);
            for(const V& Point:Mesh.Pos)Bounds+=Point-Origin;
            const double HalfXY=Mesh.Pos.IsEmpty()?0:FMath::Max(FMath::Max(FMath::Abs(Bounds.Min.X),FMath::Abs(Bounds.Max.X)),FMath::Max(FMath::Abs(Bounds.Min.Y),FMath::Abs(Bounds.Max.Y)));
            PeakKeepsake+=Mesh.Pos.Num();
            const bool Valid=HalfXY<=245.05&&Mesh.Frame.Equals(Saved)&&Mesh.Pos.Num()<2500;
            if(!Valid)++Failures;
            UE_LOG(LogTemp,Display,TEXT("AmbientArtProbe keepsake arc=%d halfXY=%.2f vertices=%d valid=%d"),Arc,HalfXY,Mesh.Pos.Num(),Valid);
        }
        UE_LOG(LogTemp,Display,TEXT("AmbientArtProbe summary totalFailures=%d allKeepsakeVertices=%d limit=15000"),Failures,PeakKeepsake);
    }));
#endif
}

// ---------------------------------------------------------------- things people hold
// Origin in the palm, +Z up along the thing, +X away from the body. The person's Thing paint colours one part of each.
namespace Tide::Folk
{
void BuildHold(FMold& M,EHold Kind)
{
    constexpr C White=0xf6f6f3,Ink=0x2b2f36,Steel=0x9aa5ad,Bright=0xdfe5e8,Screen=0xc9ecff,Tan=0xd9b184;
    const ESurf Plastic=ESurf(17),Clear=ESurf(17);
    auto Sheet=[&](V At,V Size,double Bevel,FRotator Turn=FRotator::ZeroRotator){M.Block(At,Size,Bevel,Turn);};
    M.Made(Plastic).Paint(Fixed,White);
    switch(Kind)
    {
    case EHold::Phone:
        M.Paint(Fixed,Ink);Sheet(V(.6,0,4),V(1.3,8,15.4),.6);
        M.Paint(Thing);Sheet(V(1.1,0,4),V(1.1,8.5,15.9),.6);
        M.Made(ESurf::Glow).Paint(Fixed,Screen);Sheet(V(-.2,0,4),V(.4,7,14),.15);
        if(M.Fine()){M.Made(Plastic).Paint(Fixed,Ink);M.Ball(V(1.9,2.2,9.4),V(.5,1.1,1.1),6,4);M.Ball(V(1.9,2.2,6.8),V(.5,1.1,1.1),6,4);}
        break;
    case EHold::Tea:
        M.Paint(Fixed,0xd8a679).Made(Clear);M.Loft({Disc(V(0,0,-6.6),0),Disc(V(0,0,-6.4),4.1),Disc(V(0,0,0),4.8),Disc(V(0,0,6.6),5.5,1.05,1,true),Disc(V(0,0,6.8),4,1.1)},13,2);
        M.Paint(Fixed,0x3a2620);if(M.Near())for(int I=0;I<(M.Fine()?11:5);++I){const double A=I*2.4;M.Ball(V(3.7*FMath::Cos(A),3.7*FMath::Sin(A),-5.2+I%3*1.5),V(1.1),6,4);}
        M.Paint(Fixed,White);M.Loft({Disc(V(0,0,6.2),5.9),Disc(V(0,0,7.4),6),Disc(V(0,0,9.6),5.2),Disc(V(0,0,11.2),3),Disc(V(0,0,11.6),0)},13,2);
        M.Paint(Thing);M.Cord({V(0,0,-3),V(-.6,0,9),V(-1.6,0,18.5)},.95,-1,6,1);
        if(M.Near()){M.Shell({Disc(V(0,0,-2.4),4.75),Disc(V(0,0,3.4),5.4)},-60,60,.4,7,1);}
        break;
    case EHold::Coffee:
        M.Loft({Disc(V(0,0,-6),0),Disc(V(0,0,-5.8),3.7),Disc(V(0,0,6),4.9)},13,1);
        M.Paint(Fixed,0xb27f55);M.Loft({Disc(V(0,0,-3),4.1),Disc(V(0,0,-2.9),4.5),Disc(V(0,0,3),5),Disc(V(0,0,3.1),4.4)},13,1);
        M.Paint(Thing);M.Loft({Disc(V(0,0,5.6),5.3),Disc(V(0,0,7),5.3),Disc(V(0,0,8.2),4.5),Disc(V(0,0,8.4),0)},13,1);
        break;
    case EHold::IceCream:
        M.Paint(Fixed,0xe0a25e);M.Loft({Disc(V(0,0,-8.5),0),Disc(V(0,0,-7.8),.8),Disc(V(0,0,3),3.9),Disc(V(0,0,4.4),4.3)},11,1);
        M.Paint(Fixed,0xfff3df);M.Loft({Disc(V(0,0,4),4.8),Disc(V(0,0,7),5.6),Disc(V(0,0,9),4),Disc(V(0,0,10.4),4.3),Disc(V(0,0,13),2.4),Disc(V(.5,0,16),0)},12,2);
        M.Paint(Thing);if(M.Near())M.Ball(V(1.6,2,11.6),V(1.5),6,4);
        break;
    case EHold::Skewer:
        M.Paint(Fixed,Tan).Made(ESurf::Wood);M.Cord({V(0,0,-7),V(0,0,18)},.45,-1,4,1);
        for(int I=0;I<4;++I){M.Paint(Fixed,I%2?0xa3542f:0xc4693a);M.Ball(V(0,0,3.6+I*4),V(2.6,3,2.1),8,5);}
        break;
    case EHold::Beer:
        M.Paint(Fixed,0xf0a92c).Made(Clear);M.Loft({Disc(V(0,0,-6.6),0),Disc(V(0,0,-6.4),4.4),Disc(V(0,0,5),4.8)},13,1);
        M.Paint(Fixed,White);M.Loft({Disc(V(0,0,4.6),5.1),Disc(V(0,0,6.6),5.5),Disc(V(.4,0,8.6),4),Disc(V(.4,0,9),0)},12,2);
        M.Paint(Fixed,Bright);M.Cord({V(4.4,0,3.4),V(8.4,0,2.6),V(8.4,0,-3),V(4.4,0,-4)},.8,-1,5,2);
        break;
    case EHold::ShopBag:
        M.Made(ESurf::Paint).Paint(Thing);
        M.Loft({Hoop(V(0,0,-30),8.6,8.6,3.9,5,.95,.9),Hoop(V(0,0,-29),9,9,4.4,5),Hoop(V(0,0,-9),9.6,9.6,4.6,5,1,1,true),Hoop(V(0,0,-10),8.8,8.8,3.8,5,.5,.4)},14,1);
        M.Paint(Fixed,White);if(M.Near())for(int S:{-1,1})M.Ball(V(0,S*4.4,-19),V(4,.6,4),10,4);
        for(int S:{-1,1})M.Cord({V(-4.6,S*3.6,-10),V(-3.4,S*1.6,-2.4),V(0,0,0),V(3.4,S*1.6,-2.4),V(4.6,S*3.6,-10)},.5,-1,4,2);
        break;
    case EHold::PaperBag:
        M.Made(ESurf::Paint).Paint(Fixed,0xcfa06c);
        M.Loft({Hoop(V(3,0,-9),5,5,6.4,4.5,.95,.9),Hoop(V(3,0,-8),5.6,5.6,7,4.5),Hoop(V(3,0,9),5.8,5.8,7.2,4,1.04,1,true),Hoop(V(3,0,8),4.8,4.8,6.2,4,.5,.4)},14,1);
        M.Paint(Fixed,0xe0a050);M.Cord({V(2,-3,2),V(3.4,-4,20)},2.4,2,8,2);M.Cord({V(4,2,2),V(5.6,4.4,17)},2.3,2,8,2);
        M.Paint(Thing);if(M.Near())M.Ball(V(8.6,0,0),V(.7,3.4,3.4),10,4);
        break;
    case EHold::Camera:
        M.Paint(Fixed,Ink);Sheet(V(3,-8,2),V(7,16,10.4),1.4);Sheet(V(3,-8,8),V(5.6,6.6,3),.8);
        M.Loft({Disc(V(6,-8,2),4.7),Disc(V(11.6,-8,2),5),Disc(V(12.8,-8,2),4.2,1,1,true),Disc(V(11.6,-8,2),3)},12,1,V::UpVector);
        M.Paint(Fixed,0x6fa2cc);M.Ball(V(11.4,-8,2),V(1,3.4,3.4),8,4);
        M.Paint(Thing);if(M.Near())M.Cord({V(0,0,5),V(-3,3,-3),V(-4,-4,-14),V(-3,-14,-6),V(0,-16,5)},.7,-1,4,2);
        break;
    case EHold::Gimbal:
        M.Paint(Fixed,Ink);M.Cord({V(0,0,-8),V(0,0,6)},1.9,1.7,9,1);M.Cord({V(0,0,6),V(0,5,10),V(0,6.4,15)},1.1,-1,6,2);
        M.Paint(Thing);Sheet(V(2.2,0,17),V(1.6,17,8.6),.6);
        M.Made(ESurf::Glow).Paint(Fixed,Screen);Sheet(V(1.1,0,17),V(.5,15.4,7.4),.2);
        M.Paint(Fixed,0xff4f4f);if(M.Near())M.Ball(V(-1.7,0,2.4),V(.6,1,1),6,4);
        break;
    case EHold::Flag:
        M.Paint(Fixed,Bright);M.Cord({V(0,0,-10),V(0,0,86)},.8,.6,6,1);
        M.Made(ESurf::Cloth).Paint(Thing);
        {TArray<V> Q;const int N=M.Lod==2?3:7;for(int I=0;I<=N;++I){const double T=double(I)/N,Y=FMath::Sin(T*4.4)*2.6*T;for(double Side:{-.35,.35}){Q.Add(V(-T*31,Y+Side,84-T*7.5));Q.Add(V(-T*31,Y+Side,64+T*7.5));}}
        TArray<V> R;for(int I=0;I<=N;++I)for(int K:{0,1,3,2})R.Add(Q[I*4+K]);const int From=M.Out.Points.Num();M.Grid(R,{},{},N+1,4,true);for(int I=From;I<M.Out.Points.Num();++I)M.Out.Points[I].Sway=FMath::Clamp(-M.Out.Points[I].At.X/31.f,0.f,1.f);}
        break;
    case EHold::Rod:
        M.Paint(Fixed,0x3b3f46);M.Cord({V(0,0,-20),V(0,0,8)},1.7,1.5,7,1);
        M.Paint(Thing);M.Cord({V(0,0,8),V(0,0,60),V(4,0,112),V(14,0,158)},.95,.3,5,2);
        M.Paint(Fixed,Steel);if(M.Near()){M.Loft({Disc(V(3.6,-2.6,3),2.8),Disc(V(3.6,2.6,3),2.8)},10,1,V::UpVector);M.Cord({V(3.6,3,3),V(3.6,5.6,5.4)},.5,-1,4,1);}
        break;
    case EHold::Bucket:
        M.Paint(Thing);M.Loft({Disc(V(0,0,-30),0),Disc(V(0,0,-29.8),7.4),Disc(V(0,0,-13),9.6),Disc(V(0,0,-12.4),10.4,1.05,1,true),Disc(V(0,0,-13),8.8,.6,.5),Disc(V(0,0,-16),8.6,.5,.4)},14,1);
        M.Paint(Fixed,Bright);M.Cord({V(0,-9.6,-13),V(0,-7,-4),V(0,0,0),V(0,7,-4),V(0,9.6,-13)},.6,-1,5,2);
        break;
    case EHold::Board:
        // Carried flat against the hip, nose forward and up.
        M.Paint(Thing);{FHoops H;const double X[]={-84,-78,-58,-24,14,50,74,86,91};const double W[]={0,10,17.5,21.5,22.5,18.5,10.5,4.4,0};for(int I=0;I<9;++I){FHoop Q=Hoop(V(X[I]+8,-3,-4+FMath::Square((X[I]+6)/90)*9),W[I],W[I],W[I]>0?2.5:0,2.2);Q.Ahead=V::UpVector;H.Add(Q);}M.Loft(H,14,2,V::UpVector);}
        M.Paint(Fixed,White);{FHoops H;const double X[]={-60,-24,14,50,70};for(double A:X){FHoop Q=Hoop(V(A+8,-3,-4+FMath::Square((A+6)/90)*9),2.6,2.6,2.9,3);Q.Ahead=V::UpVector;H.Add(Q);}M.Loft(H,8,2,V::UpVector);}
        M.Paint(Fixed,Ink);if(M.Near())M.Lock({V(-66,-6,-2),V(-72,-10,-1),V(-78,-15,1)},4.6,1,.4,V(-66,30,0),6,2,1);
        break;
    case EHold::Umbrella:
    {
        M.Paint(Fixed,Ink);M.Cord({V(0,0,-12),V(0,0,64)},.8,-1,6,1);M.Cord({V(0,0,-12),V(1.6,0,-16),V(4.4,0,-15)},1.2,-1,6,2);
        const int N=8,R=M.Lod==0?5:M.Lod==1?3:2;
        for(int I=0;I<N;++I)
        {
            TArray<V> Q;const double A0=2*PI*I/N,A1=2*PI*(I+1)/N;Q.Add(V(0,0,68));
            for(int J=1;J<=R;++J){const double T=double(J)/R,S=FMath::Sin(T*1.22)/FMath::Sin(1.22);for(int K=0;K<3;++K){const double A=FMath::Lerp(A0,A1,K*.5),Dip=K==1?1.-.045*T:1;Q.Add(V(FMath::Cos(A)*54*S*Dip,FMath::Sin(A)*54*S*Dip,40+28*FMath::Cos(T*1.32)+(K==1?.9*T:0)));}}
            M.Made(ESurf::Cloth);if(I%2)M.Paint(Thing,0xffffff);else M.Paint(Thing,0xd6d6d6);
            M.Grid(Q,{},{},R,3,false);
            if(M.Lod<2){for(V& X:Q)X.Z-=.7;M.Paint(Thing,0x8c8c8c);M.Open=.6;const int F=M.Out.Faces.Num();M.Grid(Q,{},{},R,3,false);for(int E=F;E<M.Out.Faces.Num();E+=3)Swap(M.Out.Faces[E+1],M.Out.Faces[E+2]);for(int E=M.Out.Points.Num()-Q.Num();E<M.Out.Points.Num();++E)M.Out.Points[E].Out*=-1.f;M.Open=1;}
        }
        M.Paint(Fixed,Bright);M.Ball(V(0,0,69.4),V(1.3,1.3,2),6,4);
        break;
    }
    case EHold::Fan: // small battery fan, everyone has one
        M.Paint(Thing);M.Cord({V(0,0,-8),V(0,0,6)},1.9,1.6,8,1);
        {TArray<V> Q;for(int I=0;I<=14;++I){const double A=2*PI*(I%14)/14;Q.Add(V(0,7*FMath::Cos(A),14+7*FMath::Sin(A)));}M.Cord(Q,1,-1,6,1);}
        M.Paint(Fixed,White);for(int I=0;I<3;++I){const double A=I*2.094;M.Ball(V(0,3.2*FMath::Cos(A),14+3.2*FMath::Sin(A)),V(.6,3.2,1.8),7,4,FRotator(0,0,-FMath::RadiansToDegrees(A)));}
        M.Paint(Thing);M.Ball(V(-.6,0,14),V(1,1.5,1.5),7,4);
        break;
    case EHold::Laptop:
        M.Paint(Fixed,Bright);Sheet(V(9,-13,1),V(20,30,1.6),.6);Sheet(V(21,-13,10.6),V(1.4,30,20),.6,FRotator(-14,0,0));
        M.Paint(Fixed,Ink);if(M.Near())Sheet(V(7.6,-13,2),V(9.4,26,.5),.2);
        M.Made(ESurf::Glow).Paint(Fixed,Screen);Sheet(V(20.2,-13,10.8),V(.5,27.4,17.2),.2,FRotator(-14,0,0));
        M.Paint(Thing);if(M.Near())M.Ball(V(23.2,-13,12.4),V(.7,2.4,2.4),8,4);
        break;
    case EHold::Tablet:
        M.Paint(Thing);Sheet(V(1.4,-6,6),V(1.6,18,24),.8);
        M.Made(ESurf::Glow).Paint(Fixed,Screen);Sheet(V(.4,-6,6),V(.5,15.6,21),.2);
        break;
    case EHold::Clipboard:
        M.Made(ESurf::Wood).Paint(Fixed,0xc18d58);Sheet(V(1.4,-6,5),V(1.2,17.4,24),.6);
        M.Made(ESurf::Paint).Paint(Fixed,White);Sheet(V(.5,-6,4),V(.6,14.6,19.6),.2);
        M.Made(ESurf::Metal).Paint(Fixed,Steel);Sheet(V(.2,-6,15.6),V(1.4,7,3),.5);
        if(M.Fine()){M.Made(ESurf::Paint).Paint(Fixed,0x9fb0bd);for(int I=0;I<5;++I)Sheet(V(.1,-6.6+I%2*.8,9.8-I*3),V(.3,10-I%2*2.4,.8),.1);}
        break;
    case EHold::Book:
        M.Made(ESurf::Paint).Paint(Thing);for(int S:{-1,1})Sheet(V(2,-7+S*7.6,4),V(1.2,14.6,20),.5,FRotator(0,S*16,0));
        M.Paint(Fixed,White);for(int S:{-1,1})Sheet(V(1,-7+S*7.2,4),V(1.6,13.4,18.4),.6,FRotator(0,S*18,0));
        break;
    case EHold::Hammer:
        M.Made(ESurf::Wood).Paint(Fixed,0xc18d58);M.Cord({V(0,0,-10),V(0,0,24)},1.8,1.5,7,1);
        M.Made(ESurf::Metal).Paint(Fixed,Steel);M.Loft({Hoop(V(-8.6,0,24.4),1.4,1.4,2.8),Disc(V(-1.4,0,25),3),Disc(V(4,0,25),3),Disc(V(5.4,0,25),4.1),Disc(V(10,0,25),4.1)},10,1,V::UpVector);
        break;
    case EHold::Drill: // cordless, chunky enough to be read from the street
        M.Made(Plastic).Paint(Fixed,Ink);M.Loft({Disc(V(-1.4,0,-11),3),Disc(V(-1,0,-3),2.7),Disc(V(0,0,5),3)},9,1);M.Block(V(-1.4,0,-14),V(12,8,6.4),1.4);
        M.Paint(Fixed,0xffb52e);M.Loft({Disc(V(-10.6,0,8.6),3.4),Disc(V(-9.4,0,8.6),4.9),Disc(V(6,0,8.6),5.1),Disc(V(10,0,8.6),4.1)},12,1,V::UpVector);
        M.Paint(Fixed,Ink);M.Loft({Disc(V(10,0,8.6),3.2),Disc(V(16,0,8.6),2.4)},10,1,V::UpVector);M.Made(ESurf::Metal).Paint(Fixed,Steel);M.Cord({V(16,0,8.6),V(26,0,8.6)},1,.6,6,1);
        break;
    case EHold::Axe:
        M.Made(ESurf(17)).Paint(Fixed,Ink);M.Cord({V(-.6,0,-17),V(.5,0,-4),V(.4,0,8)},1.8,1.5,7,2);M.Paint(Fixed,0xff8a2a);M.Cord({V(.4,0,8),V(0,0,26),V(0,0,45)},1.4,1.3,7,2);
        M.Made(ESurf::Metal).Paint(Fixed,0xd8412f);M.Loft({Hoop(V(-5.4,0,40),2.6,2.6,1.7),Hoop(V(-5,0,40),3,3,2.1),Hoop(V(2,0,40),3.2,3.4,2.1),Hoop(V(6.2,0,39.6),4.8,5.4,1.2)},10,2,V::UpVector);
        M.Paint(Fixed,0xe8eef0);M.Loft({Hoop(V(6,0,39.6),4.8,5.4,1.2),Hoop(V(11.4,0,39),6.4,8,.15)},10,1,V::UpVector);
        break;
    case EHold::Wrench:
        M.Made(ESurf::Metal).Paint(Fixed,Steel);Sheet(V(0,0,4),V(1.6,3,22),.6);M.Loft({Hoop(V(-1,0,17),4.4,2.6,3.6),Hoop(V(1,0,17),4.4,2.6,3.6)},10,1,V::UpVector);
        break;
    case EHold::WaterCan:
        M.Paint(Thing);M.Loft({Hoop(V(2,0,-24),8.4,8.4,7),Hoop(V(2,0,-23),9,9,7.6),Hoop(V(2,0,-9),8.4,8.4,7,2,1,1,true),Hoop(V(2,0,-9.6),7,7,5.6,2,.5,.4)},14,1);
        M.Cord({V(10,0,-19),V(20,0,-12),V(26,0,-5)},1.8,1.3,7,2);M.Cord({V(-6,0,-18),V(-8,0,-6),V(0,0,0),V(8,0,-5),V(9.4,0,-10)},1.2,-1,6,2);
        M.Paint(Fixed,Bright);M.Loft({Disc(V(25.4,0,-5.8),1.6),Disc(V(28.4,0,-2.6),4),Disc(V(29,0,-2),4)},10,1,V::RightVector);
        break;
    case EHold::Broom:
        M.Made(ESurf::Wood).Paint(Fixed,0xc99a67);M.Cord({V(0,0,-52),V(0,0,38)},1.1,-1,6,1);
        M.Made(Plastic).Paint(Thing);Sheet(V(0,0,-54),V(6,24,5),1.2);
        M.Made(ESurf::Straw).Paint(Fixed,0xe8d59a);M.Loft({Hoop(V(0,0,-56),2.6,2.6,11.4,4),Hoop(V(0,0,-66),4,4,14,4)},12,1);
        break;
    case EHold::Tray:
        M.Paint(Thing);M.Loft({Hoop(V(9,-10,2),17,17,17),Hoop(V(9,-10,2.4),18.6,18.6,18.6),Hoop(V(9,-10,4.4),19.4,19.4,19.4,2,1,1,true),Hoop(V(9,-10,3.4),17.6,17.6,17.6,2,.86)},20,1);
        for(int I=0;I<3;++I)
        {
            const V A(9+8*FMath::Cos(I*2.1),-10+8*FMath::Sin(I*2.1),3.6);
            if(I<2){M.Paint(Fixed,White);M.Loft({Disc(A,2.8),Disc(A+V(0,0,8),3.6,1,1,true),Disc(A+V(0,0,7),2.8,.6)},10,1);M.Paint(Fixed,I?0x7d4b2e:0xe08a5a);M.Ball(A+V(0,0,7.2),V(3,3,.8),8,4);}
            else {M.Paint(Fixed,White);M.Loft({Disc(A,4),Disc(A+V(0,0,1.6),6.6),Disc(A+V(0,0,1.9),0)},12,1);M.Paint(Fixed,0xe9a94e);M.Ball(A+V(0,0,2.6),V(3.8,3.2,2),9,5);}
        }
        break;
    case EHold::Wok:
        M.Made(ESurf::Metal).Paint(Fixed,0x3c4248);M.Loft({Disc(V(23,0,-3),0),Disc(V(23,0,-2.6),8),Disc(V(23,0,1.4),14),Disc(V(23,0,5),16.4,1.1,1,true),Disc(V(23,0,3.6),14.4,.8,.7),Disc(V(23,0,.6),8,.7,.6),Disc(V(23,0,.2),0,.7)},20,1);
        M.Made(ESurf::Wood).Paint(Fixed,0x9c6b42);M.Cord({V(-6,0,0),V(8.6,0,3)},1.6,1.4,7,1);
        for(int I=0;I<(M.Near()?9:4);++I){static const C Food[]={0xe8623c,0x7fb04a,0xf2c04c,0xf6e3c4};M.Made(ESurf::Paint).Paint(Fixed,Food[I%4]);const double A=I*2.4,R=2+I*.95;M.Ball(V(23+R*FMath::Cos(A),R*FMath::Sin(A),2.4+I%2),V(2.6,2.1,1.5),6,4,FRotator(0,I*47,12));}
        break;
    case EHold::Rag: // hangs over the fingers in soft folds
        M.Made(ESurf::Cloth).Paint(Fixed,0x7fd0c4);M.Loft({Hoop(V(3,0,-7),1,1,2,3),Hoop(V(3,0,-6),6,6,9,3),Hoop(V(3,0,-2),7,7,10,3),Hoop(V(2,0,1),4.6,4.6,7,3),Hoop(V(2,0,2),1,1,2,3)},12,2);M.Paint(Fixed,White);if(M.Near())M.Loft({Hoop(V(3,0,-4.8),7,7,10.2,3),Hoop(V(3,0,-3.4),7.2,7.2,10.4,3)},12,1);
        break;
    case EHold::Ladle:
        M.Made(ESurf::Metal).Paint(Fixed,Steel);M.Cord({V(0,0,-6),V(0,0,8),V(4,0,24)},.9,-1,5,1);M.Ball(V(6,0,26),V(4.4,3.8,1.8),9,5,FRotator(30,0,0));
        break;
    case EHold::Box:
        M.Made(ESurf::Paint).Paint(Fixed,0xd0a06a);Sheet(V(1,-13.6,3),V(25,26,20),1);
        M.Paint(Thing);Sheet(V(1,-13.6,3),V(25.5,4.4,20.5),.5);if(M.Near()){M.Paint(Fixed,White);Sheet(V(13.6,-19.4,5),V(.6,9,6.6),.2);}
        break;
    case EHold::Speaker:
        M.Paint(Thing);M.Loft(Dome(Dome({Hoop(V(0,0,-26),8,8,8.6,3),Hoop(V(0,0,-6),8,8,8.6,3)},1.6,false),1.6,true),16,1);
        M.Paint(Fixed,Ink);for(double Z:{-21.,-11.5})M.Loft({Disc(V(7.6,0,Z),4.2),Disc(V(8.8,0,Z),4),Disc(V(8.2,0,Z),2.4)},12,1,V::UpVector);
        M.Made(ESurf::Glow).Paint(Fixed,0xff5fa8);{TArray<V> Q;for(int I=0;I<=12;++I){const double A=2*PI*(I%12)/12;Q.Add(V(8.6,4.9*FMath::Cos(A),-21+4.9*FMath::Sin(A)));}M.Cord(Q,.5,-1,4,1);}
        M.Made(Plastic).Paint(Fixed,Ink);M.Cord({V(0,-7,-5),V(0,-4,0),V(0,4,0),V(0,7,-5)},1.1,-1,6,2);
        break;
    case EHold::Balloon:
        M.Paint(Fixed,White);M.Cord({V(0,0,-6),V(-1,0,30),V(0,0,66)},.28,-1,3,2);
        M.Paint(Thing);M.Loft({Disc(V(0,0,65),1.6),Disc(V(0,0,67),.8),Disc(V(0,0,72),7),Disc(V(0,0,82),14.4),Disc(V(0,0,92),15.4),Disc(V(0,0,100),10.4),Disc(V(0,0,104),0)},16,2);
        for(auto& Q:M.Out.Points)Q.Sway=FMath::Clamp(Q.At.Z/90.f,0.f,1.f)*1.6f;
        break;
    case EHold::Mic:
        M.Made(Plastic).Paint(Fixed,Ink);M.Cord({V(0,0,-9),V(0,0,7)},1.6,2.2,9,1);M.Made(ESurf::Metal).Paint(Fixed,0xaab4bb);M.Ball(V(0,0,10.6),V(3.9,3.9,4.2),12,7);
        M.Made(ESurf::Glow).Paint(Thing);M.Loft({Disc(V(0,0,5.8),2.6),Disc(V(0,0,7.4),2.9)},10,1);
        break;
    case EHold::Sticks:
        M.Made(ESurf::Wood).Paint(Fixed,0xe6c08c);M.Cord({V(0,0,-8),V(0,0,27)},1.15,.8,6,1);M.Ball(V(0,0,28),V(1.6,1.6,2.4),6,4);
        break;
    case EHold::Guitar: // the left hand has the neck, the body hangs in front of the right hip
        M.Paint(Thing);M.Ball(V(-10,44,-19),V(3.2,15.5,12.4),18,8,FRotator(0,0,-18));M.Ball(V(-10,29,-13.4),V(3.1,11,10),16,8,FRotator(0,0,-18));
        M.Paint(Fixed,White);M.Ball(V(-7.9,40,-20.6),V(1.7,9.6,5.4),14,6,FRotator(0,0,-18));M.Paint(Fixed,Ink);if(M.Near())for(double Y:{35.,41.5})M.Block(V(-6.1,Y,-15.6-(Y-35)*.36),V(1.2,2.4,8.6),.5,FRotator(0,0,-18));
        M.Made(ESurf::Wood).Paint(Fixed,0x9a6238);M.Cord({V(-8.4,28,-12.6),V(-3,4,-1.6),V(.4,-15,6.6)},2.1,1.8,7,2);M.Paint(Fixed,0xc99a67);M.Ball(V(1.2,-19.6,8.6),V(1.6,6,3.4),9,5,FRotator(0,0,-22));
        if(M.Near()){M.Made(ESurf::Metal).Paint(Fixed,0xf4f6f6);for(int I=0;I<(M.Fine()?4:2);++I){const double U=(I-1.5)*.9;M.Cord({V(-5.8,46,-20+U),V(-5.6,30,-12.6+U),V(2.2,-15,7+U*.8)},.22,-1,3,1);}}
        break;
    case EHold::Glowstick:
        M.Paint(Fixed,White);M.Cord({V(0,0,-6),V(0,0,-1)},1.7,-1,7,1);M.Made(ESurf::Glow).Paint(Thing);M.Cord({V(0,0,-1),V(0,0,22)},1.8,1.6,7,1);
        break;
    case EHold::Sparkler:
        M.Made(ESurf::Metal).Paint(Fixed,0x8d99a1);M.Cord({V(0,0,-6),V(0,0,26)},.35,-1,4,1);M.Made(ESurf::Glow).Paint(Fixed,0xfff0c0);M.Ball(V(0,0,27),V(2.6,2.6,2.8),8,5);
        break;
    case EHold::Binoculars: // right hand on the right barrel
        for(double Y:{0.,-9.4}){M.Paint(Fixed,Ink);M.Loft({Disc(V(-5,Y,3),0),Disc(V(-4.8,Y,3),2.8),Disc(V(1,Y,3),3),Disc(V(8,Y,3),4.3),Disc(V(9,Y,3),4.3)},10,1,V::UpVector);M.Paint(Fixed,0x7fb4dc);M.Ball(V(9,Y,3),V(.8,3.6,3.6),8,4);}
        M.Paint(Thing);M.Block(V(1,-4.7,3.4),V(5,6,3),1);
        break;
    case EHold::Flaglet: // a paper flag on a stick, red with a gold edge
        M.Paint(Fixed,White);M.Cord({V(0,0,-8),V(0,0,37)},.55,-1,4,1);M.Made(ESurf::Cloth).Paint(Fixed,0xe0352b);Sheet(V(-13.6,0,27),V(26,.7,17.4),.2);M.Paint(Fixed,0xffd36a);Sheet(V(-25.4,0,27),V(2.6,.9,17.5),.2);
        break;
    case EHold::Cup: // paper cup, for whoever runs past
        M.Paint(Fixed,White);M.Loft({Disc(V(0,0,-5),0),Disc(V(0,0,-5),2.9),Disc(V(0,0,5.4),3.9),Disc(V(0,0,5),3.4,.8),Disc(V(0,0,3),0,.8)},10,1);M.Paint(Thing);M.Loft({Disc(V(0,0,-1.6),3.25),Disc(V(0,0,1.8),3.62)},10,1);
        break;
    case EHold::Lolly:
        M.Paint(Fixed,White);M.Cord({V(0,0,-6),V(0,0,8)},.6,-1,5,1);M.Paint(Thing);M.Ball(V(0,0,12.6),V(2.2,5.4,5.4),12,6);
        if(M.Near()){M.Paint(Fixed,White);for(int S:{-1,1}){TArray<V> Q;for(int I=0;I<=9;++I){const double A=I*.95,R=.6+I*.46;Q.Add(V(S*2.1*(1-FMath::Square(R/6.4)),R*FMath::Cos(A),12.6+R*FMath::Sin(A)));}M.Cord(Q,.55,-1,4,1);}}
        break;
    case EHold::Hoe:
        M.Made(ESurf::Wood).Paint(Fixed,0xc18d58);M.Cord({V(0,0,-46),V(0,0,44)},1.3,-1,6,1);
        M.Made(ESurf::Metal).Paint(Fixed,Steel);Sheet(V(7,0,-46),V(15,13,1.4),.5,FRotator(-24,0,0));
        break;
    case EHold::Trolley:case EHold::Case: // rolls behind: the case hangs off the grip, wheels on the ground. Or stands there and waits
    {
        const bool Stands=Kind==EHold::Case;const V Foot=Stands?V(0,0,0):V(-41,0,-60);const FRotator Lean(Stands?0:24,0,0);auto On=[&](double X,double Y,double Z){return Foot+Lean.RotateVector(V(X,Y,Z));};
        M.Paint(Thing);M.Block(On(0,0,29),V(19,31,46),4.2,Lean);
        M.Paint(Thing,0xdadada);if(M.Near())for(int I=-2;I<=2;++I)for(int S:{-1,1})M.Block(On(S*9.7,I*5.4,29),V(.8,1.6,37),.4,Lean);
        M.Paint(Fixed,Steel);for(int S:{-1,1})M.Cord({On(-3,S*7,50),On(-3,S*7,66)},.8,-1,5,1);M.Paint(Fixed,Ink);if(Stands)M.Cord({On(-3,-7.6,66),On(-3,0,66.6),On(-3,7.6,66)},1.4,-1,6,1);else M.Cord({On(-3,-7,66),V(0,0,0),On(-3,7,66)},1.4,-1,6,1);
        for(int S:{-1,1})M.Loft({Disc(On(-6,S*11-1.6,1.4),3.4),Disc(On(-6,S*11+1.6,1.4),3.4)},10,1,V::UpVector);
        break;
    }
    case EHold::Dough:
        M.Made(ESurf::Wood).Paint(Fixed,0xd8ab74);M.Cord({V(9,-30,2),V(9,2,2)},3.2,-1,10,1);M.Cord({V(9,-36,2),V(9,8,2)},1.2,-1,6,1);
        break;
    default:break;
    }
}
}
