#include "IslandPose.h"
#include "IslandAvatar.h"
#include "IslandMold.h"

// The skeleton and everything it can do. Poses are plain numbers per joint, so walking, waving and sitting add up and fade freely.
namespace Tide::Folk
{
namespace
{
struct FTri // three axes: where a turn puts X, Y and Z
{
    V X=V(1,0,0),Y=V(0,1,0),Z=V(0,0,1);
    V operator*(const V& A)const{return X*A.X+Y*A.Y+Z*A.Z;}
    FTri operator*(const FTri& B)const{return {(*this)*B.X,(*this)*B.Y,(*this)*B.Z};}
};
// Lean forwards, turn right, tip to the right.
FTri Tilt(double Lean,double Yaw=0,double Tip=0)
{
    double SP,CP,SY,CY,SR,CR;
    FMath::SinCos(&SP,&CP,FMath::DegreesToRadians(-Lean));FMath::SinCos(&SY,&CY,FMath::DegreesToRadians(Yaw));FMath::SinCos(&SR,&CR,FMath::DegreesToRadians(Tip));
    return {V(CP*CY,CP*SY,SP),V(SR*SP*CY-CR*SY,SR*SP*SY+CR*CY,-SR*CP),V(-(CR*SP*CY+SR*SY),CY*SR-CR*SP*SY,CR*CP)};
}
FTri Mid(const FTri& A,const FTri& B,double T=.5)
{
    FTri R;R.X=FMath::Lerp(A.X,B.X,T).GetSafeNormal(UE_SMALL_NUMBER,A.X);
    V Z=FMath::Lerp(A.Z,B.Z,T);Z=(Z-R.X*V::DotProduct(Z,R.X)).GetSafeNormal(UE_SMALL_NUMBER,A.Z);
    R.Z=Z;R.Y=V::CrossProduct(Z,R.X);return R;
}
// The turn that takes one direction and its side onto another pair.
FTri Aim(const V& D0,const V& S0,const V& D1,const V& S1)
{
    const V A0=D0.GetSafeNormal(),A1=D1.GetSafeNormal();
    const V B0=(S0-A0*V::DotProduct(S0,A0)).GetSafeNormal(),B1=(S1-A1*V::DotProduct(S1,A1)).GetSafeNormal(UE_SMALL_NUMBER,V::RightVector);
    const V C0=V::CrossProduct(A0,B0),C1=V::CrossProduct(A1,B1);
    return {A1*A0.X+B1*B0.X+C1*C0.X,A1*A0.Y+B1*B0.Y+C1*C0.Y,A1*A0.Z+B1*B0.Z+C1*C0.Z};
}
struct FJoin {V At,Side;};
// Where the joint between two bones goes, and which way it points. Moves the far end when it is out of reach.
FJoin Bend(const V& A,V& B,double L1,double L2,const V& Pole)
{
    V D=B-A;double L=D.Size();
    if(L<1e-3){D=V(0,0,-1);L=1e-3;}else D/=L;
    const double Good=FMath::Clamp(L,FMath::Abs(L1-L2)+1.5,(L1+L2)*.998);
    if(Good!=L)B=A+D*Good;
    const double X=(L1*L1-L2*L2+Good*Good)/(2*Good),H=FMath::Sqrt(FMath::Max(0.,L1*L1-X*X));
    const V Side=(Pole-D*V::DotProduct(Pole,D)).GetSafeNormal(UE_SMALL_NUMBER,V::ForwardVector);
    return {A+D*X+Side*H,Side};
}
V Spin(const V& A,const V& Axis,double Degrees)
{
    double S,Cs;FMath::SinCos(&S,&Cs,FMath::DegreesToRadians(Degrees));
    return A*Cs+V::CrossProduct(Axis,A)*S+Axis*V::DotProduct(Axis,A)*(1-Cs);
}
struct FHung {FTri Q;V T;};
void Put(FBone& B,const V& X,const V& Y,const V& Z,const V& T)
{
    B.Row[0]=FVector4f(float(X.X),float(Y.X),float(Z.X),float(T.X));B.Row[1]=FVector4f(float(X.Y),float(Y.Y),float(Z.Y),float(T.Y));B.Row[2]=FVector4f(float(X.Z),float(Y.Z),float(Z.Z),float(T.Z));
}
void Rigid(FBone& B,const FTri& Q,const V& Where,const V& Pivot,const V& Size)
{
    const V X=Q.X*Size.X,Y=Q.Y*Size.Y,Z=Q.Z*Size.Z;
    Put(B,X,Y,Z,Where-X*Pivot.X-Y*Pivot.Y-Z*Pivot.Z);
}
void Limb(FBone& B,const FTri& Q,const V& Where,const V& Pivot,const V& Along,double Long,double Thick)
{
    const double K=Long-Thick;const V D=Q*Along*K;
    const V X=Q.X*Thick+D*Along.X,Y=Q.Y*Thick+D*Along.Y,Z=Q.Z*Thick+D*Along.Z;
    Put(B,X,Y,Z,Where-X*Pivot.X-Y*Pivot.Y-Z*Pivot.Z);
}
}

void Solve(FSkeleton& Out,const FLook& L,const FPose& P,const FTransform& Root)
{
    auto* B=Out.B;
    const double G=L.Girth,Leg=L.Legs,Thick=FMath::Lerp(1.,G,.45),Wide=FMath::Lerp(1.,G,.62),Big=L.Head;
    const FTri Q0=Tilt(P[HipPitch],P[HipYaw],P[HipRoll]);
    V Hip(P[HipX],P[HipY],8+(Rest::Hip.Z-8)*Leg+P[HipZ]);
    // Legs. Feet that cannot be reached pull the hips down.
    const V Hip0[2]={Q0*((Rest::Thigh(-1)-Rest::Hip)*V(1,Wide,1)),Q0*((Rest::Thigh(1)-Rest::Hip)*V(1,Wide,1))};
    V Foot[2];double Drop=0;
    static const double Up0=V::Dist(Rest::Thigh(1),Rest::Knee(1)),Low0=V::Dist(Rest::Knee(1),Rest::Ankle(1));
    for(int I=0;I<2;++I)
    {
        const int S=I?1:-1,J=I?FootRX:FootLX;const V A=Rest::Ankle(S);
        Foot[I]=V(A.X+P.J[J]*Leg,A.Y*Wide+S*P.J[J+1],A.Z+P.J[J+2]);
        const V D=Foot[I]-Hip-Hip0[I];const double Reach=(Up0+Low0)*Leg*.997,Flat=FMath::Min(D.X*D.X+D.Y*D.Y,Reach*Reach*.98);
        if(P.J[J+2]<14)Drop=FMath::Max(Drop,-D.Z-FMath::Sqrt(Reach*Reach-Flat));
    }
    Hip.Z-=Drop;
    const V Ahead0=(Q0.X*V(1,1,0)).GetSafeNormal(UE_SMALL_NUMBER,V::ForwardVector);
    for(int I=0;I<2;++I)
    {
        const int S=I?1:-1,J=I?FootRX:FootLX,Bone=I?ThighR:ThighL;
        const V H=Hip+Hip0[I];V A=Foot[I];
        const V Toe=Tilt(0,S*P.J[J+4]).X,Pole=Spin((Ahead0*.55+Toe*.45).GetSafeNormal(),V::UpVector,S*P[KneesOut])+V(0,0,.12);
        const FJoin K=Bend(H,A,Up0*Leg,Low0*Leg,Pole);
        const V U0=(Rest::Knee(S)-Rest::Thigh(S)).GetSafeNormal(),D0=(Rest::Ankle(S)-Rest::Knee(S)).GetSafeNormal();
        const FTri Q1=Aim(U0,V::ForwardVector,K.At-H,K.Side),Q2=Aim(D0,V::ForwardVector,A-K.At,K.Side);
        Limb(B[Bone],Q1,H,Rest::Thigh(S),U0,Leg,Thick);
        Rigid(B[Bone+1],Mid(Q1,Q2),K.At,Rest::Knee(S),V(Thick*1.02,Thick,Leg));
        Limb(B[Bone+2],Q2,K.At,Rest::Knee(S),D0,Leg,Thick);
        Rigid(B[Bone+3],Tilt(P.J[J+3],S*P.J[J+4]),A,Rest::Ankle(S),V(FMath::Lerp(1.,Thick,.5)));
    }
    // Trunk and head.
    const FTri Q1=Q0*Tilt(P[RibPitch]+L.Stoop,P[RibYaw],P[RibRoll]),QW=Mid(Q0,Q1);
    const V Belt=Hip+Q0*(Rest::Belt-Rest::Hip),Rib=Belt+QW*(Rest::Rib-Rest::Belt),Nape=Rib+Q1*(Rest::Nape-Rest::Rib);
    const FTri QH=Q1*Tilt(P[HeadPitch]-L.Stoop*.85,P[HeadYaw],P[HeadRoll]);
    const FTri QN=Mid(Q1,QH);const V Atlas=Nape+QN*(Rest::Atlas-Rest::Nape);
    Rigid(B[Pelvis],Q0,Hip,Rest::Hip,V(G,G,1));const double Slim=L.Lash&&!L.Grey?.94:1;Rigid(B[Waist],QW,Belt,Rest::Belt,V(FMath::Lerp(1.,G,1.15),FMath::Lerp(1.,G,1.05)*Slim,1));
    Rigid(B[Chest],Q1,Rib,Rest::Rib,V(Wide,Wide,1));Rigid(B[Neck],QN,Nape,Rest::Nape,V(FMath::Lerp(1.,G,.4),FMath::Lerp(1.,G,.4),1));
    auto OnHead=[&](const V& A){return Atlas+QH*((A-Rest::Atlas)*Big);};
    Rigid(B[Skull],QH,Atlas,Rest::Atlas,V(Big));
    const V Crown(-1,0,157);const double Press=L.Hat==EHat::Hood?.8:L.Hat==EHat::Headphones||L.Hat==EHat::Visor?.96:1;
    Rigid(B[Scalp],QH,OnHead(Crown),Crown,V(Big*Press));
    const V Level=(Q1.X*V(1,1,0)).GetSafeNormal(UE_SMALL_NUMBER,V::ForwardVector);
    FTri Even;Even.X=Level;Even.Z=V::UpVector;Even.Y=V::CrossProduct(Even.Z,Even.X);
    Rigid(B[Tail],Mid(QH,Even,.55)*Tilt(P[HairPitch],0,P[HairRoll]),OnHead(Rest::Knot),Rest::Knot,V(Big));
    // Face. Shut eyes are flat, happy ones turn into arcs.
    const double Happy=FMath::Clamp(double(P[EyesHappy]),0.,1.),Shut=FMath::Clamp(double(P[EyesClosed]),0.,1.);
    const V EyeAt(26,0,151.2),Look=V(-FMath::Abs(P[GazeY])*.25-(Happy>.72?6:0),P[GazeY]*1.5,P[GazeZ]*1.1);
    Rigid(B[Eyes],QH,OnHead(EyeAt+Look),EyeAt,V(Big,Big,Big*FMath::Max(.05,FMath::Lerp(1.,.13,Shut)*(1-FMath::SmoothStep(.35,.75,Happy)))));
    Rigid(B[Lids],QH,OnHead(EyeAt-V(Happy<.4?6:0,0,0)),EyeAt,V(Big,Big,Big*FMath::Max(.05,FMath::SmoothStep(.4,.9,Happy))));
    Rigid(B[Brows],QH,OnHead(V(0,0,P[BrowUp]*2.4)),V::ZeroVector,V(Big));
    const double Said=FMath::Clamp(double(P[Talking]),0.,1.15),Glad=FMath::Clamp(double(P[Mirth]),-1.,1.),Closed=1-FMath::SmoothStep(.08,.2,Said);
    const V Lips(27,0,138.6);
    Rigid(B[Smile],Glad<0?QH*Tilt(0,0,180):QH,OnHead(Lips),Lips,V(Big,Big*(.82+.22*FMath::Abs(Glad)),Big*FMath::Max(.12,FMath::Abs(Glad)))*FMath::Max(.001,Closed));
    Rigid(B[Mouth],QH,OnHead(Lips),Lips,V(Big,Big*FMath::Lerp(.6,1.,Said),Big*FMath::Max(.001,Said))*(Said<.06?.001:1.));
    // Arms. Hands are placed in the space of the chest, so they follow it.
    for(int I=0;I<2;++I)
    {
        const int S=I?1:-1,J=I?HandRX:HandLX,Bone=I?ShoulderR:ShoulderL,T=I?ThingRPitch:ThingLPitch;
        const V S0=Rest::Shoulder(S),E0=Rest::Elbow(S),W0=Rest::Wrist(S);
        static const double L1=V::Dist(Rest::Shoulder(1),Rest::Elbow(1)),L2=V::Dist(Rest::Elbow(1),Rest::Wrist(1));
        const V Joint=Rib+Q1*((S0-Rest::Rib)*V(Wide,Wide,1));
        V W=Rib+Q1*((W0+V(P.J[J],S*P.J[J+1],P.J[J+2])-Rest::Rib)*V(FMath::Lerp(1.,G,.5),FMath::Lerp(1.,G,.7),1));
        const V D=(W-Joint).GetSafeNormal();const double Out0=FMath::Clamp(V::DotProduct(D,Q1.X),0.,1.);
        const V Pole=Spin(Q1*(V(-.7,S*.6,-.2)+V(.35,-S*.1,-1.4)*Out0),D,S*P.J[J+3]);
        const FJoin E=Bend(Joint,W,L1,L2,Pole);
        const V U0=(E0-S0).GetSafeNormal(),D0=(W0-E0).GetSafeNormal(),Side0=(E0-(S0+(W0-S0).GetSafeNormal()*V::DotProduct(E0-S0,(W0-S0).GetSafeNormal()))).GetSafeNormal();
        const FTri QU=Aim(U0,Side0,E.At-Joint,E.Side),QF=Aim(D0,Side0,W-E.At,E.Side);
        const FTri QP=Mid(QF,Q1,FMath::Clamp(double(P.J[J+7]),0.,1.))*Tilt(-P.J[J+4])*Tilt(0,0,-S*P.J[J+6])*Tilt(0,-S*P.J[J+5]);
        Rigid(B[Bone],Mid(Q1,QU),Joint,S0,V(Thick));
        Limb(B[Bone+1],QU,Joint,S0,U0,1,Thick);Rigid(B[Bone+2],Mid(QU,QF),E.At,E0,V(Thick));Limb(B[Bone+3],QF,E.At,E0,D0,1,Thick);
        Rigid(B[Bone+4],QP,W,W0,V(FMath::Lerp(1.,Thick,.6)));
        const V Inside=W+QP*(V(4.6,S*28.4,57.2)-W0);
        const FTri QT=Mid(Even,QP*Tilt(90),FMath::Clamp(double(P.J[T+3]),0.,1.))*Tilt(P.J[T],S*P.J[T+2],S*P.J[T+1]);
        Rigid(B[I?HoldR:HoldL],QT,Inside,V::ZeroVector,V(1/FMath::Max(.5,L.Tall)*FMath::Lerp(1.,L.Tall,.4)));
    }
    if(L.Only!=EHold::None)Rigid(B[HoldR],Tilt(P[ThingRPitch],P[ThingRYaw],P[ThingRRoll]),V::ZeroVector,V::ZeroVector,V(1));
    // Into the world.
    const double Flat=1+P[Squash]*.10,High=1-P[Squash]*.16;
    const FQuat QR=Root.GetRotation();const V Size=Root.GetScale3D();
    const V RX=QR.RotateVector(V(Size.X*Flat,0,0)),RY=QR.RotateVector(V(0,Size.Y*Flat,0)),RZ=QR.RotateVector(V(0,0,Size.Z*High)),RT=Root.GetTranslation();
    const FVector4f R0(float(RX.X),float(RY.X),float(RZ.X),float(RT.X)),R1(float(RX.Y),float(RY.Y),float(RZ.Y),float(RT.Y)),R2(float(RX.Z),float(RY.Z),float(RZ.Z),float(RT.Z));
    for(int I=0;I<BoneCount;++I)
    {
        const FBone M=B[I];
        auto Row=[&](const FVector4f& R){FVector4f Q=M.Row[0]*R.X+M.Row[1]*R.Y+M.Row[2]*R.Z;Q.W+=R.W;return Q;};
        B[I].Row[0]=Row(R0);B[I].Row[1]=Row(R1);B[I].Row[2]=Row(R2);
    }
}

void DrawCharacter(Clay::Batch& B,const FLook& Look,const FPose& Pose,const FTransform& At,int Lod)
{
    FSkeleton S;Solve(S,Look,Pose,FTransform(At.GetRotation(),At.GetTranslation(),At.GetScale3D()*double(Look.Tall)));
    FVector3f Paint[SlotCount];Paint[0]=FVector3f(1);
    for(int I=1;I<SlotCount;++I){const FLinearColor K=Clay::RGB(Look.Ink[I]);Paint[I]=FVector3f(K.R,K.G,K.B);}
    FParts Parts;PartsOf(Look,Pose,Parts);
    for(uint16 Id:Parts)
    {
        const auto& M=PartMesh(Id,Lod);const int Base=B.Pos.Num();
        B.Pos.Reserve(Base+M.Points.Num());B.Nrm.Reserve(Base+M.Points.Num());B.UV.Reserve(Base+M.Points.Num());B.Col.Reserve(Base+M.Points.Num());
        for(const auto& Q:M.Points)
        {
            const float WD=1.f-Q.Rig.WA-Q.Rig.WB;
            const FVector3f A=Move(S.B[Q.Rig.A],Q.At)*Q.Rig.WA+Move(S.B[Q.Rig.B],Q.At)*Q.Rig.WB+Move(S.B[Q.Rig.D],Q.At)*WD;
            const FVector3f N=Turn(S.B[Q.Rig.A],Q.Out)*Q.Rig.WA+Turn(S.B[Q.Rig.B],Q.Out)*Q.Rig.WB+Turn(S.B[Q.Rig.D],Q.Out)*WD;
            B.Pos.Add(B.Frame.TransformPosition(V(A)));B.Nrm.Add(B.Frame.TransformVectorNoScale(V(N.GetSafeNormal(1e-12f,FVector3f::UpVector))));
            const FVector3f K=Q.Ink*Paint[Q.Slot];
            FColor C0=FLinearColor(FMath::Min(1.f,K.X),FMath::Min(1.f,K.Y),FMath::Min(1.f,K.Z)).ToFColor(false);C0.A=uint8(FMath::Clamp(Q.Open*255.f,0.f,255.f));
            B.Col.Add(C0);B.UV.Add(P(Q.Surf,Q.Sway));
        }
        B.Ind.Reserve(B.Ind.Num()+M.Faces.Num());
        for(int I=0;I<M.Faces.Num();I+=3)B.TriangleIndex(Base+M.Faces[I],Base+M.Faces[I+1],Base+M.Faces[I+2]);
    }
}

// ---------------------------------------------------------------- walking
FStride StrideAt(double Speed,double Leg)
{
    // Short legs take shorter, quicker steps.
    const double K=FMath::Max(.4,Leg),U=FMath::Max(1.,Speed/K);
    FStride R;R.Rate=FMath::Min(3.3,.92+U/318.)/FMath::Sqrt(K);R.Length=FMath::Max(24.,Speed)/R.Rate;return R;
}
static double Ease(double T){return FMath::SmoothStep(0.,1.,T);}
static void Reach(FPose& Q,int S,const V& To,double Elbow=0) // wrist to a point given on the resting figure
{
    const int J=S<0?HandLX:HandRX;const V D=To-Rest::Wrist(S);
    Q.J[J]=float(D.X);Q.J[J+1]=float(S*D.Y);Q.J[J+2]=float(D.Z);Q.J[J+3]=float(Elbow);
}
static void Palm(FPose& Q,int S,double Pitch,double Roll=0,double Yaw=0,double Grip=0){const int J=S<0?PalmLPitch:PalmRPitch;Q.J[J]=float(Pitch);Q.J[J+1]=float(Roll);Q.J[J+2]=float(Yaw);Q.J[J+3]=float(Grip);}
static void Hold(FPose& Q,int S,EHold What,double Pitch=0,double Roll=0,double Yaw=0,double Follow=0)
{
    (S<0?Q.Left:Q.Right)=What;const int J=S<0?ThingLPitch:ThingRPitch;Q.J[J]=float(Pitch);Q.J[J+1]=float(Roll);Q.J[J+2]=float(Yaw);Q.J[J+3]=float(Follow);
}
static void Feet(FPose& Q,int S,double X,double Y=0,double Z=0,double Pitch=0,double Yaw=0){const int J=S<0?FootLX:FootRX;Q.J[J]=float(X);Q.J[J+1]=float(Y);Q.J[J+2]=float(Z);Q.J[J+3]=float(Pitch);Q.J[J+4]=float(Yaw);}
// A hanging arm swung forwards by Swing degrees with the elbow bent by Bent.
static void Swing(FPose& Q,int S,double Angle,double Bent,double Out=0)
{
    const double A=FMath::DegreesToRadians(Angle),F=FMath::DegreesToRadians(Angle+Bent);
    const V D=Rest::Shoulder(S)+V(FMath::Sin(A)*22.3,S*(6.6+Out*.5),-FMath::Cos(A)*21.6)+V(FMath::Sin(F)*20.6,S*(3.4+Out*.5-Bent*.07),-FMath::Cos(F)*20.4);
    Reach(Q,S,D,Bent*.12);
}
FPose Walk(double Phase,double Speed,double Bounce,double Bank)
{
    FPose Q;
    // Legs leave the ground early, everybody on this island is brisk. Arms and body only hurry when it is really fast.
    const double Run=FMath::SmoothStep(170.,470.,Speed),Haste=FMath::SmoothStep(300.,800.,Speed),Go=FMath::SmoothStep(6.,60.,Speed);
    const FStride G=StrideAt(Speed);
    // On the ground a foot travels back exactly as fast as the body goes forwards, so it never slides.
    const double Contact=FMath::Min(FMath::Lerp(62.,66.,Run),G.Length*FMath::Lerp(.6,.44,Run)),Share=Contact/G.Length;
    const double Lift=(FMath::Lerp(8.,14.,Run)+Haste*8)*Go;
    for(int S:{-1,1})
    {
        const double T=FMath::Frac(Phase+(S<0?0.:.5));
        double X,Z,Pitch;
        if(T<Share)
        {
            const double K=T/Share;X=Contact*(.46-K);
            const double Off=FMath::SmoothStep(.55,1.,K),On=1-FMath::SmoothStep(0.,.22,K);
            Pitch=FMath::Lerp(34.,48.,Run)*Off-FMath::Lerp(18.,8.,Run)*On;
            // Heel up means the ankle rolls over the ball of the foot.
            const double R=FMath::DegreesToRadians(FMath::Max(0.,Pitch));Z=11.5*FMath::Sin(R)+FMath::Max(0.,-Pitch)*.08;X+=11.5*(1-FMath::Cos(R))*.6;
        }
        else
        {
            const double K=(T-Share)/(1-Share),E=FMath::Lerp(K,Ease(K),.55);
            const double Back=-Contact*.54+4,Front=Contact*.46;
            X=FMath::Lerp(Back,Front,E);Z=Lift*FMath::Sin(PI*FMath::Pow(K,.78))+FMath::Lerp(9.,1.4,K);
            Pitch=FMath::Lerp(FMath::Lerp(34.,48.,Run),FMath::Lerp(-18.,-8.,Run),FMath::SmoothStep(.1,.95,K))+(Run*12+Haste*12)*FMath::Sin(PI*FMath::Min(1.,K*1.5));
        }
        Feet(Q,S,X*Go,-FMath::Lerp(3.4,5.4,Run)*Go,Z*Go,Pitch*Go,3);
    }
    const double A=2*PI*Phase,Two=FMath::Cos(2*(A-2*PI*Share*.5)); // Two: +1 while a leg is straight under the body
    Q[HipZ]=float(Go*(FMath::Lerp(-2.6,-6.2,Run)+Two*FMath::Lerp(1.4,-3.1-Bounce*2.4,Run)+Bounce*Run*2.4));
    const double Lean=(2.5+Run*2.2+Haste*6)*Go,Sway=FMath::Sin(A+2*PI*(.25-Share*.5));
    Q[HipPitch]=float(Lean*.55);Q[RibPitch]=float(Lean*.45);Q[HeadPitch]=float(-Lean*.82-Two*1.4*Go);
    Q[HipY]=float(-Sway*FMath::Lerp(1.9,.9,Run)*Go);Q[HipRoll]=float(Sway*FMath::Lerp(3.2,2.2,Run)*Go+Bank*.4);Q[RibRoll]=float(-Sway*FMath::Lerp(3.6,2.4,Run)*Go+Bank*.35);
    const double Twist=FMath::Cos(A-.35)*Go;
    Q[HipYaw]=float(-Twist*FMath::Lerp(5.,7.5,Run));Q[RibYaw]=float(Twist*(8.5+Run*2+Haste*5));Q[HeadYaw]=float(-Twist*(3.5+Run*1.1+Haste*2.6)+Bank*.8);
    Q[HeadRoll]=float(Bank*-.2);
    for(int S:{-1,1})
    {
        const double W=-S*FMath::Cos(A-.25);
        Swing(Q,S,(W*(19+Run*9+Haste*9)+2-Haste*6)*Go,(12+Run*20+Haste*42+FMath::Max(0.,W)*(10+Run*4))*Go+5,1.2+Run*1.2+Haste*1.4+Bounce*2);
    }
    Q[HairPitch]=float((-8-10*Run-Two*7)*Go);Q[HairRoll]=float(-Sway*9*Go);
    Q[Mirth]=.6f;
    return Q;
}

// ---------------------------------------------------------------- standing, sitting, working
bool Seated(EAct A){return A>=EAct::Sit&&A<=EAct::Lounge;}
void Perch(FPose& Q,const FLook& L,double High,EAct What)
{
    const double Hip=High/FMath::Max(.3f,L.Tall)+8.5,Before=70+Q[HipZ];
    Q[HipZ]=float(Hip-(8+62*L.Legs));
    if(What==EAct::Nap){const double Up=High/FMath::Max(.3f,L.Tall);Q[HipZ]=float(Up+10.5*L.Girth-(8+62*L.Legs));Q[FootLZ]=Q[FootRZ]=float(Up);}
    else if(What==EAct::Lounge){const double Up=High/L.Tall+5-8;Q[FootLZ]=float(Up);Q[FootRZ]=float(FMath::Max(Up,Up+Q[FootRZ]-22));}
    else
    {
        // Short legs dangle.
        const double Hang=Hip-30.6*L.Legs-10;if(Hang>0)for(int J:{FootLX,FootRX}){Q.J[J+2]=float(Hang);Q.J[J+3]=14;Q.J[J]-=3;}
        const double Low=FMath::Clamp((44-High)/L.Tall,0.,24.);if(Low>0)for(int J:{FootLX,FootRX})Q.J[J]+=float(Low*.45);
    }
    // Hands were placed for a seat 44 high. What lies on the table stays there.
    (void)Before;
}
FPose Still(int Who)
{
    FPose Q;
    if(Who<0)
    {
        // Weight on one leg, a hand on the hip: this is my island.
        Q[Mirth]=1;Q[HipZ]=-1.4f;Q[HipY]=2.8f;Q[HipRoll]=-3.4f;Q[RibRoll]=3.8f;Q[RibPitch]=-2.5f;Q[HeadYaw]=-10;Q[HeadRoll]=-3;Q[HeadPitch]=-1;
        Feet(Q,-1,4,3,0,0,14);Feet(Q,1,0,2,0,0,10);
        Swing(Q,-1,7,24,2.6);Palm(Q,-1,10,8);Reach(Q,1,V(1.5,26.5,79.5),52);Palm(Q,1,-20,-40,-30);
        return Q;
    }
    struct FMien {float Mirth,Talk,Brow,Shut,Happy,Roll,Nod;};
    static const FMien Known[NamedFaces]={{1,0,.3f,0,0,3,0},{.35f,0,-.1f,.1f,0,0,-1},{.5f,0,.6f,0,0,-3,2},{.05f,0,-.6f,0,0,2,-2},{1,.3f,.4f,0,1,-5,0},{1,.65f,.7f,0,0,5,-3},{1,0,1,0,0,8,-2},{1,.6f,.4f,0,1,-4,-3}},
        Moods[]={{.6f,0,0,0,0,-3,0},{1,0,.3f,0,0,4,0},{.35f,0,-.1f,0,0,0,1},{1,.55f,.4f,0,0,-2,-2},{.8f,0,.6f,0,0,5,0},{1,.2f,.2f,0,1,-4,0},{.25f,0,.1f,.12f,0,2,2},{.9f,.3f,.5f,0,0,1,-1}};
    FMien M=Who<NamedFaces?Known[Who]:Moods[(Who*5+Who/8)%8];
    switch(Who)
    {
    case StudentSong:M={.8f,.3f,.9f,0,0,4,0};break;case ShyGuest:M={.3f,0,1,0,0,-3,4};break;case BuyerChen:M={.5f,0,.1f,0,0,0,0};break;
    case BossQiao:M={1,0,.2f,.34f,0,-5,-8};break;case CoffeeGao:M={1,.5f,.4f,0,0,4,-2};break;case AgentKen:M={.05f,0,.1f,0,0,0,-3};break;
    case OfficeMeng:M={.15f,0,.5f,.3f,0,-5,3};break;case InspectorZheng:M={.45f,0,-.2f,0,0,0,1};break;case SupplierDu:M={.1f,0,-.4f,.1f,0,3,-2};break;
    case ProducerXu:M={.7f,.5f,.4f,0,0,3,-3};break;case OldFan:M={1,.75f,.5f,0,1,-4,-4};break;
    default:break;
    }
    Q[Mirth]=M.Mirth;Q[Talking]=M.Talk;Q[BrowUp]=M.Brow;Q[EyesClosed]=M.Shut;Q[EyesHappy]=M.Happy;Q[HeadRoll]=M.Roll;Q[HeadPitch]=M.Nod;Q[HeadYaw]=-9;Q[RibRoll]=M.Roll*-.3f;
    return Q;
}
FPose Act(EAct What,double Time,int Seed)
{
    FPose Q;
    const double Off=Clay::Noise(Seed,1,41)*40,T=Time+Off,Rate=.9+Clay::Noise(Seed,2,41)*.2;
    auto Wave=[&](double Hz,double Shift=0){return FMath::Sin(2*PI*(T*Hz*Rate+Shift));};
    // A slow random walk between held values: now and then somebody looks somewhere else.
    auto Hop=[&](double Every,int Salt){const double X=T/Every;const int I=FMath::FloorToInt(X);const double K=FMath::SmoothStep(0.,.14,X-I);return FMath::Lerp(Clay::Noise(I-1,Seed,Salt),Clay::Noise(I,Seed,Salt),K)*2-1;};
    // Up, hold, down inside one round of Every seconds.
    auto Beat=[&](double Every,double From,double To,double Soft=.12){const double X=FMath::Frac(T/Every);return FMath::SmoothStep(From,From+Soft,X)*(1-FMath::SmoothStep(To-Soft,To,X));};
    const double Breath=Wave(.24);
    // Standing at ease: weight on one leg, changing over now and then.
    const double Shift=Hop(5.5,7),Lazy=FMath::Clamp(Shift*2.2,-1.,1.);
    Q[HipZ]=float(-1.6+Breath*.25);Q[HipY]=float(Lazy*3.2);Q[HipRoll]=float(-Lazy*3.4);Q[RibRoll]=float(Lazy*3.8);Q[RibPitch]=float(-1-Breath*.9);Q[HeadPitch]=float(1+Breath*.5);
    Feet(Q,-1,Lazy>0?3.4*Lazy:0,1.5,0,0,7);Feet(Q,1,Lazy<0?-3.4*Lazy:0,1.5,0,0,7);
    for(int S:{-1,1}){Swing(Q,S,2+Breath*1.2+S*Lazy*2.4,21+Hop(7,20+S)*8,1.2+Breath*.4);Palm(Q,S,10,8);}
    Q[HeadYaw]=float(Hop(3.7,11)*13);Q[HeadRoll]=float(Hop(6.1,12)*3);Q[GazeY]=float(Hop(1.9,13)*.7);Q[GazeZ]=float(Hop(2.7,14)*.4);
    Q[EyesClosed]=float(Beat(3.4+Clay::Noise(Seed,5,41)*1.6,0,.075,.03));
    Q[Mirth]=float(.58+Hop(8,15)*.3);
    auto Bob=[&](double Hz,double Amount){Q[HipZ]+=float(Wave(Hz)*Amount);};
    auto Say=[&](double Much){const double R=.5+.5*Hop(1.3,30);Q[Talking]=float(FMath::Max(0.,Wave(3.1)*.55+Wave(4.7,.3)*.45)*Much*(R>.3?1:.1));};
    auto SitDown=[&](double Seat)
    {
        // Seat height above the floor, feet flat in front.
        Q[HipZ]=float(Seat-61+Breath*.2);Q[HipX]=-7;Q[HipY]=0;Q[HipRoll]=0;Q[HipPitch]=-4;Q[RibPitch]=float(5-Breath*.8);Q[RibRoll]=float(Hop(6,16)*2);
        Feet(Q,-1,25+Hop(9,17)*4,1.2,0,0,9);Feet(Q,1,25-Hop(9,18)*5,1.2,0,0,9);Q[KneesOut]=7;
        for(int S:{-1,1}){Reach(Q,S,V(19,S*15,81.5),8);Palm(Q,S,62,20,0,1);}
    };
    switch(What)
    {
    case EAct::Idle:break;
    case EAct::LookAround:
        Q[HeadYaw]=float(Hop(2.1,11)*52);Q[RibYaw]=float(Hop(2.1,11)*14);Q[HeadPitch]=float(Hop(2.6,19)*9-4);Q[BrowUp]=.6f;
        break;
    case EAct::Phone:
        Reach(Q,1,V(18.5,11.5,97+Breath*.4),6);Palm(Q,1,128,12,-6,1);Hold(Q,1,EHold::Phone,32,0,18);
        if(Seed%3){Reach(Q,-1,V(19.5,-1.5,98+FMath::Max(0.,Wave(2.3))*1.6),4);Palm(Q,-1,112,58,0,1);}
        Q[HeadPitch]=float(25+Breath);Q[HeadYaw]=float(5+Hop(6,11)*3);Q[GazeZ]=-1;Q[GazeY]=0;Q[RibPitch]=4;
        if(Hop(5.2,21)>.45){Q[Mirth]=1;Q[EyesHappy]=1;}
        break;
    case EAct::Wait:
        Q[HeadYaw]=float(Hop(3.1,11)*24);Q[HeadRoll]=float(Hop(4,12)*7);Q[Mirth]=.15f;
        if(Seed%2){for(int S:{-1,1}){Reach(Q,S,V(17-S*2,-S*3.4,91+S*2.6),30);Palm(Q,S,52,64,0,1);}Q[RibPitch]=-3;} // arms folded
        else {Reach(Q,-1,V(1.5,-26,79),52);Palm(Q,-1,-20,-40,-30);}                                               // hand on the hip
        break;
    case EAct::Impatient:
    {
        for(int S:{-1,1}){Reach(Q,S,V(17-S*2,-S*3.4,91+S*2.6),30);Palm(Q,S,52,64,0,1);}
        const double Tap=FMath::Max(0.,Wave(2.1));Feet(Q,1,5,2,Tap*1.2,-Tap*22,16);Q[HipY]=-3;Q[HipRoll]=3;
        // Leans out to see past the person in front, then sighs.
        const double Peek=Beat(5.6,.1,.5);Q[RibRoll]=float(Q[RibRoll]+Peek*13);Q[HipY]+=float(Peek*3);Q[HeadRoll]=float(-Peek*8);Q[HeadYaw]=float(Peek*8+Hop(4,11)*8);
        const double Sigh=Beat(5.6,.62,.92);Q[RibPitch]=float(-2-Sigh*5+Beat(5.6,.78,1,.1)*9);Q[HeadPitch]=float(4+Beat(5.6,.78,1,.1)*9);Q[Talking]=float(Sigh*.35);
        Q[Mirth]=-.75f;Q[BrowUp]=-.9f;
        break;
    }
    case EAct::Chat:
    {
        Say(1);Q[HeadYaw]=float(Hop(1.7,11)*9);Q[HeadRoll]=float(Hop(1.3,12)*7);Q[HeadPitch]=float(Wave(.8)*3);Q[BrowUp]=float(Hop(1.1,22));Q[Mirth]=.8f;
        const int S=Hop(3.3,23)>0?1:-1;const double K=.5+.5*Hop(1.05,24),L=.5+.5*Hop(.9,25);
        Reach(Q,S,V(20+K*5,S*(16+L*10),90+K*16),16);Palm(Q,S,86,-62+L*30,L*20,1);
        Reach(Q,-S,V(14,-S*(17+K*3),82+L*5),12);Palm(Q,-S,70,-20,0,.8);
        Q[RibYaw]=float(S*(K-.4)*9);
        break;
    }
    case EAct::Listen:
        Q[HeadPitch]=float(2+FMath::Max(0.,Wave(.55))*8*(Hop(2.4,26)>-.2));Q[HeadRoll]=float(6+Hop(3,12)*4);Q[HeadYaw]=float(Hop(4.4,11)*5);Q[Mirth]=.7f;Q[BrowUp]=float(.4+Hop(1.9,22)*.5);
        Reach(Q,-1,V(16.5,-7,84),14);Palm(Q,-1,60,55,0,1);Reach(Q,1,V(17.5,4,85.5),14);Palm(Q,1,60,55,0,1);
        break;
    case EAct::Laugh:
    {
        const double H=FMath::Abs(Wave(2.6));Q[EyesHappy]=1;Q[Talking]=float(.75+H*.35);Q[HeadPitch]=float(-13+H*5);Q[RibPitch]=float(-6+H*4);Q[HipZ]-=float(H*1.6);
        Reach(Q,-1,V(16,-9,86),16);Palm(Q,-1,60,55,0,1);Reach(Q,1,V(15,18,93+H*2),24);Palm(Q,1,80,30,0,1);
        break;
    }
    case EAct::Wave:
    {
        const double W=Wave(2.2);Reach(Q,1,V(7,41+W*6.5,131-FMath::Abs(W)*1.5),34);Palm(Q,1,178,-90,W*20,1);
        Q[HeadRoll]=float(5+W*2);Q[Mirth]=1;Q[Talking]=float(.45+.25*Wave(1.1));Q[EyesHappy]=Hop(1.8,21)>.1?1.f:0.f;Q[HeadYaw]=float(Hop(3,11)*4);Q[HipZ]+=float(FMath::Abs(W)*1.1);Q[RibRoll]=-4;Q[GazeY]=Q[GazeZ]=0;
        break;
    }
    case EAct::Point:
        Reach(Q,1,V(40,27,109+Wave(.7)),0);Palm(Q,1,90,0,0,1);Q[RibYaw]=8;Q[HeadYaw]=float(Hop(2.4,11)*14+6);Q[Mirth]=.9f;Say(.8);Q[BrowUp]=.8f;
        break;
    case EAct::Photo:
    {
        const double Aim0=Beat(4.6,.08,.86),Snap=Beat(4.6,.52,.62,.03);
        for(int S:{-1,1}){Reach(Q,S,FMath::Lerp(V(20,S*8,98),V(23.5,S*9.5,134),Aim0),24);Palm(Q,S,150,0,-10,1);}
        Hold(Q,1,EHold::Camera,FMath::Lerp(30.,0.,Aim0));Q[HeadPitch]=float(FMath::Lerp(20.,3.,Aim0));Q[HeadYaw]=0;Q[HeadRoll]=0;Q[GazeY]=Q[GazeZ]=0;Q[EyesClosed]=float(FMath::Max(Q[EyesClosed],Aim0*.55f));
        Q[HipZ]-=float(Aim0*4);Feet(Q,-1,7,3,0,0,14);Feet(Q,1,-6,3,0,0,14);Q[RibPitch]=float(3*Aim0+Snap*2);Q[KneesOut]=float(Aim0*9);
        break;
    }
    case EAct::Snap:
        // Down on the heels, the phone right in front of the flowers.
        Q[HipZ]=float(-34+Breath*.3);Q[HipX]=-8;Q[HipY]=0;Q[HipRoll]=0;Q[HipPitch]=13;Q[RibPitch]=float(11+Wave(.19)*3);Q[RibRoll]=float(Wave(.13)*5);Q[KneesOut]=15;Feet(Q,-1,9,3,0,0,16);Feet(Q,1,-8,3,5.4,36,12);
        for(int S:{-1,1}){Reach(Q,S,V(26,S*9.5,127+Wave(.17)*2.4),26);Palm(Q,S,150,0,-10,1);}
        Hold(Q,1,EHold::Camera,4);Q[HeadPitch]=float(1+Wave(.19)*3);Q[HeadYaw]=0;Q[HeadRoll]=float(Wave(.11)*6);Q[GazeY]=Q[GazeZ]=0;Q[Mirth]=.8f;
        break;
    case EAct::Selfie:
    {
        const double P0=.5+.5*Hop(2.6,27);
        Reach(Q,1,V(36,22,133+Wave(.4)),0);Palm(Q,1,120,-20,0,1);Hold(Q,1,EHold::Phone,-24,0,-14+180);
        Q[HeadRoll]=float(-9+P0*16);Q[HeadPitch]=-7;Q[HeadYaw]=float(12-P0*6);Q[RibRoll]=float(5-P0*8);Q[GazeY]=.6f;Q[GazeZ]=.5f;Q[Mirth]=1;Q[Talking]=P0>.6?.55f:0.f;Q[EyesHappy]=P0<.3?1.f:0.f;
        Reach(Q,-1,V(22,-15,130),34);Palm(Q,-1,172,-80,0,1);Q[HipY]=-3;Q[HipRoll]=4; // two fingers up, or close to it
        break;
    }
    case EAct::Sip:
    {
        const double K=Beat(5.2,.30,.74,.13);
        Reach(Q,1,FMath::Lerp(V(20,20,91),V(24.5,11,121.5),K),FMath::Lerp(4.,30.,K));Palm(Q,1,88,18,0,1);Hold(Q,1,EHold::Tea,FMath::Lerp(4.,-17.,K),0,0);
        Q[HeadPitch]=float(FMath::Lerp(2.,9.,K));Q[HeadYaw]=float(Q[HeadYaw]*(1-K)+K*6);Q[Mirth]=float(FMath::Lerp(.7,.05,K));Q[EyesClosed]=float(FMath::Max(double(Q[EyesClosed]),FMath::SmoothStep(.45,.5,FMath::Frac(T/5.2))*(1-FMath::SmoothStep(.66,.70,FMath::Frac(T/5.2)))*.9));
        break;
    }
    case EAct::Eat:
    {
        const double K=Beat(3.1,.22,.56,.11),Chew=FMath::Frac(T/3.1)>.5?FMath::Abs(Wave(2.4)):0;
        Reach(Q,1,FMath::Lerp(V(21,18,94),V(25,10,124.5),K),FMath::Lerp(6.,30.,K));Palm(Q,1,96,16,0,1);Hold(Q,1,EHold::IceCream,FMath::Lerp(5.,-12.,K));
        Q[HeadPitch]=float(FMath::Lerp(2.,10.,K));Q[Talking]=float(K*.7+Chew*.16);Q[Mirth]=.9f;Q[EyesHappy]=FMath::Frac(T/3.1)>.55&&Hop(6.2,21)>0?1.f:0.f;
        break;
    }
    case EAct::Sit:SitDown(44);Q[HeadYaw]=float(Hop(3.6,11)*30);break;
    case EAct::SitPhone:
        SitDown(44);Reach(Q,1,V(20,9,95),4);Palm(Q,1,126,12,0,1);Hold(Q,1,EHold::Phone,36,0,14);Reach(Q,-1,V(20.5,-3,96+FMath::Max(0.,Wave(2.3))*1.5),4);Palm(Q,-1,112,58,0,1);
        Q[HeadPitch]=26;Q[HeadYaw]=3;Q[RibPitch]=11;Q[GazeZ]=-1;Q[GazeY]=0;
        break;
    case EAct::SitSip:
    {
        SitDown(44);const double K=Beat(6.4,.30,.66,.12);
        Reach(Q,1,FMath::Lerp(V(26,16,88),V(24.5,11,121.5),K),FMath::Lerp(4.,30.,K));Palm(Q,1,88,18,0,1);Hold(Q,1,Seed%2?EHold::Coffee:EHold::Tea,FMath::Lerp(0.,-16.,K));
        Q[HeadPitch]=float(FMath::Lerp(1.,8.,K));Q[HeadYaw]=float(Hop(3.6,11)*24*(1-K));Q[Mirth]=.6f;
        break;
    }
    case EAct::SitEat:
    {
        SitDown(44);const double K=Beat(2.9,.2,.5,.12);
        Reach(Q,1,FMath::Lerp(V(30,11,88),V(25.5,9,124),K),FMath::Lerp(16.,34.,K));Palm(Q,1,FMath::Lerp(78.,118.,K),30,0,1);Reach(Q,-1,V(26,-14,86),10);Palm(Q,-1,82,40,0,1);
        Q[HeadPitch]=float(FMath::Lerp(17.,9.,K));Q[RibPitch]=float(12-K*3);Q[Talking]=float(K*.6+(FMath::Frac(T/2.9)>.5?FMath::Abs(Wave(2.4))*.15:0));Q[HeadYaw]=float(Hop(4.6,11)*10);Q[Mirth]=.8f;
        break;
    }
    case EAct::SitChat:
    {
        SitDown(44);Say(1);Q[Mirth]=.9f;Q[HeadRoll]=float(Hop(1.4,12)*7);Q[HeadYaw]=float(Hop(2.6,11)*24);Q[BrowUp]=float(Hop(1.1,22));Q[RibPitch]=float(4+Hop(2.7,28)*5);
        const int S=Hop(3.1,23)>0?1:-1;const double K=.5+.5*Hop(1.05,24);Reach(Q,S,V(25+K*5,S*(17+K*5),92+K*15),16);Palm(Q,S,92,-50+K*20,10,1);
        if(Hop(4.4,29)>.55){Q[EyesHappy]=1;Q[Talking]=.8f;Q[HeadPitch]=-8;}
        break;
    }
    case EAct::SitLaptop:
        SitDown(44);Q[RibPitch]=8;Q[HeadPitch]=15;Q[HeadYaw]=float(Hop(7,11)*5);Q[GazeZ]=-.5f;Q[Mirth]=.2f;
        for(int S:{-1,1}){Reach(Q,S,V(30,S*8.4,85.4+FMath::Max(0.,Wave(3.1,S*.25))*1.4),10);Palm(Q,S,84,58,0,1);}
        break;
    case EAct::SitWrite:
        // Notes on the lap. Looks up to listen, then writes on.
        SitDown(44);Q[RibPitch]=13;Q[HeadPitch]=float(21-FMath::Max(0.,Hop(4.7,22))*24);Q[HeadYaw]=float(Hop(4.7,11)*14);Q[GazeZ]=-.8f;Q[Mirth]=.25f;
        Reach(Q,-1,V(23,-1,87),10);Palm(Q,-1,64,50,0,1);Hold(Q,-1,EHold::Book,66);
        Reach(Q,1,V(28+Wave(1.9)*1.2,7+Wave(.7)*3,92.5),18);Palm(Q,1,72,26,0,1);
        break;
    case EAct::Nap:
    {
        // Flat on the back along the bench, knees up, arms folded. The bench runs across the way the seat faces.
        const double E=Seed&1?-1:1,Deep=Wave(.17);
        Q[HipX]=0;Q[HipY]=float(20*E);Q[HipRoll]=0;Q[HipPitch]=-87;Q[HipYaw]=float(90*E);Q[RibPitch]=float(5-Deep*1.4);Q[RibRoll]=0;Q[RibYaw]=0;Q[HeadPitch]=33;Q[HeadYaw]=float(8+Hop(13,11)*10);Q[HeadRoll]=0;Q[KneesOut]=0;
        for(int S:{-1,1}){Feet(Q,S,-S*E*6,S*66*E-9,0,0,90*E*S);Reach(Q,S,V(17-S*2,-S*3.4,87+S*2.6),30);Palm(Q,S,52,64,0,1);}
        Q[EyesClosed]=1;Q[Mirth]=.35f;Q[Talking]=float(FMath::Max(0.,Deep)*.34);
        break;
    }
    case EAct::Lounge:
        Q[HipZ]=-34;Q[HipX]=-14;Q[HipY]=0;Q[HipRoll]=0;Q[HipPitch]=-52;Q[RibPitch]=float(2-Breath);Q[RibRoll]=0;Q[HeadPitch]=16;Q[HeadYaw]=float(Hop(6,11)*10);
        Feet(Q,-1,49,1,22,-46,8);Feet(Q,1,Hop(9,17)>.2?30:49,1,Hop(9,17)>.2?23:22,Hop(9,17)>.2?-8:-46,8);Q[KneesOut]=6;
        if(Seed%2)for(int S:{-1,1}){Reach(Q,S,V(-9,S*20,150),30);Palm(Q,S,170,70,0,1);}else for(int S:{-1,1}){Reach(Q,S,V(8,S*21,79),14);Palm(Q,S,40,30,0,1);}
        Q[EyesClosed]=float(Hop(11,21)>-.2?1:Q[EyesClosed]);Q[Mirth]=.7f;
        break;
    case EAct::Browse:
    {
        const double K=Beat(5,.25,.7,.12);Q[HeadPitch]=float(14+Hop(1.9,19)*9);Q[HeadYaw]=float(Hop(1.7,11)*26);Q[RibPitch]=7;
        Reach(Q,1,FMath::Lerp(V(9,27,71),V(37,15,99),K),12);Palm(Q,1,FMath::Lerp(10.,86.,K),24*K,0,float(K));Reach(Q,-1,V(11,-22,76),20);
        break;
    }
    case EAct::Read:
        Reach(Q,1,V(20,14,96),8);Palm(Q,1,104,10,0,1);Reach(Q,-1,V(20,-12,96),8);Palm(Q,-1,104,10,0,1);Hold(Q,1,EHold::Book,34);Q[HeadPitch]=24;Q[HeadYaw]=float(Wave(.12)*6);Q[GazeZ]=-1;
        break;
    case EAct::Admire:
    {
        // Hands behind the back, then down for a smell.
        const double K=Beat(6.6,.16,.74,.14);
        for(int S:{-1,1}){Reach(Q,S,V(-15,S*7,77),24);Palm(Q,S,-16,34,0);}
        Q[HipPitch]=float(4+K*25);Q[RibPitch]=float(3+K*17);Q[HeadPitch]=float(12-K*8);Q[HipX]=float(-K*10);Q[HipZ]-=float(K*3);Q[KneesOut]=float(K*5);Q[HipY]=0;Q[HipRoll]=0;Q[RibRoll]=0;
        Q[HeadYaw]=float(Hop(3.1,11)*20*(1-K));Q[GazeZ]=-.8f;Q[Mirth]=.9f;Q[EyesHappy]=K>.9&&Hop(6.6,21)>-.4?1.f:0.f;
        break;
    }
    case EAct::Stretch:
    {
        const double K=Beat(6,.05,.6,.16),L=Beat(6,.6,.98,.12);
        for(int S:{-1,1}){Reach(Q,S,FMath::Lerp(V(3,S*30,68),V(2,S*14,160),K),K*26);Palm(Q,S,170*K,40*K,0,float(K));}
        Q[RibPitch]=float(-10*K);Q[RibRoll]=float(Wave(.33)*14*K);Q[HeadPitch]=float(-8*K);Q[HipZ]+=float(K*1.5);Feet(Q,-1,0,4,K*2,K*14,8);Feet(Q,1,0,4,K*2,K*14,8);
        Q[RibYaw]=float(Wave(.7)*32*L);if(L>.01)for(int S:{-1,1})Reach(Q,S,V(S*Wave(.7)*16*L+4,S*FMath::Lerp(30.,37.,L),FMath::Lerp(68.,84.,L)),18*L);
        Q[EyesClosed]=float(FMath::Max(double(Q[EyesClosed]),K));Q[Talking]=float(K*.6);
        break;
    }
    case EAct::Dance:
    {
        // Square dance: step, touch, both arms out and round. Everybody on the same beat, so the seed stays out of it.
        const double B0=Time*1.05,S0=FMath::Sin(PI*B0),Q0=FMath::Abs(FMath::Sin(PI*B0));const int Set=FMath::FloorToInt(B0/8)%3;
        Q[HipY]=float(S0*8);Q[HipZ]=float(-3-Q0*3.4);Q[HipRoll]=float(-S0*6);Q[RibRoll]=float(S0*7);Q[HeadRoll]=float(S0*6);Q[HeadYaw]=float(S0*12);Q[Mirth]=1;Q[EyesClosed]=0;
        Feet(Q,-1,0,2+FMath::Max(0.,-S0)*9,FMath::Max(0.,S0)*7,0,10);Feet(Q,1,0,2+FMath::Max(0.,S0)*9,FMath::Max(0.,-S0)*7,0,10);
        for(int S:{-1,1})
        {
            if(Set==0)Reach(Q,S,V(14,S*(27+Q0*8),104+S0*S*18),26);
            else if(Set==1)Reach(Q,S,V(10+FMath::Cos(PI*B0*2)*9,S*24,140+FMath::Sin(PI*B0*2)*7),30);
            else Reach(Q,S,V(26,S*(6+Q0*17),104),24);
            Palm(Q,S,Set==1?170:100,Set==2?40:-30,0,1);
        }
        break;
    }
    case EAct::Fish:
        Reach(Q,1,V(22,14,83+Wave(.3)),8);Palm(Q,1,70,10,0,1);Hold(Q,1,EHold::Rod,56+Wave(.3)*2);Reach(Q,-1,V(25,-3,88),14);Palm(Q,-1,70,50,0,1);
        Q[HeadPitch]=9;Q[HeadYaw]=float(Hop(5.4,11)*8);Q[Mirth]=.2f;Feet(Q,-1,8,3,0,0,12);Feet(Q,1,-4,3,0,0,16);
        break;
    case EAct::Clap:case EAct::Cheer:
        if(What==EAct::Clap){const double K=FMath::Abs(Wave(1.9));for(int S:{-1,1}){Reach(Q,S,V(27,S*(3.4+K*10),101),22);Palm(Q,S,112,8,0,1);}}
        else {const double K=FMath::Abs(Wave(1.5));for(int S:{-1,1}){Reach(Q,S,V(6,S*(29+K*4),142+K*9),24);Palm(Q,S,176,-60,0,1);}Q[HipZ]+=float(K*4-3);Feet(Q,-1,0,3,K*4,K*22,8);Feet(Q,1,0,3,K*4,K*22,8);}
        Q[Mirth]=1;Q[EyesHappy]=1;Q[Talking]=float(.55+.3*Wave(1.1));Q[HeadPitch]=-4;
        break;
    case EAct::FanSelf:
    {
        const double W=Wave(2.4);Reach(Q,1,V(23,14+W*4.6,112),30);Palm(Q,1,120,20,0,1);Hold(Q,1,EHold::Fan,-14,W*10,150);
        Reach(Q,-1,V(2,-27,80),46);Q[HeadPitch]=-7;Q[HeadRoll]=float(5+Hop(3,12)*5);Q[Mirth]=-.3f;Q[Talking]=float(.25+.1*Breath);Q[BrowUp]=-.4f;
        break;
    }
    // ---- work ----
    case EAct::Serve:
    {
        // Takes it from behind, hands it over, smiles.
        const double K=Beat(4.4,.30,.72,.15);
        Reach(Q,1,FMath::Lerp(V(17,15,92),V(40,11,101),K),10);Palm(Q,1,88,20,0,1);Hold(Q,1,Seed%2?EHold::Coffee:EHold::Tea);
        Reach(Q,-1,FMath::Lerp(V(20,-10,88),V(28,-14,90),K),10);Palm(Q,-1,86,40,0,1);
        Q[RibPitch]=float(3+K*7);Q[RibYaw]=float(FMath::Lerp(-24.,0.,K));Q[HeadYaw]=float(FMath::Lerp(-10.,0.,K));Q[HeadPitch]=float(8-K*6);Q[Mirth]=1;Q[Talking]=float(K*FMath::Max(0.,Wave(2.6))*.7);Q[EyesHappy]=K>.95&&Seed%3?1.f:0.f;
        break;
    }
    case EAct::Shake: // bubble tea shaker over the shoulder
    {
        const double On=Beat(4.2,.06,.7,.1),W=Wave(4.2)*On;
        for(int S:{-1,1}){Reach(Q,S,FMath::Lerp(V(21,S*6,90),V(15+S*3,15+S*5,133+W*7),On),26*On);Palm(Q,S,FMath::Lerp(86.,150.,On),40,0,1);}
        Hold(Q,1,EHold::Tea,On*(20+W*18),On*24);Q[RibRoll]=float(On*7);Q[HipZ]-=float(On*FMath::Abs(W)*2.2);Q[HeadYaw]=float(-12*On);Q[Mirth]=.9f;
        break;
    }
    case EAct::Wok:
    {
        const double X=FMath::Frac(T/1.35),Toss=FMath::SmoothStep(.35,.52,X)*(1-FMath::SmoothStep(.55,.85,X)),Pull=FMath::SmoothStep(0.,.3,X)*(1-FMath::SmoothStep(.35,.5,X));
        Reach(Q,1,V(27+Toss*8-Pull*6,17,86+Toss*9),12);Palm(Q,1,80,10,0,1);Hold(Q,1,EHold::Wok,-Toss*28+Pull*8);
        Reach(Q,-1,V(33+Wave(.74)*4,-6+Wave(.74,.25)*5,95),24);Palm(Q,-1,88,40,0,1);Hold(Q,-1,EHold::Ladle,118,-20,-20);
        Q[RibPitch]=float(8-Toss*4);Q[HeadPitch]=17;Q[HeadYaw]=6;Q[HipZ]-=float(Pull*2);Q[Mirth]=.4f;Feet(Q,-1,8,3,0,0,10);Feet(Q,1,-6,3,0,0,14);
        break;
    }
    case EAct::Grill:
    {
        const double K=Beat(2.6,.2,.75,.12);
        Reach(Q,1,V(33,FMath::Lerp(18.,4.,K),86+K*3),16);Palm(Q,1,82,24+K*70,0,1);Hold(Q,1,EHold::Skewer,82,0,-60+K*30);
        const double W=Wave(3);Reach(Q,-1,V(28,-20+W*3,93),24);Palm(Q,-1,90,20,0,1);Hold(Q,-1,EHold::Fan,60,W*16,0);
        Q[RibPitch]=9;Q[HeadPitch]=18;Q[HeadYaw]=float(-6+Hop(5,11)*8);Q[Mirth]=.3f;Q[EyesClosed]=float(FMath::Max(double(Q[EyesClosed]),.35));
        break;
    }
    case EAct::Knead:
    {
        const double W=Wave(.9);for(int S:{-1,1}){Reach(Q,S,V(32+W*6,S*15,84.5),14);Palm(Q,S,84,60,0,1);}Hold(Q,1,EHold::Dough);
        Q[RibPitch]=float(13+W*4);Q[HeadPitch]=12;Q[HipZ]-=2;Q[HipPitch]=float(3+W*2);Q[Mirth]=.6f;Feet(Q,-1,8,3,0,0,8);Feet(Q,1,-8,3,0,0,14);
        break;
    }
    case EAct::Hammer:
    {
        const double X=FMath::Frac(T/1.15),Up=FMath::SmoothStep(0.,.45,X)*(1-FMath::SmoothStep(.5,.62,X)),Hit=FMath::SmoothStep(.6,.63,X)*(1-FMath::SmoothStep(.63,.9,X));
        Reach(Q,1,FMath::Lerp(V(35,14,83),V(12,29,125),Up),20);Palm(Q,1,FMath::Lerp(84.,130.,Up),0,0,1);Hold(Q,1,EHold::Hammer,FMath::Lerp(78.,-46.,Up)-Hit*7);
        Reach(Q,-1,V(33,-6,80),14);Palm(Q,-1,80,50,0,1);Q[RibPitch]=float(13-Up*11+Hit*2);Q[RibYaw]=float(Up*15);Q[HeadPitch]=float(15-Up*5);Q[HeadYaw]=float(-Up*9);Q[HipZ]-=float(3+Hit*1.5);Q[Mirth]=.1f;
        Feet(Q,-1,9,3,0,0,8);Feet(Q,1,-7,3,0,0,14);
        break;
    }
    case EAct::Drill:
        Reach(Q,1,V(33,13,100+Wave(9)*.5),12);Palm(Q,1,86,0,0,1);Hold(Q,1,EHold::Drill,Wave(9)*.8);Reach(Q,-1,V(34,2,98),18);Palm(Q,-1,88,60,0,1);Q[RibPitch]=8;Q[HeadPitch]=6;Q[EyesClosed]=float(FMath::Max(double(Q[EyesClosed]),.4));Q[Mirth]=0;
        break;
    case EAct::Water:
        Reach(Q,1,V(29,20+Wave(.35)*5,90),14);Palm(Q,1,72,0,0,1);Hold(Q,1,EHold::WaterCan,30+Wave(.7)*4,0,Wave(.35)*14);Reach(Q,-1,V(6,-27,78),34);Q[RibPitch]=9;Q[RibYaw]=float(Wave(.35)*10);Q[HeadPitch]=20;Q[Mirth]=.7f;
        break;
    case EAct::Hoe:
    {
        const double X=FMath::Frac(T/1.7),Up=FMath::SmoothStep(.05,.45,X)*(1-FMath::SmoothStep(.52,.68,X)),Drag=FMath::SmoothStep(.7,.95,X);
        Reach(Q,1,FMath::Lerp(V(31-Drag*7,9,80),V(23,13,112),Up),16);Palm(Q,1,78,0,0,1);Hold(Q,1,EHold::Hoe,FMath::Lerp(-42.,-86.,Up)+Drag*6);
        Reach(Q,-1,FMath::Lerp(V(22-Drag*6,-4,95),V(12,-4,118),Up),18);Palm(Q,-1,84,40,0,1);Q[RibPitch]=float(22-Up*20-Drag*4);Q[HipPitch]=float(9-Up*7);Q[HeadPitch]=float(4+Up*8);Q[HipZ]-=4;Feet(Q,-1,12,4,0,0,8);Feet(Q,1,-10,4,0,0,16);
        break;
    }
    case EAct::Sweep:
    {
        const double W=Wave(.62);Reach(Q,1,V(25,5+W*9,80),12);Palm(Q,1,74,20,0,1);Hold(Q,1,EHold::Broom,-24,-W*14);Reach(Q,-1,V(17,-3+W*3,101),18);Palm(Q,-1,86,44,0,1);
        Q[RibYaw]=float(W*13);Q[RibPitch]=10;Q[HeadPitch]=17;Q[HipY]=float(W*2.4);Q[Mirth]=.4f;
        break;
    }
    case EAct::Wipe: // a cloth goes round on the counter, then a look at the shine
    {
        const double K=Beat(6.5,.04,.80,.1),A=T*2*PI*.95*Rate;
        Reach(Q,1,FMath::Lerp(V(20,17,88),V(33+FMath::Sin(A)*5,6+FMath::Cos(A)*12,78),K),14);Palm(Q,1,84,24,0,1);Hold(Q,1,EHold::Rag);
        Reach(Q,-1,FMath::Lerp(V(5,-27,76),V(27,-20,82),K),16);Palm(Q,-1,FMath::Lerp(16.,84.,K),20,0,float(K));
        Q[RibPitch]=float(4+K*7);Q[RibYaw]=float(FMath::Cos(A)*K*5-K*5);Q[HipPitch]=float(K*2);Q[HeadPitch]=float(10+K*8);Q[Mirth]=.7f;
        break;
    }
    case EAct::Type: // behind a counter or a till
        for(int S:{-1,1}){Reach(Q,S,V(31,S*8,93+FMath::Max(0.,Wave(2.7,S*.25))*1.6),12);Palm(Q,S,84,56,0,1);}Q[HeadPitch]=float(11+Hop(2.8,19)*9);Q[HeadYaw]=float(Hop(2.8,11)*14);Q[RibPitch]=5;Q[Mirth]=.7f;
        break;
    case EAct::Teach:
        Say(1);Reach(Q,1,V(27,31+Wave(.4)*5,122+Wave(.55)*5),14);Palm(Q,1,150,-10,0,1);Reach(Q,-1,V(18,-12,92),8);Palm(Q,-1,104,10,0,1);Hold(Q,-1,EHold::Tablet,30,0,16);Q[HeadYaw]=float(Hop(1.8,11)*32);Q[BrowUp]=.6f;Q[Mirth]=.8f;
        break;
    case EAct::Check:
    {
        const double K=Beat(4.2,.1,.6,.1);Reach(Q,-1,V(20,-11,95),8);Palm(Q,-1,104,10,0,1);Hold(Q,-1,EHold::Clipboard,34,0,12);Reach(Q,1,V(23+Wave(2.6)*K*1.4,-2+Wave(1.7)*K*2.4,99),20);Palm(Q,1,104,46,0,1);
        Q[HeadPitch]=float(FMath::Lerp(-2.,23.,K));Q[HeadYaw]=float(FMath::Lerp(Hop(2.1,11)*34,-6.,K));Q[Mirth]=.2f;
        break;
    }
    case EAct::Guard:
        Q[HeadYaw]=float(Wave(.1)*40);Reach(Q,-1,V(0,-26,79),50);Reach(Q,1,V(23,13,148),40);Palm(Q,1,100,86,0,1);Q[RibPitch]=-3;Q[HeadPitch]=2;Q[EyesClosed]=float(FMath::Max(double(Q[EyesClosed]),.3));Feet(Q,-1,2,5,0,0,14);Feet(Q,1,-2,5,0,0,14); // shades the eyes
        break;
    case EAct::Carry:
        for(int S:{-1,1}){Reach(Q,S,V(22,S*13.4,88),16);Palm(Q,S,80,0,0,1);}Hold(Q,1,EHold::Box);Q[RibPitch]=-5;Q[HeadPitch]=2;Q[Mirth]=.4f;
        break;
    case EAct::Stack:
    {
        const double K=Beat(3.6,.2,.74,.2);for(int S:{-1,1}){Reach(Q,S,FMath::Lerp(V(25,S*13.4,70),V(28,S*13.4,109),K),14);Palm(Q,S,FMath::Lerp(64.,92.,K),0,0,1);}Hold(Q,1,EHold::Box);
        Q[RibPitch]=float(FMath::Lerp(24.,-3.,K));Q[HipPitch]=float(FMath::Lerp(14.,0.,K));Q[HipZ]-=float((1-K)*13);Q[KneesOut]=float((1-K)*15);Q[HeadPitch]=float(FMath::Lerp(-8.,-2.,K));Q[Mirth]=.2f;
        break;
    }
    case EAct::Nurse:
        Reach(Q,-1,V(20,-11,95),8);Palm(Q,-1,104,10,0,1);Hold(Q,-1,EHold::Tablet,34,0,14);Reach(Q,1,V(22,1+Wave(1.1)*3,99+Wave(.7)*3),20);Palm(Q,1,106,42,0,1);Q[HeadPitch]=17;Q[HeadYaw]=float(Hop(3,11)*12-4);Q[Mirth]=.8f;
        break;
    // ---- the band. Everybody on the same beat, so the seed stays out of it ----
    case EAct::Sing:
    {
        // A verse close to the microphone, then a long note with the other arm thrown out.
        const double S0=FMath::Sin(PI*Time*1.05),Q0=FMath::Abs(S0),X=FMath::Frac(Time/7.62),High=FMath::SmoothStep(.58,.66,X)*(1-FMath::SmoothStep(.90,.98,X));
        Q[HipY]=float(S0*5);Q[HipZ]=float(-2-Q0*2.6);Q[HipRoll]=float(-S0*4);Q[RibRoll]=float(S0*5);Q[HeadRoll]=float(S0*5-High*8);Q[HeadYaw]=float(FMath::Sin(Time*.7)*18*(1-High));
        Reach(Q,1,V(23.5,10,119+High*4),34);Palm(Q,1,112,24,0,1);Hold(Q,1,EHold::Mic,-26-High*14,0,-14);
        Reach(Q,-1,FMath::Lerp(V(20,-21+S0*4,92+Q0*5),V(13,-43,128+FMath::Sin(Time*5)*2),High),FMath::Lerp(14.,20.,High));Palm(Q,-1,FMath::Lerp(90.,152.,High),0,0,1);
        Q[Talking]=float(FMath::Lerp(FMath::Clamp(.32+.45*FMath::Sin(Time*11.9)+.25*FMath::Sin(Time*19.5+1),0.,1.),.95,High));Q[EyesClosed]=float(High);Q[HeadPitch]=float(1-High*9);Q[Mirth]=.9f;
        Feet(Q,-1,3,3,FMath::Max(0.,-S0)*4,FMath::Max(0.,S0)*8,8);Feet(Q,1,-3,3,FMath::Max(0.,S0)*4,FMath::Max(0.,-S0)*8,12);
        break;
    }
    case EAct::Drum:
    {
        // On a stool behind the kit: the right hand counts eighths on the hi-hat, the left has the snare, both run over the toms before the chorus.
        const double Fill=FMath::SmoothStep(.44,.47,FMath::Frac(Time/7.62))*(1-FMath::SmoothStep(.55,.58,FMath::Frac(Time/7.62)));
        auto Tap=[](double Phase){const double X=FMath::Frac(Phase);return X<.7?FMath::SmoothStep(0.,.7,X):1-FMath::SmoothStep(.7,1.,X);};
        const double R=Tap(Time*FMath::Lerp(4.2,8.4,FMath::RoundToDouble(Fill))),L=Tap(Time*FMath::Lerp(1.05,8.4,FMath::RoundToDouble(Fill))+.5),S0=FMath::Sin(PI*Time*2.1),Way=FMath::Sin(Time*4)*Fill;
        SitDown(46);Reach(Q,1,V(33-R*5,FMath::Lerp(-4.,14.,Fill)+Way*9,93+R*13),20);Palm(Q,1,84,30,0,1);Hold(Q,1,EHold::Sticks,82-R*38,0,8);
        Reach(Q,-1,V(31-L*5,-13+Way*9,86+L*15),18);Palm(Q,-1,84,30,0,1);Hold(Q,-1,EHold::Sticks,84-L*42,0,-8);
        Q[RibPitch]=7;Q[RibYaw]=float(Way*10);Q[HeadPitch]=float(4+S0*5);Q[HeadRoll]=float(FMath::Sin(PI*Time*1.05)*6);Q[Mirth]=1;Q[EyesHappy]=Fill>.5?1.f:0.f;Q[Talking]=float(Fill*.5);
        break;
    }
    case EAct::Strum:
    {
        const double W=FMath::Sin(2*PI*Time*2.1),S0=FMath::Sin(PI*Time*1.05),Q0=FMath::Abs(S0),Slide=FMath::Sin(Time*.82);
        Q[HipY]=float(S0*4);Q[HipZ]=float(-4-Q0*2.4);Q[HipRoll]=float(-S0*3);Q[RibRoll]=float(S0*4-3);Q[RibPitch]=float(-3+Q0*3);
        Reach(Q,-1,V(21,-32-Slide*4,96+Slide*2),20);Palm(Q,-1,98,-26,0,1);Hold(Q,-1,EHold::Guitar);Reach(Q,1,V(26,9+W*1.2,85-W*5.5),30);Palm(Q,1,82,46,0,1);
        Q[HeadPitch]=float(7+Q0*6);Q[HeadYaw]=float(-14+Slide*10);Q[HeadRoll]=float(S0*5);Q[Mirth]=.9f;Q[EyesClosed]=Slide>.8?1.f:Q[EyesClosed];Feet(Q,-1,7,6,0,0,14);Feet(Q,1,-7,6,FMath::Max(0.,W)*1.5,FMath::Max(0.,W)*9,16);
        break;
    }
    case EAct::Keys: // both hands on a keyboard at the height of a counter
    {
        const double S0=FMath::Sin(PI*Time*1.05),Q0=FMath::Abs(S0);
        for(int S:{-1,1}){const double K=FMath::Max(0.,FMath::Sin(2*PI*(Time*2.1+S*.25)));Reach(Q,S,V(32,S*(13+FMath::Sin(Time*.9+S)*5),90+K*5),16);Palm(Q,S,86,52,0,1);}
        Q[HipY]=float(S0*4);Q[HipZ]=float(-2-Q0*2);Q[RibRoll]=float(S0*6);Q[RibPitch]=6;Q[HeadPitch]=float(8+Q0*5);Q[HeadRoll]=float(S0*7);Q[HeadYaw]=float(FMath::Sin(Time*.5)*20);Q[Mirth]=1;
        break;
    }
    // ---- one-off actions of the player, Time runs from 0 to 1 ----
    case EAct::Chop:case EAct::Gather:case EAct::Plant:case EAct::Cast:
    {
        const double X=FMath::Clamp(Time,0.,1.),Up=FMath::SmoothStep(0.,.38,X)*(1-FMath::SmoothStep(.42,.56,X)),Hit=FMath::SmoothStep(.5,.58,X)*(1-FMath::SmoothStep(.62,1.,X)),All=FMath::SmoothStep(0.,.18,X)*(1-FMath::SmoothStep(.78,1.,X));
        Q=FPose();Q[HipZ]=-2;Q[Mirth]=.4f;Feet(Q,-1,7*All,3*All,0,0,8);Feet(Q,1,-6*All,3*All,0,0,12);
        if(What==EAct::Chop)
        {
            for(int S:{-1,1}){Reach(Q,S,FMath::Lerp(FMath::Lerp(V(12,S*22,74),V(33,S*4+8,82),All),V(8,14+S*4,133),Up),18);Palm(Q,S,FMath::Lerp(80.,140.,Up),20,0,1);}
            Hold(Q,1,EHold::Axe,FMath::Lerp(74.,-60.,Up)-Hit*6);Q[RibPitch]=float(All*12-Up*17+Hit*6);Q[RibYaw]=float(Up*22-Hit*10);Q[HipZ]-=float(Hit*5);Q[Squash]=float(Hit*.4);Q[HeadPitch]=float(8*All);
        }
        else if(What==EAct::Cast)
        {
            Reach(Q,1,FMath::Lerp(V(24,14,86),V(2,27,132),Up),18);Palm(Q,1,FMath::Lerp(74.,150.,Up),0,0,1);Hold(Q,1,EHold::Rod,FMath::Lerp(56.,-52.,Up)+Hit*26);Reach(Q,-1,V(18+Hit*8,-14,92),18);Palm(Q,-1,80,30,0,1);
            Q[RibPitch]=float(Hit*13-Up*9);Q[RibYaw]=float(Up*24-Hit*8);
        }
        else
        {
            const double Down=All;for(int S:{-1,1}){Reach(Q,S,FMath::Lerp(V(8,S*25,72),V(31,S*(9-Hit*4),62),Down),10);Palm(Q,S,60*Down,24,0,float(Down));}
            Q[HipPitch]=float(20*Down);Q[RibPitch]=float(25*Down);Q[HeadPitch]=float(-10*Down);Q[HipZ]-=float(21*Down);Q[HipX]=float(-9*Down);Q[KneesOut]=float(16*Down);
            if(What==EAct::Gather&&X>.55)for(int S:{-1,1})Q.J[S<0?HandLZ:HandRZ]+=float(Hit*10);
        }
        break;
    }
    case EAct::Give:case EAct::Pay:
    {
        // Across the counter: with both hands, or with a phone at the reader. A good second.
        const double X=FMath::Clamp(Time*.6,0.,1.),K=FMath::SmoothStep(.04,.30,X)*(1-FMath::SmoothStep(.72,1.,X));
        if(What==EAct::Give)
        {
            for(int S:{-1,1}){Reach(Q,S,FMath::Lerp(V(20,S*13,88),V(39,S*8,98),K),12);Palm(Q,S,86,34,0,1);}
            Q[RibPitch]=float(3+K*11);Q[HeadPitch]=float(8-K*7);Q[Talking]=float(K*.5*FMath::Abs(FMath::Sin(Time*11)));
        }
        else {Reach(Q,1,FMath::Lerp(V(18,12,95),V(37,9,102),K),10);Palm(Q,1,FMath::Lerp(118.,96.,K),12,0,1);Hold(Q,1,EHold::Phone,FMath::Lerp(32.,-8.,K));Reach(Q,-1,V(9,-24,76),12);Q[RibPitch]=float(2+K*7);Q[HeadPitch]=float(14-K*4);}
        Q[Mirth]=1;Q[EyesHappy]=K>.9?1.f:0.f;Q[HeadYaw]=0;break;
    }
    default:break;
    }
    return Q;
}
}
