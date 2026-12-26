#include "IslandInsideKit.h"
#include "IslandFishModels.h"

// Where people sleep, surf, look at fish and fetch their parcels.
namespace Tide::Inside
{
namespace
{
constexpr double SeeStreet=180,SeeBack=0,SeeFar=90,SeeNear=-90;
constexpr int LitFront=1<<ESide::Front,LitNear=1<<ESide::Left,LitFar=1<<ESide::Right;

// A made bed, head against the back wall. Whoever stays the night is tucked in by IslandInside_People.cpp
void Bed(FRoom& R,double XHead,double W,double Long,double Wide,C Frame,C Cover)
{
    Batch& M=R.M();const double XA=XHead-Long;{const FSkin Wood0(M,ESurf::Wood,0,V(0,1,0));R.Block(XA,XHead,W-Wide*.5,W+Wide*.5,7,20,3,Frame,Frame,1.4);R.Block(XHead-5,XHead,W-Wide*.5-4,W+Wide*.5+4,0,62,4,Frame,Shade(Frame,1.05),2);for(double E:{-1.,1.})R.Slab(XA+2,XA+7,W+E*(Wide*.5-4)-2.5,W+E*(Wide*.5-4)+2.5,0,8,Frame,1);}
    const FSkin Cloth0(M,ESurf::Cloth);R.Block(XA+1,XHead-5,W-Wide*.5+1,W+Wide*.5-1,19,34,6,White,White,3.6);R.Block(XA,XA+Long*.66,W-Wide*.5-1.4,W+Wide*.5+1.4,24,38,7,Cover,Shade(Cover,1.05),4);R.Block(XA+Long*.56,XA+Long*.69,W-Wide*.5-1.6,W+Wide*.5+1.6,30,39.4,6,White,White,3);
    const int N=Wide>76?2:1;for(int I=0;I<N;++I)Soft(M,R.At(XHead-19,W+(N>1?(I-.5)*Wide*.46:0),39),V(22,N>1?Wide*.40:Wide*.62,12),White,FRotator(14,0,0),5);
    R.Mark(XA,XHead,W-Wide*.5,W+Wide*.5);for(int I=0;I<N;++I)R.Beds.Add({P(XHead-19,W+(N>1?(I-.5)*Wide*.46:0)),Long,Cover});
}
void Bedside(FRoom& R,double XHead,double W,C K,C Lamp0)
{
    Batch& M=R.M();{const FSkin Wood0(M,ESurf::Wood);R.Block(XHead-22,XHead-1,W-11,W+11,0,30,3,K,Shade(K,1.06),1.2);}{const FSkin Shell0(M,ESurf::Plastic);Lathe(M,R.At(XHead-12,W,30),{{5,0,White},{5,1.4,White},{1.4,2.4,White},{1.4,13,White}},9);}const FSkin Shine(M,ESurf::Glow);Lathe(M,R.At(XHead-12,W,40),{{9,0,Lamp0},{6.4,11,Lamp0},{0,11.4,Lamp0}},12);R.Light(XHead-16,W,52,0xffd090,.42);
}
void Wardrobe(FRoom& R,double XA,double XB,double WA,double WB,double High,C K)
{
    Batch& M=R.M();{const FSkin Wood0(M,ESurf::Wood);R.Block(XA,XB,WA,WB,0,High,3,K,Shade(K,1.06),1.6);}const FFace F=Plane(R,XA,XB,WA,WB,0,High,ESide::Front);const double L=WB-WA;const FSkin Coat(M,ESurf::Plastic);for(int I=0;I<2;++I){Pillow(M,F,2+I*L*.5,L*.5+I*L*.5-2,5,High-5,-.2,1.6,1.4,Shade(K,1.08),.08);Pillow(M,F,L*.5+(I?4:-6),L*.5+(I?6:-4),High*.42,High*.56,1.4,3.4,.6,Alu,.3);}R.Mark(XA,XB,WA,WB);
}
void Case0(FRoom& R,double X,double W,double Yaw,C K)
{
    Batch& M=R.M();const FSpot Spot(M,R.At(X,W),R.Yaw(Yaw));const FSkin Shell0(M,ESurf::Plastic);RoundBox(M,V(-9,-16,4),V(9,16,48),6,3,K,Shade(K,1.06));for(int I=0;I<4;++I)Soft(M,V(0,-10.5+I*7,26),{18.8,1.6,42},Shade(K,.88),FRotator::ZeroRotator,.6);for(double A:{-1.,1.})for(double B:{-1.,1.})Ball(M,V(A*6,B*12,2.6),V(2.6),Ink,6,4);Pipe(M,{V(0,-7,48),V(0,-7,62),V(0,7,62),V(0,7,48)},1.1,Ink,4);
}

// ---------------------------------------------------------------- 冲浪店
void SurfRoom(FRoom& R)
{
    constexpr C Lagoon=0x25bfc6;const int N=R.Level;R.Main=Teal;R.Second=Coral;R.Wall=0xf6fbfa;R.Band=0xd8b387;R.Dado=62;R.Lower=EDado::Boards;R.Trim=White;R.Skin=0xe9f3f3;R.Round=14;
    Batch& M=R.M();const double B=R.In1(),A=R.In0(),Far=R.Far(),Near0=R.Near(),W=R.W1,Gate=-(W-104),Hatch=W-58;Floors(R,A,B,Near0,Far,EFloor::Boards,0xd9b184,0);R.Ports.Add({false,B-46,76,66,62,White});Shell(R,{{Gate-24,104}},{{R.X0+70,60}});
    // The wall of boards.
    {
        const double WA=Near0+44,WB=N>1?42:34;{const FSkin Wood0(M,ESurf::Wood,0,V(0,1,0));R.Slab(B-26,B,WA,WB,0,9,Panel,1.4);const FFace F=R.Back();const P Q=R.Along(F,WA,WB);Pillow(M,F,Q.X,Q.Y,96,101,0,14,1.2,Panel,.05);}
        static constexpr C Dyes[][2]={{Coral,White},{Yellow,Teal},{Azure,White},{White,Coral},{0x25bfc6,Yellow},{0xff9ebb,White},{0xa98be6,Yellow},{0x3a4a55,Lemon}};const int Count=int((WB-WA)/23);for(int I=0;I<Count;++I)SurfBoard(M,R.At(B-15,WA+(I+.5)*(WB-WA)/Count,9),142+(I*37)%22,FRotator(4,0,0),Dyes[(I+R.Place.Id)%8][0],Dyes[(I+R.Place.Id)%8][1]);R.Mark(B-28,B,WA,WB);
    }
    // One on the trestles, half waxed.
    {
        const double X=92,W0=Gate+8;{const FSkin Wood0(M,ESurf::Wood);for(double E:{-1.,1.})for(double S0:{-1.,1.}){Rod(M,R.At(X+S0*14,W0+E*34,0),R.At(X+S0*4,W0+E*34,56),2.4,Panel,5);if(S0>0)R.Slab(X-13,X+13,W0+E*34-2.4,W0+E*34+2.4,54,59,Shade(Panel,1.05),1);}}
        {const FSpot Lay(M,R.At(X,W0-66*R.Y*0,60));(void)Lay;}const FSpot Turn0(M,R.At(X,W0,61),FRotator(0,90,0));{const FSpot Flat(M,V(-66,0,0),FRotator(-90,0,0));SurfBoard(M,V::ZeroVector,132,FRotator::ZeroRotator,Yellow,Coral);}R.Mark(X-16,X+16,W0-58,W0+58);
        const FSkin Shell0(M,ESurf::Plastic);Soft(M,V(-20,0,3),{8,5,3.6},0xf3ecff,FRotator(0,24,0),1);
    }
    // Rental desk under the hatch, suits and leashes along the side.
    CounterIn(R,A+4,A+32,Hatch-46,Hatch+40,70,Teal,White,LitFront,LitFront);Screen(M,R.At(A+18,Hatch+20,70),R.Yaw(SeeStreet),R.Main);R.Till=R.At(A+18,Hatch+20,88);R.Over=R.At(A+14,Hatch-14,76);{const FSkin Shell0(M,ESurf::Plastic);for(int I=0;I<3;++I)Lathe(M,R.At(A+18,Hatch-36+I*11,70),{{4,0,I%2?Coral:Yellow},{4.2,1,I%2?Coral:Yellow},{4.2,5,I%2?Coral:Yellow},{0,5.4,White}},10);}
    {
        const FFace F=R.Side();const P Q=R.Along(F,A+52,B-62);{const FSkin Metal0(M,ESurf::Metal);Rod(M,F.At(Q.X,126,16),F.At(Q.Y,126,16),1.8,Alu,6);for(double E:{Q.X+2,(Q.X+Q.Y)*.5,Q.Y-2})Rod(M,F.At(E,126,0),F.At(E,126,16),1.4,Alu,5);}
        const int Count=int((Q.Y-Q.X)/15);for(int I=0;I<Count;++I)Garment(M,F.At(Q.X+8+I*(Q.Y-Q.X-16)/FMath::Max(1,Count-1),124,16),I%3==2?0:3,I%2?C(Ink):I%3?C(Coral):C(Teal),F.Yaw()+90,1.3);
        for(int I=0;I<3;++I)RubberRing(M,F.At(Q.X+14+I*30,158,5),12,4,I%2?C(White):C(Coral),I%2?C(Coral):C(White),FRotator(0,0,90));
    }
    // A cabin to change in, sand on the floor, a wave on the wall.
    {const double WA=Far-54;{const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);R.Slab(B-50,B-47,WA,Far,0,3,Panel,1);R.Slab(B-50,B,WA-2,WA+2,0,136,Panel,1.4);}Curtain(R,B-1,B-1,WA,4,128,Coral);const FSkin Metal0(M,ESurf::Metal);Rod(M,R.At(B-48,WA,132),R.At(B-48,Far,132),1.4,Alu,6);const FSkin Cloth0(M,ESurf::Cloth,.2);for(int I=0;I<5;++I){const double W0=WA+2+I*(Far-WA-4)/5,W1=WA+2+(I+1)*(Far-WA-4)/5;Flap(M,R.At(B-48,W0,131),R.At(B-48+(I%2?2:-2),W1,131),R.At(B-48+(I%2?2:-2),W1,22),R.At(B-48,W0,22),I%2?C(White):C(Coral),0,.1);}R.Mark(B-52,B,WA-3,Far);}
    NeonIcon(R,true,N>1?84:62,150,40,6,Lagoon);ShelfIn(R,true,N>1?52:42,N>1?112:74,96,16,Panel);{const FFace F=R.Back();const P Q=R.Along(F,N>1?54:44,N>1?110:72);Jars(R,F,Q.X,Q.Y,96,8,R.Place.Id);}Cabinet(R,B-32,B,N>1?52:42,N>1?112:74,62,White,Panel,2,ESide::Front);
    for(int I=0;I<(N>1?2:1);++I){BeanBag(M,R.At(A+26+I*8,Gate-62+I*2-I*0,1),R.Yaw(30-I*40),I?Yellow:Azure);R.Seat(A+26+I*8,Gate-62+I*2,SeeStreet+20,24,EUse::Bean);break;}
    if(N>1){Rug(R,A+34,18,34,0xfff0d2,Lagoon);PotIn(R,A+13,22,.72,White,Blades);}if(N>2){for(double W0:{-70.,10.}){Lantern(M,R.At(B-48,W0,154),1.1,Coral);Hang(R,true,W0,172,48,Ink);R.Light(B-48,W0,140,LampWarm,.4);}}
    Mat(R,A-2,Gate-24,24,84,0xe9d3ab,0xc9a877);R.Light(80,Gate,150,0xfff0d8,1.);R.Light(70,Hatch,140,0xffe9cc,.9);
    R.Stand(A+66,Hatch+6,SeeStreet,{EAct::Serve,EAct::Type});R.Stand(126,Gate+8,SeeStreet,{EAct::Wipe});R.Stand(B-50,-20,SeeBack,{EAct::Check,EAct::Stack});R.Gives=0;R.Take=P(R.X0-54,Hatch-16);R.TakeYaw=R.Queue=SeeBack;
    R.Look(B-56,Gate-40,SeeBack,{EAct::Admire,EAct::Browse,EAct::Point});R.Look(B-56,Gate+30,SeeBack,{EAct::Browse,EAct::Admire});R.Look(A+92,Far-52,SeeFar,{EAct::Browse});R.Look(A+34,Gate+34,SeeBack,{EAct::LookAround,EAct::Phone});
    R.Out={P(A+30,Gate-20),P(A-10,Gate-24),P(R.X0-40,Gate-24)};if(R.Extra(AddCooling))Cooling(R,true,N>1?0:-10,170);if(R.Extra(AddScan)){Kiosk(M,R.At(A+18,Hatch-66),0,R.Main,R.Menu);R.Mark(A+4,A+32,Hatch-80,Hatch-52);}if(R.Extra(AddMember))MemberBoard(M,R.At(R.X0-26,Gate+70),0,R.Main);
}

// ---------------------------------------------------------------- 快递驿站
void ParcelRoom(FRoom& R)
{
    constexpr C Post0=0xffa62e;const int N=R.Level;R.Main=R.Style==2?C(Yellow):Post0;R.Second=Azure;R.Wall=0xf7f7f3;R.Band=Mix(R.Main,White,.42);R.Dado=54;R.Skin=0xf2f2ee;R.Round=14;static constexpr C Tags[]={Coral,Yellow,Teal,Azure};
    Batch& M=R.M();const double B=R.In1(),A=R.In0(),Far=R.Far(),Near0=R.Near(),Belt0=Far-42;Floors(R,A,B,Near0,Far,EFloor::Slabs,0xd8dcdc,0xc3cacb);Shell(R,{{-58,120}});
    // Yellow paint on the floor: here one waits, there the trolleys go.
    {const FSkin Glaze(M,ESurf::Tile);auto Lane=[&](double XA,double XB,double WA,double WB,C K){const V Q0=R.At(XA,WA,1.2),Q2=R.At(XB,WB,1.2);const V Lo=Q0.ComponentMin(Q2),Hi=Q0.ComponentMax(Q2);M.Quad(V(Lo.X,Lo.Y,Lo.Z),V(Hi.X,Lo.Y,Lo.Z),V(Hi.X,Hi.Y,Lo.Z),V(Lo.X,Hi.Y,Lo.Z),K);};Lane(A+22,A+25,-54,30,LineYellow);for(int I=0;I<5;++I)Lane(A+96,A+99,-104+I*26,-90+I*26,LineYellow);Lane(56,B-2,Belt0-27,Belt0-24,LineYellow);}
    // Racks full of parcels, a colour for every row.
    {
        const double WA=Near0+44,WB=Belt0-34;const FFace F=R.Back();const P Q=R.Along(F,WA,WB);constexpr double Deep=34;const int Rows=4,Bays=FMath::Max(2,int((Q.Y-Q.X)/62));
        {const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<=Bays;++I){const double X=FMath::Lerp(Q.X,Q.Y,double(I)/Bays);for(double D:{2.,Deep-2})Soft(M,F.At(X,66,D),V(3.4,3.4,132),Azure,FRotator::ZeroRotator,1);}for(int Z=0;Z<Rows;++Z){Pillow(M,F,Q.X,Q.Y,8+Z*31,11+Z*31,0,Deep,1,0xe8edef,.05);Pillow(M,F,Q.X,Q.Y,6.6+Z*31,12+Z*31,Deep-.4,Deep+.8,.6,Tags[Z],.1);}}
        for(int Z=0;Z<Rows;++Z){double X=Q.X+4;for(int I=0;X<Q.Y-16;++I){const double Wide=14+Noise(I,Z,R.Place.Id)*14,High=FMath::Min(24.,12+Noise(I,Z,R.Place.Id+5)*13);if(X+Wide<Q.Y-2&&Noise(I,Z,R.Place.Id+9)>.1){const V At=F.At(X+Wide*.5,11+Z*31,17);Carton(M,At,V(24,Wide,High),FMath::RadiansToDegrees(FMath::Atan2(-F.N.Y,-F.N.X))+(Noise(I,Z,4)-.5)*8,I%4==1?0xe6bf8a:I%4==3?0xf2ead8:0xcf9f66);const FSkin Paper(M,ESurf::Paint);Pillow(M,F,X+Wide*.3,X+Wide*.3+6,11+Z*31+High*.4,11+Z*31+High*.4+5,29,29.8,.3,Tags[Z],.05);}X+=Wide+2.5;}}
        R.Mark(B-Deep,B,WA,WB);
    }
    // They ride in through the wall, along the side and down a slide, straight to the desk.
    {
        const FFace F=R.Back();const double Mid=F.Map(R.Y*Belt0);{const FSkin Shell0(M,ESurf::Plastic);Pillow(M,F,Mid-27,Mid+27,46,112,0,4,2,R.Main,.05);Pillow(M,F,Mid-22,Mid+22,50,107,3.6,4.8,1,Ink,.03);}const FSkin Rub(M,ESurf::Cloth,.25);for(int I=0;I<5;++I)Flap(M,F.At(Mid-21+I*8.6,105,5.4),F.At(Mid-13.4+I*8.6,105,5.4),F.At(Mid-13.4+I*8.6,62,7),F.At(Mid-21+I*8.6,62,7),I%2?C(0xffd37a):C(0xffc04a),0,.1);
        constexpr double XA=62;{const FSkin Shell0(M,ESurf::Plastic);R.Slab(XA,B-2,Belt0-18,Belt0+18,44,54,Ink,1.4);for(double E:{-1.,1.})R.Slab(XA-1,B-2,Belt0+E*18-2,Belt0+E*18+2,46,58,R.Main,1);for(int I=0;I<3;++I){const double X=FMath::Lerp(XA+12,B-12,I/2.);for(double E:{-1.,1.})R.Slab(X-2,X+2,Belt0+E*14-2,Belt0+E*14+2,0,45,Steel,.8);}}
        {const FSkin Rub0(M,ESurf::Plastic);const int Ribs=int((B-XA)/12);for(int I=0;I<Ribs;++I)R.Slab(XA+4+I*12,XA+5.4+I*12,Belt0-15,Belt0+15,54,54.8,0x58626a,.3);}
        {const FSkin Metal0(M,ESurf::Metal);const V Up0=R.At(XA,Belt0-15,53),Up1=R.At(XA,Belt0+15,53),Lo0=R.At(XA-28,Belt0-15,26),Lo1=R.At(XA-28,Belt0+15,26);Flap(M,Up0,Up1,Lo1,Lo0,Alu);for(double E:{-1.,1.})Rod(M,R.At(XA,Belt0+E*16,56),R.At(XA-28,Belt0+E*16,29),1.8,R.Main,5);}
        R.Go(EGo::Belt,B-8,Belt0,55,SeeStreet,(B-8-XA-4)/100.,R.Main);R.Mark(XA-4,B,Belt0-19,Belt0+19);
        for(int I=0;I<4;++I)Carton(M,R.At(A+12+I%2*4,Belt0+(I<2?-13:12)*(I<2?1:1),I%2*17),V(20+I*2,22,17+I%3*3),R.Yaw(I*29-20),I%2?0xe6bf8a:0xcf9f66);R.Mark(A+1,A+30,Belt0-26,Belt0+26);
    }
    // The desk: scanner, scale, and a parcel that wants to go out.
    CounterIn(R,A+40,A+68,-50,30,72,White,0xe9edef,LitFront,0);{const FFace F=Plane(R,A+40,A+68,-50,30,0,72,ESide::Front);const FSkin Lacquer(M,ESurf::Plastic);Pillow(M,F,6,74,14,54,-.2,2.4,3,R.Main,.06);SignIcon(M,F,40,34,2.9,30,8,White);}
    Screen(M,R.At(A+56,-34,72),R.Yaw(SeeStreet),R.Main);R.Till=R.At(A+56,-34,90);R.Over=R.At(A+50,0,80);Carton(M,R.At(A+54,16,72),V(20,22,16),R.Yaw(12),0xe6bf8a);
    {const FSkin Shell0(M,ESurf::Plastic);R.Block(A+45,A+65,-16,6,72,76,3,Steel,0xdfe5e7,1);const FSkin Shine(M,ESurf::Glow);R.Slab(A+44,A+45.4,-11,1,73,75.4,0x8ff0a8,.3);}
    // Pigeonholes over the belt.
    {
        const FFace F=R.Side();const P Q=R.Along(F,A+40,B-26);constexpr double Deep=16,Low=82;const int Cols=FMath::Max(4,int((Q.Y-Q.X)/17));{const FSkin Shell0(M,ESurf::Plastic);for(int Z=0;Z<4;++Z)Pillow(M,F,Q.X-2,Q.Y+2,Low+Z*18,Low+2.4+Z*18,0,Deep,.8,White,.05);for(int I=0;I<=Cols;++I){const double X=FMath::Lerp(Q.X,Q.Y,double(I)/Cols);Pillow(M,F,X-1.2,X+1.2,Low,Low+56,0,Deep-.4,.6,White,.05);}}
        for(int Z=0;Z<3;++Z)for(int I=0;I<Cols;++I){const double X=FMath::Lerp(Q.X,Q.Y,(I+.5)/Cols),G=Noise(I,Z,R.Place.Id+21);if(G<.22)continue;if(G<.62)Carton(M,F.At(X,Low+2.4+Z*18,8),V(11,11+3*Noise(I,Z,3),9+4*Noise(I,Z,5)),FMath::RadiansToDegrees(FMath::Atan2(-F.N.Y,-F.N.X)),G<.4?0xe6bf8a:0xcf9f66);else {const FSkin Paper(M,ESurf::Paint);Soft(M,F.At(X,Low+7.5+Z*18,9),V(9,11,10),Tags[(I+Z)%4],FRotator(0,F.Yaw(),0),1);}}
    }
    // A bench to pack things on, with a roll of paper and tape. And a cage on wheels.
    {
        const double XA=A+92,XB=B-6,WA=Near0-1,WB=Near0+27;{const FSkin Wood0(M,ESurf::Wood,0,V(1,0,0));R.Slab(XA,XB,WA,WB,43,47,Panel,1.4);const FSkin Metal0(M,ESurf::Plastic);for(double X:{XA+4,XB-4})for(double W:{WA+4,WB-4})R.Slab(X-1.8,X+1.8,W-1.8,W+1.8,0,44,Ink,.6);}R.Mark(XA,XB,WA,WB);
        {const V At=R.At(XA+20,WA+14,47);const FSpot Open0(M,At,R.Yaw(14));const FSkin Card0(M,ESurf::Paint);for(double E:{-1.,1.}){Soft(M,V(E*11,0,7),{1.4,22,14},0xcf9f66,FRotator::ZeroRotator,.4);Soft(M,V(0,E*11,7),{22,1.4,14},0xd9ab72,FRotator::ZeroRotator,.4);Soft(M,V(E*16,0,13.4),{10,21,1.2},0xe6bf8a,FRotator(E*-22,0,0),.4);}Soft(M,V(0,0,2),{20,20,3},0xb98a55,FRotator::ZeroRotator,.6);Soft(M,V(0,0,9),{13,13,10},Coral,FRotator(0,20,0),3);}
        {const FSkin Shell0(M,ESurf::Plastic);Lathe(M,R.At(XA+46,WA+9,47),{{0,0,0xcfa06c},{5,0,0xcfa06c},{5,24,0xcfa06c},{0,24,0xb98a55}},12);Lathe(M,R.At(XA+58,WA+18,47),{{2,0,R.Main},{5,0,R.Main},{5,4,R.Main},{2,4,R.Main}},12);}
    }
    if(N>1){const double X=A+22,W=62;const FSkin Metal0(M,ESurf::Metal);for(double E:{-1.,1.})for(double S0:{-1.,1.})R.Slab(X+E*15-1.2,X+E*15+1.2,W+S0*17-1.2,W+S0*17+1.2,6,84,Alu,.5);for(int I=0;I<4;++I){Rod(M,R.At(X+15,W-17,18+I*20),R.At(X+15,W+17,18+I*20),.9,Alu,4);Rod(M,R.At(X-15,W+17,18+I*20),R.At(X+15,W+17,18+I*20),.9,Alu,4);}for(double E:{-1.,1.})for(double S0:{-1.,1.})Ball(M,R.At(X+E*13,W+S0*15,3),V(3),Ink,6,4);{const FSkin Card0(M,ESurf::Paint);(void)Card0;for(int I=0;I<4;++I)Carton(M,R.At(X+(I%2?-3:3),W+(I%2?8:-8),8+I/2*19),V(20,15,18),R.Yaw(I*7-8),I%2?0xe6bf8a:0xcf9f66);}R.Mark(X-16,X+16,W-18,W+18);}
    NeonIcon(R,false,A+22,122,34,8,R.Main);
    R.Stand(A+92,-22,SeeStreet,{EAct::Type,EAct::Check,EAct::Serve});R.Stand(B-54,-40,SeeBack,{EAct::Stack,EAct::Check});R.Stand(B-54,Belt0-46,SeeFar,{EAct::Check,EAct::Stack});R.Stand(B-54,20,SeeBack,{EAct::Stack,EAct::Check});R.Gives=0;
    R.Queue=SeeBack;R.TakeYaw=SeeBack;R.Take=P(A+14,0);R.Line={P(A+14,-36),P(A-12,-54),P(A-60,-60),P(A-124,-30)};R.Look(A+118,Near0+50,SeeNear,{EAct::Check,EAct::Stack});R.Look(A+16,-94,SeeBack,{EAct::Phone,EAct::Wait});R.Look(A+58,-92,SeeBack,{EAct::Phone,EAct::LookAround});
    R.Out={P(A+20,-72),P(A-12,-78),P(A-54,-84)};R.Light(70,-40,140,0xfff2dc,1.1);R.Light(110,80,140,0xfff2dc,1.);if(R.Extra(AddCooling))Cooling(R,false,B-10,150);if(R.Extra(AddScan)){Kiosk(M,R.At(A+18,-122),0,R.Main,R.Menu);R.Mark(A+6,A+32,-136,-108);}if(R.Extra(AddMember))MemberBoard(M,R.At(R.X0-30,-144,0),0,R.Main);
}

// ---------------------------------------------------------------- 民宿
void InnRoom(FRoom& R)
{
    const int N=R.Level;const double W=R.W1,Hall=-(W-92);R.Main=0x2fa39a;R.Second=Coral;R.Wall=0xfdf6ea;R.Band=0xcfe6df;R.Dado=64;R.Lower=EDado::Boards;R.Trim=White;R.Skin=0xffffff;R.Round=22;
    Batch& M=R.M();const double B=R.In1(),A=R.In0(),Far=R.Far(),Near0=R.Near(),Split=N==1?4:N==2?-6:-16;
    Floors(R,A,B,Near0,Split,EFloor::Terrazzo,0xf3ebdd,0xe0a07a);Floors(R,A,B,Split,Far,EFloor::Boards,0xd0a06c,0);R.Ports.Add({false,96,58,96,70,White});R.Ports.Add({true,(Split+Far)*.5,68,60,60,White});Shell(R,{{Hall,96}});
    // Reception: the desk, the keys, a sofa to wait on.
    const double DA=Near0+36,DB=Split-44;CounterIn(R,112,138,DA,DB,72,R.Main,Panel,LitFront,LitFront);Screen(M,R.At(126,DB-18,72),R.Yaw(SeeStreet),R.Main);R.Till=R.At(126,DB-18,90);R.Over=R.At(118,DB-40,78);{const FSkin Brass0(M,ESurf::Metal);Lathe(M,R.At(120,DA+12,72),{{0,0,Ink},{6,0,Ink},{6,1.4,Ink},{5.6,1.6,0xffc53d},{4.4,5,0xffc53d},{1,6.4,0xffc53d},{1,8,0xffc53d},{0,8.2,0xffc53d}},12);}
    {const FFace F=R.Back();const P Q=R.Along(F,DA-2,DB);{const FSkin Wood0(M,ESurf::Wood,0,F.U);Pillow(M,F,Q.X,Q.Y,84,136,0,3,1.4,Panel,.05);}const int Cols=int((Q.Y-Q.X-6)/12);for(int Z=0;Z<3;++Z)for(int I=0;I<Cols;++I){const V At=F.At(Q.X+9+I*12,96+Z*15,3.4);const FSkin Brass0(M,ESurf::Metal);Rod(M,At,At+F.N*3,.7,Ink,4);if(Noise(I,Z,R.Place.Id)>.28){Rod(M,At+F.N*2-V(0,0,1),At+F.N*2-V(0,0,6),.8,0xffc53d,4);const FSkin Tag0(M,ESurf::Plastic);Soft(M,At+F.N*2-V(0,0,8.4),V(3,3,4.6),I%3?R.Main:R.Second,FRotator::ZeroRotator,1);}}}
    DoorIn(R,true,Split-22,34,R.Main,132);Sofa(R,A+(N>1?50:40),Near0+30,SeeFar,N>1?92:72,R.Second,0xfff0d2);LowTable(R,40,Near0+76,17,Panel);Rug(R,44,Near0+62,44,0xf7e3c4,R.Main);PotIn(R,A+13,Split-14,.72,White,Blades);Clock(R,true,Split-52,122,15,R.Main);
    // The rooms behind the thin wall. The wall is cut as well, so one sees who is still in bed.
    Partition(R,46,B,Split-3,Split+3,104,White);
    const int Beds0=N==1?1:2;const double RoomW=Far-Split-6;
    if(N<3)
    {
        const double Mid=Split+6+RoomW*.5;if(Beds0==1){Bed(R,B-1,Mid,122,84,Panel,0x7cc6d8);Bedside(R,B,Mid-56>Split+14?Mid-56:Split+16,Panel,0xffe2ac);}
        else {Bed(R,B-1,Split+44,116,58,Panel,0x7cc6d8);Bed(R,B-1,Far-40,116,58,Panel,0xf0a08a);Bedside(R,B,(Split+44+Far-40)*.5,Panel,0xffe2ac);}
        Wardrobe(R,A+4,A+44,Far-34,Far,118,0xe2c39c);Rug(R,58,Mid,30,0xfff4e0,R.Second);Case0(R,A+36,Split+22,24,Yellow);
    }
    else
    {
        const double Half=(Split+Far)*.5+3;Partition(R,46,B,Half-2.6,Half+2.6,104,White);
        Bed(R,B-1,(Split+Half)*.5+8,116,62,Panel,0x7cc6d8);Bedside(R,B,Split+16,Panel,0xffe2ac);Bed(R,B-1,(Half+Far)*.5+6,116,62,Panel,0xf0a08a);Bedside(R,B,Half+15,Panel,0xffe2ac);Case0(R,A+36,Split+22,24,Yellow);Case0(R,A+40,Far-18,-14,Coral);Wardrobe(R,A+2,A+28,Half-20,Half+20,48,0xe2c39c);Rug(R,58,(Split+Half)*.5,26,0xfff4e0,R.Second);Rug(R,58,(Half+Far)*.5,26,0xfff4e0,R.Main);
    }
    Picture(R,true,Split+30,124,34,26,Panel,0xbfe3ee,6,R.Main);NeonIcon(R,false,B-30,118,26,20,0xffc53d);
    R.Stand(162,DB-22,SeeStreet,{EAct::Type,EAct::Check,EAct::Serve});R.Stand(162,DA+18,SeeStreet,{EAct::Check,EAct::Wipe});R.Stand(74,Split+26,SeeBack,{EAct::Sweep});R.Gives=0;R.Queue=R.TakeYaw=SeeBack;R.Take=P(82,DB-46);R.Line={P(82,DB-16),P(48,Hall+6),P(-6,Hall),P(-60,Hall-4)};
    R.Look(76,Hall-20,SeeBack,{EAct::Phone,EAct::Wait});R.Look(30,Hall+44,SeeStreet,{EAct::Phone,EAct::LookAround});R.Out={P(40,Hall),P(-16,Hall),P(-52,Hall)};Mat(R,A+8,Hall,24,80,0xb98a5c,0x8a6440);
    R.Light(70,Hall,140,0xffdcac,1.1);R.Light(80,(Split+Far)*.5,130,0xffd6a4,.7);if(R.Extra(AddCooling))Cooling(R,false,B-60,136);if(R.Extra(AddScan)){Kiosk(M,R.At(64,Split-24),0,R.Main,R.Menu);}if(R.Extra(AddMember))MemberBoard(M,R.At(A+4,Hall+62),0,R.Main);
}

// ---------------------------------------------------------------- 海景酒店
void HotelRoom(FRoom& R)
{
    const int N=R.Level;R.Main=R.Style==2?C(0x3f4b55):R.Style==3?C(Panel):R.Style==4?C(Clinker):C(Teal);R.Second=0xf0b69c;R.High=150;R.Wall=0xfcf5ea;R.Band=Mix(R.Main,White,.62);R.Dado=58;R.Trim=White;R.Skin=0xffffff;R.Round=20;
    Batch& M=R.M();const double B=R.In1(),A=R.In0(),Far=R.Far(),Near0=R.Near(),Cut=104;Floors(R,A,Cut,Near0,Far,EFloor::Diamond,0xfbf7ef,Mix(R.Main,White,.35),34);Floors(R,Cut,B,Near0,Far,EFloor::Boards,0xc79566,0);
    const int Rooms=N==1?3:4;const double RW=(Far-Near0)/Rooms;for(int I=0;I<Rooms;++I)if(I)R.Ports.Add({true,Near0+RW*(I+.5),52,52,60,White});Shell(R,{{30,150}});
    // A slice through the rooms behind the lobby. Every one has its own colours.
    static constexpr C Covers[]={0x7cc6d8,0xf0a08a,0xffd27a,0xa9d8a0};{const FSkin Edge0(M,ESurf::Plastic);R.Slab(Cut-3,Cut+3,Near0,Far,0,46,R.Wall,1);R.Slab(Cut-4,Cut+4,Near0,Far,45,48.6,R.Cap,1.2);}R.Mark(Cut-4,Cut+4,Near0,Far);
    for(int I=0;I<Rooms;++I)
    {
        const double WA=Near0+RW*I,WB=WA+RW,Mid=(WA+WB)*.5;if(I)Partition(R,Cut,B,WA-2.4,WA+2.4,I==1&&R.Slope>30?86:104,White);Bed(R,B-1,Mid+8,78,RW>98?58:50,I%2?0xe2c39c:0xb98257,Covers[I%4]);Bedside(R,B,Mid+8-(RW>98?42:38),I%2?0xe2c39c:0xb98257,0xffe2ac);{const FSkin Cloth0(M,ESurf::Cloth);R.Block(Cut+8,Cut+22,Mid-20,Mid+28,.8,2.4,5,Mix(Covers[I%4],White,.4),Mix(Covers[I%4],White,.5),.6);}if(I%2)Case0(R,Cut+16,WA+18,20,I==1?Yellow:Coral);
    }
    // The lobby.
    const double DA=-96,DB=10;CounterIn(R,58,84,DA,DB,70,R.Main,White,LitFront,LitFront);for(int I=0;I<2;++I)Screen(M,R.At(72,DA+22+I*62,70),R.Yaw(SeeStreet),R.Main);R.Till=R.At(72,DB-22,88);R.Over=R.At(64,DB-46,76);{const FSkin Brass0(M,ESurf::Metal);Lathe(M,R.At(64,-50,70),{{0,0,Ink},{5.6,0,Ink},{5.6,1.4,Ink},{5.2,1.6,0xffc53d},{4,4.6,0xffc53d},{1,6,0xffc53d},{0,7.4,0xffc53d}},12);const FSkin Pot(M,ESurf::Tile);Lathe(M,R.At(66,DA+4,70),{{0,0,White},{5,0,White},{7,8,White},{4,15,White},{4.6,17,White},{0,16,Ink}},12);Plant(M,R.At(66,DA+4,84),.3,Bloom,R.Place.Id,R.Second);}
    Sofa(R,A+46,Far-34,SeeNear,84,R.Second,White);Sofa(R,A+46,Near0+34,SeeFar,84,R.Second,White);LowTable(R,40,Far-80,18,White);LowTable(R,34,Near0+82,18,White);Rug(R,26,Near0+62,46,Mix(R.Main,White,.7),R.Main);Rug(R,32,Far-62,44,Mix(R.Main,White,.7),R.Main);
    PotIn(R,A+14,Far-14,.8,White,Blades);PotIn(R,A+14,-66,.7,White,Blades);PotIn(R,Cut-16,Far-14,.9,White,Blades);
    {
        // The luggage cart.
        const V At=R.At(46,94);{const FSkin Brass0(M,ESurf::Metal);Soft(M,At+V(0,0,12),{30,52,4},0xffc53d,FRotator::ZeroRotator,1.4);for(double E:{-1.,1.})Pipe(M,{At+V(-12,E*23,13),At+V(-12,E*23,74),At+V(0,E*23,84),At+V(12,E*23,74),At+V(12,E*23,13)},1.6,0xffc53d,6);Rod(M,At+V(0,-23,83),At+V(0,23,83),1.6,0xffc53d,6);for(double X:{-11.,11.})for(double E:{-1.,1.})Ball(M,At+V(X,E*20,5),V(4.6),Ink,7,4);}const FSkin Shell0(M,ESurf::Plastic);Soft(M,At+V(0,-9,28),{24,18,28},Coral,FRotator::ZeroRotator,4);Soft(M,At+V(0,11,25),{24,16,22},Azure,FRotator(0,6,0),4);Soft(M,At+V(1,9,42),{20,18,11},Yellow,FRotator(0,-8,0),3);R.Mark(30,62,68,120);
    }
    Mat(R,A+10,30,30,116,R.Main,Shade(R.Main,.8));R.Stand(100-0,DB-20,SeeStreet,{EAct::Type,EAct::Serve,EAct::Check});R.Work.Last().At=P(94,DB-24);R.Stand(94,DA+26,SeeStreet,{EAct::Type,EAct::Check});R.Stand(30,120,SeeStreet,{EAct::Guard,EAct::Wave});R.Stand(4,-14,SeeStreet,{EAct::Wave,EAct::Check});R.Gives=0;
    R.Queue=R.TakeYaw=SeeBack;R.Take=P(28,DB-54);R.Line={P(28,DB-22),P(10,30),P(-40,30),P(-96,30)};R.Look(12,70,SeeStreet,{EAct::Phone,EAct::LookAround});R.Look(26,-24,SeeBack,{EAct::Phone,EAct::Wait});R.Out={P(20,34),P(-24,32),P(-62,30)};
    R.Light(30,0,130,0xffe2b8,1.2);R.Light(20,Near0+60,120,0xffe2b8,.8);R.Light(26,Far-60,120,0xffe2b8,.8);if(R.Extra(AddMember))MemberBoard(M,R.At(A+4,-88),0,R.Main);if(R.Extra(AddScan))Kiosk(M,R.At(A+22,-22),0,R.Main,R.Menu);if(R.Extra(AddCooling))Cooling(R,false,56,128);
}

// ---------------------------------------------------------------- 海洋馆
void Reef(FRoom& R,const FFace& F,double A0,double A1,double Z0,double Deep)
{
    Batch& M=R.M();{const FSkin Sand0(M,ESurf::Soil);const int N=FMath::Max(3,int((A1-A0)/22));for(int I=0;I<N;++I)M.Oval(F.At(FMath::Lerp(A0+8,A1-8,(I+.5)/N),Z0,Deep*(.35+.3*Noise(I,1,7))),V(18,18,3+3*Noise(I,2,7)),0xf0dcae,8,4);}
    static constexpr C Corals[]={0xff7a6a,0xffb347,0xf27fb2,0x9a7ff0,0x4fc9b0};const int N=int((A1-A0)/20);
    for(int I=0;I<N;++I)
    {
        const V Foot=F.At(FMath::Lerp(A0+9,A1-9,(I+.5)/N),Z0+1,Deep*(.25+.4*Noise(I,3,R.Place.Id)));const C K=Corals[int(Noise(I,4,R.Place.Id)*4.99)];const int Type=int(Noise(I,5,R.Place.Id)*3.99);
        if(Type==0){const FSkin Shell0(M,ESurf::Plastic);for(int J=0;J<5;++J){const double T=J*1.26+I;Worm(M,{{Foot,2.6,K},{Foot+Rad(T,4,9),2.2,K},{Foot+Rad(T+.3,8,17+J%3*4),1.6,Shade(K,1.12)},{Foot+Rad(T+.3,8.6,19+J%3*4),.2,White}},5);}}
        else if(Type==1){const FSkin Leaf0(M,ESurf::Leaf,.35);for(int J=0;J<4;++J){const V Q=Foot+Rad(J*1.6+I,3,0);const double High=26+22*Noise(J,I,9);Worm(M,{{Q,2,0x2f9f6a},{Q+V(2,0,High*.4),2.4,0x3fbf7a},{Q+V(-2,1,High*.75),1.8,0x59d08a},{Q+V(1,0,High),.2,0x8fe8ae}},5,V(1,.6,1));}}
        else if(Type==2){const FSkin Stone0(M,ESurf::Stone);M.Oval(Foot+V(0,0,4),V(10,9,8),0x8d9aa0,8,5,.2);const FSkin Shell0(M,ESurf::Plastic);for(int J=0;J<5;++J)Ball(M,Foot+Rad(J*1.3,6,9),V(2.6,2.6,3.4),K,6,4);}
        else {const FSkin Shell0(M,ESurf::Plastic);Lathe(M,Foot,{{3,0,K},{3.6,8,K},{9,14,Shade(K,1.08)},{9.4,16,Shade(K,1.1)},{0,15,Shade(K,.8)}},10);}
    }
}
void AquariumRoom(FRoom& R)
{
    constexpr C SeaBlue=0x2f8fd8,DeepBlue=0x1b4f86,Rim0=0xf4fafc;const int N=R.Level;const double W=R.W1;R.Main=SeaBlue;R.Second=Coral;R.Wall=0x3f86c4;R.Band=0x2a69a4;R.Dado=46;R.Trim=0x8fd3ea;R.Skin=0xe8f5fa;R.Round=30;R.Cap=0xeaf6fb;
    Batch& M=R.M();const double B=R.In1(),A=R.In0(),Far=R.Far(),Near0=R.Near(),Gate=W-84;Floors(R,A,B,Near0,Far,EFloor::Terrazzo,0x3a6a99,0x8fd3ea);Shell(R,{{Gate,112}});
    constexpr double Deep=78;
    // The long tank, open on top so that one looks right in: everything the boss has caught and given away swims in here.
    {
        const double WA=Near0+52,WB=Far-64,Z0=22,Z1=N>1?114:104;const FFace F=R.Back();const P Q=R.Along(F,WA,WB);const FRotator Turn(0,F.Yaw(),0);const double Mid0=(Q.X+Q.Y)*.5,L=Q.Y-Q.X;
        {const FSkin Shell0(M,ESurf::Plastic);Soft(M,F.At(Mid0,Z0*.5,Deep*.5),V(L+16,Deep+8,Z0),Rim0,Turn,4);for(double E:{Q.X-3.5,Q.Y+3.5})Soft(M,F.At(E,(Z0+Z1)*.5,Deep*.5),V(7,Deep+6,Z1-Z0+6),Rim0,Turn,2.4);for(double D:{2.,Deep})Soft(M,F.At(Mid0,Z1,D),V(L+14,6,6),Rim0,Turn,2);}
        {const FSkin Water(M,ESurf::Glow);auto Wash=[&](const V& P0,const V& P1,const V& P2,const V& P3,C Low,C Up){Face(M,P0,P1,P2,P3,Low,Low,Up,Up);};constexpr C Low0=0x1d78bd,Up0=0x86def2;Wash(F.At(Q.X,Z0,3),F.At(Q.Y,Z0,3),F.At(Q.Y,Z1,3),F.At(Q.X,Z1,3),Low0,Up0);Wash(F.At(Q.X+.4,Z0,Deep),F.At(Q.X+.4,Z0,2),F.At(Q.X+.4,Z1,2),F.At(Q.X+.4,Z1,Deep),Low0,0x6fcfe8);Wash(F.At(Q.Y-.4,Z0,2),F.At(Q.Y-.4,Z0,Deep),F.At(Q.Y-.4,Z1,Deep),F.At(Q.Y-.4,Z1,2),Low0,0x6fcfe8);
            for(int I=0;I<5;++I){const double X=FMath::Lerp(Q.X+18,Q.Y-24,I/4.);Face(M,F.At(X-7,Z0+16,3.4),F.At(X+12,Z0+16,3.4),F.At(X+4,Z1,3.4),F.At(X-7,Z1,3.4),0x2f8ccb,0x2f8ccb,0xc4f4fb,0xc4f4fb);}}
        {const FSkin Sand0(M,ESurf::Soil);M.Quad(F.At(Q.X,Z0+1,Deep-2),F.At(Q.Y,Z0+1,Deep-2),F.At(Q.Y,Z0+1,2),F.At(Q.X,Z0+1,2),0xf0dcae);}Reef(R,F,Q.X+3,Q.Y-3,Z0+1,Deep-10);
        {const FSkin Shine(M,ESurf::Glow);for(double E:{.10,.13,.66})for(int I=0;I<1;++I){const double X=FMath::Lerp(Q.X,Q.Y,E),T=E==.13?1.2:2.4;Face(M,F.At(X,Z0+20,Deep+1),F.At(X+T,Z0+20,Deep+1),F.At(X+T+18,Z1-14,Deep+1),F.At(X+18,Z1-14,Deep+1),0xd6f6fd,0xd6f6fd,0xffffff,0xffffff);}}
        for(int I=0;I<3;++I){const double X=FMath::Lerp(Q.X,Q.Y,(I+.5)/3);const FSkin Shine(M,ESurf::Glow);Pillow(M,F,X-13,X+13,4,17,Deep+3.8,Deep+5.4,1.4,DeepBlue,.05);SignIcon(M,F,X,10.5,Deep+5.6,11,3,0x8fe6ff);}
        const V Mid=F.At(Mid0,(Z0+Z1)*.5,Deep*.5);R.Runs.Add({EGo::Fish,Mid,F.Yaw(),L*.5,White,int(Z1-Z0)});R.Mark(B-Deep-5,B,WA-6,WB+6);for(double E:{.2,.5,.8})R.Lamps.Add({F.At(FMath::Lerp(Q.X,Q.Y,E),Z1-16,Deep*.6),0x7fdcff,.8});for(double E:{.27,.74})R.Runs.Add({EGo::Bubbles,F.At(FMath::Lerp(Q.X,Q.Y,E),Z0+4,Deep*.3),0,(Z1-Z0-8)/100.,White,int(E*10)});
    }
    // A pool to put one's hand in, and jellyfish in a column.
    {
        const double Rad0=N>1?50:44,X=A+Rad0+12,W0=Near0+Rad0+10;const V At=R.At(X,W0);{const FSkin Shell0(M,ESurf::Plastic);Lathe(M,At,{{Rad0,0,Coral},{Rad0,30,Coral},{Rad0+4,32,White},{Rad0+4,37,White},{Rad0-4,38,White},{Rad0-5,31,0x8fd3ea}},26);}{const FSkin Water(M,ESurf::Glow);Lathe(M,At+V(0,0,31),{{Rad0-5,0,0x4fb8dc},{Rad0*.5,.1,0x7fdcee},{0,.1,0x9fe8f4}},22);}
        {const FSkin Shell0(M,ESurf::Plastic);static constexpr C Stars0[]={Coral,Yellow,0xf27fb2};for(int I=0;I<3;++I){const V Q=At+Rad(I*2.2+.4,Rad0*.55,32);for(int J=0;J<5;++J)Worm(M,{{Q,2.4,Stars0[I]},{Q+Rad(J*1.257,6,.4),1.6,Stars0[I]},{Q+Rad(J*1.257,8,.2),.2,Stars0[I]}},5,V(1,1,.6));}for(int I=0;I<5;++I)Ball(M,At+Rad(I*1.3+1,Rad0*.75,32),V(3.4,3,2),0xe9d8b4,7,4);}
        R.Mark(X-Rad0*.8,X+Rad0*.8,W0-Rad0*.8,W0+Rad0*.8);R.Light(X,W0,60,0x7fe0ff,.7);R.Runs.Add({EGo::Disc,At+V(0,0,31.6),0,Rad0*.5,0x6d7f8c,3});
    }
    for(int I=0;I<(N>1?2:1);++I)
    {
        const double X=I?B-34:A+66,W0=I?Far-30:44,Rad0=24,High=I?126:104;const V At=R.At(X,W0);{const FSkin Shell0(M,ESurf::Plastic);Lathe(M,At,{{0,0,DeepBlue},{Rad0+4,0,DeepBlue},{Rad0+4,12,Rim0},{Rad0,15,Rim0}},20);}
        {const FSkin Water(M,ESurf::Glow);constexpr int Sides=18;for(int J=0;J<Sides;++J){const double T0=J*2*PI/Sides,T1=(J+1)*2*PI/Sides;const V P0=At+Rad(T0,Rad0-1,15),P1=At+Rad(T1,Rad0-1,15),Up(0,0,High-15);Face(M,P1,P0,P0+Up,P1+Up,0x4a2f9e,0x4a2f9e,0xb884ee,0xb884ee);}Lathe(M,At+V(0,0,14.6),{{Rad0-1,0,0x5a3fb0},{0,.2,0x7a55c8}},18);}
        {const FSkin Shell0(M,ESurf::Plastic);Lathe(M,At+V(0,0,High-3),{{Rad0-1.4,0,Rim0},{Rad0+1.4,0,Rim0},{Rad0+1.4,5,Rim0},{Rad0-1.4,5,Rim0},{Rad0-1.4,0,Rim0}},20);const FSkin Shine(M,ESurf::Glow);const V Out0=(R.At(X-1,W0-.45)-R.At(X,W0)).GetSafeNormal();for(double E:{-.5,-.36}){const V D=Out0.RotateAngleAxis(FMath::RadiansToDegrees(E),V::UpVector)*Rad0;Rod(M,At+D+V(0,0,26),At+D+V(0,0,E<-.4?78:60),.8,0xf0e2ff,4);}}
        R.Runs.Add({EGo::Press,At+V(0,0,18),0,(High-22)/100.,0xffb6e6,I});R.Light(X-20,W0,80,0xc08fff,.6);R.Mark(X-19,X+19,W0-19,W0+19);
    }
    // Tickets at the gate, soft toys to take home.
    CounterIn(R,A+44,A+70,Gate-8,Gate+50,70,Coral,White,LitFront,LitFront);Screen(M,R.At(A+58,Gate+26,70),R.Yaw(SeeStreet),Coral);R.Till=R.At(A+58,Gate+26,88);R.Over=R.At(A+50,Gate+4,76);
    {const FFace F=R.Side();const double XB=N>1?B-62:B-14;const P Q=R.Along(F,A+80,XB);for(int I=0;I<2;++I){ShelfIn(R,false,A+80,XB,56+I*42,20,White);const int Count=FMath::Max(1,int((Q.Y-Q.X)/27));for(int J=0;J<Count;++J){static constexpr C Fuzz[]={0x7fb6e8,0xff9ebb,0xf3f6f8,0xffd27a};Plush(M,F.At(FMath::Lerp(Q.X+13,Q.Y-13,Count>1?double(J)/(Count-1):.5),56+I*42,10),FMath::RadiansToDegrees(FMath::Atan2(-F.N.Y,-F.N.X)),.5,Fuzz[(I+J)%4]);}}}
    {const FSkin Cloth0(M,ESurf::Cloth);const double WA=-44,WB=14;R.Block(A+58,A+80,WA,WB,7,26,6,0xf4fafc,0xf4fafc,3);R.Slab(A+62,A+76,WA+8,WB-8,0,8,DeepBlue,1);R.Mark(A+58,A+80,WA,WB);for(int I=0;I<2;++I)R.Seat(A+69,WA+16+I*28,SeeBack,26,EUse::Bench);}
    NeonIcon(R,false,A+48,124,38,3,0x7fe6ff);
    const double Front0=B-Deep-30;R.Stand(A+102,Gate+24,SeeStreet,{EAct::Type,EAct::Serve});R.Stand(Front0+4,66,SeeStreet,{EAct::Teach,EAct::Point});R.Stand(A+18,Gate-76,SeeStreet,{EAct::Wave,EAct::Check});R.Stand(Front0,Near0+62,SeeBack,{EAct::Wipe,EAct::Check});R.Gives=0;R.Queue=R.TakeYaw=SeeBack;R.Take=P(A+14,Gate);R.Line={P(A+14,Gate+30),P(A-22,Gate+6),P(A-56,Gate-18),P(A-78,Gate-80)};
    for(int I=0;I<4;++I)R.Look(Front0,Near0+76+I*44,SeeBack,{EAct::Admire,EAct::Photo,EAct::Point});R.Look(A+62,Near0+130,SeeNear,{EAct::Admire,EAct::Snap,EAct::Point});R.Look(A+10,Near0+116,SeeNear-40,{EAct::Admire,EAct::Snap});R.Look(A+24,44,SeeBack,{EAct::Photo,EAct::Admire});R.Look(B-60,Far-50,SeeFar,{EAct::Browse});
    R.Out={P(A+20,Gate-44),P(A-12,Gate-30),P(A-50,Gate-30)};if(R.Extra(AddCooling))Cooling(R,false,A+100,160);if(R.Extra(AddMember))MemberBoard(M,R.At(R.X0-30,Gate-84,0),0,Coral);if(R.Extra(AddScan))Kiosk(M,R.At(A+18,Gate-58),0,R.Main,R.Menu);
}
}
void Surf0(FRoom& R){SurfRoom(R);}
void Parcel0(FRoom& R){ParcelRoom(R);}
void Inn0(FRoom& R){InnRoom(R);}
void Hotel0(FRoom& R){HotelRoom(R);}
void Aquarium0(FRoom& R){AquariumRoom(R);}
}
