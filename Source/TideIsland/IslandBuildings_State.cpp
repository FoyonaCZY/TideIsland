#include "IslandBuildState.h"

// The big houses of the state: parliament, hospital, college, stadium. All of them stand on lots of several cells.
namespace Tide::Clay::Kit
{
using Flora::ESpecies;
constexpr C MintGreen=0x17c2a0,MintPale=0xc9f0e4;

// ---------------------------------------------------------------- parliament
struct FPole {V At;double High,Wide;};
static FPole CapitolMast(const FSite& S){const int N=S.Level;return N==1?FPole{V(-330,S.Side*250,5),330,110}:FPole{V(295,0,N==2?406:497),N==2?190.:236.,N==2?88.:108.};}
void ParliamentHouse(FSite& S)
{
    // White fins under a thin roof, wide steps, a dome of glass over the middle, flags in the forecourt.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=30,X0=130,X1=440;
    const double Mid=N==1?132:N==2?160:186,W=N==1?250:N==2?432:462,Hall0=N==1?196:N==2?248:300,High=N==1?104:108;const int Wing=N==1?1:N==2?2:3;S.Reach(F+Hall0+10);
    const EWall Skin=S.Style==0?EWall::Render:S.Style==1?EWall::Render:L.Skin;const C Wall=S.Style==0?C(White):S.Style==1?Mix(L.Wall,White,.45):L.Wall;
    Lawn(S,-493,493,-493,493);Pavement(S,-493,-236,-493,493,0xe4e6e2,0xcfd6d8,2,64);Pavement(S,-238,96,-W*.62,W*.62,0xe9eae6,0xd8dcdb,3,54);
    {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(58,-W-22,-60),V(X1+22,W+22,F),14,3,0xdbe0e1,0xf0f2f1);}
    {const FFace Fr=SideOf(V(58,-W-22,F),V(X1+22,W+22,F+1),Front);Steps(S,Fr,Fr.Map(0),Mid*2+50,4,F*.25,27,0xeef0ee);}
    // Wings: two storeys of glass behind upright fins.
    for(double E:{-1.,1.})
    {
        FBlock Q;Q.Lo=V(X0+38,FMath::Min(E*(Mid-8),E*W),F);Q.Hi=V(X1-8,FMath::Max(E*(Mid-8),E*W),0);Q.Floors=Wing;Q.First=Q.High=High;Q.Skin=Q.Skin2=Skin;Q.Wall=Q.Wall2=Wall;Q.Frame=S.Style==0?C(0x3b5560):L.Frame;Q.Across=N==1?1:3;Q.Deep=2;Q.Rear=N==1?1:2;Q.Kind=EHole::Slide;Q.Sill=20;Q.Tall=72;Q.Share=.74;Q.Roofed=false;Q.Over=0;Q.Skip=1<<(E>0?Left:Right);
        const double Top=Rise(S,Q);SlabRoof(S,V(Q.Lo.X,Q.Lo.Y,Top),V(Q.Hi.X,Q.Hi.Y,Top),20,12,12,White,0xe3e7e7);
        if(S.Done())
        {
            const FSkin Fin(M,ESurf::Paint);const int Count=N==1?3:7;for(int I=0;I<=Count;++I){const double A=FMath::Lerp(E*(Mid+14),E*(W+6),double(I)/Count);Soft(M,V(Q.Lo.X-15,A,(F+Top)*.5),V(26,8,Top-F),White,FRotator::ZeroRotator,2);}
            for(int I=0;I<4;++I)Soft(M,V(FMath::Lerp(Q.Lo.X+8,Q.Hi.X-6,I/3.),E*(W+13),(F+Top)*.5),V(8,24,Top-F),White,FRotator::ZeroRotator,2);
            RoofGear(S,V(Q.Lo.X+20,FMath::Min(E*(Mid+30),E*(W-10)),Top+12),V(Q.Hi.X-10,FMath::Max(E*(Mid+30),E*(W-10)),Top+12),E>0?3:4,N+1);
        }
    }
    // The hall in the middle, all glass at the front.
    const double Top=F+Hall0;
    {
        FMass Q(V(X0,-Mid,F),V(X1,Mid,Top),EWall::Render,White,S.Style==2||S.Style==4?C(Slate):C(0x3b5560));Q.Round=10;const double G=Hall0-26;Q.Holes[Front].Add({0,0,96,132,EHole::GlassDoor,N==1?C(Teal):C(Bronze)});Q.Holes[Front].Add({0,142,96,G-142,EHole::Slide});
        const int Panes=N==1?1:N==2?1:2;for(double E:{-1.,1.})for(int I=0;I<Panes;++I){const double Wd=(Mid-60)/Panes;Q.Holes[Front].Add({E*(56+Wd*(I+.5)),8,Wd-10,G-8,EHole::Slide});}
        for(int D:{Left,Right})Q.Holes[D].Add({X1-70,Hall0-74,96,46});for(double E:{-1.,1.})Q.Holes[Back].Add({E*Mid*.5,40,70,Hall0-80,EHole::Slide});Raise(S,Q);
    }
    SlabRoof(S,V(X0-88,-Mid,Top),V(X1,Mid,Top),14,15,14,White,0xe6e9e9);
    // Colonnade in front of it: round columns for the small house, tall blades for the big ones.
    if(S.Stage>=2)
    {
        const FSkin Coat(M,S.Done()?ESurf::Paint:ESurf::Concrete);const int Count=N==1?4:N==2?6:8;
        for(int I=0;I<Count;++I){const double A=FMath::Lerp(-Mid+10,Mid-10,double(I)/(Count-1));if(N==1)Lathe(M,V(X0-72,A,F),{{13,0,White},{13,5,White},{9.5,8,White},{8.6,Hall0-9,White},{13,Hall0-4,White},{13,Hall0+1,White}},12);else Soft(M,V(X0-68,A,F+Hall0*.5),V(40,9,Hall0),White,FRotator::ZeroRotator,3);}
    }
    if(N==1)GlassDome(S,V(290,0,Top+15),62,56,8,Gold);else GlassDome(S,V(295,0,Top+15),N==2?112:148,N==2?98:138,N==2?12:16,Gold);
    if(N==3&&S.Done()){const FSkin Shell(M,ESurf::Paint);Lathe(M,V(295,0,Top+12),{{186,0,White},{186,8,White},{180,12,0xe6e9e9},{150,12,0xe6e9e9}},32);for(int I=0;I<20;++I){const double A=I*PI/10;Soft(M,V(295,0,Top+42)+Rad(A,172),V(16,5,62),White,FRotator(0,FMath::RadiansToDegrees(A),0),1.6);}Lathe(M,V(295,0,Top+72),{{160,0,White},{186,0,White},{188,4,White},{186,8,White},{160,9,White}},32);}
    if(!S.Done())return;
    // Coat of arms: the flag on a round shield over the door.
    {
        const FFace Fr=SideOf(V(X0-102,-Mid-14,Top),V(X1,Mid+14,Top+15),Front);const double A=Fr.Map(0),R=N==1?30:38;const V O=Fr.At(A,N==1?18:24,0);{const FSpot Disc(M,O,FRotator(90,0,0));const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{R+5,-4,Gold},{R+5,3,Gold},{R,6,Gold},{R,5,White},{0,5,White}},24);}
        const FSkin Shine(M,ESurf::Glow);FlagPlate(M,Fr,A,N==1?18:24,R*1.36,R*.91,6,Flying());
    }
    for(double E:{-1.,1.}){S.Lamp(V(20,E*Mid*.6,90),LampWarm,1.3);S.Lamp(V(60,E*(W-70),70),0xfff0d8,1);}S.Lamp(V(200,0,Top+130),0xfff2d8,1.4);
    // Masts in a row, the big one stands on the dome.
    if(N==1){const auto Q=CapitolMast(S);FlagMast(M,Q.At,Q.High,Q.High/280);Fly(S,V(-330,-Y*250,5),270,84,Flying());}
    else
    {
        const auto Q=CapitolMast(S);{const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q.At,Q.At+V(0,0,Q.High),2.6,White,6);Ball(M,Q.At+V(0,0,Q.High+3),V(5),Gold,8,5);}
        const int Side0=N==2?2:3;for(double E:{-1.,1.})for(int I=0;I<Side0;++I)Fly(S,V(-440,E*(170+I*108),5),N==2?250:286,82,Flying());
    }
    Trees(S);
    // Forecourt: water on both sides of the way in, benches, box hedges, palms, the car of the president.
    if(N>1)for(double E:{-1.,1.})
    {
        const double A=FMath::Min(E*(Mid*.62+116),E*(W-20)),B=FMath::Max(E*(Mid*.62+116),E*(W-20));Pool(M,V(-200,A,-10),V(-40,B,12),N==2?18:26,0xf2f4f3);
        const FSkin Shine(M,ESurf::Glow);for(int I=0;I<3;++I){const V Q(-120,FMath::Lerp(A,B,(I+.5)/3),12);for(int J=0;J<5;++J)Spark(M,Q+Rad(J*1.256,9,J%2*6),4,0xeafaff);Worm(M,{{Q,3.4,0xcfeefa},{Q+V(0,0,N==2?28:44),4.6,0xeafaff},{Q+V(0,0,N==2?38:58),.5,White}},6);}
    }
    for(double E:{-1.,1.})
    {
        Clipped(M,V(-222,E*(N==1?170.:W-6),4),V(38,E*(N==1?170.:W-6),4),30,26,S.Seed+int(E));Planter(M,S.Floor(24,E*(Mid+58),5),{70,34,30},90,White,Bloom,S.Seed+2,E>0?0xffd257:0xff9ebb);
        
        BenchSeat(M,S.Floor(-262,E*(N==1?120:140),5),180,White,Teal);LampPost(S,S.Floor(-250,E*(N==1?210:236),5),150,0);LampPost(S,S.Floor(-470,E*(N==1?120:116),5),150,180);
    }
    {const V At=S.Floor(-372,-Y*(N==1?70:20),5);Car(M,At,90*Y,0x26323b);for(double E:{-1.,1.}){const FSpot Spot(M,At,90*Y);const V Q(-84,E*38,53);Rod(M,Q,Q+V(0,0,28),1,Alu,4);const FSpot Turned(M,Q+V(0,0,27),90);Banner(M,V::ZeroVector,18,12,Flying(),-1);}}
    ABoard(M,S.Floor(-300,Y*60,5),0,Teal,20);S.Gift(S.Floor(-330,-Y*160,5));
}

// ---------------------------------------------------------------- hospital
void WardHospital(FSite& S)
{
    // A ward block with mint bands, a glass hall in the middle, a low wing for emergencies with its own drive.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level,Floors=N==1?2:N==2?4:6;constexpr double F=10,First=132,High=100,X0=150,X1=446;S.Trace=0xa9f5e0;S.Reach(F+First+(Floors-1)*High+10);
    const bool Tint0=S.Style>1;const EWall Skin=Tint0?L.Skin:EWall::Render;const C Wall=Tint0?L.Wall:S.Style==1?Mix(L.Wall,White,.55):C(White);
    Lawn(S,-493,493,-493,493);Pavement(S,-493,140,-493,493,0xe6ebe9,MintPale,1,62);{const double A=FMath::Min(-Y*486,-Y*120),B=FMath::Max(-Y*486,-Y*120);Pad(S,-490,-64,A,B,0x5b666d,ESurf::Asphalt);}
    auto Lo=[&](double A,double B,double X,double Z){return V(X,FMath::Min(Y*A,Y*B),Z);};auto Hi=[&](double A,double B,double X,double Z){return V(X,FMath::Max(Y*A,Y*B),Z);};
    // Wards.
    const V WA=Lo(N==3?20:60,468,X0,F),WB=Hi(N==3?20:60,468,X1,0);Footing(S,WA,V(WB.X,WB.Y,F),6,White);
    FBlock Q;Q.Lo=WA;Q.Hi=WB;Q.Floors=Floors;Q.First=First;Q.High=High;Q.Skin=Skin;Q.Wall=Wall;Q.Round=38;Q.Frame=0x4a6b6a;Q.Across=N==3?5:4;Q.Deep=2;Q.Rear=3;Q.Sill=30;Q.Tall=54;Q.Share=.7;Q.Belt=MintGreen;Q.Band=24;Q.BandPaint=MintGreen;const double Top=Rise(S,Q);
    // Emergencies.
    const int Low=N==3?2:1;const V EA=Lo(-466,-110,X0-40,F),EB=Hi(-466,-110,X1,0);Footing(S,EA,V(EB.X,EB.Y,F),6,White);
    FBlock E;E.Lo=EA;E.Hi=EB;E.Floors=Low;E.First=First+8;E.High=High;E.Round=30;E.Skin=EWall::Render;E.Frame=0x4a6b6a;E.Across=3;E.Deep=3;E.Rear=3;E.Sill=32;E.Tall=56;E.Belt=MintGreen;E.Band=24;E.BandPaint=0xff6b5b;E.Own=true;E.Ground={{Y*-288.,0,210,116,EHole::Store,0,Y*-288.},{Y*-142.,40,46,52},{Y*-434.,40,40,52}};const double ETop=Rise(S,E);
    // The hall between them.
    const V HA=Lo(-122,70,20,F),HB=Hi(-122,70,X1-30,0);const double HTop=F+(N==3?246:N==2?176:150);const double Hm=Y*-26;Footing(S,HA,V(HB.X,HB.Y,F),6,White);
    {FMass G(HA,V(HB.X,HB.Y,HTop),EWall::Render,White,0x4a6b6a);G.Round=16;G.Holes[Front].Add({Hm,0,164,122,EHole::Store,0,Hm});if(N>1)G.Holes[Front].Add({Hm,132,164,HTop-F-146,EHole::Slide});G.Holes[Back].Add({Hm,30,80,60});Raise(S,G);Parapet(S,V(HA.X,HA.Y,0),V(HB.X,HB.Y,HTop+7),7,White,MintGreen,0xd6dedc,16);}
    if(!S.Done())return;
    {const FSkin Paint0(M,ESurf::Plastic);Loop(M,V(WA.X,WA.Y,Top-3),V(WB.X,WB.Y,Top+7),38,2.6,1,MintGreen,MintGreen);Loop(M,V(EA.X,EA.Y,ETop-3),V(EB.X,EB.Y,ETop+7),30,2.6,1,0xff6b5b,0xff6b5b);}
    Room(S,V(HA.X+12,Hm-78,F+1),V(HA.X+130,Hm+78,F+126),0xf4fffb,0xcfe6df,[&]{Counter(M,V(HA.X+88,Hm-44,F+1),V(HA.X+110,Hm+44,F+54),MintGreen,White);for(int I=0;I<5;++I)Soft(M,V(HA.X+40,Hm-60+I*20,F+18),{20,17,30},I%2?C(White):C(MintGreen),FRotator::ZeroRotator,3);PotPlant(M,V(HA.X+44,Hm+62,F+1),1,White,Palm,S.Seed);});
    Room(S,V(EA.X+12,Y*-288-98,F+1),V(EA.X+112,Y*-288+98,F+120),0xfff6f2,0xd8dedd,[&]{for(double A:{-50.,50.}){Soft(M,V(EA.X+62,Y*-288+A,F+34),{76,34,9},White,FRotator::ZeroRotator,3);Soft(M,V(EA.X+36,Y*-288+A,F+42),{22,30,9},MintPale,FRotator::ZeroRotator,3);for(double T:{-26.,26.})Rod(M,V(EA.X+62+T,Y*-288+A,F+2),V(EA.X+62+T,Y*-288+A,F+32),2.2,Alu,4);}});
    // Porches: mint for visitors, coral for whoever is in a hurry.
    Canopy(S,V(-96,Hm-84,F+124),V(HA.X+4,Hm+84,F+136),MintGreen,White,20,0xe6fff8);{const FSkin Metal0(M,ESurf::Plastic);for(double A:{-68.,68.})Lathe(M,V(-80,Hm+A,4),{{9,0,MintGreen},{6,8,White},{6,F+122,White}},10);}
    Canopy(S,V(-150,Y*-288-128,F+146),V(EA.X+4,Y*-288+128,F+160),0xff6b5b,White,18,0xffe9e4);{const FSkin Metal0(M,ESurf::Plastic);for(double A:{-112.,112.})Lathe(M,V(-134,Y*-288+A,4),{{10,0,0xff6b5b},{7,8,White},{7,F+144,White}},10);}
    {const FFace Fr=SideOf(V(-150,Y*-288-128,F+146),V(EA.X,Y*-288+128,F+160),Front);const FSkin Shine(M,ESurf::Glow);const V Mid(-128,Y*-288,F+196);for(int I=0;I<2;++I)Soft(M,Mid,V(18,I?82:27,I?27:82),0xff6b5b,FRotator::ZeroRotator,5);(void)Fr;S.Lamp(Mid+V(-60,0,0),0xffb0a4,1);}
    // The big cross stands on the edge of the ward roof.
    {const double Size=N==1?1.3:N==2?1.5:1.7;const V Seat(X0+44,(WA.Y+WB.Y)*.5,Top+2);Plinth(S,Seat,50,132*Size,White);const FSkin Shine(M,ESurf::Glow);const V Mid=Seat+V(0,0,14+62*Size);for(int I=0;I<2;++I)Soft(M,Mid,V(I?29.6:30,(I?122:42)*Size,(I?42:122)*Size),MintGreen,FRotator::ZeroRotator,6);SignIcon(M,SideOf(Mid-V(15,60,60),Mid+V(15,60,60),Front),60,60,1.2,50*Size,11,White);S.Lamp(Mid+V(-90,0,0),0x9ff5e0,1.3);}
    if(N==2)HeliPad(S,V(300,Y*-288,ETop+2),118,34);
    if(N==3){HeliPad(S,V(322,Y*300,Top+2),118,40);const V Q0(322,Y*300,Top+54);Helicopter(M,Q0,24*Y,White,0xff6b5b);}
    RoofGear(S,V(X0+110,WA.Y+24,Top+2),V(X1-20,N==3?(Y>0?Y*160:WB.Y-24):WB.Y-24,Top+2),3,N==3?3:6);if(N!=2)for(int I=0;I<3;++I)SolarPanel(M,V(330,Y*(-420+I*112.),ETop+2),96,96,0);
    if(N>1){const FCoarse Far0(M);Terrace(S,V(HA.X+10,HA.Y+12,HTop-2),V(HA.X+104,HB.Y-12,HTop-2),1|4|8,White,2,MintGreen,White);}
    // Drive with marks and ambulances.
    {const double A=Y*-288;for(int I=0;I<=2;++I)Marks(S,V(-300,A-160+I*160,0),V(-84,A-160+I*160,0),6,White);for(int I=0;I<(N==1?1:2);++I){const V At=S.Floor(-192,A+(I?-80:80),5);Ambulance(M,At,0);for(double E0:{-24.,24.})S.Blink(At+V(-50,E0,132),5,0x6fb8ff,E0>0?.5:0);}
     const FFace Up{S.Floor(-400,A+44,7),V(0,-1,0),V(0,0,1)};(void)Up;for(double X:{-440.,-352.})Marks(S,V(X,A-150,0),V(X,A+150,0),6,LineYellow);}
    // Garden: palms, benches, a wheelchair waiting in the sun, a way for walking.
    for(int I=0;I<3;++I){Trough(M,S.Floor(-250+I*130,Y*448,5),112,0,White,S.Seed+I,I%2?C(0):C(0xffd257));if(I<2)BenchSeat(M,S.Floor(-250+I*150,Y*392,5),-90*Y,White,MintGreen);}Trees(S);{const FSkin Shell(M,ESurf::Concrete);Lathe(M,S.Floor(-150,Y*260,3),{{46,0,White},{46,16,White},{40,18,White},{38,12,0x6a5140},{0,14,0x6a5140}},20);}
    {const FSpot Chair(M,S.Floor(-200,Y*180,5),-30*Y);for(double E0:{-1.,1.})Wheel(M,V(6,E0*17,17),17,4,Alu);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,26),{28,28,5},Ink);Soft(M,V(14,0,44),{5,28,36},Ink,FRotator(-8,0,0));for(double E0:{-1.,1.})Soft(M,V(-22,E0*8,6),{14,9,3},Ink);}
    Kiosk(M,S.Floor(-440,Y*60,5),0,MintGreen,7);LampPost(S,S.Floor(-330,Y*330,5),156,0);LampPost(S,S.Floor(-300,-Y*96,5),156,180);LitterBin(M,S.Floor(-40,Y*110,5),0,MintGreen);VendingMachine(M,S.Floor(60,Y*108,5),0,White,S.Seed);Clipped(M,V(X1+30,-470,4),V(X1+30,470,4),34,24,S.Seed);
    S.Lamp(V(-90,Hm,110),0xf0fff8,1.5);S.Lamp(V(-150,Y*-288,120),0xffe6e0,1.3);S.Lamp(V(80,Y*260,120),0xf0fff8,.9);
}

// ---------------------------------------------------------------- college
void CollegeCampus(FSite& S)
{
    // Brick and glass around a green court. The library shows its books to the whole street.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,First=128,High=112;S.Reach(F+First+N*High+20);
    const EWall Skin=S.Style==0?EWall::Brick:L.Skin;const C Wall=S.Style==0?C(Clinker):L.Wall;const EWall Skin2=EWall::Render;const C Wall2=S.Style==0||S.Style==4?C(White):L.Wall2,Frame=S.Style==1||S.Style==3?C(White):C(0x2a363f);
    Lawn(S,-493,493,-493,493);Pavement(S,-493,-300,-493,493,0xdfe0dc,0xe9d3c4,2,58);Pavement(S,-304,190,-52,52,0xe6e4dd,0xd8d2c6,3,48);Pavement(S,-30,56,-250,250,0xe6e4dd,0xd8d2c6,0,48);Pavement(S,150,214,-250,250,0xe6e4dd,0xd8d2c6,0,48);
    auto Block=[&](double X0,double X1,double A,double B,int Floors,int Across,int Deep,int Skip)
    {
        FBlock Q;Q.Lo=V(X0,FMath::Min(Y*A,Y*B),F);Q.Hi=V(X1,FMath::Max(Y*A,Y*B),0);Footing(S,Q.Lo,V(Q.Hi.X,Q.Hi.Y,F),6);Q.Floors=Floors;Q.First=First;Q.High=High;const bool Mixed=S.Style==2||S.Style==3;Q.Skin=Skin;Q.Skin2=Mixed?EWall::Render:Skin;Q.Wall=Wall;Q.Wall2=Mixed?L.Wall2:Wall;Q.Frame=Frame;Q.Across=Across;Q.Deep=Deep;Q.Rear=Across>3?3:Across;Q.Sill=30;Q.Tall=66;Q.Share=.66;Q.Kind=EHole::Slide;Q.Rim=White;Q.Skip=Skip;return Q;
    };
    // Back building with the way in.
    const int Rear=N==1?2:3;auto Q=Block(206,446,-250,250,Rear,5,2,0);Q.Own=true;Q.Ground={{0,0,132,112,EHole::Store,0,0},{Y*170,30,120,66,EHole::Slide},{-Y*170,30,120,66,EHole::Slide}};const double Top=Rise(S,Q);
    // Teaching wing. The other side is the library, a low pavilion at first.
    const int Side0=N==1?1:N==2?2:3;auto A=Block(-230,446,-466,-262,Side0,2,5,0);const double ATop=Rise(S,A);
    const V BA(-230,FMath::Min(Y*262,Y*466),F),BB(N==1?150.:446.,FMath::Max(Y*262,Y*466),F+(N==1?150:N==2?226:300));Footing(S,BA,V(BB.X,BB.Y,F),6);const double Bm=(BA.Y+BB.Y)*.5;
    {
        FMass G(BA,BB,Skin2,Wall2,Frame);G.Round=10;const double Tall=BB.Z-F-22;G.Holes[Front].Add({Bm,0,168,FMath::Min(Tall,186.),EHole::Store});if(Tall>210)G.Holes[Front].Add({Bm,196,168,Tall-196,EHole::Slide});
        const int Cells=N==1?3:4;for(int I=0;I<Cells;++I)for(int D:{Left,Right})G.Holes[D].Add({FMath::Lerp(BA.X,BB.X,(I+.5)/Cells),24,(BB.X-BA.X)/Cells*.62,Tall-24,EHole::Slide});G.Holes[Back].Add({Bm,50,90,70});Raise(S,G);Parapet(S,V(BA.X,BA.Y,0),V(BB.X,BB.Y,BB.Z+8),8,Wall2,Yellow,0xccd3d4,10);
    }
    if(N>2)
    {
        // Star watchers on the roof.
        const V O(366,-Y*364,ATop+2);const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);if(S.Stage>=2){Lathe(M,O,{{66,0,White},{66,54,White},{71,56,White},{71,62,White},{66,64,White},{61,92,0xe9eef0},{44,116,0xe9eef0},{20,128,0xe9eef0},{0,130,0xe9eef0}},24);if(S.Done()){const FSkin Slot(M,ESurf::Plastic);for(int I=0;I<5;++I){const double T=.12+I*.17;Soft(M,O+V(-FMath::Cos(T*PI*.5)*67,0,62+FMath::Sin(T*PI*.5)*67),{8,25,24},Slate,FRotator(-90*T,0,0),1);}Rod(M,O+V(-30,0,92),O+V(-88,0,126),9,Alu,10);Rod(M,O+V(-88,0,126),O+V(-96,0,131),11,Ink,10);}}
    }
    if(!S.Done())return;
    // Library: books on three floors of shelves, desk lamps, people reading behind the glass.
    Room(S,V(BA.X+12,Bm-80,F+1),V(BA.X+140,Bm+80,F+FMath::Min(BB.Z-F-26,184.)),0xfff3dc,0xc99a67,[&]
    {
        const V In(BA.X+12,Bm-80,F+1),Out(BA.X+140,Bm+80,F+184);const FFace W0=InnerWall(In,Out,Back);constexpr C Spines[]={0xd8483e,0x2f74d8,0xffc53d,0x2f9e5b,0xf4ead6,0x7a4fb0,0xe8803a};const int Rows=N==1?4:6;
        for(int R=0;R<Rows;++R){Pillow(M,W0,4,156,8+R*27,11+R*27,0,20,1,Panel,.05);for(int I=0;I<21;++I){if(Noise(I,R,S.Seed)<.1)continue;const double T=8+I*7;Pillow(M,W0,T,T+6,11+R*27,27+R*27+Noise(I,R,3)*6,4,16,.8,Spines[int(Noise(I,R,S.Seed+5)*7)%7],.05);}}
        for(int I=0;I<2;++I){const V T0(BA.X+58,Bm-38+I*76,F+1);Soft(M,T0+V(0,0,34),{44,60,5},Panel,FRotator::ZeroRotator,1.6);for(double E:{-20.,20.})Soft(M,T0+V(0,E,17),{30,4,32},Shade(Panel,.8));Lathe(M,T0+V(0,0,37),{{6,0,Ink},{1.4,2,Ink},{1.4,16,Ink},{10,16,0x2f9e5b},{4,24,0x2f9e5b},{0,25,0x2f9e5b}},10);Soft(M,T0+V(-6,14,38),{14,20,3},White,FRotator(0,12,0),.8);}
    });
    Room(S,V(218,-60,F+1),V(330,60,F+116),0xfdf6ea,0xd9cdb8,[&]{Counter(M,V(290,-36,F+1),V(312,36,F+54),Teal,White);for(double E:{-46.,46.})PotPlant(M,V(250,E,F+1),1,White,Palm,S.Seed+int(E));});
    {const FFace Fr=SideOf(BA,BB,Front);LightBox(S,Fr,Fr.Map(Bm),N==1?136.:192.,150,20,Yellow,Frame,0);}
    Canopy(S,V(150,-86,F+118),V(210,86,F+129),Yellow,White,12,LampWarm);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-70.,70.})Rod(M,V(160,E,4),V(160,E,F+119),4,White,7);}
    // A cap in the colours of the house.
    {const double Size=N==1?1.1:N==2?1.25:1.4;const V Seat(300,0,Top+4);Plinth(S,Seat,130*Size,132*Size,White);GiantCap(M,Seat+V(0,0,15),Size,0,0x2d3a6b,Yellow);S.Lamp(Seat+V(-110,0,90),0xffe6b0,1);}
    if(N>1){const FCoarse Far0(M);Terrace(S,V(BA.X+12,BA.Y+12,BB.Z-2),V(120,BB.Y-12,BB.Z-2),15,Frame==White?C(Steel):Frame,2,Yellow,White);}else SolarPanel(M,V(20,Bm,BB.Z+2),150,110,0);
    for(int I=0;I<(N==3?3:4);++I)SolarPanel(M,V(-150+I*120,-Y*364,ATop+2),140,92,0);for(double E:{-1.,1.}){RoofGear(S,V(230,FMath::Min(E*120,E*236),Top+2),V(430,FMath::Max(E*120,E*236),Top+2),E>0?3:5,3);}
    Trees(S);
    // The court: trees, students on the grass, bicycles, boards full of notes.
    for(double E:{-1.,1.}){Clipped(M,V(-292,E*66,4),V(-292,E*246,4),26,22,S.Seed+int(E));BenchSeat(M,S.Floor(-52,E*72,5),E>0?-90:90,Panel,Frame);}
    for(int I=0;I<3;++I)BeanBag(M,V(98+I*8-I%2*50,-110+I*96,4),I*70,I==0?C(Coral):I==1?C(Yellow):C(Azure));{const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(-88,-Y*118,5),{96,76,2},0xff9ebb,FRotator(0,16,0),.6);for(int I=0;I<3;++I)Soft(M,V(-88+I*2,-Y*118,6.2+I*.1),{96,8,1},White,FRotator(0,16+I*0.,0),.3);}
    constexpr C Frames[]={Teal,Coral,Yellow,White,Azure,Teal,Coral};for(int I=0;I<6;++I){const FCoarse Far0(M);EBike(M,S.Floor(-400+I%2*4,Y*(110+I*32),5),0,Frames[(I+S.Seed)%7]);}{const FSkin Metal0(M,ESurf::Metal);Rod(M,S.Floor(-368,Y*96,24),S.Floor(-368,Y*318,24),2.6,Alu,5);for(double T:{96.,206.,318.})Rod(M,S.Floor(-368,Y*T,4),S.Floor(-368,Y*T,24),2.4,Alu,5);}
    for(int I=0;I<2;++I)NoticeBoard(M,S.Floor(-350,-Y*(130+I*136),5),0,I?Teal:Coral,S.Seed+I*3);Fly(S,S.Floor(-430,-Y*70,5),250,74,Flying());ABoard(M,S.Floor(-420,Y*66,5),0,Yellow,24);
    LampPost(S,S.Floor(-320,Y*84,5),150,180);LampPost(S,S.Floor(-60,-Y*68,5),150,-90*Y);LampPost(S,S.Floor(120,Y*68,5),150,90*Y);LitterBin(M,S.Floor(-330,-Y*76,5),0,Teal);Kiosk(M,S.Floor(-466,Y*420,5),0,Yellow,24);
    S.Lamp(V(BA.X-60,Bm,120),0xffe2ac,1.5);S.Lamp(V(130,0,110),LampWarm,1.2);S.Lamp(V(-150,0,120),0xfff0d8,.8);
}

// ---------------------------------------------------------------- stadium
constexpr double PitchHalfX=236,PitchHalfY=404,PitchZ=7;
void PitchCorners(const FTIPlace& Place,int Island,V Corner[4])
{
    const FTransform Root=LotRoot(Island,Place);const P Q[4]={{-PitchHalfX,-PitchHalfY},{PitchHalfX,-PitchHalfY},{PitchHalfX,PitchHalfY},{-PitchHalfX,PitchHalfY}};for(int I=0;I<4;++I)Corner[I]=Root.TransformPosition(V(Q[I].X,Q[I].Y,PitchZ));
}
// Rows of seats rising away from the pitch. Local frame: the pitch lies towards -X, Long runs along Y.
static void Terraces(FSite& S,double Long,int Rows,double Low,C K,C K2,int Aisles,int Salt)
{
    Batch& M=S.M;constexpr double Run=27,Up=15;const double Deep=Rows*Run;
    {const FSkin Slab0(M,ESurf::Concrete);for(int R=0;R<Rows;++R)Soft(M,V(R*Run+Run*.5+(Deep-R*Run)*.5-Run*.5,0,(Low+R*Up)*.5-6),V(Deep-R*Run,Long,Low+R*Up+12),0xd6dcde,FRotator::ZeroRotator,2);}
    if(!S.Done())return;const FSkin Shell(M,ESurf::Plastic);const double Part=Long/Aisles;
    for(int A=0;A<Aisles;++A)for(int R=0;R<Rows;++R)
    {
        // Seats in blocks of colour with a lighter wave through them.
        const double Mid=-Long*.5+Part*(A+.5),Z=Low+R*Up;const int Seats=FMath::Max(2,int((Part-22)/58));const double Wd=(Part-20)/Seats;
        for(int I=0;I<Seats;++I){const double T=Mid-(Part-20)*.5+Wd*(I+.5);const C Tint=Noise(I+A*9,R,Salt)>.86?C(White):(R+I+A)%5==0?K2:K;Face(M,V(R*Run+6,T-Wd*.5+1.5,Z+7),V(R*Run+20,T-Wd*.5+1.5,Z+7),V(R*Run+20,T+Wd*.5-1.5,Z+7),V(R*Run+6,T+Wd*.5-1.5,Z+7),Tint);Face(M,V(R*Run+6,T+Wd*.5-1.5,Z),V(R*Run+6,T-Wd*.5+1.5,Z),V(R*Run+6,T-Wd*.5+1.5,Z+7),V(R*Run+6,T+Wd*.5-1.5,Z+7),Shade(Tint,.86));Soft(M,V(R*Run+20.5,T,Z+13),{4,Wd-3,14},Tint,FRotator(-8,0,0),1.2);}
        if(R%2==1&&A%2==0)Use(M,V(R*Run+13,Mid,Z),180,8,EUse::Bench);
    }
}
static void StandRoof(FSite& S,double Long,double Deep,double Base,double Lift0,C Edge)
{
    // Thin white blade on raking struts, lights along its lip.
    Batch& M=S.M;if(S.Stage<2)return;const V A(-26,-Long*.5,Base+Lift0+34),B(Deep+16,-Long*.5,Base+Lift0);
    {const FSkin Metal0(M,S.Done()?ESurf::Plastic:ESurf::Metal);const int N=FMath::Max(2,int(Long/150));for(int I=0;I<=N;++I){const double T=-Long*.5+14+(Long-28)*I/N;Rod(M,V(Deep+4,T,0),V(Deep+4,T,B.Z+4),7,White,7);Rod(M,V(Deep+2,T,Base*.7+30),V(Deep*.34,T,FMath::Lerp(A.Z,B.Z,.36)-6),4.6,White,6);}if(!S.Done())return;}
    const FSkin Shell(M,ESurf::Paint);const V U(0,Long,0),Dn(0,0,-9);const int Bays=FMath::Max(3,int(Long/90));
    for(int I=0;I<Bays;++I){const V P0=A+U*(double(I)/Bays),P1=A+U*(double(I+1)/Bays),Q0=B+U*(double(I)/Bays),Q1=B+U*(double(I+1)/Bays);const C K=I%4==1?Mix(Edge,White,.2):Vary(White,I,1,S.Seed,.012);Face(M,P0,Q0,Q1,P1,K);Face(M,P1+Dn,Q1+Dn,Q0+Dn,P0+Dn,0xd4dcdf);}
    Face(M,A+U,A+U+Dn,A+Dn,A,Edge);Face(M,B,B+Dn,B+U+Dn,B+U,Edge);Face(M,A,A+Dn,B+Dn,B,Edge);Face(M,B+U,B+U+Dn,A+U+Dn,A+U,Edge);
    const FSkin Shine(M,ESurf::Glow);Soft(M,A+U*.5+V(8,0,-11),{7,Long-24,4},0xf4fbff,FRotator::ZeroRotator,1);
}
static void Floodlight(FSite& S,V At,double High,V Aim)
{
    Batch& M=S.M;const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(At.Y-Aim.Y,At.X-Aim.X));const FSpot Spot(M,At,Yaw);{const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{20,0,0xb9c3c7},{18,10,0xb9c3c7},{8,14,White},{5,High,White}},9);}
    const FSpot Head(M,V(-4,0,High),FRotator(-24,0,0));{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(3,0,0),{9,96,62},Slate,FRotator::ZeroRotator,3);}const FSkin Shine(M,ESurf::Glow);for(int I=0;I<4;++I)for(int J=0;J<3;++J)Soft(M,V(-3.4,(I-1.5)*22,(J-1)*18),{5,18,14},0xf8fcff,FRotator::ZeroRotator,3);
}
void StadiumBowl(FSite& S)
{
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Trace=0;constexpr C Sets[][2]={{Teal,Yellow},{Coral,Yellow},{Azure,White},{0xe88a3a,0xffd65a},{0xc4453a,0xf4ead6}};const C K=Sets[S.Style][0],K2=Sets[S.Style][1];S.Reach(N==1?130:N==2?250:290);
    Lawn(S,-743,743,-743,743);Pavement(S,-743,-520,-743,743,0xdfe3e4,Mix(K,White,.6),2,74);
    // The pitch: mown stripes, white lines, posts with pads.
    {
        const FSkin Grass0(M,ESurf::Soil);RoundBox(M,V(-PitchHalfX-26,-PitchHalfY-26,-14),V(PitchHalfX+26,PitchHalfY+26,PitchZ-1.4),16,1,0xc9764a,0xd08355);const int Bands=S.Done()?12:4;const C Base=S.Done()?C(Turf):C(0xa58560);
        for(int I=0;I<Bands;++I){const double A=FMath::Lerp(-PitchHalfY,PitchHalfY,double(I)/Bands),B=FMath::Lerp(-PitchHalfY,PitchHalfY,double(I+1)/Bands);constexpr int Cut=4;for(int J=0;J<Cut;++J){const double X0=FMath::Lerp(-PitchHalfX,PitchHalfX,double(J)/Cut),X1=FMath::Lerp(-PitchHalfX,PitchHalfX,double(J+1)/Cut);Face(M,V(X0,A,PitchZ),V(X1,A,PitchZ),V(X1,B,PitchZ),V(X0,B,PitchZ),Vary(I%2?Shade(Base,1.09):Shade(Base,.94),I,J,S.Seed,.02));}}
    }
    if(S.Done())
    {
        const FSkin Line(M,ESurf::Plastic);auto Bar=[&](double X0,double Y0,double X1,double Y1){Soft(M,V((X0+X1)*.5,(Y0+Y1)*.5,PitchZ+.7),V(FMath::Max(5.,FMath::Abs(X1-X0)),FMath::Max(5.,FMath::Abs(Y1-Y0)),1),White,FRotator::ZeroRotator,.3);};
        const double X=PitchHalfX-10,Try=PitchHalfY-66;for(double E:{-1.,1.}){Bar(-X,E*(PitchHalfY-8),X,E*(PitchHalfY-8));Bar(-X,E*Try,X,E*Try);Bar(-X,E*Try*.56,X,E*Try*.56);Bar(E*X,-PitchHalfY+8,E*X,PitchHalfY-8);for(int I=0;I<7;++I)Bar(FMath::Lerp(-X,X,(I+.3)/7),E*Try*.2,FMath::Lerp(-X,X,(I+.7)/7),E*Try*.2);}Bar(-X,0,X,0);
        for(double E:{-1.,1.}){for(double T:{-1.,1.}){Lathe(M,V(T*34,E*Try,PitchZ),{{9,0,K},{9,44,K},{3.2,46,White},{3,232,White},{0,234,White}},8);}Rod(M,V(-34,E*Try,PitchZ+78),V(34,E*Try,PitchZ+78),3,White,6);}
        for(double E:{-1.,1.})for(double T:{-1.,1.}){const V Q(E*X,T*(PitchHalfY-8),PitchZ);Rod(M,Q,Q+V(0,0,40),1.4,White,4);Flap(M,Q+V(0,0,40),Q+V(0,16,36),Q+V(0,14,25),Q+V(0,0,28),K2,.1,.5);}
    }
    // Grass banks where nothing better stands yet.
    auto Bank=[&](V At,double Yaw,double Long,double Deep,double High)
    {
        const FSpot Spot(M,At,Yaw);const FSkin Earth(M,ESurf::Soil);const C G=S.Done()?C(0x7fb953):C(0xa58560);const double L0=Long*.5;constexpr int Cut=6;
        for(int I=0;I<Cut;++I){const double A=FMath::Lerp(-L0,L0,double(I)/Cut),B=FMath::Lerp(-L0,L0,double(I+1)/Cut);auto H=[&](double T){return High*FMath::SmoothStep(0.,.16,1-FMath::Abs(T)/L0);};const double HA=H(A),HB=H(B);
            Face(M,V(0,A,-6),V(Deep*.62,A,HA),V(Deep*.62,B,HB),V(0,B,-6),Shade(G,1.02));Face(M,V(Deep*.62,A,HA),V(Deep*.74,A,HA),V(Deep*.74,B,HB),V(Deep*.62,B,HB),Shade(G,1.08));Face(M,V(Deep*.74,A,HA),V(Deep,A,-6),V(Deep,B,-6),V(Deep*.74,B,HB),Shade(G,.92));}
        if(!S.Done())return;const FSkin Wood0(M,ESurf::Wood);for(int R=0;R<2;++R)for(int I=0;I<3;++I){const double T=(I-1)*Long*.25,Xr=Deep*(.24+R*.24),Z=High*(.24+R*.24)/.62-3;Soft(M,V(Xr,T,Z+17),{17,Long*.2,5},Panel,FRotator::ZeroRotator,1.6);for(double E:{-1.,1.})Soft(M,V(Xr,T+E*Long*.08,Z+6),{13,7,20},Shade(Panel,.8));Use(M,V(Xr,T,Z),180,19,EUse::Bench);}
    };
    const double BackX=PitchHalfX+44,EndY=PitchHalfY+44;
    if(N==1){Bank(V(BackX,0,0),0,760,210,96);for(double E:{-1.,1.})Bank(V(0,E*EndY,0),E>0?90:-90,430,200,64);}
    else
    {
        const int Rows=N==2?8:10;const double Low=22,Deep=Rows*27.,High=Low+Rows*15.;{const FSpot Spot(M,V(BackX,0,0));Terraces(S,N==2?640:800,Rows,Low,K,K2,N==2?5:7,3);StandRoof(S,N==2?660:830,Deep,High,N==2?92:104,K);S.Bulk+=V(BackX,-320,0);S.Bulk+=V(BackX+Deep,320,High+90);
            if(S.Done()){const FSkin Shell(M,ESurf::Paint);const double L0=N==2?320:400;Soft(M,V(Deep+12,0,High*.5+10),{10,L0*2,High+20},K,FRotator::ZeroRotator,2);}}
        if(N==2)for(double E:{-1.,1.})Bank(V(0,E*EndY,0),E>0?90:-90,430,200,70);
        else
        {
            for(double E:{-1.,1.}){const FSpot Spot(M,V(0,E*EndY,0),E>0?90:-90);Terraces(S,470,8,Low,K,K2,4,5+int(E));StandRoof(S,490,216,Low+120,92,K);if(S.Done()){const FSkin Shell(M,ESurf::Paint);Soft(M,V(227,0,75),{10,470,150},K,FRotator::ZeroRotator,2);}}
            // Curved corners close the ring behind the pitch.
            for(double E:{-1.,1.}){const V O(BackX-20,E*(EndY-20),0);for(int I=0;I<5;++I){const double A=(I+.5)*PI*.1;const FSpot Spot(M,O,FMath::RadiansToDegrees(E>0?A:-A));const double R0=40;for(int R=0;R<7;++R){const double Rr=R0+R*27,Wd=2*Rr*FMath::Tan(PI*.05)+1.5;{const FSkin Slab0(M,ESurf::Concrete);Soft(M,V(Rr+13,0,(Low+R*15)*.5-6),{28,Wd+7,Low+R*15+12},0xd6dcde,FRotator::ZeroRotator,1);}if(S.Done()&&R>0){const FSkin Shell(M,ESurf::Plastic);Soft(M,V(Rr+13,0,Low+R*15+6),{13,Wd-4,4},(R+I)%4?K:K2,FRotator::ZeroRotator,1.2);Soft(M,V(Rr+20,0,Low+R*15+13),{4,Wd-4,14},(R+I)%4?K:K2,FRotator(-8,0,0),1.2);}}}}
        }
    }
    if(N==3)
    {
        // Two low stands at the front, the gate between them.
        for(double E:{-1.,1.}){const FSpot Spot(M,V(-PitchHalfX-44,E*262,0),180);Terraces(S,300,5,22,K,K2,3,9+int(E));}
    }
    // Gate house in the middle of the street side.
    const double GX0=-690,GX1=N==3?-420.:-540.,GW=N==1?96:N==2?150:112,GTop=N==1?142:N==2?156:172;
    {FMass G(V(GX0,-GW,8),V(GX1,GW,GTop),EWall::Render,White,Ink);G.Round=16;G.Band=26;G.BandPaint=K;G.Holes[Front].Add({0,0,104,116,EHole::Store,0,0});if(GW>120)for(double E:{-1.,1.})G.Holes[Front].Add({E*110,44,54,50,EHole::Open});for(int D:{Left,Right})G.Holes[D].Add({(GX0+GX1)*.5,40,70,54});G.Holes[Back].Add({0,0,96,112,EHole::GlassDoor});Footing(S,G.Lo,V(G.Hi.X,G.Hi.Y,8),6);Raise(S,G);Parapet(S,V(GX0,-GW,0),V(GX1,GW,GTop),9,White,K,0xccd3d4,16);}
    if(!S.Done())return;
    Room(S,V(GX0+12,-54,9),V(GX1-14,54,124),0xfdf6ea,0xd9dedd,[&]{Counter(M,V(GX0+76,-30,9),V(GX0+96,30,62),K,White);GiantBall(M,V(GX0+86,0,62),.24,0,K);});
    {const double Size=N==1?1.3:N==2?1.6:1.9;const V Seat(GX0+66,0,GTop-6);Plinth(S,Seat,70,120*Size,K);GiantBall(M,Seat+V(0,0,10),Size,0,K==Teal?C(Coral):K);S.Lamp(Seat+V(-110,0,70),0xffe2c0,1.2);}
    Canopy(S,V(GX0-62,-78,128),V(GX0+3,78,139),K,White,12,LampWarm);
    Trees(S);
    // Score board, flags, fence along the street, queue rails, snacks.
    {
        const FSpot Board0(M,V(N==3?-300.:PitchHalfX-40,Y*(N==3?620.:PitchHalfY+(N==1?130.:120.)),0),N==3?180-40*Y:Y>0?-90.:90.);const double Z=N==1?116:150;{const FSkin Shell(M,ESurf::Plastic);for(double E:{-70.,70.})Rod(M,V(8,E,-10),V(8,E,Z+60),6,Steel,7);Soft(M,V(8,0,Z+56),{18,206,112},Slate,FRotator::ZeroRotator,4);}
        const FFace F0{V(-1.6,103,Z),V(0,-1,0),V(-1,0,0)};const FSkin Shine(M,ESurf::Glow);PlateOn(M,F0,8,198,8,104,0,0x0f2a3a);FlagPlate(M,F0,46,76,50,33,.8,Flying());FlagPlate(M,F0,160,76,50,33,.8,ForeignFlag(4));
        auto Digit=[&](double A,int D){constexpr int Seg[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};const int B=Seg[D];const double W=9,H=15;auto On=[&](int I,double A0,double A1,double Z0,double Z1){if(B>>I&1)PlateOn(M,F0,A+A0,A+A1,34+Z0,34+Z1,.8,0xffd65a);};On(0,-W,W,H-2,H+2);On(3,-W,W,-H-2,-H+2);On(6,-W,W,-2,2);On(1,-W-2,-W+2,0,H);On(2,-W-2,-W+2,-H,0);On(5,W-2,W+2,0,H);On(4,W-2,W+2,-H,0);};
        Digit(172,2);Digit(146,1);Digit(60,1);Digit(34,7);PlateOn(M,F0,100,106,26,31,.8,0xffd65a);PlateOn(M,F0,100,106,38,43,.8,0xffd65a);S.Lamp(V(-90,0,Z+40),0xd8f0ff,.9);
    }
    for(double E:{-1.,1.}){for(int I=0;I<(N==1?1:3);++I)Fly(S,V(-716,E*(GW+60+I*106),5),N==1?230:260,80,I==1?ForeignFlag(4):Flying());PicketFence(M,V(-524,E*(GW+18),5),V(-524,E*(N==3?470.:720.),5),62,White);const V Lane[2]={V(-640,E*(GW+30),5),V(-560,E*(GW+30),5)};QueueRail(M,MakeArrayView(Lane,2),K);LampPost(S,V(-560,E*(N==1?360:440),5),170,180);BenchSeat(M,V(-590,E*(N==1?240:500),5),180,White,K);}
    IceFreezer(M,V(-600,Y*(GW+96),5),0,K2);Parasol(M,V(-650,Y*(GW+120),5),74,182,K,White);LitterBin(M,V(-580,-Y*(GW+90),5),0,K);ABoard(M,V(-660,-Y*(GW+70),5),0,K,11);
    if(N==1){GiantBall(M,V(-300,Y*150,4),.17,30,K);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I)Lathe(M,V(-306,-Y*(90+I*44),2),{{10,0,K2},{10,2,K2},{6,3,K2},{2,20,K2},{0,21,K2}},9);}
    if(N==2)for(double E:{-1.,1.}){Floodlight(S,V(PitchHalfX+20,E*(PitchHalfY+70),0),330,V::ZeroVector);}
    if(N==3)for(double E:{-1.,1.}){Floodlight(S,V(690,E*690,0),470,V::ZeroVector);Floodlight(S,V(-470,E*690,0),430,V::ZeroVector);}
    if(N>1)for(double E:{-1.,1.})for(double T:{-1.,1.})S.Lamp(V(E*120,T*205,210),0xf4f9ff,1.8);   // their light falls on the grass
    S.Lamp(V(GX0-80,0,110),LampWarm,1.4);S.Lamp(V(BackX+60,0,150),0xfff0d8,1);S.Gift(V(-620,-Y*200,5));
}

void StateMoving(FSite& S,double Time)
{
    switch(S.Kind)
    {
    case Tide::Capitol:{const auto Q=CapitolMast(S);if(S.Level>1){const double Yaw=Lee(S,Q.At,Q.Wide);const FSpot Spot(S.M,Q.At+V(0,0,Q.High-3),Yaw);Banner(S.M,V(0,3,0),Q.Wide,Q.Wide/1.5,Flying(),FMath::Max(0.,Time));}else FlyMoving(S,Q.At,Q.High,Q.Wide,Flying(),Time);break;}
    default:StateTownMoving(S,Time);break;
    }
}
}
