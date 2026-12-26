#include "IslandFx.h"
#include "IslandFair.h"
#include "CoastalScene.h"
#include "IslandBuildProps.h"
#include "IslandCaptain.h"
#include "IslandHarbour.h"
#include "IslandInside.h"
#include "IslandRoads.h"
#include "IslandSound.h"
#include "IslandStage.h"
#include "IslandStorm.h"
#include "IslandVisitors.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"

// Animals. One stiff mesh per pose with up to eight joints that M_Critter turns, and a small mind for each of them:
// gulls that circle, perch and steal chips, sparrows and pigeons on the pavement, crabs at low tide, hens, cows and the cat.
using namespace Tide;
using namespace Tide::Clay;

namespace
{
constexpr int Wires=12;                  // floats per animal: eight joints, the coat, three spare
enum EBeast : int {GullUp,GullDown,Sparrow,CrabB,Hen,Cow,CatSit,CatNap,CatWalk,Dove,Beasts};
constexpr int Room[Beasts]={14,14,20,9,20,12,2,2,2,8};
constexpr double Nod=1,Roll=2,Yaw=3,Long=4,Grow=5,Kind0Roll=Roll;   // how a joint moves, as M_Critter reads it
// Geometry plus, for every vertex, the joint it rides on and a second one further out.
struct FPuppet
{
    Batch& B;TArray<TArray<FVector2f>> Extra;bool Still=false;   // Still: only the geometry, for animals that are part of a building
    struct FHinge {int Wire=0;double Kind=0;V At=V::ZeroVector;} In,Out;
    explicit FPuppet(Batch& To):B(To){Extra.SetNum(5);B.Surf=ESurf::Fur;}
    void Mark()
    {
        while(!Still&&Extra[0].Num()<B.Pos.Num())
        {
            Extra[0].Add(FVector2f(float(In.Wire),float(In.Kind)));Extra[1].Add(FVector2f(float(In.At.X),float(In.At.Y)));Extra[2].Add(FVector2f(float(In.At.Z),float(Out.Wire)));
            Extra[3].Add(FVector2f(float(Out.At.X),float(Out.At.Y)));Extra[4].Add(FVector2f(float(Out.At.Z),float(Out.Kind)));
        }
    }
    void Body(){Mark();In=Out=FHinge();}
    void Joint(int Wire,double Kind,V At){Mark();In={Wire,Kind,At};Out=FHinge();}
    void Tip(int Wire,double Kind,V At){Mark();Out={Wire,Kind,At};}
};
// One feather: a narrow vane with a round end, bowed, a pale shaft down its middle. Along runs to the tip, Up is its outer face. Both faces are drawn.
void Quill(Batch& M,const V& Root,const V& Along0,const V& Up0,double Reach,double Wide,double Bow,C Low,C High,C Under,double End=1.)
{
    const V Along=Along0.GetSafeNormal(),Side=V::CrossProduct(Up0,Along).GetSafeNormal(),Up=V::CrossProduct(Along,Side);
    static constexpr double Run[3]={0,.50,.86},Half[3]={.30,.50,.40};
    for(int Below=0;Below<2;++Below)
    {
        const int Base=M.Pos.Num();const V Out=Below?-Up:Up;
        for(int I=0;I<3;++I)for(double E:{-1.,0.,1.})
            M.Vertex(Root+Along*(Reach*Run[I])+Side*(E*Wide*Half[I]*(I==2?End:1.))+Up*((E?0.:Wide*.09)-Bow*Reach*Run[I]*Run[I]-Below*.4),(Out+Side*E*.42).GetSafeNormal(),Below?Shade(Under,.93+.07*Run[I]):Shade(Mix(Low,High,Run[I]),E==0?1.06:E<0?1.:.94));
        M.Vertex(Root+Along*Reach-Up*(Bow*Reach+Below*.3),Out,Below?Under:High);
        for(int I=0;I<2;++I)for(int J=0;J<2;++J){const int Q=Base+I*3+J;if(Below){M.TriangleIndex(Q,Q+1,Q+4);M.TriangleIndex(Q,Q+4,Q+3);}else {M.TriangleIndex(Q,Q+4,Q+1);M.TriangleIndex(Q,Q+3,Q+4);}}
        for(int J=0;J<2;++J){const int Q=Base+6+J;if(Below)M.TriangleIndex(Q,Q+1,Base+9);else M.TriangleIndex(Q,Base+9,Q+1);}
    }
}
// The arm of a wing: flat ovals strung along the span, top and underside in their own colour.
struct FRib {V At;double Deep,Thick;};               // Deep: half the chord, along X
void Arm(Batch& M,TConstArrayView<FRib> Ribs,C Above,C Below)
{
    constexpr int N=12;const int Base=M.Pos.Num(),Rows=Ribs.Num();
    for(int I=0;I<Rows;++I)for(int J=0;J<N;++J)
    {
        // Blunt in front, thin behind, a little hollow underneath.
        const double A=J*2*PI/N,Cs=FMath::Cos(A),Sn=FMath::Sin(A),Fat=Cs>0?1.:.55+.45*(1.+Cs);const auto& R=Ribs[I];
        M.Vertex(R.At+V(Cs*R.Deep,0,Sn*R.Thick*Fat*(Sn<0?.55:1.)),V(Cs*R.Thick,0,Sn*R.Deep).GetSafeNormal(),Sn>-.15?Shade(Above,.96+.08*Sn):Below);
        if(I){const int Q=Base+(I-1)*N,K=(J+1)%N;const bool Flip=Ribs[I].At.Y>Ribs[I-1].At.Y;M.TriangleIndex(Q+J,Flip?Q+N+J:Q+K,Q+N+K);M.TriangleIndex(Q+J,Q+N+K,Flip?Q+K:Q+N+J);}
    }
}
void Eye(Batch& M,V At,double R,C Ring=0)
{
    const double E=At.Y>0?1:-1;if(Ring)M.Oval(At-V(R*.1,E*R*.42,0),V(R*1.28,R*.82,R*1.28),Ring,12,7);
    M.Oval(At,V(R,R*.9,R),0x14191f,9,6);Kit::Spark(M,At+V(R*.42,E*R*.62,R*.46),R*.30,0xffffff);
}
// Wing of a gull, spread. Grey mantle with a white hem, black fingers with a white window in the outer two.
void GullWing(FPuppet& X,double E)
{
    auto& M=X.B;constexpr C Grey=0xa9b7c1,Pale=0xc6d0d7,White=0xf9fbfc,Black=0x2b333b;
    // Behind the arm: long secondaries, then two rows of coverts laid over them like tiles.
    X.Joint(0,E*Kind0Roll,V(0,E*6,4));
    {const FRib R[]={{V(2,E*3,3.6),10,3.4},{V(4,E*11,5.4),9.6,3.1},{V(6.6,E*21,6.8),8.8,2.7},{V(9.4,E*31,6.8),7.6,2.3},{V(10.6,E*38.5,6.2),6.4,1.9}};Arm(M,R,Grey,White);}
    for(int I=0;I<11;++I){const double T=I/10.,Y=5+T*33;Quill(M,V(FMath::Lerp(-3.,5.5,T),E*Y,FMath::Lerp(4.4,6.2,FMath::Sin(T*PI*.5))),V(-1,E*(.04+.16*T),-.10),V(0,0,1),FMath::Lerp(18.,17.,T),6.4,.05,Grey,I%2?0xf3f6f8:White,White,1.05);}
    for(int Row=0;Row<2;++Row)for(int I=0;I<8;++I){const double T=(I+.5*Row)/8.,Y=6+T*31;Quill(M,V(FMath::Lerp(5.,11.,T)-Row*4.4,E*Y,FMath::Lerp(6.8,8.4,FMath::Sin(T*PI*.6))-Row*.9),V(-1,E*(.05+.14*T),-.12),V(0,0,1),11.5,6.6,.06,Row?Grey:Pale,Row?Pale:0xb4c0c9,White,1.1);}
    X.Tip(1,E*Kind0Roll,V(0,E*37,5.6));
    {const FRib R[]={{V(10.6,E*35.5,6.2),6.6,2.},{V(9.8,E*43,5.4),5.6,1.7},{V(5.4,E*53,4.2),4.,1.3},{V(-.6,E*62,3.),2.2,.8}};Arm(M,R,Grey,White);}
    for(int I=9;I>=0;--I)
    {
        // The fan opens from the wrist outwards, each finger over the one before it.
        const double T=I/9.;const V Root(FMath::Lerp(7.,.5,T),E*FMath::Lerp(38.,61.,FMath::Pow(T,.85)),FMath::Lerp(5.6,3.4,T)+I*.10);const V Way(-FMath::Cos(FMath::Lerp(.14,1.16,T)),E*FMath::Sin(FMath::Lerp(.14,1.16,T)),-.06-.05*T);
        const double Reach=FMath::Lerp(18.,24.5,FMath::Sin(T*PI*.72));Quill(M,Root,Way,V(0,0,1),Reach,FMath::Lerp(6.2,4.8,T),.05,I<3?Grey:Mix(Grey,Black,.35+.06*I),I<2?White:Black,I<4?White:0x8b969f,.92);
        if(I>7)Quill(M,Root+Way*Reach*.70+V(0,0,.55),Way,V(0,0,1),Reach*.17,3.2,0,White,White,White,1.2);
    }
    for(int I=0;I<7;++I){const double T=I/6.;const V Way(-FMath::Cos(FMath::Lerp(.12,.82,T)),E*FMath::Sin(FMath::Lerp(.12,.82,T)),-.10);Quill(M,V(FMath::Lerp(11.5,3.,T),E*FMath::Lerp(37.,57.,T),FMath::Lerp(7.2,4.6,T)),Way,V(0,0,1),11,5.6,.05,Pale,Grey,White,1.1);}
}
void Sculpt(FPuppet& X,int Kind)
{
    using namespace Kit;auto& M=X.B;
    switch(Kind)
    {
    case GullUp:
    {
        constexpr C Snowy=0xfcfdfd,Beak=0xffb52e,Leg=0xff9a3c;
        for(int I=0;I<9;++I){const double T=(I-4)/4.;Quill(M,V(-19,T*4.4,2.6-FMath::Abs(T)*.5+(I%2)*.35),V(-1,T*.42,.02),V(0,0,1),29-FMath::Abs(T)*3.,6.6,-.03,Snowy,I%2?0xf1f5f7:Snowy,0xdfe6ea,1.15);}
        Worm(M,Curve({{V(-29,0,3.4),1.4,Snowy},{V(-21,0,2.6),5.4,Snowy},{V(-9,0,.4),9.4,Snowy},{V(4,0,-.8),10.4,Snowy},{V(14,0,1),8.8,Snowy},{V(20.5,0,4.6),7.2,Snowy},{V(26.5,0,7),7.9,Snowy},{V(32,0,7.4),6.1,Snowy},{V(35,0,6.8),2.6,Snowy}},2),16,V(1,.96,1.03));
        for(int I=0;I<9;++I)for(double E:{-1.,1.}){const double T=I/8.;Quill(M,V(6-T*20,E*(8.2-T*2.6),4.6-T*.6),V(-1,E*.10,-.16),V(0,E*.8,.7),10,5.4,.08,0xf2f5f7,Snowy,Snowy,1.1);}
        for(double E:{-1.,1.})Eye(M,V(30.4,E*5.9,9.6),1.75,0xf2c44e);
        M.Surf=ESurf::Plastic;
        Worm(M,Curve({{V(33.4,0,7.2),3.,Beak},{V(38.5,0,6.9),2.5,Beak},{V(43.6,0,5.8),1.9,0xffa92e},{V(46.6,0,3.6),.9,0xf2913a},{V(47,0,2.2),.2,0xf2913a}},2),10,V(1,.72,1));
        Worm(M,Curve({{V(33.4,0,4.8),2.2,0xf7a527},{V(39,0,3.9),1.7,0xf7a527},{V(42.4,0,3.4),1.2,0xe2452f},{V(44.6,0,3.2),.2,0xf2913a}},1),8,V(1,.80,1));for(double E:{-1.,1.})M.Oval(V(38.6,E*1.7,7.7),V(1.3,.4,.5),0xb8741c,6,3);
        for(double E:{-1.,1.}){Worm(M,Curve({{V(-7,E*4.2,-7.4),1.5,Leg},{V(-20,E*4,-5.4),1.2,Leg},{V(-28,E*4,-4.6),1.1,Leg}},1),6);for(int I=-1;I<=1;++I)Worm(M,{{V(-28,E*4,-4.6),.9,Leg},{V(-37,E*4+I*3.2,-4.4),.3,Leg}},4);M.Tri(V(-28,E*4,-4.6),V(-36,E*4-3,-4.4),V(-36,E*4+3,-4.4),0xf08a34);M.Tri(V(-28,E*4,-4.7),V(-36,E*4+3,-4.5),V(-36,E*4-3,-4.5),0xf08a34);}
        M.Surf=ESurf::Fur;for(double E:{-1.,1.})GullWing(X,E);
        X.Joint(5,Grow,V(46,0,1));M.Surf=ESurf::Skin;Soft(M,V(47,0,0),{4.6,21,4.6},0xffc845,FRotator(0,12,0),1.4);break;
    }
    case GullDown:
    {
        constexpr C Snowy=0xfcfdfd,Grey=0xa9b7c1,Pearl=0xbcc7cf,Black=0x2b333b,Leg=0xff9a3c;
        for(int I=0;I<5;++I){const double T=(I-2)/2.;Quill(M,V(-17,T*3.6,24.6-FMath::Abs(T)),V(-1,T*.20,-.10),V(0,0,1),23,6.4,0,Snowy,Snowy,0xdfe6ea,1.1);}
        Worm(M,Curve({{V(-26,0,24.6),1.6,Snowy},{V(-17,0,24),7.2,Snowy},{V(-3,0,25),11.4,Snowy},{V(8,0,28),11.2,Snowy},{V(13.4,0,33),8.6,Snowy},{V(14.6,0,38),6.6,Snowy}},2),16,V(1,.94,1));
        for(double E:{-1.,1.})
        {
            X.Joint(3,E*Nod,V(-1,E*4.2,19));M.Surf=ESurf::Plastic;Worm(M,Curve({{V(-1,E*4.2,19),2.2,0xf3d6b4},{V(-1.6,E*4.2,14),1.5,Leg},{V(-2.2,E*4.2,9.6),1.7,Leg},{V(-.6,E*4.2,1.8),1.2,Leg}},1),7);
            for(int I=-1;I<=1;++I)Worm(M,{{V(-.6,E*4.2,1.7),1.1,Leg},{V(5,E*4.2+I*2.2,1.4),.9,Leg},{V(9.6,E*4.2+I*3.9,.7),.35,0x6a4a34}},5);M.Tri(V(-.6,E*4.2,1.3),V(8.4,E*4.2+3.4,.9),V(8.4,E*4.2-3.4,.9),0xf08a34);M.Tri(V(-.6,E*4.2,1.3),V(8.4,E*4.2-3.4,.9),V(8.4,E*4.2+3.4,.9),0xf08a34);Worm(M,{{V(-.6,E*4.2,1.8),.8,Leg},{V(-4.6,E*4.2,1),.3,Leg}},4);M.Surf=ESurf::Fur;
        }
        for(double E:{-1.,1.})
        {
            // Folded: mantle, three rows of coverts like roof tiles, black tips crossed over the tail.
            X.Joint(5,E*Roll,V(2,E*8,33));M.Oval(V(-3,E*8.2,28.4),V(16.4,4.4,8.2),Grey,14,9);
            for(int I=0;I<5;++I)Quill(M,V(-11-I*.6,E*(8.4-I*.5),30.4-I*1.5),V(-1,E*-.17,-.13+I*.015),V(0,E*.75,.65),31-I*2.6,4.8,0,Mix(Grey,Black,.75),Black,Black,.8);
            for(int I=0;I<3;++I)Quill(M,V(-11-I*.6,E*(8.4-I*.5),30.8-I*1.5)+V(-1,E*-.17,-.13+I*.015).GetSafeNormal()*(27.6-I*2.6)+V(0,E*.4,.35),V(-1,E*-.17,-.13),V(0,E*.75,.65),3.6,3.2,0,Snowy,Snowy,Snowy,1.2);
            for(int Row=2;Row>=0;--Row)for(int I=0;I<6;++I){const double T=(I+.5*(Row%2))/6.,A=.62+Row*.52;Quill(M,V(11-T*21,E*(4.6+FMath::Sin(A)*8.2-T*.6),25.6+FMath::Cos(A)*9.2-T*1.6),V(-1,E*.02,-.15),V(0,E*FMath::Sin(A),FMath::Cos(A)),Row==2?15:11.5,6.4,.07,Row==1?Pearl:Grey,Row==2?Snowy:Row?Grey:Pearl,Grey,1.1);}
        }
        X.Joint(0,Nod,V(9,0,31));Worm(M,Curve({{V(9,0,30),8.6,Snowy},{V(13,0,37),7.2,Snowy},{V(15.6,0,42.6),7.3,Snowy}},2),14);
        X.Tip(1,Yaw,V(14,0,42));Worm(M,Curve({{V(8.6,0,43.4),1.4,Snowy},{V(11,0,45),6.6,Snowy},{V(16.6,0,46.6),8.3,Snowy},{V(22.4,0,46.4),6.8,Snowy},{V(25.6,0,45.4),2.8,Snowy}},2),16,V(1,.96,1));for(double E:{-1.,1.})Eye(M,V(21,E*6.5,48.4),1.8,0xf2c44e);
        M.Surf=ESurf::Plastic;Worm(M,Curve({{V(23.6,0,46.2),3.,0xffb52e},{V(29,0,45.8),2.5,0xffb52e},{V(34.4,0,44.6),1.9,0xffa92e},{V(37.6,0,42.4),.9,0xf2913a},{V(38,0,41),.2,0xf2913a}},2),10,V(1,.72,1));
        Worm(M,Curve({{V(23.6,0,43.8),2.2,0xf7a527},{V(30,0,42.8),1.7,0xf7a527},{V(33.4,0,42.2),1.2,0xe2452f},{V(35.6,0,42),.2,0xf2913a}},1),8,V(1,.8,1));for(double E:{-1.,1.})M.Oval(V(29,E*1.7,46.6),V(1.3,.4,.5),0xb8741c,6,3);
        X.Tip(6,Grow,V(36,0,42));M.Surf=ESurf::Skin;Soft(M,V(37,0,41),{4.6,21,4.6},0xffc845,FRotator(0,12,0),1.4);break;
    }
    case Sparrow:case Dove:
    {
        // The coat is painted over all of it, so the tones here only say what is darker and what is lighter.
        const bool Big=Kind==Dove;constexpr C Snowy=0xffffff;const C Back=Big?0xe9ebee:0xd8c3b2,Belly=Big?0xffffff:0xfff6ea,Dusky=Big?0x5a606c:0x6f5a4d,Mid=Big?0xc9ced6:0xb79c88;
        for(int I=0;I<5;++I){const double T=(I-2)/2.;Quill(M,V(-7,T*2.,12.6-FMath::Abs(T)*.4),V(-1,T*.22,.10),V(0,0,1),Big?16.5:15,Big?4.4:3.6,0,Mid,Big?Dusky:Mid,Mid,1.05);if(Big)Quill(M,V(-7,T*2.,12.9-FMath::Abs(T)*.4),V(-1,T*.22,.10),V(0,0,1),12.5,4.5,0,Back,Mid,Mid,1.1);}
        if(Big)Worm(M,Curve({{V(-12,0,12.4),1.,Back},{V(-7,0,11),5.2,Back},{V(1,0,9.6),7.3,Snowy},{V(6.4,0,10.6),7.,Snowy},{V(8.6,0,14.6),4.6,0xb8d9cc},{V(9.4,0,18.6),3.5,0xc9b4da}},2),14,V(1,.94,1));
        else Worm(M,Curve({{V(-12,0,12.4),.9,Back},{V(-7,0,11.2),4.8,Back},{V(0,0,9.8),7.1,Belly},{V(5.6,0,10.8),6.6,Belly},{V(8.4,0,14.4),5.,0xeadbcb}},2),13,V(1,.94,1));
        M.Oval(V(-2.6,0,13.6),V(8.6,5.4,3.6),Back,10,6);
        for(double E:{-1.,1.}){X.Joint(4,Grow,V(0,E*2.6,6));M.Surf=ESurf::Plastic;const C Leg=Big?0xf0796a:0xc98a5a;Worm(M,{{V(-.4,E*2.6,6),1.1,Leg},{V(-.8,E*2.7,3.4),.62,Leg},{V(.4,E*2.8,.7),.62,Leg}},5);for(int I=-1;I<=1;++I)Worm(M,{{V(.4,E*2.8,.7),.55,Leg},{V(4.8-FMath::Abs(I)*.8,E*2.8+I*1.8,.35),.22,0x4b4038}},4);Worm(M,{{V(.4,E*2.8,.7),.5,Leg},{V(-2.4,E*2.8,.35),.2,0x4b4038}},4);M.Surf=ESurf::Fur;}
        for(double E:{-1.,1.})
        {
            X.Joint(0,E*Roll,V(0,E*5.6,12));X.Tip(1,Long,V(0,E*5.6,12));
            {const FRib R[]={{V(3,E*3.6,12.2),6.4,2.1},{V(4,E*10,12.8),5.2,1.6},{V(4,E*17,12.6),3.4,1.}};Arm(M,R,Back,Belly);}
            for(int I=0;I<6;++I){const double T=I/5.;Quill(M,V(FMath::Lerp(-1.,1.,T),E*FMath::Lerp(5.,16.,T),12.5),V(-1,E*(.05+.3*T),-.04),V(0,0,1),FMath::Lerp(9.,10.,T),4.2,.03,Mid,Dusky,Mid,1.05);}
            for(int I=0;I<6;++I){const double T=I/5.,A=FMath::Lerp(.42,1.18,T);Quill(M,V(FMath::Lerp(2.6,1.6,T),E*FMath::Lerp(15.,18.5,T),12.5+I*.06),V(-FMath::Cos(A),E*FMath::Sin(A),-.05),V(0,0,1),FMath::Lerp(11.,14.,T),3.3,.03,Mid,Dusky,Mid,.9);}
            for(int Row=0;Row<2;++Row)for(int I=0;I<5;++I){const double T=(I+.5*Row)/5.;Quill(M,V(FMath::Lerp(5.6,6.,T)-Row*3.2,E*FMath::Lerp(4.8,17.,T),13.9-Row*.5),V(-1,E*(.05+.2*T),-.08),V(0,0,1),6.6,4.2,.05,Back,Row&&Big?Dusky:Row?Belly:Mid,Mid,1.1);}
        }
        const double Hz=Big?21.4:17.2,Hx=Big?10.2:9.2,Hr=Big?4.7:5.8;
        X.Joint(2,Nod,V(6,0,13));X.Tip(3,Yaw,V(7,0,15));M.Oval(V(Hx,0,Hz),V(Hr*1.06,Hr*.96,Hr),Big?0xc3cad6:0xf1e7dd,13,9);
        if(!Big){M.Oval(V(Hx-1.2,0,Hz+1.7),V(5.8,5.3,4.4),0xc4a48c,12,8);M.Oval(V(Hx+3.4,0,Hz-3.),V(2.9,3.,2.4),0x5b4a40,9,6);for(double E:{-1.,1.})M.Oval(V(Hx+1.6,E*4.4,Hz-1),V(2.2,1.6,1.8),Snowy,8,5);}
        for(double E:{-1.,1.})Eye(M,V(Hx+Hr*.56,E*Hr*.72,Hz+Hr*.20),Big?1.:1.2,Big?C(0xff9a5a):C(0));
        M.Surf=ESurf::Plastic;Worm(M,Curve({{V(Hx+Hr*.78,0,Hz-.5),1.75,Big?C(0xf4f0ec):C(0x5a4a40)},{V(Hx+Hr*1.25,0,Hz-.9),1.2,0x4b4038},{V(Hx+Hr*1.7,0,Hz-1.7),.2,0x3a322c}},1),8,V(1,.86,1));break;
    }
    case CrabB:
        M.Surf=ESurf::Plastic;M.Oval(V(0,0,9),V(11,15,6.4),0xff6f3f,11,6);M.Oval(V(-1,0,11.6),V(8.6,12,4.6),0xff8a55,10,5);for(double E:{-1.,1.}){M.Tube(V(8,E*4,12),V(10,E*4.6,19),1.2,1.1,0xff8a55,5);M.Oval(V(10.4,E*4.8,20.6),V(2.9),0xffffff,7,5);Kit::Spark(M,V(12.8,E*4.9,21),1.5,0x14191f);}
        for(double E:{-1.,1.})for(int I=0;I<3;++I){const double Q=(I-1)*7.-1;X.Joint(I%2,E*Roll,V(Q,E*12,8));Worm(M,{{V(Q,E*11,8),1.9,0xf0592e},{V(Q*1.35,E*21,11),1.7,0xff7f4c},{V(Q*1.6,E*28,.6),.4,0xffb08a}},5);}
        for(double E:{-1.,1.}){X.Joint(2,Nod,V(7,E*11,8));Worm(M,{{V(7,E*11,8),2.6,0xf0592e},{V(15,E*17,9),2.6,0xff6f3f}},5);M.Oval(V(20,E*15,10),V(7.4,5.4,5.4),0xff5a30,8,5);Worm(M,{{V(22,E*17.6,11),2.6,0xffe3cc},{V(29,E*16.6,13),1.6,0xfff4e8},{V(31,E*13.6,13),.3,0xfff4e8}},5);Worm(M,{{V(22,E*12,10),2,0xffe3cc},{V(28,E*11.4,11),1.2,0xfff4e8},{V(30,E*12.6,12),.3,0xfff4e8}},5);}break;
    case Hen:
        M.Oval(V(-1,0,29),V(24,18.6,18.6),0xffffff,12,8);M.Oval(V(7,0,27),V(18,17,17),0xffffff,11,7);
        for(double E:{-1.,1.}){X.Joint(E<0?0:1,Nod,V(0,E*7,16));M.Surf=ESurf::Plastic;M.Tube(V(0,E*7,17),V(1,E*7,2),2,1.7,0xffa733,6);for(int I=-1;I<=1;++I)M.Tube(V(0,E*7,1.8),V(10,E*7+I*4.6,1),1.4,.8,0xffa733,4);M.Tube(V(0,E*7,1.8),V(-5,E*7,1),1.2,.7,0xffa733,4);M.Surf=ESurf::Fur;}
        for(double E:{-1.,1.}){X.Joint(4,E*Roll,V(4,E*15,36));M.Oval(V(-4,E*17,29),V(15.6,4.4,10.4),0xf0e8dc,12,8);for(int Row=2;Row>=0;--Row)for(int I=0;I<4;++I)Quill(M,V(7-I*5.-Row,E*(19.2+(I%2)*.4),35.6-Row*5.2-I*.6),V(-1,E*.04,-.20),V(0,E,.25),15.5+Row*2.5,7.,.05,0xf4ece0,Row==2?0xcbb9a2:0xe2d6c6,0xd6c8b6,1.1);}
        X.Body();for(int Row=0;Row<4;++Row)for(int I=0;I<9;++I){const double T=Row/4.,A=(I-4+.5*(Row%2))*.36;Quill(M,V(17-T*32,FMath::Sin(A)*(17.4-T*2.),29+FMath::Cos(A)*(17.2-T*1.6)-(1.-T)*2.),V(-1,FMath::Sin(A)*.10,.05-.26*(1.-T)),V(.12*(1.-T),FMath::Sin(A),FMath::Cos(A)),14,9.4,.07,0xfffdf8,Row%2?0xe9dfd0:0xf4ece0,0xe2d6c6,1.15);}
        X.Joint(5,Nod,V(-18,0,34));for(int I=-3;I<=3;++I){Quill(M,V(-14,I*2.2,35),V(-.62,I*.13,.62-FMath::Abs(I)*.07),V(.6,I*.2,.6),30-FMath::Abs(I)*2.4,7.6,.10,0xf0e8dc,I%2?0xcdbda8:0xdccfbd,0xd6c8b6,1.05);Quill(M,V(-13,I*2.,33),V(-.80,I*.16,.36),V(.4,I*.2,.8),22,8,.10,0xf7f0e6,0xe6dac8,0xd6c8b6,1.1);}
        X.Joint(2,Nod,V(13,0,36));Worm(M,{{V(11,0,32),14,0xffffff},{V(17,0,46),9.6,0xffffff},{V(20,0,56),8,0xffffff}},10);
        X.Tip(3,Nod,V(18,0,54));M.Oval(V(21,0,60),V(10,9.2,9.6),0xffffff,10,7);Eye(M,V(27.4,6.4,62.4),2);Eye(M,V(27.4,-6.4,62.4),2);
        M.Surf=ESurf::Plastic;M.Tube(V(29,0,59.6),V(38,0,57),3.8,.3,0xffb02e,6);for(int I=0;I<4;++I)M.Oval(V(13+I*5.,0,69.6+(I==1||I==2?2.6:0)),V(3.4,1.9,4.4+(I==1?1.2:0)),0xe8392f,7,4);M.Oval(V(29,0,52.4),V(2.6,2.2,4.2),0xe8392f,7,4);break;
    case Cow:
    {
        constexpr C Hide=0xfdfaf4,Patch=0x3a3536;M.Oval(V(-6,0,64),V(52,28,27),Hide,14,9);M.Oval(V(26,0,67),V(26,25,25),Hide,12,8);
        const V Spots[]={V(-28,14,78),V(4,-15,80),V(-46,-10,66),V(18,20,62),V(-14,-24,58)};for(int I=0;I<5;++I)M.Oval(Spots[I],V(17-I*1.2,11,10+I%2*3.),Patch,16,10,.10);M.Oval(V(-22,0,42),V(11,10,6),0xffc2c0,12,7);for(double Lx:{-26.,-18.})for(double E:{-1.,1.})M.Tube(V(Lx,E*4.4,38),V(Lx,E*4.8,33),1.6,1.1,0xf3a9a6,7);
        for(int I=0;I<4;++I){const double Lx=I<2?26:-34,E=I%2?1:-1;X.Joint(I,Nod,V(Lx,E*15,50));
            // Thigh, knee, shin and a cloven hoof.
            Worm(M,Curve({{V(Lx,E*13,62),13,Hide},{V(Lx,E*15,48),10.6,Hide},{V(Lx+(I<2?1.4:-2.),E*15,31),7.4,Hide},{V(Lx+1,E*15,24),7.6,Hide},{V(Lx+1,E*15,13),6.2,Hide},{V(Lx+1.4,E*15,7),7.2,Hide}},2),13,V(1,.92,1));
            if(I==1||I==2)M.Oval(V(Lx-.4,E*17.4,38),V(8.4,6.8,10.5),Patch,14,9,.10);
            M.Surf=ESurf::Plastic;for(double T:{-1.,1.})Worm(M,Curve({{V(Lx+1.6,E*15+T*3.2,8.4),4.6,0x5a5154},{V(Lx+2.8,E*15+T*3.5,3.4),5.1,0x4a4346},{V(Lx+3.2,E*15+T*3.6,.2),5.2,0x3c3639}},1),9,V(1.1,.80,1));M.Surf=ESurf::Fur;}
        X.Joint(6,Roll,V(-56,0,80));Worm(M,{{V(-55,0,80),3,Hide},{V(-62,0,64),2.6,Hide},{V(-62,0,44),2.2,Hide}},6);for(int I=0;I<6;++I){const double A=I*PI/3;Quill(M,V(-62,0,45),V(FMath::Cos(A)*.24,FMath::Sin(A)*.24,-1),V(FMath::Cos(A),FMath::Sin(A),.2),17,6.4,.06,Patch,0x54494b,Patch,.7);}
        X.Joint(4,Nod,V(38,0,74));Worm(M,Curve({{V(30,0,68),22,Hide},{V(46,0,78),17.4,Hide},{V(60,0,88),13,Hide}},2),16);
        X.Tip(5,Nod,V(58,0,88));M.Oval(V(70,0,88),V(20,14.6,15.4),Hide,18,12);M.Oval(V(66,7,95),V(12,8.6,8.4),Patch,14,9);M.Oval(V(86,0,80),V(11,12.6,9.6),0xffc2b8,16,10);M.Oval(V(90.5,0,74.6),V(6.4,9,3.),0xf0aaa2,12,6);for(int I=0;I<5;++I)Quill(M,V(57+I%2,(I-2)*2.6,102),V(.86,(I-2)*.16,-.42),V(.4,0,.9),13+I%2*2.,5,.12,Hide,0xefe6d8,Hide,.7);
        for(double E:{-1.,1.}){Eye(M,V(77,E*11.2,93),2.9);M.Oval(V(95.4,E*4.6,82),V(1.4,2.2,1.8),0xa8655f,6,4);Worm(M,Curve({{V(58,E*10,97),3.4,E>0?C(Patch):C(Hide)},{V(57.6,E*19,97),6.4,E>0?C(Patch):C(Hide)},{V(57,E*28,94),5,E>0?C(Patch):C(Hide)},{V(56.6,E*34,91),.4,E>0?C(Patch):C(Hide)}},2),10,V(1,1,.62));M.Oval(V(60.4,E*22,95.4),V(2.6,8.6,3.2),0xffc2b8,10,6);}
        M.Surf=ESurf::Plastic;for(double E:{-1.,1.})Worm(M,{{V(60,E*9,102),2.8,0xe9dcc0},{V(59,E*13,109),1.8,0xe9dcc0},{V(61,E*13,114),.3,0x8a7a62}},5);Soft(M,V(56,-31,90),{2,7,9},0xffd02e,FRotator::ZeroRotator,.6);break;
    }
    case CatSit:case CatNap:case CatWalk:
    {
        constexpr C Fur0=0xf5a24a,Stripe=0xd97f34,Milk=0xfff3e2;
        auto Head=[&](V Q,bool Asleep)
        {
            M.Oval(Q,V(11.4,12.4,10.8),Fur0,12,8);for(double E:{-1.,1.})M.Oval(Q+V(7.8,E*2.5,-3.6),V(5.,4.3,4.2),Milk,10,7);M.Oval(Q+V(8.2,0,-6),V(3.6,3.4,2.6),Milk,9,6);M.Oval(Q+V(12.4,0,-1.5),V(1.1,1.7,1.1),0xe98a86,8,5);
            for(double E:{-1.,1.})for(int I=0;I<3;++I){const V A=Q+V(10.6,E*4.2,-3.2-I*.9),B=Q+V(9.4,E*17.5,-1.4-I*2.6);M.Tri(A+V(0,0,.32),A-V(0,0,.32),B,0xffffff);M.Tri(A-V(0,0,.32),A+V(0,0,.32),B,0xffffff);}
            for(int I=-1;I<=1;++I)Soft(M,Q+V(5.6-FMath::Abs(I)*1.4,I*4.2,9.4),{6,1.8,2},Stripe,FRotator(-22,0,0),.6);
            for(double E:{-1.,1.}){if(Asleep)Soft(M,Q+V(10.2,E*5.2,1),{1.2,4.2,1},0x3a2a22,FRotator(0,E*18,0),.3);else {M.Oval(Q+V(9.8,E*5.2,1.8),V(1.9,2.3,2.9),0x1d2426,7,5);Kit::Spark(M,Q+V(11.4,E*4.8,3),.9,0xffffff);}}
        };
        auto Ears=[&](V Q){for(double E:{-1.,1.}){Worm(M,Curve({{Q+V(-1.4,E*6.6,5.6),5.2,Fur0},{Q+V(-1.6,E*7.8,10),3.7,Fur0},{Q+V(-1.8,E*8.8,14.6),1.5,Stripe},{Q+V(-1.8,E*9.2,16.6),.2,Stripe}},1),9,V(.62,1,1));Worm(M,Curve({{Q+V(1.2,E*6.8,7.4),2.9,0xffb9a6},{Q+V(.4,E*7.9,10.6),2.,0xffb9a6},{Q+V(-.6,E*8.8,14),.2,0xffb9a6}},1),7,V(.45,1,1));}};
        if(Kind==CatSit)
        {
            Worm(M,{{V(-10,0,1),3,Fur0},{V(-9,0,6),13,Fur0},{V(-5,0,17),12.4,Fur0},{V(2,0,28),9.4,Fur0},{V(5,0,36),6,Fur0}},11);M.Oval(V(6.4,0,21),V(6.6,6.8,10),Milk,9,6);for(double E:{-1.,1.}){M.Oval(V(-3,E*9.4,7),V(11,5.4,7),Fur0,9,6);M.Oval(V(6.4,E*10,2.4),V(6,3.6,2.6),Milk,7,4);}for(int I=0;I<3;++I)Soft(M,V(-15.4+I*3.6,0,16+I*6.),{3,13,2.4},Stripe,FRotator(-58+I*4,0,0),.8);
            Worm(M,{{V(6,-4.6,22),4,Fur0},{V(10,-4.6,10),3.4,Fur0},{V(11,-4.6,2.6),3.4,Milk},{V(13,-4.6,1.6),2.4,Milk}},7);
            X.Joint(2,Nod,V(5,4.6,23));Worm(M,{{V(6,4.6,22),4,Fur0},{V(10,4.6,10),3.4,Fur0},{V(11,4.6,2.6),3.4,Milk},{V(13,4.6,1.6),2.4,Milk}},7);
            X.Joint(3,Yaw,V(-16,0,4));Worm(M,{{V(-15,0,5),4,Fur0},{V(-24,5,4.4),3.6,Fur0},{V(-26,13,4.6),3.4,Stripe}},7);X.Tip(4,Yaw,V(-26,13,4.6));Worm(M,{{V(-26,12.6,4.6),3.4,Fur0},{V(-20,21,5),3.2,Fur0},{V(-10,24,6),2.8,Milk},{V(-6,24,7),.4,Milk}},7);
            X.Joint(0,Yaw,V(5,0,38));X.Tip(1,Nod,V(5,0,38));Head(V(8,0,45),false);Ears(V(8,0,45));
            X.Joint(5,Grow,V(8,0,31));M.Surf=ESurf::Plastic;Lathe(M,V(4.6,0,33),{{8.6,0,0x2f80ed},{8.6,2.4,0x2f80ed}},12);Soft(M,V(13.4,0,25),{1.4,8,10},0xffffff,FRotator(-10,0,0),.5);Soft(M,V(14.2,0,27.4),{.8,6,2.4},0x2f80ed,FRotator(-10,0,0),.3);
        }
        else if(Kind==CatNap)
        {
            X.Joint(0,Grow,V(0,0,0));M.Oval(V(-2,0,9),V(22,18,10.4),Fur0,13,8);for(int I=0;I<4;++I){const double A=2.1+I*.5;Soft(M,V(FMath::Cos(A)*15-2,FMath::Sin(A)*12,17.6),{3,11,2},Stripe,FRotator(0,FMath::RadiansToDegrees(A),0),.8);}
            Worm(M,{{V(-14,-12,5),4.4,Fur0},{V(0,-19,4.4),4.2,Fur0},{V(14,-15,4.4),3.8,Stripe}},7);
            X.Joint(1,Yaw,V(14,-15,4.4));Worm(M,{{V(13,-15.4,4.4),3.8,Fur0},{V(22,-7,4.4),3.4,Fur0},{V(24,2,4.6),2.8,Milk},{V(23,6,5),.4,Milk}},7);
            X.Body();{const FSpot Turned(M,V(13,7,10.6),24);Head(V::ZeroVector,true);X.Joint(2,Nod,V(12,7,17));Ears(V::ZeroVector);}
        }
        else
        {
            Worm(M,{{V(-20,0,24),2,Fur0},{V(-17,0,23),9,Fur0},{V(-2,0,22),9.6,Fur0},{V(13,0,24),9,Fur0},{V(19,0,28),5,Fur0}},11);M.Oval(V(0,0,17),V(17,7,5),Milk,9,5);for(int I=0;I<4;++I)Soft(M,V(-15+I*8,0,31.6),{2.6,12,2},Stripe,FRotator::ZeroRotator,.7);
            for(int I=0;I<4;++I){const double Lx=I<2?12:-14,E=I%2?1:-1;X.Joint(I,Nod,V(Lx,E*5,20));Worm(M,{{V(Lx,E*5,20),5,Fur0},{V(Lx,E*5,9),3.6,Fur0},{V(Lx+1,E*5,2.4),3.4,Milk},{V(Lx+4,E*5,1.8),2.2,Milk}},7);}
            X.Joint(6,Nod,V(-20,0,26));Worm(M,{{V(-19,0,26),4,Fur0},{V(-27,0,36),3.6,Fur0},{V(-28,0,46),3.4,Stripe},{V(-24,0,54),2.8,Milk},{V(-22,0,56),.4,Milk}},7);
            X.Joint(4,Nod,V(17,0,29));X.Tip(5,Yaw,V(17,0,31));Head(V(23,0,35),false);Ears(V(23,0,35));
        }
        break;
    }
    default:break;
    }
    X.Mark();
}
#if TIDE_TOOLS
P GZoo(999,999);
FAutoConsoleCommand GZooCommand(TEXT("Tide.Zoo"),TEXT("Tide.Zoo <x> <y>: one of every animal in rows, away again without numbers."),FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args){GZoo=Args.Num()>1?P(FCString::Atod(*Args[0]),FCString::Atod(*Args[1])):P(999,999);}));
#endif
inline double Approach(double A,double B,double Rate,double Dt){return A+(B-A)*(1.-FMath::Exp(-Rate*Dt));}
}

void Tide::Fx::Beast(Batch& M,int Type)
{
    const TGuardValue<ESurf> Skin(M.Surf,ESurf::Fur);const TGuardValue<double> Calm0(M.Sway,0);const int From=M.Col.Num();
    FPuppet X(M);X.Still=true;Sculpt(X,Type==3?Hen:Cow);
    if(Type==1)for(int I=From;I<M.Col.Num();++I){auto& K=M.Col[I];K.G=uint8(K.G*.74);K.B=uint8(K.B*.52);}    // the brown one
}

struct FFxLife
{
    struct FHerd {int Part=-1;TArray<FTransform> At;TArray<float> Wire;int Used=0,Before=0;bool Shown=false;};
    struct FPerch {V At;double Way=0;bool Low=false;};
    struct FGull {int Mode=0,Perch=-1,Prey=0,Turn=1;double Base=0,Swoop=0,Long=1;V From=V::ZeroVector,Lead=V::ZeroVector,At=V::ZeroVector,Speed=V::ZeroVector,Goal=V::ZeroVector;double Yaw=0,Bank=0,Beat=0,Power=1,Until=0,Look=0,LookGoal=0,NextLook=0,Nod=0,NodGoal=0,Fold=0,Angle=0,Radius=900,High=600,Seed=0;bool Chip=false;};
    struct FBird {V At=V::ZeroVector,From=V::ZeroVector,To=V::ZeroVector;double Yaw=0,Start=0,Length=1,High=20,Next=0,Nod=0,NodGoal=0,Look=0,LookGoal=0,Size=1,Seed=0;int Mode=0;C Coat=0xffffff;};
    struct FFlock {V Home=V::ZeroVector;double Until=0;bool Out=false;TArray<FBird> Birds;};
    struct FCrab {V At=V::ZeroVector;double Yaw=0,Until=0,Way=1,Gait=0,Deep=0,Wave=0;int Mode=0;bool Live=false;};
    struct FGrazer {P At=P::ZeroVector,Goal=P::ZeroVector;double Yaw=0,Gait=0,Pace=0,Until=0,Nod=0,Head=0,Flap=0,Seed=0;int Mode=0;};
    struct FCat {P At=P(-284,-150);double Yaw=205,Until=0,Gait=0,Look=0,Tilt=0,Paw=0,Since=0;int Mode=0,Spot=0;int Place=0;};
    FHerd Herds[Beasts];
    TArray<FPerch> Perches;TArray<FGull> Gulls;FFlock Flocks[3];FCrab Crabs[7];TMap<int,TArray<FGrazer>> Yards;FCat Cat;
    TArray<P> Folk;                      // everybody on foot near the picture, in cm
    TArray<int> Squares;                 // places in the picture with a pavement worth pecking at
    double NextList=0,NextFish=0,NextSwoop=0;bool Dare=false;
    void Show(int Kind,const V& At,const FRotator& R,double Size,std::initializer_list<double> Joints,C Coat=0)
    {
        auto& H=Herds[Kind];if(H.Used>=Room[Kind])return;const int I=H.Used++;
        H.At[I]=FTransform(R.Quaternion(),At,V(Size));float* W=&H.Wire[I*Wires];int J=0;for(double X:Joints)if(J<8)W[J++]=float(X);for(;J<8;++J)W[J]=0;W[8]=float(Coat&0xffffff);
    }
};

void UIslandFx::Tempt(){if(Life)Life->Dare=true;}
void UIslandFx::Hop(){if(Life)Life->NextFish=0;}
void UIslandFx::Gull(const FVector& At,const FRotator& Lie,double Beat,double Force){Guests.Add({GullUp,At+V(0,0,-Force*7.*FMath::Sin(Beat+.5)),Lie,1.18,{float(.16+Force*.58*FMath::Sin(Beat)),float(-.16+Force*.62*FMath::Sin(Beat-1.05)),0,0,0,-1.f,0}});}
void UIslandFx::Cat(const FVector& At,double Heads,double Gait){const float Leg=float(FMath::Sin(Gait));Guests.Add({CatWalk,At+V(0,0,FMath::Abs(Leg)*1.2),FRotator(0,Heads,0),1.2,{Leg*.5f,-Leg*.5f,-Leg*.46f,Leg*.46f,float(-.08+.04*FMath::Sin(Gait*2)),float(FMath::Sin(Gait*.12)*.3),float(.10*FMath::Sin(Gait*.31))}});}
void UIslandFx::ClearLife()
{
    if(!Life)return;
    Life->Perches.Reset();Life->Gulls.Reset();for(auto& F:Life->Flocks)F=FFxLife::FFlock();for(auto& X:Life->Crabs)X=FFxLife::FCrab();Life->Yards.Reset();Life->Cat=FFxLife::FCat();Life->NextList=Life->NextFish=Life->NextSwoop=0;Life->Squares.Reset();
    // Everybody drawn so far is put away with the next picture. Forgotten, they would hang in the air of the next town.
    for(int K=0;K<Beasts;++K)if(auto& H=Life->Herds[K];H.Part>=0){H.Shown=false;H.Used=0;H.Before=Room[K];Parts[H.Part]->SetVisibility(false);}
}
void UIslandFx::TickLife(AIslandCaptain& Captain,double Dt)
{
    if(!Life)
    {
        Life=MakeShared<FFxLife>();
        for(int K=0;K<Beasts;++K)
        {
            auto& H=Life->Herds[K];Batch Body;Body.Set(V::ZeroVector);FPuppet X(Body);Sculpt(X,K);if(K!=GullUp&&K!=Sparrow&&K!=Dove)Body.Occlude(.6,-1.);
            auto* Part=NewObject<UInstancedStaticMeshComponent>(Scene());
            Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(Scene()->GetRootComponent());Part->SetStaticMesh(Solidify(Body,Fur,40,&X.Extra));
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);Part->SetNumCustomDataFloats(Wires);Part->SetCastShadow(true);Part->bReceivesDecals=false;
            H.At.Init(FTransform(FQuat::Identity,V(0,0,-9000),V(.01)),Room[K]);H.Wire.Init(0,Room[K]*Wires);Part->AddInstances(H.At,false,false,false);Part->SetVisibility(false);Part->RegisterComponent();H.Part=Parts.Add(Part);
        }
    }
    auto& X=*Life;auto& G=Captain.Game;const auto& S=G.S;const auto& L=G.Here();auto* Stage=Scene();const double Now=Clock();Dt=FMath::Min(Dt,.05);
    for(auto& H:X.Herds)H.Used=0;
    for(const auto& Q:Guests)X.Show(Q.Kind,Q.At,Q.Lie,Q.Size,{Q.Joint[0],Q.Joint[1],Q.Joint[2],Q.Joint[3],Q.Joint[4],Q.Joint[5],Q.Joint[6]});Guests.Reset();
#if TIDE_TOOLS
    if(GZoo.X<900)
    {
        // One of each in a row, to look at them.
        const double Wave=FMath::Sin(Now*2.4);const C Coats0[]={0x9fb0c2,0xb98a62};auto At=[&](double A,double B0,double Z){return WorldAt(Island,GZoo+P(A,B0),Z);};
        X.Show(GullUp,At(0,-.30,120),FRotator(0,150,8),1.18,{.16+.3*Wave,-.16+.3*Wave,0,0,0,-1.,0});X.Show(GullUp,At(0,.16,110),FRotator(4,215,-14),1.18,{.18,-.14,0,0,0,-1.,0});
        X.Show(GullDown,At(.26,-.36,4),FRotator(0,150,0),1.18,{0,.3,0,0,0,0,-1.});X.Show(GullDown,At(.26,-.20,4),FRotator(0,215,0),1.18,{0,-.3,0,0,0,0,0});
        for(int I=0;I<2;++I){X.Show(Dove,At(.24,-.06+I*.10,4),FRotator(0,150+I*70,0),1.8,{I?.2:-1.22,I?0:-.80,0,0,0},Coats0[0]);X.Show(Sparrow,At(.24,.14+I*.08,4),FRotator(0,150+I*70,0),1.2,{I?.2:-1.22,I?0:-.80,0,0,0},Coats0[1]);}
        X.Show(Hen,At(.46,-.34,4),FRotator(0,150,0),1.,{0,0,0,0,0,0});X.Show(Hen,At(.46,-.20,4),FRotator(0,240,0),1.,{0,0,0,0,0,0},0xd98a4a);X.Show(CatSit,At(.44,-.04,4),FRotator(0,160,0),1.2,{0,0,0,0,0,0});X.Show(CatWalk,At(.44,.12,4),FRotator(0,215,0),1.2,{.3,-.3,-.3,.3,0,0,0});X.Show(CatNap,At(.44,.28,4),FRotator(0,140,0),1.2,{0,0,0});
        X.Show(CrabB,At(.22,.32,4),FRotator(0,160,0),1.,{0,0,0});X.Show(Cow,At(.80,.0,4),FRotator(0,140,0),1.,{0,0,0,0,0,0,0});
    }
#endif
    const V Boss=WorldAt(Island,S.Player,8);const bool Out=Captain.IsPlaying&&Captain.Afoot(),Running=Out&&Captain.Moving&&Captain.Fast;
    X.Folk.Reset();for(const auto& Q:Stage->RenderPos)if(P::DistSquared(Q.Value*Unit,P(Focus))<9.e6)X.Folk.Add(Q.Value*Unit);for(const auto& Q:Stage->GuestPos)if(P::DistSquared(Q.Value*Unit,P(Focus))<9.e6)X.Folk.Add(Q.Value*Unit);
    // How close somebody has come. Whoever runs counts for more.
    auto Threat=[&](const V& At,double Folk0,double Boss0,V* Away=nullptr)
    {
        const double D=Out?FVector::Dist2D(At,Boss):1.e9;if(D<Boss0*(Running?2.1:Captain.Moving?1.:.62)){if(Away)*Away=(At-Boss).GetSafeNormal2D();return true;}
        if(Folk0>0)for(const P& Q:X.Folk)if(P::DistSquared(Q,P(At))<Folk0*Folk0){if(Away)*Away=V(P(At)-Q,0).GetSafeNormal2D();return true;}
        return false;
    };
    const int Minute=S.Minute;const bool Day=Minute>=6*60+20&&Minute<19*60,Storm0=S.Weather==Tide::Gale,Wet0=S.Weather==Showers;
    if(Now>=X.NextList)
    {
        X.NextList=Now+1.3;X.Perches.Reset();X.Squares.Reset();
        for(const auto& B:L.Places)if((Sells(B.Kind)||B.Kind==Hall||B.Kind==Fountain||B.Kind==Park||B.Kind==Garden)&&!B.Hours&&Seen(Middle(B),.92))X.Squares.Add(B.Id);
        if(Stage->Streets)for(auto Kind:{Roads::EGear::Lamp,Roads::EGear::Bollard,Roads::EGear::Bins})if(auto* Posts=Stage->Streets->Gear.FindRef(int(Kind)).Get())
            for(int I=0;I<Posts->GetInstanceCount()&&X.Perches.Num()<120;++I){FTransform T;if(!Posts->GetInstanceTransform(I,T,true))continue;if(Kind==Roads::EGear::Bollard&&I%5)continue;const V At=T.TransformPosition(Kind==Roads::EGear::Lamp?V(-130,0,341):Kind==Roads::EGear::Bins?V(0,-21,88):V(0,0,49));if(Seen(At,1.05))X.Perches.Add({At,T.Rotator().Yaw+90.,Kind!=Roads::EGear::Lamp});}
        for(const auto& B:L.Places)if(!OpenTile(B.Kind)&&!B.Hours&&B.Kind!=Wind&&B.Kind!=Ferris&&B.Kind!=Fence&&B.Kind!=Grove)if(const auto* Roof=Tops.Find(B.Id);Roof&&Roof->Z.Num()&&Seen(Middle(B),1.05))
        {
            int Best=0;for(int I=0;I<Roof->Z.Num();++I)if(Roof->Z[I]>Roof->Z[Best])Best=I;
            auto Add=[&](int I){if(Roof->Z[I]>Middle(B).Z+150)X.Perches.Add({V(Roof->Low.X+(I/20+.5)*25.,Roof->Low.Y+(I%20+.5)*25.,Roof->Z[I]),B.Turn*90.+180.,false});};
            Add(Best);Add((6+B.Id%8)*20+3+B.Id%2);Add(4*20+(5+B.Id*3%10));
        }
    }

    // ---- gulls
    const int Wanted=Inside::Watched()?0:GullCount>=0?GullCount:Fury>.3?0:Island==0&&StormEye(S)?10:S.Weather==Tide::Gale||Captain.Page==EPage::Fishing?2:Day?7:3;   // in the eye they are all back at once
    if(const bool Bright=Captain.Page!=EPage::Festival||Captain.Party.Game!=Tide::GameSurf;X.Herds[GullUp].Part>=0)if(auto& Up=Parts[X.Herds[GullUp].Part];Up->CastShadow!=Bright)Up->SetCastShadow(Bright);   // on a green wave their shadows look like sharks
    if(X.Gulls.Num()!=Wanted)
    {
        while(X.Gulls.Num()>Wanted)X.Gulls.Pop();
        while(X.Gulls.Num()<Wanted)
        {
            auto& B=X.Gulls.AddDefaulted_GetRef();B.Seed=Dice.FRand();B.Angle=B.Seed*2*PI;B.Radius=700+Dice.FRand()*1300;B.High=420+Dice.FRand()*380;B.Turn=Dice.FRand()<.5?1:-1;B.At=V(Focus.X,Focus.Y,0)+V(FMath::Cos(B.Angle),FMath::Sin(B.Angle),0)*B.Radius+V(0,0,Focus.Z+B.High);B.Speed=V(-FMath::Sin(B.Angle),FMath::Cos(B.Angle),0)*450.*B.Turn;B.Until=Now+Dice.FRand()*9.;
            // Some have been sitting there all along.
            const int Pick=X.Perches.Num()?Dice.RandRange(0,X.Perches.Num()-1):-1;bool Free=Pick>=0;if(Free)for(const auto& Other:X.Gulls)Free&=&Other==&B||FVector::DistSquared(Other.Goal,X.Perches[Pick].At)>14400.;
            if(Free&&Dice.FRand()<.6&&!Storm0){B.Perch=Pick;B.At=X.Perches[B.Perch].At;B.Goal=B.At;B.Base=Top(P(B.At));B.Yaw=X.Perches[B.Perch].Way+Dice.FRandRange(-50.f,50.f);B.Mode=2;B.Until=Now+4.+Dice.FRand()*16.;}
        }
    }
    // Nobody wants a wing in the lens: they give it a wide berth, and whoever gets too close all the same fades.
    V Lens=V(0,0,1.e6);if(const auto* PC=Captain.GetWorld()->GetFirstPlayerController())if(const auto* View=PC->PlayerCameraManager.Get())Lens=View->GetCameraLocation();
    const double Ceiling=FMath::Clamp(Closeness*1.7+.08,.42,1.);
    // Who has something in hand that a gull would like, under the open sky? If nobody does, anybody who stands around will do.
    auto Victim=[&](bool Nearest)
    {
        using EHold=Folk::EHold;TArray<int,TInlineAllocator<32>> Tasty,Rest;if(!Stage->Stage)return 0;
        for(const auto& Pair:Stage->Stage->Parties)
        {
            const auto* Q=Stage->GuestPos.Find(Pair.Key);if(!Q||Pair.Value.Who.IsEmpty())continue;const V At=WorldAt(Island,*Q,0);if(!Seen(At,.72)||Top(P(At))>At.Z+130.)continue;
            const auto Hand=Pair.Value.Who[0].Hand;const int State=Pair.Value.State;
            if(Hand==EHold::IceCream||Hand==EHold::Skewer||Hand==EHold::PaperBag||Hand==EHold::Lolly)Tasty.Add(Pair.Key);else if(State==GuestInside||State==GuestQueue||State==GuestIdle||State==GuestLooking)Rest.Add(Pair.Key);
        }
        const auto& List=Tasty.Num()?Tasty:Rest;if(List.IsEmpty())return 0;if(!Nearest)return List[Dice.RandRange(0,List.Num()-1)];
        int Best=List[0];double Near=1.e18;for(int Id:List)if(const double D=(Stage->GuestPos[Id]*Unit-P(Focus)).SizeSquared();D<Near){Near=D;Best=Id;}return Best;
    };
    // Down in one long curve that levels out over the hand it is after. Planned, so that it never flies past.
    auto Dive=[&](FFxLife::FGull& B,int Prey)
    {
        const V On=WorldAt(Island,Stage->GuestPos[Prey],172);B.Mode=4;B.Prey=Prey;B.Chip=false;B.Fold=0;B.Perch=-1;B.Swoop=Now;B.From=B.At;B.Lead=B.Speed;B.Long=FMath::Clamp(FVector::Dist(B.At,On)/640.,1.1,3.4);B.Until=Now+B.Long+1.;
    };
    if(X.Dare&&X.Gulls.Num())
    {
        // Review: the next one comes in from the left, now.
        X.Dare=false;if(const int Prey=Victim(true)){auto& B=X.Gulls[0];const double A=FMath::DegreesToRadians(double(Turn)*.01);const V On=WorldAt(Island,Stage->GuestPos[Prey],172);B.At=On+V(FMath::Sin(A),-FMath::Cos(A),0)*900.+V(0,0,460);B.Speed=(On-B.At).GetSafeNormal2D()*520.;Dive(B,Prey);B.Yaw=FMath::RadiansToDegrees(FMath::Atan2(B.Speed.Y,B.Speed.X));}
    }
    for(int I=0;I<X.Gulls.Num();++I)
    {
        auto& B=X.Gulls[I];const V Home(Focus.X,Focus.Y,Focus.Z);
        auto Rise=[&](const V& Away,double Hurry){B.Mode=3;B.Until=Now+.9+Dice.FRand()*.6;B.Speed=(Away.IsNearlyZero()?V(FMath::Cos(B.Seed*9),FMath::Sin(B.Seed*9),0):Away)*(260.*Hurry)+V(0,0,310.*Hurry);B.Fold=1;B.Power=1;B.Perch=-1;};
        if(FVector::Dist2D(B.At,Home)>Closeness*8571.*.95+2200.)
        {
            // The picture has moved on. It comes back in from the edge.
            B.Angle=Dice.FRand()*2*PI;B.At=Home+V(FMath::Cos(B.Angle),FMath::Sin(B.Angle),0)*(Closeness*8571.*.55)+V(0,0,B.High);B.Mode=0;B.Until=Now+3.+Dice.FRand()*6.;B.Speed=(Home-B.At).GetSafeNormal2D()*420.;
        }
        if(B.Mode==2)
        {
            // Standing: quick turns of the head, a look at whoever passes, now and then it preens or calls.
            V Away;const bool Low=B.At.Z-Top(P(B.At))<140.;
            if(FMath::Abs(Top(P(B.At))-B.Base)>45.){Rise(V::ZeroVector,1.2);continue;}   // the house below is gone, or a taller one stands there
            if(Threat(B.At,Low?70.:0.,Low?230.:B.At.Z-Boss.Z>380.?0.:Running?150.:0.,&Away)||Storm0){Rise(Away,1.15);continue;}
            if(Now>=B.NextLook){B.NextLook=Now+.5+Dice.FRand()*1.9;B.LookGoal=Dice.FRandRange(-1.35f,1.35f);B.NodGoal=Dice.FRand()<.16?1.05:Dice.FRand()<.12?-.55:Dice.FRandRange(-.12f,.16f);if(Dice.FRand()<.18)B.Yaw+=Dice.FRandRange(-40.f,40.f);if(B.Chip&&Now>B.Until-9.)B.Chip=false;}
            B.Look=Approach(B.Look,B.LookGoal,15,Dt);B.Nod=Approach(B.Nod,B.NodGoal,11,Dt);
            const double Call=B.NodGoal<-.4?FMath::Abs(FMath::Sin(Now*8.))*.35:0.;
            X.Show(GullDown,B.At,FRotator(0,B.Yaw,0),1.18,{B.Nod-Call*.3,B.Look,0,FMath::Sin(Now*1.1+B.Seed*20)*.03,0,Call*.5,B.Chip?0.:-1.});
            if(Now>B.Until&&Day)Rise(V::ZeroVector,.9);
            continue;
        }
        V Want;double Quick=460,Flap=0;
        if(B.Mode==0||B.Mode==3)
        {
            if(B.Mode==3){Want=B.Speed.GetSafeNormal()*520.+V(0,0,240);Quick=560;Flap=1.25;if(Now>B.Until){B.Mode=0;B.Until=Now+4.+Dice.FRand()*9.;const V D=B.At-Home;B.Angle=FMath::Atan2(D.Y,D.X);B.Radius=FMath::Clamp(D.Size2D(),600.,2300.);}}
            else
            {
                B.Angle+=B.Turn*Dt*430./B.Radius;const V On=Home+V(FMath::Cos(B.Angle),FMath::Sin(B.Angle),0)*B.Radius*FMath::Clamp(Closeness*1.15,.55,1.5)+V(0,0,B.High*Ceiling+60.*FMath::Sin(Now*.31+B.Seed*30));
                Want=(On-B.At)*1.1+V(-FMath::Sin(B.Angle),FMath::Cos(B.Angle),0)*430.*B.Turn;Flap=FMath::Sin(Now*.42+B.Seed*50)>.35||B.Speed.Z>70||Storm0?.9:.03;
                for(const auto& Other:X.Gulls)if(&Other!=&B&&Other.Mode!=2)if(const V Gap=B.At-Other.At;Gap.SizeSquared()<160000.)Want+=Gap.GetSafeNormal()*(400.-Gap.Size())*1.4;   // no two in one place
                if(Now>B.Until)
                {
                    const bool Hungry=Day&&!Wet0&&Now>X.NextSwoop&&!B.Chip&&Stage->GuestPos.Num()>0&&Out;const int Prey=Hungry?Victim(false):0;
                    if(Prey){Dive(B,Prey);X.NextSwoop=Now+(Calm?70.:20.+Dice.FRand()*18.);}
                    else if(X.Perches.Num()&&!Storm0)
                    {
                        int Best=-1;for(int Try=0;Try<9&&Best<0;++Try){const int J=Dice.RandRange(0,X.Perches.Num()-1);bool Free=true;for(const auto& Other:X.Gulls)Free&=&Other==&B||FVector::DistSquared(Other.Goal,X.Perches[J].At)>14400.;if(Free&&!(X.Perches[J].Low&&Threat(X.Perches[J].At,190.,420.)))Best=J;}
                        if(Best>=0){B.Perch=Best;B.Goal=X.Perches[Best].At;B.Mode=1;B.Until=Now+14.;}else B.Until=Now+2.;
                    }
                    else B.Until=Now+5.;
                }
            }
        }
        else
        {
            if(B.Mode==4){const auto* Q=Stage->GuestPos.Find(B.Prey);if(!Q||Now>B.Until){Rise(V::ZeroVector,1.);continue;}B.Goal=WorldAt(Island,*Q,172);}
            const V D=B.Goal-B.At;const double Far=D.Size();
            if(B.Mode==1)
            {
                Quick=FMath::Clamp(Far*2.3,120.,560.);Want=(D+V(0,0,FMath::Min(120.,Far*.16))).GetSafeNormal()*Quick;Flap=Far<300?1.15:Far<700?.12:.7;
                B.Fold=Far<34.?FMath::Min(1.,B.Fold+Dt*7.):FMath::Max(0.,B.Fold-Dt*7.);
                if(Far<9.||(Far<30.&&B.Fold>=.98)){B.Mode=2;B.At=B.Goal;B.Base=Top(P(B.At));B.Speed=V::ZeroVector;B.Until=Now+7.+Dice.FRand()*(Day?20.:200.);B.NextLook=Now+.3;B.Look=B.Nod=B.LookGoal=B.NodGoal=0;B.Fold=0;continue;}
                if(Now>B.Until)Rise(V::ZeroVector,1.);
            }
            else
            {
                // Wings still, faster and faster, the last stretch flat.
                const double K=FMath::Clamp((Now-B.Swoop)/B.Long,0.,1.),K2=K*K,K3=K2*K;const V Dash=(B.Goal-B.From).GetSafeNormal2D()*820.+V(0,0,-40);
                const V Next=B.From*(2*K3-3*K2+1)+B.Lead*((K3-2*K2+K)*B.Long)+B.Goal*(3*K2-2*K3)+Dash*((K3-K2)*B.Long);
                B.Speed=(Next-B.At)/FMath::Max(Dt,.004);B.Speed=B.Speed.GetClampedToMaxSize(1300.);Want=B.Speed;Quick=B.Speed.Size();Flap=K<.18?.7:.05;
                if(K>=1.)
                {
                    B.At=B.Goal;
                    // Got it. Crumbs fly, the bird is off with its loot, somebody shakes a fist.
                    B.Chip=true;if(Stage->Stage)Stage->Stage->Rob(B.Prey);if(Captain.Audio)Captain.Audio->Gull();
                    {Fx::FMote M;M.Look=float(Fx::Grump+Fx::Icon);M.Life=2.1f;M.Tint=float(0xffd9c4);M.Tint2=float(0xe2553f);M.From=M.To=float(68*FMath::Pow(Closeness,.7));M.Speed=FVector3f(0,0,50);M.Drag=2.6f;M.Spin=Calm?0.f:.10f;Throw(M,B.Goal+V(0,0,92),.22);}
                    for(int J=0;J<5;++J){Fx::FMote M;M.Look=float(Fx::Flutter);M.Life=1.3f;M.Tint=float(0xffc845);M.Speed=FVector3f(Dice.GetUnitVector()*110.+V(0,0,140));M.Weight=900;M.Drag=.6f;M.From=M.To=.6f;M.Spin=9;Throw(Fx::EBit::Chip,M,B.Goal);}
                    for(int J=0;J<4;++J){Fx::FMote M;M.Look=float(Fx::Flutter);M.Life=2.6f;M.Tint=float(0xffffff);M.Speed=FVector3f(Dice.GetUnitVector()*60.+V(0,0,40));M.Weight=120;M.Drag=2.4f;M.From=M.To=.7f;M.Sway=18;M.Spin=3;Throw(Fx::EBit::Petal,M,B.At);}
                    Rise(B.Speed.GetSafeNormal2D(),1.5);
                }
            }
        }
        B.Fold=B.Mode==1?B.Fold:FMath::Max(0.,B.Fold-Dt*7.);
        if(B.Mode!=1&&B.Mode!=4)if(const V Off=B.At-Lens;Off.SizeSquared()<FMath::Square(1700.)){const double Near=1.-Off.Size()/1700.;Want+=(Off.GetSafeNormal()+V(0,0,-.35))*(1500.*Near);Quick+=260.*Near;}
        const V Before=B.Speed;B.Speed+=(Want.GetClampedToMaxSize(FMath::Max(Quick,60.))-B.Speed)*(1.-FMath::Exp(-Dt*(B.Mode==1?7.:B.Mode==4?4.2:1.9)));B.At+=B.Speed*Dt;
        if(B.Mode!=1&&B.Mode!=4)B.At.Z=FMath::Max(B.At.Z,Top(P(B.At))+150.);
        if(B.Speed.Size2D()>25.)
        {
            const double Old=B.Yaw;B.Yaw+=FMath::FindDeltaAngleDegrees(B.Yaw,FMath::RadiansToDegrees(FMath::Atan2(B.Speed.Y,B.Speed.X)))*(1.-FMath::Exp(-Dt*7.));
            B.Bank=Approach(B.Bank,FMath::Clamp(FMath::FindDeltaAngleDegrees(Old,B.Yaw)/FMath::Max(Dt,.004)*.42,-46.,46.),5,Dt);
        }
        (void)Before;
        B.Power=Approach(B.Power,Flap,6,Dt);B.Beat+=Dt*(B.Mode==3?25.:B.Mode==1&&Quick<260.?22.:15.);
        const double W=FMath::Min(1.2,B.Power),Brake=B.Mode==1&&Quick<260.?1.:0.;double Inner=.16+W*.58*FMath::Sin(B.Beat)+Brake*.22,Outer=-.16+W*.62*FMath::Sin(B.Beat-1.05);
        Inner=FMath::Lerp(Inner,1.30,B.Fold);Outer=FMath::Lerp(Outer,-2.62,B.Fold);
        const double Clear=GullCount>=0?1.:FMath::SmoothStep(620.,980.,FVector::Dist(B.At,Lens));if(Clear<.03)continue;
        X.Show(GullUp,B.At+V(0,0,-W*7.*FMath::Sin(B.Beat+.5)+B.Fold*18.),FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(B.Speed.Z,FMath::Max(120.,B.Speed.Size2D())))*.7+Brake*24.,-52.,48.),B.Yaw,B.Bank),1.18*Clear,{Inner,Outer,0,0,0,B.Chip?0.:-1.});
    }

    // ---- sparrows and a few pigeons on the pavement
    if(Day&&!Storm0&&!Wet0&&Closeness<1.7)for(int F=0;F<3;++F)
    {
        auto& Flock=X.Flocks[F];
        if(Flock.Birds.IsEmpty())
        {
            Flock.Birds.SetNum(F==1?4:6);static constexpr C Browns[]={0xb98a62,0xa87850,0xc79c74,0x9f7450,0xb58560},Doves[]={0x9fb0c2,0x8a99ab,0xc9d2da};
            for(auto& Q:Flock.Birds){Q.Seed=Dice.FRand();Q.Size=F==1?1.75+Dice.FRand()*.2:1.12+Dice.FRand()*.2;Q.Coat=F==1?Doves[Dice.RandRange(0,2)]:Browns[Dice.RandRange(0,4)];}
        }
        auto Settle0=[&]
        {
            // Pavement in front of shops, squares and parks inside the picture where nobody stands right now.
            for(int Try=0;Try<14;++Try)
            {
                if(X.Squares.IsEmpty())return false;const auto* Shop=L.ById(X.Squares[Dice.RandRange(0,X.Squares.Num()-1)]);if(!Shop)continue;const auto& B=*Shop;
                const V At=Front(B,Dice.FRandRange(225.f,330.f),0)+FRotator(0,B.Turn*90.,0).RotateVector(V(0,Dice.FRandRange(-170.f,170.f),0));if(!Seen(At,.86)||Threat(At,165,460))continue;
                bool Taken=false;for(int J=0;J<3;++J)Taken|=J!=F&&X.Flocks[J].Out&&FVector::DistSquared2D(X.Flocks[J].Home,At)<90000.;if(Taken)continue;
                if(Top(P(At))>Roads::Relief(Island).At(P(At)/Unit)+30.)continue;Flock.Home=At;return true;
            }
            return false;
        };
        if(!Flock.Out||!Seen(Flock.Home,1.5))
        {
            if(Now<Flock.Until)continue;Flock.Until=Now+1.5;if(!Settle0())continue;Flock.Out=true;Flock.Until=Now+24+Dice.FRand()*40;
            for(auto& Q:Flock.Birds){Q.Mode=2;Q.To=Flock.Home+Rad(Dice.FRand()*2*PI,25+Dice.FRand()*105);Q.To.Z=Top(P(Q.To));Q.From=Q.To+V(Dice.FRandRange(-500.f,500.f),Dice.FRandRange(-500.f,500.f),420);if(Fresh0){Q.Mode=0;Q.At=Q.To;Q.Next=Now+Dice.FRand();}Q.Start=Now+Dice.FRand()*.7;Q.Length=1.3+Dice.FRand()*.4;Q.High=60;Q.Yaw=Dice.FRand()*360;}
        }
        // Nobody sits on anybody.
        auto Spot0=[&](const FFxLife::FBird& Me,double Near0,double Far0){V Best=Flock.Home;double Room0=-1;for(int Try=0;Try<6;++Try){const V At=Flock.Home+Rad(Dice.FRand()*2*PI,Near0+Dice.FRand()*(Far0-Near0));double Near=1.e9;for(const auto& Other:Flock.Birds)if(&Other!=&Me)Near=FMath::Min(Near,FVector::Dist2D(Other.Mode?Other.To:Other.At,At));if(Near>Room0){Room0=Near;Best=At;}}Best.Z=Top(P(Best));return Best;};
        bool Alarm=Now>Flock.Until;for(const auto& Q:Flock.Birds)if(Q.Mode!=2&&Threat(Q.At,58,165)){Alarm=true;break;}
        if(Alarm)
        {
            const V Old=Flock.Home;Flock.Until=Now+24+Dice.FRand()*40;const bool Found=Settle0();if(!Found)Flock.Home=Old+Rad(Dice.FRand()*2*PI,900);
            for(auto& Q:Flock.Birds){Q.Mode=2;Q.From=Q.At;Q.To=Spot0(Q,30,165);Q.Start=Now+Dice.FRand()*.16;Q.Length=FMath::Clamp(FVector::Dist2D(Q.From,Q.To)/620.,.9,2.8);Q.High=190+Dice.FRand()*170;}
            Flock.Out=Found||Now<Flock.Until;
        }
        for(auto& Q:Flock.Birds)
        {
            double Wing=-1.22,Span=-.80,Leg=0,Pitch=0;
            if(Q.Mode==2)
            {
                const double T=(Now-Q.Start)/Q.Length;
                if(T<0)Q.At=Q.From;
                else if(T>=1){Q.At=Q.To;Q.Mode=0;Q.Next=Now+.2+Dice.FRand()*.8;}
                else
                {
                    const double E=T*T*(3-2*T);const V Old=Q.At;Q.At=FMath::Lerp(Q.From,Q.To,E)+V(FMath::Sin(T*7+Q.Seed*9)*26,FMath::Cos(T*6+Q.Seed*7)*26,0)*FMath::Sin(T*PI)+V(0,0,Q.High*FMath::Sin(FMath::Pow(T,.7)*PI));
                    const V D=Q.At-Old;if(D.Size2D()>.2)Q.Yaw+=FMath::FindDeltaAngleDegrees(Q.Yaw,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)))*FMath::Min(1.,Dt*12);
                    const double Close=FMath::SmoothStep(.90,1.,T);Wing=FMath::Lerp(FMath::Sin(Now*46+Q.Seed*30)*1.05+.1,-1.22,Close);Span=FMath::Lerp(0.,-.80,Close);Leg=-1+Close;Pitch=T<.3?26:T>.8?18:0;
                }
            }
            else if(Q.Mode==1)
            {
                const double T=(Now-Q.Start)/Q.Length;if(T>=1){Q.At=Q.To;Q.Mode=0;Q.Next=Now+(Dice.FRand()<.45?.06:.3+Dice.FRand()*1.4);}else Q.At=FMath::Lerp(Q.From,Q.To,T)+V(0,0,Q.High*4*T*(1-T));
            }
            else if(Now>=Q.Next)
            {
                const double R=Dice.FRand();
                if(R<.52)
                {
                    V D=Rad(FMath::DegreesToRadians(Q.Yaw)+Dice.FRandRange(-.9f,.9f),12+Dice.FRand()*17);if((Q.At+D-Flock.Home).Size2D()>190)D=(Flock.Home-Q.At).GetSafeNormal2D()*22;
                    Q.From=Q.At;Q.To=Q.At+D;Q.To.Z=Top(P(Q.To));if(FMath::Abs(Q.To.Z-Q.From.Z)>24)Q.To=Q.From;for(const auto& Other:Flock.Birds)if(&Other!=&Q&&FVector::DistSquared2D(Other.Mode?Other.To:Other.At,Q.To)<(F==1?1900.:1000.)){D=(Q.At-Other.At).GetSafeNormal2D()*18.;if(D.IsNearlyZero())D=Rad(Dice.FRand()*2*PI,18);Q.To=Q.At+D;Q.To.Z=Q.From.Z;break;}Q.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));Q.Start=Now;Q.Length=F==1?.24:.15;Q.High=F==1?2:8;Q.Mode=1;Q.NodGoal=0;
                }
                else if(R<.82){Q.NodGoal=Q.NodGoal>.5?0:1.25;Q.Next=Now+.09+Dice.FRand()*.10;}
                else {Q.NodGoal=-.1;Q.LookGoal=Dice.FRandRange(-1.2f,1.2f);Q.Next=Now+.3+Dice.FRand()*.9;}
            }
            Q.Nod=Approach(Q.Nod,Q.Mode==2?0:Q.NodGoal,30,Dt);Q.Look=Approach(Q.Look,Q.Mode==2?0:Q.LookGoal,22,Dt);
            X.Show(F==1?Dove:Sparrow,Q.At,FRotator(Pitch+Q.Nod*-14,Q.Yaw,0),Q.Size*FMath::Clamp(FMath::Pow(Closeness,.35),.9,1.3),{Wing,Span,Q.Nod*.7,Q.Look,Leg},Q.Coat);
        }
    }
    else for(auto& F:X.Flocks)F.Out=false;

    // ---- crabs on the wet sand
    auto Built=[&](P At){return Stage->Harbour&&Harbour::Occupied(Stage->Harbour->Now,At);};
    auto Alone=[&](const FFxLife::FCrab& Me,const V& At,double Room0){for(const auto& Q:X.Crabs)if(&Q!=&Me&&Q.Live&&FVector::DistSquared2D(Q.At,At)<Room0*Room0)return false;return true;};
    if(G.Low()&&S.Season()!=3&&!Storm0&&Closeness<1.5)for(auto& Q:X.Crabs)
    {
        if(!Q.Live||!Seen(Q.At,1.2))
        {
            Q.Live=false;for(int Try=0;Try<6;++Try){const V At=Focus+Rad(Dice.FRand()*2*PI,Dice.FRand()*Closeness*3300.);const double D=Coast(Island,P(At)/Unit);if(D>.12&&D<.85&&!L.At(Cell(P(At)/Unit))&&!Built(P(At)/Unit)&&Seen(At,.95)&&Alone(Q,At,260)){Q.At=V(At.X,At.Y,Roads::Relief(Island).At(P(At)/Unit));Q.Live=true;Q.Mode=2;Q.Deep=1;Q.Until=Now+Dice.FRand()*2.;Q.Yaw=Dice.FRand()*360;break;}}
            if(!Q.Live)continue;
        }
        if(Q.Mode!=2&&Threat(Q.At,130,230)){Q.Mode=2;Q.Until=Now+3.5+Dice.FRand()*4.;Dust(Q.At,16,4,20,0xead8b0,0,50);}
        if(Now>Q.Until)
        {
            if(Q.Mode==2){if(Threat(Q.At,150,260))Q.Until=Now+2;else {Q.Mode=0;Q.Until=Now+1+Dice.FRand()*2;}}
            else if(Q.Mode==0){Q.Mode=1;Q.Until=Now+.5+Dice.FRand()*1.;Q.Way=Dice.FRand()<.5?1:-1;Q.Yaw+=Dice.FRandRange(-35.f,35.f);const V To=Q.At+FRotator(0,Q.Yaw,0).RotateVector(V(0,Q.Way*120,0));const double D=Coast(Island,P(To)/Unit);if(D<.1||D>.95||L.At(Cell(P(To)/Unit))||Built(P(To)/Unit)||!Alone(Q,To,110))Q.Way=-Q.Way;}
            else {Q.Mode=0;Q.Until=Now+.5+Dice.FRand()*1.7;}
        }
        double Leg=0;if(Q.Mode==1&&!Alone(Q,Q.At+FRotator(0,Q.Yaw,0).RotateVector(V(0,Q.Way*70,0)),62)){Q.Mode=0;Q.Until=Now+.4+Dice.FRand();}
        if(Q.Mode==1){Q.At+=FRotator(0,Q.Yaw,0).RotateVector(V(0,Q.Way*95*Dt,0));Q.At.Z=Roads::Relief(Island).At(P(Q.At)/Unit);Q.Gait+=Dt*34;Leg=.42;}
        Q.Deep=Approach(Q.Deep,Q.Mode==2?1:0,Q.Mode==2?13:4,Dt);Q.Wave=Approach(Q.Wave,Q.Mode==0?-.35+.45*FMath::Sin(Now*5.2+Q.Yaw):-.05,9,Dt);
        X.Show(CrabB,Q.At+V(0,0,Q.Mode==1?FMath::Abs(FMath::Sin(Q.Gait))*2.:0)-V(0,0,Q.Deep*24),FRotator(0,Q.Yaw,0),1.5*FMath::Clamp(FMath::Pow(Closeness,.35),.9,1.25),{FMath::Sin(Q.Gait)*Leg,FMath::Sin(Q.Gait+PI)*Leg,Q.Wave});
    }

    // ---- hens and cows in their yards. They think in the space of the lot, before its turn.
    if(Closeness<1.9&&Fury<.2)for(const auto& B:L.Places)if((B.Kind==Coop||B.Kind==Ranch)&&B.Ready()&&Seen(Middle(B),1.1))
    {
        const bool Bird=B.Kind==Coop;const FBox2D Yard=Bird?FBox2D(P(-222,-110),P(-76,92)):FBox2D(P(-214,-126),P(-104,100));auto& Herd=X.Yards.FindOrAdd(B.Id);
        if(Herd.IsEmpty()){Herd.SetNum(Bird?4:3);for(int I=0;I<Herd.Num();++I){auto& Q=Herd[I];Q.Seed=Dice.FRand();Q.At=Q.Goal=P(FMath::Lerp(Yard.Min.X,Yard.Max.X,Dice.FRand()),FMath::Lerp(Yard.Min.Y,Yard.Max.Y,(I+.5)/Herd.Num()));Q.Yaw=Dice.FRand()*360;Q.Until=Now+Dice.FRand()*3;}}
        const FRotator Turned(0,B.Turn*90.,0);const V Base=Middle(B);const bool Scare=Bird&&Running&&FVector::Dist2D(Base,Boss)<620.;
        for(int I=0;I<Herd.Num();++I)
        {
            auto& Q=Herd[I];
            if(Scare&&Q.Mode!=5){const V Me=Turned.UnrotateVector(Boss-Base);Q.Mode=5;Q.Goal=P(Q.At.X>-150?-90:-90,Me.Y>0?-96:80)+P(Dice.FRandRange(-26.f,26.f),Dice.FRandRange(-26.f,26.f));Q.Until=Now+1.8;Q.Flap=1;}
            if(Now>Q.Until||(Q.Mode==1&&P::Distance(Q.At,Q.Goal)<8))
            {
                const double R=Dice.FRand();
                if(Q.Mode!=1&&R<(Bird?.42:.22))
                {
                    // Of a few spots the one with the most room around it.
                    double Room0=-1;for(int Try=0;Try<5;++Try){const P To(FMath::Lerp(Yard.Min.X,Yard.Max.X,Dice.FRand()),FMath::Lerp(Yard.Min.Y,Yard.Max.Y,Dice.FRand()));double Near=1.e9;for(int J=0;J<Herd.Num();++J)if(J!=I)Near=FMath::Min(Near,FMath::Min(P::Distance(To,Herd[J].At),P::Distance(To,Herd[J].Goal)));if(Near>Room0){Room0=Near;Q.Goal=To;}}
                    Q.Mode=1;Q.Until=Now+(Bird?4:9);
                }
                else if(R<(Bird?.80:.76)){Q.Mode=2;Q.Until=Now+(Bird?1.1+Dice.FRand()*1.6:6+Dice.FRand()*8);}
                else if(Bird&&R<.86){Q.Mode=4;Q.Until=Now+.9;Q.Flap=1;}
                else {Q.Mode=0;Q.Until=Now+(Bird?.6+Dice.FRand()*1.5:3+Dice.FRand()*4);}
            }
            const double Wish=Q.Mode==1?(Bird?46:22):Q.Mode==5?170:0;const P D=Q.Goal-Q.At;P Go=D.GetSafeNormal();
            // Keep out of each other's feathers.
            for(int J=0;J<Herd.Num();++J)if(J!=I){const P Gap=Q.At-Herd[J].At;const double Near=Gap.Size(),Keep=Bird?62:84;if(Near<Keep&&Near>.1)Go+=Gap/Near*(Keep-Near)/Keep*1.4;}
            Q.Pace=Approach(Q.Pace,D.Size()>5?Wish:0,Bird?9:3,Dt);
            if(Q.Pace>1){Q.Yaw+=FMath::FindDeltaAngleDegrees(Q.Yaw,FMath::RadiansToDegrees(FMath::Atan2(Go.Y,Go.X)))*FMath::Min(1.,Dt*(Bird?9:2.2));Q.At+=P(FMath::Cos(FMath::DegreesToRadians(Q.Yaw)),FMath::Sin(FMath::DegreesToRadians(Q.Yaw)))*Q.Pace*Dt;Q.At.X=FMath::Clamp(Q.At.X,Yard.Min.X,Yard.Max.X);Q.At.Y=FMath::Clamp(Q.At.Y,Yard.Min.Y,Yard.Max.Y);Q.Gait+=Q.Pace*Dt*(Bird?.24:.115);}
            for(int J=0;J<Herd.Num();++J)if(J!=I){P Gap=Q.At-Herd[J].At;const double Near=Gap.Size(),Least=Bird?58:92;if(Near<Least){if(Near<.1)Gap=P(1,I-J);Q.At+=Gap.GetSafeNormal()*FMath::Min(Least-Near,Dt*(Bird?60:24));}}
            Q.At.X=FMath::Clamp(Q.At.X,Yard.Min.X,Yard.Max.X);Q.At.Y=FMath::Clamp(Q.At.Y,Yard.Min.Y,Yard.Max.Y);
            const double Step=FMath::Min(1.,Q.Pace/(Bird?46.:22.)),Leg=FMath::Sin(Q.Gait);const V At=Base+Turned.RotateVector(V(Q.At.X,Q.At.Y,Bird?5:2));const FRotator Face(0,B.Turn*90.+Q.Yaw,0);
            if(Bird)
            {
                // The head stays where it is while the body walks on, then jumps ahead. Pecks come in pairs.
                const double Saw=FMath::Frac(Q.Gait/PI),Bob=Q.Mode==1||Q.Mode==5?(Saw<.65?-.30+Saw*.75:.19-(Saw-.65)*1.4)*Step:0,Peck=Q.Mode==2?.95+.42*FMath::Sin(Now*13.+Q.Seed*20)*(FMath::Sin(Now*2.1+Q.Seed*9)>-.2?1:0):0;
                Q.Nod=Approach(Q.Nod,Peck,16,Dt);Q.Flap=FMath::Max(0.,Q.Flap-Dt*(Q.Mode==5?.35:1.1));const double Wing=Q.Flap>0?FMath::Abs(FMath::Sin(Now*24+Q.Seed*8))*1.25*FMath::Min(1.,Q.Flap*3):.0;const double Scratch=Q.Mode==2&&FMath::Sin(Now*.9+Q.Seed*30)>.75?FMath::Sin(Now*15)*.5:0;
                static constexpr C Hens[]={0xffffff,0xd98a4e,0xfff0d8,0xb86a3c,0xf6e6cc};
                X.Show(Hen,At+V(0,0,FMath::Abs(Leg)*1.8*Step+Q.Flap*7.*FMath::Abs(FMath::Sin(Now*12))),Face+FRotator(-Q.Nod*13,0,FMath::Sin(Q.Gait)*3.6*Step),.74,{Leg*.62*Step+Scratch,-Leg*.62*Step,Q.Nod*.95+Bob,Q.Nod*.35-Bob*1.1,Wing,-.10+.10*FMath::Sin(Now*2.2+Q.Seed*9)-Q.Flap*.3},Hens[int(Q.Seed*4.99)]);
            }
            else
            {
                const double Down=Q.Mode==2?1.02:Q.Mode==1?.12:-.04;Q.Nod=Approach(Q.Nod,Down,2.4,Dt);const double Chew=FMath::Sin(Now*(Q.Mode==2?6.2:4.6)+Q.Seed*9)*.045,Tail=FMath::Sin(Now*1.5+Q.Seed*20)*.34+FMath::Max(0.,FMath::Sin(Now*.47+Q.Seed*33)-.7)*2.6*FMath::Sin(Now*9);
                X.Show(Cow,At+V(0,0,FMath::Abs(Leg)*1.4*Step),Face+FRotator(0,0,FMath::Sin(Q.Gait)*1.3*Step),.74,{Leg*.40*Step,-Leg*.40*Step,-FMath::Sin(Q.Gait+.7)*.40*Step,FMath::Sin(Q.Gait+.7)*.40*Step,Q.Nod,Q.Nod*.30+Chew,Tail});
            }
        }
    }

    // ---- the cat that stayed
    if(S.Happenings.Cat&&S.Local==0&&Fury<.2)
        if(const auto* Shop=L.Places.FindByPredicate([](const FTIPlace& B){return B.Kind==Kitchen&&!B.Hours;}))
        {
            auto& Q=X.Cat;const FRotator Turned(0,Shop->Turn*90.,0);static const P Spots[]={P(-284,-150),P(-290,-10),P(-282,140)};static const double Ways[]={205,178,150};
            if(Q.Place!=Shop->Id){Q=FFxLife::FCat();Q.Place=Shop->Id;Q.Until=Now+6;Q.Mode=Fresh0||Day?0:2;}
            const bool Late=Minute>=20*60+30||Minute<7*60;V At=Middle(*Shop)+Turned.RotateVector(V(Q.At.X,Q.At.Y,3));
            // The nearest gull is far more interesting than any guest.
            const FFxLife::FGull* Bird=nullptr;double Near=1700;for(const auto& B:X.Gulls){const double D=FVector::Dist(B.At,At);if(D<Near){Near=D;Bird=&B;}}
            if(Now>Q.Until)
            {
                const double R=Dice.FRand();Q.Since=Now;
                if(Q.Mode==3){Q.Mode=0;Q.Until=Now+5+Dice.FRand()*6;}
                else if(Q.Mode==2){Q.Mode=4;Q.Until=Now+1.5;}                                      // wakes and stretches
                else if(Q.Mode!=0){Q.Mode=0;Q.Until=Now+5+Dice.FRand()*7;}
                else if(R<.40){Q.Mode=1;Q.Until=Now+5+Dice.FRand()*4;}                             // washes
                else if(R<(Late?.95:.70)&&!(Bird&&Near<700)){Q.Mode=2;Q.Until=Now+(Late?80:20)+Dice.FRand()*20;}
                else {Q.Mode=3;Q.Spot=(Q.Spot+1+Dice.RandRange(0,1))%3;Q.Until=Now+12;}
            }
            if(Q.Mode==2&&Threat(At,0,120)&&Captain.Moving&&Running){Q.Mode=0;Q.Until=Now+6;}
            const double Goal=Turned.Yaw+Q.Yaw;
            if(Q.Mode==3)
            {
                const P D=Spots[Q.Spot]-Q.At;if(D.Size()<5){Q.At=Spots[Q.Spot];Q.Mode=0;Q.Until=Now+6+Dice.FRand()*6;}
                else {Q.Yaw+=FMath::FindDeltaAngleDegrees(Q.Yaw,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)))*FMath::Min(1.,Dt*6);Q.At+=D.GetSafeNormal()*52*Dt;Q.Gait+=Dt*9.6;}
            }
            else if(Q.Mode!=2)Q.Yaw+=FMath::FindDeltaAngleDegrees(Q.Yaw,Ways[Q.Spot])*FMath::Min(1.,Dt*5);
            At=Middle(*Shop)+Turned.RotateVector(V(Q.At.X,Q.At.Y,4));const FRotator Face(0,Turned.Yaw+Q.Yaw,0);(void)Goal;const double Leg=FMath::Sin(Q.Gait);
            if(Q.Mode==3)X.Show(CatWalk,At+V(0,0,FMath::Abs(Leg)*1.2),Face,1.2,{Leg*.5,-Leg*.5,-Leg*.46,Leg*.46,-.08+.04*FMath::Sin(Q.Gait*2),FMath::Sin(Now*1.1)*.3,.10*FMath::Sin(Now*3.)});
            else if(Q.Mode==4)
            {
                // Front down, back up, then the other way round.
                const double T=FMath::Clamp((Now-Q.Since)/1.5,0.,1.),A=FMath::Sin(FMath::Min(1.,T*1.6)*PI),B=FMath::Sin(FMath::Clamp((T-.55)*2.2,0.,1.)*PI);X.Show(CatWalk,At-V(0,0,A*3.),Face+FRotator(-A*21+B*8,0,0),1.2,{-A*.95,-A*.95,A*.36-B*.4,A*.36-B*.4,A*-.35,0,-.5*A});
            }
            else if(Q.Mode==2)
            {
                const double Ear=FMath::Max(0.,FMath::Sin(Now*.7)-.93)*12*FMath::Sin(Now*40);X.Show(CatNap,At,Face,1.2,{.028+.028*FMath::Sin(Now*1.7),.16*FMath::Sin(Now*.8)+FMath::Max(0.,FMath::Sin(Now*.33)-.85)*2.2*FMath::Sin(Now*9),Ear*.2});
                if(int(Now*.55)!=int((Now-Dt)*.55)&&Seen(At))
                    {Fx::FMote M;M.Look=float(Fx::Glow+Fx::Loose);M.Life=1.6f;M.Tint=float(0xffffff);M.From=2;M.To=6;M.Speed=FVector3f(0,0,26);M.Power=.10f;Throw(M,At+V(0,0,30));}
            }
            else
            {
                double Look0=.35*FMath::Sin(Now*.6),Tilt0=.02*FMath::Sin(Now*1.3),Paw=0,Lash=.18*FMath::Sin(Now*1.2);
                if(Q.Mode==1)
                {
                    // Wet the paw, pull it over the ear, again.
                    const double T=FMath::Fmod(Now-Q.Since,1.25)/1.25,Reach0=FMath::SmoothStep(0.,.5,Now-Q.Since)*(1.-FMath::SmoothStep(-.5,0.,Now-Q.Until));Paw=(-2.05-.42*FMath::Sin(T*2*PI))*Reach0;Look0=-.35*Reach0;Tilt0=(.36+.22*FMath::Sin(T*2*PI+.7))*Reach0;
                }
                else if(Bird)
                {
                    const V D=Bird->At-At;Look0=FMath::Clamp(FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Face.Yaw,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)))),-1.25,1.25);Tilt0=FMath::Clamp(-FMath::Atan2(D.Z-40.,FMath::Max(60.,D.Size2D())),-.75,.35);if(Near<800)Lash=.62*FMath::Sin(Now*5.4);
                }
                Q.Look=Approach(Q.Look,Look0,7,Dt);Q.Tilt=Approach(Q.Tilt,Tilt0,8,Dt);Q.Paw=Approach(Q.Paw,Paw,14,Dt);
                X.Show(CatSit,At,Face,1.2,{Q.Look,Q.Tilt,Q.Paw,Lash,Lash*1.6+.2*FMath::Sin(Now*2.1),S.Happenings.Badge?0.:-1.});
            }
        }

    // ---- a fish jumps
    if(Now>=X.NextFish)
    {
        X.NextFish=Now+4.5+Dice.FRand()*6.;const bool First=X.NextFish<Now+1;(void)First;
        for(int Try=0;Try<24;++Try)
        {
            const V Q=Focus+Rad(Dice.FRand()*2*PI,Dice.FRand()*Closeness*3600.);const double D=Coast(Island,P(Q)/Unit);if(D>-1.4||D<-7||!Seen(Q,.9)||Built(P(Q)/Unit)||(Stage->Fair&&Stage->Fair->Show.Lit&&FVector::Dist2D(Q,Stage->Fair->Sea.Stage(P::ZeroVector))<1100.))continue;      // not over the boards of the stage
            const V From(Q.X,Q.Y,Stage->WaterHeight+3);const double A=Dice.FRand()*2*PI,Far=230+Dice.FRand()*120,Air0=.86+Dice.FRand()*.16;const V Way(FMath::Cos(A)*Far,FMath::Sin(A)*Far,0);const double Big=FMath::Clamp(FMath::Pow(Closeness,.6),.8,1.6);
            Fx::FMote M;M.Look=float(Fx::Leap);M.Life=float(Air0);M.Rest=float(Air0);M.Speed=FVector3f(Way);M.Weight=float(150+Dice.FRand()*70);M.From=M.To=float(2.5*Big);M.Sway=-1.f;Throw(Fx::EBit::Fish,M,From);
            for(int I=0;I<5;++I){Fx::FMote W;W.Look=float(Fx::Twinkle+Fx::Loose);W.Life=.34f;W.Tint=float(0xffffff);W.From=float(26*Big);W.To=float(12*Big);W.Power=1.3f;const double K=(I+1)/6.;Throw(W,From+Way*K+V(0,0,M.Weight*4.*K*(1.-K)+10.),K*Air0);}      // it glitters
            for(int End=0;End<2;++End)
            {
                const V At=From+Way*End;const double Late=End*Air0;for(int I=0;I<2;++I){Fx::FMote R;R.Look=float(Fx::Foam+Fx::Flat);R.Life=float(.9+I*.4);R.Tint=float(0xffffff);R.From=float(14*Big);R.To=float((72+I*46)*Big);R.Power=.9f;Throw(R,At,Late+I*.12);}
                for(int I=0;I<14;++I){const double C0=Dice.FRand()*2*PI;Fx::FMote W;W.Look=float(Fx::Drop+Fx::Along);W.Life=.62f;W.Tint=float(0xd8f6fc);W.Speed=FVector3f(float(FMath::Cos(C0)*95),float(FMath::Sin(C0)*95),float(210+Dice.FRand()*190));W.Weight=900;W.From=float(8.*Big);W.To=float(4.*Big);Throw(W,At,Late);}
            }
            break;
        }
    }

    Fresh0=false;
    for(int K=0;K<Beasts;++K)
    {
        auto& H=X.Herds[K];auto* Part=Parts[H.Part].Get();const bool Any=H.Used>0;
        if(Any!=H.Shown){H.Shown=Any;Part->SetVisibility(Any);}
        const int N=FMath::Max(H.Used,H.Before);H.Before=H.Used;if(!N)continue;
        for(int I=H.Used;I<N;++I)H.At[I]=FTransform(FQuat::Identity,V(0,0,-9000),V(.01));
        Part->BatchUpdateInstancesTransforms(0,TArrayView<const FTransform>(H.At.GetData(),N),false,false,true);Part->SetCustomData(0,N-1,TConstArrayView<float>(H.Wire.GetData(),N*Wires));Part->MarkRenderInstancesDirty();
    }
}
