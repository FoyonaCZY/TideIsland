#include "IslandClay.h"
#include "IslandFlora.h"
#if TIDE_TOOLS
#include "HAL/IConsoleManager.h"
#endif
namespace Tide::Clay
{
void Batch::FenceModel(V A,V B,int Count,C Paint)
{
    Count=FMath::Max(1,Count);
    for(int i=0;i<=Count;i++)
    {
        V Q=FMath::Lerp(A,B,double(i)/Count);
        Box(Q+V(0,0,38),V(14,14,78),Shade(Paint,.86));
        Box(Q+V(0,0,77),V(17,17,6),Paint);
    }
    for(double h:{23.,55.})Beam(A+V(0,0,h),B+V(0,0,h),8.,13.,Paint);
}
void Batch::Lantern(V O,double Size)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    Drum({0,0,0},19,15,29,Dark,8);
    Drum({0,0,25},7,5,174,0x394d56,8);
    Drum({0,0,190},24,26,8,Dark,6);
    Drum({0,0,198},17,23,42,0xffcf64,6);
    for(int i=0;i<6;i++) Tube(Rad(i*PI/3,17,198),Rad(i*PI/3,23,240),2,2,Dark,4);
    Drum({0,0,238},33,6,21,0x395260,6);
    Oval({0,0,261},{5,5,8},0xf7ba5c,6,3);
    Frame=F;
}
void Batch::Barrel(V O,double Size)
{
    const auto Saved=Frame;Local(O,FRotator::ZeroRotator,Size);
    Drum({0,0,0},25,31,39,TimberBrown,12);Drum({0,0,39},31,25,39,TimberBrown,12);
    for(int I=0;I<12;++I)
    {
        const double A=I*PI/6.+.018,B=(I+1)*PI/6.-.018;
        const C Paint=Shade(I%2?Wood:0xb9834e,.94+Noise(I,3,TileSeed)*.12);
        Quad(Rad(A,25,2),Rad(B,25,2),Rad(B,32,39),Rad(A,32,39),Paint);
        Quad(Rad(A,32,39),Rad(B,32,39),Rad(B,25,77),Rad(A,25,77),Shade(Paint,1.04));
    }
    for(int I=0;I<2;++I)
    {
        const double Z=I?59.:13.,Radius=I?30.7:29.2;
        Tube({0,0,Z},{0,0,Z+7},Radius,Radius,0x54696b,12,false);
        if(Detail)for(int J=0;J<4;++J)Oval(Rad(J*PI*.5+.4,Radius+.3,Z+3.5),V(1.8),0xb7bba5,5,2);
    }
    Drum({0,0,77},26,26,3,TimberBrown,12);
    for(int I=0;I<4;++I)
    {
        const double Y=-18.+I*12.,Length=2*FMath::Sqrt(26.*26.-Y*Y)-1;
        Box({0,Y,81},{Length,10.4,4},I%2?Board:0xd6a46e);
    }
    if(Detail){Drum({8,8,83},4.5,4.5,2.5,TimberBrown,7);Box({8,8,86},{5,1,1},0xb3976d);}
    Frame=Saved;
}
void Batch::Crate(V O,double Size,C FruitColor)
{
    const auto Saved=Frame;Local(O,FRotator::ZeroRotator,Size);
    Box({0,0,4},{59,77,7},TimberBrown);
    for(double X:{-29.,29.})for(double Y:{-37.,37.})Box({X,Y,24},{8,8,47},0xb27d49);
    for(int i=0;i<3;i++)
    {
        double z=8.+15*i;
        for(double side:{-1.,1.})
        {
            Box({31*side,0,z},{6,78,11},Board);
            Box({0,40*side,z},{64,6,11},Wood);
        }
    }
    if(Detail)for(double X:{-34.5,34.5})for(double Y:{-32.,32.})for(double Z:{10.,37.})
        Oval({X,Y,Z},{1.4,2,2},0x62655a,5,2);
    if(FruitColor)
    {
        for(int i=0;i<3;i++)for(int j=0;j<3;j++)
        {
            Oval({(i-1)*17.,(j-1)*22.,43.+(i+j)%3*3},V(11),Shade(FruitColor,.94+(i+j)%3*.06),6,3);
            if(Detail&&(i+j)%2==0)Tube({(i-1)*17.,(j-1)*22.,52.+(i+j)%3*3},{(i-1)*17.+2,(j-1)*22.,57.+(i+j)%3*3},1.3,.6,TimberBrown,4,false);
        }
    }
    else for(int i=0;i<4;i++)Box({0,(i-1.5)*19,42},{56,17,4},Board);
    Frame=Saved;
}
void Batch::Bench(V O,double S)
{
    const auto Saved=Frame;Local(O,FRotator::ZeroRotator,S);
    for(double Y:{-60.,60.})
    {
        Beam({-24,Y,1},{-18,Y,43},8,10,0x496461);
        Beam({25,Y,1},{19,Y,43},8,10,0x496461);
        Beam({-23,Y,17},{24,Y,17},7,8,TimberBrown);
        Beam({19,Y,43},{30,Y,101},7,8,0x496461);
        Beam({-18,Y,19},{19,Y,40},6,7,TimberBrown);
    }
    for(int I=-1;I<=1;++I)Box({I*20.,0,46},{18,159,7},I%2?Board:0xd1a06d);
    for(int I=0;I<2;++I)Box({25+I*4.,0,73.+I*20.},{8,162,15},Wood,FRotator(-10,0,0));
    for(double Y:{-76.,76.})
    {
        Beam({-20,Y,48},{-20,Y,66},6,7,0x496461);
        Beam({-23,Y,67},{29,Y,76},9,8,Board);
    }
    if(Detail)for(double Y:{-61.,61.})for(double Z:{73.,93.})Oval({20+(Z-73)*.2,Y,Z},{1.7,2,2},0x6c705a,5,2);
    Frame=Saved;
}
void Batch::Arch(V O,double W,double H,C Paint)
{
    for(double side:{-1.,1.})
    {
        V Base=O+V(0,side*W*.46,0);
        Box(Base+V(0,0,H*.5),{16,16,H},Paint);
        Box(Base+V(0,0,23),{25,25,46},Chalk);
        Beam(Base+V(0,0,H*.70),Base+V(0,-side*W*.19,H),12,11,Paint);
    }
    Box(O+V(0,0,H),{23,W*1.18,17},Paint);
    Box(O+V(0,0,H+12),{42,W*1.22,11},TimberBrown);
}
void Batch::Umbrella(V O,double Size,C K)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    Drum({0,0,0},4,4,162,TimberBrown,6);
    for(int i=0;i<12;i++)
    {
        double a=i*PI/6;
        auto A=Rad(a,107,146),B=Rad(a+PI/6,107,146);
        const V MiddleA=Rad(a,58,181),MiddleB=Rad(a+PI/6,58,181);
        C Paint=i%2?Sail:K;
        Tri(V(0,0,195),MiddleA,MiddleB,Paint);Tri(MiddleB,MiddleA,V(0,0,195),Paint);
        Quad(MiddleA,A,B,MiddleB,Paint);Quad(MiddleB,B,A,MiddleA,Shade(Paint,.92));
        Quad(A-V(0,0,16),B-V(0,0,16),B,A,Paint);
        if(Detail&&i%3==0)
        {
            Tube({0,0,191},MiddleA-V(0,0,3),1.6,1.2,Board,4,false);
            Tube(MiddleA-V(0,0,3),A-V(0,0,3),1.2,1,Board,4,false);
        }
    }
    Oval({0,0,193},V(9),Saffron,5,3);
    Frame=F;
}
void Batch::Boat(V O,double Size,C K,bool HasSail)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    constexpr double Stations[]={-225.,-179.,-100.,20.,132.,207.,238.};
    constexpr double Widths[]={34.,67.,81.,82.,62.,31.,0.};
    constexpr double Keels[]={2.,-19.,-34.,-36.,-26.,-4.,36.};
    constexpr double Rims[]={71.,73.,75.,77.,80.,85.,88.};
    auto Section=[&](int Index,int Side)
    {
        const double Across=Side==0?-1.:Side==1?-.72:Side==2?0.:Side==3?.72:1.;
        const double Height=Side==0||Side==4?Rims[Index]:Side==2?Keels[Index]:(Rims[Index]+Keels[Index])*.40;
        return V(Stations[Index],Widths[Index]*Across,Height);
    };
    for(int I=0;I<6;++I)
    {
        for(int Side=0;Side<4;++Side)
            Quad(Section(I,Side),Section(I+1,Side),Section(I+1,Side+1),Section(I,Side+1),Shade(K,Side==1||Side==2?.88:1.));
        for(int Side:{0,4})
        {
            const V A=Section(I,Side),B=Section(I+1,Side);
            Tube(A,B,6,6,Chalk,6,false);
            Quad(A+V(0,(Side==0?1:-1)*5.,-7),B+V(0,(Side==0?1:-1)*5.,-7),V(B.X,B.Y*.80,54),V(A.X,A.Y*.80,54),TimberBrown);
        }
        Quad({Stations[I],-Widths[I]*.80,54},{Stations[I+1],-Widths[I+1]*.80,54},{Stations[I+1],Widths[I+1]*.80,54},{Stations[I],Widths[I]*.80,54},0xa97a4d);
    }
    for(int Side=0;Side<4;++Side)Tri({-225,0,38},Section(0,Side+1),Section(0,Side),Shade(K,.94));
    Tube({238,0,35},{238,0,93},6,5,Chalk,7);
    Box({-224,0,9},{13,7,54},TimberBrown);
    for(int I=-2;I<=2;++I)Box({-10,I*21.,87},{303,19,8},I%2?Board:0xd2a373);
    for(int i=-1;i<=1;i++)Box({-12.+i*114,0,98},{27,134,9},Wood);
    for(double x:{-90.,90.})for(double y:{-83.,83.})
    {
        Oval({x,y,50},{17,9,19},Dark,7,3);
        Tube({x,y*.92,76},{x,y,62},1.5,1.3,0xc1b38e,4,false);
    }
    if(HasSail)
    {
        Drum({12,0,77},7,4,414,TimberBrown,7);
        Tube({12,0,132},{-179,0,132},4,3,Wood,6);
        Tube({12,0,477},{226,0,90},1.7,1.4,0xbdac83,4,false);
        Tube({12,0,477},{-218,0,79},1.7,1.4,0xbdac83,4,false);
        auto Sheet=[&](V A,V B,V D,C Paint){Tri(A,B,D,Paint);Tri(D,B,A,Paint);};
        V A(12,0,472),B(-179,0,132),D(6,0,132),T(-71,43,228);
        Sheet(A,B,T,Sail);Sheet(A,T,D,Sail);Sheet(T,B,D,Chalk);
        Sheet(V(27,0,415),V(28,0,152),V(188,0,154),K);
        Sheet(V(14,0,492),V(14,0,453),V(-91,3,470),TileRed);
    }
    else
    {
        Box({-56,0,128},{149,118,97},Chalk);
        Box({-56,0,158},{152,121,45},Glass);
        Box({-56,0,188},{175,136,20},K);
        for(double y:{-61.,61.})for(double x:{-117.,-60.,2.})Box({x,y,155},{8,6,49},Sail);
        Drum({-83,0,195},9,9,58,Dark,7);Drum({-83,0,238},11,11,14,TileRed,7);
        Barrel({61,27,91},.67);Crate({106,-30,103},.75,Saffron);
    }
    Frame=F;
}
static void ShoreCrab(Batch& M)
{
    const C ShellPaint=0xd67f5d;
    M.Oval({0,0,11},{21,16,9},ShellPaint,10,5,.035);
    M.Oval({0,-1,17},{15,11,4},0xe6a17c,8,4);
    for(double Side:{-1.,1.})
    {
        for(int I=0;I<4;++I)
        {
            const V Joint(Side*29,-14+I*10.,9),Foot(Side*(36-I*2.),-23+I*14.,2);
            M.Tube({Side*15,-10+I*7.,10},Joint,2.3,1.7,ShellPaint,4,false);
            M.Tube(Joint,Foot,1.7,.7,ShellPaint,4,false);
        }
        M.Tube({Side*15,-12,12},{Side*25,-28,17},3.5,3,ShellPaint,5,false);
        M.Oval({Side*25,-32,18},{8,10,6},ShellPaint,7,4);
        M.Tube({Side*29,-35,19},{Side*28,-44,22},3,1,0xf0c2a1,5);
        M.Tube({Side*21,-35,18},{Side*22,-42,21},2.4,.8,0xf0c2a1,5);
        M.Tube({Side*8,-11,19},{Side*9,-14,24},1.5,1.1,ShellPaint,4,false);
        M.Oval({Side*9,-14,25},V(2.1),Dark,6,3);
    }
}

static void TideShells(Batch& M,int Seed,bool Empty)
{
    const int Count=Empty?3:5;
    for(int I=0;I<Count;++I)
    {
        const V At=Rad(I*2*PI/Count+Seed*.13,Empty?41.:54.,4);
        M.Oval(At,{17,12,6},I%2?0xe1b69b:0xf3ddbe,8,3);
        if(M.Detail)for(int J=-1;J<=1;++J)
            M.Tube(At+V(-11,J*2.,3),At+V(9,J*6.,4),.9,.7,0xf9ead0,4,false);
    }
    const auto Saved=M.Frame;
    M.Local({37,-24,0},FRotator(0,Seed*17.,0));
    for(int I=0;I<5;++I)
    {
        const auto BranchFrame=M.Frame;M.Local(V::ZeroVector,FRotator(0,I*72.,0));
        M.Oval({11,0,3},{13,4,3},0xcf9676,6,3);M.Frame=BranchFrame;
    }
    M.Oval({0,0,3},{7,7,3.5},0xd6a584,7,3);
    M.Frame=Saved;
}

static void RockPool(Batch& M,int Seed,bool Empty)
{
    // Clear water in a stone basin. The ring of stones is instanced, see EPlant::Basin.
    M.Surf=ESurf::Paint;M.Disk({0,0,3},62,0x2f9fae,18);M.Disk({4,-3,3.4},44,0x46bcc4,16);M.Disk({9,-8,3.8},23,0x7fdcd6,14);
    TideShells(M,Seed,Empty);
}
static void BeachLitter(Batch& M,int Seed)
{
    // What the ferry crowd leaves: a tied bag, bottles, a foam box and a bubble tea cup.
    M.Surf=ESurf::Cloth;M.Oval({4,2,17},{25,23,19},0x39424c,9,6,.16);M.Tube({4,2,33},{6,3,44},5,8.5,0x46505b,7);
    M.Surf=ESurf::Paint;M.Box({-34,28,10},{36,27,19},0xf3f5f4,FRotator(0,24+Seed*9,0));M.Box({-34,28,21},{38,29,4},0xffffff,FRotator(4,31+Seed*9,3));
    for(int I=0;I<2;++I){const V A(34+I*9.,-22-I*17.,5);const V D=Rad(.7+I*1.3,22);M.Tube(A,A+D,4.8,4.8,I?0x8fd0ea:0xa6e3c4,8);M.Tube(A+D,A+D*1.36,4.4,1.9,I?0x8fd0ea:0xa6e3c4,8);M.Tube(A+D*1.36,A+D*1.5,2.4,2.4,I?0x3d8bff:0xff6b5b,7);}
    M.Tube({-14,-36,5},{8,-41,6},5.2,7.2,0xf1d7b4,10);M.Tube({8,-41,6},{10,-41.4,6},7.6,7.6,0xffffff,10);M.Tube({9,-41,8},{27,-48,13},1.5,1.5,0x12b5a6,6);
    M.Surf=ESurf::Metal;M.Tube({22,30,5},{33,34,5},4.6,4.6,0xf04438,9);
}
void Batch::Object(const FTINode& N,int I,int Day,bool Low)
{
    // Trees, rocks, berry bushes and flowers are shared with the instanced meadow.
    Flora::FSprig Plant;
    if(Flora::NodeSprig(N,I,SeasonId,Day,Plant))
    {
        Set(V::ZeroVector);
        Flora::Stamp(*this,Plant.Id,FTransform(FRotator(0,Plant.Yaw,0),Plant.At,Plant.Size),Detail?1:2);
        return;
    }
    V Q=WorldAt(I,Pt(N.Cell),-3);
    int k=N.Variant;
    TileSeed=I*83+N.Cell.X*24+N.Cell.Y;
    Set(Q,k*79.);
    if(N.RestUntil>Day)
    {
        if(N.Kind==TidePool)RockPool(*this,k,true);
        return;
    }
    switch(N.Kind)
    {
        case Litter:BeachLitter(*this,k);break;
        case Pool:
            // Fishing spot: slim post, blue enamel plate, white fish.
            Set(Q);Surf=ESurf::Metal;Tube({0,0,-6},{0,0,132},2.8,2.4,0xe9eef0,8);
            Box({0,0,112},{5,66,44},0x2f7fd8);Box({0,0,112},{4,71,49},0xf7fafa);
            Surf=ESurf::Paint;
            for(double X:{-3.6,3.6}){Oval({X,-3,112},{1.4,17,9},0xffffff,8,4);Oval({X,17,112},{1.4,6,10},0xffffff,6,3);Oval({X*1.3,-12,114},{1,2,2},0x24425e,6,3);}
            break;
        case TidePool:RockPool(*this,k,false);if(Low)ShoreCrab(*this);break;
        case Vista:
        {
            // Coin-operated viewer. Yellow until somebody has looked through it.
            Set(Q);
            const C Body=N.Found?0x12b5a6:0xffc53d;
            Surf=ESurf::Stone;Drum({0,0,-6},56,56,12,0xd9dddf,20);
            Surf=ESurf::Metal;Drum({0,0,6},20,17,6,0x8d9aa3,14);Drum({0,0,12},9,7.5,92,0xe9eef0,12);Drum({0,0,98},12,12,8,0x59666e,12);
            Local({0,0,122},FRotator(13,0,0));
            Surf=ESurf::Paint;Box({0,0,0},{54,40,28},Body);
            for(double Y:{-10.5,10.5}){Tube({26,Y,1},{44,Y,1},9.6,11,0x2f3b45,12);Tube({43.6,Y,1},{45,Y,1},8.4,8.4,0x9fd3e6,12);Tube({-26,Y,1},{-36,Y,1},5.4,6.2,0x2f3b45,10);}
            Box({0,0,16},{38,13,4},Shade(Body,.92));
            break;
        }
        default:break;
    }
}

#if TIDE_TOOLS
static FAutoConsoleCommand GPropsGeometryProbe(
    TEXT("Tide.ProbeProps"),
    TEXT("Report plant and prop mesh budgets and bounds without changing the simulation."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        for(int DetailIndex=0;DetailIndex<=1;++DetailIndex)for(int TypeIndex=0;TypeIndex<6;++TypeIndex)
        {
            double MaxRadius=0,MaxHalfXY=0,MaxHeight=0;
            int MinVertices=INT_MAX,MaxVertices=0,MaxTriangles=0;
            for(int SeasonIndex=0;SeasonIndex<4;++SeasonIndex)for(int Variant=0;Variant<7;++Variant)
            {
                Batch Mesh;Mesh.Detail=DetailIndex;Mesh.SeasonId=SeasonIndex;Mesh.TileSeed=Variant+41;
                Mesh.TreeModel(V::ZeroVector,1.,TypeIndex,Variant);
                FBox Bounds(ForceInit);
                for(const V& Point:Mesh.Pos)
                {
                    Bounds+=Point;
                    MaxRadius=FMath::Max(MaxRadius,Point.Size2D());
                    MaxHalfXY=FMath::Max(MaxHalfXY,FMath::Max(FMath::Abs(Point.X),FMath::Abs(Point.Y)));
                }
                MaxHeight=FMath::Max(MaxHeight,Bounds.GetSize().Z);
                MinVertices=FMath::Min(MinVertices,Mesh.Pos.Num());MaxVertices=FMath::Max(MaxVertices,Mesh.Pos.Num());
                MaxTriangles=FMath::Max(MaxTriangles,Mesh.Ind.Num()/3);
            }
            UE_LOG(LogTemp,Display,TEXT("PropsProbe tree type=%d detail=%d radius=%.1f halfXY=%.1f height=%.1f vertices=%d..%d triangles=%d"),TypeIndex,DetailIndex,MaxRadius,MaxHalfXY,MaxHeight,MinVertices,MaxVertices,MaxTriangles);
        }
        int NodeCases=0,NodeFailures=0;
        for(int NodeKind=0;NodeKind<=int(Wildflower);++NodeKind)
        {
            double MaxHalfXY=0;
            int PeakVertices=0;
            for(int SeasonIndex=0;SeasonIndex<4;++SeasonIndex)for(int IslandIndex=0;IslandIndex<Islands;++IslandIndex)
            for(int Variant=0;Variant<7;++Variant)for(int Rest=0;Rest<2;++Rest)
            {
                Batch Mesh;Mesh.Detail=0;Mesh.SeasonId=SeasonIndex;
                FTINode Node;Node.Kind=NodeKind;Node.Variant=Variant;Node.RestUntil=Rest?2:0;
                Mesh.Object(Node,IslandIndex,1,true);
                double HalfXY=0;
                const V Origin=WorldAt(IslandIndex,Pt(Node.Cell),-3);
                for(const V& Point:Mesh.Pos)
                {
                    const V Delta=Point-Origin;
                    HalfXY=FMath::Max(HalfXY,FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y)));
                }
                MaxHalfXY=FMath::Max(MaxHalfXY,HalfXY);PeakVertices=FMath::Max(PeakVertices,Mesh.Pos.Num());++NodeCases;
                if(HalfXY>250.05||(NodeKind==Tree&&Mesh.Pos.Num()>3000))
                {
                    ++NodeFailures;
                    UE_LOG(LogTemp,Warning,TEXT("PropsProbe nodeOverflow kind=%d island=%d season=%d variant=%d rest=%d halfXY=%.2f vertices=%d"),NodeKind,IslandIndex,SeasonIndex,Variant,Rest,HalfXY,Mesh.Pos.Num());
                }
            }
            UE_LOG(LogTemp,Display,TEXT("PropsProbe node kind=%d halfXY=%.2f vertices=%d"),NodeKind,MaxHalfXY,PeakVertices);
        }
        UE_LOG(LogTemp,Display,TEXT("PropsProbe nodeSummary cases=%d failures=%d footprintLimit=250.05 treeVertexLimit=3000"),NodeCases,NodeFailures);
        const TCHAR* Labels[]={TEXT("barrel"),TEXT("crate"),TEXT("fruit-crate"),TEXT("bench"),TEXT("motorboat"),TEXT("sailboat"),TEXT("stone"),TEXT("flowers"),TEXT("grass"),TEXT("tidepool"),TEXT("stump")};
        for(int DetailIndex=0;DetailIndex<=1;++DetailIndex)for(int Prop=0;Prop<UE_ARRAY_COUNT(Labels);++Prop)
        {
            Batch Mesh;Mesh.Detail=DetailIndex;Mesh.TileSeed=41;
            switch(Prop)
            {
            case 0:Mesh.Barrel(V::ZeroVector);break;
            case 1:Mesh.Crate(V::ZeroVector);break;
            case 2:Mesh.Crate(V::ZeroVector,1.,TileRed);break;
            case 3:Mesh.Bench(V::ZeroVector);break;
            case 4:Mesh.Boat(V::ZeroVector,1.,Blue,false);break;
            case 5:Mesh.Boat(V::ZeroVector,1.,Blue,true);break;
            case 6:Mesh.Stone(V::ZeroVector,1.,3);break;
            case 7:Mesh.Flowers(V::ZeroVector,1.,Saffron,3);break;
            case 8:Mesh.Grass(V::ZeroVector,1.,3);break;
            default:
            {
                FTINode Node;Node.Kind=Prop==9?TidePool:Tree;Node.RestUntil=Prop==10?2:0;Node.Variant=3;
                Mesh.Object(Node,0,1,true);break;
            }
            }
            FBox Bounds(ForceInit);for(const V& Point:Mesh.Pos)Bounds+=Point;
            const V Extent=Bounds.GetSize();
            UE_LOG(LogTemp,Display,TEXT("PropsProbe prop=%s detail=%d size=%.1f,%.1f,%.1f vertices=%d triangles=%d"),Labels[Prop],DetailIndex,Extent.X,Extent.Y,Extent.Z,Mesh.Pos.Num(),Mesh.Ind.Num()/3);
        }
    }));
#endif
}



