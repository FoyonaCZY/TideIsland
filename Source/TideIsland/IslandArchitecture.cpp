#include "IslandClay.h"
#if !UE_BUILD_SHIPPING
#include "HAL/IConsoleManager.h"
#endif
namespace Tide::Clay
{
static constexpr C Tile[]={0x3285aa,0xba4e35,0x3e5c64,0x52657a,0xd96d42};
static constexpr C Plaster[]={0xfff8de,0xe6b477,0xf6efd5,0xe5e4d8,0xffdfa1};
static constexpr C Frames[]={0x317a96,0x603e35,0x734537,0x446374,0x508268};

static void GrainSack(Batch& M,V At,double Size=1.)
{
    M.Oval(At+V(0,0,27)*Size,V(23,27,32)*Size,0xd8b77b,8,5,.09);
    M.Drum(At+V(0,0,52)*Size,13*Size,9*Size,9*Size,Board,8);
    M.Beam(At+V(-12,0,54)*Size,At+V(12,0,54)*Size,3*Size,4*Size,TimberBrown);
}

static void ShopChair(Batch& M,V At,double Yaw,C Paint)
{
    const auto Saved=M.Frame;M.Local(At,FRotator(0,Yaw,0));
    for(double X:{-13.,13.})for(double Y:{-13.,13.})M.Beam({X,Y,0},{X*.8,Y*.8,29},4,4,TimberBrown);
    for(int I=-1;I<=1;++I)M.Box({I*10.,0,31},{8,34,5},Paint);
    for(double Y:{-13.,13.})M.Beam({11,Y,27},{17,Y,66},4,4,TimberBrown);
    for(double Z:{49.,63.})M.Box({15+(Z-49)*.12,0,Z},{5,35,8},Paint);
    M.Frame=Saved;
}

static void LoafModel(Batch& M,V At,double Size=1.)
{
    M.Oval(At,V(23,10,8)*Size,0xdfa358,9,5,.025);
    for(int I=-1;I<=1;++I)
        M.Beam(At+V(I*10.-3,-5,7)*Size,At+V(I*10.+2,5,7)*Size,2*Size,1.4*Size,0xf5d7a0);
}

static void CheeseModel(Batch& M,V At,double Size=1.)
{
    M.Drum(At,23*Size,23*Size,17*Size,0xe9bd5a,14);
    M.Drum(At+V(0,0,16)*Size,22*Size,22*Size,2*Size,0xf1ce75,14);
    for(int I=0;I<3;++I)M.Oval(At+V(-23,(I-1)*8.,7+I%2*4.)*Size,V(1.6,2.7,2.5)*Size,0xc28d36,6,3);
    M.Oval(At+V(4,-3,19)*Size,V(3,3,1)*Size,0xd5a644,6,3);
}

static void FishBoard(Batch& M,V At,double Size)
{
    const auto Saved=M.Frame;M.Local(At,FRotator::ZeroRotator,Size);
    M.Box({0,0,0},{67,107,8},Board);
    for(int I=0;I<3;++I)
    {
        const double Y=-35.+I*34.;
        M.Oval({-2,Y,9},{23,8,6},I%2?0x99b4b6:0x6c9ea7,9,4);
        M.Oval({22,Y,10},{8,12,4},0x6d99a1,7,3);
        M.Oval({-19,Y-3,13},V(1.8),Dark,6,3);
        M.Beam({-11,Y+6,12},{1,Y+7,13},1.2,1.2,Chalk);
    }
    M.Frame=Saved;
}

static void WindowCurtains(Batch& M,V At,double Width,double Height,C Paint)
{
    const auto Saved=M.Frame;M.Local(At);
    for(double Side:{-1.,1.})
    {
        M.Box({-9,Side*Width*.36,0},{3,Width*.21,Height*.83},Paint);
        M.Box({-11,Side*Width*.36,-Height*.07},{4,Width*.24,3},0xe6cda1);
        for(int Fold=0;Fold<2;++Fold)M.Box({-11.3,Side*(Width*.30+Fold*Width*.11),Height*.04},{2,2,Height*.74},Shade(Paint,.86));
    }
    M.Box({-10,0,Height*.45},{3,Width*.94,5},Chalk);
    M.Frame=Saved;
}

static void WindowPlanter(Batch& M,V At,C Paint,int Seed)
{
    M.Box(At,{24,69,19},Paint);
    for(int I=-2;I<=2;++I)M.Box(At+V(-13,I*13.,0),{4,10,14},Shade(Paint,.9+I*.02));
    for(int I=-1;I<=1;++I)
    {
        M.Oval(At+V(0,I*21.,18),{12,11,13},I%2?0x86a267:0x73985f,6,3,.06);
        M.Flowers(At+V(-2,I*21.,23),.28,I%2?0xe8ad9e:0xf2d3a6,Seed+I+2);
    }
}

static void HomeLife(Batch& M,double Depth,double Width,int Style)
{
    const C Cloth[]={0x8faea5,0xe9bf8b,0xd6a3a0,0x9fa9b3,0xb2bb8d};
    const C Fabric=Cloth[Style];
    const double Back=Depth*.5;
    for(double Y:{-97.,97.})
    {
        M.Box({Back+68,Y,63},{7,7,113},TimberBrown);
        M.Box({Back+68,Y,121},{12,12,7},Board);
    }
    const V Rope[]={V(Back+68,-97,120),V(Back+68,-32,111),V(Back+68,32,110),V(Back+68,97,120)};
    for(int I=0;I<3;++I)M.Tube(Rope[I],Rope[I+1],1.2,1.2,0xb6aa86,4,false);
    M.Box({Back+68,-56,83},{3,43,60},Fabric,FRotator(0,0,-4));
    M.Box({Back+68,-56,76},{4,46,4},Chalk,FRotator(0,0,-4));
    M.Box({Back+68,20,86},{3,36,48},0xe6cfaa,FRotator(0,0,6));
    M.Box({Back+68,20,74},{4,38,3},Fabric,FRotator(0,0,6));
    for(double Y:{-71.,-41.,7.,33.})M.Box({Back+67,Y,112},{6,4,10},Wood);
    M.Box({Back+26,Width*.5+27,45},{8,59,6},TimberBrown);
    for(int I=0;I<2;++I)
    {
        const double X=Back+11+I*24.;
        M.Tube({X,Width*.5+29,37},{X,Width*.5+29,55},2,2,Dark,5);
        M.Beam({X,Width*.5+30,39},{X,Width*.5+30,19},3,3,Wood);
    }
    M.Oval({Back+11,Width*.5+30,14},{3,9,13},0x748a82,7,4);
    M.Beam({Back+35,Width*.5+30,18},{Back+35,Width*.5+30,9},3,3,Wood);
    M.Box({Back+35,Width*.5+30,7},{5,17,5},0x6e7b70);
    const double Face=-Depth*.5;
    ShopChair(M,{Face-43,-113,20},-8,Board);
    M.Box({Face-42,-113,54},{31,37,4},Fabric);
}

static void WaterWell(Batch& M,int Style)
{
    M.Drum({0,0,-3},173,166,15,0xd4be98,14);
    M.Disk({0,0,17},57,0x223f49,14);
    M.Disk({0,0,25},52,0x3f8793,14);
    for(int Row=0;Row<4;++Row)for(int I=0;I<16;++I)
    {
        const double A=(I+(Row%2)*.5)*PI/8.;
        const C StonePaint=(I+Row)%3==0?0xb1b6a7:(I+Row)%3==1?0xc9c7b0:0x969e93;
        M.Box(Rad(A,75,25.+Row*22.),{29,31,21},StonePaint,FRotator(0,FMath::RadiansToDegrees(A),0));
    }
    M.Ring({0,0,103},94,35,Chalk,16);
    M.Tube({0,0,22},{0,0,101},57,57,0x596a63,16,false);
    for(double Side:{-1.,1.})
    {
        M.Box({4,Side*116,116},{21,23,226},TimberBrown);
        M.Box({4,Side*116,13},{34,37,23},0xa5a78e);
        M.Beam({4,Side*116,157},{4,Side*72,220},10,12,Board);
    }
    M.Tube({0,-138,172},{0,139,172},12,12,Wood,10);
    for(int I=-2;I<=2;++I)M.Tube({0,I*5.-2,172},{0,I*5.+2,172},16,16,0xc8aa73,10);
    M.Tube({-15,0,172},{-15,0,52},2.5,2.5,Board,5);
    M.Beam({0,146,172},{0,146,137},7,8,Dark);
    M.Tube({0,144,137},{-27,144,137},6,6,Wood,7);
    M.Box({4,0,224},{32,279,17},Board);
    M.Roof({4,0,231},301,237,72,Tile[Style],Style);
    M.Drum({-116,54,11},22,27,43,0x657f82,10);
    M.Drum({-116,54,53},27,27,5,Chalk,10);
    M.Disk({-116,54,54},22,0x508c98,10);
    for(int I=0;I<8;++I)
    {
        const double A=PI*I/8.,B=PI*(I+1)/8.;
        M.Tube({-116+27*FMath::Cos(A),54,55+30*FMath::Sin(A)},{-116+27*FMath::Cos(B),54,55+30*FMath::Sin(B)},2,2,Dark,5);
    }
    for(int I=0;I<4;++I)M.Flowers({115,-101.+I*53,12},.68,I%2?Saffron:Chalk,I);
}

static void Apiary(Batch& M,int Style)
{
    M.Box({0,0,3},{437,440,10},0xbaca8d);
    const C HivePaint[]={0xf4c45e,0x7ab8b6,0xf0a17c,0xded7aa};
    for(int I=0;I<4;++I)
    {
        const V At((I%2)*153.-79.,(I/2)*185.-93.,0);
        for(double Side:{-1.,1.})M.Box(At+V(0,Side*35,17),{76,10,31},TimberBrown);
        M.Box(At+V(0,0,32),{96,91,10},Wood);
        for(int Tier=0;Tier<3;++Tier)
        {
            M.Box(At+V(0,0,52.+Tier*29.),{79,82,27},Shade(HivePaint[I],1.-Tier*.045));
            M.Box(At+V(-42,0,53.+Tier*29.),{5,23,5},0x3b4e40);
            M.Box(At+V(-49,0,43.+Tier*29.),{19,39,5},Board);
            for(double Side:{-1.,1.})M.Box(At+V(0,Side*43,57.+Tier*29.),{28,5,5},Chalk);
        }
        M.Box(At+V(0,0,128),{96,99,13},Chalk,FRotator(4,0,0));
        M.Box(At+V(0,0,137),{71,75,6},Tile[Style]);
    }
    M.FenceModel({211,-207,8},{211,208,8},5,Chalk);
    for(int I=0;I<8;++I)
    {
        M.Flowers({-189,-179.+I*50.,9},.91,I%3?Saffron:0xf18c89,I);
        if(I<5)M.Flowers({-140.+I*65.,201,8},.72,I%2?Sail:0xcf7e8c,I+8);
    }
    M.Barrel({165,-157,10},.63);
    M.Crate({171,-63,9},.7,Saffron);
    M.Box({174,59,47},{64,94,10},Board);
    for(double Y:{24.,91.})M.Box({174,Y,27},{9,9,48},TimberBrown);
    for(double Y:{39.,75.})
    {
        M.Drum({173,Y,53},13,13,27,0xe3ad37,9);
        M.Drum({173,Y,80},15,15,5,Chalk,9);
    }
}

static void RecyclingYard(Batch& M,int Style)
{
    M.Box({0,0,4},{448,446,15},0xa5aaa0);
    for(int I=-2;I<=2;++I)M.Box({I*83.,0,13},{3,432,2},0x88958b);
    M.Box({181,0,90},{15,399,162},TimberBrown);
    for(int I=-8;I<=8;++I)M.Box({170,I*23.,90},{9,19,153},I%2?Wood:Board);
    for(double X:{-13.,183.})for(double Y:{-199.,199.})M.Box({X,Y,99},{14,15,181},TimberBrown);
    M.Roof({84,0,193},435,232,39,Style==1?TileRed:0x4c8d81,Style);
    const C BinPaint[]={0x458a9a,0xe1ad43,0x6b9d62};
    for(int I=0;I<3;++I)
    {
        const double Y=(I-1)*132.;
        M.Box({-83,Y,62},{117,103,96},Shade(BinPaint[I],.83));
        M.Box({-87,Y,70},{118,98,75},BinPaint[I]);
        M.Box({-86,Y,114},{128,111,12},Shade(BinPaint[I],.7),FRotator(-5,0,0));
        M.Box({-148,Y,88},{7,55,17},0xe8e4c8);
        for(double Side:{-1.,1.})M.Tube({-112,Y+Side*43,19},{-112,Y+Side*53,19},9,9,Dark,8);
        for(int J=-1;J<=1;++J)M.Box({-148,Y+J*16,87},{5,8,10},BinPaint[I],FRotator(0,0,30));
    }
    M.Box({94,-100,33},{105,124,37},TimberBrown);
    for(int I=0;I<6;++I)
    {
        const double Y=-143+(I%3)*41.;
        M.Drum({65+(I/3)*46.,Y,53},11,9,38,0x3b8979,7);
        M.Drum({65+(I/3)*46.,Y,89},5,5,12,0x367263,7);
    }
    M.Box({94,98,42},{110,115,59},0xc9b28b);
    for(int I=0;I<3;++I)M.Box({94,98,18.+I*21},{113,118,4},TimberBrown);
    M.Box({-191,131,34},{56,80,41},0xc99b64);
    for(int I=0;I<3;++I)M.Box({-191,131,53.+I*6.},{62,85,4},Board);
    M.Box({-191,131,40},{4,88,59},Chalk);
    M.Box({-194,-154,39},{58,76,57},0x61815a);
    M.Box({-194,-154,70},{65,83,9},TimberBrown);
}

static void LivestockYard(Batch& M,const FTIPlace& B)
{
    const bool Cows=B.Kind==Ranch;
    const int Style=FMath::Clamp(B.Style,0,int(CountStyles)-1);
    M.Box({0,0,-4},{449,445,10},0xb3be79);
    M.Box({-124,0,-1},{193,399,4},0xb7b07d);
    M.FenceModel({-223,-211,2},{-223,-62,2},2,Chalk);
    M.FenceModel({-223,62,2},{-223,211,2},2,Chalk);
    M.FenceModel({-223,-211,2},{205,-211,2},5,Chalk);
    M.FenceModel({-223,211,2},{205,211,2},5,Chalk);
    M.FenceModel({205,-211,2},{205,211,2},5,Chalk);
    M.FenceModel({-223,-57,2},{-223,57,2},2,Wood);
    M.Beam({-230,-56,29},{-230,56,78},7,8,TimberBrown);
    const auto Saved=M.Frame;
    M.Local(Cows?V(107,0,2):V(112,63,2));
    const double Depth=Cows?174.:159.,Width=Cows?274.:215.,Base=Cows?5.:39.,Height=Cows?167.:112.;
    const C Paint=Cows?0xb96544:0xd6a45b;
    if(!Cows)for(double X:{-65.,65.})for(double Y:{-86.,86.})M.Box({X,Y,21},{12,12,43},TimberBrown);
    if(Cows)M.Box({0,0,3},{Depth+12,Width+11,9},0xb4a58b);
    M.Box({0,0,Base+Height*.5},{Depth,Width,Height},Paint);
    M.Box({0,0,Base+8},{Depth+13,Width+14,13},TimberBrown);
    for(double Side:{-1.,1.})
    {
        for(int I=-5;I<=5;++I)M.Box({Depth*.5*Side,I*Width/12.,Base+Height*.5},{8,5,Height-5},Shade(Paint,.78));
        M.Box({Side*Depth*.5,-Width*.5,Base+Height*.5},{15,13,Height+8},Chalk);
        M.Box({Side*Depth*.5,Width*.5,Base+Height*.5},{15,13,Height+8},Chalk);
    }
    if(Cows)
    {
        for(double Side:{-1.,1.})
        {
            M.Box({-Depth*.5-7,Side*34,Base+65},{11,65,121},0x8f4939);
            M.Beam({-Depth*.5-15,Side*63,Base+11},{-Depth*.5-15,Side*5,Base+119},9,9,Chalk);
        }
        M.Box({-Depth*.5-8,0,Base+128},{13,143,10},Chalk);
        M.Window({-Depth*.5-4,-99,Base+92},35,47,Blue,false);
        M.Window({-Depth*.5-4,99,Base+92},35,47,Blue,false);
        M.Tube({-Depth*.5-12,0,Base+Height+39},{-Depth*.5-18,0,Base+Height+39},21,21,TimberBrown,8);
        M.Beam({-Depth*.5-20,-15,Base+Height+39},{-Depth*.5-20,15,Base+Height+39},4,4,Chalk);
        M.Beam({-Depth*.5-20,0,Base+Height+24},{-Depth*.5-20,0,Base+Height+54},4,4,Chalk);
    }
    else
    {
        M.Door({-Depth*.5-3,-24,Base},47,75,0x6c7653);
        M.Window({-Depth*.5-3,65,Base+65},37,40,Blue,false);
        for(int I=0;I<3;++I)
        {
            M.Box({Depth*.5+17,-66.+I*61,Base+30},{39,53,48},Board);
            M.Box({Depth*.5+17,-66.+I*61,Base+57},{46,57,8},TileRed,FRotator(-10,0,0));
        }
        M.Beam({-Depth*.5-14,-24,Base+4},{-174,-24,4},59,10,Wood);
        for(int I=0;I<6;++I)M.Box({-93.-I*14,-24,Base-2-I*5.5},{7,59,6},Chalk);
    }
    M.Roof({0,0,Base+Height+10},Width+31,Depth+32,Cows?86.:66.,Tile[Style],Style);
    if(Cows)
    {
        M.Box({0,0,Base+Height+104},{51,56,41},Chalk);
        M.Roof({0,0,Base+Height+126},72,69,28,Tile[Style],Style);
    }
    M.Frame=Saved;
    if(Cows)
    {
        M.Box({-61,-163,18},{68,75,34},TimberBrown);
        M.Box({-61,-163,36},{57,65,5},0x5e9caa);
        for(int I=0;I<3;++I)M.Box({-68,150+I*18.,18},{94,16,33},Saffron);
        M.Box({-68,168,34},{6,61,5},TimberBrown);
        GrainSack(M,{-185,163,2},.8);
    }
    else
    {
        M.Box({-139,-162,13},{124,44,23},Wood);
        for(int I=0;I<12;++I)M.Oval({-188+(I%6)*19.,-172+(I/6)*16.,27},V(5,5,3),Saffron,5,2);
        M.Drum({-182,167,1},25,21,14,0x6d8a89,9);
        M.Drum({-182,167,15},12,12,38,Chalk,8);
    }
}

void Batch::Roof(V O,double W,double D,double H,C K,int Style)
{
    const double X=D/2.,Y=W/2.,A=FMath::RadiansToDegrees(FMath::Atan2(H,X)),Slope=FMath::Sqrt(X*X+H*H);
    for(double s:{-1.,1.})
    {
        FRotator R(-A*s,0,0);
        Box(O+V(X*.5*s,0,H*.5),{Slope,W,21},K,R);
        Box(O+V(s*X,0,0),{21,W+4,24},Shade(K,.83));
        if(Detail)
        {
            int Strips=FMath::Max(4,int(W/26.));
            for(int j=0;j<Strips;j++)
            {
                double y=(j+.5)/Strips*W-Y;
                C Paint=Shade(K,.92+Noise(j,Style,TileSeed)*.15);
                Box(O+V(X*.5*s,y,H*.5+11.),{Slope,W/Strips-1.6,5},Paint,R);
            }
            for(int j=1;j<6;j++)
            {
                double u=j/6.;
                Box(O+V(X*s*u,0,H*(1-u)+16),{5,W,5},Shade(K,.89),R);
            }
        }
        for(double J:{-1.,1.})
        {
            Beam(O+V(X*s,J*Y,0),O+V(0,J*Y,H),10,27,Style==2?TimberBrown:Chalk);
            if(Style==2)
                Beam(O+V(X*s,J*(Y-64),10),O+V((X+18)*s,J*(Y+22),37.),16,17,K);
        }
    }
    for(double s:{-1.,1.})
    {
        V a=O+V(-X+14,s*(Y-17),-8),b=O+V(X-14,s*(Y-17),-8),c=O+V(0,s*(Y-17),H-7.);
        if(s<0)Tri(a,b,c,Plaster[Style]);else Tri(b,a,c,Plaster[Style]);
        Beam(O+V(0,s*(Y-16),0),O+V(0,s*(Y-16),H),10,9,TimberBrown);
    }
    Box(O+V(0,0,H+5.),{22,W+16,17},Shade(K,.89));
    if(SeasonId==3)
        for(double s:{-1.,1.})Box(O+V(X*.47*s,0,H*.53+20),{Slope*.94,W+3,11},0xf3f7f6,FRotator(-A*s,0,0));
}
void Batch::Window(V O,double W,double H,C K,bool Shutters)
{
    Box(O,{9,W+14,H+10},0xffefce);
    Box(O+V(-6,0,0),{7,W,H},0x285166);
    Box(O+V(-11,0,H*.11),{4,W-4,H*.68},Glass);
    Box(O+V(-14,0,0),{5,4,H},Sail);
    Box(O+V(-14,0,H*.07),{5,W,4},Sail);
    Box(O+V(-6,0,-.5*H-8),{26,W+17,9},Chalk);
    if(Shutters)for(double s:{-1.,1.})
    {
        V Sh=O+V(-3,(W*.65+7)*s,0);
        Box(Sh,{12,W*.27,H+7},K);
        for(int j=-1;j<=1;j++)Box(Sh+V(-6,0,H*.23*j),{4,W*.28,4},Shade(K,.76));
    }
}
void Batch::Door(V O,double W,double H,C K)
{
    Box(O+V(0,0,H*.5),{10,W+23,H+16},TimberBrown);
    Box(O+V(-7,0,H*.5),{8,W,H},K);
    Box(O+V(-13,0,H*.69),{5,W*.68,H*.37},Chalk);
    Box(O+V(-16,0,H*.69),{4,W*.58,H*.28},0x366174);
    for(int i=0;i<3;i++)Box(O+V(-12,(i-1)*W*.27,H*.21),{4,4,H*.34},Shade(K,.81));
    Oval(O+V(-17,W*.32,H*.41),V(6),Saffron,6,3);
    Box(O+V(-15,0,-4),{51,W+38,12},0xc8ac82);
}
void Batch::Sign(V O,int KindId)
{
    Box(O,{13,96,61},TimberBrown);Box(O+V(-9,0,0),{6,86,52},0x23545a);
    V P0=O+V(-14,0,0);
    if(KindId==Bakery||KindId==Market)
    {
        Oval(P0,{6,31,14},Saffron,8,4);
        for(int i=-1;i<=1;i++)Box(P0+V(-6,13.*i,4),{4,4,14},Sail,FRotator(0,0,26));
    }
    else if(KindId==Cafe||KindId==Kitchen)
    {
        Box(P0,{6,35,23},Chalk);Oval(P0+V(0,19,2),V(4,9,8),Chalk,6,3);
        for(double y:{-7.,7.})Box(P0+V(0,y,18),{6,3,11},Sail);
    }
    else if(KindId==Fishery)
    {Oval(P0,{5,23,13},Sail,7,4);Oval(P0+V(0,23,0),{5,8,16},Saffron,5,3);}
    else if(KindId==Station)
    {
        Box(P0+V(0,0,-8),{6,51,12},Chalk);Box(P0+V(0,0,5),{6,31,16},Sail);
        Box(P0+V(0,0,17),{6,4,13},Saffron);
    }
    else if(KindId==Creamery)
    {
        Tube(P0,P0+V(-5,0,0),22,22,Saffron,10);
        for(V Hole:{V(-7,-8,8),V(-7,9,-6),V(-7,6,10)})Oval(P0+Hole,{3,4,4},0xc3812e,6,3);
    }
    else if(KindId==JuiceBar)
    {
        Oval(P0,{5,19,19},Saffron,9,5);Box(P0+V(0,2,22),{5,15,6},Green,FRotator(0,0,25));
    }
    else if(KindId==Loom)
    {
        Box(P0,{6,29,35},0xe89683);
        for(double H:{-20.,20.})Box(P0+V(0,0,H),{6,41,7},Chalk);
    }
    else if(KindId==Workshop)
    {
        Box(P0+V(0,0,-5),{6,7,38},Board,FRotator(0,0,-25));
        Box(P0+V(0,5,14),{7,37,13},Chalk,FRotator(0,0,-25));
    }
    else if(KindId==Cannery)
    {
        Box(P0,{6,30,33},0x80aca6);
        for(double H:{-18.,18.})Box(P0+V(0,0,H),{7,35,6},Sail);
        Oval(P0+V(-5,0,0),{3,11,6},TileRed,7,4);
    }
    else
    {for(int i=-1;i<=1;i++)Box(P0+V(0,i*23.,0),{5,14,22},i==0?Chalk:Saffron,FRotator(0,0,30));}
}
void Batch::House(V O,int K,int Style,int Floors)
{
    auto Save=Frame;Local(O);
    Style=FMath::Clamp(Style,0,int(CountStyles)-1);
    bool Shop=K==Market||K==Bakery||K==Cafe||K==JuiceBar||K==Creamery||K==Kitchen||K==Fishery;
    bool Industrial=K==Warehouse||K==Cannery||K==Workshop||K==Loom;
    bool Tall=K==Apt||K==Inn||K==School||K==Museum||K==Hall;
    const bool Public=K==Clinic||K==Station||K==School||K==Museum||K==Hall;
    int Num=FMath::Clamp((Tall?2:1)+Floors-1,1,4);
    double Width=Industrial?390.:K==Home?314.:355.;
    double Depth=Industrial?334.:K==Home?247.:278.;
    double H=Num*(K==Home?161.:148.)+12;
    double Face=-Depth*.5;
    C Paint=Plaster[Style],Trim=Frames[Style],Top=Tile[Style];
    if(Shop){Top=Plans[K].Tint;Trim=Shade(Top,.78);}
    if(Industrial){Paint=K==Warehouse?0xc88c59:0xc9c2a2;Top=K==Warehouse?0x6c8998:0x4c7079;Trim=0x5a4539;}
    if(K==Clinic){Paint=0xfff4e1;Top=0x3b9990;Trim=0x2a6d70;}
    if(K==Hall){Paint=0xffe6b6;Top=0xc45b41;Trim=0x426f6c;}
    if(K==School){Paint=0xf4deb1;Top=0xc57842;Trim=0x357881;}
    if(K==Museum){Paint=0xf0e4c4;Top=0x588f91;Trim=0x457271;}
    if(K==Station){Paint=0xf6edcd;Top=0x377a91;Trim=0x2a6477;}
    if(K==Inn){Paint=0xffe6bf;Top=Style==1?0xa55f48:0xd26748;Trim=0x498d87;}
    if(K==Bakery){Paint=0xf1d5ab;Top=0xbf6c4a;Trim=0x597a70;}
    if(K==Creamery){Paint=0xf6ead0;Top=0xb7bba1;Trim=0x679592;}
    if(K==JuiceBar){Paint=0xead7ab;Top=0xd3985c;Trim=0x648b5e;}
    if(K==Cafe){Paint=0xead9bc;Top=0x548c80;Trim=0x416c67;}
    if(K==Kitchen){Paint=0xe5dbbc;Top=0x477d8b;Trim=0x3f6d73;}
    Box({0,0,7},{Depth+23,Width+19,22},0xa19079);
    Box({0,0,17},{Depth+15,Width+12,9},0xc2b297);
    Box({0,0,H*.5+13},{Depth,Width,H},Paint);
    for(double s:{-1.,1.})
    {
        for(double d:{-1.,1.})Box({s*Depth*.5,d*Width*.5,H*.5+11},{15,14,H+5},Style==1||Style==2||Industrial?TimberBrown:Chalk);
        for(int j=0;j<Num;j++)
        {
            double z=18.+(j+1)*H/Num;
            Box({0,0,z-6.},{Depth+12,Width+11,13},Industrial?TimberBrown:Trim);
            for(double x:{-1.,1.})
            {
                auto Tmp=Frame;
                Local({x*Depth*.23,s*(Width*.5+2),z-H/(2*Num)},FRotator(0,s* -90.,0));
                Window(V::ZeroVector,46,67,Trim,false);
                Frame=Tmp;
                if((K==Apt||K==Home||K==Inn)&&x<0)
                {
                    Local({Depth*.5+2,s*Width*.304,z-H/(2*Num)},FRotator(0,180,0));
                    Window(V::ZeroVector,K==Home?45.:51.,K==Home?61.:68.,Trim,K==Home&&Style!=3);
                    if(K==Home||K==Inn)WindowCurtains(*this,V::ZeroVector,K==Home?45.:51.,K==Home?61.:68.,K==Inn?0xe3bc99:0xc6bb9d);
                    if(j==0&&K==Home)WindowPlanter(*this,{-15,0,-47},Wood,s<0?2:4);
                    Frame=Tmp;
                }
            }
            if(Industrial&&j==0)continue;
            Window({Face-1,s*Width*.304,z-H/(2*Num)},Shop&&j==0?74:51,Shop&&j==0?80:68,Trim,!Shop&&!Tall&&!Public);
            if(K==Home||K==Inn)WindowCurtains(*this,{Face-1,s*Width*.304,z-H/(2*Num)},51,68,K==Inn?0xe6bda1:0xd2bc96);
            if(j==0&&!Shop&&!Tall&&!Public)
            {
                Box({Face-14,s*Width*.304,57},{23,68,20},Wood);
                for(int i=-1;i<=1;i++)Oval({Face-16,s*Width*.304+21*i,73},{13,13,12},i?0x86a039:0xf57f72,5,3);
            }
        }
    }
    if(Style==1||Industrial)
        for(int j=0;j<9;j++)Box({Depth*.5,Width*(j-4)*.104,H*.5},{9,7,H},TimberBrown);
    if(Industrial)
    {
        for(int j:{-1,1})
        {
            Box({Face-3,j*85.,88},{9,155,141},K==Cannery?0x6d9393:0x6a5041);
            if(K==Cannery)
                for(int a=-4;a<=4;a++)Box({Face-10,j*85.,88.+a*14.},{7,142,7},a%2?0x8faaa5:0x567c7e);
            else if(K==Loom)
            {
                Window({Face-9,j*85.,112},117,72,0x578e91,false);
                Box({Face-12,j*85.,45},{6,124,33},0xd2ad79);
            }
            else
            {
                for(int a=-2;a<=2;a++)Box({Face-10,j*85.+a*27,88},{8,23,130},Wood);
                for(int a:{-1,1})Beam({Face-17,j*85.-63.,88.+a*57.},{Face-17,j*85.+63.,88.-a*57.},11,10,Chalk);
            }
        }
        if(K==Warehouse)
        {
            Crate({Face-48,-105,17},.93);Crate({Face-50,-27,17},.83);Barrel({Face-56,112,17},.83);
            GrainSack(*this,{Face-53,43,17},.83);GrainSack(*this,{Face-8,174,18},.72);
        }
        if(K==Workshop)
        {
            for(int I=0;I<5;++I)Box({Face-46,-87,24.+I*13},{84,156-I*9.,11},I%2?Board:Wood);
            for(double Y:{56.,137.})for(double X:{Face-63,Face-22})Box({X,Y,34},{8,8,47},TimberBrown);
            Box({Face-44,96,59},{69,115,10},Board);
            Tube({Face-80,97,66},{Face-87,97,66},27,27,0xb2b9ae,14);
            Tube({Face-89,97,66},{Face-92,97,66},7,7,TileRed,9);
            Box({Face-43,96,68},{59,49,9},Wood);
            Sign({Face-17,155,204},Workshop);
        }
        if(K==Loom)
        {
            const C Fabric[]={0x638eae,0xe1998c,0xd9b750,0x6e9f87};
            for(double Y:{-138.,138.})Box({Face-53,Y,53},{10,10,82},TimberBrown);
            Box({Face-53,0,92},{13,288,10},Board);
            for(int I=0;I<4;++I)
            {
                const double Y=-104.+I*69.;
                Tube({Face-54,Y-22,57},{Face-54,Y+22,57},21,21,Fabric[I],9);
                Tube({Face-54,Y-26,57},{Face-54,Y-23,57},24,24,Chalk,9);
                Tube({Face-54,Y+23,57},{Face-54,Y+26,57},24,24,Chalk,9);
                Box({Face-42,Y,105},{8,49,47},Fabric[I]);
            }
            Sign({Face-16,0,204},Loom);
        }
        if(K==Cannery)
        {
            for(int I=0;I<4;++I)
            {
                const double Y=-126.+I*83.;
                Drum({Face-54,Y,17},23,23,56,I%2?0x8ba8a2:0x678e8c,10);
                for(double Z:{24.,64.})Drum({Face-54,Y,Z},24,24,5,Chalk,10);
                Box({Face-79,Y,45},{5,31,21},I%2?Saffron:TileRed);
            }
            Sign({Face-16,0,206},Cannery);
        }
    }
    else
    {
        Door({Face-1,0,20},63,117,Trim);
        for(int j=1;j<Num;j++)Window({Face-1,0,18.+(j+.5)*H/Num},58,63,Trim,false);
        if(!Shop&&!Tall&&!Public)
        {
            Box({Face-32,0,16},{66,141,14},Wood);
            Box({Face-57,0,9},{66,169,10},Board);
            for(double s:{-1.,1.})Box({Face-52,63*s,83},{8,9,131},TimberBrown);
            Box({Face-31,0,154},{84,167,12},Top,FRotator(12,0,0));
        }
    }
    if(Industrial&&K==Workshop)
    {
        for(int I=0;I<3;++I)
        {
            const double X=-179.+I*119.;
            Beam({X,0,H+23},{X+116,0,H+89},Width+31,13,Top);
            Box({X+114,0,H+57},{9,Width+20,64},0x709e9c);
            for(int J=-4;J<=4;++J)Box({X+108,J*44.,H+57},{8,6,65},Chalk);
            for(double Side:{-1.,1.})Tri({X,Side*(Width*.5+9),H+23},{X+115,Side*(Width*.5+9),H+23},{X+115,Side*(Width*.5+9),H+87},Paint);
        }
    }
    else if(Industrial&&(K==Loom||K==Cannery))
    {
        Roof({0,0,H+24},Width+34,Depth+36,K==Loom?67.:57.,Top,Style);
        Box({0,0,H+94},{106,Width-23,51},K==Loom?0x91b5b1:0xa8bab0);
        for(int I=-4;I<=4;++I)
        {
            Box({-56,I*39.,H+97},{9,5,39},Chalk);
            Box({56,I*39.,H+97},{9,5,39},Chalk);
        }
        Roof({0,0,H+121},Width-3,126,31,Top,Style);
    }
    else if(K==JuiceBar)
    {
        Box({0,0,H+29},{Depth+35,Width+31,17},Top,FRotator(-7,0,0));
        for(int I=-5;I<=5;++I)Box({0,I*35.,H+40},{Depth+34,4,5},0xe3b97d,FRotator(-7,0,0));
        Box({118,0,H+50},{14,Width+33,17},TimberBrown);
        for(double Y:{-144.,144.})Box({93,Y,H+62},{47,15,39},Chalk);
        Box({66,0,H+63},{71,112,18},0xd6aa6c,FRotator(-7,0,0));
    }
    else if(K==Apt||(Style==3&&!Industrial&&!Public&&K!=Inn&&!Shop))
    {
        Box({0,0,H+23},{Depth+35,Width+28,23},Top);
        Box({0,0,H+42},{Depth+24,Width+18,16},Chalk);
        Box({0,0,H+52},{Depth-15,Width-16,7},0x728995);
        Box({43,-70,H+76},{80,92,49},Sail);
        Box({43,-70,H+103},{73,82,6},Dark);
        if(K==Apt)
        {
            for(double Side:{-1.,1.})
            {
                Box({Side*(Depth*.5+6),0,H+67},{10,Width+22,37},Chalk);
                Box({0,Side*(Width*.5+6),H+67},{Depth+21,10,37},Chalk);
            }
            Tube({-64,-119,H+74},{-64,104,H+74},2,2,TimberBrown,5);
            for(int I=0;I<4;++I)Box({-64,-79.+I*49,H+51},{4,34,43},I%2?0x83afb3:0xefc38b);
        }
    }
    else
    {
        Roof({0,0,H+24},Width+44,Depth+49,K==Creamery?107.:K==Cafe?66.:K==Kitchen?74.:K==Museum?64.:K==School?73.:Style==2?78.:K==Home?94.:87.,Top,Style);
        if(K==Home||K==Inn||K==Bakery)
        {
            Box({69,Width*.29,H+104},{39,44,135},0xba6847);
            Box({69,Width*.29,H+172},{52,55,18},Chalk);
            Box({69,Width*.29,H+182},{34,35,6},Dark);
        }
        if(K==Bakery)
        {
            Box({69,Width*.29,H+90},{53,57,174},0xaa6747);
            for(int Row=0;Row<5;++Row)for(int I=0;I<2;++I)
                Box({41,Width*.29-17+I*34.,H+23+Row*31.},{3,30,3},0xc38b66);
            Box({69,Width*.29,H+182},{67,69,15},Chalk);
            Box({69,Width*.29,H+192},{41,43,7},Dark);
        }
        if(K==Creamery)
        {
            Box({0,0,H+144},{89,137,49},0xe8e1c0);
            for(double X:{-46.,46.})for(int I=-2;I<=2;++I)
                Box({X,I*23.,H+146},{8,17,5},0x6b938b);
            Roof({0,0,H+174},160,114,39,0x70a19a,Style);
            Drum({0,0,H+216},4,4,18,Chalk,6);
            Box({0,0,H+236},{9,65,5},TimberBrown);
        }
        if(K==Cafe)
        {
            Box({-72,0,H+83},{95,88,65},Paint);
            Window({-123,0,H+91},49,43,Trim,false);
            const auto RoofFrame=Frame;Local({-72,0,H+119},FRotator(0,90,0));
            Roof(V::ZeroVector,117,111,45,Top,Style);Frame=RoofFrame;
            Drum({90,117,H+71},13,13,70,0x678c80,9);
            Drum({90,117,H+139},23,9,13,0x56786b,9);
        }
        if(K==Kitchen)
        {
            Box({35,0,H+82},{88,119,30},0x789a9b);
            Box({35,0,H+112},{71,95,51},0x496c70);
            for(int I=-2;I<=2;++I)Box({-3,I*17.,H+114},{7,9,29},0x9cb3aa);
            Box({35,0,H+142},{109,137,12},0x355c65);
            Tube({66,88,H+91},{66,88,H+179},15,15,0x56797b,10);
            Drum({66,88,H+179},23,23,7,Chalk,10);
        }
    }
    if(Shop)
    {
        C Awning=K==Market?0xe66543:K==Bakery?0xeaa039:Top;
        if(K==JuiceBar)
        {
            for(double Y:{-170.,170.})
            {
                const double PostTop=Y<0?194.:162.;
                Box({Face-83,Y,PostTop*.5+7},{9,9,PostTop-14},TimberBrown);
            }
            Beam({Face-81,-170,194},{Face-81,170,159},9,10,Board);
            const V BackA(Face-7,-170,210),BackB(Face-7,170,178),FrontA(Face-93,-170,194),FrontB(Face-93,170,157),Sag(Face-63,5,169);
            Tri(BackA,FrontA,Sag,0xe8b558);Tri(BackA,Sag,BackB,0xf2ddad);
            Tri(BackB,Sag,FrontB,0xe5ad55);Tri(FrontA,FrontB,Sag,0xf3d99c);
            Tri(Sag,FrontA,BackA,0xe8b558);Tri(BackB,Sag,BackA,0xf2ddad);
            Tri(FrontB,Sag,BackB,0xe5ad55);Tri(Sag,FrontB,FrontA,0xf3d99c);
        }
        else if(K==Creamery)
        {
            for(double Y:{-109.,109.})
            {
                Box({Face-30,Y,156},{73,96,9},Chalk,FRotator(18,0,0));
                Box({Face-65,Y,142},{7,98,13},0x7da7a0);
                for(double Side:{-1.,1.})Beam({Face-8,Y+Side*43,128},{Face-59,Y+Side*43,147},5,5,Trim);
            }
        }
        else if(K==Cafe)
        {
            for(double Y:{-111.,111.})
            {
                for(int I=-1;I<=1;++I)
                {
                    Box({Face-31,Y+I*30.,155},{78,30,8},I==0?Sail:0x6b9a8c,FRotator(14,0,0));
                    Box({Face-69,Y+I*30.,138},{7,30,17},I==0?Sail:0x6b9a8c);
                }
                for(double Side:{-1.,1.})Beam({Face-8,Y+Side*42,133},{Face-61,Y+Side*42,149},4,5,Trim);
            }
        }
        else if(K==Kitchen)
        {
            Box({Face-45,0,157},{108,351,13},Board,FRotator(9,0,0));
            for(int I=-5;I<=5;++I)Box({Face-45,I*32.,163},{107,3,4},TimberBrown,FRotator(9,0,0));
            for(double Y:{-165.,165.})
            {
                Box({Face-87,Y,81},{10,10,147},0x587a73);
                Beam({Face-87,Y,109},{Face-47,Y,154},6,7,Chalk);
            }
            for(int I=-2;I<=2;++I)Box({Face-91,I*59.,128},{8,53,40},I%2?0x648b84:0x476e70);
        }
        else for(int j=-5;j<=5;j++)
        {
            C K0=j%2?Awning:Sail;
            Box({Face-47,32.*j,151},{107,32.3,9},K0,FRotator(17,0,0));
            Box({Face-95,32.*j,123},{8,32.3,23},K0);
            Oval({Face-95,32.*j,112},{5,16,6},K0,6,3);
        }
        if(K==Market||K==Bakery||K==Fishery)for(int s:{-1,1})Box({Face-86,165.*s,71},{8,8,137},TimberBrown);
        if(K==Market)
        {
            Crate({Face-59,-121,15},.96,K==Market?0xe85333:0xf4b53b);
            Crate({Face-57,-51,15},.78,K==Market?0x82b645:0xc66b65);
        }
        else if(K==Bakery)
        {
            Crate({Face-59,-121,15},.96);Crate({Face-57,-51,15},.78);
            for(int I=0;I<4;++I)
            {
                Oval({Face-59,-147.+I*18,61},{22,7,8},0xe8b15d,7,4);
                for(int J=-1;J<=1;++J)Box({Face-67+J*8.,-147.+I*18,68},{3,8,2},Chalk,FRotator(0,20,0));
            }
            Box({Face-51,93,51},{64,114,65},0xb68350);
            Box({Face-55,93,87},{76,121,9},Board);
            for(int I=0;I<3;++I)LoafModel(*this,{Face-56,56.+I*36,99},.67);
            GrainSack(*this,{91,-181,18},.64);
            Box({39,-207,40},{111,65,66},0xb47852);
            Oval({39,-207,85},{58,33,43},0xd4ae7c,12,6,.04);
            Tube({-22,-207,72},{-28,-207,72},25,25,0x71503e,12);
            Tube({-29,-207,69},{-33,-207,69},18,18,0x352e27,12);
            Box({-28,-207,54},{9,37,24},0x352e27);
            Box({-25,-207,44},{57,55,9},0xb29778);
            for(int I=-1;I<=1;++I)Box({-34,-207+I*10.,61},{4,6,16},I%2?0xe9ad50:0xca7750,FRotator(0,0,I*17.));
            Box({69,-207,134},{29,33,112},0xaa714e);
            Box({69,-207,193},{43,44,12},Chalk);
            Beam({-36,-185,23},{-36,-124,99},4,5,TimberBrown);
            Oval({-36,-118,103},{4,14,18},Board,8,4);
        }
        else if(K==Creamery)
        {
            for(double Y:{-130.,-65.})
            {
                Drum({Face-56,Y,16},23,23,48,0xc1c9b7,10);
                Drum({Face-56,Y,64},23,15,11,Chalk,10);
                Drum({Face-56,Y,75},16,16,5,0x668b8d,10);
                for(double Side:{-1.,1.})Tube({Face-56,Y+Side*22,55},{Face-56,Y+Side*29,61},4,4,Dark,6);
            }
            Box({Face-53,1,43},{63,57,11},Board);
            Drum({Face-53,1,49},23,23,18,Saffron,12);
            for(double Y:{-17.,17.})Box({Face-53,Y,26},{8,8,40},TimberBrown);
            Box({Face-48,112,44},{76,119,55},0x72908a);
            Box({Face-48,112,73},{84,125,7},Chalk);
            CheeseModel(*this,{Face-48,88,78},.76);
            CheeseModel(*this,{Face-48,137,78},.62);
            for(double Y:{55.,169.})
            {
                Box({Face-85,Y,96},{5,5,43},Chalk);
                Box({Face-9,Y,96},{5,5,43},Chalk);
                Box({Face-47,Y,119},{81,6,6},Chalk);
            }
            Box({Face-48,112,120},{83,121,6},0x85aaa3);
            for(int I=0;I<4;++I)Box({Face-87,68.+I*29,95},{3,2.5,36},Chalk);
            for(double Y:{79.,127.})Box({Face-89,Y,93},{2,21,23},0xb7d0bd);
            for(double Z:{79.,111.})Box({Face-89,112,Z},{3,118,3},Chalk);
            Box({69,-209,11},{119,57,8},Board);
            for(double X:{38.,101.})
            {
                Drum({X,-209,15},21,21,60,0x9baea3,12);
                Drum({X,-209,74},21,13,12,Chalk,12);
                Drum({X,-209,87},14,14,6,0x71978e,12);
            }
        }
        else if(K==JuiceBar)
        {
            const auto CounterFrame=Frame;Local({0,-170,0});
            Box({Face-52,83,53},{75,168,77},0xbb9662);
            for(int I=-2;I<=2;++I)Box({Face-92,83+I*30.,52},{5,25,67},I%2?0xd2ae76:0xdabd87);
            Box({Face-51,83,96},{86,177,10},Board);
            Drum({Face-55,37,102},18,18,8,0x7a8b72,10);
            Drum({Face-55,37,110},14,14,11,Chalk,10);
            Drum({Face-55,37,121},10,1,20,Saffron,10);
            Box({Face-30,37,134},{8,8,61},0x648178);
            Beam({Face-30,37,158},{Face-60,37,158},7,7,0x648178);
            Oval({Face-66,37,158},V(5),Wood,6,3);
            for(int I=0;I<3;++I)
            {
                Drum({Face-54,88.+I*25,103},8,9,27,I%2?0xe8c881:0xeec16c,10);
                Drum({Face-54,88.+I*25,130},10,10,3,Chalk,10);
                Tube({Face-54,88.+I*25,133},{Face-58,88.+I*25,147},1.5,1.5,0x6e9677,4);
            }
            Oval({Face-54,159,113},{18,18,15},0x8ca762,10,5);
            for(int I=-2;I<=2;++I)Tube({Face-54+I*5.,145,112},{Face-54+I*4.,174,112},1,1,0xb5be7e,4,false);
            Frame=CounterFrame;
            Box({79,-202,11},{68,75,8},Board);
            Box({-7,-204,11},{63,71,8},Board);
            Crate({79,-202,15},.76,0xe6b746);
            Crate({-7,-204,15},.71,0x87a957);
        }
        else if(K==Kitchen)
        {
            Drum({Face-56,-119,20},29,31,41,0x779395,12);
            Drum({Face-56,-119,63},33,9,12,Chalk,12);
            Oval({Face-56,-119,80},V(6),Dark,7,3);
            for(double Y:{-154.,-84.})Box({Face-56,Y,53},{15,13,7},Dark);
            Crate({Face-57,-42,15},.82,0xf2863d);
            FishBoard(*this,{Face-54,97,62},.90);
            for(double Y:{54.,140.})for(double X:{Face-76,Face-32})Box({X,Y,38},{6,6,43},TimberBrown);
            for(int I=0;I<4;++I)Box({42.+I*29.,-Width*.5-14,91},{3,5,116},0xc2b18b,FRotator(0,0,10));
            for(int I=0;I<6;++I)Box({84,-Width*.5-17,43.+I*19.},{119,4,3},0xc2b18b);
            for(double Y:{-203.,-184.})
            {
                Drum({110,Y,25},7,7,33,0xc9aa73,8);
                Oval({110,Y,60},{7,7,12},Saffron,8,4);
            }
            Oval({Face-57,-119,97},{5,5,9},0xe4dcc0,7,4);
            Oval({Face-51,-118,112},{7,6,10},0xe8e1ca,7,4);
            Oval({Face-56,-114,130},{8,7,11},0xeee7d2,7,4);
            Beam({Face-51,-74,20},{Face-51,-74,82},5,5,Wood);
            Tube({Face-51,-74,91},{Face-56,-74,91},10,10,0x829390,10);
        }
        else if(K==Fishery)
        {
            Box({Face-54,-99,29},{69,127,24},Board);
            for(int I=0;I<4;++I)
            {
                const double Y=-144.+I*30.;
                Oval({Face-56,Y,47},{23,9,7},I%2?0x77b3bc:0xa9bfc1,8,4);
                Oval({Face-33,Y,47},{7,13,5},0x6194a3,6,3);
                Oval({Face-72,Y-2,51},V(2),Dark,5,3);
            }
            for(int I=0;I<5;++I)Box({42.+I*23.,-Width*.5-11,91},{3,7,111},0xa8996f,FRotator(0,0,13));
            for(int I=0;I<6;++I)Box({87,-Width*.5-15,43.+I*18.},{117,5,3},0xa8996f);
            for(double Y:{22.,62.})
            {
                Oval({Face-57,Y,46},{19,19,26},Y<40?Chalk:TileRed,9,5);
                Tube({Face-57,Y,71},{Face-57,Y,84},4,4,TimberBrown,5);
            }
        }
        Sign({Face-42,K==Bakery?130.:113.,K==Creamery?232.:211.},K);
        if(K==Cafe)
        {
            for(double Y:{-111.,111.})
            {
                Drum({Face-64,Y,13},6,6,45,Dark,8);
                Drum({Face-64,Y,59},28,28,6,Board,14);
                Drum({Face-64,Y,65},11,11,3,Chalk,10);
                Drum({Face-64,Y,69},6.5,7,13,Sail,10);
                Tube({Face-64,Y+8,74},{Face-64,Y+13,77},2.1,2.1,Sail,6);
                Box({Face-52,Y-12,68},{13,9,5},0xbe9459);
                ShopChair(*this,{Face-63,Y-44,15},90,0xb89362);
                ShopChair(*this,{Face-63,Y+44,15},-90,0xb89362);
            }
            const auto MenuFrame=Frame;Local({Face-63,1,17},FRotator(0,0,0));
            for(double Side:{-1.,1.})Beam({Side*15,0,0},{0,0,68},5,5,TimberBrown);
            Box({-6,0,47},{7,48,57},Wood,FRotator(10,0,0));
            Box({-11,0,49},{3,38,43},0x355a50,FRotator(10,0,0));
            for(int I=0;I<3;++I)Box({-16,-4+I*3.,60.-I*10},{2,25-I*4.,2},Chalk);
            Frame=MenuFrame;
        }
    }
    if(K==Inn||K==Apt)
    {
        for(int i=1;i<Num;i++)
        {
            double h=22.+i*H/Num;
            if(K==Inn)
            {
                Box({Face-24,0,h},{61,Width+13,12},Chalk);
                FenceModel({Face-49,-Width*.5,h},{Face-49,Width*.5,h},7,Chalk);
                for(double Y:{-160.,-55.,55.,160.})Box({Face-49,Y,h*.5},{9,9,h},Trim);
                if(i==1)
                {
                    const C Fabric=Style%2?0xd7ba91:0x91b1a3;
                    Box({Face-53,-91,h+37},{4,71,43},Fabric,FRotator(0,0,3));
                    for(int Stripe=-2;Stripe<=2;++Stripe)Box({Face-56,-91+Stripe*12.,h+37},{2,4,41},0xe8d5b1,FRotator(0,0,3));
                    Box({Face-56,-91,h+19},{3,74,4},0xd1b08c);
                    for(double Y:{-154.,112.})WindowPlanter(*this,{Face-51,Y,h+21},Wood,Y<0?1:4);
                    ShopChair(*this,{Face-21,136,h+5},0,Board);
                }
            }
            else for(double Side:{-1.,1.})
            {
                Box({Face-29,Side*Width*.304,h},{73,109,13},Chalk);
                Box({Face-64,Side*Width*.304,h+29},{7,109,48},0x82aaa6);
                Box({Face-65,Side*Width*.304,h+57},{9,115,7},Trim);
                for(double Y:{-52.,52.})Box({Face-64,Side*Width*.304+Y,h+30},{8,8,62},Chalk);
                Box({Face-71,Side*Width*.304,h+13},{19,65,16},Wood);
                for(int J=-1;J<=1;++J)Flowers({Face-71,Side*Width*.304+J*18,h+21},.4,J?TileRed:Sail,J+2);
            }
        }
        if(K==Inn)for(double Y:{-101.,101.})
        {
            Box({-73,Y,H+87},{71,66,58},Paint);
            Window({-112,Y,H+88},40,39,Trim,false);
            Roof({-73,Y,H+118},86,91,31,Top,Style);
        }
    }
    if(K==Home)HomeLife(*this,Depth,Width,Style);
    if(K==Hall||K==Museum)
    {
        const double Porch=K==Museum?179.:155.;
        for(double y:{-124.,-43.,43.,124.})
        {
            Drum({Face-39,y,13},12,11,Porch,Chalk);
            Drum({Face-39,y,13},18,18,9,0xd2c3a1);
            Drum({Face-39,y,Porch+9},17,17,9,Chalk);
        }
        Box({Face-43,0,Porch+25},{97,325,16},Chalk);
        Box({Face-36,0,13},{94,331,15},0xcdaf93);
        Roof({Face-35,0,Porch+37},342,119,K==Museum?61.:43.,Top,Style);
        if(K==Museum)
        {
            Drum({31,0,H+69},83,83,22,Chalk,14);
            Oval({31,0,H+106},{79,79,67},0x73a5a0,14,7);
            Drum({31,0,H+161},12,10,22,Chalk,8);
            Oval({31,0,H+187},V(9),Saffron,7,4);
            Tube({Face-101,0,242},{Face-107,0,242},27,27,Chalk,12);
            Beam({Face-112,0,215},{Face-112,0,263},5,5,Trim);
            Beam({Face-112,-22,237},{Face-112,22,237},5,5,Trim);
            for(double Side:{-1.,1.})Beam({Face-112,0,216},{Face-112,Side*19,227},6,5,Trim);
        }
        else
        {
            Box({-48,0,H+144},{103,112,174},Paint);
            for(double Side:{-1.,1.})Box({-48,Side*57,H+144},{109,9,178},Chalk);
            Tube({-103,0,H+166},{-111,0,H+166},39,39,Trim,16);
            Tube({-112,0,H+166},{-114,0,H+166},33,33,Chalk,16);
            Beam({-117,0,H+166},{-117,0,H+190},5,5,Dark);
            Beam({-118,0,H+166},{-118,18,H+155},5,5,Dark);
            Roof({-48,0,H+237},142,137,56,Top,Style);
            Drum({-48,0,H+296},4,4,74,Wood,6);
            Box({-48,26,H+348},{4,59,31},TileRed);
        }
    }
    if(K==School)
    {
        for(double Y:{-55.,55.})Box({Face-43,Y,83},{12,12,143},Chalk);
        Roof({Face-32,0,159},159,101,37,Top,Style);
        Box({33,0,H+99},{81,78,14},Chalk);
        for(double X:{8.,58.})for(double Y:{-26.,26.})Box({X,Y,H+133},{8,8,61},Chalk);
        Drum({33,0,H+110},16,21,23,Saffron,9);
        Drum({33,0,H+106},24,21,6,Saffron,9);
        Roof({33,0,H+166},105,103,39,Top,Style);
        Box({33,0,H+219},{5,5,32},TimberBrown);
        Box({33,23,H+225},{5,49,29},TileRed);
        Bench({Face-51,-125,13},.7);
        Box({Face-42,129,64},{12,77,77},TimberBrown);
        Box({Face-51,129,70},{5,63,53},0x315f59);
        for(int I=0;I<3;++I)Box({Face-55,115+I*14.,78},{3,8,4},Chalk);
        for(int I=-1;I<=1;++I)Box({Face-52,0,17.+I*3},{89+I*15.,137+I*19.,8},0xc9b698);
    }
    if(K==Clinic)
    {
        Box({Face-18,0,H+57},{15,93,24},0xd54d3b);
        Box({Face-19,0,H+57},{16,24,93},0xd54d3b);
        Box({Face-42,0,151},{97,155,12},0x3b9990,FRotator(9,0,0));
        Beam({Face-17,0,20},{Face-91,0,10},112,10,0xb9b99f);
        for(double Side:{-1.,1.})
        {
            Beam({Face-17,Side*59,47},{Face-91,Side*59,37},5,5,Chalk);
            Box({Face-79,Side*59,24},{5,5,40},Chalk);
            Box({Face-33,Side*133,27},{63,51,31},0xc79f76);
            Flowers({Face-33,Side*133,46},.72,0xe5a08c,Side>0?1:2);
        }
    }
    if(K==Cannery||K==Workshop)for(int i:{-1,1})
    {
        Drum({106,76.*i,H+53},36,25,197,0xa4563d);
        for(int j=0;j<3;j++)Drum({106,76.*i,H+114.+j*52},34-j*2,34-j*2,15,0xfce2b3);
    }
    if(K==Station)
    {
        for(double Y:{-146.,146.})Box({Face-69,Y,98},{12,12,165},Chalk);
        Roof({Face-35,0,188},347,119,44,Top,Style);
        Sign({Face-18,0,269},Station);
        Drum({72,142,H+95},4,4,136,TimberBrown,6);
        Box({72,166,H+204},{5,57,36},TileRed);
        Tube({Face-76,-123,94},{Face-83,-123,94},25,25,Chalk,12);
        Tube({Face-84,-123,94},{Face-87,-123,94},16,16,Top,12);
    }
    Frame=Save;
}
void Batch::Build(const FTIPlace& B,int Island,int RoadMask)
{
    auto K=B.Kind;
    if(K<0||K>=CountKinds)return;
    const int Style=FMath::Clamp(B.Style,0,int(CountStyles)-1);
    double h=2;
    Set(WorldAt(Island,Pt(B.Cell),h),B.Turn*90.);
    const C Accent=Plans[K].Tint;
    V Zero=V::ZeroVector;
    if(B.Hours&&!B.Upgrade)
    {
        Box({0,0,5},{388,385,17},0xb89164);
        for(double x:{-162.,162.})for(double y:{-162.,162.})
        {
            Box({x,y,104},{15,15,206},Wood);
            for(double z:{55.,158.})Box({x,0,z},{14,362,17},Board);
            Beam({x,y,165},{x,-y,33},10,10,Wood);
        }
        for(double y:{-162.,162.})Box({0,y,186},{340,13,15},TimberBrown);
        for(int i=0;i<5;i++)Box({24,103,19.+i*12},{251,63,10},Board);
        Crate({-98,-117,16},1.);Barrel({7,-57,16},.9);Sign({-176,0,99},K);
        return;
    }
    if(IsRoad(K))
    {
        Set(WorldAt(Island,Pt(B.Cell),5));
        C Path=B.Level>1?0xc1baac:Island==1?0xd9ab67:0xe5c28c;
        Box({0,0,1},{280,280,9},Path);
        for(int j=0;j<4;j++)
        {
            V d(Cardinal[j].X,Cardinal[j].Y,0);
            if(RoadMask&(1<<j))
            {
                Box(d*194.+V(0,0,1),{j%2?280.:112.,j%2?112.:280.,8},Path);
                V r=V::CrossProduct(d,V::UpVector);
                for(int s:{-1,1})for(int a=0;a<2;a++)
                {
                    double t=167.+a*56;
                    Box(d*t+r*s*136.+V(0,0,5),{j%2?12.:51.,j%2?51.:12.,8},0xbb945e);
                }
            }
            else Box(d*139.+V(0,0,6),{j%2?283.:14.,j%2?14.:283.,7},0xc7a267);
        }
        for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)
            Box({x*87.,y*85.+((x+1)%2)*7,6},{81,81,2},Shade(Path,.94+Noise(x,y,B.Id)*.17),FRotator(0,(x+y)*1.25,0));
        if(K==Lamp)Lantern({-165,135,2});
        if(K==Stop)
        {
            Bench({17,-149,3},.9);
            for(double x:{-87.,87.})Box({x,-174,83},{9,10,157},Dark);
            Box({0,-160,169},{220,109,15},Blue);
            Box({0,-174,104},{180,7,76},Chalk);
        }
        return;
    }
    if(K==Field||K==Farm||K==Greenhouse)
    {
        Box({0,0,7},{448,453,26},B.WaterDay<0?0x96603e:0x6c4935);
        int Type=FMath::Clamp(B.Crop,0,5);
        bool Auto=K!=Field;
        double Phase=Auto?.95:FMath::Clamp(double(B.Growth)/(2*GrowHours[Type]),.14,1.);
        for(int i=0;i<6;i++)
        {
            Box({0,68.*i-170.,25},{416,55,15},B.WaterDay<0?0xb87949:0x875437);
            if(B.Crop>=0)for(int j=0;j<6;j++)
                if(K!=Farm||i<4||j<4)Crop({j*67.-166.,68.*i-170.,31},Type,Phase,(i*13+j*7)%11);
        }
        for(double s:{-1.,1.})
        {
            Box({0,s*220,22},{447,12,17},Board);Box({s*220,0,22},{12,436,17},Wood);
        }
        if(Auto)
        {
            FenceModel({204,-204,7},{204,204,7});
            for(int i=0;i<2;i++)Crate({-166,-158.+i*78,35},.9,Goods[Type].Shade);
            Box({176,-173,128},{8,8,245},TimberBrown);
            Box({176,-173,227},{12,117,6},Wood);Box({176,-173,198},{42,71,74},TileRed);
            Oval({176,-173,259},V(29),Board,6,4);Drum({176,-173,276},56,25,20,Saffron,8);
        }
        if(K==Farm)
        {
            Box({158,141,77},{92,106,103},0xc9854a);
            Box({109,141,73},{8,54,88},0x81573e);
            Beam({103,118,34},{103,164,112},7,7,Chalk);
            Beam({103,118,112},{103,164,34},7,7,Chalk);
            Roof({158,141,136},129,119,43,TileRed,Style);
            GrainSack(*this,{75,174,32},.67);
        }
        if(K==Greenhouse)
        {
            for(int i=0;i<4;i++)
            {
                const double y=-208+i*138.;
                for(int s:{-1,1}){Box({210.*s,y,98},{9,9,191},Chalk);Beam({210.*s,y,194},{0,y,294},10,11,Chalk);}
            }
            for(int I=0;I<3;++I)
            {
                const double Y=-202.+I*138.;
                Quad({4,Y,294},{205,Y,196},{205,Y+125,196},{4,Y+125,294},0xb5d3be);
                Box({210,Y+62,112},{5,122,145},0xa2c9b7);
                Beam({-207,Y+5,196},{-10,Y+5,290},9,7,0xcce1c8);
                Beam({-207,Y+120,196},{-10,Y+120,290},9,7,0xcce1c8);
            }
            Box({0,0,295},{11,430,11},Sail);
            for(double Side:{-1.,1.})Box({Side*43,-216,97},{8,10,177},Chalk);
            Box({0,-216,184},{94,10,10},Chalk);
            Box({0,-221,104},{81,7,8},Chalk);
            Box({-29,-225,100},{5,7,17},TimberBrown);
        }
    }
    else if(K==Grove||K==Orchard||K==Park||K==Garden||K==Fountain)
    {
        if(K==Park)
        {
            Box({0,0,6},{420,425,16},0xa0b47a);
            Box({0,-45,17},{416,73,7},0xddc79b);
            Box({0,33,17},{71,334,7},0xddc79b);
            Drum({72,33,19},65,64,18,Chalk,12);Disk({72,33,39},54,0x72b7af,12);
            for(int I=0;I<5;++I)Oval({48.+I*11.,28+FMath::Sin(I*1.3)*20,42},{11,8,3},0x7ca057,6,3);
            Bench({-116,-130,20},.73);Bench({113,-130,20},.73);
            TreeModel({103,109,15},.60,0,TileSeed%7);
            TreeModel({-112,117,15},.56,0,(TileSeed+3)%7);
            Lantern({-172,-32,15},.75);
        }
        if(K==Fountain)
        {
            Drum(Zero,194,194,14,0xe3c28f,16);Drum({0,0,14},104,108,41,Chalk,14);
            Disk({0,0,57},93,0x62cec6,14);Drum({0,0,52},29,19,102,0xb0ada0,8);
            Drum({0,0,132},48,64,27,Sail,10);Disk({0,0,161},58,0x62ccc9,10);
            Oval({0,0,179},V(18),Saffron);
            Bench({143,0,16},.78);
            Lantern({-141,107,0},.8);
        }
        if(K==Orchard||K==Grove)
        {
            int TreeIndex=0;
            for(int s:{-1,1})for(int d:{-1,1})
            {
                const int Variety=(TreeIndex+B.Id)%4;
                const int TreeType=K==Orchard?2:Variety==1?0:Variety==3?3:1;
                const double TreeSize=K==Orchard?.63+Noise(TreeIndex,2,B.Id)*.07:TreeType==0?.62:TreeType==3?.78:.75+Variety*.05;
                const V At(s*104.+(Noise(TreeIndex,1,B.Id)-.5)*17,d*108.+(Noise(TreeIndex,3,B.Id)-.5)*17,0);
                TreeModel(At,TreeSize,TreeType,(B.Id+TreeIndex*3+13)%7);
                ++TreeIndex;
            }
            if(K==Orchard){FenceModel({200,-203,0},{200,203,0});Crate({-187,0,10},.88,Saffron);}
        }
        for(int j=0;j<20;j++)
        {
            V O=Rad(j*.31416,K==Garden?163.+Noise(j,0,B.Id)*22.:191.,0);
            if(K==Garden)
            {
                const double H=22.+Noise(j,1,B.Id)*15.;
                if(j!=3&&j!=10&&j!=16)Oval(O+V(0,0,H*.63),{45.+Noise(j,2,B.Id)*8.,39.+Noise(j,3,B.Id)*9.,H},j%3?0x62975a:0x85a65c,7,4,.13);
                if(j%3!=0)Flowers(O+V(0,0,H*1.15),.68+Noise(j,4,B.Id)*.25,j%3?0xf0a18b:0xffcf78,j);
            }
            else if(j%2)Flowers(O,.99,j%3?0xff7f7b:0xffc546,j);
        }
        if(K==Garden)
        {
            Oval({-61,-13,19},{42,46,25},0x7b9f61,8,4,.1);
            Oval({67,34,17},{36,39,22},0x669154,8,4,.1);
            for(int i=0;i<9;i++)
            {
                const V FlowerAt=Rad(i*.7,42.+Noise(i,6,B.Id)*41.,3);
                Flowers(FlowerAt,.94+Noise(i,7,B.Id)*.23,i%2?0xd98488:Chalk,i);
            }
        }
    }
    else if(K==Fence)FenceModel({0,-238,0},{0,238,0},5,Board);
    else if(K==Well)WaterWell(*this,Style);
    else if(K==Hive)Apiary(*this,Style);
    else if(K==Recycle)RecyclingYard(*this,Style);
    else if(K==Beacon||K==Mill)
    {
        const bool Light=K==Beacon;
        double Tall=Light?554:364;
        Drum({0,0,-17},167,159,36,0xb59d80,12);
        for(int j=0;j<5;j++)
        {
            Drum({0,0,18+Tall*j/5},125-9.*j,116.-9.*j,Tall/5+1,Light&&j%2?TileRed:Chalk,12);
        }
        Door({-116,0,23},62,116,Blue);
        Drum({0,0,Tall+13},105,105,22,Dark,12);
        C K0=Light?TileRed:Tile[Style];
        Drum({0,0,Tall+35},69,69,76,Light?0xffd161:K0,12);
        Drum({0,0,Tall+108},96,8,65,K0,12);
        for(int j=0;j<10;j++)Drum(Rad(j*.6283,78,Tall+35),4,4,76,TimberBrown,5);
        for(double H:{183.,246.})Window({-103.,0,H},26,38,Blue,false);
        if(K==Mill)
        {
            Barrel({-158,79,20},1.);Crate({-157,155,15},1.,Saffron);
            GrainSack(*this,{-152,-105,18},1.);GrainSack(*this,{-99,-169,15},.83);
            Box({-128,0,312},{23,53,53},TimberBrown);
        }
    }
    else if(K==Wind)
    {
        Drum(Zero,57,35,42,0xb9cdda,10);Drum({0,0,41},23,11,517,Sail,12);
        Box({0,0,576},{115,47,52},Chalk);Box({46,0,576},{25,49,54},TileRed);
    }
    else if(K==Ranch||K==Coop)LivestockYard(*this,B);
    else if(K==Beach||K==Camp||K==Pier)
    {
        if(K==Beach)
        {
            for(int j:{-1,1})
            {
                V O=V(j*65.,j*102.,-2);
                Box(O+V(-27,65,12),{163,58,11},j>0?Saffron:Sail);
                Box(O+V(-27,66,19),{76,55,6},j>0?Sail:Blue);
                Umbrella(O,1.,j>0?TileRed:Blue);
            }
        }
        else if(K==Camp)
        {
            Roof({18,33,12},283,287,166,0xe29b37,Style);
            for(int j:{-1,1})Tri({0,-110,172},{j*64.,-110,8},{0,-110,8},Dark);
            Barrel({-176,150,1},.82);Bench({-174,-31,1},.94);Lantern({-151,-166,3},.75);
        }
        else
        {
            for(int i=-5;i<=5;i++)
            {
                Box({i*45.,0,3},{43,312,23},i%2?0xbe8557:0xcc9364);
                if(i%4==0)for(double y:{139.,-139.})Drum({i*45.,y,-13},16,16,83,TimberBrown,7);
            }
            Barrel({-82,113,16},1.);Lantern({47,-118,15},.85);Crate({4,95,18},.93);
        }
    }
    else
    {
        Box({0,0,1},{457,449,13},0xd9b986);
        House({23,0,7},K,Style,B.Level);
        if(K==Home)
        {
            FenceModel({-189,191,8},{202,191,8},3,Chalk);
            for(int j=0;j<6;j++)Flowers({-184,72.+j*19,7},.87,j%2?0xf05c55:Chalk,j);
            Oval({-165,-132,44},{45,53,48},Green,7,3,.22);
            Lantern({-189,-166,7},.62);
        }
        if(K==Market)Umbrella({-148,160,9},.61,TileRed);
        if(K==Station||K==Fishery)
            for(int j=-2;j<=2;j++)Box({-161.,j*61.,24},{122,57,28},Board);
    }
    if(B.Upgrade){FenceModel({-215,-204,7},{-215,204,7},5,Saffron);}
    if(!B.Online){Beam({-169,-88,47},{-169,88,157},20,14,TileRed);Beam({-169,-88,157},{-169,88,47},20,14,TileRed);}
}
void Batch::Fan(V O,double Angle,double R,bool Windmill)
{
    auto F=Frame;Local(O,FRotator(0,0,Angle));
    int Count=Windmill?4:3;
    for(int k=0;k<Count;k++)
    {
        auto G=Frame;Local(V::ZeroVector,FRotator(0,0,k*360./Count));
        if(Windmill)
        {
            Box({0,0,R*.5},{11,13,R},TimberBrown);
            Box({-4,R*.118,R*.62},{9,R*.217,R*.73},Sail);
            for(int i=0;i<=4;i++)Box({-9,R*.118,R*(.28+i*.17)},{5,R*.248,6},Board);
            Box({-12,R*.118,R*.95},{5,R*.224,16},TileRed);
        }
        else
        {
            Beam({0,0,0},{0,-11,R*.8},23,16,Chalk);
            Beam({0,-11,R*.8},{0,-22,R},12,9,TileRed);
        }
        Frame=G;
    }
    Tube({-18,0,0},{15,0,0},23,23,Windmill?TileRed:Blue,10);
    Frame=F;
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand GBuildingsGeometryProbe(
    TEXT("Tide.ProbeBuildings"),
    TEXT("Measure all building themes, levels and construction states against a 500-unit lot."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        int Cases=0,Failures=0;
        for(int KindIndex=0;KindIndex<CountKinds;++KindIndex)
        {
            double LargestHalfXY=0,LargestHeight=0;
            int PeakVertices=0,WorstStyle=0,WorstLevel=0,WorstState=0;
            for(int StyleIndex=0;StyleIndex<CountStyles;++StyleIndex)for(int LevelIndex=1;LevelIndex<=3;++LevelIndex)
            for(int StateIndex=0;StateIndex<4;++StateIndex)
            {
                FTIPlace Site;Site.Id=73+KindIndex*101+StyleIndex*7+LevelIndex;
                Site.Kind=KindIndex;Site.Style=StyleIndex;Site.Level=LevelIndex;
                Site.Crop=Grain;Site.Growth=99;Site.WaterDay=1;
                Site.Hours=StateIndex==1||StateIndex==2?1:0;
                Site.Upgrade=StateIndex==2;Site.Online=StateIndex!=3;
                Batch Mesh;Mesh.Detail=1;Mesh.TileSeed=Site.Id;
                Mesh.Build(Site,0,15);
                if(Site.Ready()&&(KindIndex==Mill||KindIndex==Wind))
                {
                    Mesh.Set(WorldAt(0,Pt(Site.Cell),2));
                    for(int AngleIndex=0;AngleIndex<8;++AngleIndex)
                        Mesh.Fan(KindIndex==Mill?V(-127,0,312):V(-60,0,576),AngleIndex*45.,KindIndex==Mill?184.:239.,KindIndex==Mill);
                }
                FBox Bounds(ForceInit);for(const V& Point:Mesh.Pos)Bounds+=Point-WorldAt(0,Pt(Site.Cell),2);
                const double HalfXY=FMath::Max(FMath::Max(FMath::Abs(Bounds.Min.X),FMath::Abs(Bounds.Max.X)),FMath::Max(FMath::Abs(Bounds.Min.Y),FMath::Abs(Bounds.Max.Y)));
                if(HalfXY>LargestHalfXY){LargestHalfXY=HalfXY;WorstStyle=StyleIndex;WorstLevel=LevelIndex;WorstState=StateIndex;}
                LargestHeight=FMath::Max(LargestHeight,Bounds.GetSize().Z);PeakVertices=FMath::Max(PeakVertices,Mesh.Pos.Num());
                ++Cases;
                if(HalfXY>250.05)
                {
                    ++Failures;
                    UE_LOG(LogTemp,Warning,TEXT("BuildingsProbe overflow kind=%d style=%d level=%d state=%d halfXY=%.2f min=(%.1f,%.1f) max=(%.1f,%.1f)"),KindIndex,StyleIndex,LevelIndex,StateIndex,HalfXY,Bounds.Min.X,Bounds.Min.Y,Bounds.Max.X,Bounds.Max.Y);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("BuildingsProbe kind=%d name=%s halfXY=%.2f height=%.1f vertices=%d worstStyle=%d worstLevel=%d worstState=%d"),KindIndex,Plans[KindIndex].Label,LargestHalfXY,LargestHeight,PeakVertices,WorstStyle,WorstLevel,WorstState);
        }
        UE_LOG(LogTemp,Display,TEXT("BuildingsProbe summary cases=%d footprintFailures=%d limit=250.05"),Cases,Failures);
    }));
#endif
}


