#include "IslandRiders.h"
#include "IslandCrowd.h"
#include "IslandVisitors.h"

namespace Tide::Clay::Fleet
{
using namespace Folk;
constexpr int Feature=7;                                         // our range of UIslandCrowd::Extra

FLook Cast(int Type,int Seed,int Member)
{
    FTIGuest Fake;Fake.Id=9000+Seed;Fake.Look=Seed*7919+13;Fake.Type=Type;return LookOf(Fake,Member);
}
void Hands(FPose& Q,const FLook& L,const V& Left,const V& Right,double Grip)
{
    // The pose moves wrists in the space of the chest. Find out where the chest is and count back from there.
    FSkeleton S;Solve(S,L,Q,FTransform(FQuat::Identity,V::ZeroVector,V(L.Tall)));
    const FBone& B=S.B[Chest];
    const FMatrix Back=FMatrix(FPlane(B.Row[0].X,B.Row[1].X,B.Row[2].X,0),FPlane(B.Row[0].Y,B.Row[1].Y,B.Row[2].Y,0),FPlane(B.Row[0].Z,B.Row[1].Z,B.Row[2].Z,0),FPlane(B.Row[0].W,B.Row[1].W,B.Row[2].W,1)).Inverse();
    for(int E:{-1,1})
    {
        const V D=V(Back.TransformPosition(E<0?Left:Right))-V(1.5,E*30.5,66);const int J=E<0?HandLX:HandRX;
        Q.J[J]=float(D.X);Q.J[J+1]=float(E*D.Y);Q.J[J+2]=float(D.Z);Q.J[J+3]=10;Q.J[J+4]=62;Q.J[J+5]=0;Q.J[J+6]=0;Q.J[J+7]=float(Grip);
    }
}
void Ride(UIslandCrowd* Crowd,int Member,const FLook& L,const FTransform& Craft,const FRide& How,double Time)
{
    if(!Crowd)return;
    FPose Q=Act(How.Act,Time,Member*31+7);if(Seated(How.Act))Perch(Q,L,How.High,How.Act);
    if(How.Lean!=0){Q[HipPitch]+=float(How.Lean*.5);Q[RibPitch]+=float(How.Lean*.5);Q[HeadPitch]-=float(How.Lean*.8);}
    if(How.Wide!=0){Q[KneesOut]+=float(How.Wide);Q[FootLY]+=float(How.Wide*.6);Q[FootRY]+=float(How.Wide*.6);}
    if(!How.Bar.IsZero())
    {
        const V D=FRotator(0,-How.Yaw,0).RotateVector(How.Bar*V(1,0,1)-How.Seat*V(1,0,1));Hands(Q,L,V(D.X,-How.Bar.Y,D.Z),V(D.X,How.Bar.Y,D.Z));
        Q[HeadYaw]*=.5f;
    }
    FTransform At=FTransform(FRotator(0,How.Yaw,0),How.Seat)*Craft;At.SetScale3D(V(1));
    Crowd->Show(UIslandCrowd::Extra(Feature,Member),L,Q,At);
}
bool Stroll(UIslandCrowd* Crowd,int Member,const FLook& L,TArrayView<const V> Way,double Gone,double Pace,bool Luggage)
{
    double Long=0;for(int I=0;I+1<Way.Num();++I)Long+=V::Dist(Way[I],Way[I+1]);
    if(Gone<0||Gone>=Long)return Gone<0;
    if(!Crowd)return true;
    auto On=[&](double S){S=FMath::Clamp(S,0.,Long);for(int I=0;I+1<Way.Num();++I){const double D=V::Dist(Way[I],Way[I+1]);if(S<=D||I+2==Way.Num())return FMath::Lerp(Way[I],Way[I+1],D>0?FMath::Min(1.,S/D):1.);S-=D;}return Way.Last();};
    const V At=On(Gone),D=On(Gone+34)-On(Gone-34);const FStride Step=StrideAt(Pace/L.Tall,L.Legs);
    FPose Q=Walk(Gone/L.Tall/Step.Length+Noise(Member,3,8),Pace/L.Tall);
    if(Luggage){Q[HandRX]=-12.5f;Q[HandRY]=-.5f;Q[HandRZ]=0;Q[ElbowR]=0;Q[PalmRPitch]=26;Q[PalmRRoll]=0;Q[GripR]=0;Q.Right=EHold::Trolley;}
    Crowd->Show(UIslandCrowd::Extra(Feature,Member),L,Q,FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),0),At,V(FMath::SmoothStep(0.,1.,FMath::Min(1.,FMath::Min(Gone/26.+.2,(Long-Gone)/40.))))));
    return true;
}
}
