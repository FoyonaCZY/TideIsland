#include "IslandBuildState.h"
#include "IslandPose.h"

// What the state puts outdoors: monuments, the tall flag, the sea wall, mangroves, new land.
namespace Tide::Clay::Kit
{
using Flora::ESpecies;

// One round step: a riser that stands back, a tread that hangs over it, cut from so many stones. In: where the next step covers it.
static void RoundStep(Batch& M,V O,double R,double Z0,double Z1,double In,C K,int Stones)
{
    const FSkin Slab0(M,ESurf::Concrete);Lathe(M,O,{{R-1.4,Z0,Shade(K,.84)},{R-1.4,Z1-5,Shade(K,.9)},{R+2,Z1-5,Shade(K,.96)},{R+2,Z1-1.4,K},{R+.8,Z1,Shade(K,1.05)},{0,Z1,Shade(K,1.05)}},44);Spokes(M,O,In,R+1.4,Z1,Stones,1.1,Shade(K,.72),5);
}

// ---------------------------------------------------------------- monuments
static void CoconutCrab(Batch& M,V At,double Size,double Yaw,C K,C Deep)
{
    // Eight fat legs, one bigger claw, very pleased with itself.
    const FSpot Spot(M,At,Yaw,Size);
    M.Oval(V(6,0,44),V(50,44,30),K,18,9);M.Oval(V(52,0,38),V(40,38,30),Deep,16,8);for(int I=0;I<3;++I)Worm(M,{{V(30+I*18,-34+I*3,46-I*3),1,K},{V(32+I*18,-16,62-I*5),5,K},{V(32+I*18,16,62-I*5),5,K},{V(30+I*18,34-I*3,46-I*3),1,K}},7);
    for(double E:{-1.,1.})
    {
        for(int I=0;I<3;++I){const double X=-8+I*24;Worm(M,Curve({{V(X,E*30,42),10,K},{V(X-6+I*8,E*66,66-I*4),10,Deep},{V(X-10+I*14,E*88,34),8,K},{V(X-12+I*17,E*98,0),1,Deep}},2),8);}
        const double B=E>0?1.25:.95;Worm(M,Curve({{V(-34,E*24,42),12*B,K},{V(-62,E*52,52),14*B,K},{V(-84,E*54,66),15*B,K}},2),9);{const FSpot Claw(M,V(-92,E*50,76),FRotator(24,E*10,0),B);Worm(M,Curve({{V(8,0,-4),13,K},{V(-14,0,0),20,K},{V(-34,E*-6,12),12,K},{V(-52,E*-10,8),1,White}},2),9,V(1,.7,1));Worm(M,Curve({{V(-10,E*4,18),9,Deep},{V(-30,E*2,32),9,Deep},{V(-50,E*-6,22),1,White}},2),8,V(1,.7,1));}
        Rod(M,V(-34,E*12,60),V(-46,E*15,80),3.4,K,6);Ball(M,V(-48,E*16,86),V(8.4),Ink,9,6);Spark(M,V(-55,E*14,89),2.4,White);Pipe(M,{V(-40,E*8,54),V(-70,E*20,84),V(-92,E*34,120)},1.6,Deep,4);
    }
    const FSkin Shell(M,ESurf::Plastic);Pipe(M,{V(-44,-10,38),V(-46,0,34),V(-44,10,38)},2.2,Ink,5);
}
void TownStatue(FSite& S)
{
    // One: the flip-flop the first president lost on independence day. Two: the crab that ate his speech. Three: looking for a signal.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Trace=0;const C Stone0=S.Style==1?Mix(S.Look.Wall,White,.5):S.Style==2?C(Slate):S.Style==3?C(0xe3cfa9):S.Style==4?C(Clinker):C(0xeef0ee),Metal1=N==1?C(Coral):N==2?C(0x4a7fc8):C(0xf1eee6);S.Reach(130);
    Pavement(S,-243,243,-243,243,0xe6e3da,0xd4cebf,2,54);const double R0=N==1?92:N==2?112:118;const V O=S.Floor(20,0,4);for(int I=0;I<(N==1?2:3);++I)RoundStep(M,O,R0+44-I*24.,I?1+I*12.:-20,13+I*12.,I<(N==1?1:2)?R0+20-I*24.:0,I%2?Stone0:Shade(Stone0,.97),18-I*2);
    const double Base=N==1?25:37,Drum0=N==1?64:N==2?84:92;S.Bulk+=V(20-R0,-R0,0);S.Bulk+=V(20+R0,R0,Base+Drum0);
    {const FSkin Slab0(M,ESurf::Concrete);const double H=S.Done()?Drum0:Drum0*FMath::Max(.1,S.Grow);RoundBox(M,O+V(-R0*.6,-R0*.6,Base),O+V(R0*.6,R0*.6,Base+H),14,4,Stone0,Shade(Stone0,1.04),4);if(S.Done()){RoundBox(M,O+V(-R0*.68,-R0*.68,Base+H),O+V(R0*.68,R0*.68,Base+H+10),16,3,Shade(Stone0,1.05),Shade(Stone0,1.08),4);RoundBox(M,O+V(-R0*.66,-R0*.66,Base),O+V(R0*.66,R0*.66,Base+10),16,3,Shade(Stone0,.95),Stone0,4);}}
    if(!S.Done())return;const double Z=Base+Drum0+10;
    // Plate with a picture instead of words.
    {const FFace Fr=SideOf(O+V(-R0*.6,-R0*.6,Base),O+V(R0*.6,R0*.6,Base+Drum0),Front);{const FSkin Metal0(M,ESurf::Metal);Pillow(M,Fr,R0*.6-34,R0*.6+34,Drum0*.5-20,Drum0*.5+22,0,3,2,Gold);}SignIcon(M,Fr,R0*.6,Drum0*.5+1,3.4,30,N==3?10:N==2?22:20,Shade(Bronze,.6));}
    if(N==1)
    {
        // The sole stands on its heel, strap towards the street, big toe polished by visitors.
        const FSpot Up0(M,O+V(8,0,Z-2),FRotator(-14,0,7));const FSkin Shell0(M,ESurf::Plastic);const C K=Metal1,Bright=Yellow;const FFace F{V::ZeroVector,V(0,-1,0),V(-1,0,0)};
        auto Half=[](double T){const double Heel=FMath::Sqrt(FMath::Max(0.,1-FMath::Square(1-FMath::Min(1.,T/.17)))),Toe=FMath::Sqrt(FMath::Max(0.,1-FMath::Square(1-FMath::Min(1.,(1-T)/.24))));return (T<.38?FMath::Lerp(37.,33.,FMath::SmoothStep(.12,.38,T)):FMath::Lerp(33.,54.,FMath::SmoothStep(.38,.74,T)))*Heel*Toe;};
        auto Bend=[](double T){return -8.*FMath::Sin(T*PI*1.15);};
        auto Shape=[&](double More){TArray<P> Q;constexpr int Seg=30;for(int Side0:{1,-1})for(int I=1;I<Seg;++I){const double T0=double(Side0>0?I:Seg-I)/Seg,T=.5-.5*FMath::Cos(T0*PI);Q.Add(P(Bend(T)+Side0*(Half(T)+More),T*216+(T-.5)*More*2));}return Q;};
        // Three layers of foam: a dark tread with grooves, a white middle, the coloured bed with its print.
        Cushion(M,F,Shape(1),-17,-7,2.4,Shade(K,.62),Shade(K,.62),true);Cushion(M,F,Shape(-.6),-7.6,-.6,1.2,White,White);Cushion(M,F,Shape(.6),-1,9,3.4,K,Shade(K,1.06));
        for(int I=0;I<11;++I){const double T=.09+I*.078,W=Half(T)*.66;for(int J=0;J<2;++J){const double A0=Bend(T)+(J?1.6:-W),A1=Bend(T)+(J?W:-1.6);Pillow(M,F,A0,A1,T*216-3,T*216+3,8.6,10.6,1,I%3==1?C(White):C(0xffb3a8),.1);}}
        for(int I=0;I<16;++I){const double T=.06+I*.058;PlateOn(M,F,Bend(T)-Half(T)*.9,Bend(T)+Half(T)*.9,T*216-1.4,T*216+1.4,-16,Shade(K,.5));}
        const V Toe=F.At(Bend(.79),.79*216,9);{const FSpot Knob(M,Toe,FRotator(90,0,0));Lathe(M,V(0,0,-2),{{9,0,Shade(Bright,.9)},{9,3,Bright},{5,5,Bright},{4.4,14,Bright},{8,17,Bright},{9,22,Bright},{6,26,Shade(Bright,1.05)},{0,27,Shade(Bright,1.05)}},14);}
        for(double E:{-1.,1.})
        {
            const V End=F.At(Bend(.36)+E*31,.36*216,8);const V Mid=F.At(Bend(.56)+E*33,.56*216,33);Worm(M,Curve({{Toe+V(-16,0,-2),7,Teal},{FMath::Lerp(Toe,Mid,.5)+V(-15,0,3),10,Teal},{Mid,12.4,Teal},{FMath::Lerp(Mid,End,.6)+V(-7,0,0),12,Teal},{End,9,Teal}},4),14,V(.62,1,1));
            {const FSpot Plug(M,End,FRotator(90,0,0));Lathe(M,V(0,0,-2),{{13,0,Shade(Teal,.8)},{13,3,Shade(Teal,.9)},{10,5,Teal},{0,5,Teal}},14);}Ball(M,Mid+V(-7,E*1.5,4),V(3,5,5),White,10,6);
        }
    }
    else if(N==2)
    {
        // It sits on its nut.
        const FSkin Shell0(M,ESurf::Plastic);M.Oval(O+V(4,0,Z+34),V(46,46,42),0xa8703f,18,10);for(int I=0;I<3;++I)Ball(M,O+V(-37,-13+I*13,Z+48-FMath::Abs(I-1)*5),V(6,5,6),0x6d4a2a,8,5);CoconutCrab(M,O+V(4,0,Z+56),1.18,0,Metal1,0xff8a4a);
        for(int I=0;I<4;++I)Soft(M,O+V(-R0*.4+I*12,Y*R0*.46,Z+2+I*2),{22,16,1.4},White,FRotator(I*4,I*30,0),.4);
    }
    else
    {
        // She holds the phone into the wind. The scarf shows which wind.
        Folk::FLook Look;Look.Hair=Folk::EHair::Ponytail;Look.Top=Folk::ETop::Tank;Look.Low=Folk::ELow::Midi;Look.Shoe=Folk::EShoe::Bare;Look.Lash=true;for(int I=0;I<Folk::SlotCount;++I)Look.Ink[I]=Metal1;Look[Folk::Hair]=Shade(Metal1,.82);Look[Folk::Low]=Shade(Metal1,.92);Look[Folk::Trim]=Shade(Metal1,1.06);
        Folk::FPose Pose=Folk::Act(Folk::EAct::Wave,0,3);Pose.Right=Folk::EHold::Phone;Pose[Folk::HandRX]+=6;Pose[Folk::HandRZ]+=14;Pose[Folk::ThingRPitch]=-10;Pose[Folk::ThingRYaw]=180;Pose[Folk::HeadPitch]=-14;Pose[Folk::HeadYaw]=16;Pose[Folk::HeadRoll]=4;Pose[Folk::Talking]=0;Pose[Folk::EyesHappy]=0;Pose[Folk::Mirth]=.5f;const int From=M.Pos.Num();Folk::DrawCharacter(M,Look,Pose,FTransform(FRotator(0,180,0),M.Frame.InverseTransformPosition(M.Frame.TransformPosition(O+V(0,0,Z-2))),V(1.72)));
        // Everything she is made of is one metal, only the phone shines.
        for(int I=From;I<M.Pos.Num();++I){M.UV[I]=P(double(uint8(ESurf::Paint)),0);const FColor Q=M.Col[I];const int Sum=Q.R+Q.G+Q.B;const FColor T=RGB(Metal1).ToFColor(false);const double L=FMath::Clamp(.42+Sum/1050.,.5,1.04);M.Col[I]=FColor(uint8(FMath::Min(255.,T.R*L)),uint8(FMath::Min(255.,T.G*L)),uint8(FMath::Min(255.,T.B*L)),Q.A);}
        // Rings of a signal over the pedestal, lit at night.
        {const FSkin Shell(M,ESurf::Plastic);const FRotator Lean(8,14,-6);Soft(M,O+V(-26,-74,Z+286),{6,27,48},Coral,Lean,3);const FSkin Lit(M,ESurf::Glow);Soft(M,O+V(-29.6,-74.6,Z+286),{1,22,40},0xdff4ff,Lean,.4);}const V Tip=O+V(-20,-74,Z+314);const FSkin Shine(M,ESurf::Glow);for(int I=0;I<3;++I){TArray<V,TInlineAllocator<12>> Bow;for(int J=0;J<=9;++J){const double A=PI*.25+J*PI*.5/9;Bow.Add(Tip+V(0,FMath::Cos(A)*(20+I*15),FMath::Sin(A)*(20+I*15)));}Pipe(M,Bow,3.4,I==0?C(Coral):I==1?C(Yellow):C(Teal),5);}
        Worm(M,Curve({{O+V(-20,0,Z+188),11,Coral},{O+V(6,30,Z+186),12,Coral},{O+V(26,62,Z+196),11,Coral},{O+V(34,96,Z+180),9,Coral},{O+V(52,132,Z+194),1,Coral}},3),7,V(1,1,.5));
    }
    for(int I=0;I<4;++I){const double A=PI*.25+I*PI*.5;const V Q=O+Rad(A,R0+22,8);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{11,0,Ink},{11,8,Ink},{8,12,Ink}},10);}{const FSkin Shine(M,ESurf::Glow);Lathe(M,Q,{{8,12,0xfff2cc},{0,13,0xfff2cc}},10);}S.Lamp(Q+Rad(A,-10,60),0xffeac2,.7);}
    for(double E:{-1.,1.}){BenchSeat(M,S.Floor(-196,E*150,5),0,White,Teal);Planter(M,S.Floor(204,E*150,5),{110,34,30},90,White,Bloom,S.Seed+int(E),E>0?C(0xffd257):C(0xff9ebb));}PotPlant(M,S.Floor(200,Y*214,5),1.7,White,Palm,S.Seed);LitterBin(M,S.Floor(-190,-Y*216,5),0,Teal);ABoard(M,S.Floor(-216,Y*30,5),0,Teal,11);S.Gift(S.Floor(-140,0,5));
}

// ---------------------------------------------------------------- the tall flag
static double MastHigh(const FSite& S){return S.Level==1?430:S.Level==2?640:880;}
static double MastCloth(const FSite& S){return S.Level==1?168:S.Level==2?206:232;}
void TallFlag(FSite& S)
{
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Trace=0;S.Reach(60);const C K=Teal;
    if(N==1){Lawn(S,-243,243,-243,243);Pavement(S,-243,150,-60,60,0xe3e6e4,0xcfd8d8,3,48);}else Pavement(S,-243,243,-243,243,0xe6e8e4,0xcddad9,2,54);
    const V O=S.Floor(0,0,4);S.Bulk+=V(-70,-70,0);S.Bulk+=V(70,70,60);for(int I=0;I<N+1;++I)RoundStep(M,O,96+N*14.-I*26.,I?2+I*9.:-24,11+I*9.,I<N?70+N*14.-I*26.:0,I%2?C(0xf1f3f1):C(0xdfe4e3),18-I*2);
    if(!S.Done()){const FSkin Metal0(M,ESurf::Metal);if(S.Stage>0)Lathe(M,O+V(0,0,20),{{9,0,Steel},{7,FMath::Max(20.,S.Grow*MastHigh(S)*.7),Steel},{0,FMath::Max(20.,S.Grow*MastHigh(S)*.7)+1,Steel}},10);return;}
    const double Z=8+N*9;FlagMast(M,O+V(0,0,Z),MastHigh(S)-Z,FMath::Clamp(MastHigh(S)/280.,.8,2.4));
    // A compass of coloured stone around the foot, lamps that look up.
    {const FSkin Stone0(M,ESurf::Tile);const double R=N==1?58:N==2?76:92,Zc=11+(N-1)*9.+.8;for(int I=0;I<8;++I){const double A=I*PI/4,Long=I%2?R*.62:R;if(N==1&&I%2)continue;for(double E:{-1.,1.}){const V A0=O+V(0,0,Zc),A1=O+Rad(A,Long,Zc),A2=O+Rad(A+E*PI/8,Long*.34,Zc);if(E>0)M.Tri(A0,A1,A2,E>0?K:C(Yellow));else M.Tri(A0,A2,A1,Yellow);}}}
    const int Lamps=N==1?3:N==2?4:6;for(int I=0;I<Lamps;++I){const double A=I*2*PI/Lamps+.5;const V Q=O+Rad(A,80+N*15.,14);const FSpot Spot(M,Q,FRotator(56,FMath::RadiansToDegrees(A),0));{const FSkin Shell(M,ESurf::Plastic);Rod(M,V(0,0,0),V(-22,0,0),8,Ink,10);}const FSkin Shine(M,ESurf::Glow);Rod(M,V(-22,0,0),V(-23.5,0,0),7,0xfff4d8,10);S.Lamp(V(-90,0,20),0xfff0d0,.9);}
    S.Lamp(O+V(-60,0,MastHigh(S)-60),0xfff4e0,1.2);S.Blink(O+V(0,0,MastHigh(S)+16),N==1?3:5,0xff5b4a,0);
    if(N>1)for(int I=0;I<4;++I){const double A=PI*.25+I*PI*.5;if(N==2)BenchSeat(M,S.Floor(FMath::Cos(A)*212,FMath::Sin(A)*212,5),FMath::RadiansToDegrees(A),White,K);else{const FSpot Arc0(M,S.Floor(FMath::Cos(A)*222,FMath::Sin(A)*222,5),FMath::RadiansToDegrees(A));Planter(M,V(0,0,0),{150,34,30},90,White,Bloom,S.Seed+I,I%2?C(0xffd257):C(0xffffff));BenchSeat(M,V(-34,0,0),0,White,K);}}
    else{BenchSeat(M,S.Floor(-150,Y*92,4),-90*Y,White,K);Planter(M,S.Floor(178,0,4),{120,32,28},90,White,Bloom,S.Seed,0xffd257);for(double E:{-1.,1.})Clipped(M,V(-230,E*70,3),V(-110,E*70,3),24,20,S.Seed+int(E));}
    S.Gift(S.Floor(-170,-Y*20,5));
}

// ---------------------------------------------------------------- sea wall
void SeaWallPath(FSite& S)
{
    // The crown stays at one height all along the coast, so walls of neighbours meet whatever the beach does below them.
    Batch& M=S.M;const double Y=S.Side,Root0=S.Root.GetLocation().Z;const int N=S.Level;S.Trace=0;const double Walk=FMath::Max(DeckZ+30.-Root0,10.),Crown=Walk+(N==1?46:N==2?58:70);const C Wall=S.Style==1?Mix(S.Look.Wall,White,.62):S.Style==2?C(0xaab2b5):S.Style==3?C(0xe3cfa9):S.Style==4?C(0xc99884):C(0xdfe3e2);constexpr double XF=-206;
    const double Up=S.Done()?1:S.Stage==0?.1:FMath::Clamp(S.Grow,.15,1.);const double WalkNow=FMath::Lerp(-40.,Walk,Up),CrownNow=FMath::Lerp(-34.,Crown,Up);
    {
        // Body with its raking face to the sea, promenade behind it.
        const FSkin Slab0(M,ESurf::Concrete);const double YA=-249.4,YB=249.4;constexpr int Cut=4;
        for(int I=0;I<Cut;++I){const double A=FMath::Lerp(YA,YB,double(I)/Cut),B=FMath::Lerp(YA,YB,double(I+1)/Cut);const C K=Vary(Wall,I,1,S.Seed,.02);
            Face(M,V(XF-34,B,-150),V(XF-34,A,-150),V(XF-12,A,FMath::Min(CrownNow-34,Walk-6)),V(XF-12,B,FMath::Min(CrownNow-34,Walk-6)),Shade(K,.84),Shade(K,.84),K,K);Face(M,V(XF-12,B,FMath::Min(CrownNow-34,Walk-6)),V(XF-12,A,FMath::Min(CrownNow-34,Walk-6)),V(XF-26,A,CrownNow-6),V(XF-26,B,CrownNow-6),K,K,Shade(K,1.04),Shade(K,1.04));
            Face(M,V(XF-26,B,CrownNow-6),V(XF-26,A,CrownNow-6),V(XF-22,A,CrownNow),V(XF-22,B,CrownNow),Shade(K,1.05));Face(M,V(XF-22,A,CrownNow),V(XF+10,A,CrownNow),V(XF+10,B,CrownNow),V(XF-22,B,CrownNow),Shade(K,1.06));Face(M,V(XF+14,A,WalkNow),V(XF+14,B,WalkNow),V(XF+10,B,CrownNow),V(XF+10,A,CrownNow),Shade(K,.98));}
        // Bays with a joint between them, the marks of the shuttering, a row of drains with their streaks, joints in the capping.
        if(S.Done())
        {
            const double Low=FMath::Min(CrownNow-34,Walk-6);auto Lean=[&](double Yy,double Z,double Off){return V(FMath::Lerp(XF-34.,XF-12.,(Z+150)/(Low+150))-Off,Yy,Z);};auto Strip=[&](double Y0,double Y1,double Z0,double Z1,double Off,C K){Face(M,Lean(Y1,Z0,Off),Lean(Y0,Z0,Off),Lean(Y0,Z1,Off),Lean(Y1,Z1,Off),K);};const FSkin Mark(M,ESurf::Concrete);
            for(int I=0;I<=4;++I){const double E=FMath::Clamp(-249.4+I*124.7,-248.,248.);Strip(E-1.1,E+1.1,-150,Low,.5,Shade(Wall,.56));Face(M,V(XF-22,E-1,CrownNow+.3),V(XF+10,E-1,CrownNow+.3),V(XF+10,E+1,CrownNow+.3),V(XF-22,E+1,CrownNow+.3),Shade(Wall,.66));}
            for(double Z:{Low-30,Low-66})if(Z>-140)Strip(-248,248,Z-.5,Z+.5,.4,Shade(Wall,.78));for(int I=0;I<8;++I){const double E=-218+I*62.35;for(double Z:{Low-15,Low-48})Strip(E-1.7,E+1.7,Z-1.7,Z+1.7,.5,Shade(Wall,.6));if(I%2){Strip(E+12,E+20,Low-92,Low-52,.45,Shade(Mix(Wall,0x8f8a70,.35),.86));const FSkin Tube(M,ESurf::Plastic);Rod(M,Lean(E+16,Low-49,-2),Lean(E+16,Low-49,5),5,0x59666e,10);}}
            Moulding(M,FFace{V(XF+10,-249,CrownNow),V(0,1,0),V(1,0,0)},0,498,{P(-1,.4),P(3.4,.4),P(3.4,-3.4),P(.6,-4.4)},Shade(Wall,1.07),false);
        }
        RoundBox(M,V(XF-10,YA,-130),V(S.Done()?96:60,YB,WalkNow-1),2,1,Shade(Wall,.94),Shade(Wall,.96),1);
        if(S.Done())for(int I=0;I<6;++I)for(int J=0;J<10;++J){const double X0=XF+14+I*48,A=-249+J*49.8;if(X0+47>96)continue;Face(M,V(X0+.8,A+.8,Walk),V(X0+47,A+.8,Walk),V(X0+47,A+49,Walk),V(X0+.8,A+49,Walk),Vary(I==0||I==5?C(0xcfd8d8):C(0xe6e8e4),I,J,S.Seed,.02));}
    }
    {
        // Armour stones, a course of big ones and small ones wedged between them, no two alike.
        const FSkin Rock0(M,ESurf::Stone);const TGuardValue<int> Shape(M.TileSeed,S.Seed);for(int I=0;I<9;++I){M.TileSeed=S.Seed+I;const double A=-218+I*54.5+S.R(I)*18-9,R=S.R(I+24);M.Oval(S.Floor(-228+S.R(I+12)*7,FMath::Clamp(A,-218.,218.),4+R*5),V(17+R*7,24+S.R(I+31)*10,17+R*13),Vary(I%3==1?C(0x929ba0):I%3?C(0xb3b7b5):C(0xa3abae),I,2,S.Seed,.08),12,7,.24);}
        for(int I=0;I<16;++I){M.TileSeed=S.Seed+40+I;const double R=S.R(I+50);M.Oval(S.Floor(-238+S.R(I+66)*12,FMath::Clamp(-232+I*31.+S.R(I+80)*12,-236.,236.),2+R*4),V(7+R*7,9+R*8,8+R*6),Vary(0xa6adae,I,3,S.Seed,.12),8,5,.26);}
    }
    if(!S.Done()){S.Bulk+=V(-200,-190,0);S.Bulk+=V(60,190,FMath::Max(30.,CrownNow));return;}
    // Rail on the crown, lamps, steps down to the land, benches with a view.
    {const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<5;++I){const V Q(XF-6,-199+I*99.5,Crown);Lathe(M,Q,{{6,0,White},{5,3,White},{2.8,4,White},{2.8,44,White},{0,46,White}},7);}for(double Z:{44.,24.})Rod(M,V(XF-6,-249.4,Crown+Z),V(XF-6,249.4,Crown+Z),Z>30?3.4:2.2,White,6);Soft(M,V(XF+10.4,0,Walk+(Crown-Walk)*.55),{3,498.8,9},N==1?C(0x8ccbf2):N==2?C(Teal):C(0x3d8bff),FRotator::ZeroRotator,1);}
    {const FFace Fr=SideOf(V(-100,-100,Walk),V(96,100,Walk+1),Back);const int Count=FMath::Clamp(int((Walk-S.Lift(150,0))/13)+1,1,7);Steps(S,Fr,100,150,Count,(Walk-S.Lift(150,0))/Count,18,Shade(Wall,.98));}
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Rod(M,V(92,E*84,Walk),V(92,E*84,Walk+46),2.6,White,5);Railing(M,V(92,E*84,Walk),V(92,E*249,Walk),46,White,2);}}
    BenchSeat(M,V(-60,-Y*150,Walk),0,White,Teal);if(N>1){BenchSeat(M,V(-60,Y*150,Walk),0,White,Teal);Planter(M,V(60,Y*160,Walk),{110,30,28},90,White,Reeds,S.Seed);}LampPost(S,V(50,-Y*200,Walk),160,0);if(N>1)LampPost(S,V(50,Y*70,Walk),160,0);
    if(N>2){for(double E:{-1.,1.})Tree(S,V(40,E*216,Walk),.72,ESpecies::Palm,E>0?0:1);const V Q(XF+46,Y*40,Walk);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,Q,{{13,0,Teal},{11,4,Teal},{4,8,Teal},{4,64,Teal},{0,66,Teal}},9);Soft(M,Q+V(-4,0,80),{44,30,20},Teal,FRotator(4,0,0),6);for(double T:{-8.,8.})Rod(M,Q+V(-22,T,79),Q+V(-34,T,77),7,Ink,9);}
    // Gauge: how high the sea came, year by year.
    {const V Q(XF+15,-Y*60,Walk);const FSkin Shell(M,ESurf::Plastic);Soft(M,Q+V(2,0,22),{4,16,44},White,FRotator::ZeroRotator,1);for(int I=0;I<4;++I)Soft(M,Q+V(4.4,I%2?2:0,7+I*10),{1.4,I%2?8.:12.,2.4},I<N?C(Azure):C(Coral),FRotator::ZeroRotator,.4);}
    {TArray<V,TInlineAllocator<4>> Led;Led.Add(V(XF+13,-248,Walk+5));Led.Add(V(XF+13,248,Walk+5));Neon(M,Led,2.2,0xffe6b8);}S.Lamp(V(XF+60,Y*140,Walk+50),0xffe6b8,.8);
}

// ---------------------------------------------------------------- mangroves
static void Egret(Batch& M,V At,double Yaw,double Size)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Feather(M,ESurf::Paint);for(double E:{-1.,1.})Rod(M,V(2,E*3,0),V(0,E*3,20),1,Ink,3);Worm(M,Curve({{V(20,0,20),1,White},{V(8,0,27),6.4,White},{V(-6,0,28),6.6,White},{V(-13,0,38),2.6,White},{V(-9,0,50),2.1,White},{V(-14,0,58),3.4,White},{V(-19,0,57),1.4,White}},2),7,V(1,.8,1));Rod(M,V(-18,0,57),V(-31,0,54),1.2,0xf2a93b,4,.3);
}
static void TinyCrab(Batch& M,V At,double Yaw,double Size,C K)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shell(M,ESurf::Plastic);M.Oval(V(0,0,8),V(9,12,6),K,9,5);for(double E:{-1.,1.}){for(int I=0;I<3;++I)Pipe(M,{V(-4+I*5,E*9,8),V(-5+I*6,E*17,11),V(-6+I*7,E*21,0)},1.3,Shade(K,.9),3);Ball(M,V(-12,E*12,E>0?13:9),V(E>0?7:4,E>0?5:3,E>0?6:4),Mix(K,White,.2),6,4);Spark(M,V(-7,E*3.6,16),1.9,Ink);}
}
void MangroveClump(FSite& S)
{
    // Trees that stand on their knees in the water. Fish hide between the roots, egrets wait for them.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Trace=0;constexpr double Water=-DeckZ;
    struct FStand {double X,E,Size;ESpecies What;int Shape;};static constexpr FStand Stands[]={{20,-40,.62,ESpecies::Citrus,0},{-70,86,.50,ESpecies::Camphor,1},{110,96,.60,ESpecies::Camphor,2},{-96,-120,.56,ESpecies::Citrus,1},{136,-136,.66,ESpecies::Camphor,0},{6,160,.58,ESpecies::Citrus,2},{-150,10,.50,ESpecies::Camphor,1}};
    const int Count=N==1?2:N==2?4:7;const double Grown=(N==1?.78:N==2?1.:1.16)*(S.Done()?1.:.3+.3*S.Grow);
    for(int I=0;I<Count;++I)
    {
        const auto& Q=Stands[I];const V Top(Q.X,Q.E*Y,Water+(34+Q.Size*30)*FMath::Max(.6,Grown));
        // Prop roots: arches that split once and dive into the mud.
        {const FSkin Bark(M,ESurf::Wood);const int Roots=M.Detail?9:6;for(int R=0;R<Roots;++R){const double A=R*2*PI/Roots+I*.7+S.R(R)*.4,Far=(52+S.R(R+I*9)*30)*Grown;const C K=Vary(0x9a7a5a,R,I,S.Seed,.07);const V Knee=Top+Rad(A,Far*.5,-4),Foot0=Top+Rad(A,Far,0);Worm(M,Curve({{Top+V(0,0,10),8*Grown,K},{Knee,6*Grown,K},{V(Foot0.X,Foot0.Y,Water+6),4.6*Grown,Shade(K,.86)},{V(Foot0.X,Foot0.Y,Water)+Rad(A,8,-60),3,Shade(K,.7)}},2),6);if(R%2)Worm(M,Curve({{Knee+Rad(A,8,-6),4*Grown,K},{Top+Rad(A+.36,Far*.8,-14),3.6*Grown,K},{V(0,0,0)+V(Top.X,Top.Y,Water-30)+Rad(A+.4,Far*.9,0),2.4,Shade(K,.76)}},2),5);}}
        if(!S.Done()){const FSkin Bark(M,ESurf::Wood);Rod(M,Top,Top+V(4,2,60*Grown),5*Grown,0x9a7a5a,6);Plant(M,Top+V(4,2,54*Grown),1.2*Grown,Shrub,S.Seed+I);continue;}
        Flora::Stamp(M,Flora::TreeKey(Q.What,Q.Shape,1),FTransform(FRotator(0,I*71.+S.Seed%90,0),Top-V(0,0,6),V(Q.Size*Grown*1.05,Q.Size*Grown*1.05,Q.Size*Grown*.86)),2);
    }
    if(!S.Done()){const FSkin Mark0(M,ESurf::Plastic);for(int I=0;I<4;++I){const double A=PI*.25+I*PI*.5;const V Q=Rad(A,200,Water);Rod(M,Q-V(0,0,90),Q+V(0,0,46),2.6,White,5);Ball(M,Q+V(0,0,48),V(6),Coral,8,5);}return;}
    // Young plants, a line of pegs, wildlife.
    for(int I=0;I<5+N*3;++I){const double A=I*2.4+S.Seed,R=150+S.R(I+40)*60;const V Q=Rad(A,R,Water-4);const FSkin Leaf(M,ESurf::Leaf,.1);Pipe(M,{Q-V(0,0,30),Q+V(1,0,22+S.R(I)*16)},1.6,0x8fae4c,4);for(int J=0;J<4;++J){const V T=Q+V(1,0,18+S.R(I)*16),D=Rad(J*1.57+I,13,5);Flap(M,T,T+D+V(0,0,3),T+D-Rad(J*1.57+I+1.4,5),T-V(0,0,3),J%2?C(Leafy):C(0x8cc152));}}
    Egret(M,V(-30,Y*-170,Water-2),24,1.05);if(N>1){Egret(M,V(-190,Y*120,Water-2),-140,.95);Egret(M,V(20,Y*-40,Water+62),60,.9);}if(N>2)Egret(M,V(190,Y*20,Water-2),200,1.);
    for(int I=0;I<1+N;++I)TinyCrab(M,V(Stands[I%Count].X+Rad(PI+I,44*Grown).X,Stands[I%Count].E*Y+Rad(PI+I,44*Grown).Y,Water+26*Grown),I*60,.72,I%2?C(0x4f8fd8):C(Coral));
    {const FSkin Paint0(M,ESurf::Plastic);const V Q(-206,Y*-206,Water);Rod(M,Q-V(0,0,90),Q+V(0,0,64),3,White,5);Soft(M,Q+V(-3,0,56),{4,44,30},Teal,FRotator::ZeroRotator,2);SignIcon(M,SideOf(Q+V(-5,-22,41),Q+V(-1,22,71),Front),22,15,.6,22,24,White);}
}

// ---------------------------------------------------------------- new land
void LandfillWork(FSite& S)
{
    // Only seen while it lasts: the ring of stones closes, sand rises inside, an excavator works from its barge.
    Batch& M=S.M;const double Y=S.Side;S.Trace=0;constexpr double Water=-DeckZ;const double Part=S.Done()?1.:S.Stage==0?.12:S.Stage==1?FMath::Lerp(.2,.8,S.Grow):.9,Sand=FMath::Lerp(-215.,2.,FMath::Clamp(Part*1.08,0.,1.));
    const int Old=M.TileSeed;
    {
        // Sand, wet at its rim, heaped where the bucket empties.
        const FSkin Earth(M,ESurf::Soil);constexpr int Rings=4,Seg=20;const int I0=M.Pos.Num();const C Dry=0xefdcae,Wet=0xcdb083;auto R=[&](int Q,int J){const double A=J*2*PI/Seg,Box0=1./FMath::Max(FMath::Abs(FMath::Cos(A)),FMath::Abs(FMath::Sin(A)));return (Q/double(Rings))*(S.Done()?246.:206.)*FMath::Min(Box0,S.Done()?1.42:1.22);};
        for(int Q=0;Q<=Rings;++Q)for(int J=0;J<Seg;++J){const double A=J*2*PI/Seg,Rr=R(Q,J);const double Z=Sand+(S.Done()?0:(Noise(Q*3+J,Q,S.Seed)-.4)*10*(Q<Rings))-(Q==Rings?(S.Done()?8.:46.):0);const V At=Rad(A,Rr,Z);M.Vertex(At,V(FMath::Cos(A)*(Q==Rings?.6:.06),FMath::Sin(A)*(Q==Rings?.6:.06),1).GetSafeNormal(),Vary(Z<Water+8?Wet:Dry,Q,J,S.Seed,.03));}
        for(int Q=0;Q<Rings;++Q)for(int J=0;J<Seg;++J){const int A=I0+Q*Seg+J,B=I0+Q*Seg+(J+1)%Seg;M.TriangleIndex(A,A+Seg,B+Seg);M.TriangleIndex(A,B+Seg,B);}
        if(!S.Done()&&Part>.3){M.TileSeed=S.Seed;M.Oval(V(20,Y*60,Sand),V(86,78,40),Dry,12,5,.12);M.Oval(V(96,-Y*20,Sand-4),V(56,60,28),Shade(Dry,.96),10,5,.12);}
    }
    if(S.Done()){M.TileSeed=Old;return;}
    {
        // Stones, one after the other around the lot.
        const FSkin Rock0(M,ESurf::Stone);constexpr int All=34;const int Set=FMath::RoundToInt32(FMath::Clamp(Part*1.7,.15,1.)*All);for(int Row=0;Row<2;++Row)for(int I=0;I<Set;++I)
        {
            const double T=double(I)/All*4;const int Edge=int(T);const double U=(T-Edge)*2-1,Off=Row?208.:214.;const V Q=Edge==0?V(-Off,U*Off,0):Edge==1?V(U*Off,Off,0):Edge==2?V(Off,-U*Off,0):V(-U*Off,-Off,0);M.TileSeed=S.Seed+I*2+Row;
            const double Size=30+Noise(I,Row,S.Seed)*7;M.Oval(V(FMath::Clamp(Q.X,-212.,212.),FMath::Clamp(Q.Y,-212.,212.),Water+(Row?6:-44)+Noise(I,Row+3,S.Seed)*8),V(Size,Size,Size*.82),Vary(0xaab1b4,I,Row,S.Seed,.07),8,5,.15);
        }
    }
    M.TileSeed=Old;
    // Barge with its excavator, in the corner that closes last.
    {
        const FSpot Spot(M,V(-104,-Y*110,Water),Y>0?64.:-64.);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-116,-62,-30),V(116,62,22),14,4,0x3f6f9f,0xb9c3c7,3);Loop(M,V(-116,-62,14),V(116,62,24),14,2,3,Yellow,Yellow);for(double E:{-1.,1.})for(double X:{-86.,0.,86.}){const FSpot Tyre(M,V(X,E*66,2),FRotator(0,0,90));Lathe(M,V(0,0,-4),{{5,0,Ink},{13,0,Ink},{14,4,Ink},{13,8,Ink},{5,8,Ink}},10);}}
        {const FSkin Metal0(M,ESurf::Metal);for(double E:{-1.,1.})Rod(M,V(98,E*46,-110),V(98,E*46,90),6,Steel,8);}
        const FSpot Digger0(M,V(20,0,24),-20*Y);const FSkin Paint0(M,ESurf::Plastic);for(double E:{-1.,1.}){RoundBox(M,V(-42,E*28-10,0),V(42,E*28+10,22),10,3,Ink,Slate,3);}Lathe(M,V(0,0,18),{{26,0,Slate},{26,10,Slate}},14);
        RoundBox(M,V(-26,-30,28),V(52,30,62),8,4,Hazard,Shade(Hazard,1.04));Soft(M,V(46,0,52),{22,58,34},Shade(Hazard,.9),FRotator::ZeroRotator,4);{const V Lo(-28,-30,60),Hi(12,2,104);RoundBox(M,V(Lo.X,Lo.Y,102),V(Hi.X+3,Hi.Y+3,109),5,2,Hazard,Hazard);const FSkin Clear(M,ESurf::Glass);RoundBox(M,Lo,V(Hi.X,Hi.Y,103),5,1,Pane,Pane);}
        const double Dip=FMath::Sin(Part*40)*14;const V A(-20,16,58),B(-92,16,142+Dip),D(-168,16,86+Dip);Rod(M,A,B,9,Hazard,6,7);Rod(M,B,D,7.4,Hazard,6,5.4);Rod(M,V(-34,16,64),FMath::Lerp(A,B,.62),4,Alu,6);Rod(M,FMath::Lerp(A,B,.8)+V(0,0,14),FMath::Lerp(B,D,.2)+V(0,0,12),3.6,Alu,6);{const FSpot Bucket0(M,D,FRotator(28,0,0));RoundBox(M,V(-26,-19,-34),V(8,19,4),6,3,Slate,0xe7cf9c);for(int I=0;I<4;++I)Soft(M,V(-27,-14+I*9.3,-34),{10,4,5},Alu,FRotator(-20,0,0),1);}
        const FSkin Shine(M,ESurf::Glow);Lathe(M,V(-8,-14,109),{{6,0,0xffa733},{6,6,0xffa733},{0,9,0xffa733}},8);
    }
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I){const double A=PI*.25+I*PI*.5;const V Q=Rad(A,304,Water);Lathe(M,V(FMath::Clamp(Q.X,-226.,226.),FMath::Clamp(Q.Y,-226.,226.),Water),{{0,-14,Coral},{12,-10,Coral},{14,2,Coral},{10,10,White},{3,14,White},{3,34,White},{0,36,White}},10);}}
}

void StateOpenMoving(FSite& S,double Time)
{
    if(S.Kind==Tide::FlagPole)FlyMoving(S,S.Floor(0,0,4),MastHigh(S),MastCloth(S),Flying(),Time);
}
}
