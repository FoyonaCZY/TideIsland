#include "IslandBuildings.h"
#include "IslandCoach.h"

// Water, power, waste, signal, parcels.
namespace Tide::Clay::Kit
{
struct FBasin {V At;double R;};
static FBasin BasinAt(const FSite& S,int I){const double Y=S.Side;constexpr double Z=38;return I==0?FBasin{V(-112,-Y*112,Z),104}:I==1?FBasin{V(118,-Y*128,Z),92}:FBasin{V(-138,Y*152,Z),70};}
void WaterStation(FSite& S)
{
    // Open blue basins with turning bridges, fat pipes, a round tank on a stalk with a drop on it.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;constexpr C Aqua=0x2aa9dc,Navy=0x1f6fb5;const double X0=36,X1=212,A=FMath::Min(Y*26,Y*216),B=FMath::Max(Y*26,Y*216),H=N<3?126:140;S.Reach(H);S.Trace=0xa9e6ff;
    Pavement(S,-243,243,-243,243,0xdbe4e8,0xb9dcea,1,54);Footing(S,V(X0,A,F),V(X1,B,F),5);
    FMass Q(V(X0,A,F),V(X1,B,H),S.Style==0?EWall::Render:L.Skin,S.Style==0?C(White):L.Wall,L.Frame);Q.Round=14;Q.Band=30;Q.BandPaint=Aqua;Q.Holes[Front].Add({(A+B)*.5-Y*44,38,78,52,EHole::Slide});Q.Holes[Front].Add({(A+B)*.5+Y*48,0,60,96,EHole::Shutter,Aqua});for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,44,96,44});Q.Holes[Back].Add({(A+B)*.5,0,58,96,EHole::Door});Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,H),9,S.Style==0?C(White):L.Wall,Aqua,0xcad5d9,14);
    for(int I=0;I<N;++I)
    {
        const auto P0=BasinAt(S,I);const V O=V(P0.At.X,P0.At.Y,S.Lift(P0.At.X,P0.At.Y));const double R=P0.R,Z=P0.At.Z;{const FSkin Wall0(M,ESurf::Concrete);Lathe(M,V(O.X,O.Y,0),{{R+4,-34,0xb9c5ca},{R+4,2,0xc6d0d4},{R,3,0xcfd9dd},{R,Z-9,0xe3eaec},{R+1,Z-9,Aqua},{R+1,Z+1,Aqua},{R,Z+1,Shade(Aqua,.7)},{R+3,Z+2,White},{R+3.4,Z+3,White},{R+3.4,Z+8,White},{R+2.4,Z+9,White},{R-5,Z+9,White},{R-6,Z+8,White},{R-6,Z+2,0xcfe6ee},{R-6,Z+2,Shade(Aqua,.8)},{R-6,Z-6,0x9fd8ea}},36);
            // Posts cast into the wall, joints in the capping, an iron ladder.
            for(int J=0;J<12;++J){const double Ang=(J+.5)*PI/6;const V Dir=Rad(Ang);const FSpot Post0(M,V(O.X,O.Y,0)+Dir*(R+1.4),FMath::RadiansToDegrees(Ang));Soft(M,V(0,0,(Z-9)*.5),{5,12,Z-9},0xd7e0e3,FRotator::ZeroRotator,1.4);Seam(M,{V(1.6,0,Z+9.2),V(-6.4,0,Z+9.2)},V::UpVector,1,0xb9c6ca);}if(S.Done()){const V Qs=V(O.X,O.Y,0)+Rad(PI*(I%2?1.2:.8),R+6);LadderUp(M,Qs+V(0,0,2),Qs+V(0,0,Z+22),Rad(PI*(I%2?1.2:.8)),Yellow,false);}}
        if(!S.Done())continue;const FSkin Water(M,ESurf::Glow);Lathe(M,V(O.X,O.Y,0),{{R-5,Z,0x1f95cc},{R*.6,Z+.4,0x2fa9da},{0,Z+.8,0x4fc0e6}},30);for(double Qs:{.34,.62,.86})for(int J=0;J<3;++J){TArray<V,TInlineAllocator<12>> Arc;const double A0=J*2.1+Qs*7;for(int K=0;K<=8;++K)Arc.Add(V(O.X,O.Y,Z+1.4)+Rad(A0+K*.11,R*Qs));Seam(M,Arc,V::UpVector,1.3,0xb9eefa);}Lathe(M,V(O.X,O.Y,Z+.6),{{R-6,0,0xd9f4fb},{R-9,.5,0x74cde8}},36);
    }
    if(!S.Done())return;
    // Pipes from basin to pump house with red valve wheels.
    auto Main=[&](std::initializer_list<V> Path,double R0,C K){{const FSkin Metal0(M,ESurf::Plastic);Pipe(M,Path,R0,K,10);}};Main({V(-40,-Y*66,24),V(-10,-Y*40,24),V(-10,Y*70,24),V(X0+4,Y*70,24)},12,Aqua);Main({V(-60,-Y*22,58),V(-60,Y*8,24),V(14,Y*30,24),V(14,Y*52,24),V(X0+4,Y*52,24)},8,White);if(N>1)Main({V(118,-Y*42,24),V(118,Y*30,24)},12,Aqua);
    {const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<2;++I){const V Q0(-10,Y*(-6+I*44),24);for(double E:{-17.,17.}){const FSpot Turn0(M,Q0+V(0,E,0),FRotator(0,0,-90));Lathe(M,V::ZeroVector,{{16.4,-1.8,Navy},{16.4,1.8,Navy}},14);for(int K=0;K<8;++K)for(double W:{-1.,1.})Lathe(M,Rad(K*PI/4,14.2,W*1.8),{{1.4,-1.4,Steel},{1.4,1.4,Steel},{0,1.6,Steel}},6);}
        Lathe(M,Q0-V(0,0,16),{{10,0,Navy},{15,5,Navy},{16,14,Navy},{15,25,Navy},{10,30,Navy},{10,30,Shade(Navy,1.2)},{12,31,Shade(Navy,1.2)},{12,34,Shade(Navy,1.2)},{5,35,Navy},{4,39,Navy},{2.4,40,Steel},{2.4,52,Steel},{0,53,Steel}},14);TArray<V,TInlineAllocator<20>> Ring;for(int J=0;J<=16;++J)Ring.Add(Q0+V(0,0,33)+Rad(J*PI/8,14));Pipe(M,Ring,1.9,Coral,6);for(int J=0;J<3;++J)Rod(M,Q0+V(0,0,33)+Rad(J*PI/3,13),Q0+V(0,0,33)-Rad(J*PI/3,13),1.6,Coral,4);}}
    {
        // Tank on a stalk. The big drop faces the street.
        const V O=N>2?V(20,Y*-8,0):V(-126,Y*146,0);const double Stem=N==1?196:N==2?232:276,R=N==1?64:N==2?72:80;const V Head=O+V(0,0,Stem+R*.86);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(O.X,O.Y,S.Lift(O.X,O.Y)),{{50,-20,Concrete},{50,2,Concrete},{48,3.4,Concrete},{44,3.6,White},{43,4,White},{42,8,White},{31,15,White},{22,25,White},{17,40,White},{15,60,White},{15,60,White},{15,Stem*.42,White},{15,Stem*.42,0xdfe5e7},{15.7,Stem*.42+.3,0xdfe5e7},{15.7,Stem*.42+2.4,0xdfe5e7},{15,Stem*.42+2.8,0xdfe5e7},{15,Stem*.42+2.8,White},{15,Stem*.72,White},{15,Stem*.72,0xdfe5e7},{15.7,Stem*.72+.3,0xdfe5e7},{15.7,Stem*.72+2.4,0xdfe5e7},{15,Stem*.72+2.8,0xdfe5e7},{15,Stem*.72+2.8,White},{15,Stem-20,White},{15,Stem-20,White},{18,Stem-6,White},{26,Stem+8,White}},20);M.Oval(Head,V(R,R,R*.94),White,28,18);{TArray<FTurn,TInlineAllocator<8>> Belt;for(int J=0;J<=6;++J){const double Zb=FMath::Lerp(-.2,.16,J/6.);Belt.Add({R*(FMath::Sqrt(1-FMath::Square(Zb/.94))+.012),R*Zb,Aqua});}Lathe(M,Head,Belt,28);}
            // Plates are welded along these lines, bolts hold the foot, a gallery runs round below the belt.
            for(int J=0;J<10;++J){const double Ang=J*PI/5+.2;TArray<V,TInlineAllocator<12>> Rib;for(int K=0;K<=7;++K){const double Bs=FMath::Lerp(.2,1.36,K/7.);Rib.Add(Head+V(FMath::Cos(Ang)*FMath::Cos(Bs)*R*1.003,FMath::Sin(Ang)*FMath::Cos(Bs)*R*1.003,FMath::Sin(Bs)*R*.943));}Seam(M,Rib,Rad(Ang,1,.8),.9,0xd5dcde);Lathe(M,V(O.X,O.Y,S.Lift(O.X,O.Y))+Rad(Ang,46.4,3.4),{{1.8,0,Alu},{1.8,2.4,Alu},{0,3,Alu}},6);}
            const double Gz=-R*.36,Gr=R*.98;Lathe(M,Head+V(0,0,Gz),{{Gr*.9,-2,Shade(Steel,.8)},{Gr+9,-2,Shade(Steel,.8)},{Gr+9.6,-1,Alu},{Gr+9.6,1,Alu},{Gr*.9,1,Steel}},28);TArray<V,TInlineAllocator<32>> Hand;for(int J=0;J<=24;++J){const V Qs=Head+Rad(J*PI/12,Gr+8,Gz);Hand.Add(Qs+V(0,0,17));if(J<24&&J%2==0)Rod(M,Qs,Qs+V(0,0,17),.8,White,4);}Pipe(M,Hand,.9,White,5);for(V& Qs:Hand)Qs.Z-=8;Pipe(M,Hand,.6,White,4);
            Lathe(M,Head+V(0,0,R*.9),{{13,0,Steel},{13,3.4,Steel},{12,4.4,Alu},{4,6,Alu},{3,8,Steel},{3,13,Steel},{0,14,Steel}},12);}
        {const FSpot Drop(M,Head+V(-R-1,0,R*.02),0,R/64);const FSkin Shine(M,ESurf::Glow);Worm(M,Curve({{V(0,0,-30),.5,0x35b8f0},{V(0,0,-26),14,0x35b8f0},{V(0,0,-8),23,0x4ac4f5},{V(0,0,12),14,0x6fd6fa},{V(0,0,36),.5,0xa9eaff}},3),14,V(.5,1,1));Ball(M,V(-10,-8,-10),V(3,4,8),White,7,4);}S.Lamp(Head+V(-R-60,0,0),0x9fe0ff,1);S.Blink(Head+V(0,0,R*.94+14),4.4,0xff5b4a,0);
        LadderUp(M,O+V(0,-Y*21,30),O+V(0,-Y*21,Stem+R*.42),V(0,-Y,0),Yellow);
    }
    if(N>1)for(int I=0;I<2;++I)SolarPanel(M,V(X0+60+I*70,(A+B)*.5,H-7),64,104,0);else RoofGear(S,V(X0+20,A+20,H-9),V(X1-20,B-20,H-9),2,2);Railing(M,S.Floor(-232,-Y*226,4),S.Floor(-232,-Y*40,4),52,White,4);SortBins(M,S.Floor(20,Y*226,4),90,2);ABoard(M,S.Floor(-222,Y*20,4),0,Aqua,18);{const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);LightBox(S,Fr,Fr.Map((A+B)*.5+Y*48),H-F-16,40,20,Aqua,White,18);}
    S.Lamp(V(X0-60,(A+B)*.5,90),0xe6f6ff,1);S.Lamp(V(-110,-Y*110,70),0x7fd8ff,1);
}

void GiantArrows(Batch& M,V At,double Size,C K)
{
    // Three arrows chasing each other in a triangle.
    const FSpot Spot(M,At,0,Size);const FSkin Shine(M,ESurf::Glow);auto Pt0=[](double A,double R){return V(0,FMath::Sin(A)*R,FMath::Cos(A)*R);};
    for(int I=0;I<3;++I){const double A=I*2*PI/3;const V P0=Pt0(A+.3,60),P1=Pt0(A+2*PI/3-.62,60),D=(P1-P0).GetSafeNormal(),Out=V::CrossProduct(D,V::ForwardVector).GetSafeNormal();const C T=I==0?K:I==1?Shade(K,1.1):Shade(K,.92);Pipe(M,{Pt0(A-.16,56),P0,P1},12,T,8,12);for(double X:{-11.,11.}){const V O(X,0,0);const V Q0=P1-Out*27+O,Q1=P1+Out*27+O,Tip=P1+D*34+O;if((V::CrossProduct(Q1-Q0,Tip-Q0).X>0)==(X>0))M.Tri(Q0,Q1,Tip,T);else M.Tri(Q1,Q0,Tip,T);}
        const V O(11,0,0);const V E[3]={P1-Out*27,P1+D*34,P1+Out*27};for(int J=0;J<3;++J){const V A0=E[J],B0=E[(J+1)%3];Face(M,A0-O,B0-O,B0+O,A0+O,Shade(T,.85));Face(M,B0-O,A0-O,A0+O,B0+O,Shade(T,.85));}}
}
void SortingDepot(FSite& S)
{
    // Four bays, four colours, a small refuse truck. Bales leave on a belt.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=54,X1=216,W=N==1?186:214,H=N==1?138:N==2?152:166;S.Reach(H);constexpr C Green0=0x35b56a;const C Wall=S.Style==0?C(White):S.Style==1?S.Look.Wall:S.Style==2?C(0x6b7780):S.Style==3?S.Look.Wall:C(Clinker);constexpr C Bays[]={0x2f86e0,0x35b56a,0xffc53d,0xe8554a,0x8a97a0};const int Count=N==1?4:5;
    YardFloor(S,-243,243,-243,243,0xaab3b7,ESurf::Concrete);Footing(S,V(X0-14,-W,F),V(X1,W,F),4);FMass Q(V(X0,-W,F),V(X1,W,H),S.Style==3?EWall::Board:S.Style==4?EWall::Brick:EWall::Sheet,Wall,Green0);Q.Skip=1<<Front;Q.Band=24;Q.BandPaint=Green0;for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,74,80,34});Raise(S,Q);
    if(S.Stage>=2)
    {
        // Lean roof that lifts towards the street.
        const double Front0=H+26;const FSkin Shell(M,S.Done()?ESurf::Plastic:ESurf::Concrete);const V R0(X0-58,-W-14,Front0),R1(X0-58,W+14,Front0),R2(X1+8,W+14,H-4),R3(X1+8,-W-14,H-4),T(0,0,12);Face(M,R0+T,R3+T,R2+T,R1+T,0xe3e9eb);Face(M,R1,R2,R3,R0,0xb9c8cc);
        // Sheets with raised seams, a fascia in lengths, a gutter with its pipe at the low side, purlins below.
        const V Down=(R3-R0).GetSafeNormal(),Nn=V::CrossProduct(Down,V::RightVector).GetSafeNormal();const double Tilt0=FMath::RadiansToDegrees(FMath::Asin(Down.Z)),Run=(R3-R0).Size();const int Ribs=FMath::RoundToInt(W*2/36);for(int I=0;I<=Ribs;++I)Soft(M,FMath::Lerp(R0+R3,R1+R2,double(I)/Ribs)*.5+T+Nn*(Nn.Z<0?-1.:1.)*1.,{Run-3,2.2,3},0xd5dddf,FRotator(Tilt0,0,0),.6);for(double E:{.33,.66})Seam(M,{FMath::Lerp(R0,R3,E)+T+V(0,0,.25),FMath::Lerp(R1,R2,E)+T+V(0,0,.25)},V::UpVector,1.2,0xb9c5c8);
        auto Trim=[&](V A,V B,V Out){Face(M,A-V(0,0,3),B-V(0,0,3),B+T+V(0,0,1.6),A+T+V(0,0,1.6),Green0);const V M0=(A+B)*.5+Out*1.2+V(0,0,T.Z+.6);const double Len=(B-A).Size();Soft(M,M0,{4,Len+3,3.6},Shade(Green0,1.08),FRotationMatrix::MakeFromYZ(B-A,V::UpVector).Rotator(),1);const int N0=FMath::Max(1,int(Len/90));for(int I=1;I<N0;++I){const V Q=FMath::Lerp(A,B,double(I)/N0)+Out*.25;Seam(M,{Q-V(0,0,2.6),Q+V(0,0,10)},Out,.9,Shade(Green0,.72));}};
        Trim(R1,R0,-V::ForwardVector);Trim(R0,R3,-V::RightVector);Trim(R3,R2,V::ForwardVector);Trim(R2,R1,V::RightVector);{const FSkin Metal0(M,ESurf::Metal);Pipe(M,{R2+V(3,-10,2),R2+V(3,-10,-8),V(X1+5,W-10,H-26),V(X1+5,W-10,16)},2.6,Alu,8);for(int I=1;I<4;++I){const double Qs=I/4.;Rod(M,FMath::Lerp(R0,R3,Qs)+V(0,8,-3),FMath::Lerp(R1,R2,Qs)+V(0,-8,-3),3,Steel,6);}}
        for(double E:{-W+6,0.,W-6}){Rod(M,V(X0-46,E,2),V(X0-46,E,Front0),4.6,White,10);Flange(M,S.Floor(X0-46,E,4),11,4.6,Steel);for(double Qs:{-1.,1.})Rod(M,V(X0-46,E,Front0-34),V(X0-46,E+Qs*30,Front0-2),2.4,White,6);}for(double E:{-1.,1.})M.Quad(V(X0,E*W,H),V(X1,E*W,H),V(X1,E*W,H),V(X0,E*W,H+20),Wall);
    }
    if(!S.Done())return;{const FSkin Shine(M,ESurf::Glow);Soft(M,V(X0-54,0,H+22),{4,W*2,4},0xdfffe9,FRotator::ZeroRotator,1);for(int I=0;I<Count;++I)Soft(M,V(X0+50,(I+.5-Count*.5)*2*W/Count,H-6),{70,6,4},0xf4fff8,FRotator::ZeroRotator,1);}
    // Bay walls and containers.
    const double Step=2*(W-6)/Count;for(int I=0;I<Count;++I)
    {
        const double Yy=(I+.5-Count*.5)*Step;const C K=Bays[(I+(Y>0?0:2))%Count];if(I){const FSkin Slab0(M,ESurf::Concrete);Soft(M,V((X0+X1)*.5+10,Yy-Step*.5,F+44),{X1-X0-24,9,90},0xc3cccf,FRotator::ZeroRotator,2);}{const FSkin Back0(M,ESurf::Paint);PlateOn(M,InnerWall(V(X0,Yy-Step*.5+5,F),V(X1-4,Yy+Step*.5-5,H-10),Back),0,Step-10,0,H-F-12,1,Mix(K,White,.45));}
        const V O(X0+34,Yy,F);const FSkin Shell(M,ESurf::Plastic);const double Wd=Step*.36;Stack(M,{{O.X-33,O.X+33,O.Y-Wd+4,O.Y+Wd-4,4,O.Z+7,Shade(K,.7)},{O.X-38,O.X+38,O.Y-Wd,O.Y+Wd,5,O.Z+63,K},{O.X-38,O.X+38,O.Y-Wd,O.Y+Wd,5,O.Z+63,Shade(K,.8)},{O.X-41,O.X+41,O.Y-Wd-3,O.Y+Wd+3,6,O.Z+64,Shade(K,1.08)},{O.X-41,O.X+41,O.Y-Wd-3,O.Y+Wd+3,6,O.Z+69,Shade(K,1.08)},{O.X-39.6,O.X+39.6,O.Y-Wd-1.6,O.Y+Wd+1.6,5,O.Z+70.6,Shade(K,1.14)},{O.X-34,O.X+34,O.Y-Wd+4,O.Y+Wd-4,4,O.Z+70.6,Shade(K,1.1)},{O.X-34,O.X+34,O.Y-Wd+4,O.Y+Wd-4,4,O.Z+60,Shade(K,.45)}});
        // Pressed ribs, trunnions for the lorry, a lid folded back on its hinges, castors with brakes, a chute label.
        for(double E:{-1.,1.}){for(double X0a:{-26.,26.}){Soft(M,O+V(X0a,E*Wd*.66,11),{12,9,2},Steel,FRotator::ZeroRotator,.6);Rod(M,O+V(X0a,E*Wd*.66-3,5),O+V(X0a,E*Wd*.66+3,5),5,Rubber0,10);}Soft(M,O+V(-37.4,E*Wd*.62,36),{4,7,44},Shade(K,.88),FRotator(-5,0,0),1.6);Soft(M,O+V(-37,E*Wd*.24,20),{3,5,18},Shade(K,.88),FRotator(-5,0,0),1.2);Rod(M,O+V(-6,E*(Wd+1),46),O+V(-6,E*(Wd+7),46),3,Steel,8);}
        {const FSpot Lid(M,O+V(39,0,71),FRotator(-74,180,0));Stack(M,{{1,58,-Wd-2,Wd+2,6,0,Shade(K,.8)},{0,60,-Wd-3,Wd+3,7,1.6,Shade(K,1.02)},{0,60,-Wd-3,Wd+3,7,4,Shade(K,1.02)},{6,54,-Wd+3,Wd-3,7,7,Shade(K,1.08)}},true);}
        for(int J=0;J<7;++J){const C Bits[]={K,White,Shade(K,1.2),0xd9c7a0};Soft(M,O+V((Noise(I,J,S.Seed)-.5)*54,(Noise(J,I,S.Seed)-.5)*Wd*1.4,68+J%3*4),{18,14,13},Bits[J%4],FRotator(J*31,J*57,J*13),2.4);}{const FSkin Shine(M,ESurf::Glow);constexpr int Icons[]={8,24,1,9,22};SignIcon(M,SideOf(O-V(38,Wd,-7),O+V(38,Wd,66),Front),Wd,30,2.2,34,Icons[(I+(Y>0?0:2))%Count],White);}
    }
    GiantArrows(M,V(X0-40,0,H+(N==1?106:114)),N==1?.94:N==2?1.06:1.18,Green0);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.})Rod(M,V(X0-34,E*30,H+30),V(X0-34,E*30,H+66),4,White,6);}S.Lamp(V(X0-120,0,H+90),0xa9ffc9,.9);
    // Truck, bales, the sorting belt from level two.
    Truck(M,S.Floor(-118,-Y*(N>1?170:120),4),0,White,Green0,1,24);for(int I=0;I<5;++I){const V O=S.Floor(-60-(I%3)*46,Y*(W-6-I/3*46.),4);Bale(M,O+V(0,0,I==4?40:0),I*7,{42,42,40},Mix(Bays[I%4],0xb9b9a9,.35),S.Seed+I);}
    if(N>1){const V A(X0-52,Y*20,58),B(-196,Y*20,58);Conveyor(M,A,B,44,Green0,S.Lift(-80,Y*20));Soft(M,S.Floor(-222,Y*20,24),{44,60,44},0x2f86e0,FRotator::ZeroRotator,3);}SortBins(M,S.Floor(-222,Y*(W-40),4),0,4);
    if(N>2)
    {
        // Glazed control room above the bays, a robot arm at the belt.
        const V T0(104,-Y*150-52,H-4),T1(208,-Y*150+52,H+104);FMass Up(T0,T1,EWall::Render,White,Green0);Up.Round=10;Up.Holes[Front].Add({-Y*150,26,84,56,EHole::Slide});for(int D:{Left,Right})Up.Holes[D].Add({156,34,64,44});const FBox Keep=S.Bulk;Raise(S,Up);S.Bulk=Keep;Parapet(S,V(T0.X,T0.Y,0),T1,7,White,Green0,0xcfd6d6,10);for(int I=0;I<2;++I)SolarPanel(M,V(150,Y*(I*108.-16),H+12),100,86,0);
        const V O=S.Floor(-96,Y*82,4);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,O,{{24,0,Ink},{24,8,Ink},{18,10,Hazard},{18,26,Hazard},{12,30,Hazard}},12);const V J0=O+V(0,0,34),J1=O+V(14,-Y*8,104),J2=O+V(4,-Y*56,118),J3=O+V(4,-Y*60,82);Rod(M,J0,J1,8.4,Hazard,8,6);Rod(M,J1,J2,6.4,Hazard,8,5);Rod(M,J2,J3,4,Ink,6);for(const V& Joint:{J0,J1,J2})Ball(M,Joint,V(10),Ink,9,6);for(double E:{-1.,1.})Rod(M,J3,J3+V(E*8,0,-14),2.2,Steel,4);Carton(M,J3-V(0,0,34),{26,24,20},8);
    }Bay(S,-Y*(N>1?170:120),120,-238,X0-90);
    S.Lamp(V(X0-30,-W*.5,H-20),0xeafff2,1.1);S.Lamp(V(X0-30,W*.5,H-20),0xeafff2,1.1);
}

void WindTurbine(FSite& S)
{
    // Slim white tower. Hub at (-60,0,576), the blades turn in the motion layer.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;Lawn(S,-243,243,-243,243,10);S.Trace=0;constexpr double Hub=576;
    {
        // Foundation in two steps with joints, a flange with a ring of bolts under the tower.
        const FSkin Slab0(M,ESurf::Concrete);const double Z=S.Lift(0,0);Lathe(M,V(0,0,Z),{{105,-24,0xb4bdbf},{105,6,0xc6cecf},{103,8.6,0xd5dcdc},{90,9,0xd9dfdf},{90,9,0xb9c2c3},{88.6,9,0xb9c2c3},{88.6,9,0xd3dada},{48,9.4,0xd3dada},{48,9.4,0xc0c8ca},{47,15,0xdfe4e5},{45,17,0xe6eaea},{36,17.4,0xe6eaea},{0,17.4,0xe6eaea}},40);for(int I=0;I<12;++I)Seam(M,{Rad(I*PI/6+.26,49,Z+9.6),Rad(I*PI/6+.26,103,Z+8.9)},V::UpVector,1.2,0xaab4b6);
        const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{37,17,Steel},{37,20,Steel},{36,21,Alu},{30,21,Alu}},24);for(int I=0;I<20;++I)Lathe(M,Rad(I*PI/10,33.6,20.8),{{1.5,0,Steel},{1.5,2.2,Steel},{.8,2.4,Alu},{.8,4,Alu},{0,4.4,Alu}},6);
    }
    const double Tall=S.Done()?Hub-14:S.Stage==0?20:FMath::Lerp(60.,Hub-60.,S.Grow);{const FSkin Shell(M,ESurf::Plastic);constexpr C Band=0xff7a68;TArray<FTurn,TInlineAllocator<16>> T;auto R=[&](double Z){return FMath::Lerp(30.,14.5,Z/Hub);};auto Ring=[&](double Z,C K){if(Z<=Tall)T.Add({R(Z),Z,K});};Ring(18,White);Ring(60,White);Ring(60,Band);Ring(78,Band);Ring(78,White);Ring(200,White);Ring(200.5,0xdfe5e7);Ring(203,White);Ring(380,White);Ring(380.5,0xdfe5e7);Ring(383,White);T.Add({R(Tall),Tall,White});T.Add({0,Tall+.5,White});Lathe(M,V::ZeroVector,T,18);}
    S.Bulk+=V(-60,-60,0);S.Bulk+=V(60,60,S.Done()?40:90);if(!S.Done())return;
    {
        const FSkin Shell(M,ESurf::Plastic);Worm(M,Curve({{V(-52,0,Hub),17,White},{V(-30,0,Hub+1),23,White},{V(20,0,Hub+2),24,White},{V(62,0,Hub+4),18,White},{V(78,0,Hub+6),.6,0xe3e8ea}},2),14,V(1,1,.96));Soft(M,V(44,0,Hub+25),{30,12,8},0xdfe5e7);Rod(M,V(48,0,Hub+26),V(48,0,Hub+48),1.6,Steel,4);for(double E:{-1.,1.})Rod(M,V(48,0,Hub+47),V(48,E*9,Hub+47),1.4,Coral,4);
        // Door, steps, a cabinet, a low rail.
        const FFace Door0{V(-30.5,13,20),V(0,-1,0),V(-1,0,0)};Plaque(M,Door0,-2,28,0,62,9,-4,2,1,Shade(White,.9));Plaque(M,Door0,1,25,2,59,8,1.6,2.6,.7,Teal);Louvres(M,FFace{Door0.At(0,0,2.6),V(0,-1,0),V(-1,0,0)},6,20,8,20,4,Shade(Teal,.92));Plaque(M,Door0,7,19,42,52,5,2.4,2.8,.2,0x9fd6e6);Soft(M,Door0.At(22,30,3.6),{2.4,1.6,7},Chrome,FRotator::ZeroRotator,.6);for(double Q:{12.,46.})Hinge(M,Door0.At(1,Q,2.6),5,Steel);{const FSkin Step0(M,ESurf::Concrete);Soft(M,V(-43,0,14),{26,38,12},0xcfd6d8,FRotator::ZeroRotator,1.4);Soft(M,V(-60,0,10),{12,38,5},0xc6cecf,FRotator::ZeroRotator,1.2);}for(double E:{-1.,1.}){Rod(M,V(-56,E*19,14),V(-56,E*19,46),1.8,Yellow,4);Rod(M,V(-56,E*19,46),V(-32,E*19,60),1.8,Yellow,4);}
        const V Box0=S.Floor(-70,Y*150,4);Cabinet(M,Box0-V(30,44,0),Box0+V(30,44,80),Front,White,2,9,Yellow);{const FSkin Cable0(M,ESurf::Plastic);Pipe(M,{Box0+V(30,-Y*10,12),Box0+V(38,-Y*10,12),Box0+V(42,-Y*14,1),V(-20,Y*74,Box0.Z-2)},2.4,Ink,7);}
    }
    if(N>1){const V B0=S.Floor(-20,-Y*170,4);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,B0-V(80,36,6),B0+V(80,36,82),5,3,0xe9f2f0,White);const FFace Fr=SideOf(B0-V(80,36,6),B0+V(80,36,82),Y>0?Right:Left);for(int I=0;I<5;++I)Pillow(M,Fr,7+I*30,33+I*30,8,74,0,2.6,2,I%2?C(Teal):C(0xf4f7f7));Loop(M,B0-V(80,36,-60),B0+V(80,36,68),5,1.2,1,Teal,Teal);}
    if(N>2){for(int I=0;I<3;++I)SolarPanel(M,S.Floor(170,(I-1)*96.,4),88,84,0);}
    for(int I=0;I<18;++I){const double A=I*2*PI/18+.1,R=128+Noise(I,1,S.Seed)*24;if(FMath::Abs(FMath::Sin(A))<.2&&FMath::Cos(A)<0)continue;const V Q=S.Floor(FMath::Cos(A)*R,FMath::Sin(A)*R,0);if(FMath::Abs(Q.Y-Y*150)<56&&FMath::Abs(Q.X+70)<44)continue;Plant(M,Q,.7+Noise(I,2,S.Seed)*.4,I%3?Bloom:Shrub,S.Seed+I,I%2?0xffffff:0xffc53d);}
    {const FSkin Slab0(M,ESurf::Concrete);for(int I=0;I<4;++I)Soft(M,S.Floor(-126-I*34,(Noise(I,3,S.Seed)-.5)*8,3),{27,52,8},Vary(Pale,I,1,S.Seed,.03),FRotator(0,(Noise(I,4,S.Seed)-.5)*8,0),2);}BenchSeat(M,S.Floor(-190,-Y*96,3),0,White,Teal);ABoard(M,S.Floor(-216,Y*70,3),0,Teal,9);
    S.Blink(V(48,0,Hub+52),5,0xff4a3a,0);S.Lamp(V(-80,0,80),LampWarm,.7);
}
static void Rotor(Batch& M,V At,double R,double Angle)
{
    const FSpot Spot(M,At,FRotator(0,0,Angle));const FSkin Shell(M,ESurf::Plastic);Worm(M,Curve({{V(-20,0,0),.6,White},{V(-15,0,0),9,White},{V(-4,0,0),15,White},{V(8,0,0),16,White}},2),14);
    for(int I=0;I<3;++I)
    {
        // Blade: round at the root, wide and flat a little further out, red tip.
        const FSpot Blade0(M,V::ZeroVector,FRotator(0,0,I*120));constexpr double Zs[]={8,24,52,100,150,.86,.86,1},Wd[]={7,8,17,14,10.4,7,7,1.4},Tk[]={7,7,5,3.6,2.6,1.8,1.8,.7},Off[]={0,0,5,4,3,2,2,1};constexpr int K=8,Seg=10;const int Base=M.Pos.Num();
        for(int J=0;J<K;++J){const double Z=J<4?Zs[J]*R/239:J==4?R*.64:Zs[J]*R;for(int T=0;T<Seg;++T){const double A=T*2*PI/Seg;const V Nn(FMath::Cos(A)/FMath::Max(.5,Tk[J]),FMath::Sin(A)/Wd[J],0);M.Vertex(V(FMath::Cos(A)*Tk[J],FMath::Sin(A)*Wd[J]+Off[J],Z),Nn.GetSafeNormal(),J>=6?C(0xff6b5b):C(0xfbfcfc));}}
        for(int J=0;J+1<K;++J)for(int T=0;T<Seg;++T){const int A=Base+J*Seg+T,B=Base+J*Seg+(T+1)%Seg;M.TriangleIndex(A,B,B+Seg);M.TriangleIndex(A,B+Seg,A+Seg);}
    }
}

void SolarField(FSite& S)
{
    // Rows of panels tipped to the sun over a meadow, an inverter humming beside them.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;Lawn(S,-243,243,-243,243,8);S.Trace=0;const int Rows=N==1?2:3,Cols=4;S.Bulk+=V(-120,-150,0);S.Bulk+=V(120,150,70);
    for(int R=0;R<Rows;++R)
    {
        const double X=N==1?(R?96.:-86.):-150+R*142.,Tilt=N>2?30:26,Low=N>2?40:30;const FSpot Row(M,S.Floor(X,0,0));{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<=Cols;++I){const double E=-208+I*104;Rod(M,V(-34,E,-10),V(-34,E,Low),3,Steel,5);Rod(M,V(34,E,-10),V(34,E,Low+36),3,Steel,5);Rod(M,V(-34,E,Low),V(34,E,Low+36),2.4,Steel,4);}}if(!S.Done())continue;
        for(int I=0;I<Cols;++I)
        {
            const FSpot Plate0(M,V(0,-156+I*104,Low+21),FRotator(Tilt,0,0));{const FSkin Shell(M,ESurf::Metal);Soft(M,V(0,0,0),{116,100,6},0xe4eaec,FRotator::ZeroRotator,1.4);}{const FSkin Cells(M,ESurf::Solar);Face(M,V(-55,-47,3.7),V(55,-47,3.7),V(55,47,3.7),V(-55,47,3.7),0x1f4486,0x1f4486,0x2f64b4,0x2f64b4);}const FSkin Line(M,ESurf::Metal);Soft(M,V(0,0,4),{110,1.6,1},0xdfe7ea,FRotator::ZeroRotator,.3);for(double T:{-18.,18.})Soft(M,V(T,0,4),{1.6,94,1},0xdfe7ea,FRotator::ZeroRotator,.3);
        }
    }
    if(!S.Done())return;
    {const V Q=S.Floor(N==1?6:-218,Y*(N==1?0:-206),4);const V Lo=Q-V(18,34,0),Hi=Q+V(18,34,84);Cabinet(M,Lo,Hi,Front,White,2,9,Yellow);const FSkin Shell(M,ESurf::Plastic);Pipe(M,{Q+V(0,Y*34,14),Q+V(6,Y*60,4),Q+V(40,Y*84,3)},2.6,Ink,5);S.Lamp(Q+V(-50,0,60),0xfff0b8,.7);}
    for(int I=0;I<14;++I){const double X=N==1?(I%2?190.:6.):-80+(I%2)*142.+(Noise(I,3,S.Seed)-.5)*16,E=-216+I*33;if(N==1&&I%2==0&&FMath::Abs(E)<70)continue;Plant(M,S.Floor(X,E,0),.6+Noise(I,2,S.Seed)*.35,Bloom,S.Seed+I,I%3?C(White):C(Yellow));}
    // Two sheep keep the grass short.
    for(int I=0;I<(N>1?2:1);++I){const FSpot Graze(M,S.Floor(N==1?170:206,Y*(I?-120:96),1),40+I*150,.6);M.Animal(V::ZeroVector,0,0,I*.8);}if(N>2){const V Q=S.Floor(224,-Y*206,4);{const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,150),3,White,6);const FSkin Shine(M,ESurf::Glow);Ball(M,Q+V(0,0,158),V(11),0xffe08a,10,6);}S.Lamp(Q+V(-40,0,120),0xffe9b0,.7);}
    Railing(M,S.Floor(-238,-236,0),S.Floor(-238,-70,0),40,White,3);Railing(M,S.Floor(-238,70,0),S.Floor(-238,236,0),40,White,3);
}

void SignalMast(FSite& S)
{
    // Slim lattice mast in white and coral. Antennas, dishes, a red lamp, rings of light when it is dark.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;const double Tall=N==1?470:N==2?540:610;YardFloor(S,-243,243,-243,243,0xb4bdc1,ESurf::Concrete);S.Trace=0;{const FSkin Slab0(M,ESurf::Concrete);}Platform(M,V(-86,-86,-16),V(86,86,14),10,0xd7dddf,80);if(S.Stage>0)for(int I=0;I<3;++I){const double A=I*2*PI/3+PI/3;const V Q=Rad(A,58.6,14);const FSkin Metal0(M,ESurf::Metal);Lathe(M,Q,{{13,0,Steel},{13,2.4,Steel},{12,3.4,Alu},{6,3.6,Alu}},12);for(int J=0;J<6;++J)Lathe(M,Q+Rad(J*PI/3,9.8,3.4),{{1.6,0,Steel},{1.6,2,Steel},{.8,2.2,Alu},{.8,4,Alu},{0,4.4,Alu}},6);}
    {
        const FSkin Metal0(M,ESurf::Plastic);const int Bays=8;const double Top=S.Done()?Tall:FMath::Max(50.,Tall*S.Grow);auto Leg=[&](double Z,int I){const double R=FMath::Lerp(58.,13.,FMath::Pow(Z/Tall,.8));return Rad(I*2*PI/3+PI/3,R,Z);};
        for(int B=0;B<Bays;++B){const double Z0=12+(Tall-12)*B/Bays,Z1=12+(Tall-12)*(B+1)/Bays;if(Z1>Top+1)break;const C K=B%2?C(Coral):C(White);for(int I=0;I<3;++I){Rod(M,Leg(Z0,I),Leg(Z1,I),B<4?4.6:3.6,K,6);Rod(M,Leg(Z1,I),Leg(Z1,(I+1)%3),2.2,K,4);Rod(M,Leg(Z0,I),Leg(Z1,(I+1)%3),1.9,K,3);Rod(M,Leg(Z0,(I+1)%3),Leg(Z1,I),1.9,K,3);}}
    }
    S.Bulk+=V(-60,-60,0);S.Bulk+=V(60,60,S.Done()?50:110);if(!S.Done())return;
    {
        const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(0,0,Tall-4),{{30,0,Steel},{32,3,White},{32,8,White},{0,9,0xdfe5e7}},14);for(int R=0;R<(N>1?2:1);++R)for(int I=0;I<6;++I){const double A=I*PI/3+R*.5,Z=Tall-78-R*96;const V Q=Rad(A,34+R*3,Z);Rod(M,Rad(A,12,Z+20),Q+V(0,0,20),1.8,Steel,4);Soft(M,Q+V(0,0,22),{8,17,66},0xf4f7f8,FRotator(0,FMath::RadiansToDegrees(A),0),3);}
        for(int I=0;I<N;++I){const FSpot Dish0(M,V(0,0,Tall*.5-I*66)+Rad(PI+(I-1)*.9*Y,34),FRotator(0,FMath::RadiansToDegrees((I-1)*.9*Y),0));const FSpot Tip(M,V::ZeroVector,FRotator(90,0,0));Lathe(M,V::ZeroVector,{{3,-8,Steel},{9,-3,White},{22,6,White},{23,8,White},{21,8,0xdfe7ea},{8,1,0xdfe7ea},{0,0,0xdfe7ea}},14);Rod(M,V::ZeroVector,V(0,0,14),1.4,Steel,4);Spark(M,V(0,0,15),2.6,Coral);}
        Rod(M,V(0,0,Tall),V(0,0,Tall+58),2.4,White,5);for(double E:{16.,30.,44.})for(double Q:{-1.,1.})Rod(M,V(0,0,Tall+E),V(0,Q*(20-E*.25),Tall+E),1.2,White,3);
    }
    S.Blink(V(0,0,Tall+62),6.4,0xff3f34,0);S.Blink(V(0,-30,Tall*.55),4.4,0xff3f34,.5);
    {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<(N>1?3:2);++I){TArray<V,TInlineAllocator<16>> Ring;const double R=54+I*24;for(int J=0;J<=8;++J){const double A=-.62+J*.155;Ring.Add(V(-4,FMath::Sin(A)*R,Tall+18+(FMath::Cos(A)-.36)*R));}Pipe(M,Ring,3.4-I*.5,I%2?0x9ff0ff:0x5fd8f5,5);}}
    // Cabinets inside a fence, a lit sign with signal bars.
    for(int I=0;I<(N>1?3:2);++I){const V Q=S.Floor(150,-Y*(150-I*78.),4);const V Lo=Q-V(26,30,6),Hi=Q+V(26,30,92+I%2*14);{Cabinet(M,Lo+V(0,0,6),Hi,Front,I%2?C(0xdfe7e9):C(White),2);const FFace Fr=SideOf(Lo,Hi,Front);const FSkin Shine(M,ESurf::Glow);for(int J=0;J<3;++J)Spark(M,Fr.At(12+J*6,Hi.Z-Lo.Z-20,2),1.7,J==1?0xffb03a:0x5fe08a);}{const FSkin Tray(M,ESurf::Metal);const V A0(Lo.X-4,(Lo.Y+Hi.Y)*.5,Lo.Z+9),B0(20,-Y*18,18);for(int J=-2;J<=2;++J)Pipe(M,{A0+V(4,J*2.4,20),A0+V(-3,J*2.4,18),A0+V(-5,J*2.4,2),B0+V(6,J*2.4,0)},.9,J%2?Rubber0:Ink,4);}}
    {auto Run=[&](P A,P B,int Posts){Railing(M,S.Floor(A.X,A.Y,2),S.Floor(B.X,B.Y,2),66,White,Posts);};Run({236,-236},{236,236},6);Run({-110,-236},{236,-236},5);Run({-110,236},{236,236},5);Run({-110,-236},{-110,-60},3);Run({-110,60},{-110,236},3);}
    {const V Q=S.Floor(-172,Y*120,4);const FSpot Panel0(M,Q,Y*-10);{const FSkin Shell(M,ESurf::Plastic);for(double E:{-26.,26.})Flange(M,V(3,E,0),8,2.8,Steel);for(double E:{-26.,26.})Rod(M,V(3,E,0),V(3,E,46),2.8,Ink,9);const FSpot Up0(M,V(3,0,90),FRotator(0,0,0));Stack(M,{{-7,7,-44,44,4,-46,Shade(Azure,.8)},{-9,9,-46,46,5,-44,Azure},{-9,9,-46,46,5,44,Azure},{-7,7,-44,44,4,46,Shade(Azure,1.05)}},true);Screws(M,FFace{V(-9,46,-46),V(0,-1,0),V(-1,0,0)},4,88,4,88,.2,1.1);}const FFace Fr=SideOf(V(-6,-46,44),V(12,46,136),Front);const FSkin Shine(M,ESurf::Glow);Plaque(M,Fr,7,85,7,85,5,-.4,1.2,.8,0x2f80ed);SignIcon(M,Fr,46,48,2.2,66,10,White);S.Lamp(V(-60,0,90),0x9fd0ff,.8);}
    BenchSeat(M,S.Floor(-180,-Y*90,4),0,White,Azure);Planter(M,S.Floor(-190,-Y*190,4),{80,34,30},90,White,Shrub,S.Seed);
}

static void ParcelLockers(Batch& M,V Lo,V Hi,C K,int Seed)
{
    const FSpot Whole(M,V::ZeroVector);
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,4,3,White,White);}const FFace Fr=SideOf(Lo,Hi,Front);const double Wide=Hi.Y-Lo.Y,Tall=Hi.Z-Lo.Z;const int Cols=FMath::Max(3,int(Wide/30));const FSkin Shell(M,ESurf::Plastic);
    for(int I=0;I<Cols;++I){double Z=6;const double A0=4+I*(Wide-8)/Cols,A1=4+(I+1)*(Wide-8)/Cols;if(I==Cols/2){Plaque(M,Fr,A0+1,A1-1,6,Tall-7,2,-.2,2,1,Ink);const FSkin Shine(M,ESurf::Glow);Pillow(M,Fr,A0+5,A1-5,Tall*.56,Tall*.76,1.6,2.8,1.4,0x7fdcff);continue;}int J=0;while(Z<Tall-14){const double H=J%3==1?17:J%3==2?26:21,Z1=FMath::Min(Z+H,Tall-7);const C T=Noise(I,J,Seed)<.42?K:Noise(I,J,Seed)<.6?C(Yellow):C(0xf4f7f7);Plaque(M,Fr,A0+.9,A1-.9,Z+.7,Z1-.7,1.6,-.2,2.2,.7,T);Plaque(M,Fr,A1-6,A1-3.4,(Z+Z1)*.5-3,(Z+Z1)*.5+3,1,2.2,2.7,.3,Shade(T,.6));PlateOn(M,Fr,A0+4,A0+10,Z1-5.4,Z1-3.6,2.35,Shade(T,.55));Spark(M,Fr.At(A1-4.7,Z1-4.4,2.4),.8,Noise(J,I,Seed+3)<.3?C(0xff6b5b):C(0x5fe08a));Z=Z1;++J;}}
    {const int I=Cols/2;const double A0=4+I*(Wide-8)/Cols,A1=4+(I+1)*(Wide-8)/Cols;for(int J=0;J<9;++J)Plaque(M,Fr,A0+6+J%3*(A1-A0-12)/3.+.6,A0+6+(J%3+1)*(A1-A0-12)/3.-.6,Tall*.36+J/3*5.4,Tall*.36+J/3*5.4+4.2,.8,2,2.7,.3,0x8f9aa1);Plaque(M,Fr,A0+6,A1-6,Tall*.27,Tall*.31,.6,2,2.4,.2,0x12181c);}
    Loop(M,V(Lo.X,Lo.Y,Lo.Z),V(Hi.X,Hi.Y,Lo.Z+5),4,1,1,Shade(Ink,1.2),Ink);
}
static void ParcelTrike(Batch& M,V At,double Yaw,C K)
{
    // Three-wheeled parcel trike: a nose with one lamp, a bench under a small roof, the box behind with a roller door.
    const FSpot Spot(M,At,Yaw);Wheel(M,V(-66,.01,17),17,7);for(double E:{-1.,1.})Wheel(M,V(40,E*30,17),17,8);
    {
        const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Pipe(M,{V(-60,E*8,20),V(-44,E*15,19),V(70,E*15,21)},3,Ink,8);Rod(M,V(-66,E*6,17),V(-60,E*6,58),2.4,Steel,8);Rod(M,V(-62,E*6,46),V(-59.6,E*6,68),3.2,Ink,9);
            const int Base=M.Pos.Num();for(int I=0;I<=7;++I){const double A=PI*(.06+.88*I/7);const V D(-FMath::Cos(A),0,FMath::Sin(A));for(double W:{22.,39.5})M.Vertex(V(40,E*W,17)+D*21.4,D,Shade(K,.9));}for(int I=0;I<7;++I)Sew(M,Base+I*2,Base+I*2+1,Base+I*2+3,Base+I*2+2);}
        Soft(M,V(-34,0,22),{40,38,5},Shade(Ink,1.25),FRotator::ZeroRotator,1.4);for(int I=0;I<4;++I)Seam(M,{V(-48+I*9,-16,24.7),V(-48+I*9,16,24.7)},V::UpVector,2,Shade(Ink,.8));
    }
    const FSkin Shell(M,ESurf::Plastic);
    // Load box: frame, roller door at the back, a sign on both sides, markers.
    Stack(M,{{-1,81,-33,33,4,25,Shade(K,.72)},{-2,82,-34,34,5,27,K},{-2,82,-34,34,5,93,K},{0,80,-32,32,4,96,Shade(K,1.06)}},true);for(int D:{Left,Right}){const FFace F=SideOf(V(-2,-34,26),V(82,34,96),D);Plaque(M,F,5,79,7,64,3,0,.8,.6,Shade(K,1.03));SignIcon(M,F,42,36,1.2,40,8,White);for(double A:{4.,80.})Seam(M,{F.At(A,3,.2),F.At(A,66,.2)},F.N,1.2,Shade(K,.72));Soft(M,F.At(72,4,.8),{6,1.6,3},Amber,FRotator::ZeroRotator,.6);}
    {const FFace F=SideOf(V(-2,-34,26),V(82,34,96),Back);Plaque(M,F,5,63,8,63,2,0,.4,.3,Shade(K,.6));for(int I=0;I<7;++I)Soft(M,F.At(34,12+I*7.8,.8),{1.8,54,6.8},0xdfe5e7,FRotator::ZeroRotator,.8);Soft(M,F.At(34,10,2.4),{2,14,2.4},Steel,FRotator::ZeroRotator,.6);for(double A:{7.,61.}){const FSkin Shine(M,ESurf::Glow);Plaque(M,F,A-4,A+4,2.4,6.4,1.4,0,1.4,.6,0xe5412f);}Plaque(M,F,25,43,1.6,6.4,1,0,.8,.3,White);}
    // Nose, windscreen, bench, handlebar, roof on four posts.
    Stack(M,{{-76,-57,-17,17,7,28,Shade(K,.8)},{-78,-56,-22,22,9,34,K},{-79,-56,-23,23,10,56,K},{-76,-57,-21,21,9,72,Shade(K,1.04)},{-72,-59,-16,16,6,75,Shade(K,1.06)}},true);{const FSkin Shine(M,ESurf::Glow);const FSpot Lamp0(M,V(-79,0,55),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{7.4,-2,Chrome},{7.6,1,Chrome},{6.4,1.8,Chrome},{6.2,1,0xfff2c8},{0,2.4,0xfff6dc}},16);}
    for(double E:{-1.,1.}){Soft(M,V(-78.4,E*15.6,60),{2.4,5,4},Amber,FRotator::ZeroRotator,1);WingMirror(M,V(-60,E*22,82),E,Ink,.8);}Plaque(M,V(-79.4,9,40),V(-79.4,-9,40),V(-79.4,-9,46),V(-79.4,9,46),1,0,0,.6,.2,White,nullptr,-V::ForwardVector);
    Rod(M,V(-61,0,72),V(-52,0,90),2.4,Ink,9);Pipe(M,{V(-46,-24,92),V(-52,-14,92),V(-53,0,91),V(-52,14,92),V(-46,24,92)},1.7,Ink,8);for(double E:{-1.,1.})Rod(M,V(-49,E*18,92),V(-43,E*27,92),2.6,Rubber0,8);
    Stack(M,{{-38,-10,-17,17,5,44,Shade(Ink,.8)},{-39,-9,-18,18,6,46,Ink},{-39,-9,-18,18,6,52,Ink},{-36,-12,-15,15,5,55,Shade(Ink,1.3)}},true);Soft(M,V(-7,0,72),{6,32,30},Ink,FRotator(-6,0,0),3);Soft(M,V(-24,0,34),{26,28,20},Shade(K,.9),FRotator::ZeroRotator,3);
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Pipe(M,{V(-68,E*20,70),V(-60,E*23,100),V(-54,E*25,127)},1.7,White,8);Rod(M,V(-4,E*28,94),V(-6,E*27,127),1.7,White,8);}}Stack(M,{{-73,7,-31,31,9,126,Shade(White,.82)},{-76,10,-34,34,11,127.4,White},{-76,10,-34,34,11,130,White},{-66,0,-25,25,9,133.4,Shade(White,1.02)}},true);
    {const V A=V(-66.6,-19,76),B=V(-66.6,19,76),D=V(-57.4,21,122),E=V(-57.4,-21,122);const V Up0n=V(-.5,0,.86);{const FSkin Clear(M,ESurf::Glass);Plaque(M,A,B,D,E,5,0,0,.6,.3,Smoked,&Up0n,-V::ForwardVector);}}
}
static V ParcelA(const FSite& S){return V(28,-S.Side*58,60);}static V ParcelB(const FSite& S){return V(-168,-S.Side*58,40);}
void ParcelPoint(FSite& S)
{
    // Lockers along the front, the counter beside them, a parcel as big as a van on the roof.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8,H=172;const double X0=14,X1=206,W=N==1?166:192,Up=N>2?120:0;S.Reach(H+Up);constexpr C Post0=0xffa62e;const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):C(Post0);
    YardFloor(S,-243,243,-243,243,0xaab3b7,ESurf::Concrete);Footing(S,V(X0,-W,F),V(X1,W,F),5);FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({-Y*58,0,124,126,EHole::Open});for(int D:{Left,Right})for(double X:{X0+60,X1-58})Q.Holes[D].Add({X,64,66,50});Q.Holes[Back].Add({0,0,110,130,EHole::Shutter,Tint});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),N>2?6:12,L.Wall,Tint,0xcdd4d5);
    if(N>2){Storey(S,V(84,-W+8,H),V(X1,W-8,H+Up),L.Skin2,L.Wall2,EHole::Slide,3,10,90);Parapet(S,V(84,-W+8,0),V(X1,W-8,H+Up),10,L.Wall2,L.Rim,0xcdd4d5);}
    if(!S.Done())return;
    Room(S,V(X0+10,-Y*58-61,F+1),V(X0+132,-Y*58+61,F+125),0xf6f1e6,0xc3cacb,[&]{const FFace B=InnerWall(V(X0+10,-Y*58-61,F+1),V(X0+132,-Y*58+61,F+125),Back);{const FSkin Metal0(M,ESurf::Plastic);for(int R=0;R<3;++R)PlateOn(M,B,6,116,18+R*32,21+R*32,26,Azure);}for(int R=0;R<3;++R)for(int I=0;I<4;++I)Carton(M,B.At(20+I*27,21+R*32,14),{22,22,17+(I+R)%3*4.},I*7-9,(I+R)%3==1?0xe6bf8a:0xcf9f66);});
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);{const FSkin Shell(M,ESurf::Plastic);Loop(M,V(X0,-W,H-34),V(X1,W,H-14),7,2,1,Tint,Tint);}
    // Lockers under their own roof.
    {const double A=FMath::Min(Y*26,Y*(W-6)),B=FMath::Max(Y*26,Y*(W-6));ParcelLockers(M,V(X0-40,A,F),V(X0-2,B,F+118),Tint,S.Seed);Canopy(S,V(X0-78,A-10,F+126),V(X0+4,B+10,F+135),Tint,White,8,0xfff6e0);S.Lamp(V(X0-80,(A+B)*.5,110),0xfff2d8,1.2);}
    // Roof parcel.
    {
        const double Size=N==1?1.:N==2?1.16:1.3;const bool Loft=N>2;const V Seat(84,-Y*6,H-10);if(Loft)Plinth(S,V(150,0,H+Up-8),104,150,Tint);else Plinth(S,Seat,112*Size,130*Size,Tint);const V At=Loft?V(150,0,H+Up+6):Seat+V(0,0,14);const FSpot Box0(M,At,S.Side*9,Size);const FSkin Shine(M,ESurf::Glow);const V Lo(-46,-56,0),Hi(46,56,88);RoundBox(M,Lo,Hi,4,2,0xe0a868,0xeab878);
        Soft(M,V(0,0,44),{93,20,89.4},0xf6e2bb,FRotator::ZeroRotator,1);for(double E:{-1.,1.}){const FSpot Lid(M,V(E*46,0,88),FRotator(E*-32,0,0));Soft(M,V(E*22,0,0),{44,110,4},0xeab878,FRotator::ZeroRotator,1.4);}const FFace G=SideOf(Lo,Hi,Front);SignIcon(M,G,28,28,2.6,36,19,0x7a4f26);SignIcon(M,G,84,58,2.6,34,11,Coral);Soft(M,V(0,0,100),{44,50,26},Coral,FRotator(0,20,0),4);Soft(M,V(6,16,112),{30,26,24},Teal,FRotator(0,-14,8),4);Ball(M,V(-14,-22,110),V(17),Yellow,10,6);S.Lamp(V(-90,0,60),0xffe0b0,.9);
    }
    if(N<3)RoofGear(S,V(150,-W+16,H-12),V(X1-10,W-16,H-12),4,2);else for(int I=0;I<2;++I)Condenser(M,V(60,(I?1:-1)*140,H-6));
    // Belt out to the yard, cartons, the trike, a scooter.
    {const V A=ParcelA(S),B=ParcelB(S);Conveyor(M,A,B,40,Tint,S.Lift(-80,A.Y));}PalletStack(M,S.Floor(-206,-Y*58,4),0,2,0,S.Seed);for(int I=0;I<4;++I)Carton(M,S.Floor(-40-I%2*30,-Y*(136+I/2*30.),4),{28,30,22+I*3.},I*17,I%2?0xe6bf8a:0xcf9f66);
    ParcelTrike(M,S.Floor(-140,Y*(N>1?70:120),4),0,Tint);if(N>1)Van(M,S.Floor(-138,Y*180,4),0,White,Tint,8);Scooter(M,S.Floor(-160,-Y*206,4),12,Tint==Yellow?C(Ink):Tint,Tint);ABoard(M,S.Floor(-224,Y*20,4),0,Tint,19);LightBox(S,Fr,Fr.Map(-Y*58),148,110,24,Tint,White,8);
    S.Lamp(V(X0-60,-Y*58,110),LampWarm,1.1);
}

void UtilityMoving(FSite& S,double Time)
{
    Batch& M=S.M;const bool Live=Time>0;
    switch(S.Kind)
    {
    case Wind:Rotor(M,V(-60,0,576),239,Live?Time*31.:18.);break;
    case Recycle:if(S.Level>1&&Live){const double Y=S.Side*20;BeltGoods(M,V(2,Y,59),V(-196,Y,59),5,Time*.8,Parcels);}break;
    case ParcelStation:if(Live)BeltGoods(M,ParcelA(S)+V(0,0,1),ParcelB(S)+V(0,0,1),4,Time,Parcels);break;
    case Well:for(int I=0;I<S.Level;++I)
    {
        // Scraper bridge: a walkway from the middle to the rim.
        const auto P0=BasinAt(S,I);const double A=(Live?Time*(I%2?-.16:.16):0)+I*1.7;const FSpot Arm(M,P0.At+V(0,0,12),FMath::RadiansToDegrees(A));const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V(0,0,-14),{{11,0,White},{11,26,White},{0,28,White}},10);Soft(M,V(P0.R*.5,0,6),{P0.R+4,20,5},0xdfe7ea,FRotator::ZeroRotator,1.4);for(double E:{-9.,9.}){Rod(M,V(6,E,28),V(P0.R,E,28),1.6,Yellow,4);for(int J=0;J<4;++J)Rod(M,V(10+J*P0.R*.3,E,6),V(10+J*P0.R*.3,E,28),1.4,Yellow,3);}Soft(M,V(P0.R-4,0,14),{18,24,14},Yellow,FRotator::ZeroRotator,3);for(int J=0;J<4;++J)Rod(M,V(P0.R*(.2+J*.2),0,-12),V(P0.R*(.2+J*.2),0,4),1.8,Steel,4);
    }break;
    default:break;
    }
}
}
