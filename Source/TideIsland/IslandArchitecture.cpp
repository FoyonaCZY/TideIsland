#include "IslandClay.h"
namespace Tide::Clay
{
static constexpr C Tile[]={0x3285aa,0xba4e35,0x3e5c64,0x52657a,0xd96d42};
static constexpr C Plaster[]={0xfff8de,0xe6b477,0xf6efd5,0xe5e4d8,0xffdfa1};
static constexpr C Frames[]={0x317a96,0x603e35,0x734537,0x446374,0x508268};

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
    else if(KindId==Fishery||KindId==Station)
    {Oval(P0,{5,23,13},Sail,7,4);Oval(P0+V(0,23,0),{5,8,16},Saffron,5,3);}
    else
    {for(int i=-1;i<=1;i++)Box(P0+V(0,i*23.,0),{5,14,22},i==0?Chalk:Saffron,FRotator(0,0,30));}
}
void Batch::House(V O,int K,int Style,int Floors)
{
    auto Save=Frame;Local(O);
    bool Shop=K==Market||K==Bakery||K==Cafe||K==JuiceBar||K==Creamery||K==Kitchen||K==Fishery;
    bool Industrial=K==Warehouse||K==Cannery||K==Workshop||K==Loom;
    bool Tall=K==Apt||K==Inn||K==School||K==Museum||K==Hall;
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
    Box({0,0,7},{Depth+23,Width+19,22},0xa19079);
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
            }
            if(Industrial&&j==0)continue;
            Window({Face-1,s*Width*.304,z-H/(2*Num)},Shop&&j==0?74:51,Shop&&j==0?80:68,Trim,!Shop&&!Tall);
            if(j==0&&!Shop&&!Tall)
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
            Box({Face-3,j*85.,88},{9,155,141},0x6a5041);
            for(int a=-2;a<=2;a++)Box({Face-10,j*85.+a*27,88},{8,23,130},Wood);
            for(int a:{-1,1})Beam({Face-17,j*85.-63.,88.+a*57.},{Face-17,j*85.+63.,88.-a*57.},11,10,Chalk);
        }
        Crate({Face-48,-105,17},.93);Crate({Face-50,-27,17},.83);Barrel({Face-56,84,17},.83);
    }
    else
    {
        Door({Face-1,0,20},63,117,Trim);
        for(int j=1;j<Num;j++)Window({Face-1,0,18.+(j+.5)*H/Num},58,63,Trim,false);
        if(!Shop&&!Tall)
        {
            Box({Face-32,0,16},{66,141,14},Wood);
            Box({Face-57,0,9},{66,169,10},Board);
            for(double s:{-1.,1.})Box({Face-52,63*s,83},{8,9,131},TimberBrown);
            Box({Face-31,0,154},{84,167,12},Top,FRotator(12,0,0));
        }
    }
    if(Style==3)
    {
        Box({0,0,H+23},{Depth+35,Width+28,23},Top);
        Box({0,0,H+42},{Depth+24,Width+18,16},Chalk);
        Box({0,0,H+52},{Depth-15,Width-16,7},0x728995);
        Box({43,-70,H+76},{80,92,49},Sail);
        Box({43,-70,H+103},{73,82,6},Dark);
    }
    else
    {
        Roof({0,0,H+24},Width+44,Depth+49,Style==2?78.:K==Home?94.:87.,Top,Style);
        if(!Industrial||K==Workshop)
        {
            Box({69,Width*.29,H+104},{39,44,135},0xba6847);
            Box({69,Width*.29,H+172},{52,55,18},Chalk);
            Box({69,Width*.29,H+182},{34,35,6},Dark);
        }
    }
    if(Shop)
    {
        C Awning=K==Market?0xe66543:K==Bakery?0xeaa039:Top;
        for(int j=-5;j<=5;j++)
        {
            C K0=j%2?Awning:Sail;
            Box({Face-47,32.*j,151},{107,32.3,9},K0,FRotator(17,0,0));
            Box({Face-95,32.*j,123},{8,32.3,23},K0);
            Oval({Face-95,32.*j,112},{5,16,6},K0,6,3);
        }
        for(int s:{-1,1})Box({Face-86,165.*s,71},{8,8,137},TimberBrown);
        Crate({Face-59,-121,15},.96,K==Market?0xe85333:0xf4b53b);
        Crate({Face-57,-51,15},.78,K==Market?0x82b645:0xe57d31);
        Sign({Face-42,113,211},K);
        if(K==Cafe||K==JuiceBar)
        {
            Drum({Face-64,89,11},7,7,50,Dark,6);Drum({Face-64,89,60},39,39,6,Board,12);
            Oval({Face-62,88,75},{12,12,15},Sail,7,3);
        }
    }
    if(K==Inn||K==Apt)
    {
        for(int i=1;i<Num;i++)
        {
            double h=22.+i*H/Num;
            Box({Face-24,0,h},{61,Width+13,12},Chalk);
            FenceModel({Face-49,-Width*.5,h},{Face-49,Width*.5,h},6,Trim);
        }
    }
    if(K==Hall||K==School||K==Museum)
    {
        for(double y:{-124.,-52.,52.,124.})Drum({Face-39,y,13},11,11,155,Chalk);
        Box({Face-43,0,167},{97,325,16},Chalk);
        Box({Face-36,0,13},{94,331,15},0xcdaf93);
        Tube({Face-7,0,245},{Face-25,0,245},44,44,Trim,16);
        Tube({Face-26,0,245},{Face-28,0,245},37,37,Chalk,16);
        Beam({Face-30,0,245},{Face-30,0,274},5,5,Dark);
        Beam({Face-30,0,245},{Face-30,19,235},5,5,Dark);
        Drum({0,0,H+101},5,5,139,Wood,6);
        Box({0,39,H+211},{5,89,51},TileRed);
        Box({-4,22,H+211},{5,8,48},Chalk);
        Box({-4,22,H+211},{5,47,8},Chalk);
    }
    if(K==Clinic)
    {
        Box({Face-18,0,H+57},{15,93,24},0xd54d3b);
        Box({Face-19,0,H+57},{16,24,93},0xd54d3b);
    }
    if(K==Cannery||K==Workshop)for(int i:{-1,1})
    {
        Drum({106,76.*i,H+53},36,25,197,0xa4563d);
        for(int j=0;j<3;j++)Drum({106,76.*i,H+114.+j*52},34-j*2,34-j*2,15,0xfce2b3);
    }
    Frame=Save;
}
void Batch::Build(const FTIPlace& B,int Island,int RoadMask)
{
    auto K=B.Kind;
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
            if(B.Crop>=0)for(int j=0;j<6;j++)Crop({j*67.-166.,68.*i-170.,31},Type,Phase,(i*13+j*7)%11);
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
        if(K==Greenhouse)for(int i=0;i<4;i++)
        {
            double y=-208+i*138.;
            for(int s:{-1,1}){Box({210.*s,y,98},{9,9,191},Chalk);Beam({210.*s,y,194},{0,y,294},10,11,Chalk);}
            Box({0,0,295},{11,430,11},Sail);
        }
    }
    else if(K==Grove||K==Orchard||K==Park||K==Garden||K==Fountain)
    {
        if(K==Fountain||K==Park)
        {
            Drum(Zero,194,194,14,0xe3c28f,16);Drum({0,0,14},104,108,41,Chalk,14);
            Disk({0,0,57},93,0x62cec6,14);Drum({0,0,52},29,19,102,0xb0ada0,8);
            Drum({0,0,132},48,64,27,Sail,10);Disk({0,0,161},58,0x62ccc9,10);
            Oval({0,0,179},V(18),Saffron);
            Bench({143,0,16},.78);if(K==Park)TreeModel({110,149,0},.81,0,TileSeed%7);
            Lantern({-141,107,0},.8);
        }
        if(K==Orchard||K==Grove)
        {
            for(int s:{-1,1})for(int d:{-1,1})TreeModel({s*107.,d*115.,0},K==Grove?.83:.68,K==Grove?1:2,(B.Id+s+2*d+13)%7);
            if(K==Orchard){FenceModel({200,-203,0},{200,203,0});Crate({-187,0,10},.88,Saffron);}
        }
        for(int j=0;j<20;j++)
        {
            V O=Rad(j*.31416,191,0);
            if(K==Garden)Oval(O,{51,53,39},j%3?0x529548:0x85ae42,7,3,.21);
            if(j%2||K==Garden)Flowers(O+V(0,0,K==Garden?30.:0.),.99,j%3?0xff7f7b:0xffc546,j);
        }
        if(K==Garden)for(int i=0;i<9;i++)Flowers(Rad(i*.7,69,3),1.43,i%2?0xe95565:Chalk,i);
    }
    else if(K==Fence)FenceModel({0,-247,0},{0,247,0},5,Board);
    else if(K==Beacon||K==Mill||K==Well)
    {
        const bool Light=K==Beacon;
        double Tall=Light?554:K==Well?269:364;
        Drum({0,0,-17},167,159,36,0xb59d80,12);
        for(int j=0;j<5;j++)
        {
            Drum({0,0,18+Tall*j/5},125-9.*j,116.-9.*j,Tall/5+1,Light&&j%2?TileRed:Chalk,12);
        }
        Door({-116,0,23},62,116,Blue);
        Drum({0,0,Tall+13},105,105,22,Dark,12);
        C K0=Light?TileRed:B.Kind==Well?Blue:Tile[B.Style];
        Drum({0,0,Tall+35},69,69,76,Light?0xffd161:K0,12);
        Drum({0,0,Tall+108},96,8,65,K0,12);
        for(int j=0;j<10;j++)Drum(Rad(j*.6283,78,Tall+35),4,4,76,TimberBrown,5);
        for(double H:{183.,246.})Window({-103.,0,H},26,38,Blue,false);
        if(K==Mill){Barrel({-158,79,20},1.);Crate({-157,155,15},1.,Saffron);}
        if(K==Well){Tube({-55,123,200},{-55,155,191},9,9,0x547581,8);Barrel({-54,162,9},.89);}
    }
    else if(K==Wind)
    {
        Drum(Zero,57,35,42,0xb9cdda,10);Drum({0,0,41},23,11,517,Sail,12);
        Box({0,0,576},{115,47,52},Chalk);Box({46,0,576},{25,49,54},TileRed);
    }
    else if(K==Ranch||K==Coop)
    {
        House({103,41,0},Warehouse,B.Style,1);
        FenceModel({-218,-219,0},{-218,214,0});FenceModel({-218,-219,0},{102,-219,0});
        Crate({-177,151,0},.72,Saffron);
    }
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
            Roof({18,33,12},283,287,166,0xe29b37,B.Style);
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
        House({23,0,7},K,B.Style,B.Level);
        if(K==Home)
        {
            FenceModel({-189,191,8},{202,191,8},3,Chalk);
            for(int j=0;j<6;j++)Flowers({-184,72.+j*19,7},.87,j%2?0xf05c55:Chalk,j);
            Oval({-165,-132,44},{45,53,48},Green,7,3,.22);
            Lantern({-189,-166,7},.62);
        }
        if(K==Market||K==JuiceBar)Umbrella({-148,160,9},.61,K==Market?TileRed:Saffron);
        if(K==Recycle)for(int j=0;j<3;j++)Box({-172,97.*j-87,55},{63,61,103},Coats[j+1]);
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
}


