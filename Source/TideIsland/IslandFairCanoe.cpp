#include "CoastalScene.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandFlag.h"
#include "IslandHarbour.h"
#include "IslandLines.h"
#include "IslandRiders.h"
#include "IslandSoundBank.h"
#include "IslandTraffic.h"
#include "Components/InstancedStaticMeshComponent.h"

// The canoe race. Six crews of six, ours and those of the five countries, push off from the beach, line up between the buoys and go once round
// the island, at eleven and at three. Everything about where a canoe is follows from the minute of the day, so it stops, hurries and jumps with
// the clock, like the ships do. The course keeps clear of everything that lies in the water; what moves there waits, see UIslandFair::Passing.
namespace Tide::Clay::Fair
{
static C Dye(const FTINation& N,int I){static constexpr int Else[]={0,6,5};return FlagShades[N.Colours.IsValidIndex(I)?FMath::Clamp(N.Colours[I],0,FlagColours-1):Else[I]];}
// What a canoe is painted in: hull, stripe, trim. Two of the five fly the same yellow, so everybody has their own order.
static void Paints(int Who,const FTINation& N,C (&K)[3])
{
    static constexpr int Order[][3]={{0,1,2},{2,0,1},{0,1,2},{2,1,0},{1,0,2},{0,1,2}};const auto& O=Order[FMath::Clamp(Who,0,5)];for(int I=0;I<3;++I)K[I]=Dye(N,O[I]);
    if(K[0]==FlagShades[6])Swap(K[0],K[1]);                            // a white one would look like nobody's
}
void RaceCanoe(Batch& M,const FTINation& N,int No,int Bow,bool Ours)
{
    C K[3];Paints(Bow,N,K);const C Trim=K[2]==K[0]?C(White):K[2];
    static const Fleet::FRib Ribs[]={{-404,3,1,70,20},{-384,8,4,58,4},{-330,16,11,45,-9},{-230,25,19,38,-15},{-60,29,24,36,-17},{110,29,24,36,-17},{230,24,18,38,-14},{300,15,9,47,-6},{336,6,3,60,8}};
    Fleet::Hull(M,MakeArrayView(Ribs),White,K[1],K[0],15,0xe8d3ae,22);
    // Closed over at both ends, a bench for each of the six, the number on a plate like a fin.
    {
        const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){const double X0=E<0?-388:258,X1=E<0?-262:330;constexpr int Cut=5;for(int I=0;I<Cut;++I){auto At=[&](double X,double S){const auto* R=Ribs;int J=0;while(J<7&&R[J+1].X<X)++J;const double T=FMath::Clamp((X-R[J].X)/(R[J+1].X-R[J].X),0.,1.);return V(X,S*(FMath::Lerp(R[J].Deck,R[J+1].Deck,T)-1),FMath::Lerp(R[J].Rim,R[J+1].Rim,T)-1);};
            const double A=FMath::Lerp(X0,X1,double(I)/Cut),B=FMath::Lerp(X0,X1,double(I+1)/Cut);const V A0=At(A,-1),A1=At(A,1),B0=At(B,-1),B1=At(B,1),Up(0,0,5),A2=(A0+A1)*.5+Up,B2=(B0+B1)*.5+Up;Face(M,A0,B0,B2,A2,I%2?K[0]:Shade(K[0],1.05));Face(M,A2,B2,B1,A1,I%2?K[0]:Shade(K[0],1.05));}}
        for(double S:{-1.,1.}){const V Q(-316,S*2.4,72);Soft(M,Q,{46,2.6,38},White,FRotator::ZeroRotator,3);const FSpot Side0(M,Q+V(0,S*1.7,-14),S>0?-90:90);Print(M,V::ZeroVector,*FString::FromInt(No),33,Ink,ESurf::Plastic);}
        Soft(M,V(-316,0,49),{30,5,12},Ink,FRotator::ZeroRotator,1.4);
    }
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<6;++I)Soft(M,V(CanoeSeat0+I*CanoeSeat,0,CanoeFloor+17),{25,46,6},Panel,FRotator::ZeroRotator,1.6);}
    // The float on its two booms, on the left like everywhere in the Pacific.
    {const FSkin Shell(M,ESurf::Plastic);Worm(M,Curve({{V(-226,154,20),1.5,Trim},{V(-206,154,11),9,Trim},{V(-150,154,4),14,Trim},{V(-128,154,3.4),14.5,White},{V(120,154,3.4),14.5,White},{V(176,154,7),10,White},{V(204,154,12),1.5,White}},3),10);}
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(double X:{-125.,127.}){TArray<V,TInlineAllocator<9>> Boom;for(int I=0;I<=8;++I){const double T=I/8.;Boom.Add(V(X,FMath::Lerp(-30.,154.,T),38+13*FMath::Sin(T*PI*.72)-FMath::Pow(T,3.)*27));}Pipe(M,Boom,4.2,0xc58f56,7);for(double Y:{-22.,22.})Soft(M,V(X,Y,40),{15,6,9},Trim,FRotator::ZeroRotator,2);Soft(M,V(X,154,15),{17,12,12},Trim,FRotator::ZeroRotator,3);}}
    // Everybody has something on the bow.
    {
        const V Q(-392,0,66);const FSkin Shell(M,ESurf::Plastic);
        switch(Bow%6)
        {
        case 0:Worm(M,Curve({{Q+V(4,0,-8),7,K[0]},{Q+V(-10,0,12),6.5,K[0]},{Q+V(-6,0,30),6,Trim}},3),8);for(double E:{-1.,1.})Worm(M,{{Q+V(-6,0,28),5,Trim},{Q+V(-10,E*13,38),7.5,Trim},{Q+V(-3,E*27,43),5,Trim},{Q+V(4,E*34,42),.3,Trim}},7,V(1,1,.5));break;    // a tail that goes under
        case 1:Rod(M,Q,Q+V(-6,0,22),3,White,6);GiantStar(M,Q+V(-8,0,40),.66,90,0xffc53d);break;
        case 2:Worm(M,Curve({{Q+V(6,0,-6),7,K[0]},{Q+V(-14,0,8),8,K[1]},{Q+V(-22,0,26),6,K[1]},{Q+V(-8,0,36),4,K[1]},{Q+V(2,0,28),2.6,K[1]}},3),8);break;                                                                                                          // a curled wave
        case 3:{Rod(M,Q+V(4,0,-6),Q+V(-4,0,16),4,White,6);M.Oval(Q+V(-8,0,28),V(15,11,15),White,10,7);Worm(M,{{Q+V(-20,0,28),5,0xffa62e},{Q+V(-37,0,24),.4,0xffa62e}},6);for(double E:{-1.,1.})Ball(M,Q+V(-15,E*8,33),V(2.6),Ink,6,4);break;}                         // a gull
        case 4:Rod(M,Q+V(4,0,-6),Q+V(-4,0,14),4,White,6);for(int I=0;I<8;++I){const double A=I*PI/4;Worm(M,{{Q+V(-6,FMath::Cos(A)*12,28+FMath::Sin(A)*12),4.4,Trim},{Q+V(-6,FMath::Cos(A)*25,28+FMath::Sin(A)*25),.4,Trim}},5);}Ball(M,Q+V(-6,0,28),V(7,13,13),0xffc53d,12,7);break;    // a sun
        default:Worm(M,Curve({{Q+V(6,0,-6),7,K[0]},{Q+V(-6,0,14),6,K[0]},{Q+V(-14,0,30),9,K[0]},{Q+V(-30,0,34),7,K[0]},{Q+V(-37,0,32),.4,K[0]}},3),9);for(double E:{-1.,1.}){Ball(M,Q+V(-25,E*7,38),V(3.4),White,7,5);Ball(M,Q+V(-27,E*8.6,38.5),V(1.9),Ink,6,4);}break;               // a turtle looks out
        }
    }
    // The flag at the stern.
    const double W=Ours?84:70;{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(300,0,46),V(322,0,176),2,White,6);}Ball(M,V(322.6,0,179),V(4),Yellow,7,5);const FSpot Aft(M,V(321,0,173),FRotator(0,-90,0));Kit::Banner(M,V::ZeroVector,W,W/1.5,N,-1);
}
void CanoePaddle(Batch& M)
{
    {const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);Rod(M,V(0,0,0),V(0,0,-100),2,0xd9a466,6);Rod(M,V(0,-8,1),V(0,8,1),2.6,0xb9803f,6);}
    const FSkin Shell(M,ESurf::Plastic);M.Oval(V(0,0,-119),V(2.4,12.5,26),0xfff3d6,10,7);M.Oval(V(0,0,-134),V(2.8,10.6,11.6),Coral,10,6);
}
void DrumRaft(Batch& M,C K,C K2)
{
    // Boards on four floats, a drum as wide as a table, a striped roof, flags on the corners.
    {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){Worm(M,{{V(-186,E*110,-2),8,White},{V(-168,E*110,-4),24,White},{V(168,E*110,-4),24,White},{V(186,E*110,-2),8,White}},10);for(double X:{-90.,90.})Rod(M,V(X-9,E*110,-4),V(X+9,E*110,-4),25,K,10);}}
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<9;++I)Soft(M,V(-150+I*37.5,0,25),{36,262,6},Vary(Decking,I,3,8),FRotator::ZeroRotator,1.4);}
    {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V(0,E*131,24),{342,5,13},K,FRotator::ZeroRotator,1.6);}
    {
        const V Q(-10,0,28);{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<4;++I){const double A=PI*.25+I*PI*.5;Rod(M,Q+Rad(A,44,0),Q+Rad(A,50,30),3,Ink,5);}}
        {const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);Lathe(M,Q+V(0,0,22),{{44,0,Shade(K,.86)},{56,26,K},{57,34,K},{48,60,Shade(K,1.04)}},18);}const FSkin Skin0(M,ESurf::Cloth);Lathe(M,Q+V(0,0,22),{{50,54,Yellow},{51,60,Yellow},{47,62,0xf6ead2},{0,63,0xfaf2df}},18);for(int I=0;I<16;++I){const double A=I*PI/8;Ball(M,Q+Rad(A,51,78),V(3),0xd8a94e,6,4);}
    }
    Marquee(M,V(0,0,28),0,V(300,236,226),K,K2);
    for(double E:{-1.,1.}){const V Q(-160,E*122,28);{const FSkin Metal0(M,ESurf::Metal);Rod(M,Q,Q+V(0,0,240),2.2,White,5);}Ball(M,Q+V(0,0,243),V(4.4),Yellow,6,4);const FSkin Cloth0(M,ESurf::Cloth);Flap(M,Q+V(0,0,236),Q+V(66,E*10,230),Q+V(66,E*10,190),Q+V(0,0,194),E>0?K2:K,.05,.5);}
    {const FSkin Rubber0(M,ESurf::Plastic);for(double X:{-100.,0.,100.})for(double E:{-1.,1.})Lathe(M,V(X,E*139,2),{{0,0,Ink},{9,3,Ink},{10,14,Ink},{9,26,Ink},{0,29,Ink}},8);}
}
void RaceBuoy(Batch& M,C K)
{
    const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{0,-34,Ink},{46,-30,Ink},{60,-6,K},{64,8,K},{63,54,K},{63,54,White},{62,84,White},{62,84,K},{59,128,K},{44,150,K},{12,158,K},{0,158,K}},18);for(int I=0;I<12;++I)if(I%2){const double A=I*PI/6;const V N=Rad(A);const FSpot Spot(M,Rad(A,62.4,69),FMath::RadiansToDegrees(A));Soft(M,V::ZeroVector,{2.4,32,29},Ink,FRotator::ZeroRotator,.6);}
    {const FSkin Metal0(M,ESurf::Metal);Rod(M,V(0,0,156),V(0,0,262),2.4,White,6);}const FSkin Cloth0(M,ESurf::Cloth);for(int I=0;I<2;++I)for(int J=0;J<3;++J){const V A(J*26,0,258-I*24);Flap(M,A,A+V(26,2,0),A+V(26,2,-24),A-V(0,0,24),(I+J)%2?C(Ink):C(White),.05+J*.13,.18+J*.13);}
}
void LaneBuoy(Batch& M,C K)
{
    const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{0,-17,Shade(K,.8)},{12,-13,Shade(K,.8)},{17.5,0,K},{15,11,K},{8,17,K},{3,19,White},{3,25,White},{0,26,White}},11);
}
void PaddleRack(Batch& M,V At,double Yaw,int Count)
{
    const FSpot Spot(M,At,Yaw);const double W=Count*15.+12;{const FSkin Wood0(M,ESurf::Wood);for(double S:{-1.,1.}){Rod(M,V(-30,S*W,0),V(8,S*W,118),3.6,Decking,5);Rod(M,V(40,S*W,0),V(8,S*W,118),3.6,Shade(Decking,.9),5);}Rod(M,V(4,-W-8,92),V(4,W+8,92),3.4,Decking,5);Soft(M,V(-6,0,14),{26,2*W,5},Decking,FRotator::ZeroRotator,1.4);}
    for(int I=0;I<Count;++I){const FSpot One(M,V(-10,(I-(Count-1)*.5)*30,17+140),FRotator(-8,0,(Noise(I,Count,5)-.5)*4));CanoePaddle(M);}
}
}

namespace Tide::Fest
{
using namespace Clay::Fair;
using Folk::EAct;using Folk::EHold;using Folk::FPose;using Folk::FLook;
enum ECanoeSpot : int {CanoeGate,CanoeRaft,CanoeLine,CanoeSand,CanoeFire,CanoeStand,CanoeSpots};
static constexpr double RaceAt[2]={11*60.,15*60.},RaceLong=172,BoardFrom=-37,LaunchFrom=-31,LaunchTo=-7;   // minutes. The rest counts from the horn
static constexpr double LineGap=235,Bank=590,StartS=-430,LineShort=330,LineY=850,SlotGap=300;             // cm. Bank: from the middle of the course to the lane at its edge
static constexpr int Crew6=6;

// ---------------------------------------------------------------- the course
bool CanoeCourse(const P& Start,TArrayView<const V> Lie,double Half,FRoute& Out)
{
    // From the middle of the island outwards in every direction: the first place from the sea where the whole width has water under it and nobody lies.
    const P Mid(8,0);constexpr int N=180;TArray<double> R;R.Init(0,N);
    for(int I=0;I<N;++I)
    {
        const P D(FMath::Cos(I*2*PI/N),FMath::Sin(I*2*PI/N));double Q=30;while(Q>7&&Coast(0,Mid+D*(Q-Half))<-2.2&&Coast(0,Mid+D*Q)<-2.6)Q-=.15;
        for(const V& X:Lie){const P At=P(X.X,X.Y)/Unit-Mid;const double Along=P::DotProduct(At,D),Off=FMath::Abs(P::CrossProduct(At,D)),Stay=X.Z/Unit+Half;if(Along>0&&Off<Stay)Q=FMath::Max(Q,Along+FMath::Sqrt(Stay*Stay-Off*Off));}
        R[I]=Q;
    }
    // Nobody can turn a canoe on the spot: slopes first, then everything round.
    for(int Turn=0;Turn<2;++Turn)for(int I=0;I<N*2;++I)R[(I+1)%N]=FMath::Max(R[(I+1)%N],R[I%N]-.17);
    for(int Turn=0;Turn<2;++Turn)for(int I=N*2;I>0;--I)R[(I-1)%N]=FMath::Max(R[(I-1)%N],R[I%N]-.17);
    TArray<double> Soft;Soft.Init(0,N);for(int I=0;I<N;++I){double Sum=0,All=0;for(int J=-6;J<=6;++J){const double W=1+FMath::Cos(J*PI/7);double Most=0;for(int K=-3;K<=3;++K)Most=FMath::Max(Most,R[(I+J+K+N*2)%N]);Sum+=W*Most;All+=W;}Soft[I]=Sum/All;}
    constexpr int M=360;TArray<P> Way;for(int I=0;I<M;++I){const double T=I*.5;const int A=int(T);const double F=T-A,Q0=Soft[(A-1+N)%N],Q1=Soft[A%N],Q2=Soft[(A+1)%N],Q3=Soft[(A+2)%N];const double Q=.5*(2*Q1+(Q2-Q0)*F+(2*Q0-5*Q1+4*Q2-Q3)*F*F+(3*Q1-Q0-3*Q2+Q3)*F*F*F);Way.Add(Mid+P(FMath::Cos(I*2*PI/M),FMath::Sin(I*2*PI/M))*Q);}
    int First=0;for(int I=1;I<M;++I)if(P::DistSquared(Way[I],Start)<P::DistSquared(Way[First],Start))First=I;
    Out=FRoute();double S=0;for(int I=0;I<=M;++I){const V At(Way[(First+I)%M].X*Unit,Way[(First+I)%M].Y*Unit,0);if(I)S+=V::Dist2D(At,Out.Way.Last());Out.Way.Add(At);Out.Far.Add(S);}
    return S>1;
}
// A point of it, however often round. Off: cm to the seaward side.
static V OnCourse(const FRoute& R,double S,double Off,V* Way=nullptr)
{
    const double Long=R.Long();auto At=[&](double Q){Q=FMath::Fmod(Q+Long*4,Long);V D;return R.At(Q,D);};const V D=(At(S+240)-At(S-240)).GetSafeNormal2D();if(Way)*Way=D;return At(S)+V(D.Y,-D.X,0)*Off;
}
// A canoe finds its height at both ends: on the water, or on the sand.
static FTransform Settle(const P& At,double Yaw,double Water,double Fore0,double Aft0,double Roll=0)
{
    const P D(FMath::Cos(FMath::DegreesToRadians(Yaw)),FMath::Sin(FMath::DegreesToRadians(Yaw)));auto High=[&](double A,double Wave){return FMath::Max(Water+Wave,Clay::Roads::Relief(0).At((At+D*A)/Unit)+16.);};const double Fore=High(280,Fore0),Aft=High(-280,Aft0);
    const V Ahead=V(D.X,D.Y,(Fore-Aft)/560).GetSafeNormal(),Aside(-D.Y,D.X,0);return FTransform(FRotationMatrix::MakeFromXZ(-Ahead,(V::UpVector+Aside*Roll).GetSafeNormal()).ToQuat(),V(At.X,At.Y,FMath::Max((Fore+Aft)*.5,High(0,(Fore0+Aft0)*.5)-7)));
}
static double Smooth(double From,double To,double X){return FMath::SmoothStep(From,To,X);}
// How far each of the six has climbed in, 0..1.
static double Climb(const FBoat& B,int Seat,double T){return T<100?Smooth(BoardFrom+Seat*.55,BoardFrom+Seat*.55+3,T):1-Smooth(B.Lands+1+Seat*.6,B.Lands+4+Seat*.6,T);}

// ---------------------------------------------------------------- the beach
void CrewLook(FPart& A,const FTINation& Ours)
{
    const int Who=A.Kind-100;C K[3];const FTINation N=Who?ForeignFlag(Who-1):Ours;Clay::Fair::Paints(Who,N,K);static constexpr int Types[]={Surfer,Student,Worker,Couple,Surfer,Student};auto& L=A.Look;L=Clay::Fleet::Cast(Types[(A.Member+Who)%6],Who*131+A.Member*17+9,(A.Member+Who)&1);
    Compete(L,K[0],-1);L.Top=Folk::ETop::Tank;L[Folk::Trim]=K[1];L[Folk::Low]=K[1]==FlagShades[6]?C(0x2b3540):K[1];L.Bag=Folk::EBag::None;L.Hat=A.Member%3==1?Folk::EHat::Visor:A.Member%3==2?Folk::EHat::CapBack:Folk::EHat::None;L[Folk::Hat]=K[2]==K[0]?C(0xffffff):K[2];if(A.Member==4)L.Wear=Folk::EWear::Shades;
    if(L.Tall<.9f||L.Tall>1.12f)L.Tall=1;L.Stoop=0;
}
void PlanCanoe(FPlot& Q,const FSea& Sea)
{
    const bool Full=Q.Now.Phase==Open,Before=Q.Now.Phase==SetUp;const double Turn=Sea.Shore.Yaw;Q.Frame=Sea.Shore.Frame();auto& Fair=Q.Fair;auto& Day=Fair.Action;Day=FAction();Day.Side=1;Day.Spots.Init(V::ZeroVector,CanoeSpots);
    auto* Scene=CastChecked<ACoastalScene>(Fair.GetOuter());const auto& L=Q.G.S.Lands[0];constexpr C Main=0xff7a2f,Warm0=0xffe2b0;const FTINation Ours=Clay::Kit::Flying();
    auto Wet=[&](double X,double Y){return P(X+Q.Edge(Y),Y);};auto Ground0=[&](V O,double Up=0){O.Z=Clay::Roads::Relief(0).At(P(O.X,O.Y)/Unit)+Up;return O;};auto In=[&](const V& O,double Yaw,double X,double Y,double Up=0){return O+FRotator(0,Yaw,0).RotateVector(V(X,Y,Up));};
    // ---- the way round: past everything that lies in the water, whether a ship is there now or not
    TArray<V> Lie,Ways;if(Scene->Traffic)Scene->Traffic->Tracks(Lie,Ways);if(Scene->Lines)Scene->Lines->Tracks(Lie,Ways);
    for(const auto& B:L.Places)ForCells(B,[&](FIntPoint T){if(Coast(0,Pt(T))<.4)Lie.Add(V(T.X*Unit,T.Y*Unit,430));});
    if(Scene->Harbour)for(int I=-22;I<=22;++I)for(int J=-22;J<=22;++J){const P T(8+I,J);if(Coast(0,T)<0&&Coast(0,T)>-4.5&&Clay::Harbour::Occupied(Scene->Harbour->Now,T)){const V A=Scene->Harbour->Now.Quay.Frame().InverseTransformPosition(V(T.X*Unit,T.Y*Unit,0));if(A.X>-1500)Lie.Add(V(T.X*Unit,T.Y*Unit,300));}}
    FRoute Course;if(!CanoeCourse(Sea.Shore.Tile(-1750,LineY),Lie,(Bank+110)/Unit,Course))return;const int Ring=Fair.CourseAt=Fair.AddRoute(Course);const FRoute& R=Q.Route(Ring);const double Long=R.Long();
    {
        // Slower where the people stand. Entry I: which share of the time is gone after I/128 of the way.
        const double From=StartS,Until=Long-LineShort;auto& Table=Fair.RaceClock;Table.Reset();double Sum=0;for(int I=0;I<=128;++I){Table.Add(Sum);const double S=FMath::Lerp(From,Until,(I+.5)/128);Sum+=1/(FMath::Lerp(.60,1.,Smooth(1500,11000,S))*FMath::Lerp(.62,1.,Smooth(1000,9000,Long-S)));}for(double& X:Table)X/=Table.Last();
    }
    Day.Spots[CanoeLine]=OnCourse(R,0,-Bank-150);Day.Spots[CanoeRaft]=OnCourse(R,0,Bank+430);
    // ---- six on the sand. The lane next to the beach goes with the place next to the line
    static constexpr int Seat0[]={2,0,4,1,5,3};Fair.Boats.Reset();
    for(int I=0;I<6;++I)
    {
        auto& B=Fair.Boats.AddDefaulted_GetRef();B.Who=Seat0[I]==2?0:Seat0[I]<2?Seat0[I]+1:Seat0[I];B.No=1+(B.Who*17+Q.G.S.Day/56*5+7)%29;B.Off=(I-2.5)*LineGap;
        const double Y=450-I*SlotGap;double X=-460;bool Free0=false;for(double In0:{250.,130.,10.,-110.})if(!Free0){Free0=true;for(double A:{330.,200.,60.,-60.})Free0&=Clear(Q.G,Q.Tile(Q.Edge(Y)+In0+A,Y),.10);if(Free0)X=In0;}X+=Q.Edge(Y);if(Free0)for(double A:{240.,120.,0.})Q.Used.Add({Q.Tile(X+A,Y),.26});   // no room at all: they swim
        const P T=Q.Tile(X,Y);B.Slot=V(T.X*Unit,T.Y*Unit,Turn);
        // Home: over the line, along the shore, round to the beach.
        TArray<V> Way;double S=Long-LineShort;const FTransform Frame=Sea.Shore.Frame();auto Local=[&](const V& W){return Frame.InverseTransformPosition(V(W.X,W.Y,0));};for(int N=0;N<60;++N,S+=70){const V W=OnCourse(R,S,B.Off);Way.Add(W);if(Local(W).Y<=Y+430)break;}
        const V P0=Way.Last(),Corner=Frame.TransformPosition(V(Local(P0).X,Y,0)),P2=Frame.TransformPosition(V(Local(P0).X+430,Y,0));for(int N=1;N<=9;++N){const double U=N/9.;Way.Add(P0*(1-U)*(1-U)+Corner*2*U*(1-U)+P2*U*U);}Way.Add(V(B.Slot.X,B.Slot.Y,0));
        double Far=0;for(int N=0;N<Way.Num();++N){Way[N].Z=0;if(N)Far+=V::Dist2D(Way[N],Way[N-1]);B.Home.Way.Add(Way[N]);B.Home.Far.Add(Far);}
        const int Who=B.Who,No=B.No;const bool Here=Full||(Before?I<4:I>3);Q.Put(FName(TEXT("RaceCanoe"),I+1),[=](Batch& M){RaceCanoe(M,Who?ForeignFlag(Who-1):Ours,No,Who,!Who);M.Occlude(.55,-1.e5);},[&]{FTransform W=Settle(T*Unit,Turn,Scene->WaterHeight,0,0);W.SetScale3D(V(Here?1:0));return W;}());
        if(Full)for(int J=0;J<Crew6;++J){auto& A=Q.Someone(EDuty::Paddler,V(B.Slot.X,B.Slot.Y,0),Turn);A.Group=I;A.Member=J;A.Kind=100+Who;A.From=9*60;A.Until=19*60+20;}
    }
    if(Full)for(int I=0;I<6*Crew6;++I)Q.Put(TEXT("CanoePaddle"),[](Batch& M){CanoePaddle(M);},FTransform(FQuat::Identity,Fair.Boats[I/6].Slot*V(1,1,0),V::ZeroVector));
    // A mast with the colours of each country behind its canoe.
    TArray<V> Masts;for(int I=0;I<6;++I){const double Y=450-I*SlotGap+(I<3?72:-72);for(double X:{590.,520.,690.}){const P W=Wet(X,Y);if(!Q.Room(W.X,W.Y,24,true))continue;const V T=Q.At(W.X,W.Y);const int Who=Fair.Boats[I].Who;const bool Up=Full||(Before&&I<3);if(Up)Q.Add(T,[=](Batch& M){V Top;{const Clay::Kit::FSpot Spot(M,T,0);Top=Clay::Kit::FlagMast(M,V::ZeroVector,Who?330:390,.9);}const Clay::Kit::FSpot Cloth0(M,T+Top,I%2?20:32);Clay::Kit::Banner(M,V(0,3,-2),Who?104:136,(Who?104:136)/1.5,Who?ForeignFlag(Who-1):Ours,-1);});Masts.Add(T+V(0,0,Who?318:376));break;}}
    Day.Spots[CanoeGate]=Q.At(900,0);Day.Spots[CanoeSand]=Q.At(260,-300,40);
    if(!Full)
    {
        for(const P& B:{P(620,300),P(760,-200),P(560,620),P(700,-620),P(900,100)})if(Q.Room(B.X,B.Y,150,false,false)){Crew(Q,B.X,B.Y,Ground0(Q.At(470,B.Y>0?-150:160)),Turn+180,Before);break;}
        if(Q.Room(420,560,60)){const V S=Q.At(420,560);Q.Add(S,[=](Batch& M){PaddleRack(M,S,Turn+20,8);});}if(!Before){Sweepers(Q,300,-200,800,3);if(Q.Room(480,-640,60)){const V S=Q.At(480,-640);Q.Add(S,[=](Batch& M){Bags(M,S,5,4);});}}return;
    }
    Entrance(Q,TEXT("独木舟赛"),Main,0x12b5a6,0xffe2c0,0xffd0a0);
    // ---- the line: two big ones at its ends, small ones between the lanes and along both edges
    for(double E:{-1.,1.}){const V W=OnCourse(R,0,E*(Bank+160));Q.Put(TEXT("RaceBuoy"),[](Batch& M){RaceBuoy(M,0xffa92e);},FTransform(FRotator(0,116,0),W));}
    for(int I=1;I<6;++I)Q.Put(TEXT("LaneBuoyA"),[](Batch& M){LaneBuoy(M,0xff6b3d);},FTransform(OnCourse(R,40,(I-3)*LineGap-30)));
    for(int I=-7;I<=4;++I)for(double E:{-1.,1.})if(I&&(I<0||E>0)){const FTransform W(OnCourse(R,I*265,E*(Bank+160)));if(I&1)Q.Put(TEXT("LaneBuoyA"),[](Batch& M){LaneBuoy(M,0xff6b3d);},W);else Q.Put(TEXT("LaneBuoyB"),[](Batch& M){LaneBuoy(M,0xfff6e6);},W);}
    {V D;const V W=OnCourse(R,0,Bank+430,&D);Q.Put(TEXT("DrumRaft"),[](Batch& M){DrumRaft(M,0xff6b5b,0xffffff);},FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(-D.X,D.Y))+180,0),W));for(int I=0;I<2;++I){auto& A=Q.Someone(EDuty::Drummer,W,0);A.Group=I;A.Kind=100;A.Member=I*3+1;A.From=9*60+30;A.Until=19*60;}Q.Lamp(W+V(0,0,210),0xffe2b0,1.f,800,420);}
    for(int I=0;I<2;++I)Q.Put(FName(TEXT("Escort"),I+1),[](Batch& M){Clay::Fleet::Model(M,Clay::Fleet::EModel::Speedboat);},FTransform(OnCourse(R,0,1300)));
    // ---- whoever gives the sign, and the clock beside the line
    {
        const P W=Wet(165,LineY+20);const V T=Q.At(W.X,W.Y);if(Q.Room(W.X,W.Y,60,true)){Q.Add(T,[=,Yaw=Seen(Turn+180,60)](Batch& M){RaceClock(M,T,Yaw);});Day.Spots[CanoeStand]=T;Day.Gap=Seen(Turn+180,60);auto& A=Q.Someone(EDuty::Starter,Ground0(In(T,Turn,-70,-110)),Turn+180);A.Kind=-4;A.From=9*60+30;A.Until=19*60;}
        const P W2=Wet(150,LineY+240);if(Q.Room(W2.X,W2.Y,34,true)){auto& A=Q.Someone(EDuty::Lens,Q.At(W2.X,W2.Y),Turn+180);A.Kind=-5;A.From=9*60;A.Until=18*60+30;}
    }
    // ---- a stand if the beach is deep enough, people along the water on both sides, blankets
    {
        for(const auto& X:{V(640,900,0),V(640,-1420,0),V(760,1000,0),V(900,300,0)})
        {
            const double Yaw=Turn+(X.Y>0?-24:24);const V Mid=Q.At(X.X,X.Y);bool Fits=true;for(double A:{40.,170.,280.})for(double B:{-190.,0.,190.})Fits&=Q.Free(In(Mid,Yaw,A,B),95,false,false);if(!Fits)continue;for(double A:{40.,170.,280.})for(double B:{-190.,0.,190.}){const V O=In(Mid,Yaw,A,B);Q.Used.Add({P(O.X,O.Y)/Unit,.22});}
            Q.Add(Mid,[=](Batch& M){Stand(M,Mid,Yaw,480,4,1,Main,0xfff3e2);});int N=0;for(int Row=0;Row<4;++Row)for(int I=0;I<6;++I){const double B=(I<3?-1:1)*(TierGap*.5+38+(I%3)*64);auto& A=Q.Visitor(EDuty::Tier,In(Mid,Yaw,Row*TierDeep+TierSeat,B,TierLow+Row*TierUp),Yaw+180,1+(N*7)%22,9*60+N*2,Row<3?19*60+30:18*60+40);A.High=TierHigh;A.Group=Row;A.Off=(B+240)/480;++N;}break;
        }
        int N=0;for(double Y:{860.,930.,1010.,1080.,1160.,1240.,1330.,1420.,-1290.,-1370.,-1440.,-1530.,-1610.,-1700.,610.,560.,-1230.})for(double X:{120.,205.})
        {
            const P W=Wet(X+Q.Dice.FRandRange(-14.f,14.f),Y+(X>150?34:0)+Q.Dice.FRandRange(-12.f,12.f));if(!Q.Room(W.X,W.Y,12,true))continue;auto& A=Q.Visitor(EDuty::Tier,Q.At(W.X,W.Y),Turn+180+Q.Dice.FRandRange(-16.f,16.f),(N*5)%27,8*60+40+N*3,19*60+N%30);A.Group=90;A.Off=FMath::Frac(N*.09);A.Thing=N%5==1?EHold::Flaglet:N%11==4?EHold::Balloon:EHold::None;++N;
        }
        // Behind the canoes there is always somebody who has questions.
        for(int I=0;I<9;++I){const P W=Wet(505+(I%2)*66,480-I*190);if(!Q.Room(W.X,W.Y,13,true))continue;auto& A=Q.Visitor(EDuty::Tier,Q.At(W.X,W.Y),Turn+180+Q.Dice.FRandRange(-22.f,22.f),1+I*2,8*60+30+I*6,19*60+20);A.Group=91;A.Off=I/9.;A.Thing=I%4==2?EHold::Flaglet:EHold::None;}
        N=0;for(double Y:{1390.,-1420.,1580.,-1600.,-1770.})if(N<3){const P W=Wet(330,Y);if(!Q.Room(W.X,W.Y,86))continue;const V T=Q.At(W.X,W.Y,1);const double A=Turn+Q.Dice.FRandRange(-20.f,20.f);const C K=Clay::Fair::Party[(N*2+1)%6];const int Seed=N+2;Q.Add(T,[=](Batch& M){Mat(M,T,A,K,0xfffdf6,Seed);const V O=T+FRotator(0,A,0).RotateVector(V(66,-72,0));Clay::Kit::Parasol(M,O,96,214,K,White,.12);});for(int I=0;I<2;++I){auto& B=Q.Visitor(EDuty::Tier,T+FRotator(0,A,0).RotateVector(V(6+I*5,-40+I*62,3)),A+180+(I?-9:9),3+N*6+I,9*60,18*60+30);B.High=7;B.Group=40+N;B.Off=.5;}++N;}
    }
    // ---- something to eat and to drink, paddles to try
    {
        static constexpr double Lots[][3]={{880,620,0},{880,-420,0},{880,150,0},{880,-900,0},{700,1180,40},{700,-1560,-40},{1120,420,0},{1120,-650,0},{560,1500,60},{1360,0,0},{1000,900,0},{1360,500,0}};static const int Wares[]={SellSquid,SellTea,SellIce,SellSkewers};int Next=0;
        for(const auto& X:Lots)if(Next<(Q.Ready[1]?4:3)&&Q.Room(X[0],X[1],150)){Q.Trade(Q.At(X[0],X[1]),Turn+X[2],Wares[Next],Next?2:3,2+Next*4);++Next;}
        for(const P& B:{Wet(300,860),Wet(330,-1240),P(560,760),P(600,-1300)})if(Q.Room(B.X,B.Y,62)){const V S=Q.At(B.X,B.Y);Q.Add(S,[=](Batch& M){PaddleRack(M,S,Seen(Turn,40),9);});break;}
    }
    // ---- cloth and light. Bulbs from mast to mast: the canoes lie under them in the evening
    for(int I=0;I+1<Masts.Num();++I){const V A=Masts[I],B=Masts[I+1];if(V::Dist2D(A,B)>760)continue;Q.Used.Add({P(A.X+B.X,A.Y+B.Y)*.5/Unit,.2});Q.Add((A+B)*.5,[=](Batch& M){Pennants(M,A-V(0,0,74),B-V(0,0,74),34,int(V::Dist(A,B)/40),I);},0,false);Q.String(A-V(0,0,104),B-V(0,0,104),40,46,.7f);}
    for(int I=0;I<3;++I)Q.Lamp(Q.At(Q.Edge(300-I*600)+190,300-I*600,230),0xffdfae,.9f,760,420);
    {TArray<V> Row0;for(const P& B:{Wet(150,780),Wet(140,-1190),Wet(150,1500),Wet(150,-1790),P(760,480),P(760,-700)})if(Q.Room(B.X,B.Y,20,true))Row0.Add(Q.At(B.X,B.Y));if(Row0.Num())Q.Add(Row0[0],[=](Batch& M){static constexpr C Tint[][2]={{0xff7a2f,0xfff3e2},{0x12b5a6,0xffc53d},{0xffc53d,0xff7a2f}};for(int I=0;I<Row0.Num();++I)Feather(M,Row0[I],Seen(Turn+90,40)+(I%2?-8:8),395,Tint[I%3][0],Tint[I%3][1],I%2?nullptr:TEXT("独木舟赛"));});}
    // ---- when the second race is over: a fire between the last canoe and the people
    P Hearth(0,0);double Least=1e9;for(int I=0;I<11;++I)for(int J=-12;J<=11;++J){const P B=Wet(420+I*115,J*140);const double Far=I*115+FMath::Abs(J*140)*.7;if(Far<Least&&Q.Room(B.X,B.Y,150,false,false)){Least=Far;Hearth=B;}}
    if(Least<1e8&&Q.Room(Hearth.X,Hearth.Y,150))
    {
        const P B=Hearth;const V Fire=Q.At(B.X,B.Y);Day.Spots[CanoeFire]=Fire;Q.Add(Fire,[=](Batch& M){LogFire(M,Fire);const Clay::Kit::FSkin Wood0(M,Clay::ESurf::Wood);for(int I=0;I<3;++I){const double A=Turn+I*120.;const V O=Ground0(Fire+FRotator(0,A,0).RotateVector(V(150,0,0)),14);const V D=FRotator(0,A+90,0).RotateVector(V(76,0,0));Clay::Kit::Rod(M,O-D,O+D,16,Vary(0xb98552,I,1,2),9);}});
        for(int I=0;I<9;++I){const double A=Turn+(I/3)*120.,E=(I%3-1)*50.;auto& W=Q.Visitor(EDuty::Fire,Ground0(Fire+FRotator(0,A,0).RotateVector(V(150,E,0))),A+180,I?1+I*2:0,18*60+50+I*3,23*60);W.High=31;W.Group=I;}
        for(int I=0;I<7;++I){const double A=I*51+20;const V O=Ground0(Fire+FRotator(0,A,0).RotateVector(V(226+(I%3)*30,0,0)));if(!Q.Free(O,12,true))continue;auto& W=Q.Visitor(EDuty::Fire,O,A+180+Q.Dice.FRandRange(-20.f,20.f),2+I*3,19*60+I*5,22*60+50);W.Group=20+I;}
        Q.Lamp(Fire+V(0,0,72),0xffa24a,2.2f,980,600,-1);Q.Smoke(Fire+V(0,0,120),.8,Clay::Kit::Smoke,18*60+45,24*60);
    }
    Fair.Pops.Add(Q.At(420,0,60));for(double Y:{-900.,0.,900.})Q.Mark(Q.At(-1500,Y));
}
}

using namespace Tide;
using namespace Tide::Fest;
int UIslandFair::AddRoute(const FRoute& R){return Routes.Add(R);}
double UIslandFair::RaceRun(double T)const
{
    if(RaceClock.Num()<129||!Routes.IsValidIndex(CourseAt)||T<=0)return StartS;
    constexpr double Lag=3.2;const double End=Routes[CourseAt].Long()-LineShort,U=(T-Lag*(1-FMath::Exp(-T/Lag)))/(RaceLong-Lag);if(U>=1)return End+(U-1)*(End-StartS)/((1-RaceClock[127])*128);
    int A=0,B=128;while(B-A>1){const int I=(A+B)/2;(RaceClock[I]<=U?A:B)=I;}return FMath::Lerp(StartS,End,(A+(U-RaceClock[A])/FMath::Max(1e-9,RaceClock[B]-RaceClock[A]))/128);
}
bool UIslandFair::Passing(const FVector& At,double Radius,double Ahead)const
{
    if(Now.Festival!=CanoeRace||Now.Phase!=Open||!Routes.IsValidIndex(CourseAt)||RaceT<-60||RaceT>RaceLong+14)return false;
    const auto& R=Routes[CourseAt];for(double U=0;U<=Ahead+.1;U+=2){const double T=RaceT+U;if(T<-2||T>RaceLong+14)continue;const double S=RaceRun(T);for(double Back:{1200.,0.,-1300.,-2600.})if(V::Dist2D(OnCourse(R,S+Back,0),At)<Radius)return true;}
    return false;
}
void UIslandFair::CanoeSail(AIslandCaptain& Captain,double Time,double Dt)
{
    if(Boats.Num()!=6||!Routes.IsValidIndex(CourseAt)||Now.Phase!=Open)return;
    const auto& S=Captain.Game.S;const auto& R=Routes[CourseAt];const double Minute=S.Minute+Captain.ClockDelta,Water=Scene()->WaterHeight;const int No=Minute<RaceAt[1]+BoardFrom-1?0:1;const bool Off=S.Weather==Gale;RaceT=Off?-1.e4:Minute-RaceAt[No];
    if(const int Key0=S.Day*2+No;Key0!=RaceNo)
    {
        // Who comes in when. The better the beach is prepared, the better ours have trained on it.
        RaceNo=Key0;int Good=0;for(int I=0;I<3;++I)Good+=FestivalReady(Captain.Game,CanoeRace,I);const double X=Luck(Key0,311);TArray<int> Order;for(int I=0;I<6;++I)if(Boats[I].Who)Order.Add(I);Order.Sort([&](int A,int B){return Luck(Key0,320+Boats[A].Who)<Luck(Key0,320+Boats[B].Who);});
        const double Win=.2+.2*Good;Order.Insert(Boats.IndexOfByPredicate([](const FBoat& B){return !B.Who;}),X<Win?0:X<Win+.25?1:2+int(Luck(Key0,313)*4)%4);
        const double Pace0=RaceRun(RaceLong-.01)-RaceRun(RaceLong-1.01);for(int I=0;I<6;++I){auto& B=Boats[Order[I]];B.Rank=I;B.Pace=1-I*.0072-.0024*Luck(Key0,330+I);for(int J=0;J<2;++J)B.Sway[J]=(Luck(Key0*8+I,340+J)-.5)*2;const double Speed=FMath::Max(40.,Pace0*B.Pace);B.Lands=RaceLong/B.Pace+FMath::Clamp(2*B.Home.Long()/Speed,6.,20.);}
    }
    const FTransform Frame=Sea.Shore.Frame();const double Inland=Sea.Shore.Yaw;auto* Oars=Rows.FindRef(TEXT("CanoePaddle")).Get();
    for(int I=0;I<6;++I)
    {
        auto& B=Boats[I];const double T=RaceT,End=RaceLong/B.Pace;P At(B.Slot.X,B.Slot.Y);double Yaw=Inland;bool Under=false;
        if(T>LaunchFrom&&T<=0)
        {
            // Out backwards, round on the spot, back to the line. All six together, then nobody touches anybody.
            const double U=(T-LaunchFrom)/(LaunchTo-LaunchFrom);V Way;const V To=OnCourse(R,StartS,B.Off,&Way),Local=Frame.InverseTransformPosition(V(To.X,To.Y,0)),From=Frame.InverseTransformPosition(V(B.Slot.X,B.Slot.Y,0));const double Goal=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X));
            const V Q=Frame.TransformPosition(V(FMath::Lerp(From.X,Local.X,Smooth(0,.42,U)),FMath::Lerp(From.Y,Local.Y,Smooth(.44,1,U)),0));At=P(Q.X,Q.Y);Yaw=Inland+FMath::FindDeltaAngleDegrees(Inland,Goal)*Smooth(.26,.56,U);Under=U>0&&U<.98;
        }
        else if(T>0&&T<B.Lands)
        {
            V Way;if(T<End){const double U=T*B.Pace,W=U/RaceLong,Bump=4*W*(1-W);const V Q=OnCourse(R,RaceRun(FMath::Max(0.,U+Bump*(B.Sway[0]*1.7*FMath::Sin(2*PI*W)+B.Sway[1]*1.1*FMath::Sin(4*PI*W+I)))),B.Off,&Way);At=P(Q.X,Q.Y);}
            else{const double Long=B.Home.Long(),D=B.Lands-End,Speed=(RaceRun(RaceLong-.01)-RaceRun(RaceLong-1.01))*B.Pace,Gone=Long*(1-FMath::Pow(1-(T-End)/D,FMath::Max(1.2,Speed*D/Long)));V Fore,Aft,None;const V Q=B.Home.At(Gone,None);Fore=B.Home.At(Gone+120,None);Aft=B.Home.At(Gone-120,None);Way=Gone>Long-130?FRotator(0,Inland,0).Vector():(Fore-Aft).GetSafeNormal2D();At=P(Q.X,Q.Y);}
            Yaw=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X));Under=true;
        }
        const P Was0(B.At.GetLocation());const double Gone=P::Distance(Was0,At);B.Moves=Under;B.Speed=Dt>1e-4&&Gone<900?FMath::Lerp(B.Speed,Gone/Dt,.35):0;
        const double Pull=B.Rows?FMath::Sin(B.Beat*2*PI):0,Swell0=Calm?1.:2.1;const FTransform Next0=Settle(At,Yaw,Water,FMath::Sin(Time*1.02+I*1.7)*Swell0+1.4*Pull,FMath::Sin(Time*1.02+I*1.7+.6)*Swell0-1.1*Pull,FMath::Sin(Time*.9+I)*.012);
        const bool Same=!Under&&B.At.Equals(Next0,.4)&&B.Aboard<=0;B.At=Next0;double In=0;for(int J=0;J<Crew6;++J)In+=Climb(B,J,T)/Crew6;B.Aboard=Off?0:In;B.Rows=Under&&B.Aboard>.9&&(T<End+3);
        // One stroke in step. Slower while they line up.
        B.Beat+=Dt*(T>0&&T<End?1.24+.05*FMath::Sin(I*2.1)+.42*FMath::Exp(-T/9.)+.24*Smooth(End-26,End-8,T):.78);
        if(Same)continue;
        if(auto* X=Rows.FindRef(FName(TEXT("RaceCanoe"),I+1)).Get();X&&X->GetInstanceCount())X->UpdateInstanceTransform(0,B.At,true,true,true);
        if(Oars&&Oars->GetInstanceCount()==36&&B.Aboard<1)for(int J=0;J<Crew6;++J)Oars->UpdateInstanceTransform(I*6+J,FTransform(FRotationMatrix::MakeFromZX(V(-1,0,0),V(0,0,1)).ToQuat(),V(-190+J*52,J%2?9:-9,38))*B.At,true,J==5,true);   // laid down on the benches
        if(auto* Water0=Scene()->Traffic.Get()){const FName Wake(TEXT("RaceWake"),I+1);if(Under&&Clay::Roads::Relief(0).At(At/Unit)<Water)Water0->Trail(Wake,B.At,300,20,FMath::Min(118.,B.Speed*.13),Time);else Water0->Still(Wake);}
    }
    // One boat shows the way, one comes behind everybody. Before and after they lie outside the buoys.
    double Lead=-1e9,Last0=1e9;for(const auto& B:Boats){const double U=FMath::Max(0.,RaceT)*B.Pace;Lead=FMath::Max(Lead,RaceRun(U));Last0=FMath::Min(Last0,RaceRun(U));}
    const double Long=R.Long(),Out=Bank+720;for(int I=0;I<2;++I)
    {
        const double Wait=I?-1500:1500;double S0=RaceT<=0||RaceT>=RaceLong+30?Wait:FMath::Clamp(I?Last0-1250:Lead+FMath::Lerp(900.,1500.,Smooth(0,12,RaceT)),Wait,Long+Wait);
        const double In=I?Smooth(-1450,-450,S0)*(1-Smooth(Long-2700,Long-1550,S0)):Smooth(1550,3600,S0)*(1-Smooth(Long+250,Long+1450,S0));V Way;   // round the drums, not through them
        const V W=OnCourse(R,S0,FMath::Lerp(Out,I?160.:0.,In),&Way);auto& Old=Escort[I];const double Speed=Dt>1e-4&&V::Dist2D(Old.GetLocation(),W)<1500?V::Dist2D(Old.GetLocation(),W)/Dt:0;V Head=W-Old.GetLocation();Head.Z=0;const bool Goes=Speed>40;if(!Goes)Head=Old.GetLocation().IsNearlyZero()?Way:-Old.GetUnitAxis(EAxis::X);Head=FMath::Lerp(-Old.GetUnitAxis(EAxis::X),Head.GetSafeNormal2D(),Old.GetLocation().IsNearlyZero()?1.:FMath::Min(1.,Dt*4)).GetSafeNormal2D();
        const double Lift=FMath::Min(.06,Speed*.00005);Old=FTransform(FRotationMatrix::MakeFromXZ(-(Head+V(0,0,Lift+.012*FMath::Sin(Time*1.3+I))).GetSafeNormal(),V::UpVector).ToQuat(),V(W.X,W.Y,Water+FMath::Sin(Time*1.02+I*2)*1.8));
        if(auto* X=Rows.FindRef(FName(TEXT("Escort"),I+1)).Get();X&&X->GetInstanceCount())X->UpdateInstanceTransform(0,Old,true,true,true);if(auto* Water0=Scene()->Traffic.Get())Water0->Trail(FName(TEXT("EscortWake"),I+1),Old,150,58,Goes?FMath::Min(420.,Speed*.5):0,Time);
        if(Off||S.Minute<9*60+20||S.Minute>19*60||FVector::Dist2D(W,Captain.LookAt)>Captain.LensReach*1.15)continue;
        const auto Seats=Clay::Fleet::Seats(Clay::Fleet::EModel::Speedboat);for(int J=0;J<Seats.Num();++J){auto L=Clay::Fleet::Cast(J?Student:Angler,I*41+J*7+3,J);L.Bag=Folk::EBag::None;L.Over=Folk::EOver::Vest;L[Folk::Trim]=I?0xff6a3d:0xffc53d;Clay::Fleet::Ride(Scene()->Crowd,960+I*4+J,L,Old,Seats[J],Time);}
    }
}
void UIslandFair::CanoeDirect(AIslandCaptain& Captain,double Time)
{
    auto& X=Action;if(X.Spots.Num()<CanoeSpots||Boats.Num()!=6){X.On=false;return;}
    const double T=RaceT;X.On=T>LaunchFrom&&T<RaceLong+42;X.Long=1;const FBoat* First=&Boats[0];for(const auto& B:Boats)if(B.Rank<First->Rank)First=&B;const bool Home=First->Who==0;
    X.Eye=X.Spots[CanoeLine]+V(0,0,Scene()->WaterHeight+60);if(X.On)X.Eye=First->At.GetLocation()+V(0,0,60);
    if(X.On)
    {
        // Quiet, the horn, a roar. A minute later there is nothing to see, and everybody talks until the first bow comes round the corner.
        X.Hush=.8*Smooth(-7,-5,T)*(1-Smooth(-.2,.2,T));X.Cheer=FMath::Max(.95*Smooth(.2,1.6,T)*(1-Smooth(17,30,T)),.75*Smooth(RaceLong-24,RaceLong-8,T)*(1-Smooth(RaceLong+13,RaceLong+22,T)));if(Home)X.Cheer=FMath::Max(X.Cheer,Smooth(RaceLong-2,RaceLong,T)*(1-Smooth(RaceLong+26,RaceLong+40,T)));
        X.Ola=T>RaceLong-24&&T<RaceLong-11?(T-RaceLong+24)*Captain.Duration/60.:-9;
        if(X.Round!=RaceNo){X.Round=RaceNo;X.Told=0;if(T>1)X.Told|=1;if(T>RaceLong+1)X.Told|=0xff;}
        if(T>=0&&T<8&&Tick(0)){Sound(Sound::Clips::horn_long,X.Spots[CanoeLine],.46f,1.6f);Sound(Sound::Clips::cheer_1,X.Spots[CanoeSand],.36f,1,.25f);Tell(X.Spots[CanoeStand]+V(0,0,200),NewsPuff);}
        for(int I=0;I<6;++I)if(T>=RaceLong/Boats[I].Pace&&T<RaceLong/Boats[I].Pace+8&&Tick(1+I)){if(!Boats[I].Rank){Sound(Sound::Clips::horn_long,X.Spots[CanoeLine],.38f,2.f);Sound(Home?Sound::Clips::cheer_0:Sound::Clips::cheer_1,X.Spots[CanoeSand],Home?.46f:.32f);if(Home)Sound(Sound::Clips::clap_many,X.Spots[CanoeSand],.34f,1,1.1f);for(double E:{-1.,1.})Tell(OnCourse(Routes[CourseAt],0,E*(Bank+160))+V(0,0,170),NewsPaper);}else if(!Boats[I].Who)Sound(Sound::Clips::clap_many,X.Spots[CanoeSand],.36f);}
        if(!First->Who&&T>First->Lands+4&&T<First->Lands+12&&Tick(8)){Tell(First->At.GetLocation()+V(0,0,60),NewsPaper);Sound(Sound::Clips::clap_many,First->At.GetLocation(),.30f);}
        if(!Near)return;
        // The drum, one beat to a stroke, while there is somebody to hear it. And drops where the blades go in.
        const bool Drums=(T>-5&&T<34)||(T>RaceLong-34&&T<RaceLong+10);if(Drums){const int Beat0=FMath::FloorToInt(Boats[2].Beat*2);if(Beat0!=Drum){Drum=Beat0;Sound(Sound::Clips::log_drum,X.Spots[CanoeRaft],Beat0&1?.13f:.24f,Beat0&1?1.06f:.84f);}}
        for(int I=0;I<6;++I){auto& B=Boats[I];const int Stroke=FMath::FloorToInt(B.Beat+.92);if(!B.Rows||Stroke==Dips[I])continue;Dips[I]=Stroke;const V At=B.At.GetLocation();if(V::Dist2D(At,Captain.LookAt)>Captain.LensReach*.75)continue;const int Side=(Stroke/10)&1?-1:1;for(int J=Stroke%3;J<6;J+=3)Tell(B.At.TransformPosition(V(CanoeSeat0+J*CanoeSeat-46,(J&1?-1:1)*Side*88,0)),NewsPuff);if(Captain.LensReach<9000&&I==Stroke%6)Sound(Stroke&1?Sound::Clips::splash_0:Sound::Clips::plop_0,At,.05f,1.2f);}
    }
    else if(const int M=Captain.Game.S.Minute;M>=19*60&&!X.Spots[CanoeFire].IsZero()&&Captain.Game.S.Weather!=Gale)
    {
        X.Eye=X.Spots[CanoeFire]+V(0,0,90);const double U=FMath::Frac(Time/24.)*24.;X.Cheer=.62*Smooth(.2,.9,U)*(1-Smooth(3.2,4.4,U));if(const int Nth=FMath::FloorToInt(Time/24.);Nth!=X.Packs){X.Packs=Nth;Sound(Sound::Clips::clap_few,X.Spots[CanoeFire],.20f);}
    }
}
void UIslandFair::Swim(std::initializer_list<const TCHAR*> Words,int Numbered,double Time,double Lean,double High)
{
    const double Water=Scene()->WaterHeight;for(const TCHAR* Word:Words)for(int N=Numbered?1:0;N<=Numbered;++N)
    {
        const FName Name(Word,N);auto* X=Rows.FindRef(Name).Get();const auto* From=Stock.Find(Name);if(!X||!From||X->GetInstanceCount()!=From->At.Num())continue;
        for(int I=0;I<From->At.Num();++I){const auto& O=From->At[I];const V Q=O.GetLocation();const double W=Time*1.05+Q.X*.004+Q.Y*.003;X->UpdateInstanceTransform(I,FTransform((FRotator(FMath::Sin(W)*Lean,0,FMath::Cos(W*.9)*Lean).Quaternion()*O.GetRotation()),V(Q.X,Q.Y,Water+FMath::Sin(W+.6)*High)),true,I+1==From->At.Num(),true);}
    }
}
void UIslandFair::CanoeLive(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    if(!Near||Now.Phase!=Open||Action.Spots.Num()<CanoeSpots)return;
    Swim({TEXT("RaceBuoy"),TEXT("LaneBuoyA"),TEXT("LaneBuoyB")},0,Time,5,3);Swim({TEXT("DrumRaft")},0,Time,.7,1.6);
    Live.Set(V::ZeroVector);const int M=Captain.Game.S.Minute;if(!Action.Spots[CanoeStand].IsZero()&&M>=9*60&&M<20*60){const double T=RaceT<0?0:FMath::Min(RaceT,RaceLong);Watch(Live,Action.Spots[CanoeStand],Action.Gap,T*8.9,RaceT>=RaceLong?0x7dff9a:0xffc53d);}
    if(!Action.Spots[CanoeFire].IsZero()&&M>=18*60+45&&Captain.Game.S.Weather!=Gale&&Captain.Game.S.Weather!=Showers)Flames(Live,Action.Spots[CanoeFire],Time,1.05,Calm);
}
bool UIslandFair::CanoeTurn(AIslandCaptain& Captain,Fest::FPart& A,int I,Fest::FTurn& X,double Time)
{
    auto& Q=X.Q;const auto& Day=Action;using namespace Folk;if(Day.Spots.Num()<CanoeSpots||Boats.Num()!=6)return false;
    switch(A.Duty)
    {
    case EDuty::Drummer:
    {
        // Both arms, high and hard. In between they lean on it.
        const FTransform Raft=[&]{FTransform T;if(auto* R=Rows.FindRef(TEXT("DrumRaft")).Get();R&&R->GetInstanceCount())R->GetInstanceTransform(0,T,true);return T;}();if(V::Dist2D(Raft.GetLocation(),Captain.LookAt)>Captain.LensReach*1.15)return false;
        const double E=A.Group?1:-1,T=RaceT;const bool Plays=(T>-5&&T<34)||(T>RaceLong-34&&T<RaceLong+10);const V Feet=Raft.TransformPosition(V(-10,E*84,28));X.Yaw=Raft.Rotator().Yaw-E*90;X.Feet=Feet;const double K=X.L->Tall;
        if(!Plays){Q=Act(Pick({EAct::Chat,EAct::LookAround,EAct::Sip,EAct::Wait},I,Time,7),Time,I);break;}
        Q=Act(EAct::Idle,Time,I);const double W=Boats[2].Beat*2*PI+(A.Group?PI*.12:0);double Hit[2]={FMath::Pow(.5+.5*FMath::Cos(W),1.6),FMath::Pow(.5+.5*FMath::Cos(W+PI),1.6)};
        Clay::Fleet::Hands(Q,*X.L,V(30,-15,92+52*Hit[0])*K,V(30,15,92+52*Hit[1])*K);Q.Left=Q.Right=EHold::Sticks;Q[RibPitch]=float(9-6*(Hit[0]+Hit[1]));Q[HipZ]-=float(6*(1-FMath::Max(Hit[0],Hit[1])));Q[KneesOut]=8;FootAt(Q,-1,6,9);FootAt(Q,1,-4,9);Q[HeadPitch]=2;Q[Mirth]=1;Q[Talking]=float(.6*FMath::Max(0.,FMath::Sin(W*.5)));break;
    }
    case EDuty::Paddler:
    {
        const auto& B=Boats[A.Group];const int J=A.Member;const double T=RaceT,In=B.Aboard<=0?0:Climb(B,J,T),K=X.L->Tall;if(V::Dist2D(B.At.GetLocation(),Captain.LookAt)>Captain.LensReach*1.15+300)return false;
        const double Sx=CanoeSeat0+J*CanoeSeat;const bool Won=T>B.Lands&&B.Rank==0&&T<B.Lands+34,Done=T>100;
        // On the sand beside the hull, away from the float.
        V Strand=B.At.TransformPosition(V(Sx+14*FMath::Sin(J*2.3),-86-(J%2)*20,0));Strand.Z=FMath::Max(Scene()->WaterHeight-46,Clay::Roads::Relief(0).At(P(Strand.X,Strand.Y)/Unit));const double Bow=B.At.Rotator().Yaw+180;
        FPose Ashore;double YawA=Bow-90+FMath::Sin(J*4.1+A.Group)*50;
        if(In<1)
        {
            if(Won){Ashore=Act(Pick({EAct::Cheer,EAct::Clap,EAct::Cheer,EAct::Laugh},I,Time,3.2),Time,I);Ashore[Mirth]=1;}
            else if(T<BoardFrom&&T>-150)Limber(Ashore,J+A.Group+int(Time/9.),Time+J*1.3);
            else Ashore=Act(Pick({EAct::Chat,EAct::Listen,EAct::Sip,EAct::LookAround,EAct::Stretch,EAct::Laugh},I,Time,6.4),Time,I);
            if(In<=0){X.Feet=Strand;X.Yaw=Done?YawA:Bow+FMath::Sin(J*4.1+A.Group)*36;Q=Ashore;return true;}
        }
        // Six in a row. Lower hand at the shaft, upper hand on the grip, the shoulder goes forward with the blade.
        Q=Act(EAct::Sit,Time,I);Perch(Q,*X.L,20,EAct::Sit);const double Beat0=B.Beat,Ph=FMath::Frac(Beat0),Works=B.Rows?1:0;const int Turn0=FMath::FloorToInt(Beat0);const double Flip=Smooth(.55,.98,Ph)*(((Turn0+1)%10)==0?1.:0.);const double Old=((Turn0/10)&1)?-1:1,Side=(J&1?-1:1)*Old*(1-2*Flip);
        const double Reach=Ph<.46?FMath::Cos(Ph/.46*PI):-FMath::Cos((Ph-.46)/.54*PI),Lift=Ph<.46?0.:FMath::Sin((Ph-.46)/.54*PI);
        const bool Glad=B.Rank==0&&T>RaceLong/B.Pace+1&&In>.5;const double W=Works*(Glad?0:1);
        V Top(23-7*Reach,Side*5,61+9*Lift),Low(13+20*Reach,Side*31,31+17*Lift);const V Lap0(25,-23,43),Lap1(25,23,43),High0(8,-27,118+4*FMath::Abs(FMath::Sin(Time*5+J))),High1(8,27,118+4*FMath::Abs(FMath::Sin(Time*5+J)));const V Rest0=Glad?High0:Lap0,Rest1=Glad?High1:Lap1;
        // Which hand is on top changes with the side.
        const V Left=Side>0?Top:Low,Right=Side>0?Low:Top;const V L0=FMath::Lerp(Rest0,Left,W)*K,R0=FMath::Lerp(Rest1,Right,W)*K;Q[RibPitch]=float(FMath::Lerp(4.,11+12*Reach,W));Q[HipPitch]=float(FMath::Lerp(0.,4+3*Reach,W));Q[RibYaw]=float(-Side*13*Reach*W);Q[HeadPitch]=float(FMath::Lerp(0.,-9-9*Reach,W));Q[HeadYaw]=float(Side*9*Reach*W);Q[Mirth]=Glad?1.f:.35f;Q[Talking]=Glad?.8f:float(.35*W*(Ph>.9||Ph<.1));Q[EyesClosed]=0;
        Clay::Fleet::Hands(Q,*X.L,L0,R0);const FTransform Seat=FTransform(FRotator(0,180,0),V(Sx,0,CanoeFloor))*B.At;FTransform Root=Seat;
        if(In<1){const double H=FMath::Sin(In*PI);Root=FTransform(FQuat::Slerp(FRotator(0,YawA,0).Quaternion(),Seat.GetRotation(),In),FMath::Lerp(Strand,Seat.GetLocation(),In)+V(0,0,34*H));Ashore.Blend(Q,float(Smooth(.3,.9,In)));if(In>.6){Ashore.Left=Q.Left;Ashore.Right=Q.Right;}Q=Ashore;}
        X.Root=Root;X.Root.SetScale3D(V(1));X.Lies=true;X.Feet=Root.GetLocation();
        // The paddle lies in both hands.
        if(auto* Oars=Rows.FindRef(TEXT("CanoePaddle")).Get();Oars&&Oars->GetInstanceCount()==36)
        {
            FTransform Blade=FTransform(FRotationMatrix::MakeFromZX(V(-1,0,0),V(0,0,1)).ToQuat(),V(-190+J*52,J%2?9:-9,38))*B.At;
            if(In>.75){const V Grip=Side>0?L0:R0,Hold0=Side>0?R0:L0,Down=(Hold0-Grip).GetSafeNormal();const V From=FMath::Lerp((L0+R0)*.5-Down*58,Grip,W)-Down*3;const V Way=Root.TransformVectorNoScale(-Down),Ahead=Root.TransformVectorNoScale(V::ForwardVector);Blade=FTransform(FRotationMatrix::MakeFromZX(Way,Ahead).ToQuat(),Root.TransformPosition(From));}
            Oars->UpdateInstanceTransform(A.Group*6+J,Blade,true,J==5,true);
        }
        break;
    }
    case EDuty::Starter:
    {
        const double T=RaceT,Lift=Smooth(-3.6,-2,T)*(1-Smooth(4,7,T))+Smooth(RaceLong-6,RaceLong-3,T)*(1-Smooth(RaceLong+5,RaceLong+8,T)),K=X.L->Tall;Q=Act(Lift>.02?EAct::Idle:Pick({EAct::Check,EAct::LookAround,EAct::Check},I,Time,8),Time,I);if(Day.On)Follow(X,Day,.7);
        if(Lift>.02){const V Hand0=FMath::Lerp(V(6,33,76),V(9,24,196),Lift)*K;Clay::Fleet::Hands(Q,*X.L,FMath::Lerp(V(4,-31,72),V(10,-15,150),Lift)*K,Hand0);Q[HeadPitch]=float(-8*Lift);Q[EyesClosed]=T>-.3&&T<4?.8f:0.f;Prop(PropHorn,X.Feet+FRotator(0,X.Yaw,0).RotateVector(Hand0+V(2,0,9)),FRotator(0,X.Yaw,0),1.25);}break;
    }
    case EDuty::Lens:case EDuty::Fire:return SurfTurn(Captain,A,I,X,Time);      // the same people as at the surfing contest
    default:return false;
    }
    return true;
}
