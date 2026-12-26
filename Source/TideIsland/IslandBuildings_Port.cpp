#include "IslandBuildings.h"
#include "IslandCoach.h"
#include "IslandFlag.h"
#include "IslandTraffic.h"

// The waterfront. Fronts look out to sea, foundations reach down the beach.
namespace Tide::Clay::Kit
{
constexpr C SeaTeal=0x2fa6bf,Pile=0x5b7686;

// The working boats of the fleet, a size smaller, bow towards -X.
// They ride the swell in every frame, so each livery is built once and then only moved.
static void FishingBoat(Batch& M,V At,FRotator Turn,double Size,C K,C Trim)
{
    static TMap<uint64,Batch> Ready;check(IsInGameThread());auto& Boat=Ready.FindOrAdd(uint64(K)<<32|uint64(Trim));if(!Boat.Pos.Num()){Boat.Detail=1;Fleet::WorkBoat(Boat,K,Trim);}
    const FSpot Spot(M,At-V(0,0,3),Turn,Size*.63);M.Append(Boat,FTransform::Identity);
}
struct FBerth {V At;double Yaw,Size;C K,Trim;};
constexpr double QuayTop=18,PoolTop=6;
static FBerth BerthAt(const FSite& S,int I)
{
    const double Y=S.Side;constexpr C Hull[]={0x3d8bff,0xf6f8f8,0x12b5a6};return I==0?FBerth{V(-128,-Y*48,PoolTop+4),0,.78,Hull[S.Seed%3],White}:FBerth{V(-124,-Y*156,PoolTop+4),4*Y,.84,Hull[(S.Seed+1)%3],Coral};
}
void FishingDock(FSite& S)
{
    // A steel basin with boats, a hut with a fish on its roof, ice machine, crates, a small crane.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=QuayTop;const double X0=52,X1=218,A=FMath::Min(-Y*26,-Y*226),B=FMath::Max(-Y*26,-Y*226),H=F+(N==1?122:136),Up=N>2?112:0,Bank=Y*(N>2?104:86);S.Reach(H+Up);
    // Quay around three sides of the water.
    {
        const FSkin Slab0(M,ESurf::Concrete);const double W0=FMath::Min(Bank,-Y*238),W1=FMath::Max(Bank,-Y*238);Platform(M,V(-16,-243,-90),V(243,243,F),4,0xcdd5d8,110);Platform(M,V(-243,FMath::Min(Bank,Y*243),-90),V(-14,FMath::Max(Bank,Y*243),F),4,0xcdd5d8,110);
        const FSkin Steel0(M,ESurf::Plastic);RoundBox(M,V(-243,FMath::Min(-Y*243,-Y*232),-90),V(-10,FMath::Max(-Y*243,-Y*232),F),3,2,Pile,Yellow,1);RoundBox(M,V(-243,W0,-90),V(-233,W1,PoolTop+7),2,2,Pile,Yellow,1);
        for(int I=0;I<11;++I){const double E=FMath::Lerp(W0+8,W1-8,I/10.);Soft(M,V(-244,E,-38),{7,13,92},I%2?Pile:Shade(Pile,1.1),FRotator::ZeroRotator,2);}
    }
    if(S.Done()){const FSkin Water(M,ESurf::Glow);const double W0=FMath::Min(Bank,-Y*232),W1=FMath::Max(Bank,-Y*232);Face(M,V(-234,W0,PoolTop),V(-12,W0,PoolTop),V(-12,W1,PoolTop),V(-234,W1,PoolTop),0x2a93b4,0x37aac6,0x37aac6,0x2a93b4);Ripples(M,V(-232,W0,PoolTop),V(-14,W1,PoolTop),16,0x9fe0ee,S.Seed%200);}
    if(S.Done()){for(int I=0;I<4;++I){Tyre(M,V(-16,FMath::Lerp(-Y*206,Bank-Y*34,I/3.),F-9),-V::ForwardVector,8.4);if(I<3)Tyre(M,V(-200+I*66,Bank,F-9),V(0,-Y,0),8.4);}}
    // Hut.
    FMass Q(V(X0,A,F),V(X1,B,H),L.Skin,S.Style==0?C(White):L.Wall,L.Frame);Q.Band=24;Q.BandPaint=S.Style==0?C(Azure):L.Trim;Q.Holes[Front].Add({(A+B)*.5+Y*34,38,106,60,EHole::Open});Q.Holes[Front].Add({(A+B)*.5-Y*58,0,58,104,EHole::Door,S.Style==0?C(Azure):L.Door});for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,46,76,46});Q.Holes[Back].Add({(A+B)*.5,0,84,100,EHole::Shutter,Azure});Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,H),N>2?5:9,S.Style==0?C(White):L.Wall,Azure,0xcdd6d9);
    if(N>2){Storey(S,V(X0+56,A+6,H),V(X1,B-6,H+Up),L.Skin2,L.Wall2,EHole::Slide,2,8,84);Parapet(S,V(X0+56,A+6,0),V(X1,B-6,H+Up),9,L.Wall2,L.Rim,0xcdd6d9);}
    if(!S.Done())return;
    const double Hatch=(A+B)*.5+Y*34;Room(S,V(X0+8,Hatch-52,F+36),V(X0+84,Hatch+52,F+98),0xe6f4f8,0xb9ccd2,[&]{LiveTank(M,V(X0+64,Hatch-24,F+36),0,{26,44,40},1,S.Seed);LiveTank(M,V(X0+64,Hatch+24,F+36),0,{26,44,40},1,S.Seed+1);});
    // Counter of crushed ice with today's catch.
    {const FSkin Shell(M,ESurf::Plastic);const FSpot Slab0(M,V(X0-20,Hatch,F+36),FRotator(-16,0,0));Soft(M,V(0,0,0),{42,112,8},White,FRotator::ZeroRotator,2);Soft(M,V(0,0,5),{36,104,5},0xdff2f8,FRotator::ZeroRotator,2);constexpr C Fish0[]={0x7fa9c4,0xff8a6b,0xa9c4d2,0x5b8bb0};for(int I=0;I<8;++I){const double E=-45+I*13;const C K=Fish0[(I+S.Seed)%4];Worm(M,{{V(-14,E,9),.4,K},{V(-9,E,10),4.4,K},{V(4,E,10),4,K},{V(11,E,9),1.4,K},{V(16,E,9),4,Shade(K,.9)}},6,V(1,1,.7));}}
    const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);Awning(S,Fr.At(Fr.Map(Hatch)-58,106,2),Fr.At(Fr.Map(Hatch)+58,106,2),46,18,Azure,White,7);
    {const double Size=N==1?.98:N==2?1.12:1.26;const V Seat(X0+(N>2?26:58),(A+B)*.5,H-8);SignPosts(M,Seat+V(8,-54*Size,0),Seat+V(8,54*Size,0),26,White);GiantFish(M,Seat+V(0,0,46-28*Size),Size,0,0x3f9be0,0xf4fafc);S.Lamp(Seat+V(-80,0,80),0xa9dcff,1);}
    // Ice machine and a heap of ice, crane, nets, buoys, crates.
    {const double E=Y*(N>2?170:150);const V Lo(120,E-36,F),Hi(196,E+36,F+132);Cabinet(M,Lo,Hi,Front,White,2);{const FSkin Shell(M,ESurf::Plastic);Loop(M,V(Lo.X,Lo.Y,F+100),V(Hi.X,Hi.Y,F+108),3,1.6,1,Azure,Azure);
            // Chute with side cheeks and a rubber flap, the compressor on the roof, a hose on its hook.
            const V O(Lo.X-1,E,F+58);Plaque(M,O+V(0,13,-13),O+V(0,-13,-13),O+V(0,-13,15),O+V(0,13,15),2,0,0,2,1,Steel,nullptr,-V::ForwardVector);Plaque(M,O+V(0,10,-10),O+V(0,-10,-10),O+V(0,-10,12),O+V(0,10,12),1,0,2,2.2,.1,Shadow0,nullptr,-V::ForwardVector);Soft(M,O+V(-13,0,-15),{28,22,1.6},Alu,FRotator(24,0,0),.6);for(double Qs:{-1.,1.})Soft(M,O+V(-12,Qs*11,-11),{27,1.6,9},Alu,FRotator(24,0,0),.6);for(int I=0;I<4;++I)Soft(M,O+V(-3.4,-7.5+I*5,3),{1,4.6,15},Rubber0,FRotator(-9,0,0),.4);
            Condenser(M,V(158,E,Hi.Z+1.6),0,.8);Pipe(M,{V(Hi.X-6,E-37,F+30),V(Hi.X-6,E-40,F+34),V(Hi.X-6,E-40,Hi.Z-10),V(Hi.X-10,E-30,Hi.Z+4),V(Hi.X-20,E-14,Hi.Z+6)},2,Alu,7);}LightBox(S,SideOf(Lo,Hi,Front),36,108,42,22,Azure,White,15);const FSkin Ice(M,ESurf::Glow);for(int I=0;I<16;++I){const double T=I*2.4,R=FMath::Sqrt(I/16.)*30;Soft(M,V(92,E,F+3)+Rad(T,R,FMath::Max(0.,16-R*.5)),{12,11,9},I%3?0xe9f8ff:0xcdeefb,FRotator(I*31,I*53,I*17),2);}}
    {const V O(12,Bank+Y*26,F);const FSkin Metal0(M,ESurf::Plastic);
        // Column with a slewing ring, a box boom lifted by a ram, winch, sheave and hook block.
        const V Tip=O+V(-86,-Y*34,146),Root=O+V(4,Y*1.6,100),Way=(Tip-Root).GetSafeNormal();const double Turn0=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),Up0=FMath::RadiansToDegrees(FMath::Asin(Way.Z));Lathe(M,O,{{19,0,Shade(Steel,.8)},{19,2,Steel},{17.6,3,Steel},{11,3.4,Yellow},{9.6,7,Yellow},{8.6,14,Yellow},{8.6,58,Yellow},{8.6,58,Ink},{8.6,66,Ink},{8.6,66,Yellow},{8.6,76,Yellow},{11,77,Steel},{11.6,81,Steel},{11,84,Steel},{9.4,84,Yellow},{9.4,97,Yellow},{7,99,Yellow},{0,100,Yellow}},16);for(int I=0;I<8;++I)Lathe(M,O+Rad(I*PI/4,14.6,2.6),{{1.5,0,Alu},{1.5,1.8,Alu},{0,2.4,Alu}},6);
        {const FSpot Boom(M,Root,FRotator(Up0,Turn0,0));const double Long=(Tip-Root).Size();Stack(M,{{-6,Long*.62,-4.6,4.6,1.4,-5,Shade(Yellow,.86)},{-6,Long*.62,-4.6,4.6,1.4,5,Yellow}},true);Stack(M,{{Long*.5,Long+3,-3.4,3.4,1.2,-3.6,Shade(Yellow,.9)},{Long*.5,Long+3,-3.4,3.4,1.2,3.6,Shade(Yellow,1.05)}},true);Soft(M,V(Long*.62,0,0),{3,11,12},Ink,FRotator::ZeroRotator,.8);{const FSpot Wheel0(M,V(Long+1,0,-1),FRotator(0,0,-90));Lathe(M,V::ZeroVector,{{5,-2,Steel},{4,-.6,Steel},{4,.6,Steel},{5,2,Steel},{0,2.2,Steel}},12);}for(double Qs:{-1.,1.})Seam(M,{V(4,Qs*4.75,0),V(Long*.55,Qs*4.75,0)},V(0,Qs,0),1.6,Ink);}
        {const V A0=O+V(0,0,54)+V(Way.X,Way.Y,0)*8,B0=FMath::Lerp(Root,Tip,.46)-V(0,0,5);Rod(M,A0,FMath::Lerp(A0,B0,.56),2.9,Ink,9);Rod(M,A0,B0,1.6,Chrome,8);}
        {const FSpot Rear(M,O+V(0,0,90),Turn0);Soft(M,V(-15,0,-2),{16,18,18},Shade(Yellow,.95),FRotator::ZeroRotator,2.4);Louvres(M,FFace{V(-23,8,-10),V(0,-1,0),V(-1,0,0)},1,15,2,14,4,Shade(Yellow,.9));}
        Rod(M,Tip+V(0,0,-4),Tip+V(0,0,-56),.7,Ink,4);Soft(M,Tip+V(0,0,-52),{7,6,11},Yellow,FRotator::ZeroRotator,1.6);Pipe(M,{Tip+V(0,0,-57),Tip+V(3,0,-61),Tip+V(0,0,-64),Tip+V(-3,0,-61.6)},.9,Steel,5);for(double Qs:{-1.,1.})for(double W:{-1.,1.})Rod(M,Tip+V(0,0,-61),Tip+V(Qs*15,W*22,-66),.45,White,3);PlasticCrate(M,O+V(-86,-Y*34,56),12,Coral,0x9fc4d6,S.Seed);}
    {
        const double E=Y*214;{const FSkin Metal0(M,ESurf::Metal);for(double X:{-206.,-52.})Rod(M,V(X,E,F-4),V(X,E,F+92),3,White,5);Rod(M,V(-206,E,F+90),V(-52,E,F+90),2.4,White,5);}{const FSkin Net(M,ESurf::Cloth);for(int I=0;I<4;++I)
        {
            // Net hung up to dry: the sheet is dark, the meshes are lines on both sides of it.
            const double X=-203+I*38,Low=F+20+I%2*10;const C K0=I%2?0x2f9f8a:0x3fb39c;auto On=[&](double A0,double U){return V(X+U*36+FMath::Sin(A0*5+I)*2,E-Y*(3+6*A0)*FMath::Sin(PI*(.1+U*.8))*A0*1.4,FMath::Lerp(F+89,Low+7*FMath::Abs(U-.5),A0)-(1-A0)*5*FMath::Sin(PI*U));};Sheet(M,5,5,On,[&](double A0,double U){return Shade(K0,.62);},V(0,-Y,0),.6,.04,.3);
            const FSkin Knot(M,ESurf::Plastic,.12);for(int J=1;J<12;++J)for(int Way0=0;Way0<2;++Way0){TArray<V,TInlineAllocator<8>> A0;const double U0=J*.166-.5;for(int Qs=0;Qs<=5;++Qs){const double T=Qs/5.,U=Way0?U0+T*.5:U0+.5-T*.5;if(U>=0&&U<=1)A0.Add(On(T,U)+V(0,-Y*.8,0));}if(A0.Num()>1){Seam(M,A0,V(0,-Y,0),.7,Shade(K0,1.25));}}Pipe(M,{On(1,0),On(1,.25),On(1,.5),On(1,.75),On(1,1)},.9,0xe9dcb8,4);
        }}
        const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<9;++I)M.Oval(V(-198+I*18,E-Y*2,F+89),V(5.6,4.2,4.2),I%2?C(White):C(0xff8a3d),9,6);for(int I=0;I<3;++I){const V Qs(-60-I*13,E-Y*13,F+8.4);M.Oval(Qs,V(8.4,8.4,8.8),I%2?C(White):C(0xff8a3d),12,8);Lathe(M,Qs+V(0,0,8),{{2.2,0,Ink},{1.6,3,Ink},{0,3.4,Ink}},7);}
    }
    for(int I=0;I<3;++I)PlasticCrate(M,V(8,A+30+I*36+(Y>0?0:86),F),I*5-4,I%2?C(Yellow):C(Azure),I==1?C(0xff8a6b):C(0x9fc4d6),S.Seed+I);PlasticCrate(M,V(8,A+30+(Y>0?0:86),F+27),6,White,0xd9eef5,S.Seed+5);for(int I=0;I<4;++I){const V O(-22,FMath::Lerp(-Y*210,Bank-Y*14,I/3.),F);Moored(M,O+V(20,0,0),Yellow);}
    {const FSkin Metal0(M,ESurf::Metal);for(double E:{-9.,9.})Rod(M,V(-13,-Y*102+E,PoolTop-8),V(-13,-Y*102+E,F+26),1.8,Yellow,4);for(int I=0;I<3;++I)Rod(M,V(-13,-Y*102-9,PoolTop+I*8),V(-13,-Y*102+9,PoolTop+I*8),1.6,Yellow,4);}
    if(N>1){StringLights(S,V(X0-2,Hatch,H-6),V(-200,Y*214,F+94),28,16);Forklift(M,V(-128,Y*158,F),180,Yellow);PalletStack(M,V(-54,Y*176,F),4,2,2,S.Seed+7);}{const V O(-226,Y*150,F);const FSkin Metal0(M,ESurf::Plastic);Rod(M,O,O+V(0,0,128),3.6,White,6);const FSkin Shine(M,ESurf::Glow);Soft(M,O+V(-8,0,128),{26,14,6},0xfff2d0,FRotator::ZeroRotator,2);S.Lamp(O+V(-20,0,100),0xfff0d0,1);RubberRing(M,O+V(-5,0,62),13,4.6,Coral,White,FRotator(90,0,0));}
    S.Lamp(V(X0-50,Hatch,F+84),LampWarm,1.1);S.Lamp(V(-120,-Y*100,60),0x9fdcff,.7);
}

static void WaterWalk(FSite& S)
{
    // The same boards over open water: level with the decks (Z=0), arms towards whatever it joins, rails and light everywhere else. Alone it is a platform with a ladder.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double W=104,Far=249.5,SeaZ=-64;const int J=Joins;const C Rail=S.Style==2||S.Style==4?C(0x4a565e):C(White),Wood0=S.Style==4?C(0xb98258):S.Style==2?C(0xb9a58c):C(0xd3a673);S.Trace=0;const bool Fr=J>>Front&1,Bk=J>>Back&1,Lf=J>>Left&1,Rt=J>>Right&1;
    const int Ways=Fr+Bk+Lf+Rt;const double E=Ways<2?168:W,X0=Fr?-Far:-E,X1=Bk?Far:E;
    auto Pile0=[&](double X,double Q){const double Low=S.Lift(X,Q)-24;const FSkin Post0(M,ESurf::Wood);Pipe(M,{V(X,Q,Low),V(X,Q,-8)},7.4,0x8a6a4a,8);const FSkin Ring0(M,ESurf::Plastic);Lathe(M,V(X,Q,SeaZ-6),{{8.8,0,White},{8.8,13,White}},8);};
    for(double A:{-1.,1.})for(double B:{-1.,1.})Pile0(A*(E-16),B*(E-16));if(Fr)for(double B:{-1.,1.})Pile0(-226,B*(W-16));if(Bk)for(double B:{-1.,1.})Pile0(226,B*(W-16));if(Lf)for(double B:{-1.,1.})Pile0(B*(W-16),-226);if(Rt)for(double B:{-1.,1.})Pile0(B*(W-16),226);
    if(!S.Done()){const FSkin Beam(M,ESurf::Wood);for(double Q:{-W+16,W-16})Soft(M,V((X0+X1)*.5,Q,-8),{(X1-X0)*FMath::Max(.2,S.Grow),10,10},Shade(Wood0,.8),FRotator::ZeroRotator,1.4);S.Bulk+=V(-90,-90,0);S.Bulk+=V(90,90,40);return;}
    auto Boards=[&](double A0,double A1,double Half,bool Turned){{const FSkin Beam(M,ESurf::Wood);for(double Q:{-Half+18,Half-18})Soft(M,Turned?V(Q,(A0+A1)*.5,-11):V((A0+A1)*.5,Q,-11),Turned?V(12,A1-A0-2,9):V(A1-A0-2,12,9),Shade(Wood0,.66),FRotator::ZeroRotator,1.4);}const FSkin Skin0(M,ESurf::Wood,0,Turned?V::ForwardVector:V::RightVector);const int Count=FMath::Max(1,FMath::RoundToInt((A1-A0)/19.));const double Step=(A1-A0)/Count;for(int I=0;I<Count;++I){const double At=A0+(I+.5)*Step;Soft(M,Turned?V(0,At,-3.5):V(At,0,-3.5),Turned?V(Half*2,Step-1.6,7):V(Step-1.6,Half*2,7),Vary(Wood0,I+(Turned?40:0),1,S.Seed,.05),FRotator::ZeroRotator,1.4);}};
    if(E>W){Boards(-E,E,E,false);if(Fr)Boards(X0,-E,W,false);if(Bk)Boards(E,X1,W,false);if(Lf)Boards(-Far,-E,W,true);if(Rt)Boards(E,Far,W,true);}
    else{Boards(X0,X1,W,false);if(Lf)Boards(-Far,-W,W,true);if(Rt)Boards(W,Far,W,true);}
    // Rail along every edge nobody walks across.
    auto Edge=[&](V A,V B){const double Len=(B-A).Size();if(Len<8)return;const V Dir=(B-A)/Len;{const FSkin Trim(M,ESurf::Plastic);Rod(M,A-V(0,0,3),B-V(0,0,3),5.4,Shade(Rail,.92),6);}Neon(M,{A-V(0,0,11),B-V(0,0,11)},2.4,0xffe6b8);const FSkin Metal0(M,ESurf::Plastic);const int Posts=FMath::Max(1,FMath::RoundToInt(Len/76));for(int I=0;I<=Posts;++I){const V Q=FMath::Lerp(A,B,double(I)/Posts);Rod(M,Q,Q+V(0,0,48),2.8,Rail,5);}Rod(M,A+V(0,0,48)-Dir*2,B+V(0,0,48)+Dir*2,3.2,Rail,6);Flap(M,A+V(0,0,43),B+V(0,0,43),B+V(0,0,7),A+V(0,0,7),0xb7dfec);};
    const double G=E-3,H=W-3;for(double Q:{-1.,1.})
    {
        const bool Side0=Q<0?Lf:Rt;if(Side0){Edge(V(-H,Q*Far,0),V(-H,Q*G,0));Edge(V(H,Q*Far,0),V(H,Q*G,0));if(E>W){Edge(V(-G,Q*G,0),V(-H,Q*G,0));Edge(V(H,Q*G,0),V(G,Q*G,0));}}else Edge(V(-G,Q*G,0),V(G,Q*G,0));
        const bool End0=Q<0?Fr:Bk;if(End0){Edge(V(Q*Far,-H,0),V(Q*G,-H,0));Edge(V(Q*Far,H,0),V(Q*G,H,0));if(E>W){Edge(V(Q*G,-G,0),V(Q*G,-H,0));Edge(V(Q*G,H,0),V(Q*G,G,0));}}else if(E>W&&Q>0){Edge(V(Q*G,-G,0),V(Q*G,-26,0));Edge(V(Q*G,26,0),V(Q*G,G,0));const FSkin Metal0(M,ESurf::Metal);for(double T:{-14.,14.})Pipe(M,{V(G-16,T,0),V(G-16,T,40),V(G+2,T,42),V(G+9,T,20),V(G+9,T,-92)},2.6,Alu,6);for(int I=0;I<6;++I)Soft(M,V(G+9,0,-14-I*15),{9,26,3},I%2?C(White):C(Pale),FRotator::ZeroRotator,1);}else Edge(V(Q*G,-G,0),V(Q*G,G,0));
    }
    // Lamps, a bench, a ring, a telescope at the end.
    for(int I=0;I<(Ways<3?2:1);++I){const double A=I?-1:1;const V Q(A*(E-10),-A*Y*(E-10),0);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,150),3,Rail,6);Soft(M,Q+V(-A*12,0,150),{34,12,6},Rail,FRotator::ZeroRotator,2);const FSkin Shine(M,ESurf::Glow);Soft(M,Q+V(-A*14,0,146),{24,8,3},0xfff2d4,FRotator::ZeroRotator,1);S.Lamp(Q+V(-A*20,0,110),0xfff0d0,1);}
    if(Ways<2){BenchSeat(M,V(-E+74,Y*(E-22),0),-90*Y,Panel);if(N>1)BenchSeat(M,V(E-80,Y*(E-22),0),-90*Y,Panel);PotPlant(M,V(-E+20,-Y*(E-24),0),1.2,White,Palm,S.Seed);RubberRing(M,V(E-6,Y*70,28),13,4.6,Coral,White,FRotator(90,0,0));{const V Q(E-34,-Y*60,0);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,Q,{{13,0,Teal},{11,4,Teal},{4,8,Teal},{4,52,Teal},{8,56,Teal},{0,58,Teal}},9);const FSpot Eye(M,Q+V(0,0,66),FRotator(6,0,0));Soft(M,V::ZeroVector,{44,30,20},Teal,FRotator::ZeroRotator,6);for(double T:{-8.,8.})Rod(M,V(18,T,1),V(32,T,1),7,Ink,9);}
        if(N>1){const V P0(-E+30,-120,176),P1(E-60,-120,196),P2(E-60,120,176),P3(-E+30,120,200);ShadeSail(M,P0,P1,P2,P3,16,White);const FSkin Metal0(M,ESurf::Plastic);for(const V& Q:{P0,P1,P2,P3})Rod(M,V(Q.X,Q.Y,0),Q,4,Rail,7);}}
    else if(Ways==2&&N>1)Planter(M,V(Y*(W-20),Fr&&Bk?Y*(W-20):-Y*(W-20),0),{44,28,28},0,White,Reeds,S.Seed);
    if(N>2)for(int I=0;I<6;++I)S.Blink(V(-E+20+I*(E*2-40)/5,(I%2?1:-1)*(E-4),4),3.6,0x9feaff,I*.16);
    S.Gift(V(20,Y*36,0));
}
void SeaWalk(FSite& S)
{
    // Boards follow the slope down to a round lookout. Glass rail, light under the edge.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double W=104,Lift0=10;const double R=N==1?122:134,Cx=-112;const C Rail=S.Style==2||S.Style==4?C(0x4a565e):C(White),Wood0=S.Style==4?C(0xb98258):S.Style==2?C(0xb9a58c):C(0xd3a673);S.Trace=0;
    if(Coast(S.Island,MiddleOf(S.Place))<.6){WaterWalk(S);return;}
    if(!S.Done()){const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<4;++I)for(double E:{-W+10,W-10}){const V Q=S.Floor(-160+I*110,E,0);Rod(M,Q-V(0,0,30),Q+V(0,0,FMath::Max(8.,34*S.Grow)),6,Steel,7);}S.Bulk+=V(-120,-90,0);S.Bulk+=V(120,90,50);return;}
    auto Half=[&](double X){const double D=X-Cx;const double Disc0=FMath::Abs(D)<R?FMath::Sqrt(R*R-D*D):0;return FMath::Min(238.,FMath::Max(X>Cx+20?W:0.,Disc0));};
    // Boards run across, each at the height of the ground below it.
    {const FSkin Skin0(M,ESurf::Wood,0,V::RightVector);constexpr double Step=19;const int Count=int((243-(Cx-R))/Step);for(int I=0;I<Count;++I){const double X=Cx-R+(I+.5)*Step,H=Half(X);if(H<14)continue;const double ZL=S.Lift(X,-H*.8),ZR=S.Lift(X,H*.8),Roll=FMath::RadiansToDegrees(FMath::Atan2(ZR-ZL,H*1.6));Soft(M,V(X,0,(ZL+ZR)*.5+Lift0-3),{Step-1.6,H*2,7},Vary(Wood0,I,1,S.Seed,.05),FRotator(0,0,-Roll),1.4);}}
    // Edge path: straight sides and the round end.
    TArray<V,TInlineAllocator<48>> Rim;const double Join=FMath::Acos(FMath::Clamp(W/R,0.,1.));auto Put=[&](double X,double E){Rim.Add(S.Floor(FMath::Clamp(X,-243.,243.),FMath::Clamp(E,-243.,243.),Lift0));};
    for(int I=0;I<4;++I)Put(FMath::Lerp(240.,Cx+R*FMath::Sin(Join)+8,I/3.),-W);const double A0=-PI*.5+Join,A1=PI*.5-Join;constexpr int Arc=22;for(int I=0;I<=Arc;++I){const double T=FMath::Lerp(A0,-2*PI+A1,double(I)/Arc);Put(Cx+FMath::Cos(T)*R,FMath::Sin(T)*R);}for(int I=0;I<4;++I)Put(FMath::Lerp(Cx+R*FMath::Sin(Join)+8,240.,I/3.),W);
    {const FSkin Edge(M,ESurf::Plastic);Pipe(M,Rim,6,Shade(Rail,.92),6);}{TArray<V,TInlineAllocator<48>> Led=Rim;for(V& Q:Led)Q.Z-=8;Neon(M,Led,2.4,0xffe6b8);}
    {
        const FSkin Metal0(M,ESurf::Plastic);TArray<V,TInlineAllocator<48>> Top=Rim;for(V& Q:Top)Q.Z+=48;Pipe(M,Top,3.2,Rail,6);for(int I=0;I<Rim.Num();I+=(I<4||I>Rim.Num()-5)?1:2)Rod(M,Rim[I],Rim[I]+V(0,0,48),2.8,Rail,5);
    }
    {const FSkin Clear(M,ESurf::Plastic);for(int I=0;I+1<Rim.Num();++I)Flap(M,Rim[I]+V(0,0,43),Rim[I+1]+V(0,0,43),Rim[I+1]+V(0,0,7),Rim[I]+V(0,0,7),0xb7dfec);}
    // Piles.
    {const FSkin Metal0(M,ESurf::Metal);for(int I=2;I<Rim.Num()-1;I+=3){const V In=Rim[I]+(V(Cx,0,Rim[I].Z)-Rim[I]).GetSafeNormal2D()*12;Rod(M,V(In.X,In.Y,In.Z-120),V(In.X,In.Y,In.Z-4),7,Steel,7);}}
    // Telescopes at the rail, benches, lamps, planters.
    for(double E:{-1.,1.}){if(E*Y>0&&N<2)continue;const V Q=S.Floor(Cx-R*.72,E*R*.52,Lift0);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,Q,{{13,0,Teal},{11,4,Teal},{4,8,Teal},{4,52,Teal},{8,56,Teal},{0,58,Teal}},9);const FSpot Eye(M,Q+V(0,0,66),FRotator(6,180-E*24,0));Soft(M,V(0,0,0),{44,30,20},Teal,FRotator::ZeroRotator,6);for(double T:{-8.,8.}){Rod(M,V(18,T,1),V(32,T,1),7,Ink,9);Rod(M,V(-20,T,1),V(-30,T,1),5,Ink,8);}}
    BenchSeat(M,S.Floor(120,-Y*(W-26),Lift0),90*Y,Panel);if(N>1)BenchSeat(M,S.Floor(20,Y*(W-26),Lift0),-90*Y,Panel);Planter(M,S.Floor(206,Y*(W-22),Lift0),{70,30,28},0,White,Reeds,S.Seed);
    for(int I=0;I<(N==1?2:3);++I){const V Q=S.Floor(190-I*150,I%2?-W+8:W-8,Lift0);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,150),3,Rail,6);Soft(M,Q+V(0,(I%2?1:-1)*12,150),{12,34,6},Rail,FRotator::ZeroRotator,2);const FSkin Shine(M,ESurf::Glow);Soft(M,Q+V(0,(I%2?1:-1)*14,146),{8,24,3},0xfff2d4,FRotator::ZeroRotator,1);S.Lamp(Q+V(0,(I%2?1:-1)*20,110),0xfff0d0,1);}
    if(N>1)
    {
        // White sail over half of the lookout.
        const V P0=S.Floor(Cx+66,-86,0)+V(0,0,196),P1=S.Floor(Cx+66,86,0)+V(0,0,176),P2=S.Floor(Cx-74,72,0)+V(0,0,206),P3=S.Floor(Cx-74,-72,0)+V(0,0,170);ShadeSail(M,P0,P1,P2,P3,16,White);const FSkin Metal0(M,ESurf::Plastic);for(const V& Q:{P0,P1,P2,P3})Rod(M,V(Q.X,Q.Y,S.Lift(Q.X,Q.Y)),Q,4,Rail,7);
    }
    if(N>2){for(int I=0;I<3;++I){const double X=196-I*92;TArray<V,TInlineAllocator<12>> Hoop0;for(int J=0;J<=10;++J){const double T=J*PI/10;Hoop0.Add(V(X,-FMath::Cos(T)*(W+4),S.Lift(X,0)+Lift0+FMath::Sin(T)*188));}{const FSkin Metal0(M,ESurf::Plastic);Pipe(M,Hoop0,4.4,Rail,6);}for(V& Q:Hoop0)Q+=V(-5,0,-3);Neon(M,Hoop0,2.4,I%2?0x9feaff:0xffe0a8);}for(int I=0;I<10;++I)S.Blink(S.Floor(Cx+FMath::Cos(I*PI/5)*(R-6),FMath::Sin(I*PI/5)*(R-6),Lift0+2),3.6,0x9feaff,I*.1);}
    S.Gift(S.Floor(Cx,Y*36,Lift0));
}

void Lighthouse(FSite& S)
{
    // Slim white tower with coral bands. The lantern sits at Z 589 to 661, the light beam starts there.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;const C Band=S.Style==1?L.Wall:S.Style==2?C(0x3f4b55):S.Style==3?C(Teal):S.Style==4?C(Clinker):C(Coral);S.Trace=0;constexpr double Floor0=560;
    Pavement(S,-243,243,-243,243,0xe3e6e4,0xd3d9d9,2,54);{const FSkin Slab0(M,ESurf::Concrete);Lathe(M,V::ZeroVector,{{168,-90,0xc3ccd0},{168,4,0xd9dfe1},{160,14,0xeef1f1},{0,14,0xeef1f1}},32);}
    const double Tall=S.Done()?Floor0:S.Stage==0?26:FMath::Lerp(60.,Floor0-40.,S.Grow);auto R=[&](double Z){return 41+34*FMath::Pow(1-Z/Floor0,2.1);};
    {const FSkin Coat(M,S.Done()?ESurf::Paint:ESurf::Concrete);TArray<FTurn,TInlineAllocator<32>> T;const double Cuts[]={12,86,150,214,278,342,406,470,520,560};for(int I=0;I<9;++I){const double Z0=Cuts[I],Z1=FMath::Min(Cuts[I+1],Tall);if(Z0>=Tall)break;const C K=!S.Done()?C(0xb9c0c2):I%2?Band:C(White);T.Add({R(Z0),Z0,K});T.Add({R(Z1),Z1,K});}T.Add({0,Tall+.2,White});Lathe(M,V::ZeroVector,T,24);}
    S.Bulk+=V(-80,-80,0);S.Bulk+=V(80,80,S.Done()?90:110);if(!S.Done())return;
    // Windows climb round the tower.
    for(int I=0;I<6;++I){const double Z=132+I*66,A=PI+(-.62+I*.34)*Y,Rr=R(Z);const V O=Rad(A,Rr-3,Z);const FSpot Slot(M,O,FMath::RadiansToDegrees(A)+180);const FFace F0{V(-1.5,0,-22),V(0,-1,0),V(-1,0,0)};{const FSkin Shell(M,ESurf::Plastic);Plaque(M,F0,-13,13,0,44,11,-5,3.4,1.2,White);Plaque(M,F0,-9.4,9.4,3.6,40.4,8.6,3,3.5,.2,Shade(Ink,1.2));Soft(M,F0.At(0,-1.4,3.4),{9,31,3.6},Shade(White,.94),FRotator::ZeroRotator,1.2);}{const FSkin Shine(M,ESurf::Glass);Plaque(M,F0,-8.4,8.4,4.6,39.4,7.8,3,4,.2,Pane);}const FSkin Shell(M,ESurf::Plastic);Soft(M,F0.At(0,22,4.2),{1.4,1.8,35},White,FRotator::ZeroRotator,.5);Soft(M,F0.At(0,24,4.2),{1.4,17,1.8},White,FRotator::ZeroRotator,.5);}
    // Joints between the lifts of the shaft, a lightning rod down its back, brackets under the gallery, a hand line for the painters.
    {const FSkin Coat(M,ESurf::Paint);for(double Z=118;Z<530;Z+=32){TArray<V,TInlineAllocator<28>> Ring;for(int I=0;I<=24;++I)Ring.Add(Rad(I*PI/12,R(Z)+.2,Z));const int Lift=Z<150?1:int((Z-86)/64)+1;Seam(M,Ring,V::ZeroVector,1,Shade(Lift%2?Band:C(White),.86));}const FSkin Shell(M,ESurf::Plastic);TArray<V,TInlineAllocator<16>> Wire;for(int I=0;I<=12;++I){const double Z=FMath::Lerp(20.,536.,I/12.);Wire.Add(Rad(.35,R(Z)+2,Z));}Pipe(M,Wire,.9,Steel,5);for(int I=0;I<14;++I){const double A=(I+.5)*PI/7;Rod(M,Rad(A,R(500)+1,516),Rad(A,64,555),2.2,White,6);}}
    // Gallery, lantern, dome.
    {
        const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{42,534,White},{62,554,White},{74,558,White},{74,568,Band},{71,570,0xdfe5e6},{0,570,0xdfe5e6}},28);for(int I=0;I<14;++I){const V Q=Rad(I*PI/7,70,568);Rod(M,Q,Q+V(0,0,32),2,White,7);Lathe(M,Q+V(0,0,2),{{4,0,Shade(White,.85)},{4,1.4,White},{2,2,White}},8);}for(int I=0;I<28;++I)Rod(M,Rad(I*PI/14+.11,70,570),Rad(I*PI/14+.11,70,600),.7,White,4);for(double Z:{584.,600.}){TArray<V,TInlineAllocator<30>> Ring;for(int I=0;I<=28;++I)Ring.Add(Rad(I*PI/14,70,Z));Pipe(M,Ring,Z>590?2.8:1.7,White,5);}
        for(int I=0;I<8;++I){const double A=I*PI/4+.2;Rod(M,Rad(A,43,570),Rad(A,43,664),2.6,White,5);}Lathe(M,V::ZeroVector,{{47,570,White},{47,586,White},{44,587,White}},24);Lathe(M,V::ZeroVector,{{54,660,Band},{56,664,Band},{50,674,Band},{36,692,Shade(Band,1.05)},{16,704,Shade(Band,1.08)},{5,708,White},{5,716,White},{0,718,White}},24);Rod(M,V(0,0,716),V(0,0,752),1.8,Steel,5);
        const FSkin Clear(M,ESurf::Glow);Lathe(M,V::ZeroVector,{{17,589,0xffe9a8},{27,606,0xfff4cf},{29,625,0xfffae6},{27,644,0xfff4cf},{17,660,0xffe9a8}},16);
    }
    S.Lamp(V(0,0,625),0xfff0c4,1.6);S.Blink(V(0,0,756),4.6,0xff5b4a,0);
    // Round visitor room at the foot. Level two adds a roof terrace, level three a second ring.
    {
        const double High=N==1?116:126,Rr=N==1?122:138;{const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{Rr+12,High-8,White},{Rr+16,High-4,White},{Rr+16,High+4,Band},{Rr+12,High+8,White},{0,High+8,0xdde3e4}},32);}
        for(int I=0;I<20;++I){const double A=I*2*PI/20,B=(I+1)*2*PI/20;const bool Solid=I%5==4;auto Q=[&](double T,double Z,double D=0){return Rad(T,Rr+D,Z);};if(Solid){const FSkin Coat(M,ESurf::Paint);Face(M,Q(A,14),Q(B,14),Q(B,High-6),Q(A,High-6),White);}else{const FSkin Clear(M,ESurf::Glass);Face(M,Q(A,24),Q(B,24),Q(B,High-6),Q(A,High-6),Pane);const FSkin Foot0(M,ESurf::Paint);Face(M,Q(A,12,2),Q(B,12,2),Q(B,26,2),Q(A,26,2),Band);}const FSkin Post0(M,ESurf::Plastic);Rod(M,Q(A,12,2),Q(A,High-4,2),2.4,White,4);}
        {const FSkin Shine(M,ESurf::Glow);Lathe(M,V::ZeroVector,{{Rr+8,High-9,LampWarm},{Rr+3,High-10,LampWarm}},32);}
        if(N>1){for(int I=0;I<20;++I){const double A=I*PI/10,B=(I+1)*PI/10;Railing(M,Rad(A,Rr+4,High+8),Rad(B,Rr+4,High+8),40,White,1,0xb7dfec);}for(int I=0;I<(N>2?3:2);++I){const double A=PI+(I-.8)*.62*Y;const FSpot Set0(M,Rad(A,Rr-28,High+8),FMath::RadiansToDegrees(A));TableSet(M,V::ZeroVector,0,White,Teal,2,2);Parasol(M,V(4,0,0),50,132,Band,White);}}
        const FSpot Entry(M,V(-Rr-1,0,12));const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-4,0,52),{14,64,104},Band,FRotator::ZeroRotator,4);{const FSkin Clear(M,ESurf::Glass);for(double E:{-1.,1.})Soft(M,V(-11,E*13.6,48),{4,25,90},Pane,FRotator::ZeroRotator,1);}Soft(M,V(-34,0,108),{70,92,8},White,FRotator::ZeroRotator,3);{const FSkin Shine(M,ESurf::Glow);Soft(M,V(-34,0,103),{56,78,2},LampWarm,FRotator::ZeroRotator,.6);}S.Lamp(V(-40,0,84),LampWarm,1.2);
    }
    if(N>2)for(int I=0;I<16;++I)S.Blink(Rad(I*PI/8,R(150)+3,150),4,0xffe2a8,I/16.);
    // Anchor on a block, bench to the sea, flag, telescope.
    {const V Q=S.Floor(-196,-Y*176,4);{const FSkin Slab0(M,ESurf::Concrete);Soft(M,Q+V(0,0,8),{64,64,22},0xeef1f1,FRotator::ZeroRotator,4);}const FSpot Lean(M,Q+V(0,0,18),FRotator(0,Y*18,Y*10),.62);GiantAnchor(M,V::ZeroVector,1,0,Band==White?C(Ink):C(0x3f4b55));}
    BenchSeat(M,S.Floor(-206,Y*110,4),0,White,Band);Planter(M,S.Floor(-196,Y*196,4),{90,34,30},0,White,Reeds,S.Seed);{const V Q=S.Floor(-224,Y*40,4);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,Q,{{12,0,Teal},{4,7,Teal},{4,52,Teal},{0,54,Teal}},8);Soft(M,Q+V(0,0,62),{40,26,18},Teal,FRotator(6,0,0),5);}ABoard(M,S.Floor(-222,-Y*70,4),0,Band,6);PotPlant(M,S.Floor(186,Y*186,4),1.6,White,Palm,S.Seed);PotPlant(M,S.Floor(186,-Y*186,4),1.4,White,Palm,S.Seed+1);
}

void FerryTerminal(FSite& S)
{
    // Glass hall under a lifted white roof, ticket gates, a covered gangway running out to the ship.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=14;constexpr C Navy=0x2f6fd6;const double X0=20,X1=214,W=N==1?196:214,H=N==1?150:N==2?166:184;S.Reach(H);const C Tint=S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Panel):S.Style==4?C(Clinker):Navy;
    {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(-243,-243,-90),V(243,243,4),4,2,0xbcc6ca,0xd6dddf,2);}Pavement(S,-243,243,-243,243,0xdde2e4,0xc3ced2,2,60);Footing(S,V(X0,-W,F),V(X1,W,F),8,0xe6eaeb);
    FMass Q(V(X0,-W,F),V(X1,W,H),S.Style>2?L.Skin:EWall::Render,S.Style>2?L.Wall:C(White),L.Frame);Q.Round=16;Q.Holes[Front].Add({0,0,2*W-56,H-F-18,EHole::Store,0,0});for(int D:{Left,Right}){Q.Holes[D].Add({X0+76,10,116,H-F-36,EHole::Slide});Q.Holes[D].Add({X1-44,48,50,56});}for(int I=0;I<3;++I)Q.Holes[Back].Add({(I-1)*120.,I==1?0.:40.,86,I==1?120.:70.,I==1?EHole::GlassDoor:EHole::Window});Raise(S,Q);
    // Roof: one thick white sheet, arched like a shell.
    const double RA=FMath::Min(W+30,245.),RX0=X0-74,RX1=FMath::Min(X1+16,244.);auto Dip=[&](double X,double E){const double T=E/RA,U=(X-RX0)/(RX1-RX0);return H+14+(1-T*T)*(N==1?44:58)+(1-U)*16;};
    if(S.Stage>=2)
    {
        constexpr int NY=16,NX=3;const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);auto Px=[&](int I){return FMath::Lerp(RX0,RX1,double(I)/NX);};auto Py=[&](int J){return FMath::Lerp(-RA,RA,double(J)/NY);};
        for(int Under=0;Under<2;++Under){const int Base=M.Pos.Num();for(int J=0;J<=NY;++J)for(int I=0;I<=NX;++I){const double X=Px(I),E=Py(J);const V Nn=V(-(Dip(X+4,E)-Dip(X-4,E))/8,-(Dip(X,E+4)-Dip(X,E-4))/8,1).GetSafeNormal()*(Under?-1:1);M.Vertex(V(X,E,Dip(X,E)-(Under?14:0)),Nn,Under?C(0xe0c49a):Vary(White,J/2,I,S.Seed,.012));}for(int J=0;J<NY;++J)for(int I=0;I<NX;++I){const int A=Base+J*(NX+1)+I;if(Under){M.TriangleIndex(A,A+NX+2,A+1);M.TriangleIndex(A,A+NX+1,A+NX+2);}else{M.TriangleIndex(A,A+1,A+NX+2);M.TriangleIndex(A,A+NX+2,A+NX+1);}}}
        auto Edge=[&](V A,V B){Face(M,V(A.X,A.Y,Dip(A.X,A.Y)-14),V(B.X,B.Y,Dip(B.X,B.Y)-14),V(B.X,B.Y,Dip(B.X,B.Y)),V(A.X,A.Y,Dip(A.X,A.Y)),Tint);};for(int J=0;J<NY;++J){Edge(V(RX0,Py(J+1),0),V(RX0,Py(J),0));Edge(V(RX1,Py(J),0),V(RX1,Py(J+1),0));}for(int I=0;I<NX;++I){Edge(V(Px(I),-RA,0),V(Px(I+1),-RA,0));Edge(V(Px(I+1),RA,0),V(Px(I),RA,0));}
    }
    if(N>2)
    {
        // Harbour control: a round tower through the roof.
        const V O(158,Y*142,0);const double Z=H+150;const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);Lathe(M,O,{{34,H-20,White},{30,Z,White},{52,Z+14,White},{54,Z+20,Tint},{52,Z+24,Tint}},20);
        if(S.Done()){{const FSkin Clear(M,ESurf::Glass);Lathe(M,O,{{50,Z+24,Pane},{58,Z+62,Pane}},20);}{const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<10;++I)Rod(M,O+Rad(I*PI/5,51,Z+24),O+Rad(I*PI/5,59,Z+62),2,White,4);Lathe(M,O,{{66,Z+62,Tint},{68,Z+66,White},{66,Z+74,White},{0,Z+80,0xdfe5e7}},20);Rod(M,O+V(0,0,Z+78),O+V(0,0,Z+124),2,White,5);Soft(M,O+V(0,0,Z+92),{6,54,7},White,FRotator(0,24,0),2);}S.Blink(O+V(0,0,Z+128),4.6,0xff5b4a,0);S.Lamp(O+V(-90,0,Z+40),0xeaf4ff,.8);}
    }
    if(!S.Done())return;RoofSheet(M,RX0,RX1,-RA,RA,Dip,14,Tint);
    Parapet(S,V(X0,-W,0),V(X1,W,H+1),3,White,White,0xc7d0d3,16);
    {const FSkin Clear(M,ESurf::Glass);auto Fill=[&](V A,V B,int Cells){for(int I=0;I<Cells;++I){const V P0=FMath::Lerp(A,B,double(I)/Cells),P1=FMath::Lerp(A,B,double(I+1)/Cells);Face(M,V(P0.X,P0.Y,H-2),V(P1.X,P1.Y,H-2),V(P1.X,P1.Y,Dip(P1.X,P1.Y)-13),V(P0.X,P0.Y,Dip(P0.X,P0.Y)-13),Pane);}};const double E=9;Fill(V(X0+E,W-E,0),V(X0+E,-W+E,0),10);Fill(V(X1-E,-W+E,0),V(X1-E,W-E,0),8);Fill(V(X0+E,-W+E,0),V(X1-E,-W+E,0),3);Fill(V(X1-E,W-E,0),V(X0+E,W-E,0),3);}
    {TArray<V,TInlineAllocator<20>> Led;for(int J=0;J<=16;++J){const double E=FMath::Lerp(-RA,RA,J/16.);Led.Add(V(RX0+2,E,Dip(RX0,E)-17));}Neon(M,Led,3,0xffedc8);const FSkin Metal0(M,ESurf::Plastic);for(double E:{-W+20,-W*.42,W*.42,W-20})Rod(M,V(RX0+22,E,2),V(RX0+22,E,Dip(RX0+22,E)-12),5,White,8);}
    // Hall: benches, a departure board, plants.
    const V In(X0+12,-W+34,F+1),Out(X0+142,W-34,H-10);Room(S,In,Out,0xf6f4ee,0xcfd6d6,[&]
    {
        for(int I=0;I<4;++I){const double E=(I-1.5)*88;for(int J=0;J<3;++J){Soft(M,V(X0+64,E-22+J*22,F+20),{20,19,6},Tint,FRotator::ZeroRotator,2);Soft(M,V(X0+75,E-22+J*22,F+36),{5,19,28},Tint,FRotator(-8,0,0),2);}Rod(M,V(X0+66,E-30,F+12),V(X0+66,E+30,F+12),2.4,Steel,4);}
        const FFace B=InnerWall(In,Out,Back);const double Mid=(Out.Y-In.Y)*.5;Pillow(M,B,Mid-86,Mid+86,54,112,0,3,1.4,Ink);for(int R=0;R<4;++R){Pillow(M,B,Mid-78,Mid-62,64+R*11,71+R*11,3,4,.8,R%2?C(Yellow):C(0x7fe0a0));Pillow(M,B,Mid-54,Mid+20-R*9,64+R*11,71+R*11,3,4,.8,0xd9f0ff);Pillow(M,B,Mid+40,Mid+76,64+R*11,71+R*11,3,4,.8,0x8fc8ff);}for(double E:{-1.,1.})PotPlant(M,V(X0+110,E*(W-60),F+1),1.2,White,Palm,S.Seed+int(E));
    });
    // Ticket gates and the gangway down to the water.
    const double Gx=-52;const int Gates=N==1?3:4;for(int I=0;I<=Gates;++I){const double E=(I-Gates*.5)*40;const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(Gx-26,E-6,4),V(Gx+26,E+6,58),5,3,Tint,White);const FSkin Shine(M,ESurf::Glow);Soft(M,V(Gx-16,E,59.4),{14,9,2},I==Gates?0xff6b5b:0x6fe6a0,FRotator::ZeroRotator,.6);if(I<Gates){const FSkin Clear(M,ESurf::Plastic);for(double Leaf0:{-1.,1.})Soft(M,V(Gx,E+20+Leaf0*7,36),{3,12,30},0xffb0a4,FRotator::ZeroRotator,1);}}
    {
        const double Wd=N==1?46:56;auto Base=[&](double X){return S.Lift(X,0)*.8+FMath::GetMappedRangeValueClamped(FVector2D(-243,-84),FVector2D(26,8),X);};const int Seg=5;for(int I=0;I<Seg;++I){const double A=FMath::Lerp(-86.,-243.,double(I)/Seg),B=FMath::Lerp(-86.,-243.,double(I+1)/Seg);{const FSkin Deck0(M,ESurf::Metal);Face(M,V(B,-Wd,Base(B)),V(A,-Wd,Base(A)),V(A,Wd,Base(A)),V(B,Wd,Base(B)),0xb4c1c6);}{const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){const V Q0(A,E*Wd,Base(A)),Q1(B,E*Wd,Base(B)),Up(0,0,50);Rod(M,Q0,Q0+V(0,0,118),2.8,White,5);Rod(M,Q0+Up,Q1+Up,2.8,White,5);Flap(M,Q0+V(0,0,44),Q1+V(0,0,44),Q1+V(0,0,6),Q0+V(0,0,6),0xb7dfec);const V L0=Q0-V(0,0,16),L1=Q1-V(0,0,16);if(E<0)Face(M,L1,L0,Q0,Q1,Tint);else Face(M,L0,L1,Q1,Q0,Tint);}}
            const FSkin Roof0(M,ESurf::Plastic);auto Bow=[&](double X,double S0){const double T=S0*PI;return V(X,-FMath::Cos(T)*(Wd+8),Base(X)+112+FMath::Sin(T)*24);};Sheet(M,1,14,[&](double S0,double U){return Bow(FMath::Lerp(A,B,S0),U);},[&](double,double){return C(White);},V::UpVector,2.6);
            // Ribs over every frame, gutters, lamps under the crown, joints of the deck plates.
            for(double X:{A,(A+B)*.5}){TArray<V,TInlineAllocator<16>> Rib;for(int J=0;J<=10;++J)Rib.Add(Bow(X,J/10.)+V(0,0,1));Pipe(M,Rib,X==A?2.2:1.2,X==A?C(Tint):C(0xdfe6e8),6);}for(double E:{0.,1.})Rod(M,Bow(A,E),Bow(B,E),2.4,Shade(White,.92),6);Seam(M,{V(A,-Wd+4,Base(A)+.3),V(A,Wd-4,Base(A)+.3)},V::UpVector,1.6,0x7d8c94);{const FSkin Shine(M,ESurf::Glow);const V Q1=(Bow(A,.5)+Bow(B,.5))*.5;Soft(M,Q1-V(0,0,5),{20,5,2.4},0xeaf4ff,FRotator::ZeroRotator,.8);}}
        {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Rod(M,V(-241,E*Wd,Base(-243)),V(-241,E*Wd,Base(-243)+118),3.4,White,5);}for(int I=0;I<3;++I)S.Lamp(V(-110-I*52,0,90),0xeaf4ff,.7);
    }
    // Anchor on the roof, flags along the quay, luggage, a kiosk with the timetable.
    {const double Size=N==1?.96:N==2?1.1:1.24;const V Seat(X0+36,0,Dip(X0+36,0)-6);Plinth(S,Seat,44,96*Size,Tint);GiantAnchor(M,Seat+V(0,0,14),Size,0,Tint==Panel||Tint==Yellow?C(Coral):Tint==Navy?C(Coral):C(White));S.Lamp(Seat+V(-80,0,80),0xffe0d8,1);}
    constexpr C Dyes[]={Coral,Yellow,Teal,Azure};for(int I=0;I<(N==1?3:4);++I){const V Q0=S.Floor(-228,-Y*(92+I*42.),4);{const FSkin Metal0(M,ESurf::Plastic);Lathe(M,Q0,{{10,-4,Concrete},{10,2,Concrete},{8.6,3.4,Concrete},{4.8,3.6,Steel},{4.4,10,Steel},{3.1,11,White},{2.2,226,White},{0,226.6,White}},10);Ball(M,Q0+V(0,0,229),V(3.8),Yellow,10,7);Rod(M,Q0+V(3.4,0,36),Q0+V(2.8,0,222),.4,0xe9dcb8,4);Soft(M,Q0+V(3.8,0,38),{1.8,1.8,7},Steel,FRotator::ZeroRotator,.6);}const FSpot Along(M,Q0+V(0,0,222),-90);Banner(M,V(0,2,0),66,44,Flying(),-1);}
    for(int I=0;I<4;++I){const FSkin Shell(M,ESurf::Plastic);const V Q0=S.Floor(-110+I%2*26,Y*(96+I/2*28.),4);Suitcase(M,Q0,(S.R(I+31)-.5)*50,34+I%3*5,Dyes[(I+S.Seed)%4]);}
    {const V Lo(-216,Y*176-24,4),Hi(-196,Y*176+24,150);{const FSkin Shell(M,ESurf::Plastic);Stack(M,{{Lo.X-4,Hi.X+4,Lo.Y-4,Hi.Y+4,5,Lo.Z-4,Concrete},{Lo.X-4,Hi.X+4,Lo.Y-4,Hi.Y+4,5,Lo.Z+3,Concrete},{Lo.X+2,Hi.X-2,Lo.Y+2,Hi.Y-2,4,Lo.Z+3.4,Shadow0},{Lo.X+2,Hi.X-2,Lo.Y+2,Hi.Y-2,4,Lo.Z+7,Shadow0},{Lo.X,Hi.X,Lo.Y,Hi.Y,5,Lo.Z+7.6,Shade(Tint,.8)},{Lo.X,Hi.X,Lo.Y,Hi.Y,5,Hi.Z-5,Tint},{Lo.X-2,Hi.X+2,Lo.Y-2,Hi.Y+2,6,Hi.Z-4,Shade(Tint,.85)},{Lo.X-2,Hi.X+2,Lo.Y-2,Hi.Y+2,6,Hi.Z,Tint}});for(int Dd:{Left,Right})Louvres(M,SideOf(Lo,Hi,Dd),4,16,14,34,5,Shade(Tint,.8));}const FFace Fr=SideOf(Lo,Hi,Front);const FSkin Shine(M,ESurf::Glow);Pillow(M,Fr,4,44,52,138,0,2,3,0xf2f9ff);for(int I=0;I<5;++I)PlateOn(M,Fr,9,24+I%3*6,62+I*10,66+I*10,2.4,0x7fa3b8);SignIcon(M,Fr,24,124,2.6,22,26,Tint);S.Lamp(V(-250,Y*176,100),0xdff0ff,.7);}
    BenchSeat(M,S.Floor(-150,Y*206,4),-90*Y,White,Tint);LitterBin(M,S.Floor(-90,Y*206,4),0,Teal);PotPlant(M,S.Floor(-96,-Y*200,4),1.6,White,Palm,S.Seed+5);if(N>2){StringLights(S,V(RX0+4,-W,H+6),V(RX0+4,W,H+6),14,20);}
    S.Lamp(V(X0-40,-W*.5,110),0xfff2dc,1.1);S.Lamp(V(X0-40,W*.5,110),0xfff2dc,1.1);
}

void PortMoving(FSite& S,double Time)
{
    // Boats ride the swell at their moorings.
    const bool Live=Time>0;for(int I=0;I<2;++I){const auto Q=BerthAt(S,I);const double T=Live?Time*.9+I*1.9:0;FishingBoat(S.M,Q.At+V(0,0,Live?FMath::Sin(T)*2.6:0),FRotator(FMath::Sin(T*.8)*1.6,Q.Yaw,FMath::Sin(T*1.1+I)*2.6),Q.Size,Q.K,Q.Trim);}
}
}
