#include "IslandRoads.h"
#include "IslandCoach.h"

// Everything that stands beside a street. Local -X looks at the street, Z=0 is the pavement.
// Feet reach a little into the ground, so nothing floats on a slope.
namespace Tide::Clay::Roads
{
using namespace Kit;
static constexpr C Mast=0xe8ecee,Foot=0x55616a,Blue=0x2b7de0,Board0=0x1b3a52;

// Slab that a thing stands on: a joint around it, a slight rim, four bolts if asked.
static void Pad(Batch& M,double X,double Y,double High=2.4,C K=0xc3c9c9,bool Bolts=false)
{
    const FSkin Slab0(M,ESurf::Concrete);Stack(M,{{-X,X,-Y,Y,7,-14,Shade(K,.82)},{-X,X,-Y,Y,7,High-1.4,Shade(K,.9)},{-X+1.4,X-1.4,-Y+1.4,Y-1.4,6,High,K},{-X+4.6,X-4.6,-Y+4.6,Y-4.6,4,High,Shade(K,1.04)}});
    if(Y>40)Seam(M,{V(-X+3,0,High+.2),V(X-3,0,High+.2)},V::UpVector,1.1,Shade(K,.72));
    if(Bolts){const FSkin Metal0(M,ESurf::Metal);for(double A:{-1.,1.})for(double B:{-1.,1.})Lathe(M,V(A*(X-7),B*(Y-7),High),{{1.8,0,Steel},{1.8,1.2,Steel},{0,1.8,Alu}},6);}
}
static FFace Sheet(double X,double Y0,double Y1,double Z){return {V(X,Y1,Z),V(0,-1,0),V(-1,0,0)};}
// Clamp that holds a sign to its post.
static void Clamp0(Batch& M,double Z,double R){const FSkin Metal0(M,ESurf::Metal);Lathe(M,V(0,0,Z-2),{{R+.9,0,Steel},{R+.9,4,Steel}},10);for(double E:{-1.,1.})Soft(M,V(0,E*(R+2),Z),{3,3.4,4},Steel,FRotator::ZeroRotator,.8);}

static void Luminaire(Batch& M,double Way)
{
    const auto Mm=[&](double A,double B){return TPair<double,double>(FMath::Min(Way*A,Way*B),FMath::Max(Way*A,Way*B));};
    {
        const FSkin Shell(M,ESurf::Plastic);Worm(M,Curve({{V(0,0,284),4.7,Mast},{V(Way*7,0,318),4.2,Mast},{V(Way*40,0,334),3.6,Mast},{V(Way*94,0,337),3,Mast}},5),10);
        Lathe(M,V(0,0,282),{{5.4,0,Foot},{5.9,1,Foot},{5.9,5,Foot},{5,6,Foot}},12);for(double E:{-1.,1.})Rod(M,V(Way*3,E*0.1,300),V(Way*30,E*.1,331),1.3,Mast,6);
        // Head: a flat shell with cooling fins on its back, a hinge line, the eye that feels the dark.
        const auto A=Mm(90,164),B=Mm(94,160),D=Mm(104,150);Stack(M,{{B.Key,B.Value,-12,12,9,329,Shade(Mast,.7)},{A.Key,A.Value,-15,15,11,331.4,Mast},{A.Key,A.Value,-15,15,11,335,Mast},{B.Key,B.Value,-12,12,9,338,Shade(Mast,1.02)},{D.Key,D.Value,-9,9,7,339,Shade(Mast,1.03)}},true);
        for(int I=0;I<6;++I)Soft(M,V(Way*(108+I*7.4),0,340.2),{1.8,17,3.4},Shade(Mast,.9),FRotator::ZeroRotator,.6);Lathe(M,V(Way*98,0,338),{{3,0,Foot},{3,2.4,Foot},{2.4,4.6,0x8fc6da},{0,5.4,0x8fc6da}},8);Seam(M,{V(Way*102,-13,337.8),V(Way*102,13,337.8)},V::UpVector,1,Shade(Mast,.6));
    }
    // Lit from below, with a line of light around the rim, so a lamp that is on also shows from above.
    const FSkin Shine(M,ESurf::Glow);const auto G=Mm(101,159),A=Mm(92,164);Stack(M,{{G.Key,G.Value,-10,10,5,327.4,0xffefcf},{G.Key,G.Value,-11,11,6,329.4,0xffefcf}},true);
    Loop(M,V(A.Key-1,-15,332.4),V(A.Value+1,15,334.4),11,.8,1,0xffe6b8,0xffe6b8);
}
static void Lantern(Batch& M,bool Twin)
{
    {
        const FSkin Shell(M,ESurf::Plastic);
        Lathe(M,V::ZeroVector,{{17,-12,Shade(Foot,.8)},{17,1.4,Foot},{16,2.6,Foot},{10.4,3,Foot},{9.4,5,Foot},{8.6,8,Foot},{8.3,54,Foot},{8.3,54,Shade(Teal,.8)},{9,55,Teal},{9,63,Teal},{8.3,64,Shade(Teal,.8)},{7.4,66,Mast},{6,120,Mast},{4.7,288,Mast},{0,290,Mast}},14);
        for(int I=0;I<4;++I)Lathe(M,Rad(I*PI*.5+.78,13,2.6),{{2.6,0,Steel},{2.6,1.4,Steel},{1.4,1.6,Alu},{1.4,4,Alu},{0,4.4,Alu}},6);
        // Service door with its lock, on the side of the pavement.
        Plaque(M,V(8.2,-3.4,18),V(8.2,3.4,18),V(8,3.4,46),V(8,-3.4,46),1.6,0,-1.6,.9,.6,Shade(Foot,1.12),nullptr,V(1,0,0));Spark(M,V(9.3,1.4,41),1.1,Alu);for(double Z:{112.,170.,246.})Lathe(M,V(0,0,Z),{{6.2-Z*.004,0,Shade(Mast,.86)},{6.6-Z*.004,.8,Shade(Mast,.9)},{6.2-Z*.004,1.6,Shade(Mast,.86)}},14);
    }
    Luminaire(M,-1);if(Twin)Luminaire(M,1);
    // A banner on the pole between two arms with round ends: this is a holiday town.
    {const FSkin Rail(M,ESurf::Metal);for(double Z:{253.,175.}){Rod(M,V(0,4,Z),V(0,43,Z),1.5,Steel,7);Ball(M,V(0,44.4,Z),V(2.3),Steel,8,5);Lathe(M,V(0,0,Z-3),{{6,0,Steel},{6,6,Steel}},12);}}
    const FSkin Cloth0(M,ESurf::Cloth);const C K=Twin?C(Coral):C(Teal);
    {
        // The cloth is sewn around both arms and bellies a little.
        constexpr int N=8;const int From=M.Pos.Num();for(int Face0=0;Face0<2;++Face0)for(int I=0;I<=N;++I)for(int J=0;J<2;++J){const double T=I/double(N),Belly=FMath::Sin(T*PI)*1.8;const double Old=M.Sway;M.Sway=.02+.07*FMath::Sin(T*PI);M.Vertex(V(Belly+(Face0?.5:-.5),J?41.:8.,FMath::Lerp(253.,175.,T)),V(Face0?1:-1,0,(T-.5)*.16*(Face0?1:-1)).GetSafeNormal(),Shade(K,(T<.03||T>.97)?.8:1.));M.Sway=Old;}
        for(int Face0=0;Face0<2;++Face0)for(int I=0;I<N;++I){const int A=From+Face0*(N+1)*2+I*2;Sew(M,A,A+1,A+3,A+2);}for(double Z:{253.,175.})Rod(M,V(0,8,Z),V(0,41,Z),2.3,Shade(K,.9),8);
    }
    for(double E:{-1.,1.}){const FFace F=E<0?FFace{V(-.9,41,177),V(0,-1,0),V(-1,0,0)}:FFace{V(2.6,8,177),V(0,1,0),V(1,0,0)};SignIcon(M,F,16.5,46,.3,24,6,White);PlateOn(M,F,7,26,17,20,.3,White);PlateOn(M,F,10,23,10,13,.3,White);}
}
static void BusIcon(Batch& M,const FFace& F,double A,double Z,double S,C K,C Hole)
{
    auto R=[&](double X,double Y,double W,double H,C T,double Up=0,double Round=.12){const FFace G=F;Plaque(M,G,A+(X-W*.5)*S,A+(X+W*.5)*S,Z+(Y-H*.5)*S,Z+(Y+H*.5)*S,Round*S,1.3+Up,1.4+Up,.05,T);};
    R(0,.06,1.1,1.16,K,0,.2);R(0,.2,.86,.46,Hole,.4,.1);R(-.34,-.34,.2,.16,Hole,.4,.06);R(.34,-.34,.2,.16,Hole,.4,.06);R(-.34,-.62,.22,.22,K,0,.05);R(.34,-.62,.22,.22,K,0,.05);R(0,.53,.5,.1,Hole,.4,.04);
}
static void StopSign(Batch& M,V At)
{
    const FSpot Spot(M,At);
    {
        const FSkin Shell(M,ESurf::Plastic);Flange(M,V::ZeroVector,12,3.6,Foot);Lathe(M,V::ZeroVector,{{3.6,2,Mast},{3.4,232,Mast},{4.2,232,Foot},{4.2,235,Foot},{0,237,Foot}},12);
        // Flag and timetable case, each with a rim and its clamps.
        Stack(M,{{-3.4,3.4,-25,25,4,176,Shade(Blue,.8)},{-4,4,-26,26,5,178,Blue},{-4,4,-26,26,5,230,Blue},{-3.4,3.4,-25,25,4,232,Shade(Blue,1.05)}},true);Stack(M,{{-3.4,3.4,-25,25,3,117,Alu},{-4,4,-26,26,4,118,Alu},{-4,4,-26,26,4,171,Alu},{-3.4,3.4,-25,25,3,172,Alu}},true);
        for(double Z:{114.6,174.,234.})Clamp0(M,Z,3.6);const FFace F=Sheet(-4,-26,26,118);Plaque(M,F,3,49,3,50,2,0,.6,.3,White);Hinge(M,V(-3.6,26,130),8);Hinge(M,V(-3.6,26,160),8);Spark(M,V(-4.6,-24,145),1.4,Steel);
    }
    const FSkin Shine(M,ESurf::Glow);const FFace F=Sheet(-4,-26,26,176);Plaque(M,F,2.4,49.6,2.4,53.6,3.4,0,.7,.4,0xeaf6ff);Plaque(M,F,3.6,48.4,3.6,52.4,3,.7,.85,.1,Blue);BusIcon(M,F,26,29,30,0xf3fbff,Blue);
    const FFace G=Sheet(-4.6,-26,26,118);for(int I=0;I<4;++I){Plaque(M,G,8,12,40-I*10,44-I*10,1.8,0,.4,.1,I==1?C(Coral):C(Teal));PlateOn(M,G,16,44-I%2*8,41-I*10,43.4-I*10,.4,0x4b5a64);}
}
static void Shelter(Batch& M)
{
    Pad(M,42,112,1.6,0xb9c1c3);
    {
        const FSkin Shell(M,ESurf::Plastic);
        for(double Y:{-98.,98.})
        {
            // Post on its foot plate, a bracket that carries the roof.
            Stack(M,{{22,36,Y-7,Y+7,1.4,1.4,Steel},{22,36,Y-7,Y+7,1.4,2.8,Steel}});for(double A:{24.4,33.6})for(double B:{-4.6,4.6})Lathe(M,V(A,Y+B,2.8),{{1.5,0,Steel},{1.5,1.6,Alu},{0,2.2,Alu}},6);
            Stack(M,{{25.4,32.6,Y-3.6,Y+3.6,1.4,2.6,Rubber0},{25.4,32.6,Y-3.6,Y+3.6,1.4,211,Rubber0}});Pipe(M,{V(29,Y,192),V(20,Y,203),V(4,Y,209),V(-34,Y,211.6)},2.8,Rubber0,8);Seam(M,{V(25,Y,10),V(25,Y,206)},-V::ForwardVector,1,Shade(Rubber0,1.8));
        }
        // Roof with a gutter, two seams, a solar panel; a downpipe behind the post.
        Stack(M,{{-50,38,-114,114,11,211,Shade(White,.82)},{-52,40,-116,116,12,213,White},{-52,40,-116,116,12,219,White},{-49,37,-113,113,11,221.6,0xf4f7f7},{-44,32,-108,108,8,221.6,0xf4f7f7},{-43,31,-107,107,8,220.4,0xe6ecec}},true);for(double Y:{-38.,38.})Soft(M,V(-6,Y,221),{72,2.4,2},0xd9e1e2,FRotator::ZeroRotator,.7);
        Loop(M,V(-52,-116,213.4),V(40,116,217.6),12,1.2,1,Teal,Teal);Pipe(M,{V(37,106,214),V(41,106,208),V(37,103,200),V(36,102,6)},1.9,Pale,8);{const FSkin Cells(M,ESurf::Solar);Plaque(M,V(-34,-26,221),V(22,-26,221),V(22,26,221),V(-34,26,221),2,0,0,2.4,.6,0x24427a,nullptr,V::UpVector);}Loop(M,V(-35,-27,220.6),V(23,27,222.6),2,.6,1.4,Alu,Chrome);
        // Back wall: two poster cases and the timetable, in frames with corner screws and feet.
        for(double Y0:{-93.,-19.}){Stack(M,{{24,33,Y0,Y0+68,3,34,Rubber0},{24,33,Y0,Y0+68,3,188,Rubber0}},true);Rod(M,V(28.5,Y0+8,2),V(28.5,Y0+8,35),1.8,Steel,7);Rod(M,V(28.5,Y0+60,2),V(28.5,Y0+60,35),1.8,Steel,7);Screws(M,Sheet(24,Y0,Y0+68,34),2,66,2.4,151.6,0,.9);Hinge(M,V(23.6,Y0+68,70),9);Hinge(M,V(23.6,Y0+68,150),9);}Stack(M,{{24,33,57,93,3,34,Rubber0},{24,33,57,93,3,188,Rubber0}},true);Rod(M,V(28.5,75,2),V(28.5,75,35),1.8,Steel,7);
        // Bench: four slats on two brackets, one armrest.
        {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<4;++I)Soft(M,V(-14.4+I*8.7,-20,43.4),{7.4,132,4},Vary(0xc99a67,I,1,3,.06),FRotator::ZeroRotator,1.2);}
        for(double Y:{-70.,30.}){Soft(M,V(-1,Y,39.6),{34,5,4},Steel,FRotator::ZeroRotator,1);Rod(M,V(-1,Y,38),V(-1,Y,4),2.4,Steel,9);Lathe(M,V(-1,Y,1.4),{{7.4,0,Steel},{7.4,1.4,Steel},{3,2.4,Steel}},12);for(int I=0;I<4;++I)Spark(M,V(-14.4+I*8.7,Y,45.6),.9,Steel);}Pipe(M,{V(-15,-20,45),V(-15,-20,58),V(-10,-20,63),V(6,-20,63),V(11,-20,58),V(11,-20,45)},1.8,Steel,8);
        // Glass at the draughty end, held by four clips, with a line of dots for the birds.
        {const FSkin Clear(M,ESurf::Glass);const V Shine(0,-.5,.86);for(double S:{-1.,1.}){const V N0(0,S*.5,.86);Plaque(M,V(-24,98+S*.7,16),V(24,98+S*.7,16),V(24,98+S*.7,196),V(-24,98+S*.7,196),5,0,-.2,.2,.2,0xc4e6f0,&N0,V(0,S,0));}(void)Shine;}for(double Z:{40.,170.})for(double X:{-24.,24.})Soft(M,V(X,98,Z),{5,5,6},Steel,FRotator::ZeroRotator,1.2);for(int I=0;I<8;++I)for(double S:{-1.,1.})Plaque(M,V(-20.6+I*6,98+S*1,103),V(-18.6+I*6,98+S*1,103),V(-18.6+I*6,98+S*1,105),V(-20.6+I*6,98+S*1,105),.9,0,0,.1,.05,White,nullptr,V(0,S,0));
    }
    {
        const FSkin Shine(M,ESurf::Glow);Soft(M,V(-8,0,210),{8,196,2.4},0xeaf6ff,FRotator::ZeroRotator,1);
        // Two posters and the timetable screen.
        const FFace A=Sheet(24,-93,-25,34),B=Sheet(24,-19,49,34),T=Sheet(24,57,93,34);
        Plaque(M,A,4,64,5,149,1.4,0,1.2,.6,0x27b7ab);SignIcon(M,A,34,96,2,44,6,White);PlateOn(M,A,5,63,6,48,1.6,0x1f8fc4);for(int I=0;I<5;++I)Plaque(M,A,6+I*11.4,16+I*11.4,46-I%2*3,50-I%2*3,2,1.6,1.7,.1,0x1f8fc4);PlateOn(M,A,14,54,26,33,2,0xffd65a);PlateOn(M,A,20,48,15,20,2,White);
        Plaque(M,B,4,64,5,149,1.4,0,1.2,.6,0xff8a75);Plaque(M,B,14,54,70,114,20,1.2,1.4,.2,0xffa28f);SignIcon(M,B,34,92,2,56,1,0xfff4e2);PlateOn(M,B,12,56,24,32,2,White);PlateOn(M,B,20,48,13,18,2,0xffe1a0);
        Plaque(M,T,3,33,5,149,1.4,0,1.2,.6,Board0);BusIcon(M,T,18,130,14,0x8fe3f0,Board0);for(int I=0;I<6;++I){Plaque(M,T,7,11,104-I*15,109-I*15,1.4,1.5,1.7,.1,I==2?C(Yellow):C(0x47d6c5));PlateOn(M,T,14,28-I%3*4,105-I*15,108-I*15,1.6,0xcfe7f2);}
    }
    StopSign(M,V(-24,146,0));
}
static void WalkingMan(Batch& M,const FFace& F,double A,double Z,double S,C K)
{
    auto Limb=[&](P X,P Y,double W){const P D=(Y-X).GetSafeNormal()*W*.5,O(-D.Y,D.X);const P Q[4]={X-O-D*.6,Y-O+D*.6,Y+O+D*.6,X+O-D*.6};V E[4];for(int I=0;I<4;++I)E[I]=F.At(A+Q[I].X*S,Z+Q[I].Y*S,1.7);Plaque(M,E[0],E[1],E[2],E[3],W*.45*S,0,0,.12,.02,K,nullptr,F.N);};
    Limb({0,.12},{0,.5},.24);Limb({0,.14},{-.24,-.5},.15);Limb({0,.14},{.22,-.18},.15);Limb({.2,-.16},{.26,-.5},.14);Limb({0,.46},{-.28,.16},.12);Limb({0,.46},{.28,.2},.12);
    const int I=M.Vertex(F.At(A,Z+.72*S,1.8),F.N,K);for(int J=0;J<14;++J){const V D=Rad(J*PI/7);M.Vertex(F.At(A+D.X*.15*S,Z+(.72+D.Y*.15)*S,1.8),F.N,K);}for(int J=0;J<14;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%14);
}
static void CrossingSign(Batch& M)
{
    const FSkin Shell(M,ESurf::Plastic);Flange(M,V::ZeroVector,10,3.3,Foot);Lathe(M,V::ZeroVector,{{3.3,2,Mast},{3.1,206,Mast},{3.8,206,Foot},{3.8,208.6,Foot},{0,210,Foot}},12);for(double Z:{166.,196.})Clamp0(M,Z,3.6);
    // Plate with a folded rim, white line, the sign on it.
    Stack(M,{{-3.6,-1,-24,24,4,156,Shade(Blue,.75)},{-4,-1,-25,25,5,157,Shade(Blue,.8)},{-4,-1,-25,25,5,205,Shade(Blue,.8)},{-3.6,-1,-24,24,4,206,Shade(Blue,.9)}},true);const FFace F=Sheet(-4,-25,25,156);Plaque(M,F,.8,49.2,.8,49.2,5,0,.5,.3,White);Plaque(M,F,2.4,47.6,2.4,47.6,4,.5,.7,.1,Blue);
    Plaque(M,F.At(5,7),F.At(45,7),F.At(25.4,43.6),F.At(24.6,43.6),2.4,0,.6,.95,.1,White,nullptr,F.N);WalkingMan(M,F,25,18,18,Ink);
    // Lines of the crossing under the walker.
    for(int J=0;J<4;++J)PlateOn(M,F,13.6+J*6.4,17.2+J*6.4,8.6,10.4,1.8,Ink);Lathe(M,V(0,0,84),{{3.5,0,White},{3.5,10,White}},12);Lathe(M,V(0,0,94),{{3.5,0,Coral},{3.5,10,Coral}},12);
}
static void FingerPost(Batch& M)
{
    const FSkin Shell(M,ESurf::Plastic);Flange(M,V::ZeroVector,13,5,Foot);Lathe(M,V::ZeroVector,{{5,2,Mast},{4.5,226,Mast},{4.5,226,Shade(Teal,.8)},{6,228,Teal},{6,232,Teal},{3,236,Teal},{0,241,Teal}},14);Lathe(M,V(0,0,60),{{5.6,0,Teal},{5.6,6,Teal}},14);
    struct FArm {double Z,Yaw;C K;int Icon;};
    for(const FArm& A:{FArm{202,-20,Teal,6},FArm{180,160,Coral,1},FArm{158,64,Yellow,2}})
    {
        const FSpot Arm(M,V(0,0,A.Z),A.Yaw);const double L=74,H=8.5;Lathe(M,V(0,0,-7),{{5.7,0,Shade(A.K,.8)},{6.3,1,Shade(A.K,.85)},{6.3,13,Shade(A.K,.85)},{5.7,14,Shade(A.K,.8)}},14);for(double Z:{-4.,4.})Lathe(M,V(6.4,0,Z),{{0,0,Steel},{1.1,.2,Steel},{0,1,Steel}},5);
        for(double E:{-1.,1.})
        {
            const V N(0,E,0);const V Q[7]={V(5,E*2.2,-H),V(L-11,E*2.2,-H),V(L-1.6,E*2.2,-1.8),V(L-.8,E*2.2,0),V(L-1.6,E*2.2,1.8),V(L-11,E*2.2,H),V(5,E*2.2,H)};const int I=M.Pos.Num();for(const V& X:Q)M.Vertex(X,N,A.K);
            for(int J=1;J<6;++J)Sew(M,I,I+J,I+J+1,I+J+1);
            const FFace F=E<0?FFace{V(4,-2.2,-H),V(1,0,0),V(0,-1,0)}:FFace{V(L,2.2,-H),V(-1,0,0),V(0,1,0)};SignIcon(M,F,E<0?14:L-14,H,.5,14,A.Icon,White);PlateOn(M,F,E<0?28:18,E<0?54:L-32,H-2,H+2,.5,White);
        }
        Pipe(M,{V(5,0,-H),V(L-11,0,-H),V(L-.8,0,0),V(L-11,0,H),V(5,0,H)},2.4,Shade(A.K,.92),6);
    }
}
static void TrafficCone(Batch& M,V At,double Size)
{
    const FSpot Spot(M,At,0,Size);const FSkin Shell(M,ESurf::Plastic);constexpr C Hot=0xff6a2e;
    Stack(M,{{-20,20,-20,20,5,0,Shade(Rubber0,1.1)},{-20.6,20.6,-20.6,20.6,6,1,Rubber0},{-20.6,20.6,-20.6,20.6,6,3.4,Rubber0},{-18,18,-18,18,5,4.6,Shade(Rubber0,1.2)}});
    Lathe(M,V::ZeroVector,{{16,4.4,Shade(Hot,.85)},{15,6,Hot},{14,8,Hot},{11.4,20,Hot},{11.4,20,White},{11.7,20.6,White},{9,33,White},{8.8,33.4,Hot},{7.4,40,Hot},{7.4,40,White},{7.7,40.6,White},{5.6,50,White},{5.4,50.4,Hot},{3.6,59,Hot},{3.6,61,Hot},{2.4,62,Shade(Hot,.9)},{2.4,58,Shadow0},{0,58,Shadow0}},16);
}
static void PavementRoller(Batch& M)
{
    // Small ride-on roller, points at local -X.
    const FSkin Shell(M,ESurf::Plastic);
    for(double X:{-46.,46.}){const FSpot Drum(M,V(X,0,21),FRotator(0,0,90));const FSkin Iron(M,ESurf::Metal);Lathe(M,V(0,0,-34),{{0,2,Shade(Steel,.8)},{16,2,Shade(Steel,.8)},{17,0,Steel},{19.6,0,Steel},{21,2,Alu},{21,66,Alu},{19.6,68,Steel},{17,68,Steel},{16,66,Shade(Steel,.8)},{0,66,Shade(Steel,.8)}},26);for(double E:{-1.,1.})Lathe(M,V(0,0,E>0?32.:-36.),{{6,0,Yellow},{6,4,Yellow}},12);}
    for(double E:{-1.,1.}){Soft(M,V(0,E*38,29),{106,5,8},Rubber0,FRotator::ZeroRotator,1.4);for(double X:{-46.,46.}){Soft(M,V(X,E*38,24),{12,5,14},Rubber0,FRotator::ZeroRotator,1.6);}}for(double X:{-68.,68.})Soft(M,V(X,0,28),{3,66,5},Rubber0,FRotator::ZeroRotator,1);
    Stack(M,{{-32,34,-29,29,7,28,Shade(Yellow,.8)},{-34,36,-31,31,9,32,Yellow},{-34,36,-31,31,9,58,Yellow},{-30,32,-27,27,8,63,Shade(Yellow,1.05)}});for(int D:{Left,Right})Louvres(M,SideOf(V(-34,-31,30),V(36,31,64),D),D==Left?8:36,D==Left?34:62,7,24,4,Shade(Yellow,.82));Plaque(M,SideOf(V(-34,-31,30),V(36,31,64),Back),12,50,8,24,3,0,.8,.6,Rubber0);
    Stack(M,{{-4,24,-18,18,5,60,Rubber0},{-5,26,-20,20,6,64,Rubber0},{-5,26,-20,20,6,70,Rubber0},{-2,22,-16,16,5,73,Shade(Rubber0,1.3)}});{const FSpot Lean(M,V(24,0,68),FRotator(-8,0,0));Stack(M,{{-3,4,-17,17,3,0,Rubber0},{-4,5,-19,19,4,4,Rubber0},{-4,5,-19,19,4,28,Rubber0},{-3,4,-15,15,3,33,Shade(Rubber0,1.3)}});}
    Rod(M,V(-26,0,62),V(-15,0,92),2.4,Rubber0,8);{const FSpot Wheel0(M,V(-14,0,93),FRotator(-24,0,0));Lathe(M,V::ZeroVector,{{10,-1.2,Rubber0},{11.4,0,Rubber0},{10,1.2,Rubber0},{8.6,0,Rubber0},{10,-1.2,Rubber0}},18);for(int I=0;I<3;++I)Rod(M,V::ZeroVector,Rad(I*2.094,9.6),1,Steel,5);}
    Pipe(M,{V(34,-30,58),V(37,-29,138),V(40,-24,146),V(40,24,146),V(37,29,138),V(34,30,58)},2.6,Rubber0,9);for(double E:{-1.,1.})HeadLamp(M,V(-34.6,E*20,48),V(-1,0,0),11,8);SpinLight(M,V(40,0,149),Amber,6);
}
static void Tuft(Batch& M)
{
    // Rank grass and two daisies where the mower cannot reach.
    const FSkin Leaf(M,ESurf::Leaf);for(int I=0;I<13;++I)
    {
        const double A=I*2.4,R=2+Noise(I,1,5)*6,High=10+Noise(I,2,5)*13,Out=4+Noise(I,3,5)*8,W=.8+Noise(I,5,5)*.5;const V D=Rad(A),S(-D.Y,D.X,0),O=D*R*V(1,.8,1)-V(0,0,1.5);const C K=Vary(I%3?0x7fb344:0x9cc654,I,2,5,.08);
        const V P0[3]={O,O+D*Out*.4+V(0,0,High*.62),O+D*Out+V(0,0,High)};for(int Face0=0;Face0<2;++Face0){const int I0=M.Pos.Num();const V N=(D*(Face0?1:-1)*.5+V(0,0,.8)).GetSafeNormal();const double Old=M.Sway;M.Vertex(P0[0]-S*W,N,Shade(K,.7));M.Vertex(P0[0]+S*W,N,Shade(K,.7));M.Sway=.2;M.Vertex(P0[1]+S*W*.8,N,K);M.Vertex(P0[1]-S*W*.8,N,K);M.Sway=.5;M.Vertex(P0[2],N,Shade(K,1.12));M.Sway=Old;if(Face0){M.TriangleIndex(I0,I0+1,I0+2);M.TriangleIndex(I0,I0+2,I0+3);M.TriangleIndex(I0+3,I0+2,I0+4);}else{M.TriangleIndex(I0,I0+2,I0+1);M.TriangleIndex(I0,I0+3,I0+2);M.TriangleIndex(I0+3,I0+4,I0+2);}}
    }
}
static void Trough(Batch& M)
{
    // Closes a dead end: a long planter with a reflecting band towards the street.
    {
        const FSkin Shell(M,ESurf::Concrete);constexpr C K=0xd3d9d9;Stack(M,{{-19,19,-62,62,5,-14,Shade(K,.8)},{-19,19,-62,62,5,3,Shade(K,.86)},{-17,17,-60,60,5,3,Shade(K,.7)},{-17,17,-60,60,5,6,Shade(K,.7)},{-22,22,-65,65,7,7,K},{-23,23,-66,66,7,32,K},{-22,22,-65,65,7,35,Shade(K,1.05)},{-17,17,-60,60,4,35,Shade(K,1.05)},{-16.4,16.4,-59.4,59.4,4,30,Shade(K,.7)}});
        for(double Y:{-22.,22.})for(double E:{-1.,1.})Seam(M,{V(E*22.8,Y,8),V(E*23.3,Y,32)},V(E,0,0),1.2,Shade(K,.74));
    }
    {const FSkin Mould(M,ESurf::Soil);Stack(M,{{-17,17,-60,60,4,29,0x5d4a3c},{-17,17,-60,60,4,31,0x5d4a3c}});for(int I=0;I<16;++I)Spark(M,V((Noise(I,1,3)-.5)*30,-55+I*7.2,31),1.8+Noise(I,2,3)*1.4,I%3?C(0x6d5848):C(0x4a3a2f));}
    // It stands at the end of the street, so its back is local -X seen from outside: reflectors on the side of the cars.
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<9;++I)Plaque(M,V(23.2,-54+I*12,16),V(23.2,-42+I*12,16),V(23.4,-42+I*12,25),V(23.4,-54+I*12,25),0,0,0,.6,.2,I%2?C(White):C(0xff5b4a),nullptr,V(1,0,0));}
    for(int I=0;I<6;++I){const double Y=-51+I*20.4;Plant(M,V((I%2?4:-4),Y,30),I%3==1?.95:.78,I%3==1?Blades:Bloom,I*7+3,I%4==0?C(Yellow):I%2?C(White):C(Coral));}
}

void Model(Batch& M,EGear Gear)
{
    switch(Gear)
    {
    case EGear::Lamp:Lantern(M,false);break;
    case EGear::Twin:Lantern(M,true);break;
    case EGear::Shelter:Shelter(M);break;
    case EGear::Pole:StopSign(M,V::ZeroVector);break;
    case EGear::Seat:Pad(M,34,74);BenchSeat(M,V(4,0,2),0,Kit::Decking,Ink);break;
    case EGear::Bins:Pad(M,26,46);LitterBin(M,V(0,-21,2),0,Teal);LitterBin(M,V(0,21,2),0,0x6f7d86);break;
    case EGear::Bollard:
    {
        const FSpot Small(M,V::ZeroVector,0,.86);const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{12,-10,Foot},{12,.8,Foot},{11,1.8,Foot},{9,2,Rubber0},{8.4,4,Rubber0},{8,8,Rubber0},{8,34.6,Rubber0},{6.8,35.4,Rubber0},{6.8,36.4,Rubber0}},14);Lathe(M,V::ZeroVector,{{6.8,42.8,Rubber0},{7,43.2,Rubber0},{8.4,43.8,Rubber0},{8.4,50,Rubber0},{7.4,53.6,Rubber0},{4.6,56,Shade(Rubber0,1.2)},{0,57,Shade(Rubber0,1.2)}},14);
        for(int I=0;I<4;++I)Lathe(M,Rad(I*PI*.5+.78,10.4,1.4),{{1.3,0,Steel},{1.3,1.2,Alu},{0,1.6,Alu}},6);for(double Z:{16.,24.})Lathe(M,V(0,0,Z),{{8.2,0,White},{8.2,3.6,White}},14);const FSkin Shine(M,ESurf::Glow);Lathe(M,V::ZeroVector,{{7.4,35.6,0xffe9a8},{7.6,39.5,0xfff0c0},{7.4,43.4,0xffe9a8}},14);break;
    }
    case EGear::Bikes:
    {
        // Painted bay with kerbs, a dock for every wheel, a post that tells how it works.
        {const FSkin Tar(M,ESurf::Asphalt);Stack(M,{{-44,44,-76,76,6,-14,0x47505a},{-44,44,-76,76,6,.8,0x47505a},{-43,43,-75,75,5,1.6,0x4f5a66}});for(int I=0;I<4;++I)Soft(M,V(0,-69+I*46.,1.9),{74,3.6,.8},White,FRotator::ZeroRotator,.3);}
        const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<3;++I){const double Y=-46+I*46.;Stack(M,{{-62,-46,Y-8,Y+8,3,1,Steel},{-62,-46,Y-8,Y+8,3,3,Steel}});Stack(M,{{-59,-49,Y-5,Y+5,3,2,Teal},{-59,-49,Y-5,Y+5,3,30,Teal},{-58,-50,Y-4,Y+4,3,34,Shade(Teal,1.1)}});const FSkin Shine(M,ESurf::Glow);Soft(M,V(-54,Y,34),{4,5,1.4},I==1?C(Amber):C(0x5fe08a),FRotator::ZeroRotator,.5);}
        constexpr C Fleet[]={0x2fb7a6,0xffc53d,0x2fb7a6};for(int I=0;I<3;++I)EBike(M,V(4,-46+I*46.,2),I==1?8:4,Fleet[I]);break;
    }
    case EGear::Rack:
    {
        Pad(M,36,70);{const FSkin Tube0(M,ESurf::Metal);for(int I=0;I<4;++I){const double Y=-51+I*34.;Pipe(M,{V(-24,Y,2),V(-24,Y,40),V(-21.4,Y,47),V(-15,Y,50.6),V(15,Y,50.6),V(21.4,Y,47),V(24,Y,40),V(24,Y,2)},2.4,0xd5dcdf,10);for(double E:{-24.,24.}){Lathe(M,V(E,Y,2.4),{{6,0,Steel},{6,1.2,Steel},{3.2,1.6,Steel},{2.8,3.4,Steel}},12);for(double Q:{-1.,1.})Spark(M,V(E,Y+Q*4.4,3.6),1,Alu);}}}
        EBike(M,V(2,-34,2),4,Coral);EBike(M,V(-1,34,2),176,0x5d86d8);break;
    }
    case EGear::Cabinet:
    {
        // Two doors with hinges, vents and a lock, a sloping lid, a plinth. The cat came with it.
        Pad(M,28,44,4);constexpr C K=0x9db3ab;{const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-16,16,-32,32,2,3.6,0x5b6a65},{-16,16,-32,32,2,8,0x5b6a65}});Stack(M,{{-18,18,-34,34,3,8,Shade(K,.8)},{-18,18,-34,34,3,90,K}},true);Stack(M,{{-20,20,-36,36,3,88.6,Shade(K,.8)},{-22,22,-38,38,4,90,0x8aa099},{-22,22,-38,38,4,93,0xa9bdb5},{-19,20,-35,35,3,96.4,0xb4c6bf}},true);
            const FFace F=SideOf(V(-18,-34,8),V(18,34,90),Front);for(int I=0;I<2;++I){const double A=I?35.:1.6,B=I?66.4:33;Plaque(M,F,A,B,3,79,1.6,0,1.4,.8,0xa7bcb4);Louvres(M,F,A+5,B-5,60,74,4,0x93a9a1);for(double Z:{12.,40.,70.})Hinge(M,F.At(I?B+.4:A-.4,Z,1.4),6,Shade(K,.8));}SignIcon(M,F,50.6,36,1.8,20,9,Yellow);Plaque(M,F,28.6,31.8,34,46,1.2,1.4,2.4,.4,Rubber0);Padlock(M,F,30.2,30,1.6);
            for(int D:{Left,Right}){const FFace G=SideOf(V(-18,-34,8),V(18,34,90),D);Plaque(M,G,5,31,8,46,2,0,.8,.6,Shade(K,1.03));Louvres(M,G,8,28,56,74,5,0x93a9a1);}for(double Y:{-24.,24.})Lathe(M,V(6,Y,96),{{2.6,0,Steel},{2.6,2,Steel},{0,3,Steel}},8);}
        Cat(M,V(-2,8,96),30,0xe6a04c,true);break;
    }
    case EGear::Hydrant:
    {
        Pad(M,20,20);const FSkin Shell(M,ESurf::Plastic);constexpr C Red=0xe0402f;Lathe(M,V::ZeroVector,{{14,2,Shade(Red,.8)},{14,4.6,Red},{13,5.6,Red},{10,6,Red},{9.2,8,Red},{9,42,Red},{9.6,44,Red},{12.6,45,Shade(Red,.9)},{12.6,49,Shade(Red,.9)},{10.4,50,Red},{9.8,56,Red},{7.4,62,Red},{4,65.6,Red},{3.6,67,Red},{3.6,68,Yellow},{4.4,68.4,Yellow},{4.4,72,Yellow},{0,73.6,Yellow}},18);
        for(int I=0;I<8;++I)Lathe(M,Rad(I*PI/4+.2,11.4,4.8),{{1.3,0,Steel},{1.3,1.2,Steel},{0,1.6,Alu}},6);for(int I=0;I<8;++I)Lathe(M,Rad(I*PI/4+.2,11.4,49),{{1.1,0,Shade(Red,.8)},{1.1,1,Shade(Red,.8)},{0,1.3,Shade(Red,.8)}},6);for(int I=0;I<6;++I)Rod(M,Rad(I*PI/3,9.2,10),Rad(I*PI/3,9.1,41),.8,Shade(Red,1.12),4);
        auto Outlet=[&](FRotator Turn,V At,double R){const FSpot Cap0(M,At,Turn);Lathe(M,V::ZeroVector,{{R,0,Red},{R,5,Red},{R+1.2,5.4,Shade(Red,.85)},{R+1.2,7,Shade(Red,.85)},{R-.6,7.2,Yellow},{R-.4,10.4,Yellow},{R*.4,11,Yellow},{R*.36,13,Yellow},{0,13.4,Yellow}},14);};for(double E:{-1.,1.})Outlet(FRotator(0,0,E>0?-90:90),V(0,E*7,34),5.4);Outlet(FRotator(90,0,0),V(-7,0,30),7);
        {const FSkin Steel0(M,ESurf::Metal);TArray<V,TInlineAllocator<8>> Chain;for(int I=0;I<=6;++I)Chain.Add(V(-15+I*1.2,I*1.6,22-FMath::Sin(I*PI/6)*6+I*1.6));Pipe(M,Chain,.6,Steel,4);}break;
    }
    case EGear::Crossing:CrossingSign(M);break;
    case EGear::Finger:FingerPost(M);break;
    case EGear::PostBox:
    {
        // Slot under a hood, collection plate, door with hinges and lock.
        Pad(M,27,29);const FSkin Shell(M,ESurf::Plastic);constexpr C PostGreen=0x14795a;Stack(M,{{-19,19,-21,21,4,2,Shade(PostGreen,.55)},{-19,19,-21,21,4,11,Shade(PostGreen,.6)}});Stack(M,{{-20,20,-22,22,7,11,Shade(PostGreen,.8)},{-21,21,-23,23,8,13,PostGreen},{-21,21,-23,23,8,92,PostGreen}});Stack(M,{{-21,21,-23,23,8,91,Shade(PostGreen,.7)},{-23,23,-25,25,10,92.6,Shade(PostGreen,1.04)},{-23,23,-25,25,10,97,Shade(PostGreen,1.04)},{-20,20,-22,22,9,102,Shade(PostGreen,1.08)},{-12,12,-14,14,6,105.6,Shade(PostGreen,1.12)}});
        const FFace F=SideOf(V(-21,-23,11),V(21,23,92),Front);Plaque(M,F,7.6,38.4,58,72,3,0,1.6,1,Yellow);Plaque(M,F,11,35,62.6,66.6,1.4,1.6,1.75,.1,Shadow0);Soft(M,F.At(23,71,3.6),{8,30,2.4},Shade(PostGreen,1.06),FRotator(16,0,0),.8);Plaque(M,F,6,40,5,53,3,0,.9,.7,Shade(PostGreen,1.06));SignIcon(M,F,23,34,1.4,22,8,Yellow);Plaque(M,F,12,34,9,20,1.6,.9,1.3,.3,White);for(int I=0;I<3;++I)PlateOn(M,F,14,32-I*4,17-I*3.4,18.2-I*3.4,1.5,0x4b5a64);for(double Z:{14.,44.})Hinge(M,F.At(5.4,Z,1),7,Shade(PostGreen,.7));Spark(M,F.At(37,30,1.4),1.6,Chrome);break;
    }
    case EGear::Cone:TrafficCone(M,V::ZeroVector,1);break;
    case EGear::Barrier:
    {
        const FSkin Shell(M,ESurf::Plastic);for(double Y:{-44.,44.}){Stack(M,{{-23,23,Y-5,Y+5,3,0,Rubber0},{-23,23,Y-5,Y+5,3,5,Rubber0},{-18,18,Y-4,Y+4,3,7,Shade(Rubber0,1.2)}});Soft(M,V(0,Y,42),{5,6,74},Alu,FRotator::ZeroRotator,1.2);for(double E:{-1.,1.})Rod(M,V(E*18,Y,6),V(0,Y,26),1.2,Steel,5);}
        for(double Z:{34.,62.}){Stack(M,{{-6.6,-2,-57,57,1.6,Z-9,0xe9ecec},{-7,-1.8,-57.6,57.6,2,Z-8,White},{-7,-1.8,-57.6,57.6,2,Z+8,White},{-6.6,-2,-57,57,1.6,Z+9,White}},true);const FFace F=Sheet(-7,-57.6,57.6,Z-8);for(int I=0;I<6;++I)Plaque(M,F.At(3+I*19,.6),F.At(12+I*19,.6),F.At(18.6+I*19,15.4),F.At(9.6+I*19,15.4),.4,0,0,.3,.1,0xf0452f,nullptr,F.N);}
        for(double Y:{-44.,44.})SpinLight(M,V(0,Y,79),Amber,5);break;
    }
    case EGear::Roller:PavementRoller(M);break;
    case EGear::Heap:
    {
        {const FSkin Grit(M,ESurf::Stone);const int Old=M.TileSeed;M.TileSeed=9;M.Oval(V(0,0,-2),V(44,38,30),0x8d8f90,18,9,.12);M.Oval(V(16,-14,-3),V(30,26,20),0x969899,14,7,.14);M.TileSeed=Old;for(int I=0;I<34;++I){const double A=I*2.4,R=38+Noise(I,3,9)*13;M.Oval(Rad(A,R*(I%4?1.:.8),I%4?1.:9.),V(2.6+Noise(I,1,9)*2.6,2.4+Noise(I,2,9)*2,1.8+Noise(I,4,9)*1.8),Vary(0x9ea1a2,I,1,9,.1),6,4);}}
        {const FSkin Wood0(M,ESurf::Wood);Rod(M,V(-14,6,16),V(-42,25,82),1.9,0xc99a5f,8);}{const FSkin Shell(M,ESurf::Plastic);const FSpot Grip(M,V(-44,26,86),FRotator(-66,-34,0));Pipe(M,{V(0,-1,-4),V(0,-6,2),V(0,-6,8),V(0,6,8),V(0,6,2),V(0,1,-4)},1.2,Rubber0,6);}{const FSkin Metal0(M,ESurf::Metal);const FSpot Blade0(M,V(-9,2,12),FRotator(-58,-34,0));Stack(M,{{-12,11,-9,9,4,-1.2,Steel},{-12,11,-9,9,4,1.2,Alu}},true);Rod(M,V(10,0,1),V(20,0,1),2.2,Steel,7);}break;
    }
    case EGear::Tuft:Tuft(M);break;
    case EGear::Trough:Trough(M);break;
    default:
    {
        // Round raised bed for the middle of a small roundabout or a square: coping stones with joints, mulch, planting in rings.
        {const FSkin Edge(M,ESurf::Concrete);Lathe(M,V::ZeroVector,{{70,-14,0xb3b9b9},{70,3,0xc3c8c8},{68.6,3.4,0x9aa1a1},{68.6,12,0xd0d5d5},{71,12.6,0xa9b0b0},{72.4,13.6,0xdfe3e3},{72.4,17,0xe4e8e8},{71,18.6,0xe8ebeb},{58,18.6,0xe4e8e8},{57,17.6,0xd0d5d5},{57,13,0xa9b0b0}},44);for(int I=0;I<14;++I){const double A=I*2*PI/14;Seam(M,{Rad(A,72.8,13.4),Rad(A,72.7,17.2),Rad(A,71,19),Rad(A,58,19)},Rad(A,.6,1),1.1,0x9aa1a1);}}
        {const FSkin Soil0(M,ESurf::Soil);Lathe(M,V::ZeroVector,{{57,13,0x5d4a3c},{40,16.4,0x64503f},{0,19,0x5d4a3c}},24);for(int I=0;I<26;++I)Spark(M,Rad(I*2.4,14+I*1.6,16),1.6+Noise(I,1,7)*1.8,I%3?C(0x7a604c):C(0x46372c));}
        for(int I=0;I<11;++I)Plant(M,Rad(I*2*PI/11,45,13),.78+Noise(I,2,7)*.2,Bloom,I*7+3,I%3==0?C(Yellow):I%3==1?C(Coral):C(White));for(int I=0;I<5;++I)Plant(M,Rad(I*2*PI/5+.4,22,15),1.05,I%2?Blades:Shrub,I*5+2);Plant(M,V(0,0,15),1.9,Palm,4);break;
    }
    }
}
}
