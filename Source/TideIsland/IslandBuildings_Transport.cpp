#include "IslandBuildings.h"
#include "IslandCoach.h"
#include "IslandCraft.h"
#include "IslandHarbour.h"
#include "IslandTraffic.h"

// How the country is connected: airport, ports, shipyard, patrol, cable, rockets, petrol.
// Large lots are levelled, so they stand on Z=0 of the lot. Quays stand 64 above the sea, their walls go down to -230.
namespace Tide::Clay::Kit
{
using Craft::Box;using Craft::Dye;
constexpr C Apron0=0xccd3d5,Navy0=0x22406e;

// ---------------------------------------------------------------- shared parts

static void Stripe(Batch& M,double X0,double X1,double Y0,double Y1,double Z,C K=LineWhite){Face(M,V(X0,Y0,Z),V(X1,Y0,Z),V(X1,Y1,Z),V(X0,Y1,Z),K);}
// Poured ground: one body with a skirt, on top of it slabs that differ a little.
static void Ground0(FSite& S,double X0,double X1,double Y0,double Y1,double Low,double Top,C K,ESurf Surf,double Tile)
{
    Batch& M=S.M;const FSkin Skin0(M,S.Done()?Surf:ESurf::Soil);if(!S.Done())K=0xb59a72;RoundBox(M,V(X0,Y0,Low),V(X1,Y1,Top),8,2.4,Shade(K,.86),Shade(K,.88),2);
    const int NX=FMath::Max(1,FMath::RoundToInt((X1-X0-6)/Tile)),NY=FMath::Max(1,FMath::RoundToInt((Y1-Y0-6)/Tile));const double SX=(X1-X0-8)/NX,SY=(Y1-Y0-8)/NY,Gap=Surf==ESurf::Asphalt?0:.9;
    for(int I=0;I<NX;++I)for(int J=0;J<NY;++J)Stripe(M,X0+4+I*SX+Gap,X0+4+(I+1)*SX-Gap,Y0+4+J*SY+Gap,Y0+4+(J+1)*SY-Gap,Top+.6,Vary(K,I,J,S.Seed+7,Surf==ESurf::Asphalt?.03:.022));
}
// Curved sheet over a hall: white above, warm wood below, a coloured edge. High gives its upper side.
static void Shell0(FSite& S,double X0,double X1,double Y0,double Y1,TFunctionRef<double(double,double)> High,C Edge,double Thick=14,double Step=62)
{
    if(S.Stage<2)return;Batch& M=S.M;constexpr int NX=3;const int NY=FMath::Max(4,FMath::RoundToInt((Y1-Y0)/Step));const FSkin Coat(M,S.Done()?ESurf::Paint:ESurf::Concrete);
    auto Px=[&](int I){return FMath::Lerp(X0,X1,double(I)/NX);};auto Py=[&](int J){return FMath::Lerp(Y0,Y1,double(J)/NY);};
    for(int Under=0;Under<2;++Under)
    {
        const int B=M.Pos.Num();for(int J=0;J<=NY;++J)for(int I=0;I<=NX;++I){const double X=Px(I),E=Py(J);const V Nn=V(-(High(X+4,E)-High(X-4,E))/8,-(High(X,E+4)-High(X,E-4))/8,1).GetSafeNormal()*(Under?-1:1);M.Vertex(V(X,E,High(X,E)-(Under?Thick:0)),Nn,Under?C(0xe0c49a):Vary(White,J/3,I,S.Seed,.012));}
        for(int J=0;J<NY;++J)for(int I=0;I<NX;++I){const int A=B+J*(NX+1)+I;if(Under){M.TriangleIndex(A,A+NX+2,A+1);M.TriangleIndex(A,A+NX+1,A+NX+2);}else{M.TriangleIndex(A,A+1,A+NX+2);M.TriangleIndex(A,A+NX+2,A+NX+1);}}
    }
    auto Rim=[&](V A,V B){Face(M,V(A.X,A.Y,High(A.X,A.Y)-Thick),V(B.X,B.Y,High(B.X,B.Y)-Thick),V(B.X,B.Y,High(B.X,B.Y)),V(A.X,A.Y,High(A.X,A.Y)),Edge);};
    for(int J=0;J<NY;++J){Rim(V(X0,Py(J+1),0),V(X0,Py(J),0));Rim(V(X1,Py(J),0),V(X1,Py(J+1),0));}for(int I=0;I<NX;++I){Rim(V(Px(I),Y0,0),V(Px(I+1),Y0,0));Rim(V(Px(I+1),Y1,0),V(Px(I),Y1,0));}
    if(!S.Done())return;
    RoofSheet(M,X0,X1,Y0,Y1,High,Thick,Edge);
    {TArray<V> Led;for(int J=0;J<=NY;++J)Led.Add(V(X0+3,Py(J),High(X0,Py(J))-Thick-3));if(S.Place.Online)Neon(M,Led,2.6,0xffedc8);}
}
// Glass between the straight top of the walls and the curved roof.
static void Gable0(FSite& S,V Lo,V Hi,TFunctionRef<double(double,double)> High,double Thick=14)
{
    if(!S.Done())return;Batch& M=S.M;const FSkin Clear(M,ESurf::Glass);
    auto Fill=[&](V A,V B){const int N=FMath::Max(2,FMath::RoundToInt((B-A).Size()/62));for(int I=0;I<N;++I){const V Q0=FMath::Lerp(A,B,double(I)/N),Q1=FMath::Lerp(A,B,double(I+1)/N);const double Z0=High(Q0.X,Q0.Y)-Thick+1,Z1=High(Q1.X,Q1.Y)-Thick+1;if(Z0<Hi.Z&&Z1<Hi.Z)continue;Face(M,V(Q0.X,Q0.Y,Hi.Z-2),V(Q1.X,Q1.Y,Hi.Z-2),V(Q1.X,Q1.Y,FMath::Max(Hi.Z-1.,Z1)),V(Q0.X,Q0.Y,FMath::Max(Hi.Z-1.,Z0)),Vary(Pane,I,2,S.Seed,.03));{const FSkin Bar(M,ESurf::Plastic);Rod(M,V(Q1.X,Q1.Y,Hi.Z-2),V(Q1.X,Q1.Y,FMath::Max(Hi.Z,Z1)),1.8,White,5);Rod(M,V(Q0.X,Q0.Y,FMath::Max(Hi.Z,Z0)),V(Q1.X,Q1.Y,FMath::Max(Hi.Z,Z1)),1.8,White,5);}}};
    constexpr double E=9;Fill(V(Lo.X+E,Hi.Y-E,0),V(Lo.X+E,Lo.Y+E,0));Fill(V(Hi.X-E,Lo.Y+E,0),V(Hi.X-E,Hi.Y-E,0));Fill(V(Lo.X+E,Lo.Y+E,0),V(Hi.X-E,Lo.Y+E,0));Fill(V(Hi.X-E,Hi.Y-E,0),V(Lo.X+E,Hi.Y-E,0));
}
// Digits as straight bars, for paint on the ground and prices on a board. At is the middle, U runs to the right of the reader, Up away from them.
static void Digit(Batch& M,V At,V U,V Up,double Size,int N,C K)
{
    static constexpr uint8 On[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};const double W=Size*.28,H=Size*.5,T=Size*.075;
    auto Bar=[&](P A,P B){const P C0(FMath::Min(A.X,B.X)-T,FMath::Min(A.Y,B.Y)-T),D(FMath::Max(A.X,B.X)+T,FMath::Max(A.Y,B.Y)+T);const V Q[4]={At+U*C0.X+Up*C0.Y,At+U*D.X+Up*C0.Y,At+U*D.X+Up*D.Y,At+U*C0.X+Up*D.Y};Face(M,Q[3],Q[2],Q[1],Q[0],K);};
    const P Seg[7][2]={{P(-W,H),P(W,H)},{P(W,0),P(W,H)},{P(W,-H),P(W,0)},{P(-W,-H),P(W,-H)},{P(-W,-H),P(-W,0)},{P(-W,0),P(-W,H)},{P(-W,0),P(W,0)}};for(int I=0;I<7;++I)if(On[N%10]>>I&1)Bar(Seg[I][0],Seg[I][1]);
}
static void MastLight(FSite& S,V At,double Yaw,double High,double Power=1.2)
{
    Harbour::Floodlight(S.M,At,Yaw,High);const V D=FRotator(0,Yaw,0).RotateVector(V(-1,0,0));S.Lamp(At+D*110+V(0,0,FMath::Min(High-60,330.)),0xfff0d0,Power);
}
static void Flag0(Batch& M,V At,double High,C K)
{
    // Tapered pole in a socket with a halyard and a cleat, cloth that rolls in the wind, a stripe near its hem.
    {const FSkin Metal0(M,ESurf::Plastic);Lathe(M,At,{{9,-4,Concrete},{9,2,Concrete},{7.6,3.4,Concrete},{4.4,3.6,Steel},{4,9,Steel},{2.8,10,White},{2,High,White},{0,High+.4,White}},10);Ball(M,At+V(0,0,High+3),V(3.6),Yellow,9,6);Rod(M,At+V(3,0,34),At+V(2.4,0,High-4),.4,0xe9dcb8,4);Soft(M,At+V(3.4,0,36),{1.6,1.6,7},Steel,FRotator::ZeroRotator,.6);}
    const FSkin Cloth0(M,ESurf::Cloth);Sheet(M,7,8,[&](double S,double U){return At+V(2.4+U*46,FMath::Sin(U*6.5+S*1.2)*4.4*U,High-5-S*66-U*(4+S*3)-3*U*U);},[&](double S,double U){return S>6./7?Mix(K,White,.75):Shade(K,1.02-S*.06);},-V::RightVector,1,.06,.12);
}
static void Fence0(Batch& M,V A,V B,double High=70,C K=White){Railing(M,A,B,High,K,FMath::Max(2,int((B-A).Size()/110)));}

// ---------------------------------------------------------------- airport

void IntlAirport(FSite& S)
{
    // Kerb, terminal under a wavy roof, stands, runway. Every level adds a stand and a longer hall, the third one an upper floor.
    using namespace Craft;Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,X0=-612,X1=GateX;const double H=N==1?172:N==2?192:200,Up=N>2?138:0,Ya=N==1?-640:N==2?-1130:-1600,Yb=N==1?360:N==2?1080:1500,Ma=-850,Mb=760;S.Reach(H+Up);S.Trace=0;
    const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Panel):S.Style==4?C(Clinker):C(Teal);const C Body=S.Style>1?L.Wall:C(White);const double Ap=N==1?790:N==2?1400:1960;
    // Ground: runway, apron, drive, car park. What is left stays grass.
    Ground0(S,RunX-RunHalf-26,RunX+RunHalf+26,-2470,2470,-46,4,Tarmac,ESurf::Asphalt,244);Ground0(S,GateX-6,RunX-RunHalf-20,-Ap,Ap,-46,3,Apron0,ESurf::Concrete,118);Ground0(S,-742,-650,Ya-160,Yb+190,-46,3,Tarmac,ESurf::Asphalt,120);Ground0(S,-656,X1,Ya-34,Yb+34,-46,8,0xdfe3e4,ESurf::Concrete,64);
    const double Pa=Yb+70,Pb=Pa+(N==1?620:N==2?700:560);Ground0(S,-742,-440,Pa,Pb,-46,3.4,Tarmac,ESurf::Asphalt,122);
    if(S.Done())
    {
        const FSkin Line(M,ESurf::Asphalt);constexpr double Z=5.2;
        for(double E:{-1.,1.}){Stripe(M,RunX+E*RunHalf-3,RunX+E*RunHalf+3,-2440,2440,Z);for(int I=0;I<8;++I)Stripe(M,RunX-RunHalf+16+I*27.6,RunX-RunHalf+31+I*27.6,FMath::Min(E*2420,E*2260),FMath::Max(E*2420,E*2260),Z);for(double Q:{-1.,1.})Stripe(M,RunX+Q*52-14,RunX+Q*52+14,FMath::Min(E*1930,E*1760),FMath::Max(E*1930,E*1760),Z);
            for(int I=0;I<3;++I)for(double Q:{-1.,1.})Stripe(M,RunX+Q*66-10,RunX+Q*66+10,FMath::Min(E*(1560-I*190.),E*(1500-I*190.)),FMath::Max(E*(1560-I*190.),E*(1500-I*190.)),Z);
            const int No=E<0?9:27;for(int I=0;I<2;++I)Digit(M,V(RunX+E*(I?45:-45),E*2130,Z),V(E,0,0),V(0,-E,0),104,I?No%10:No/10,LineWhite);}
        for(int I=0;I<17;++I)Stripe(M,RunX-4,RunX+4,-1620+I*195,-1520+I*195,Z);
        // Yellow lines to the stands, from both ends of the runway.
        for(int I=0;I<Stands(N);++I)
        {
            const double Q=StandY(N,I);for(double E:{-1.,1.})for(int J=0;J<16;++J){P A,B,Wa,Wb;StandWay(J*StandLong/16,Q,E,A,Wa);StandWay((J+1)*StandLong/16,Q,E,B,Wb);const V Na(-Wa.Y*3,Wa.X*3,0),Nb(-Wb.Y*3,Wb.X*3,0),A0(A.X,A.Y,Z),B0(B.X,B.Y,Z);Face(M,A0+Na,A0-Na,B0-Nb,B0+Nb,LineYellow);}
            for(double E:{-1.,1.}){Stripe(M,StandX-34,StandX+34,Q+E*300-3,Q+E*300+3,Z,LineYellow);Stripe(M,GateX+58,GateX+63,Q+E*520-60,Q+E*520+60,Z,Coral);Stripe(M,StandX+330,StandX+335,Q+E*300-180,Q+E*300+180,Z,Coral);}Stripe(M,GateX+58,GateX+63,Q-440,Q+440,Z,Coral);Digit(M,V(StandX,Q,Z),V(0,1,0),V(1,0,0),96,I+1,LineYellow);
        }
        for(int I=0;I<int((Yb-Ya)/130);++I)Stripe(M,-699,-694,Ya-60+I*140,Ya-4+I*140,Z);for(int I=0;I<=int((Pb-Pa-40)/104);++I)for(double E:{0.,1.})Stripe(M,E?-560:-732,E?-452:-624,Pa+20+I*104-2.5,Pa+20+I*104+2.5,Z);
        for(double Q:{Ya+70,Yb-60})for(int I=0;I<4;++I)Stripe(M,-736+I*22,-724+I*22,Q-46,Q+46,Z);
    }
    // Hall.
    auto Hall=[&](double A,double B,double Z0,double Z1,bool Ground1)
    {
        FMass Q(V(X0+(Ground1?0:8),A,Z0),V(X1,B,Z1),Ground1?S.Style>2?L.Skin:EWall::Render:EWall::Render,Ground1?Body:C(White),L.Frame);Q.Round=12;Q.Band=Ground1&&S.Style<2?20:0;Q.BandPaint=Tint;const int Across=FMath::RoundToInt((B-A)/164);const double W=(B-A)/Across;
        for(int I=0;I<Across;++I){const double C0=A+W*(I+.5);const bool Entry=Ground1&&FMath::Abs(C0+250)<W*1.01;if(!Entry)Q.Holes[Front].Add({C0,Ground1?20.:16.,W-34,Z1-Z0-(Ground1?44:40),EHole::Slide});bool Gate=false;for(int K=0;K<Stands(N);++K)Gate|=FMath::Abs(C0-StandY(N,K))<W*.5;Q.Holes[Back].Add({C0,Ground1&&Gate?0.:20.,Ground1&&Gate?96.:W-40,Ground1&&Gate?126.:Z1-Z0-56,Ground1&&Gate?EHole::GlassDoor:EHole::Slide});}
        if(Ground1){Q.Holes[Front].Add({-250,0,300,Z1-Z0-22,EHole::Store,0,-250});}for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,22,120,Z1-Z0-60,EHole::Slide});Raise(S,Q);
    };
    Hall(Ya,Yb,F,H,true);if(N>2&&(S.Done()||S.Grow>.55))Hall(Ma,Mb,H,H+Up,false);
    const double Wave=N==1?500:N==2?553:0;
    auto Low=[&](double X,double E){const double U=(X+690)/266,T=N>2?FMath::Cos((E<0?E-Ma:E-Mb)*2*PI/(E<0?(Ma-Ya)/1.5:(Yb-Mb)/1.5)):FMath::Cos((E-Ya)*2*PI/Wave);return H+18+(1-U)*22+(.5-.5*T)*(N==1?46:58);};
    auto High=[&](double X,double E){const double U=(X+690)/266;return H+Up+20+(1-U)*26+(.5-.5*FMath::Cos((E-Ma)*2*PI/((Mb-Ma)/3.)))*74;};
    if(N<3)Shell0(S,-690,X1+3,Ya-26,Yb+26,Low,Tint);else{Shell0(S,-690,X1+3,Ya-26,Ma-2,Low,Tint);Shell0(S,-690,X1+3,Mb+2,Yb+26,Low,Tint);Shell0(S,-700,X1+3,Ma-24,Mb+24,High,Tint);}
    if(!S.Done())return;
    if(N<3)Gable0(S,V(X0,Ya,0),V(X1,Yb,H),Low);else{Gable0(S,V(X0,Ya,0),V(X1,Ma,H),Low);Gable0(S,V(X0,Mb,0),V(X1,Yb,H),Low);Gable0(S,V(X0+8,Ma,0),V(X1,Mb,H+Up),High);}
    Room(S,V(X0+12,-392,F+1),V(X0+150,-108,H-16),0xf6f4ee,0xcfd6d6,[&]
    {
        const FFace B=InnerWall(V(X0+12,-392,F+1),V(X0+150,-108,H-16),Back);for(int I=0;I<4;++I){const double E=-356+I*70;Counter(M,V(X0+92,E-26,F+1),V(X0+118,E+26,F+56),I%2?Tint:C(Azure),White);Pillow(M,B,B.Map(E)-26,B.Map(E)+26,92,118,0,3,1.4,Ink);Pillow(M,B,B.Map(E)-20,B.Map(E)+6,100,104,3,4,.8,0xd9f0ff);Pillow(M,B,B.Map(E)-20,B.Map(E)+16,108,112,3,4,.8,Yellow);}
        for(int I=0;I<3;++I){const FSpot Case(M,V(X0+58,-330+I*74,F+1),I*24.);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-8,-13,4),V(8,13,42),4,3,Dye(I*3),Dye(I*3));Rod(M,V(4,0,40),V(4,0,58),1.2,Steel,3);}PotPlant(M,V(X0+50,-128,F+1),1.3,White,Palm,S.Seed);PotPlant(M,V(X0+50,-374,F+1),1.3,White,Palm,S.Seed+1);
    });
    // Slim posts carry the edge of the roof over the kerb.
    {const FSkin Metal0(M,ESurf::Plastic);const int Posts=FMath::RoundToInt((Yb-Ya)/250);for(int I=0;I<=Posts;++I){const double E=FMath::Lerp(Ya+10,Yb-10,double(I)/Posts);const bool Mid=N>2&&E>Ma&&E<Mb;const double Z=(Mid?High(-676,E):Low(-676,E))-14;for(double Q:{-1.,1.})Rod(M,V(-664,E,6),V(-672,E+Q*44,(Mid?High(-676,E+Q*44):Low(-676,E+Q*44))-15),4,White,6);(void)Z;}}
    // A white jet climbs from the roof over the entrance.
    {const double Zr=(N>2?High(-560,-250):Low(-560,-250))-8;const double Size=N==1?1.25:N==2?1.45:1.7;Plinth(S,V(-560,-250,Zr),60,190,Tint);const FSkin Metal0(M,ESurf::Plastic);Rod(M,V(-556,-250,Zr+10),V(-540,-250,Zr+92*Size),7,White,7);{const FSpot Jet(M,V(-536,-250,Zr+104*Size),FRotator(-24,90,14),Size*1.15);const int From=M.Pos.Num();TinyJet(M);(void)From;}S.Lamp(V(-650,-250,Zr+90),0xeaf4ff,1);{const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.})Rod(M,V(-588,-250+E*60,Zr+16),V(-588,-250+E*88,Zr+16),2.4,LampWarm,5);}}
    if(N>2)
    {
        // Operations room: a glass cab on the high roof, and a dome.
        const V O(-520,470,H+Up+66);const FSkin Shell(M,ESurf::Plastic);Lathe(M,O,{{70,-60,White},{66,14,White},{84,24,White},{86,30,Tint},{82,34,Tint}},8);{const FSkin Clear(M,ESurf::Glass);Lathe(M,O,{{80,34,Pane},{92,78,Pane}},8);}Lathe(M,O,{{100,78,White},{102,86,White},{94,94,0xdfe5e7},{0,100,0xdfe5e7}},8);Rod(M,O+V(0,0,98),O+V(0,0,162),2.4,White,5);S.Blink(O+V(0,0,166),5,0xff5b4a,0);M.Oval(V(-520,-640,H+Up+76),V(44,44,46),White,14,9);S.Lamp(O+V(-110,0,40),0xeaf4ff,.8);
    }
    // Kerb: taxis, trolleys, benches, planters, bus sign, flags.
    const double Zk=9;Car(M,V(-700,-250-Y*250,4),90*Y,Teal);{const FSkin Shine(M,ESurf::Glow);Soft(M,V(-700,-250-Y*260,101),{34,16,11},0xfff0a8,FRotator::ZeroRotator,3);}Van(M,V(-698,-250+Y*330,4),90*Y,White,Azure,20);if(N>1)Car(M,V(-700,-250-Y*500,4),90*Y,Coral);
    for(int I=0;I<(N==1?3:6);++I){const double E=N==1?-560+I*440:Ya+140+I*(Yb-Ya-280)/5;if(FMath::Abs(E+250)<170)continue;Planter(M,V(-640,E,Zk),{110,28,28},90,White,I%2?Reeds:Bloom,S.Seed+I,Coral);BenchSeat(M,V(-632,E+104,Zk),0,White,Tint);}
    for(int J=0;J<2;++J)for(int I=0;I<5;++I){const FSpot Cart(M,V(-636+I*8,J?Yb-120:-80,Zk));const FSkin Metal0(M,ESurf::Metal);Soft(M,V(0,0,14),{44,30,3},Alu,FRotator::ZeroRotator,1);Pipe(M,{V(22,-14,14),V(26,-14,56),V(26,14,56),V(22,14,14)},1.8,Steel,4);Rod(M,V(26,-15,57),V(26,15,57),2.6,Tint,5);}LitterBin(M,V(-636,-420,Zk),0,Tint);SortBins(M,V(-634,Yb-230,Zk),0,3);
    for(int I=0;I<(N==1?3:5);++I)Flag0(M,V(-728,Pa-34-I*8+I*8,3)+V(0,-I*46.,0),N==1?230:270,Dye(I));
    // Car park.
    {const int Bays=int((Pb-Pa-40)/104);for(int I=0;I<Bays;++I)for(int E=0;E<2;++E){if(Noise(I,E,S.Seed+3)>(N==1?.55:.6))continue;const C K=Dye(I*3+E*5+S.Seed);const TGuardValue<int> Plain(M.Detail,(I+E)%3?0:M.Detail);Car(M,V(E?-512:-672,Pa+72+I*104,4),E?0:180,K==0x35495a?C(0xf4ead6):K);}for(int I=0;I<Bays;I+=2)Planter(M,V(-592,Pa+72+I*104+52,4),{120,26,24},90,White,Shrub,S.Seed+I*3);for(int I=0;I<2;++I){const V Q(-592,Pa+30+I*(Pb-Pa-60),4);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,210),4,White,6);Soft(M,Q+V(0,0,210),{120,14,6},White,FRotator::ZeroRotator,2);const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.})Soft(M,Q+V(E*46,0,206),{24,10,3},0xfff2d4,FRotator::ZeroRotator,1);S.Lamp(Q+V(0,0,170),0xfff0d0,1.1);}}
    // Apron: masts, vehicles, sheds.
    for(int I=0;I<=Stands(N);++I){const double E=FMath::Lerp(-Ap+60,Ap-60,double(I)/Stands(N));MastLight(S,V(GateX+14,E,4),180,390,1.3);}
    const double Far=Y<0?Ya-150:Yb+120;(void)Far;
    BagTrain(M,V(-250,N==1?470:N==2?0:625,4),180,N==1?2:3,S.Seed);if(N>1)BagTrain(M,V(-300,-Ap+320,4),90,2,S.Seed+3);StairTruck(M,V(-330,-Ap+170,4),90,96);Tug(M,V(-215,Ap-150,4),-120);FuelTruck(M,V(130,-Ap+150,4),90);for(int I=0;I<Stands(N);++I)for(double E:{-1.,1.}){const V Q(StandX+210,StandY(N,I)+E*430,3);const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{10,0,Coral},{8,10,Coral},{8,10,White},{5,20,White},{5,20,Coral},{2,30,Coral},{0,31,Coral}},8);}
    {
        // Fire station: two doors in red, the tender in front.
        const double A=-Ap-430,B=-Ap-120;FMass Q(V(-560,A,6),V(-330,B,176),EWall::Render,White,Ink);Q.Band=26;Q.BandPaint=0xe8432f;for(int I=0;I<2;++I)Q.Holes[Back].Add({A+(B-A)*(I+.5)/2,0,118,126,EHole::Shutter,0xe8432f});Q.Holes[Front].Add({(A+B)*.5,44,120,60});for(int D:{Left,Right})Q.Holes[D].Add({-440,44,90,60});const FBox Keep=S.Bulk;Ground0(S,-570,-120,A-12,B+12,-46,4,Apron0,ESurf::Concrete,118);Raise(S,Q);S.Bulk=Keep;Parapet(S,V(-560,A,0),V(-330,B,176),12,White,0xe8432f,0xccd3d4);FireTender(M,V(-216,A+80,5),180);if(N>1)FireTender(M,V(-216,B-80,5),180);S.Lamp(V(-300,(A+B)*.5,130),LampWarm,1);
        {const FFace Bk=SideOf(V(-560,A,6),V(-330,B,176),Back);LightBox(S,Bk,Bk.Map((A+B)*.5),146,120,26,0xe8432f,White,5);}
    }
    {
        // Fuel tanks behind a low wall.
        const double Cy=Ap+190;Ground0(S,-420,-150,Cy-130,Cy+130,-46,5,0xbfc6c9,ESurf::Concrete,90);{const FSkin Edge(M,ESurf::Concrete);Loop(M,V(-420,Cy-130,4),V(-150,Cy+130,26),8,0,10,0xd5dbdd,0xe3e8e9);}for(int I=0;I<(N>1?2:1);++I)Tank(M,V(-368,Cy-(N>1?60:0)+I*120,58),V(-206,Cy-(N>1?60:0)+I*120,58),38,White,Yellow);if(N>2)FuelTruck(M,V(-60,Cy+20,2),90);
    }
    if(N>1)
    {
        // Hangar with a round roof, its door open to the field.
        const double A=Ap+(N==2?380:0)+(N>2?-0:0),B=A+430;if(B<2440&&N==2){Ground0(S,-560,-60,A-10,B+10,-46,5,Apron0,ESurf::Concrete,118);FMass Q(V(-540,A,6),V(-190,B,150),EWall::Sheet,0xdfe6e9,Ink);Q.Skip=1<<Back;Q.Holes[Front].Add({(A+B)*.5,50,200,50});const FBox Keep=S.Bulk;Raise(S,Q);Vault(S,V(-540,A,150),V(-190,B,150),130,Tint==Teal?C(0x8fc7cf):Tint,White,false);S.Bulk=Keep;{const FSkin Dim(M,ESurf::Glow);Face(M,V(-196,B-8,6),V(-196,A+8,6),V(-196,A+8,148),V(-196,B-8,148),0x8d8a80,0x8d8a80,0x5e6064,0x5e6064);}{const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<2;++I)Soft(M,V(-184+I*7,A+60+I*30,78),{6,118,142},I?C(White):C(0xe9eef0),FRotator::ZeroRotator,2);}const FSpot Small(M,V(-60,(A+B)*.5+26,6),FRotator(0,180,0),.46);PlaneBody(M,0);PlaneDress(M,0,0);PlaneGear(M,0);for(int I=0;I<2;++I){const FSpot Hub(M,PropAt(I));Propeller(M);}S.Lamp(V(-120,(A+B)*.5,120),0xfff0d0,1);}
    }
    if(N==1){const FSpot Small(M,V(-150,1120,2),FRotator(0,150,0),.46);PlaneBody(M,0);PlaneDress(M,0,4);PlaneGear(M,0);for(int I=0;I<2;++I){const FSpot Hub(M,PropAt(I));Propeller(M);}}
    // Along the runway: lights, wind sock, distance boards, a fence at the back.
    {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<=20;++I)for(double E:{-1.,1.})Spark(M,V(RunX+E*(RunHalf+14),-2400+I*240,11),6,I<2||I>18?C(0xffc46a):C(0xfff6dc));for(double E:{-1.,1.})for(int I=0;I<9;++I)Spark(M,V(RunX-112+I*28,E*2456,11),5,I%2?0xff5b4a:0x4dff8a);for(int I=0;I<Stands(N);++I)for(double E:{-1.,1.})for(int J=1;J<8;++J){P A,W;StandWay(J*StandLong/8,StandY(N,I),E,A,W);Spark(M,V(A.X+W.Y*16,A.Y-W.X*16,8),3.4,0x4d9bff);}}
    Windsock(M,V(300,-Y*2180,0),190,Y*70);Windsock(M,V(300,Y*2280,0),190,Y*70);for(int I=0;I<4;++I){const V Q(RunX-RunHalf-46,-1500+I*1000,0);const FSkin Shell(M,ESurf::Plastic);Soft(M,Q+V(0,0,26),{8,52,38},Ink,FRotator::ZeroRotator,2);const FSkin Shine(M,ESurf::Glow);Digit(M,Q+V(-4.8,0,26),V(0,1,0),V(0,0,1),24,4-I,0xfff0b0);}
    Fence0(M,V(742,-2490,0),V(742,-1300,0),52);Fence0(M,V(742,1300,0),V(742,2490,0),52);for(double E:{-1.,1.})Fence0(M,V(-742,E*2490,0),V(-742,E*(E<0?Ap+90:FMath::Min(2400.,Pb+40)),0),60);
    for(int I=0;I<7;++I){const V Q(-560+Noise(I,3,S.Seed)*150,(I%2?1:-1)*(Ap+(I%2?420:560)+I*70.),0);if(FMath::Abs(Q.Y)>2400)continue;Plant(M,Q,1.6+Noise(I,4,S.Seed),Shrub,S.Seed+I);}
    for(int I=0;I<(N==1?3:N==2?5:7);++I){const double E=FMath::Lerp(Ya+90,Yb-90,double(I)/(N==1?2:N==2?4:6));S.Lamp(V(-690,E,120),LampWarm,1.2);}S.Gift(V(-640,-60,Zk));
}

void RadarTower(FSite& S)
{
    // Slim white shaft with a coloured fin, a cab of slanted glass, a turning bar on top. A low office at its foot.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;const double Tall=N==1?430:N==2?510:580;const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Teal):S.Style==4?C(Clinker):C(Coral);const V O(60,0,0);S.Trace=0;
    Pavement(S,-243,243,-243,243,0xdfe3e4,0xc9d2d5,2,54);constexpr double F=8,H=128;const double X0=-40,X1=196,W=N==1?150:N==2?176:198;S.Reach(Tall);
    Footing(S,V(X0,-W,F),V(X1,W,F),6);FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({-Y*(W-62),0,72,104,EHole::GlassDoor});Q.Holes[Front].Add({Y*(W*.5),30,W*.8,62,EHole::Slide});for(int D:{Left,Right})for(double X:{X0+62,X1-60})Q.Holes[D].Add({X,34,66,56});for(double E:{-1.,1.})Q.Holes[Back].Add({E*W*.5,34,76,54});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),10,L.Wall,Tint,0xcdd4d5);
    const double Top=S.Done()?Tall:S.Stage==0?30:FMath::Lerp(50.,Tall-20,S.Grow);
    {const FSkin Coat(M,S.Done()?ESurf::Paint:ESurf::Concrete);const C K=S.Done()?C(White):C(0xb9c0c2);const FSpot Shaft(M,O);RoundBox(M,V(-42,-42,-20),V(42,42,Top),20,2,K,K,5);if(S.Done())for(int I=0;I<3;++I)Loop(M,V(-42,-42,H+70+I*FMath::Max(60.,(Tall-H-130)/3)),V(42,42,H+80+I*FMath::Max(60.,(Tall-H-130)/3)),20,2,1,Tint,Tint);}
    S.Bulk+=V(-20,-90,0);if(!S.Done())return;
    {
        const FSkin Shell(M,ESurf::Plastic);Soft(M,O+V(-46,0,Tall*.5+20),{12,18,Tall-60},Tint,FRotator::ZeroRotator,4);Lathe(M,O,{{58,Tall-34,White},{96,Tall-4,White},{104,Tall+4,White},{104,Tall+14,Tint},{98,Tall+18,Tint},{0,Tall+18,0xdfe5e7}},N>2?24:8);
        for(int I=0;I<16;++I){const V A=O+Rad(I*PI/8,100,Tall+16);Rod(M,A,A+V(0,0,34),1.8,White,4);}TArray<V,TInlineAllocator<18>> Ring;for(int I=0;I<=16;++I)Ring.Add(O+Rad(I*PI/8,100,Tall+50));Pipe(M,Ring,2.4,White,5);
        {const FSkin Clear(M,ESurf::Glass);Lathe(M,O,{{70,Tall+18,Shade(Pane,.8)},{70,Tall+30,Shade(Pane,.9)},{94,Tall+92,Pane}},N>2?24:8);}for(int I=0;I<(N>2?12:8);++I){const double A=I*2*PI/(N>2?12:8);Rod(M,O+Rad(A,71,Tall+18),O+Rad(A,95,Tall+92),2.6,White,5);}
        Lathe(M,O,{{100,Tall+90,White},{108,Tall+94,White},{108,Tall+104,Tint},{98,Tall+112,White},{30,Tall+118,0xdfe5e7},{26,Tall+140,White},{0,Tall+142,White}},N>2?24:8);{const FSkin Shine(M,ESurf::Glow);Lathe(M,O,{{102,Tall+88,LampWarm},{96,Tall+87,LampWarm}},N>2?24:8);}
        for(double E:{-1.,1.}){Rod(M,O+V(40,E*50,Tall+108),O+V(40,E*50,Tall+188),1.8,White,4);}if(N>1)M.Oval(O+V(20,-Y*58,Tall+136),V(24,24,25),White,11,7);
    }
    S.Blink(O+V(40,50,Tall+192),4.6,0xff5b4a,0);S.Blink(O+V(40,-50,Tall+192),4.6,0xff5b4a,.5);S.Lamp(O+V(-110,0,Tall+50),0xeaf4ff,.9);
    RoofGear(S,V(X0+16,Y>0?-W+14:56,H-9),V(X1-12,Y>0?-56:W-14,H-9),3,N);if(N>1)Dish(M,V(150,Y*(W-44),H-9),160,1.15);if(N>2)Terrace(S,V(X0+10,FMath::Min(Y*52,Y*(W-10)),H-9),V(X0+96,FMath::Max(Y*52,Y*(W-10)),H-9),1|(Y>0?8:4),White,1,Tint,White);
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);Canopy(S,V(X0-54,-Y*(W-62)-54,F+110),V(X0+4,-Y*(W-62)+54,F+118),Tint,White,8,LampWarm);
    for(int I=0;I<7;++I){const double A=Fr.Map(Y*(W*.5))-60+I*20;const FSkin Shell(M,ESurf::Plastic);Pillow(M,Fr,A-6,A+6,101,107,0,2.2,1.6,I%2?Tint:C(White),.05);}
    Car(M,S.Floor(-150,Y*150,5),90*Y,S.Brand(2)?C(0xf4ead6):C(Azure));Marks(S,V(-214,Y*60,0),V(-86,Y*60,0),5);Marks(S,V(-214,Y*236,0),V(-86,Y*236,0),5);BenchSeat(M,S.Floor(-78,-Y*20,5),0,White,Tint);Planter(M,S.Floor(-214,-Y*150,5),{120,34,30},90,White,Bloom,S.Seed,Yellow);LitterBin(M,S.Floor(-66,-Y*(W-10),5),0,Tint);Craft::Windsock(M,S.Floor(206,-Y*212,2),150,Y*60);
    S.Lamp(V(X0-60,-Y*(W-62),96),LampWarm,1.2);S.Gift(S.Floor(-150,-Y*60,5));
}

// ---------------------------------------------------------------- cargo

void FreightPort(FSite& S)
{
    // Quay with a gantry crane that reaches over the ship, boxes in every colour, office and gate at the road.
    using namespace Craft;Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;S.Trace=0;const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Teal):S.Style==4?C(Clinker):C(Azure);
    {const FSkin Wall0(M,ESurf::Concrete);RoundBox(M,V(-493,-743,-230),V(QuayX,743,-1),10,3,0xa9b3b7,0xc3c9cb);}
    if(S.Stage==0){S.Bulk+=V(-300,-300,0);S.Bulk+=V(100,300,60);return;}
    Ground0(S,-493,QuayX-1,-743,743,-20,1,0xc4cbcd,ESurf::Concrete,124);
    const double Ox0=-470,Ox1=-300,Oa=FMath::Min(Y*430,Y*712),Ob=FMath::Max(Y*430,Y*712),Fh=118;const int Floors=N;S.Reach(6+Floors*Fh);
    for(int I=0;I<Floors;++I){const double Z=6+I*Fh;if(!S.Done()&&I&&S.Grow<double(I)/Floors)break;FMass Q(V(Ox0,Oa,Z),V(Ox1,Ob,Z+Fh+(I==Floors-1?8:0)),I?L.Skin2:L.Skin,I?L.Wall2==Teal?C(0xd9efe9):L.Wall2:L.Wall,L.Frame);for(int J=0;J<3;++J)Q.Holes[Front].Add({FMath::Lerp(Oa,Ob,(J+.5)/3),J==1&&!I?0.:34.,64,J==1&&!I?100.:58.,J==1&&!I?EHole::GlassDoor:EHole::Window});for(int J=0;J<2;++J)Q.Holes[Back].Add({FMath::Lerp(Oa,Ob,(J+.5)/2),30,110,64,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({(Ox0+Ox1)*.5,34,76,56});Raise(S,Q);}
    Parapet(S,V(Ox0,Oa,0),V(Ox1,Ob,6+Floors*Fh+8),9,L.Wall,Tint,0xcdd4d5);
    if(!S.Done())return;
    // Edge, rails, marks.
    {
        const FSkin Paint0(M,ESurf::Plastic);Soft(M,V(QuayX-10,0,2),{14,1480,3},Yellow,FRotator::ZeroRotator,.8);for(double X:{RailA,RailB})Soft(M,V(X,0,2.4),{9,1470,4},Steel,FRotator::ZeroRotator,1);const FSkin Line(M,ESurf::Asphalt);
        for(double X:{-182.,-60.})(void)X;for(int I=0;I<Cranes(N);++I){const double C0=CraneY(N,I);for(double E:{-1.,1.}){Stripe(M,-176,30,C0+E*130-3,C0+E*130+3,2.4,LineYellow);Stripe(M,52,258,C0+E*130-3,C0+E*130+3,2.4,LineYellow);}}
        for(double E:{-1.,1.})Stripe(M,-486,-190,E*106-3,E*106+3,2.4);for(int I=0;I<4;++I)Stripe(M,-470+I*70,-436+I*70,-3,3,2.4);
    }
    for(int I=0;I<7;++I)Harbour::Fender(M,V(QuayX+14,-690+I*230.,-66),60);for(int I=0;I<6;++I)Harbour::Mooring(M,V(QuayX-24,-600+I*240.,2));for(double E:{-1.,1.}){const FSkin Metal0(M,ESurf::Metal);for(double Q:{-9.,9.})Rod(M,V(QuayX+6,E*470+Q,-120),V(QuayX+6,E*470+Q,14),2,Yellow,4);for(int I=0;I<9;++I)Rod(M,V(QuayX+6,E*470-9,-110+I*14),V(QuayX+6,E*470+9,-110+I*14),1.6,Yellow,3);}
    for(int I=0;I<Cranes(N);++I){const FSpot Seat(M,V(0,CraneY(N,I),2));CraneBase(M,N);}
    // Boxes: two rows behind the cranes, higher with every level.
    {
        int K=S.Seed%7;for(int R=0;R<2;++R)for(int I=0;I<5;++I){const double E=-Y*(230+I*0.)*0+(-590+I*250.);if(FMath::Abs(E)<200||(Y*E>400&&R==0))continue;auto Tall=[&](int Q){return FMath::Clamp(N+1-int(Noise(Q,R,S.Seed)*2.4),1,4);};const int High=Tall(I);for(int H=0;H<High;++H,++K){const TGuardValue<int> Hidden(M.Detail,I%3&&H<Tall(I-1)?0:M.Detail);Box(M,V(-360+R*104+(Noise(K,1,S.Seed)-.5)*4,E+(Noise(K,2,S.Seed)-.5)*8,2+H*(BoxHigh+1)),90,Dye(K*3+R),K%6==5);}}
        for(int I=0;I<(N>1?2:1);++I)for(int H=0;H<N;++H)Box(M,V(-60-I*0.,-Y*(N>1?0:560)+I*0.,2+H*(BoxHigh+1)),90,Dye(H*2+3+S.Seed));if(N>1)for(int H=0;H<N;++H)Box(M,V(-170,-Y*0.,2+H*(BoxHigh+1)),90,Dye(H*3+1));
    }
    ReachStacker(M,V(N>1?-110:-60,Y*(N>1?590:330),2),Y*(N>1?-90:90),Dye(S.Seed+2));TractorUnit(M,V(-330,54,2),180,S.Brand(2)?C(Coral):C(White),Dye(S.Seed+5));if(N>1)TractorUnit(M,V(158,-Y*610,2),-90*Y,Teal,Dye(S.Seed+8));Forklift(M,V(-240,Y*330,2),20,Yellow);
    // Gate: booth between two lanes, barriers, a board.
    {const V Lo(-480,-24,2),Hi(-424,24,116);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,8,4,White,White);RoundBox(M,Lo+V(-16,-14,112),Hi+V(16,14,8),8,3,Tint,White);}{const FSkin Clear(M,ESurf::Glass);Loop(M,V(Lo.X,Lo.Y,50),V(Hi.X,Hi.Y,92),8,1.4,1,Pane,Pane);}RoadGate(M,V(-470,-34,2),-1,96,false);RoadGate(M,V(-470,34,2),1,96,true);S.Lamp(V(-500,0,100),LampWarm,1);}
    for(double E:{-1.,1.}){Fence0(M,V(-486,E*150,2),V(-486,E*(E*Y>0?424:736),2),76,White);}Fence0(M,V(-486,-736,2),V(280,-736,2),76,White);Fence0(M,V(-486,736,2),V(280,736,2),76,White);
    MastLight(S,V(-200,-Y*706,2),Y*-60+180,470,1.4);MastLight(S,V(-196,Y*400,2),200,470,1.3);if(N>1)MastLight(S,V(10,Y*712,2),180-Y*60,470,1.3);
    {const FFace Fr=SideOf(V(Ox0,Oa,6),V(Ox1,Ob,6+Floors*Fh+8),Front);LightBox(S,Fr,Fr.Map((Oa+Ob)*.5),Floors*Fh-12,150,30,Tint,White,8);RoofGear(S,V(Ox0+14,Oa+14,6+Floors*Fh),V(Ox1-14,Ob-14,6+Floors*Fh),3,N+1);AirCon(M,SideOf(V(Ox0,Oa,6),V(Ox1,Ob,6+Floors*Fh+8),Y>0?Left:Right),60,54);}for(int I=0;I<2;++I)Flag0(M,V(-478,-Y*(180+I*60),2),230,I?C(White):Tint);Planter(M,V(-478,Y*330,2),{120,28,28},90,White,Shrub,S.Seed);
    S.Lamp(V(-520,(Oa+Ob)*.5,100),LampWarm,1);for(int I=0;I<Cranes(N);++I)S.Lamp(V(150,CraneY(N,I),260),0xfff0d0,1.2);
}
static double YardHigh(int N){return N==1?350:N==2?458:566;}
void ContainerYard(FSite& S)
{
    // Rows of boxes under a rubber-tyred gantry, plugs for the cold ones, a hut at the gate.
    using namespace Craft;Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;S.Trace=0;const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Teal):S.Style==4?C(Clinker):C(Coral);
    Ground0(S,-493,493,-493,493,-46,3,0xbfc6c9,ESurf::Concrete,123);const V Lo(-476,-352,6),Hi(-330,-180,6+(N>2?232:122));S.Reach(Hi.Z);
    for(int I=0;I<(N>2?2:1);++I){FMass Q(V(Lo.X,Lo.Y,6+I*112),V(Hi.X,Hi.Y,I?Hi.Z:N>2?118:Hi.Z),I?L.Skin2:L.Skin,I?L.Wall2==Teal?C(0xd9efe9):L.Wall2:L.Wall,L.Frame);if(!I)Q.Holes[Front].Add({-250,0,66,100,EHole::GlassDoor});Q.Holes[Front].Add({I?-266.:-318.,38,I?110.:36.,54,I?EHole::Slide:EHole::Window});for(int D:{Left,Right})Q.Holes[D].Add({-403,36,84,56});Q.Holes[Back].Add({-266,34,100,58,EHole::Slide});if(!S.Done()&&I&&S.Grow<.5)break;Raise(S,Q);}
    Parapet(S,V(Lo.X,Lo.Y,0),Hi,9,L.Wall,Tint,0xcdd4d5);if(!S.Done())return;
    // Big block on the +Y side, seen from the front: four rows, three bays.
    int K=S.Seed%9;auto Tall=[&](int I,int J){return FMath::Clamp(N+1-int(Noise(I,J,S.Seed+2)*2.2),1,4);};for(int I=0;I<3;++I)for(int J=0;J<4;++J){const int High=Tall(I,J);for(int H=0;H<High;++H,++K){const TGuardValue<int> Hidden(M.Detail,I&&H<Tall(I-1,J)?0:M.Detail);Box(M,V(-160+I*250.,20+J*106.,4+H*(BoxHigh+1)),(Noise(K,3,S.Seed)-.5)*1.4,Dye(K*7+J*3+I));}}
    for(int I=0;I<3;++I)for(int J=0;J<(N>1?2:1);++J)for(int H=0;H<(N>2&&I!=1?2:1);++H)Box(M,V(-120+I*250.,-440+J*106,4+H*(BoxHigh+1)),0,White,true);
    {const FSkin Line(M,ESurf::Asphalt);for(double E:{-50.,398.})Stripe(M,-470,484,E-4,E+4,4.6,LineYellow);for(double E:{-262.,-96.})Stripe(M,-320,484,E-3,E+3,4.6);for(int I=0;I<6;++I)Stripe(M,-280+I*130,-220+I*130,-181,-176,4.6);for(int I=0;I<4;++I)for(int J=0;J<4;++J)Stripe(M,-287+I*250,-283+I*250,-30+J*106,70+J*106,4.6);}
    // Sockets for the cold boxes.
    {const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<3;++I){const V Q(-256+I*250.,-440,4);Soft(M,Q+V(0,0,58),{12,60,116},Steel,FRotator::ZeroRotator,2);for(int J=0;J<2;++J)Soft(M,Q+V(-7,-14+J*28,80),{4,14,18},J?C(Coral):C(Azure),FRotator::ZeroRotator,2);Pipe(M,{Q+V(6,8,70),Q+V(12,14,40),Q+V(20,10,58)},1.8,Ink,4);}}
    TractorUnit(M,V(150,-150,4),180,Azure,Dye(S.Seed+3));if(N>1)ReachStacker(M,V(-330,-20,4),200,Dye(S.Seed+6));Forklift(M,V(-420,-120,4),30,Yellow);RoadGate(M,V(-478,-160,4),1,110,true);PalletStack(M,V(-420,420,4),6,2,0,S.Seed);
    Fence0(M,V(-486,-486,4),V(486,-486,4),76);Fence0(M,V(486,-486,4),V(486,486,4),76);Fence0(M,V(486,486,4),V(-486,486,4),76);Fence0(M,V(-486,486,4),V(-486,0,4),76);Fence0(M,V(-486,-486,4),V(-486,-360,4),76);
    MastLight(S,V(-300,470,4),70,450,1.4);MastLight(S,V(464,-330,4),0,450,1.3);{const FFace Fr=SideOf(Lo,Hi,Front);LightBox(S,Fr,Fr.Map(-266),N>2?210:106,120,20,Tint,White,8);RoofGear(S,V(Lo.X+10,Lo.Y+10,Hi.Z-8),V(Hi.X-10,Hi.Y-10,Hi.Z-8),2,N);}Planter(M,V(-480,-420,4),{90,26,26},90,White,Shrub,S.Seed);S.Lamp(V(-520,-250,100),LampWarm,1.1);S.Lamp(V(0,180,200),0xfff0d0,1);(void)Y;
}
static void TyreGantry(Batch& M,double X,double High,double Trolley,double Drop,C Load)
{
    // Straddles the block: legs on wheels at Y -78 and 424.
    using namespace Craft;constexpr double A=-78,B=424;const FSkin Shell(M,ESurf::Plastic);constexpr C K=Yellow;
    for(double E:{A,B}){for(double Q:{-1.,1.}){for(double T:{-17.,17.})Wheel(M,V(X+Q*92+T,E,17),17,20);Soft(M,V(X+Q*92,E,40),{66,22,16},Ink,FRotator::ZeroRotator,3);Rod(M,V(X+Q*92,E,44),V(X+Q*70,E,High),10,K,7);}Soft(M,V(X,E,64),{184,14,18},K,FRotator::ZeroRotator,3);Soft(M,V(X,E,High-10),{158,16,20},K,FRotator::ZeroRotator,3);}
    for(double Q:{-1.,1.})Soft(M,V(X+Q*62,(A+B)*.5,High+12),{16,B-A+40,28},K,FRotator::ZeroRotator,3);RoundBox(M,V(X-40,A-34,52),V(X+40,A-8,110),5,3,White,White);
    Soft(M,V(X,Trolley,High+30),{150,72,14},Coral,FRotator::ZeroRotator,3);RoundBox(M,V(X-58,Trolley+38,High-40),V(X-14,Trolley+76,High+6),6,3,White,White);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(X-58,Trolley+38,High-32),V(X-14,Trolley+76,High-10),6,1,1,Pane,Pane);}
    const double Zs=High-24-Drop;for(double Q:{-1.,1.})for(double E:{-1.,1.})Rod(M,V(X+Q*30,Trolley+E*20,High+22),V(X+Q*60,Trolley+E*20,Zs+6),1.1,Ink,3);Soft(M,V(X,Trolley,Zs),{BoxLong-6,86,10},Yellow,FRotator::ZeroRotator,3);if(Load)Box(M,V(X,Trolley,Zs-6-BoxHigh),0,Load);{const FSkin Shine(M,ESurf::Glow);Lathe(M,V(X,A,High+26),{{8,0,0xffa733},{8,8,0xffa733},{0,12,0xffa733}},8);}
}

// ---------------------------------------------------------------- cruise ships

void LinerPier(FSite& S)
{
    // A small bright hall on land, then a long pier on piles, flags, a covered gangway at its head.
    using namespace Craft;Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;S.Trace=0;const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Panel):S.Style==4?C(Clinker):C(Coral);const double Wd=N==1?92:N==2?116:134;
    {const FSkin Wall0(M,ESurf::Concrete);RoundBox(M,V(-743,-243,-230),V(-262,243,-1),10,3,0xa9b3b7,0xc3c9cb);for(int I=0;I<7;++I)for(double E:{-1.,1.}){const double X=-190+I*152;Lathe(M,V(X,E*(Wd-26),-230),{{15,0,0x9fb0b8},{15,206,0x9fb0b8},{20,212,0xd5dbdd},{20,222,0xd5dbdd}},10);}if(!S.Done()&&S.Stage==0){S.Bulk+=V(-600,-160,0);S.Bulk+=V(-360,160,60);return;}RoundBox(M,V(-270,-Wd,-20),V(PierEnd-2,Wd,-4),6,3,0xc3ccd0,0xd5dbdd);}
    Ground0(S,-743,-262,-243,243,-20,1,0xdfe3e4,ESurf::Concrete,60);Deck(S,V(-262,-Wd,-8),V(PierEnd-4,Wd,2),N>2?C(0xd9ab78):C(Decking),true);
    const double X0=-600,X1=-372,W=N==1?150:N==2?186:212,H=N==1?158:N==2?172:184,Up=N>2?124:0;S.Reach(H+Up);
    FMass Q(V(X0,-W,8),V(X1,W,H),S.Style>2?L.Skin:EWall::Render,S.Style>1?L.Wall:C(White),L.Frame);Q.Round=16;Q.Band=S.Style<2?18:0;Q.BandPaint=Tint;Q.Holes[Front].Add({0,0,190,H-30,EHole::Store,0,0});for(double E:{-1.,1.})Q.Holes[Front].Add({E*(W-40),34,48,H-80});for(int D:{Left,Right})for(double X:{X0+64,X1-64})Q.Holes[D].Add({X,24,86,H-64,EHole::Slide});Q.Holes[Back].Add({0,0,150,H-34,EHole::GlassDoor});for(double E:{-1.,1.})Q.Holes[Back].Add({E*(W-44),30,56,H-74});Footing(S,V(X0,-W,8),V(X1,W,8),6,0xe6eaeb);Raise(S,Q);
    if(N>2&&(S.Done()||S.Grow>.5))Storey(S,V(X0+30,-W+30,H),V(X1-20,W-30,H+Up),L.Skin2,L.Wall2==Teal?C(0xd9efe9):L.Wall2,EHole::Slide,3,12,94);
    const double Zt=H+Up,Ry=FMath::Min(W+26,240.)-(N>2?20:0);auto Roof=[&](double X,double E){const double U=(X-(X0-60))/(X1-X0+110),T=E/Ry;return Zt+16+(1-U)*20+(N==1?.5+.5*FMath::Cos(T*PI*2):.5-.5*FMath::Cos((T+1)*PI*2))*(N==1?40:46);};Shell0(S,X0-60,X1+50,-Ry,Ry,Roof,Tint,13,34);
    if(!S.Done())return;
    if(N<3)Gable0(S,V(X0,-W,0),V(X1,W,H),Roof,13);else Gable0(S,V(X0+30,-W+30,0),V(X1-20,W-30,Zt),Roof,13);
    if(N>2)Parapet(S,V(X0,-W,0),V(X1,W,H+1),4,White,Tint,0xcdd4d5,16);
    Room(S,V(X0+12,-92,9),V(X0+140,92,H-22),0xfdf3e3,0xdcc9a4,[&]{Counter(M,V(X0+84,-54,9),V(X0+110,54,62),Tint,White);for(int I=0;I<3;++I)CardRack(M,V(X0+46,-64+I*64,9),0,S.Seed+I);PotPlant(M,V(X0+118,-78,9),1.2,White,Palm,S.Seed);PotPlant(M,V(X0+118,78,9),1.2,White,Palm,S.Seed+1);});
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,-.34,.34,1.})Rod(M,V(X0-48,E*(Ry-24),2),V(X0-48,E*(Ry-24),Roof(X0-48,E*(Ry-24))-12),4.4,White,7);}
    // A ship's wheel in place of a name.
    {const double Zs=Roof(X0-30,0)-6;Plinth(S,V(X0-20,0,Zs),40,120,Tint);const V O(X0-22,0,Zs+80);const FSkin Shell(M,ESurf::Plastic);auto Ring=[&](double R,double T,C K){TArray<V,TInlineAllocator<26>> Q0;for(int I=0;I<=24;++I)Q0.Add(O+V(0,FMath::Cos(I*PI/12)*R,FMath::Sin(I*PI/12)*R));Pipe(M,Q0,T,K,8);};Ring(46,8,0xc98a55);Ring(50,3,White);Ring(14,7,Yellow);for(int I=0;I<8;++I){const V D(0,FMath::Cos(I*PI/4),FMath::Sin(I*PI/4));Rod(M,O+D*14,O+D*48,4,0xc98a55,6);Worm(M,{{O+D*52,3,0xe0a868},{O+D*60,5.4,0xe0a868},{O+D*70,4,0xe0a868},{O+D*73,.4,0xe0a868}},7);}S.Lamp(O+V(-70,0,0),0xffe0c0,1);}
    // The pier: glass rails with a lit foot, lamps, flags, benches.
    for(double E:{-1.,1.}){Railing(M,V(-256,E*(Wd-5),2),V(PierEnd-150,E*(Wd-5),2),50,White,8,0xb7dfec);const FSkin Shine(M,ESurf::Glow);Rod(M,V(-256,E*(Wd+1),-6),V(PierEnd-10,E*(Wd+1),-6),2.2,0xffe6b8,4);}
    constexpr C Dyes[]={Coral,Yellow,Teal,Azure,White};for(int I=0;I<(N==1?4:6);++I){const double X=FMath::Lerp(-190.,PierEnd-230,double(I)/(N==1?3:5));Flag0(M,V(X,-Y*(Wd-12),2),216,Dyes[I%5]);}
    for(int I=0;I<4;++I){const V Q0(-150+I*220,Y*(Wd-10),2);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q0,Q0+V(0,0,166),3.2,White,6);Soft(M,Q0+V(0,-Y*14,166),{12,36,6},White,FRotator::ZeroRotator,2);const FSkin Shine(M,ESurf::Glow);Soft(M,Q0+V(0,-Y*16,162),{8,26,3},0xfff2d4,FRotator::ZeroRotator,1);S.Lamp(Q0+V(0,-Y*24,126),0xfff0d0,1.1);}
    for(int I=0;I<3;++I)BenchSeat(M,V(-40+I*220,Y*(Wd-26),2),-90*Y,Panel,White);
    if(N>1){const double Xa=-240,Xb=N==2?200:520;Shell0(S,Xa,Xb,-Y*8-46,-Y*8+46,[&](double X,double E){return 150+26*(1-FMath::Square((E+Y*8)/46))+0*X;},Tint,7,16);const FSkin Metal0(M,ESurf::Plastic);for(double X=Xa+30;X<Xb;X+=140)for(double E:{-1.,1.})Rod(M,V(X,-Y*8+E*38,2),V(X,-Y*8+E*38,150),3,White,6);}
    GolfCart(M,V(-316,Y*(W>200?-60:196),2),90,Teal);if(N>1)GolfCart(M,V(330,Y*62,2),4,Coral);for(int I=0;I<3;++I){const FSkin Shell(M,ESurf::Plastic);const V Q0(-650+I*26,-Y*(120+I*24.),2);RoundBox(M,Q0+V(-8,-13,4),Q0+V(8,13,42),4,3,Dyes[(I+S.Seed)%4],Dyes[(I+S.Seed)%4]);Rod(M,Q0+V(4,0,40),Q0+V(4,0,58),1.4,Steel,3);}
    // Head of the pier: tower with the gangway, bollards, fenders.
    {const V Lo(PierEnd-104,-46,2),Hi(PierEnd-18,46,214);const FSkin Shell(M,ESurf::Plastic);for(double X:{Lo.X,Hi.X})for(double E:{-1.,1.})Rod(M,V(X,E*42,2),V(X,E*42,214),6,White,7);RoundBox(M,V(Lo.X-8,-54,206),V(Hi.X+8,54,216),8,3,Tint,White);Soft(M,V((Lo.X+Hi.X)*.5,0,116),{86,88,6},Alu,FRotator::ZeroRotator,2);Stairs(M,V(Lo.X-150,0,4),V(Lo.X,0,116),62,0xd5dcdf,White);for(double E:{-1.,1.}){const FSkin Clear(M,ESurf::Plastic);Flap(M,V(Lo.X,E*42,200),V(Hi.X,E*42,200),V(Hi.X,E*42,122),V(Lo.X,E*42,122),0xb7dfec);}const FSkin Shine(M,ESurf::Glow);Soft(M,V((Lo.X+Hi.X)*.5,0,203),{60,60,3},LampWarm,FRotator::ZeroRotator,1);}S.Lamp(V(PierEnd-60,0,170),LampWarm,1.2);
    for(double E:{-1.,1.}){Harbour::Mooring(M,V(PierEnd-24,E*(Wd-20),3));Harbour::Fender(M,V(PierEnd+0-16,E*(Wd-34),-66),56);Harbour::Mooring(M,V(PierEnd-200,E*(Wd-20),3));}
    Planter(M,V(-690,Y*180,2),{90,32,30},0,White,Bloom,S.Seed,Tint);Planter(M,V(-690,-Y*200,2),{90,32,30},0,White,Reeds,S.Seed+1);for(double E:{-1.,1.})PotPlant(M,V(-300,E*206,2),1.7,White,Palm,S.Seed+3+int(E));LitterBin(M,V(-650,Y*110,2),0,Teal);ABoard(M,V(-716,-Y*90,2),0,Tint,26);if(N>1)Parasol(M,V(-300,Y*130,2),70,170,Tint,White);
    if(N>2)StringLights(S,V(-250,Y*(Wd-10),150),V(PierEnd-120,Y*(Wd-10),180),30,24);S.Lamp(V(X0-70,0,110),LampWarm,1.3);S.Gift(V(-320,0,2));
}

// ---------------------------------------------------------------- shipyard

static double SlipZ(double X){return FMath::Lerp(0.,-112.,FMath::Clamp((X+30)/520.,0.,1.));}
void DockYard(FSite& S)
{
    // Assembly hall with a sliding door, slipway into the water, a hull that is further along with every level, a yellow portal crane.
    using namespace Craft;Batch& M=S.M;const FLook& L=S.Look;const int N=S.Level;S.Trace=0;constexpr double Cy=-380;const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Teal):S.Style==4?C(Clinker):C(Azure);
    {const FSkin Wall0(M,ESurf::Concrete);RoundBox(M,V(-493,-743,-230),V(-30,743,-1),10,3,0xa9b3b7,0xc3c9cb);RoundBox(M,V(-40,-743,-230),V(493,-566,-1),10,3,0xa9b3b7,0xc3c9cb);RoundBox(M,V(-40,-194,-230),V(493,743,-1),10,3,0xa9b3b7,0xc3c9cb);Face(M,V(-34,-570,SlipZ(-34)),V(493,-570,SlipZ(493)),V(493,-190,SlipZ(493)),V(-34,-190,SlipZ(-34)),0xb9c0c2,0x8b9da5,0x8b9da5,0xb9c0c2);}
    if(S.Stage==0){S.Bulk+=V(-400,-600,0);S.Bulk+=V(-120,0,60);return;}
    Ground0(S,-493,-31,-743,743,-20,1,0xc4cbcd,ESurf::Concrete,116);Ground0(S,-33,492,-743,-567,-20,1,0xc4cbcd,ESurf::Concrete,116);Ground0(S,-33,492,-193,743,-20,1,0xc4cbcd,ESurf::Concrete,116);
    const double X0=-468,X1=-96,A=-690,B=96,H=N==1?250:N==2?290:330;S.Reach(H);{FMass Q(V(X0,A,6),V(X1,B,H),S.Style==0?EWall::Sheet:L.Skin,S.Style==0?C(0xe4eaed):L.Wall,L.Frame);Q.Band=S.Style==0?34:0;Q.BandPaint=Tint;
    Q.Holes[Front].Add({0,0,96,124,EHole::GlassDoor});for(int I=0;I<4;++I)Q.Holes[Front].Add({-610+I*140.,H*.42,92,H*.24});Q.Holes[Back].Add({Cy,0,340,H-54,EHole::Open});for(double X:{X0+96,X1-96}){Q.Holes[Left].Add({X,H*.42,104,H*.24});Q.Holes[Right].Add({X,H*.42,104,H*.24});}Raise(S,Q);}Sawtooth(S,V(X0,A,H),V(X1,B,H),3,64,S.Style==0?C(0x9fb9c4):L.Rim==White?C(0x9fb9c4):L.Rim,White);
    const double Oa=290,Ob=640;const int Floors=N>2?2:1;for(int I=0;I<Floors;++I){FMass O(V(-468,Oa,6+I*116),V(-290,Ob,6+(I+1)*116+(I==Floors-1?8:0)),I?L.Skin2:L.Skin,I?L.Wall2==Teal?C(0xd9efe9):L.Wall2:L.Wall,L.Frame);for(int J=0;J<3;++J)O.Holes[Front].Add({Oa+(J+.5)*(Ob-Oa)/3,J==1&&!I?0.:34.,70,J==1&&!I?98.:56.,J==1&&!I?EHole::Door:EHole::Window});O.Holes[Back].Add({(Oa+Ob)*.5,30,220,64,EHole::Slide});for(int D:{Left,Right})O.Holes[D].Add({-380,34,80,56});if(!S.Done()&&I)break;Raise(S,O);}Parapet(S,V(-468,Oa,0),V(-290,Ob,6+Floors*116+8),9,L.Wall,Tint,0xcdd4d5);
    if(!S.Done())return;
    // Door leaf slid aside, warm light and the next piece of a hull inside.
    {const FSkin Dim(M,ESurf::Glow);Face(M,V(X1-190,Cy+168,7),V(X1-190,Cy-168,7),V(X1-190,Cy-168,H-50),V(X1-190,Cy+168,H-50),0xa8a294,0xa8a294,0x6d6f72,0x6d6f72);for(double E:{-1.,1.}){const V P0(X1-14,Cy+E*170,7),P1(X1-190,Cy+E*170,7),D(0,0,H-58);if(E<0)Face(M,P1,P0,P0+D,P1+D,0x8d8a80);else Face(M,P0,P1,P1+D,P0+D,0x8d8a80);}Face(M,V(X1-190,Cy-170,7),V(X1-12,Cy-170,7),V(X1-12,Cy+170,7),V(X1-190,Cy+170,7),0x9aa1a3);}
    {const FSkin Metal0(M,ESurf::Ribbed,0,V::UpVector);Soft(M,V(X1+10,Cy+(B-170-Cy<350?300:320),(H-60)*.5+8),{9,300,H-62},Tint,FRotator::ZeroRotator,2);const FSkin Rail(M,ESurf::Plastic);Soft(M,V(X1+10,Cy+130,H-46),{12,640,10},Ink,FRotator::ZeroRotator,2);}
    {const FSpot Block(M,V(X1-110,Cy,8));const FSkin Raw(M,ESurf::Plastic);for(int I=0;I<4;++I){const double X=-54+I*36;Pipe(M,{V(X,-104,120),V(X,-96,44),V(X,-50,14),V(X,0,6),V(X,50,14),V(X,96,44),V(X,104,120)},5,0xc4674b,5);}for(double E:{-1.,1.})Soft(M,V(0,E*102,86),{122,6,60},0xc4674b,FRotator::ZeroRotator,2);}
    // Slipway: keel blocks and rails, the hull, trestles.
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.})Rod(M,V(-90,Cy+E*88,4),V(-30,Cy+E*88,4),4,Steel,4);for(double E:{-1.,1.})Rod(M,V(-30,Cy+E*88,SlipZ(-30)+4),V(490,Cy+E*88,SlipZ(490)+4),4,Steel,4);}
    {
        const double Lh=N==1?390:N==2?450:500,Wh=N==1?150:N==2?184:206;const FSpot Slip(M,V(222,Cy,SlipZ(222)+74),FRotator(-FMath::RadiansToDegrees(FMath::Atan2(112.,520.)),0,0));{const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<6;++I)Soft(M,V(-190+I*76,0,-48),{22,86,26},0xa8794c,FRotator::ZeroRotator,2);}
        const double Q0=Lh/500,Wd=Wh*.5;const Fleet::FRib R[]={{-248*Q0,4,2,92,-6},{-216*Q0,Wd*.42,Wd*.2,88,-22},{-160*Q0,Wd*.8,Wd*.5,82,-32},{-80*Q0,Wd,Wd*.86,76,-34},{40*Q0,Wd,Wd*.92,74,-34},{160*Q0,Wd*.96,Wd*.86,74,-30},{232*Q0,Wd*.88,Wd*.72,76,-20}};
        const C Low0=0xb8483c,High=N==1?C(0xc4674b):N==2?C(0xd8dfe2):C(White);Fleet::Hull(M,N==1?MakeArrayView(R+2,5):MakeArrayView(R),Low0,N==1?C(0xc4674b):Tint,High,26,N==1?C(0x9a5a48):C(0xb9c3c7),12);const FSkin Shell(M,ESurf::Plastic);
        if(N==1){for(int I=0;I<4;++I){const double X=-176*Q0-I*17,T=1-I*.22;Pipe(M,{V(X,-Wd*.8*T,82+I*2),V(X,-Wd*.62*T,24),V(X,0,-28+I*5),V(X,Wd*.62*T,24),V(X,Wd*.8*T,82+I*2)},4,0xc4674b,5);}for(int I=0;I<3;++I)Soft(M,V(-20+I*70,0,66),{8,Wh-22,10},0xc4674b,FRotator::ZeroRotator,2);}
        if(N>1){RoundBox(M,V(40*Q0,-Wd*.62,72),V(180*Q0,Wd*.62,N==2?136:142),10,4,N==2?C(0xc8d1d5):C(White),White,3);if(N>2){RoundBox(M,V(28*Q0,-Wd*.7,142),V(150*Q0,Wd*.7,196),10,4,White,White,3);RoundBox(M,V(18*Q0,-Wd*.76,194),V(160*Q0,Wd*.76,203),12,3,Tint,White,3);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(28*Q0,-Wd*.7,160),V(150*Q0,Wd*.7,186),10,1.4,1,Pane,Pane);}Rod(M,V(90,0,200),V(96,0,286),3.4,White,6);RoundBox(M,V(166*Q0,-26,140),V(204*Q0,26,214),8,4,Tint,Ink,3);}else for(int I=0;I<3;++I)Rod(M,V(60+I*50,0,136),V(60+I*50,0,170),2.4,Steel,4);}
    }
    // Tube scaffold along both sides of the slip.
    for(double E:{-1.,1.}){const double Yy=Cy+E*(N==1?112:132);const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<5;++I){const double X=60+I*88;for(double Q:{0.,30.})Rod(M,V(X,Yy+E*Q,SlipZ(X)),V(X,Yy+E*Q,96),2.6,Alu,4);Rod(M,V(X,Yy,60),V(X,Yy+E*30,60),2,Alu,3);}for(double Z:{60.,94.})Rod(M,V(60,Yy+E*30,Z),V(412,Yy+E*30,Z),2.2,Yellow,4);const FSkin Wood0(M,ESurf::Wood);Soft(M,V(236,Yy+E*15,58),{372,28,4},0xc99a5f,FRotator::ZeroRotator,1.2);}
    // Yard: plates, sections, crane rails, a boat ready to leave.
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-640.,-124.})Soft(M,V(230,E,2.4),{520,9,4},Steel,FRotator::ZeroRotator,1);Soft(M,V(484,-655,2),{12,170,3},Yellow,FRotator::ZeroRotator,.8);Soft(M,V(484,274,2),{12,930,3},Yellow,FRotator::ZeroRotator,.8);for(int I=0;I<5;++I)Soft(M,V(60,330+I*3,8+I*7),{190,110,5},I%2?0x8f9aa2:0xa8583f,FRotator(0,I*2-4,0),1);for(int I=0;I<6;++I)Rod(M,V(-120,250+I%3*22-(I/3)*-11,14+I/3*19),V(110,250+I%3*22-(I/3)*-11,14+I/3*19),9,I%2?C(Steel):C(Alu),8);}
    {const FSpot Prop0(M,V(-210,210,2),20);const FSkin Brass(M,ESurf::Metal);Pallet(M,V(0,0,0),0);for(int I=0;I<4;++I){const FSpot Blade0(M,V(0,0,44),FRotator(0,I*90.,0));Soft(M,V(30,0,0),{52,26,6},0xd9a441,FRotator(0,0,28),3);}Lathe(M,V(0,0,24),{{13,0,0xd9a441},{15,20,0xd9a441},{9,40,0xd9a441},{0,44,0xd9a441}},10);}
    for(int I=0;I<3;++I)Harbour::Mooring(M,V(464,-60+I*330,2));for(int I=0;I<4;++I)Harbour::Fender(M,V(494-14,60+I*200,-66),52);PatrolBoat(M,V(300,620,54),FRotator(0,180,0),.92);{const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<3;++I)Soft(M,V(210+I*92,620,16),{20,70,30},0xa8794c,FRotator::ZeroRotator,2);}
    Forklift(M,V(-150,420,2),200,Yellow);PalletStack(M,V(-60,560,2),10,2,2,S.Seed);PalletStack(M,V(-60,660,2),-6,3,0,S.Seed+2);for(int I=0;I<4;++I)GasBottle(M,V(-250,170+I*20-60,2),I%2?C(Coral):C(0x5fa7b8));Car(M,V(-390,200,2),90,Dye(S.Seed));
    const FFace Fr=SideOf(V(X0,A,6),V(X1,B,H),Front);{const double Size=N==1?1.1:1.3;Plinth(S,V(X0+34,-180,H+60),50,120*Size,Tint);{const FSkin Metal0(M,ESurf::Metal);for(double E:{-1.,1.})Rod(M,V(X0+34,-180+E*40,H),V(X0+34,-180+E*40,H+62),4,Steel,5);}GiantAnchor(M,V(X0+34,-180,H+74),Size,0,Tint==Azure?C(Coral):C(White));}Canopy(S,V(X0-22,-66,136),V(X0+4,66,145),Tint,White,8,LampWarm);(void)Fr;
    Fence0(M,V(-486,130,2),V(-486,270,2),70);Fence0(M,V(-486,660,2),V(-486,736,2),70);Fence0(M,V(-486,736,2),V(470,736,2),70);Fence0(M,V(-486,-736,2),V(470,-736,2),70);MastLight(S,V(-60,150,2),210,440,1.3);MastLight(S,V(440,-690,2),60,440,1.2);RoofGear(S,V(-456,Oa+14,6+Floors*116),V(-302,Ob-14,6+Floors*116),4,2);S.Lamp(V(X1-60,Cy,150),0xffd9a0,1.5);S.Lamp(V(-520,0,110),LampWarm,1.1);S.Vent(V(-300,-560,H+66),Steam,1);
}
static void PortalCrane(Batch& M,double X,double Trolley,double Drop,bool Load)
{
    // Straddles the slip on rails at Y -640 and -124.
    constexpr double A=-640,B=-124,H=430;const FSkin Shell(M,ESurf::Plastic);for(double E:{A,B})for(double Q:{-1.,1.}){Soft(M,V(X+Q*74,E,14),{46,18,20},Ink,FRotator::ZeroRotator,3);Rod(M,V(X+Q*74,E,20),V(X+Q*22,E,H),9,Yellow,7);}for(double E:{A,B})Rod(M,V(X-58,E,110),V(X+58,E,110),6,Yellow,6);
    for(double Q:{-1.,1.})Soft(M,V(X+Q*22,(A+B)*.5,H+12),{14,B-A+60,30},Yellow,FRotator::ZeroRotator,3);for(int I=0;I<6;++I)Soft(M,V(X,A+20+I*(B-A-40)/5,H+12),{40,10,16},Yellow,FRotator::ZeroRotator,2);RoundBox(M,V(X+34,B-70,H-50),V(X+80,B-24,H+4),6,3,White,White);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(X+34,B-70,H-40),V(X+80,B-24,H-16),6,1,1,Pane,Pane);}
    Soft(M,V(X,Trolley,H+34),{62,54,20},Coral,FRotator::ZeroRotator,4);const double Zh=H-40-Drop;Rod(M,V(X,Trolley,H+24),V(X,Trolley,Zh+14),1.6,Ink,4);Soft(M,V(X,Trolley,Zh+8),{18,18,22},Yellow,FRotator::ZeroRotator,5);if(Load){for(double E:{-1.,1.})Rod(M,V(X,Trolley,Zh),V(X,Trolley+E*46,Zh-40),1.2,Ink,3);Soft(M,V(X,Trolley,Zh-52),{70,116,22},0xc4674b,FRotator::ZeroRotator,3);}
    const FSkin Shine(M,ESurf::Glow);Spark(M,V(X,B+24,H+36),6,0xff5b4a);Spark(M,V(X,A-24,H+36),6,0xff5b4a);
}

// ---------------------------------------------------------------- along the shore

// Which way the water lies, as a side of the lot.
static int Seaward(const FSite& S){int Best=Front;double Low=1e9;const P Way[4]={P(-1,0),P(1,0),P(0,-1),P(0,1)};for(int I=0;I<4;++I){const double Z=S.Lift(Way[I].X*420,Way[I].Y*420)+(I==Front?-1:0);if(Z<Low){Low=Z;Best=I;}}return Best;}
void CoastGuard(FSite& S)
{
    // White and navy, a watch room on top, radar on a mast, one of the boats on its ramp.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10;const C Mark=S.Style==1?L.Wall:S.Style==3?C(Panel):S.Style==4?C(Clinker):C(Navy0);
    Pavement(S,-243,243,-243,243,0xd9dfe1,0xc3ccd0,2,54);const double X0=16,X1=214,A=FMath::Min(-Y*26,-Y*222),B=FMath::Max(-Y*26,-Y*222),H=140,Up=N>1?118:0;S.Reach(H+Up);S.Trace=0xbfe0ff;
    Footing(S,V(X0,-222,F),V(X1,222,F),5);{FMass Q(V(X0,A,F),V(X1,B,H),S.Style>1?L.Skin:EWall::Render,S.Style>1?L.Wall:C(White),Ink);Q.Band=34;Q.BandPaint=Mark;Q.Holes[Front].Add({-Y*78,0,74,106,EHole::GlassDoor});Q.Holes[Front].Add({-Y*168,44,72,56});for(int D:{Left,Right})for(double X:{X0+56,X1-54})Q.Holes[D].Add({X,44,62,54});for(double T:{.28,.72})Q.Holes[Back].Add({FMath::Lerp(A,B,T),44,62,52});Raise(S,Q);}
    // Boat house beside it.
    {const double A1=FMath::Min(Y*-26,Y*222),B1=FMath::Max(Y*-26,Y*222);FMass Q(V(X0+34,A1,F),V(X1,B1,H+16),EWall::Render,Mark,Ink);Q.Holes[Front].Add({Y*112,0,150,126,EHole::Shutter,White});Q.Holes[Y>0?Right:Left].Add({X0+122,56,90,46});Q.Holes[Back].Add({Y*110,50,110,50});Raise(S,Q);Parapet(S,V(X0+34,A1,0),V(X1,B1,H+16),10,Mark,White,0xcdd4d5);}
    if(N>1&&(S.Done()||S.Grow>.5)){Storey(S,V(X0+20,A+8,H),V(X1-10,B-8,H+Up),EWall::Render,White,EHole::Slide,2,26,72);Parapet(S,V(X0+20,A+8,0),V(X1-10,B-8,H+Up),10,White,Mark,0xcdd4d5);}Parapet(S,V(X0,A,0),V(X1,B,H),N>1?5:10,White,Mark,0xcdd4d5);
    if(!S.Done())return;
    const double Top=H+Up;{const V O(X0+92,-Y*124,Top-8);const FSkin Shell(M,ESurf::Plastic);
        if(N>2){Lathe(M,O,{{62,0,White},{60,20,White},{74,28,White},{76,34,Mark},{70,38,Mark}},8);{const FSkin Clear(M,ESurf::Glass);Lathe(M,O,{{68,38,Pane},{78,78,Pane}},8);}Lathe(M,O,{{86,78,White},{88,86,White},{80,93,0xdfe5e7},{0,98,0xdfe5e7}},8);}
        const V Q=O+V(N>2?0:40,0,N>2?94:0);const double High=N==1?170:N==2?150:120;for(int I=0;I<3;++I)Rod(M,Q+Rad(I*2.094,N>2?16:26),Q+V(0,0,High*.8),3.4,White,5);Rod(M,Q+V(0,0,High*.7),Q+V(0,0,High+46),3,White,6);for(double Z:{.35,.6})Rod(M,Q+V(-14,0,High*Z),Q+V(14,0,High*Z),2,White,4);Soft(M,Q+V(0,0,High+4),{26,26,8},Mark,FRotator::ZeroRotator,3);if(N>1)M.Oval(Q+V(0,-Y*22,High*.62),V(16,16,17),White,10,7);S.Blink(Q+V(0,0,High+50),5,0xff5b4a,0);}
    const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);LightBox(S,Fr,Fr.Map(-Y*124),N>1?118:114,120,26,Mark==Navy0?C(Navy0):Mark,White,0);{const FSkin Shell(M,ESurf::Glow);for(int I=0;I<3;++I)Pillow(M,Fr,Fr.Map(-Y*124)-50+I*36,Fr.Map(-Y*124)-24+I*36,(N>1?118:114)-5,(N>1?118:114)+5,15.4,16.4,1,I==1?C(Coral):C(White),.05);}
    // Ramp with rails, the boat, a trolley under it.
    {const double Yb=Y*112;const FSkin Slab0(M,ESurf::Concrete);Face(M,S.Floor(-240,Yb-84,6),S.Floor(40,Yb-84,12),S.Floor(40,Yb+84,12),S.Floor(-240,Yb+84,6),0xb9c3c7);const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Rod(M,S.Floor(-238,Yb+E*36,10),S.Floor(44,Yb+E*36,16),4,Steel,5);Soft(M,S.Floor(-100,Yb+E*88,16),{250,8,24},Yellow,FRotator::ZeroRotator,2);}const double Z=S.Lift(-96,Yb);for(double X:{-176.,-30.}){Soft(M,V(X,Yb,Z+30),{14,64,10},Yellow,FRotator::ZeroRotator,2);for(double E:{-1.,1.})Wheel(M,V(X,Yb+E*36,Z+20),10,7);}Craft::PatrolBoat(M,V(-98,Yb,Z+58),FRotator(FMath::RadiansToDegrees(FMath::Atan2(S.Lift(-10,Yb)-S.Lift(-190,Yb),180.)),0,0),.80);}
    {const V Q=S.Floor(-206,-Y*206,4);Flag0(M,Q,236,Mark==Navy0?C(Navy0):Mark);}for(int I=0;I<3;++I){const V Q=S.Floor(-60+I*30,-Y*226,4);const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{0,0,I%2?Yellow:Coral},{13,4,I%2?Yellow:Coral},{16,18,I%2?Yellow:Coral},{10,30,White},{3,34,Ink},{3,42,Ink},{0,43,Ink}},10);}
    RubberRing(M,Fr.At(Fr.Map(-Y*30),76,6),15,5,Coral,White,FRotator(90,0,0));Van(M,S.Floor(-130,-Y*150,5),0,White,Mark,0);{const V Q=S.Floor(-150,-Y*150,5);const FSkin Shine(M,ESurf::Glow);Soft(M,Q+V(-20,0,119),{14,60,8},0x4d8dff,FRotator::ZeroRotator,3);}BenchSeat(M,S.Floor(-8,-Y*30,5),0,White,Mark);
    if(N>1)Railing(M,V(X0+6,A+4,H-2),V(X0+6,B-4,H-2),36,White,3,0xb7dfec);AirCon(M,SideOf(V(X0,A,F),V(X1,B,H),Y>0?Left:Right),100,64);S.Lamp(V(X0-50,-Y*78,100),0xeaf4ff,1.2);S.Lamp(V(-90,Y*112,150),0xeaf4ff,.9);S.Gift(S.Floor(-40,-Y*60,5));
}
static double CableSide(const FSite& S,int Sea0){return Sea0==Left?1:Sea0==Right?-1:S.Side;}
static V CableFan(const FSite& S,double Y,int I){const int N=S.Level;return V(N>1?0:60,-190+(Y>0?230:40)+I*62,(N==1?132:142)-(N>1?6:11));}
void CableLanding(FSite& S)
{
    // A low concrete house without a shop window. The cable as thick as an arm comes out of it and goes over the beach into the sea.
    Batch& M=S.M;const FLook& L=S.Look;const int N=S.Level;const int Sea0=Seaward(S);const double Y=CableSide(S,Sea0);S.Trace=0x9fe6ff;const bool Plain=S.Style==0;constexpr double F=10;constexpr C Wire=0x2b3238;
    YardFloor(S,-243,243,-243,243,0xc9d0d2,ESurf::Concrete);const double X0=-46,X1=196,W=190,H=N==1?132:142,Up=N>1?84:0;S.Reach(H+Up);Footing(S,V(X0,-W,F),V(X1,W,F),6);
    {FMass Q(V(X0,-W,F),V(X1,W,H),Plain?EWall::Concrete:L.Skin,Plain?C(0xc9d0d2):L.Wall,Ink);Q.Holes[Front].Add({Y*112,0,72,104,EHole::Door,Teal});for(int I=0;I<3;++I)Q.Holes[Front].Add({Y*(20-I*66.),66,44,26});for(int D:{Left,Right})Q.Holes[D].Add({X1-60,56,86,34});Q.Holes[Back].Add({0,56,120,34});Raise(S,Q);}Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?7:12,Plain?C(0xd3d9db):L.Wall,Teal,0xc3cacc);
    if(N>1&&(S.Done()||S.Grow>.6)){FMass T(V(X0+60,-W+30,H),V(X1-14,Y>0?60:W-30,H+Up),EWall::Sheet,0x3f4b55,Ink);T.Holes[Front].Add({Y>0?-60.:60.,24,120,34});Raise(S,T);Parapet(S,V(X0+60,-W+30,0),V(X1-14,Y>0?60:W-30,H+Up),8,0x3f4b55,Teal,0xc3cacc);}
    if(!S.Done())return;
    // Vent grilles and fans on the sunny side.
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);for(int I=0;I<(N>1?3:2);++I)Condenser(M,CableFan(S,Y,I),0,.95);if(N<3)for(int I=0;I<2;++I)Dish(M,V(X1-40,Y*(W-40-I*70),H-8),I*30-20,1.1);
    {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<9;++I)Pillow(M,Fr,Fr.Map(Y*-150)-I*Y*0+I*9-36,Fr.Map(Y*-150)+I*9-31,104,104+6+I%3*7,0,1.6,.8,I%2?0x7fdcff:0x9ff0c8,.05);}
    if(N>2)
    {
        // The big dish.
        const V O(X0+120,Y*96,H-8);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,O,{{46,0,Steel},{34,16,White},{26,60,White},{0,62,White}},14);for(double E:{-1.,1.})Soft(M,O+V(8,E*30,76),{30,10,56},White,FRotator::ZeroRotator,3);const FSpot Tip(M,O+V(-6,0,112),FRotator(52,0,0));Lathe(M,V::ZeroVector,{{12,-26,Steel},{40,-14,White},{88,12,White},{112,34,White},{114,37,White},{110,37,0xdfe7ea},{84,17,0xe9eef0},{44,-1,0xf2f5f6},{0,-8,0xf2f5f6}},28);for(int I=0;I<3;++I)Rod(M,Rad(I*2.094,84,18),V(0,0,92),2.2,Steel,4);Lathe(M,V(0,0,84),{{8,0,Coral},{11,8,Coral},{8,18,Coral},{0,20,Coral}},10);
        for(int I=0;I<8;++I)Rod(M,Rad(I*PI/4,24,-12),Rad(I*PI/4,92,12),2.6,0xcfd8dc,3);
    }
    // The cable: out of a shaft at the wall, over rollers, down towards the water.
    {
        const P Way[4]={P(-1,0),P(1,0),P(0,-1),P(0,1)};const P D=Way[Sea0],O(-D.Y,D.X);const P From=Sea0==Front?P(X0-8,-Y*70):Sea0==Back?P(X1+8,-Y*70):P(-120,D.Y*70);const P To=Sea0==Front?P(-240,-Y*70):Sea0==Back?P(240,-Y*70):P(-120,D.Y*240);
        for(int C0=0;C0<(N>1?2:1);++C0)
        {
            const P Off=O*(C0*44.);TArray<V,TInlineAllocator<14>> Path;Path.Add(S.Floor(From.X+Off.X,From.Y+Off.Y,64));for(int I=1;I<=8;++I){const P T=FMath::Lerp(From,To,I/8.)+Off;Path.Add(S.Floor(T.X,T.Y,I<3?64-I*18:13));}const FSkin Black0(M,ESurf::Plastic);Pipe(M,Path,10,Wire,9);for(int I=1;I<=8;++I)Pipe(M,{Path[I]-(Path[I]-Path[I-1]).GetSafeNormal()*4,Path[I]},11.6,I%2?C(Yellow):Wire,9);
            Soft(M,Path[0]+V(D.X*-2,D.Y*-2,0),{Sea0<2?14.:46.,Sea0<2?46.:14.,46},Steel,FRotator::ZeroRotator,3);
            for(int I=0;I<2;++I){const P T=FMath::Lerp(From,To,.45+I*.4)+Off;const V B0=S.Floor(T.X,T.Y,3);Soft(M,B0,{Sea0<2?26.:52.,Sea0<2?52.:26.,8},Concrete,FRotator::ZeroRotator,2);for(double E:{-1.,1.})Rod(M,B0+V(O.X*E*17,O.Y*E*17,0),B0+V(O.X*E*17,O.Y*E*17,24),4,Yellow,6);}
        }
    }
    // Spare drum of cable, bollards, a warning board, a car.
    {const V Q=S.Floor(-150,Y*(Sea0>1?150:178),4);const FSkin Wood0(M,ESurf::Wood);for(double E:{-1.,1.})Rod(M,Q+V(0,E*28-3,52),Q+V(0,E*28+3,52),52,0xd9ab78,18);const FSkin Black0(M,ESurf::Plastic);Rod(M,Q+V(0,-25,52),Q+V(0,25,52),38,Wire,18);for(int I=0;I<5;++I)Rod(M,Q+V(0,-22+I*10,52),Q+V(0,-17+I*10,52),39.4,I%2?C(Wire):C(0x3b454c),18);for(double E:{-1.,1.})Soft(M,Q+V(E*34,0,8),{16,70,14},0xa8794c,FRotator::ZeroRotator,2);}
    ABoard(M,S.Floor(-214,Y*60,4),0,Yellow,9);if(Sea0!=Left&&Sea0!=Right)Bollard(M,S.Floor(-226,Y*10,4));Planter(M,S.Floor(-70,Y*170,4),{60,26,28},90,White,Reeds,S.Seed);DoorLamp(S,Fr,Fr.Map(Y*112),126);S.Lamp(V(X0-50,Y*112,100),LampWarm,1.1);S.Lamp(V(X0-60,-Y*70,90),0x9fe0ff,.7);S.Gift(S.Floor(-90,Y*110,4));
}

// ---------------------------------------------------------------- rockets

void RocketSite(FSite& S)
{
    // Launch table over a flame trench, service tower, four lightning masts, cold tanks, a bunker at the gate, later a tall hall.
    using namespace Craft;Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;S.Trace=0;const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Teal):S.Style==4?C(Clinker):C(Coral);
    Ground0(S,PadX-330,PadX+330,-330,330,-46,6,0xc4cbcd,ESurf::Concrete,110);Ground0(S,-985,PadX-326,-330,-170,-46,4,Tarmac,ESurf::Asphalt,118);Ground0(S,-985,-520,-560,40,-46,3,0xcfd5d6,ESurf::Concrete,96);
    // Bunker: thick walls, a slit of glass, turf on the roof.
    const double X0=-900,X1=-640,A=-470,B=N==1?-60:0,H=N>1?138:126;S.Reach(H);FMass Q(V(X0,A,6),V(X1,B,H),S.Style==0?EWall::Concrete:L.Skin,S.Style==0?C(0xd5dbdd):L.Wall,Ink);Q.Holes[Front].Add({-250,0,90,106,EHole::GlassDoor});Q.Holes[Front].Add({-390,46,92,52});Q.Holes[Front].Add({FMath::Lerp(-190.,B,.52),46,96,52});Q.Holes[Back].Add({(A+B)*.5,60,(B-A)*.76,34,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,54,110,40});Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,H),10,S.Style==0?C(0xe0e5e6):L.Wall,Tint,0x7fae5a);
    if(!S.Done()){S.Bulk=FBox(V(X0,A,6),V(X1,B,H));const FSkin Raw(M,ESurf::Concrete);if(S.Stage>0)RoundBox(M,V(PadX-170,-170,4),V(PadX+170,170,FMath::Lerp(8.,PadZ,S.Grow)),14,4,0xb9c0c2,0xc6ccce);if(S.Stage>1)for(double E:{-1.,1.})for(double T:{-1.,1.})Rod(M,V(PadX+T*52,Y*250+E*52,4),V(PadX+T*52,Y*250+E*52,420),9,Steel,6);return;}
    // Table with four arms over the trench, and the ramp that leads the flames out to the back.
    {
        const FSkin Slab0(M,ESurf::Concrete);for(double E:{-1.,1.})RoundBox(M,V(PadX-170,E>0?66:-190,4),V(PadX+170,E>0?190:-66,PadZ),12,4,0xb9c0c2,0xd5dbdd);RoundBox(M,V(PadX-190,-70,4),V(PadX-96,70,PadZ),8,3,0xb9c0c2,0xd5dbdd);Face(M,V(PadX-96,66,PadZ-4),V(PadX-96,-66,PadZ-4),V(PadX+60,-66,8),V(PadX+60,66,8),0x5a5f63,0x5a5f63,0x3d4247,0x3d4247);Stripe(M,PadX+56,PadX+322,-66,66,7.4,0x4a4f54);
        for(double E:{-1.,1.}){Soft(M,V(PadX+250,E*72,24),{150,14,40},0xb9c0c2,FRotator::ZeroRotator,3);}const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Soft(M,V(PadX,E*58,PadZ-2),{170,40,16},Steel,FRotator::ZeroRotator,3);Soft(M,V(PadX+E*62,0,PadZ-2),{32,150,16},Steel,FRotator::ZeroRotator,3);}for(int I=0;I<4;++I){const V D=Rad(I*PI*.5+PI*.25);Soft(M,V(PadX,0,PadZ+14)+D*62,{16,16,30},Yellow,FRotator(0,45,0),3);}
        {const FSkin Line(M,ESurf::Asphalt);for(int I=0;I<20;++I){const double T=-180+I*18.;for(double E:{-1.,1.})Face(M,V(PadX+T,E*186-3,PadZ+.8),V(PadX+T+9,E*186-3,PadZ+.8),V(PadX+T+9,E*186+3,PadZ+.8),V(PadX+T,E*186+3,PadZ+.8),Yellow);}TArray<V,TInlineAllocator<34>> Ring;for(int I=0;I<=32;++I)Ring.Add(V(PadX,0,7.4)+Rad(I*PI/16,296));Pipe(M,Ring,3,Yellow,4);}
    }
    // Service tower with arms to the rocket.
    const double Ty=Y*236,Th=N==1?1010:N==2?1090:1160;
    {
        const FSkin Metal0(M,ESurf::Plastic);const int Bays=N==1?9:N==2?10:11;const double Bay0=Th/Bays;constexpr double R=56;for(int I=0;I<4;++I){const double Sx=I<2?-1:1,Sy=I%3?1:-1;Rod(M,V(PadX+Sx*R,Ty+Sy*R,4),V(PadX+Sx*R,Ty+Sy*R,Th),7,White,6);}
        for(int I=0;I<Bays;++I){const double Z=4+I*Bay0,Zn=Z+Bay0;const C K=I%2?C(Tint):C(White);for(int E=0;E<4;++E){auto C0=[&](int J){J&=3;return P(J<2?-R:R,J%3?R:-R);};const P Pa=C0(E),Pb=C0(E+1);Rod(M,V(PadX+Pa.X,Ty+Pa.Y,Zn),V(PadX+Pb.X,Ty+Pb.Y,Zn),5,K,5);Rod(M,V(PadX+(I%2?Pa.X:Pb.X),Ty+(I%2?Pa.Y:Pb.Y),Z),V(PadX+(I%2?Pb.X:Pa.X),Ty+(I%2?Pb.Y:Pa.Y),Zn),3,White,4);}if(I%2)Soft(M,V(PadX,Ty,Zn),{118,118,5},Alu,FRotator::ZeroRotator,1.6);}
        RoundBox(M,V(PadX-26,Ty-26,8),V(PadX+26,Ty+26,Th+44),5,3,0xdfe5e7,White);for(int I=0;I<(N==1?2:3);++I){const double Z=PadZ+330+I*230;const double E0=Ty-Y*60,E1=Y*78;Soft(M,V(PadX+(I%2?24:-24),(E0+E1)*.5,Z),{26,FMath::Abs(E0-E1),20},I%2?Tint:C(White),FRotator::ZeroRotator,4);for(double T:{-9.,9.})Rod(M,V(PadX+(I%2?24:-24)+T,E0,Z+34),V(PadX+(I%2?24:-24)+T,E1,Z+34),2,Yellow,4);Pipe(M,{V(PadX,E0,Z-30),V(PadX,(E0+E1)*.5,Z-62),V(PadX,Y*66,Z-40)},4,Ink,6);}
        {const V Cab(PadX+20,Ty,Th+40);Rod(M,Cab,Cab+V(0,0,86),6,White,6);const V Tip=Cab+V(-20,-Y*210,72);Rod(M,Cab+V(0,Y*70,66),Tip,6,Yellow,5);Rod(M,Cab+V(0,0,84),Tip,1.6,Ink,3);Rod(M,Tip,Tip-V(0,0,60),1.6,Ink,3);Soft(M,Cab+V(0,Y*66,52),{30,40,30},Concrete,FRotator::ZeroRotator,3);}for(int I=0;I<5;++I)S.Lamp(V(PadX-70,Ty-Y*50,200+I*190),0xfff0d0,.9);{const FSkin Shine(M,ESurf::Glow);for(int I=1;I<Bays;I+=2)for(double E:{-1.,1.})Soft(M,V(PadX+E*58,Ty,I*Bay0+90),{5,30,6},0xfff2d4,FRotator::ZeroRotator,1.4);}S.Blink(V(PadX+20,Ty,Th+132),7,0xff5b4a,0);
    }
    // Lightning masts with a wire round the pad.
    {TArray<V,TInlineAllocator<6>> Tops;for(int I=0;I<(N==1?3:4);++I){const double An=I*2*PI/(N==1?3:4)+PI*.25+(N==1?.5:0);const V O=V(PadX,0,4)+Rad(An,N==1?300:310);const double High=1180+N*30;const FSkin Metal0(M,ESurf::Plastic);Lathe(M,O,{{26,0,Concrete},{24,18,Concrete},{12,20,White},{9,High*.4,White},{9,High*.4,Coral},{8,High*.52,Coral},{8,High*.52,White},{4,High*.96,White},{1.4,High,White},{0,High,White}},10);Tops.Add(O+V(0,0,High*.95));S.Blink(O+V(0,0,High+6),6,0xff5b4a,I*.25);}const FSkin Wire0(M,ESurf::Plastic);for(int I=0;I<Tops.Num();++I)Cord(M,Tops[I],Tops[(I+1)%Tops.Num()],46,1.6,Steel,6);}
    // Cold tanks: balls on legs, a lying tank, pipes to the pad.
    for(int I=0;I<(N==1?1:2);++I){const V O(-60+I*300,-Y*(690-I*0),4);const double R=N==3?108:94;{const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,O-V(R+34,R+34,40),O+V(R+34,R+34,6),10,3,0xb9c0c2,0xd0d6d8);}const FSkin Metal0(M,ESurf::Plastic);for(int J=0;J<8;++J){const V D=Rad(J*PI/4,R*.92);Rod(M,O+D+V(0,0,4),O+D+V(0,0,R*1.1),6,Alu,6);}M.Oval(O+V(0,0,R*1.35),V(R),0xf6f8f9,22,14);Lathe(M,O+V(0,0,R*1.35),{{R+1.4,-7,I?C(Azure):Tint},{R+1.4,7,I?C(Azure):Tint}},22);Lathe(M,O+V(0,0,R*2.32),{{16,0,Steel},{16,12,Alu},{0,16,Alu}},9);Stairs(M,O+V(R+110,0,4),O+V(R*.62,0,R*2.1),30,Alu,Yellow);Pipe(M,{O+V(0,Y*R*.5,R*.5),O+V(0,Y*(R+60),24),V(O.X,-Y*350,20),V(PadX-60,-Y*200,20),V(PadX-60,-Y*96,PadZ+4)},8,White,7);S.Vent(O+V(0,0,R*2.5),Steam,.9);}
    Tank(M,V(-420,-Y*600,62),V(-420,-Y*820,62),46,White,Tint);if(N>1)Tank(M,V(-300,-Y*600,62),V(-300,-Y*820,62),46,White,Azure);
    if(N>1)
    {
        // Assembly hall, a tall door with a stripe, a rocket stage on its wagon.
        const double Ha=FMath::Min(Y*480,Y*900),Hb=FMath::Max(Y*480,Y*900),Hh=N==2?360:470;FMass T(V(-560,Ha,6),V(-120,Hb,Hh),EWall::Sheet,White,Ink);T.Band=30;T.BandPaint=Tint;T.Holes[Back].Add({(Ha+Hb)*.5,0,220,Hh-70,EHole::Shutter,0xc9d2d6});for(int I=0;I<3;++I)T.Holes[Front].Add({FMath::Lerp(Ha,Hb,(I+.5)/3),Hh*.62,90,50});for(int D:{Left,Right})T.Holes[D].Add({-340,Hh*.62,220,44});Raise(S,T);Parapet(S,V(-560,Ha,0),V(-120,Hb,Hh),14,White,Tint,0xcdd4d5);RoofGear(S,V(-540,Ha+20,Hh-14),V(-140,Hb-20,Hh-14),5,4);const FFace Fr=SideOf(V(-560,Ha,6),V(-120,Hb,Hh),Front);{const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<3;++I)Pillow(M,Fr,60+I*0.,360-I*90,Hh*.30+I*34,Hh*.30+22+I*34,0,3,2,I==1?C(Azure):Tint,.05);}
        Ground0(S,-130,PadX-40,(Ha+Hb)*.5-90,(Ha+Hb)*.5+90,-46,4,Tarmac,ESurf::Asphalt,120);{const double E=(Ha+Hb)*.5;for(double X:{-40.,40.,120.})for(double Q0:{-1.,1.})Wheel(M,V(X,E+Q0*40,18),18,16);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(40,E,42),{270,86,16},Yellow,FRotator::ZeroRotator,3);const FSpot Lie(M,V(-90,E,100),FRotator(-90,0,0));Lathe(M,V::ZeroVector,{{16,0,Ink},{42,16,Steel},{44,20,White},{44,130,White},{44,130,Tint},{44,150,Tint},{44,150,White},{44,250,White},{36,262,Ink},{0,264,Ink}},18);}S.Lamp(V(-60,(Ha+Hb)*.5,220),0xfff0d0,1.2);
    }
    if(N>2){const V O(620,-Y*640,4);const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<6;++I)Rod(M,O+Rad(I*PI/3,78),O+Rad(I*PI/3,52,330),6,White,6);for(int J=1;J<4;++J){TArray<V,TInlineAllocator<8>> R0;for(int I=0;I<=6;++I)R0.Add(O+Rad(I*PI/3,78-J*7.,J*92.));Pipe(M,R0,3,White,4);}Lathe(M,O+V(0,0,320),{{20,-20,White},{92,24,White},{100,60,White},{100,60,Tint},{100,84,Tint},{100,84,White},{96,120,White},{60,152,White},{0,164,White}},22);Rod(M,O+V(0,0,4),O+V(0,0,310),14,White,8);}
    // Gate, antennas, cars, fence, grass left as it is.
    Dish(M,V(-700,A+70,H-8),150,1.7);if(N>1)Dish(M,V(-700,A+180,H-8),190,1.4);{const V Q0(-860,B-40,H-8);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q0,Q0+V(0,0,150),3,White,6);for(double Z:{80.,110.,140.})Rod(M,Q0+V(0,-22,Z),Q0+V(0,22,Z),1.8,White,4);}{const FFace Fr=SideOf(V(X0,A,6),V(X1,B,H),Front);LightBox(S,Fr,Fr.Map(-250),H-22,130,22,Tint,White,20);}
    {const FSkin Clock0(M,ESurf::Plastic);const V O(-930,60,4);Soft(M,O+V(0,0,40),{14,110,8},Steel);for(double E:{-1.,1.})Rod(M,O+V(0,E*44,0),O+V(0,E*44,44),5,Steel,6);RoundBox(M,O+V(-9,-92,44),O+V(9,92,112),5,3,Ink,Ink);const FSkin Shine(M,ESurf::Glow);for(int I=0;I<4;++I)Digit(M,O+V(-10,-58+I*36+(I>1?8:0),78),V(0,1,0),V(0,0,1),40,I==0?0:I==1?0:I==2?1+S.Seed%5:S.Seed/7%10,0xffb52e);}
    for(int I=0;I<3;++I)if(I!=1||N>1)Car(M,V(-950,-540+I*0.-0,4)*V(1,1,1)+V(I*110.,-70,0),90,Dye(S.Seed+I*2));RoadGate(M,V(-975,-168,4),-1,140,true);for(int I=0;I<3;++I)Flag0(M,V(-970,-Y*0+90+I*52+100,2),250,I==1?C(White):Tint);
    for(double E:{-1.,1.}){Fence0(M,V(-985,E*985,2),V(985,E*985,2),72);}Fence0(M,V(985,-985,2),V(985,985,2),72);Fence0(M,V(-985,-985,2),V(-985,-620,2),72);Fence0(M,V(-985,360,2),V(-985,985,2),72);
    for(double E:{-1.,1.})MastLight(S,V(PadX-430,E*430,2),180-E*30,520,1.5);MastLight(S,V(PadX+470,-Y*400,2),0,520,1.3);for(int I=0;I<10;++I){const V Q0(420+Noise(I,1,S.Seed)*500,-900+Noise(I,2,S.Seed)*1800,0);if(FMath::Abs(Q0.Y)<360&&Q0.X<520)continue;if((Q0-V(620,-Y*640,0)).Size2D()<190)continue;Plant(M,Q0,1.4+Noise(I,3,S.Seed)*1.4,Shrub,S.Seed+I);}
    S.Lamp(V(X0-60,-250,110),LampWarm,1.2);S.Lamp(V(PadX-110,0,PadZ+160),0xeaf4ff,1.4);S.Gift(V(-600,-60,4));
}

// ---------------------------------------------------------------- petrol

void FuelStop(FSite& S)
{
    // Flat canopy with a band of light, two pumps, a small shop at the back, a price board with bars.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;static constexpr C Brands[]={0xe8432f,0x1fa66a,0x2f74d8};const C Tint=Brands[S.Brand(3)],Second=S.Brand(3)==1?C(Yellow):C(White);S.Trace=Tint;
    YardFloor(S,-243,243,-243,243,0x5a6269,ESurf::Asphalt);const double X0=74,X1=214,W=N==1?150:N==2?186:210,F=8,H=134,Up=N>2?112:0;S.Reach(H+Up);Footing(S,V(X0,-W,F),V(X1,W,F),6);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({-Y*(W-110),0,176,108,EHole::Store,0,-Y*(W-110)});Q.Holes[Front].Add({Y*(W-56),0,N==1?66.:88.,102,N==1?EHole::Door:EHole::Shutter,Tint});for(int D:{Left,Right})Q.Holes[D].Add({X1-60,48,72,50});Q.Holes[Back].Add({0,52,110,44});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),N>2?6:12,L.Wall,Tint,0xcdd4d5);if(N>2){Storey(S,V(X0+34,-W+10,H),V(X1,W-10,H+Up),L.Skin2,L.Wall2,EHole::Window,4,34,60);Parapet(S,V(X0+34,-W+10,0),V(X1,W-10,H+Up),10,L.Wall2,L.Rim,0xcdd4d5);}
    if(!S.Done())return;
    const V In(X0+10,FMath::Min(-Y*(W-24),-Y*(W-194)),F+1),Out(X0+104,FMath::Max(-Y*(W-24),-Y*(W-194)),F+104);Room(S,In,Out,0xf6f4ee,0xd9dedc,[&]{ChillerWall(M,InnerWall(In,Out,Back),6,96,4,92,S.Seed);Gondola(M,V(X0+44,(In.Y+Out.Y)*.5+Y*20,F+1),0,80,3,S.Seed);Counter(M,V(X0+22,FMath::Min(-Y*(W-190),-Y*(W-150)),F+1),V(X0+70,FMath::Max(-Y*(W-190),-Y*(W-150)),F+54),Tint,White);});
    // Canopy on two columns, light all round its edge.
    const double Cx0=-206,Cx1=N>2?70:50,Cw=N==1?160:N==2?196:226,Cz=N==1?196:206;Canopy(M,V(Cx0,-Cw,Cz),V(Cx1,Cw,Cz+27),18,White,White);
    {const FSkin Shine(M,ESurf::Glow);Loop(M,V(Cx0,-Cw,Cz+5),V(Cx1,Cw,Cz+17),18,2,1,Tint,Tint);Loop(M,V(Cx0,-Cw,Cz+17),V(Cx1,Cw,Cz+21),18,2,1,Second==White?C(0xfff6e4):Second,Second);}
    const double Mid=(Cx0+Cx1)*.5;for(double E:{-1.,1.}){const FSkin Shell(M,ESurf::Plastic);RoundBox(M,S.Floor(Mid,E*Cw*.52,0)-V(12,12,0),V(Mid+12,E*Cw*.52+12,Cz+2),6,2,White,White);RoundBox(M,V(Mid-13,E*Cw*.52-13,40),V(Mid+13,E*Cw*.52+13,70),6,2,Tint,Tint);Loop(M,V(Mid-12,E*Cw*.52-12,Cz-6),V(Mid+12,E*Cw*.52+12,Cz+1),6,3,1,0xdfe5e7,White);for(double Z:{100.,150.})Loop(M,V(Mid-12,E*Cw*.52-12,Z),V(Mid+12,E*Cw*.52+12,Z+1.4),6,.4,1,0xc9d1d3,0xc9d1d3);}
    const int Pumps=N<3?2:4;for(int I=0;I<Pumps;++I)
    {
        const double E=(I%2?1:-1)*Cw*.52,Xp=Pumps==2?Mid:Mid+(I<2?-58:58);if(I<2||Pumps==2){const FSkin Slab0(M,ESurf::Concrete);const V O=S.Floor(Mid,E,0);RoundBox(M,O-V(Pumps==2?74:106,26,10),O+V(Pumps==2?74:106,26,13),20,3,0xdfe3e4,0xe9eded,4);}const V O=S.Floor(Xp+(Pumps==2?-34:0),E,13);
        const FSkin Shell(M,ESurf::Plastic);Stack(M,{{O.X-13,O.X+13,O.Y-19,O.Y+19,4,O.Z,Shadow0},{O.X-13,O.X+13,O.Y-19,O.Y+19,4,O.Z+4,Shadow0}});Stack(M,{{O.X-15,O.X+15,O.Y-21,O.Y+21,5,O.Z+3.6,0xc9d1d3},{O.X-15,O.X+15,O.Y-21,O.Y+21,5,O.Z+28,White},{O.X-15,O.X+15,O.Y-21,O.Y+21,5,O.Z+28,Tint},{O.X-15,O.X+15,O.Y-21,O.Y+21,5,O.Z+34,Tint},{O.X-15,O.X+15,O.Y-21,O.Y+21,5,O.Z+34,White},{O.X-15,O.X+15,O.Y-21,O.Y+21,5,O.Z+88,White},{O.X-15,O.X+15,O.Y-21,O.Y+21,5,O.Z+88,Shade(Tint,.7)},{O.X-17,O.X+17,O.Y-23,O.Y+23,6,O.Z+89,Tint},{O.X-17,O.X+17,O.Y-23,O.Y+23,6,O.Z+96,Tint},{O.X-14,O.X+14,O.Y-20,O.Y+20,5,O.Z+98.4,Shade(Tint,1.06)}},true);
        for(int D:{Left,Right})
        {
            // Screen, buttons, card slot, two nozzles in their boots with hoses that hang in a bight.
            const double E0=D==Left?-1:1;const FFace Fc=SideOf(O-V(15,21,0),O+V(15,21,98),D);Plaque(M,Fc,3,27,58,84,2,0,1,.6,Ink);{const FSkin Shine(M,ESurf::Glow);Plaque(M,Fc,5,20,68,81,1,1,1.4,.1,0xbfe8f7);for(int J=0;J<3;++J)PlateOn(M,Fc,7,17-J*2.5,78-J*4.,80-J*4.,1.5,0x2a6f8c);}for(int J=0;J<6;++J)Plaque(M,Fc,21.4+J%2*2.8,23.6+J%2*2.8,69+J/2*4.2,72+J/2*4.2,.6,1,1.8,.3,J==5?C(Coral):C(White));Plaque(M,Fc,5,12,61,64.6,.6,1,1.5,.2,Steel);Plaque(M,Fc,4,26,37,55,2,0,.7,.5,0xeef2f2);Louvres(M,Fc,8,22,9,24,4,0xdfe5e7);
            for(int J=0;J<2;++J){const double Ax=J?21.:9.;const C Nz=J?C(0x1fa66a):C(Ink);const V Qs=Fc.At(Ax,47,0);Plaque(M,Fc,Ax-3.4,Ax+3.4,40,53,1.6,.6,1.8,.4,Rubber0);Soft(M,Qs+V(0,E0*4,2),{4,4.4,10},Nz,FRotator(0,0,E0*14),1.4);Rod(M,Qs+V(0,E0*3,-2),Qs+V(0,E0*1.4,-9),1,Chrome,6);const double Dx=J?6:-6;Pipe(M,{Qs+V(0,E0*5.6,6),Qs+V(Dx*.5,E0*10,2),Qs+V(Dx,E0*12,-20),Qs+V(Dx*1.1,E0*11,-33),Qs+V(Dx*1.5,E0*8,-36),Qs+V(Dx*1.8,E0*5,-26),Qs+V(Dx*1.6,E0*1,36)},1.1,Rubber0,7);}
        }
        Bollard(M,S.Floor(Xp+(Pumps==2?46:(I<2?-40:40)),E,13),Yellow);
    }
    for(double E:{-1.,1.}){Marks(S,V(-236,E*(Cw*.52+92),0),V(56,E*(Cw*.52+92),0),4);}Marks(S,V(-236,0,0),V(56,0,0),4,LineYellow);
    Car(M,S.Floor(Mid-10,Y*(Cw*.52-62),4),180,S.Odds(3,.5)?C(Azure):C(0xf4ead6));if(N>1)Van(M,S.Floor(Mid+6,-Y*(Cw*.52+66),4),0,White,Coral,8);Scooter(M,S.Floor(20,Y*28,4),40,Yellow);
    // Price board: three rows of bars, tall enough to be seen from the next street.
    {const V O=S.Floor(-222,-Y*222,2);const double High=N==1?196:N==2?232:262;{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,O+V(-10,-24,0),O+V(10,24,High),6,3,White,Tint);RoundBox(M,O+V(-11,-25,High-46),O+V(11,25,High-2),6,3,Tint,Tint);}for(int B0=0;B0<2;++B0){const FFace Fr=SideOf(O+V(-10,-24,0),O+V(10,24,High),B0?Back:Front);const FSkin Shine(M,ESurf::Glow);SignIcon(M,Fr,24,High-24,1.6,34,18,White);for(int I=0;I<3;++I){Pillow(M,Fr,5,43,High-76-I*28,High-54-I*28,0,1.6,2,0x26313a,.05);for(int J=0;J<3;++J)Pillow(M,Fr,9+J*12,18+J*12,High-72-I*28,High-72-I*28+7+int(Noise(I,J,S.Seed)*3)*4,1.6,2.6,.8,I==0?0x7fe6a8:I==1?0xffc53d:0xff8a6b,.05);}}S.Lamp(O+V(-50,0,High-60),Tint,.6);}
    // Air, water, bins, a row of gas bottles, plants.
    Charger(M,S.Floor(40,Y*(W>200?-226:222),4),0,Teal);{const V O=S.Floor(58,-Y*(W-10<196?196:216),4);const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<4;++I)GasBottle(M,O+V(-I*19,0,0),I%2?C(0x5fa7b8):C(Coral));}LitterBin(M,S.Floor(50,-Y*20,4),0,Tint);IceFreezer(M,S.Floor(54,Y*8,4),0,Azure);Planter(M,S.Floor(-226,Y*150,3),{110,28,26},90,White,Shrub,S.Seed);RoofGear(S,V(X0+(N>2?50:14),-W+18,H+Up-10),V(X1-12,W-18,H+Up-10),3,N+1);{const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);LightBox(S,Fr,Fr.Map(-Y*(W-110)),116,150,18,Tint,White,0);}
    S.Lamp(V(Mid,-Cw*.4,150),0xfff6e0,1.4);S.Lamp(V(Mid,Cw*.4,150),0xfff6e0,1.4);S.Lamp(V(X0-30,-Y*(W-110),90),LampWarm,.9);S.Gift(S.Floor(20,Y*200,4));
}

// ---------------------------------------------------------------- what moves in them

void TransportMoving(FSite& S,double Time)
{
    using namespace Craft;Batch& M=S.M;const bool Live=Time>0;const double Y=S.Side;const int N=S.Level;const FDuty* Duty=FindDuty(S.Place.Id);static const FDuty Rest;const FDuty& D=Duty?*Duty:Rest;
    switch(S.Kind)
    {
    case Tide::Airport:if(N>1)for(int I=0;I<Stands(N);++I)JetBridge(M,StandY(N,I),D.Arm[I],D.Way[I],D.ArmLong[I],D.Door[I],D.DoorY[I]);break;
    case Tide::ControlTower:
    {
        const double Tall=N==1?430:N==2?510:580;const FSpot Turn0(M,V(60,0,Tall+146),Live?Time*52.:24.);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,10),{16,16,20},Steel,FRotator::ZeroRotator,3);Soft(M,V(-8,0,30),{12,112,26},White,FRotator(8,0,0),4);Soft(M,V(-15,0,30),{3,104,16},Coral,FRotator(8,0,0),1);for(double E:{-1.,1.})Rod(M,V(4,E*30,16),V(-4,E*40,26),2.4,Steel,4);break;
    }
    case Tide::CargoPort:for(int I=0;I<Cranes(N);++I){const FSpot Seat(M,V(0,CraneY(N,I),2));CraneArm(M,N,D.Boom[I],D.Reach[I],D.Drop[I],D.Load[I]);}break;
    case Tide::BoxYard:
    {
        // Along the block, down for a box, over, down again.
        const double T=Live?FMath::Frac(Time/46.+S.Seed*.13):.2,High=YardHigh(N);auto At=[&](double A,double B){return FMath::SmoothStep(A,B,T);};const double X=-160+250*(At(.36,.62)-At(.90,1.)),Row=20+106*(T<.5?1:3)-106*2*0;const double Tr=126+212*(At(.38,.6)-At(.88,1.));const double Drop=70*(At(.10,.22)-At(.24,.34)+At(.62,.74)-At(.76,.86));(void)Row;TyreGantry(M,X,High,Tr,Drop,T>.23&&T<.75?Dye(S.Seed+1):0);break;
    }
    case Tide::Shipyard:
    {
        const double T=Live?FMath::Frac(Time/38.):.3;auto At=[&](double A,double B){return FMath::SmoothStep(A,B,T);};const double X=60+260*(At(.2,.45)-At(.75,1.));PortalCrane(M,X,-300-150*(At(.25,.45)-At(.8,1.)),20+130*(At(.48,.58)-At(.66,.74)),T<.6);
        // Two welders: a hard blue-white star that comes and goes, drops of light below it.
        if(Live)for(int I=0;I<2;++I){const double Beat=FMath::Frac(Time*.21+I*.47);if(Beat>.62)continue;const int Tick=int(Time*17)+I*31;const V O(130+I*170,-380+(I?-1:1)*(N==1?78:104),-6-I*34);const FSkin Shine(M,ESurf::Glow);if(Noise(Tick,2,5)>.22){Spark(M,O,7+Noise(Tick,3,5)*9,0xe6f6ff);Spark(M,O,4+Noise(Tick,4,5)*4,0xffffff);}for(int J=0;J<7;++J){const double Q=FMath::Frac(Time*1.7+J*.143),A=Noise(J,I,9)*2*PI;Spark(M,O+Rad(A,Q*34,14*Q-70*Q*Q),2.2*(1-Q),J%2?0xffd07a:0xfff2c0);}}
        break;
    }
    case Tide::Patrol:
    {
        const double H=140,Up=N>1?118:0,High=N==1?170:N==2?150:120;const V Q=V(108,-Y*124,H+Up-8)+V(N>2?0:40,0,N>2?94:0);const FSpot Turn0(M,Q+V(0,0,High+12),Live?Time*74.:30.);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-3,0,10),{8,66,12},White,FRotator::ZeroRotator,3);Soft(M,V(-7.4,0,10),{2,60,6},Coral,FRotator::ZeroRotator,.8);break;
    }
    case Tide::CableStation:for(int I=0;I<(N>1?3:2);++I){const FSpot Fan(M,CableFan(S,CableSide(S,Seaward(S)),I)+V(0,0,55),Live?Time*420+I*40:I*40.);const FSkin Shell(M,ESurf::Plastic);for(int J=0;J<3;++J){const FSpot Blade0(M,V::ZeroVector,J*120.);Soft(M,V(9,0,3),{17,6,1.6},0xe9eef0,FRotator(0,0,16),.6);}}break;
    case Tide::LaunchPad:if(!D.Gone)Rocket(M,V(PadX,0,PadZ+22),N);break;
    default:break;
    }
}
}
