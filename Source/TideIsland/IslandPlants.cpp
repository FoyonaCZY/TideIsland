#include "IslandPlantKit.h"
#include "IslandSim.h"

// Shapes of everything that grows: grass, flowers, ferns, trees, shrubs, rocks and stumps.
// Local space, centimetres, root at the origin. The wind blows along +X for the coastal pines.
namespace Tide::Flora
{
// Leaves grow in sprays: a rosette on the end of a twig, its middle turned to the light, its rim hanging. Sprays sit on soft volumes, some of them
// stick out and some are missing, so a crown has clumps, holes and a broken outline instead of being a ball.
void Crown(FMaker& M,TConstArrayView<FPuff> Puffs,const FCrown& Q,int Seed)
{
    FBox All(ForceInit);for(const auto& X:Puffs){All+=X.At-X.R;All+=X.At+X.R;}
    const V Center=All.GetCenter()-V(0,0,All.GetExtent().Z*.25),Half=All.GetExtent()+V(1);
    const int Far=M.Lod,Cut=Far==0&&Q.Length<14.5?1:Far;const bool Flowers=Q.Kind==FCrown::Flowers,Fingers=Q.Kind==FCrown::Fingers;
    const double Grow=Far==0?1.:Far==1?(Flowers?1.46:1.32):2.15,Length=Q.Length*Grow,Width=Q.Width*Grow,Bunch=Q.Bunch*(Far==0?1.:Far==1?(Flowers?1.36:1.16):1.55);
    const int Each=Far==0?Q.Leaves:Far==1?FMath::Max(4,FMath::RoundToInt(Q.Leaves*.66)):Flowers?4:3;const double Fill=Q.Density*(Far==0?1.24:Far==1?1.10:1.);
    for(int J=0;J<Puffs.Num();++J)
    {
        const auto& X=Puffs[J];
        FRandomStream L(Seed*131+J*17);
        if(Q.Core>0)M.Core(X.At,X.R*Q.Core,Mix(Mix(Q.Paint.Deep,Q.Paint.Mid,Q.Inside),Q.Heart,Flowers&&Far==0?.30:0.),.60+.2*Q.Inside,Q.Order>0?.34:1.);
        const double AB=X.R.X*X.R.Y,AZ=X.R.X*X.R.Z,BZ=X.R.Y*X.R.Z;
        const double Area=4.*PI*FMath::Pow((FMath::Pow(AB,1.6)+FMath::Pow(AZ,1.6)+FMath::Pow(BZ,1.6))/3.,1./1.6);
        if(Far==0&&Q.Core>0)
        {
            // Leaves behind the leaves: larger, darker, flat on the heart. A gap then shows depth and never a smooth ball.
            const V R=X.R*(Q.Core+.03);const int Count=int(Area*Q.Core*Q.Core/(Length*Width*(Flowers?1.0:1.25)));
            for(int I=0;I<Count;++I)
            {
                const double Z=1.-2.*(I+.5)/Count,A=I*2.399963+L.FRandRange(-.5f,.5f),Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z)),R1=L.FRand(),R2=L.FRand();const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z),At=X.At+R*U;
                bool Buried=false;for(int K=0;K<Puffs.Num()&&!Buried;++K)if(K!=J)Buried=((At-Puffs[K].At)/Puffs[K].R).SizeSquared()<.60;
                if(Buried)continue;
                const V Out=(U/X.R).GetSafeNormal(),E1=V::CrossProduct(FMath::Abs(Out.Z)>.9?V::RightVector:V::UpVector,Out).GetSafeNormal(),Way=(E1*FMath::Cos(R1*6.28)+V::CrossProduct(Out,E1)*FMath::Sin(R1*6.28)-V(0,0,.5)).GetSafeNormal();
                const C K0=Mix(Q.Paint.Deep,Q.Paint.Mid,FMath::Clamp(Q.Inside+.12+.22*U.Z+.2*(R2-.5),0.,1.));const double Order=Q.Order>0?R2*.8:1.;
                if(Flowers)M.Star(At,(Out+Way*.3).GetSafeNormal(),Length*.78,R1*6.28,Mix(K0,Q.Heart,.34),Mix(K0,Q.Heart,.16),Mix(K0,Q.Heart,.5),Out,.72+.16*U.Z,Order);
                else M.Leaf(At-Way*Length*.6,(Way+Out*.24).GetSafeNormal(),Out,Length*1.40,Width*1.55,Out,Shade(K0,.92),K0,.56+.16*U.Z,Order,L,.12,.20,1);
            }
        }
        const int N=FMath::Max(5,int(Area*Fill/(PI*Bunch*Bunch*.62)));
        for(int I=0;I<N;++I)
        {
            const double Z=1.-2.*(I+.5)/N,A=I*2.399963+L.FRandRange(-.35f,.35f),Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
            const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z);
            const double Roll[7]={L.FRand(),L.FRand(),L.FRand(),L.FRand(),L.FRand(),L.FRand(),L.FRand()};
            if((Z<-.5&&Roll[0]>.5)||Roll[1]<Q.Gap)continue;
            const bool Stray=Far<2&&Roll[2]<Q.Loose&&Z>-.6;
            const V Foot=X.At+X.R*U*(Stray?FMath::Lerp(1.08,1.24,Roll[3]):FMath::Lerp(.84,1.02,Roll[3]));
            bool Buried=false;
            for(int K=0;K<Puffs.Num()&&!Buried;++K)if(K!=J)Buried=((Foot-Puffs[K].At)/Puffs[K].R).SizeSquared()<.66;
            if(Buried)continue;
            const V Out0=(U/X.R).GetSafeNormal(),Whole=((Foot-Center)/Half).GetSafeNormal(),Jitter(Roll[4]-.5,Roll[5]-.5,Roll[6]-.5);
            const V Out=(Out0+V(0,0,.34)+Jitter*.55).GetSafeNormal();
            const double Size=FMath::Lerp(.80,1.20,Roll[4])*(Stray?.86:1.),Height=(Foot.Z-All.Min.Z)/FMath::Max(1.,All.GetSize().Z);
            const double Lit0=.34+.32*U.Z+.38*(Height-.5)+(Roll[5]-.5)*.32+(Stray?.08:0.);
            const V E1=V::CrossProduct(FMath::Abs(Out.Z)>.9?V::RightVector:V::UpVector,Out).GetSafeNormal(),E2=V::CrossProduct(Out,E1);
            if(Stray&&!Flowers&&FMath::Abs(Z)<.35){const V Twig[]={X.At+X.R*U*.74,Foot-Out*Bunch*.20};const double Thick[]={2.1,1.1};M.Limb(Twig,Thick,Shade(Q.Bark,.9),Q.Bark,4);}
            const int Count=Stray?FMath::Max(3,Each*3/4):Each;const double Spin=Roll[6]*6.2832;
            for(int K=0;K<Count;++K)
            {
                const double T=(K+.35)/Count,A2=Spin+K*2.39996,Tilt=.22+1.10*FMath::Sqrt(T),R1=L.FRand(),R2=L.FRand(),R3=L.FRand();
                const V Way=E1*FMath::Cos(A2)+E2*FMath::Sin(A2),Dome=Out*FMath::Cos(Tilt)+Way*FMath::Sin(Tilt);
                const V Light=(Dome*.52+Out0*.30+Whole*.42+V(0,0,.12)+V(R1-.5,R2-.5,R3-.5)*.22).GetSafeNormal();
                const double Lit=Lit0+(.44-T)*.26+(R1-.5)*.17;
                C K0=Ramp(Q.Paint,Lit);
                if(Q.Bloom>0&&R2<Q.Bloom)K0=Mix(Q.Petal,Q.Petal2,FMath::Clamp(Lit+.1,0.,1.));
                if(Q.Snow>0&&U.Z>.12+.5*Roll[0]&&R2<Q.Snow)K0=Mix(SnowShade,Snow,FMath::Clamp(Lit+.25,0.,1.));
                const double Open=FMath::Clamp(.60+.26*U.Z+.26*Height+(.40-T)*.16,.40,1.),Order=Q.Order>0?R3*R3*.2+R1*.8:1.;
                if(Flowers){M.Star(Foot+Dome*Bunch*.62,(Dome*.8+Out*.4).GetSafeNormal(),Length*.5*Size*FMath::Lerp(.88,1.12,R2),R3*6.28,Mix(K0,Q.Paint.Deep,.34),Shade(K0,1.05),Q.Heart,Light,Open,Order);continue;}
                const V Root=Foot+Way*(Bunch*.20*FMath::Sqrt(T))-Out*(Bunch*.30*T);
                const V Along=(Way*(.34+.80*T)+Out*(.92-.92*T)+V(0,0,-Q.Hang*(.30+.70*T))).GetSafeNormal();
                V Face=(Dome+V(R2-.5,R3-.5,0)*.5);Face=(Face-Along*V::DotProduct(Face,Along)).GetSafeNormal();
                const double S0=Size*FMath::Lerp(.72,1.08,FMath::Sqrt(T))*FMath::Lerp(.90,1.12,R2);
                if(Fingers)M.Fingered(Root,Along,Face,Length*S0,Width*S0,Light,Shade(Mix(K0,Q.Paint.Deep,.40),.97),Shade(K0,1.06),Open,L);
                else M.Leaf(Root,Along,Face,Length*S0,Width*S0,Light,Shade(Mix(K0,Q.Paint.Deep,.34),.97),Shade(K0,1.05),Open,Order,L,.17,.14+.10*T,Cut);
            }
        }
    }
}

// Five petals with a notch each, and a heart. Used on blossoming trees and shrubs.
void Blossom(FMaker& M,const V& At,const V& Out,double Size,C Petal,C Edge,C Heart,double Order,const V* Sun)
{
    const V X=V::CrossProduct(FMath::Abs(Out.Z)>.9?V::RightVector:V::UpVector,Out).GetSafeNormal(),Y=V::CrossProduct(Out,X);
    const double Soft=M.Bend(At.Z),Turn=At.X*.37+At.Y*.21;
    const V N=Sun?*Sun:(Out+V(0,0,.35)).GetSafeNormal();
    if(M.Lod){M.Star(At,Out,Size*(M.Lod==2?1.1:1.05),Turn,Petal,Edge,Heart,N,1.,Order);return;}
    auto Dot=[&](const V& Q,C K,const V& Lean){return M.Put(Q,(N+Lean*.30).GetSafeNormal(),K,1.,.5,Soft,Q-At,Order);};
    const int Hub=Dot(At+Out*Size*.05,Mix(Petal,Heart,.45),V::ZeroVector);
    for(int I=0;I<5;++I)
    {
        const double A=Turn+I*2*PI/5.;
        const V D=X*FMath::Cos(A)+Y*FMath::Sin(A),W=(Y*FMath::Cos(A)-X*FMath::Sin(A))*Size;
        const int J=Dot(At+D*Size*.52-W*.33+Out*Size*.17,Petal,D);Dot(At+D*Size*.52+W*.33+Out*Size*.17,Shade(Petal,.96),D);
        Dot(At+D*Size*.96-W*.20+Out*Size*.13,Edge,D);Dot(At+D*Size*.85+Out*Size*.18,Mix(Petal,Edge,.6),D);Dot(At+D*Size*.96+W*.20+Out*Size*.13,Edge,D);
        M.Thin(Hub,J,J+1);M.Thin(J,J+2,J+3);M.Thin(J,J+3,J+1);M.Thin(J+1,J+3,J+4);
    }
    const int J=Dot(At+Out*Size*.24,Shade(Heart,1.12),V::ZeroVector);
    for(int I=0;I<4;++I){const double A=Turn+.4+I*PI*.5;Dot(At+(X*FMath::Cos(A)+Y*FMath::Sin(A))*Size*.17+Out*Size*.10,Heart,V::ZeroVector);}
    for(int I=0;I<4;++I)M.Thin(J,J+1+I,J+1+(I+1)%4);
}

// A block under the shears: rounded, a little uneven, small leaves all over it and a few new shoots that nobody has cut yet.
void Clipped(FMaker& M,const V& Mid,const V& Half,double Round,const FPaint& Paint,double Leaf,int Seed,double Fill)
{
    Round=FMath::Min(Round,Half.GetMin()*.98);
    const V Inner=Half-V(Round);FRandomStream L(Seed*41+7);
    auto Skin=[&](const V& Q,V& N)
    {
        const V P0(FMath::Clamp(Q.X,-Inner.X,Inner.X),FMath::Clamp(Q.Y,-Inner.Y,Inner.Y),FMath::Clamp(Q.Z,-Inner.Z,Inner.Z));N=(Q-P0).GetSafeNormal(UE_SMALL_NUMBER,V::UpVector);
        return P0+N*(Round+Round*.24*double(FMath::PerlinNoise3D(Q*.046+V(Seed*3.1,Seed*1.7,0)))+Round*.12*double(FMath::PerlinNoise3D(Q*.13+V(Seed*7.3))));
    };
    // The dark twigs inside.
    const double Step=M.Lod==0?15.:M.Lod==1?22.:44.;
    for(int F=0;F<5;++F)
    {
        const V N0=F==0?V(0,0,1):F<3?V(0,F==1?1:-1,0):V(F==3?1:-1,0,0),X0=F<3?V(1,0,0):V(0,1,0),Y0=F==0?V(0,1,0):V(0,0,1);
        const double HX=FMath::Abs(V::DotProduct(Half,X0)),HY=FMath::Abs(V::DotProduct(Half,Y0)),HN=FMath::Abs(V::DotProduct(Half,N0));
        const int NX=FMath::Max(1,FMath::RoundToInt(HX*2/Step)),NY=FMath::Max(1,FMath::RoundToInt(HY*2/Step)),Base=M.B.Pos.Num();
        for(int I=0;I<=NX;++I)for(int J=0;J<=NY;++J)
        {
            V N;const V Q=N0*HN+X0*HX*(2.*I/NX-1)+Y0*HY*(2.*J/NY-1),At=Skin(Q,N);
            M.Put(Mid+At-N*Leaf*.34,N,Mix(Paint.Deep,Paint.Mid,.28+.30*FMath::Max(0.,N.Z)),.50+.22*FMath::Clamp((At.Z+Half.Z)/(2*Half.Z),0.,1.),0,M.Bend(Mid.Z+At.Z));
            if(I&&J){const int D=M.B.Pos.Num()-1,Up=D-NY-1;const bool Flip=V::DotProduct(V::CrossProduct(X0,Y0),N0)<0;M.B.TriangleIndex(Up-1,Flip?D:Up,Flip?Up:D);M.B.TriangleIndex(Up-1,Flip?D-1:D,Flip?D:D-1);}
        }
        (void)Base;
        const double Long=Leaf*(M.Lod==0?1.:M.Lod==1?1.5:2.6),Wide=Long*.62;const int Count=FMath::Max(4,int(4*HX*HY*1.30*Fill/(Long*Wide*.55)));
        for(int I=0;I<Count;++I)
        {
            const double A=L.FRandRange(-1.f,1.f),D=L.FRandRange(-1.f,1.f),Turn=L.FRandRange(0.f,6.28f),T=L.FRand(),T2=L.FRand();
            V N;const V Q=N0*HN+X0*(A*HX)+Y0*(D*HY),At=Skin(Q,N);const double Low=(At.Z+Half.Z)/(2*Half.Z);
            if(Low<.10&&T>.45)continue;                                                             // thin at the foot, where the shade is
            const V E1=V::CrossProduct(FMath::Abs(N.Z)>.9?V::RightVector:V::UpVector,N).GetSafeNormal(),E2=V::CrossProduct(N,E1);
            const V Along=(E1*FMath::Cos(Turn)+E2*FMath::Sin(Turn)+N*(.30+.5*T2)+V(0,0,.25)).GetSafeNormal();V Face=N+V(T-.5,T2-.5,0)*.7;Face=(Face-Along*V::DotProduct(Face,Along)).GetSafeNormal();
            const double Patch=double(FMath::PerlinNoise3D((Mid+At)*.05+V(Seed*5.)));
            C Tone=Ramp(Paint,.26+.40*FMath::Max(0.,N.Z)+.24*Low+(T-.5)*.30+Patch*.30);
            if(M.Season==3&&N.Z>.5&&T<.75)Tone=Mix(SnowShade,Snow,T);
            const double S0=.76+.48*T2;
            M.Leaf(Mid+At-Along*Long*.30,Along,Face,Long*S0,Wide*S0,(N+V(0,0,.25)+(E1*FMath::Cos(Turn)+E2*FMath::Sin(Turn))*.24).GetSafeNormal(),Shade(Mix(Tone,Paint.Deep,.30),.97),Shade(Tone,1.05),.60+.40*Low,1.,L,.15,.12,M.Lod==0?1:2);
        }
        if(F==0&&M.Lod<2)for(int I=0;I<int(HX*HY*.0042*Fill*(M.Lod?.5:1.))+1;++I)
        {
            V N;const V Q=N0*HN+X0*(L.FRandRange(-.9f,.9f)*HX)+Y0*(L.FRandRange(-.8f,.8f)*HY),At=Mid+Skin(Q,N);const double Spin=L.FRand()*6.28;
            for(int K=0;K<4;++K){const V Along=(Rad(Spin+K*2.4,.55)+V(0,0,.9)).GetSafeNormal();M.Leaf(At+V(0,0,K*Leaf*.28-1),Along,Rad(Spin+K*2.4,-.8,.6),Leaf*(1.05-.12*K),Leaf*.55,V(0,0,1),Paint.Mid,Shade(Paint.Lit,1.05),1.,1.,L,.2,.1,1);}
        }
    }
}

// ---------------------------------------------------------------- ground cover

const FBladePaint Turf[4]={
    {0x4a9a3e,{0xacdc58,0x8fce4e,0xcdec7c,0x72ba4a}},
    {0x3a8a40,{0x8fd050,0x74be4c,0xb0e062,0x58aa4c}},
    {0x98913c,{0xe4cf5e,0xcdb94c,0xf6e488,0xb2b052}},
    {0x869a78,{0xd3d2a8,0xc2c79c,0xe6e2c4,0xaebc92}}};

void Tuft(FMaker& M,int Blades,double Spread,double Low,double High,double Lean,double Width,const FBladePaint& Q,int S0,int S1,double Soft,double Droop,double Deep)
{
    for(int I=0;I<Blades;++I)
    {
        const double A=I*2.39996+M.Rnd(-.5,.5),D=Spread*FMath::Sqrt((I+.5)/Blades)*M.Rnd(.8,1.15);
        const double Yaw=A+M.Rnd(-2.2,2.2),H=M.Rnd(Low,High),Reach=H*Lean*M.Rnd(.5,1.4),W=Width*M.Rnd(.8,1.2),Tone=M.Rnd(.95,1.06);
        const C Top=Shade(Q.High[I%7==3?2:I%5==1?3:I%2],Tone);
        const V Root=Rad(A,D,-3.);
        if(M.Lod==2)
        {
            const FRandomStream Keep=M.R;
            if(I%2==0)M.Blade(Root,Yaw,H*1.04,Reach,W*2.5,Q.Low,Top,1,Soft,Droop,.95,Deep);
            M.R=Keep;M.Rnd();
        }
        else M.Blade(Root,Yaw,H,Reach,W,Q.Low,Top,M.Lod?S1:S0,Soft,Droop,.95,Deep);
    }
}

// Form: 0 open daisy, 1 spike, 2 cup, 3 globe, 4 spider lily. One row per season.
const FBloomKind Blooms[4][5]={
    {{0xfffbf0,0xffffff,0xf7c331,30,9.5,11,0,6},{0xffd02e,0xffe873,0xe9a01e,25,7.6,5,2,7},{0xe96aa8,0xf9bcd8,0xfff0f6,22,6.5,8,3,8},{0x5a93ee,0xa9cdfb,0xffffff,23,7.8,5,0,7},{0xf0503f,0xff8662,0x42334a,38,9.6,5,2,5}},
    {{0xfffdf4,0xffffff,0xf7c331,36,10,9,0,6},{0xffbf26,0xffdd62,0xc9702a,42,8.5,8,0,6},{0xf585b6,0xffc4dd,0xf9cf4a,48,10,8,0,6},{0x8674e2,0xb9adf6,0x6a58c4,46,9,6,1,8},{0xff8d32,0xffb65e,0xffe08a,52,11,6,2,5}},
    {{0xffe9f3,0xffffff,0xf4be38,50,10,8,0,6},{0xf9b524,0xffd75c,0xd98a1f,30,8,10,0,7},{0xe04b98,0xf787bd,0xf6c544,54,10.5,8,0,6},{0x9274d8,0xc0acf2,0xf3cb52,34,8,10,0,7},{0xe6343a,0xff6a55,0xffc9a8,46,14,6,4,4}},
    {{0xfffdf0,0xffffff,0xffc93a,28,7.5,6,0,5},{0xffd84a,0xffea8a,0xeeaa28,30,6.5,6,0,6},{0xf0789f,0xffbdd0,0xfbd45c,26,8,7,2,4},{0xb4a6e8,0xd8d0fa,0xfbe08a,22,6.5,6,0,6},{0xec4a4a,0xff8272,0xf8d05a,30,8,7,2,4}}};

void Head(FMaker& M,const V& At,const V& Up,double Yaw,const FBloomKind& K,double Size,double Soft)
{
    const V X=V::CrossProduct(FMath::Abs(Up.Y)>.9?V::ForwardVector:V::RightVector,Up).GetSafeNormal(),Y=V::CrossProduct(Up,X);
    auto Ray=[&](double A){return X*FMath::Cos(A)+Y*FMath::Sin(A);};
    if(M.Lod==2)
    {
        // Seen from far away a flower is one bright dab.
        const V N=(Up+V(0,0,.6)).GetSafeNormal();const double Q=Size*(K.Form==1?.8:1.15);
        const V A=Ray(Yaw)*Q,D=Ray(Yaw+1.57)*Q;const C Dab=Mix(K.Petal,K.Edge,.4);
        const int J=M.Put(At-A,N,Dab,1,1,Soft);M.Put(At-D,N,Dab,1,1,Soft);M.Put(At+A,N,Dab,1,1,Soft);M.Put(At+D,N,Dab,1,1,Soft);
        M.Thin(J,J+1,J+2);M.Thin(J,J+2,J+3);return;
    }
    if(K.Form==0||K.Form==2)
    {
        // Every petal has a rounded end and a hollow, and there is air between them. Up close a second ring stands behind the first.
        const int N=M.Lod?FMath::Max(5,K.Petals*2/3):K.Petals;const bool Few=N<7,Bowl=K.Form==2;
        const double Rise=Bowl?.58:.16,Wide=Few?(Bowl?1.10:.92):5.3/N;
        for(int I=0;I<N;++I)
        {
            const double A=Yaw+I*2*PI/N,R1=I%2?.94:1.06,Rise0=Rise+(I%2?.08:-.05);
            const V Along=(Ray(A)+Up*Rise0).GetSafeNormal(),Face=(Up-Ray(A)*Rise0).GetSafeNormal();
            M.Round(At,Along,Face,Size*R1,Size*Wide,Mix(K.Petal,K.Heart,Bowl?.10:.16),I%2?K.Edge:Mix(K.Petal,K.Edge,.6),Soft,Bowl?.16:.07,Bowl?.10:-.10);
        }
        if(!M.Lod&&!Few)for(int I=0;I<N;I+=2){const double A=Yaw+(I+.5)*2*PI/N;const V Along=(Ray(A)-Up*.02).GetSafeNormal();M.Petal(At-Up*Size*.06,Along,Up,Size*.92,Size*Wide,Shade(K.Petal,.90),Shade(K.Edge,.93),Soft,1.,.62);}
        const double H=Size*(Few?.23:.32);
        const int C0=M.Put(At+Up*Size*(Bowl?.26:.24),Up,Shade(K.Heart,1.14),1,1,Soft);
        const int Sides=M.Lod?5:8;
        for(int I=0;I<Sides;++I)M.Put(At+Ray(I*2*PI/Sides)*H+Up*Size*.08,(Up+Ray(I*2*PI/Sides)).GetSafeNormal(),Shade(K.Heart,I%2?.84:.96),1,1,Soft);
        for(int I=0;I<Sides;++I)M.Thin(C0,C0+1+I,C0+1+(I+1)%Sides);
        if(!M.Lod&&Few)for(int I=0;I<5;++I){const V D=Ray(Yaw+.6+I*1.257);const int J=M.Put(At+D*Size*.12+Up*Size*.10,Up,K.Heart,1,1,Soft);M.Put(At+D*Size*.36+Up*Size*.34-Ray(Yaw+.6+I*1.257+1.57)*Size*.045,Up,Mix(K.Heart,0xffffff,.45),1,1,Soft);M.Put(At+D*Size*.36+Up*Size*.34+Ray(Yaw+.6+I*1.257+1.57)*Size*.045,Up,Mix(K.Heart,0xffffff,.45),1,1,Soft);M.Thin(J,J+1,J+2);}   // stamens
    }
    else if(K.Form==1)
    {
        const int Rows=M.Lod?3:6;
        for(int I=0;I<Rows;++I)for(int J=0;J<(M.Lod?2:3);++J)
        {
            const double T=double(I)/Rows,A=Yaw+I*1.1+J*2*PI/3.;
            M.Petal(At-Up*Size*(1.9*(1.-T)),(Ray(A)*.8+Up*.75).GetSafeNormal(),(Up-Ray(A)*.4).GetSafeNormal(),Size*(M.Lod?1.0:.72)*(1.-T*.45),Size*(M.Lod?.75:.5)*(1.-T*.4),Mix(K.Heart,K.Petal,T),Mix(K.Petal,K.Edge,T),Soft);
        }
    }
    else if(K.Form==3)
    {
        const int N=M.Lod?6:12;
        for(int I=0;I<N;++I)
        {
            const double Z=1.-1.15*(I+.5)/N,A=I*2.4+Yaw,Q=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
            const V Along=(Ray(A)*Q+Up*Z).GetSafeNormal();
            M.Petal(At,Along,(Up*.6+Ray(A+1.57)).GetSafeNormal(),Size,Size*(M.Lod?.85:.62),K.Heart,I%3?K.Petal:K.Edge,Soft);
        }
    }
    else
    {
        const int N=M.Lod?7:12;
        for(int I=0;I<N;++I)
        {
            const double A=Yaw+I*2*PI/N;const bool Long=I%2==1;
            const V Out=Ray(A),Mid=At+Out*Size*.62+Up*Size*(Long?.62:.40),End=At+Out*Size*(Long?1.35:1.02)+Up*Size*(Long?1.0:.02);
            const V Side=Ray(A+1.57)*Size*(Long?.045:.12);
            const int J=M.Put(At-Side,Up,K.Petal,.9,1,Soft);M.Put(At+Side,Up,K.Petal,.9,1,Soft);M.Put(Mid-Side*1.2,Up,K.Petal,1,1,Soft);M.Put(Mid+Side*1.2,Up,K.Petal,1,1,Soft);M.Put(End,Up,Long?K.Heart:K.Edge,1,1,Soft);
            M.Thin(J,J+1,J+2);M.Thin(J+1,J+3,J+2);M.Thin(J+2,J+3,J+4);
        }
    }
}

void Stem(FMaker& M,const V& Root,const V& Tip,double Width,C Low,C High,double Soft)
{
    const V D=(Tip-Root).GetSafeNormal(),Side=V::CrossProduct(D,Rad(Root.X*.3+Root.Y*.7)).GetSafeNormal()*Width*.5,N=(V::UpVector+D*.3).GetSafeNormal();
    const int A=M.Put(Root-Side,N,Low,.7,.05,0);M.Put(Root+Side,N,Low,.7,.05,0);M.Put(Tip-Side*.7,N,High,1,.9,Soft);M.Put(Tip+Side*.7,N,High,1,.9,Soft);
    M.Thin(A,A+1,A+2);M.Thin(A+1,A+3,A+2);
}

namespace
{
void Bloom(FMaker& M,const FBloomKind& K,double Spread,double Size,int Extra,const FBladePaint& Green)
{
    const int Stems=K.Stems+Extra;
    for(int I=0;I<Stems;++I)
    {
        const double A=I*2.39996+M.Rnd(-.4,.4),D=Spread*FMath::Sqrt((I+.35)/Stems);
        const V Root=Rad(A,D*.72,-2);
        const double H=K.Height*Size*M.Rnd(.72,1.12);
        const V Tip=Root+Rad(A+M.Rnd(-.8,.8),D*.28+H*M.Rnd(.05,.22),H+2);
        const double Yaw=M.Rnd(0,6.28),Lean=M.Rnd(.18,.80),Big=K.Head*Size*M.Rnd(.78,1.20);
        const V Up=(V::UpVector+Rad(A+Yaw,Lean)).GetSafeNormal();
        if(M.Lod<2)Stem(M,Root,Tip-Up*Big*.05,2.1,Shade(Green.Low,.92),Green.High[3],1.);
        if(M.Lod==0)
        {
            // Leaves on the stem and the green cup the petals sit in.
            for(int J=0;J<(H>34?3:2);++J){const double T=.20+.22*J;const V On=FMath::Lerp(Root,Tip,T);M.Leaf(On,Rad(A+J*2.3+Yaw,.8,.62).GetSafeNormal(),V::UpVector,H*(.40-.07*J),H*.10+1.4,V::UpVector,Green.Low,Green.High[J%2],.9,1.,M.R,.2,.3,1);M.Grow(5,.9,FMath::Lerp(.2,1.,T));}
            for(int J=0;J<3;++J)M.Petal(Tip-Up*Big*.22,(Up*.8+Rad(Yaw+J*2.1,.8)).GetSafeNormal(),Up,Big*.42,Big*.30,Green.Low,Green.High[1],1.);
            if(I%5==3)
            {
                // Not open yet.
                for(int J=0;J<4;++J){const V Way=Rad(Yaw+J*1.57);M.Petal(Tip+Way*Big*.10,(Up+Way*.16).GetSafeNormal(),Way,Big*.86,Big*.52,J%2?Shade(Green.High[3],.9):K.Petal,K.Edge,1.,1.,.42,Big*.16);}
                continue;
            }
        }
        if(M.Lod<2||I%5!=4)Head(M,Tip,Up,Yaw,K,Big*(M.Lod==2?1.15:1.),1.);
    }
    Tuft(M,M.Lod==2?6:9,Spread*.95,K.Height*Size*.30,K.Height*Size*.62,.65,4.6,Green,2,2,.8,0,.30);
}

void Clover(FMaker& M)
{
    const C Tone[]={0x4c9c4b,0x60ae52,0x78c05e};
    const int Count=M.Lod==2?7:13;
    for(int I=0;I<Count;++I)
    {
        const double A=I*2.39996,D=30.*FMath::Sqrt((I+.5)/Count),Z=M.Rnd(4.5,10),Yaw=M.Rnd(0,6.28),Size=M.Rnd(5.4,7.6)*(M.Lod==2?1.9:1.);
        const V At=Rad(A,D,Z);const C K=Mix(Tone[I%3],M.Season==2?0xb9b85c:M.Season==3?0xa3b893:Tone[I%3],.6);
        if(M.Lod==2){M.Petal(At-Rad(Yaw,Size*.8),Rad(Yaw),V::UpVector,Size*1.6,Size*1.4,K,Shade(K,1.08),.12,.8);continue;}
        for(int J=0;J<3;++J)M.Petal(At,(Rad(Yaw+J*2.0944)+V(0,0,.12)).GetSafeNormal(),V::UpVector,Size,Size*.98,Mix(K,0xd9efb0,.35),K,.12,.80,.62,.4);
    }
    if(M.Season<2)for(int I=0;I<3;++I)Head(M,Rad(I*2.1+.6,17+I*3.,12.+I%2*2.),V::UpVector,I,Blooms[0][2],M.Season?3.6:4.4,.2);
}

void Fern(FMaker& M)
{
    const C Low=M.Season==2?0x8c7a3a:M.Season==3?0x6f8a72:0x2f8246,High=M.Season==2?0xd9a848:M.Season==3?0xb5c5a5:0x84cb58;
    const int Fronds=M.Lod==2?5:8;
    for(int I=0;I<Fronds;++I)
    {
        const double A=I*2*PI/Fronds+M.Rnd(-.25,.25),L=M.Rnd(44,60),Up=M.Rnd(.75,1.15);
        const V Out=Rad(A),Side=Rad(A+PI*.5);
        auto Along=[&](double T){return Out*(L*T)+V(0,0,L*Up*(T*1.05-T*T*.98)-1.);};
        if(M.Lod){for(int J=0;J<2;++J){const double T=.08+J*.42;const V D=(Along(T+.5)-Along(T)).GetSafeNormal();M.Petal(Along(T),D,(V::UpVector-Out*.2).GetSafeNormal(),L*.56,L*(J?.26:.34),Mix(Low,High,T),Mix(Low,High,T+.4),T*.7+.1,T*.9+.1);}continue;}
        for(int J=1;J<9;++J)
        {
            const double T=J/9.,W=L*.31*FMath::Sin(PI*FMath::Pow(1.-T,.75))+2;
            const V At=Along(T);const C K=Mix(Low,High,T);
            for(double Q:{-1.,1.})M.Petal(At,(Side*Q+Out*.55+V(0,0,-.10)).GetSafeNormal(),V::UpVector,W,L*.105,K,Shade(K,1.06),T*.8,.35+T*.6,.42);
        }
        M.Petal(Along(.86),(Along(1.)-Along(.86)).GetSafeNormal(),V::UpVector,L*.18,L*.08,High,High,.8,.95);
    }
}

void Reed(FMaker& M)
{
    const FBladePaint Paint[4]={{0x4a9448,{0x9fcf62,0x8bc05b,0xbfe07c,0x79b45a}},{0x3f8a48,{0x8cc45a,0x74b254,0xa9d66b,0x62a152}},{0xb09a4e,{0xe6cb72,0xd2b45e,0xf3e09a,0xb99a50}},{0xb7ab80,{0xe5d9b0,0xd2c598,0xf2ead0,0xbdb188}}};
    Tuft(M,M.Lod==2?10:20,24,70,122,.52,4.8,Paint[M.Season],4,3,1.,.12,.45);
    const C Low=M.Season==2?0xf0dcc6:M.Season==1?0xc9dc8c:0xe6dcc0,High=M.Season==2?0xfffaf0:M.Season==1?0xeef2bc:0xf5eed8;
    for(int I=0;I<(M.Season==0?0:M.Season==1?2:5);++I)
    {
        const double A=I*2.4+.5,H=M.Rnd(128,172);
        const V Root=Rad(A,9,-3),Neck=Root+Rad(A,H*.15,H*.78);
        Stem(M,Root,Neck,2.2,Paint[M.Season].Low,Paint[M.Season].High[2],.85);
        const int Plumes=M.Lod==0?8:M.Lod==1?4:2;
        for(int J=0;J<Plumes;++J)
        {
            const double B0=A+M.Rnd(-1.1,1.1);
            M.Petal(Neck-V(0,0,J%3*5.),(Rad(B0,.42)+V(0,0,M.Rnd(.55,1.))).GetSafeNormal(),Rad(B0+PI),H*M.Rnd(.18,.27),M.Lod==2?12:M.Lod==1?8:5.4,Low,High,.95,1.,.55,-2);
        }
    }
}

void Dune(FMaker& M)
{
    const FBladePaint Paint[4]={{0xb9c98e,{0xcfe0a0,0xb4d08c,0xe3ecba,0x9fc286}},{0xaec285,{0xc3d892,0xa7c681,0xdae6ab,0x90b67c}},{0xcdbb7c,{0xe8d592,0xd8c17c,0xf3e6b4,0xc3ad6c}},{0xc6c1a2,{0xdfdabb,0xcfcaaa,0xeee9d4,0xbdb997}}};
    Tuft(M,14,22,20,46,.70,4.0,Paint[M.Season],3,2,.8,.1,.22);
}

void Creeper(FMaker& M)
{
    // Beach morning glory: runners on the sand, thick round leaves, pink trumpets.
    const C Low=M.Season==2?0x9aa04c:0x4f9f52,High=M.Season==2?0xc9c465:0x97d267;
    for(int I=0;I<(M.Lod==2?6:11);++I)
    {
        const double A=I*2.39996,D=46.*FMath::Sqrt((I+.6)/11.),Yaw=M.Rnd(0,6.28),L=M.Rnd(9,14)*(M.Lod==2?1.6:1.);
        const V At=Rad(A,D,M.Rnd(2.5,6));const V Face=(V::UpVector+Rad(Yaw,.25)).GetSafeNormal();
        M.Petal(At-Rad(Yaw,L*.5),(Rad(Yaw)+V(0,0,.1)).GetSafeNormal(),Face,L,L*1.02,Mix(Low,High,.2),Mix(Low,High,M.Rnd(.5,1)),.05,1.,.56,.6);
        if(M.Lod==0&&I%2)M.Petal(At,Rad(Yaw+2.6),V::UpVector,20,1.6,0x8f8a52,0x7f9a50,0,1.,.5);
    }
    if(M.Season<2)for(int I=0;I<3;++I){FBloomKind K=Blooms[0][2];K.Form=2;K.Petals=5;K.Petal=0xe883c4;K.Edge=0xffc9e8;K.Heart=0xfff2d0;Head(M,Rad(I*2.3,20+I*7.,9),(V::UpVector+Rad(I*2.3,.4)).GetSafeNormal(),I,K,7.4,.05);}
}

// Leaves or petals lying on the ground. Variant 0 fire, 1 gold, 2 pink petals, 3 green and brown, 4 whole frangipani blossoms.
void Fallen(FMaker& M,int Kind)
{
    if(Kind==4)
    {
        for(int I=0;I<(M.Lod==2?3:7);++I){const double D=42.*FMath::Sqrt((I+.5)/7.);const V Up=(V::UpVector+Rad(I*2.1,.5)).GetSafeNormal();M.Star(Rad(I*2.39996,D,2.2+I%3),I%3==2?-Up:Up,M.Lod==2?9.:6.2,I,I%4==3?0xf2dfc0:0xfffaf0,0xffffff,0xffc93c,V::UpVector,1,1);}
        for(int I=0;I<M.B.UV.Num();++I)M.B.UV[I]=P(double(uint8(ESurf::Leaf))+.9,0);
        return;
    }
    if(Kind==2&&M.Lod==0)
    {
        static constexpr C Pinks[]={0xffc2d2,0xffe3ea,0xf59bb6,0xfff4f4};
        for(int I=0;I<20;++I){const V Face=(V::UpVector+Rad(M.Rnd(0,6.28),M.Rnd(0,.5))).GetSafeNormal();M.Round(Rad(I*2.39996,46.*FMath::Sqrt((I+.5)/20.),M.Rnd(1.2,3.4)),Rad(M.Rnd(0,6.28)),Face,M.Rnd(4.2,6.2),M.Rnd(3.8,5.2),Shade(Pinks[I%4],.95),Pinks[(I+1)%4],0,.18,.1);}
        return;
    }
    const C Tone[4][4]={{0xe0672f,0xf09a3c,0xc9452f,0xf4c25a},{0xf2c33e,0xffe07a,0xd99c30,0xf7d35a},{0xffc2d2,0xffe3ea,0xf59bb6,0xfff4f4},{0x9c8a4c,0x7fa24f,0xb99a58,0x6f8f4a}};
    const int Count=M.Lod==2?6:14;
    for(int I=0;I<Count;++I)
    {
        const double A=I*2.39996,D=44.*FMath::Sqrt((I+.5)/Count),Yaw=M.Rnd(0,6.28),L=(Kind==2?M.Rnd(4,6):M.Rnd(8,13))*(M.Lod==2?1.7:1.);
        const V Face=(V::UpVector+Rad(M.Rnd(0,6.28),M.Rnd(0,.35))).GetSafeNormal();
        M.Petal(Rad(A,D,M.Rnd(1.2,3.2)),Rad(Yaw),Face,L,L*(Kind==2?.9:.6),Shade(Tone[Kind][I%4],.94),Tone[Kind][(I+1)%4],0,1.,.5,.8);
    }
}

void Bouquet(FMaker& M,int Shape)
{
    // The clump people come to pick: tall, mixed, impossible to miss.
    const int A=Shape%5,D=(Shape*2+1)%5;
    FBloomKind K=Blooms[M.Season][A];K.Stems=11;K.Height=FMath::Max(44.,K.Height*1.25);K.Head*=1.45;
    Bloom(M,K,52,1.,0,Turf[M.Season==3?0:M.Season]);
    FBloomKind Q=Blooms[M.Season][D];Q.Stems=8;Q.Height=FMath::Max(34.,Q.Height);Q.Head*=1.35;
    Bloom(M,Q,44,1.,0,Turf[M.Season==3?0:M.Season]);
}

// ---------------------------------------------------------------- shrubs, hedges, beds

constexpr FPaint ShrubPaint[4][4]={
    {{0x2f7d49,0x5fb04d,0xb4e064},{0x2f7a52,0x57a55c,0xa6d873},{0x43804a,0x8cc04c,0xe2ee7a},{0x2f7349,0x5da552,0xacd866}},
    {{0x2a7048,0x4c9c4b,0x9fd35a},{0x28704e,0x4a9a56,0x94cd69},{0x3f7a46,0x80b448,0xdbe770},{0x2a6c48,0x4f9a4f,0x9ccd5e}},
    {{0x7f5a2c,0xd08a34,0xf6cf5c},{0x35704a,0x7ba64e,0xd3d060},{0x8b3a2e,0xd8552f,0xf7a04b},{0x3c7449,0x74a14c,0xc6cc5e}},
    {{0x2f6a52,0x588f63,0xa8c793},{0x2c6750,0x4f8a62,0x9cc18e},{0x7a3b3c,0xb95849,0xe59a78},{0x2f6750,0x588e62,0xa6c492}}};

// Bird of paradise: a fan of paddles, and between them the heads with orange crests and a blue tongue.
void Strelitzia(FMaker& M)
{
    M.Tall=90;M.Flex=1.;const FPaint Q=M.Season==3?FPaint{0x3a6f5c,0x6c9c7c,0xb0ccA0}:M.Season==2?FPaint{0x3f7a4c,0x7aa850,0xd2cf66}:FPaint{0x2f7a50,0x5fa85a,0xb4da78};
    for(int I=0;I<(M.Lod==2?9:15);++I)
    {
        const double A=I*2.39996,T=(I+.5)/15.;const V Along=Rad(A,.10+.52*T,1.).GetSafeNormal(),Root=Rad(A,3+T*11,-2),Neck=Root+Along*M.Rnd(24,40);
        if(M.Lod<2)Stem(M,Root,Neck,2.6,Mix(Q.Deep,Q.Mid,.5),Q.Mid,.5);M.Strap(Neck,Along,M.Rnd(44,60),M.Lod==2?19:15.5,.10+.26*T,.34,Mix(Q.Deep,Q.Mid,.45),Mix(Q.Mid,Q.Lit,.9-.5*T),M.Lod==0?5:M.Lod==1?3:2,.35,.75,.42);
    }
    if(M.Season<3&&M.Lod<2)for(int I=0;I<6;++I)
    {
        const double A=I*2.39996+.7,H=M.Rnd(66,88);const V Root=Rad(A,8,0),Top=Rad(A,24,H),Way=Rad(A+M.Rnd(-.5,.5));Stem(M,Root,Top,2.6,Q.Deep,Q.Mid,.7);
        M.Petal(Top-Way*3,(Way+V(0,0,.10)).GetSafeNormal(),V::UpVector,23,6.4,0x5a8a56,0xd2574a,.8,1.,.32,2);
        for(int J=0;J<3;++J)M.Round(Top+Way*(2+J*3.4),(Way*(-.10+J*.26)+V(0,0,1.)+Rad(A+1.57,(J-1)*.35)).GetSafeNormal(),Way,17-J*1.6,6,0xff7a1c,0xffb03a,.85,.2,.1);
        M.Petal(Top+Way*5,(Way*.9+V(0,0,.55)).GetSafeNormal(),V::UpVector,15,3.6,0x3a4fd0,0x6f86f0,.85,1.,.6);
    }
}
void Shrub(FMaker& M,int Shape)
{
    // 0 azalea, 1 hydrangea, 2 golden or red foliage, 3 glossy evergreen with winter camellias, 4 hibiscus, 5 bird of paradise, 6 croton
    if(Shape==5){Strelitzia(M);return;}
    M.Tall=70;M.Flex=1.6;
    TArray<FPuff> Q;Q.Add({V(0,0,30),V(34,32,27)});
    for(int I=0;I<3;++I){const double A=I*2.1+M.Rnd(0,.8);Q.Add({Rad(A,M.Rnd(18,25),M.Rnd(18,25)),V(M.Rnd(22,27),M.Rnd(21,26),M.Rnd(18,22))});}
    FCrown K;K.Paint=ShrubPaint[M.Season][Shape==4?3:Shape==6?2:Shape&3];if(Shape==6&&M.Season!=3){K.Bloom=.34;K.Petal=0xc9402f;K.Petal2=0xffa43a;}
    if(Shape==4)K.Paint=M.Season==3?ShrubPaint[3][0]:FPaint{0x2b7446,0x4f9f4a,0xa3d65c};K.Length=12.5;K.Width=7.8;K.Bunch=14;K.Leaves=8;K.Core=.80;K.Hang=.16;K.Snow=M.Season==3?.75:0;K.Gap=.08;K.Loose=.16;K.Bark=0x8a6a4c;
    Crown(M,Q,K,int(M.R.GetCurrentSeed()&1023));
    if(Shape==6){K.Length=17;K.Width=5.6;K.Hang=.3;}
    const bool Azalea=Shape==0&&M.Season==0,Mophead=Shape==1&&M.Season==1,Camellia=Shape==3&&M.Season==3;
    if(Shape==4&&M.Season<3)
    {
        // Hibiscus: flowers as big as a hand, each with its long pistil.
        FRandomStream H(77);static constexpr C Sorts[3][2]={{0xe8384f,0xff7f8a},{0xffb03a,0xffd98a},{0xf26aa6,0xffb8d6}};
        for(int I=0;I<(M.Lod==2?7:11);++I)
        {
            const auto& X=Q[I%Q.Num()];const double Z=.05+.90*H.FRand(),A=I*2.4+H.FRand(),Ring=FMath::Sqrt(1.-Z*Z);const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z),At=X.At+X.R*U*1.13,Out=(U+V(0,0,.25)).GetSafeNormal();bool In=false;for(const auto& Y:Q)In|=&Y!=&X&&((At-Y.At)/Y.R).SizeSquared()<1.;if(In)continue;
            const auto& Dye=Sorts[I%5==4?1:I%4==3?2:0];Blossom(M,At,Out,M.Lod==2?11:9.4,Dye[0],Dye[1],0x9a1f3c);
            if(M.Lod==0){const V Side=V::CrossProduct(Out,V(.3,.2,1)).GetSafeNormal()*.8,Tip=At+Out*9.5+V(0,0,-1);const double Soft=M.Bend(At.Z);const int G=M.Put(At-Side,Out,0xffd0c0,1,.5,Soft);M.Put(At+Side,Out,0xffd0c0,1,.5,Soft);M.Put(Tip+Side,Out,0xffd23f,1,.5,Soft);M.Put(Tip-Side,Out,0xffd23f,1,.5,Soft);M.Thin(G,G+1,G+2);M.Thin(G,G+2,G+3);}
        }
    }
    if(!Azalea&&!Mophead&&!Camellia)return;
    FRandomStream L(Shape*71+9);
    const int Count=Mophead?(M.Lod==2?7:10):Azalea?(M.Lod==0?34:M.Lod==1?22:12):10;
    for(int I=0;I<Count;++I)
    {
        const auto& X=Q[I%Q.Num()];const double Z=.15+.85*L.FRand(),A=I*2.4+L.FRand(),Ring=FMath::Sqrt(1.-Z*Z);
        const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z),At=X.At+X.R*U*1.04,Out=(U/X.R).GetSafeNormal();
        if(Mophead)
        {
            const C Tone=I%3==0?0x7f8df0:I%3==1?0xa98ff0:0x6fb4f2;const double Big=L.FRandRange(9.5f,12.5f);
            const int N=M.Lod==0?16:M.Lod==1?7:3;
            for(int J=0;J<N;++J)
            {
                const double Z2=1.-1.2*(J+.5)/N,A2=J*2.4,R2=FMath::Sqrt(FMath::Max(0.,1.-Z2*Z2));
                const V D=(V(R2*FMath::Cos(A2),R2*FMath::Sin(A2),Z2)+Out*.4).GetSafeNormal();
                Blossom(M,At+D*Big*.8,D,Big*(M.Lod==0?.42:M.Lod==1?.62:.95),Shade(Tone,.96+.1*L.FRand()),Mix(Tone,0xffffff,.35),0xf4f2ff);
            }
        }
        else Blossom(M,At,Out,(Azalea?6.6:8.5)*(M.Lod==2?1.4:1.),Azalea?(I%4?0xf0519a:0xf885bd):0xe23b4e,Azalea?0xffa8d2:0xf8707a,Azalea?0xb32a6c:0xffd35a);
    }
}

// A clipped hedge, 128 long, 38 deep, 50 high. Variant 0 plain, 1 with flowers. 2 to 5 are short pieces for gardens and troughs, 46 long, 24 deep, 34 high.
constexpr double Piece[3]={46,24,34};
void Hedge(FMaker& M,int Shape)
{
    M.Tall=60;M.Flex=.5;
    const FPaint Q=M.Season==2?FPaint{0x35794a,0x67a34e,0xb9cf5e}:ShrubPaint[M.Season][0];
    if(Shape>1){Clipped(M,V(0,0,Piece[2]*.5-1),V(Piece[0],Piece[1],Piece[2])*.5+V(1,0,0),8,Q,M.Lod==0?9.5:11.,Shape*5+M.Season,M.Lod==0?.85:.95);return;}
    Clipped(M,V(0,0,24.5),V(65,18.5,25),10,Q,9.6,Shape*31+M.Season);
    FRandomStream K(Shape*31+M.Season);
    if(M.Lod==0)for(int I=0;I<5;++I){const V P0[]={V(-52+I*26,K.FRandRange(-4.f,4.f),-4),V(-50+I*26,0,16)};const double R0[]={2.4,1.8};M.Limb(P0,R0,0x7a5a42,0x96755a,5);}
    if(Shape==1&&M.Season!=3)for(int I=0;I<(M.Lod==2?9:26);++I)
    {
        const double A=K.FRandRange(-.95f,.95f),D=K.FRandRange(-.8f,.8f);const bool Top=I%3!=2;
        Blossom(M,Top?V(A*64,D*18,51.5):V(A*64,(I%2?1:-1)*20.5,14+30*K.FRand()),Top?(V::UpVector+V(A*.2,D*.5,0)).GetSafeNormal():V(0,I%2?1:-1,.3).GetSafeNormal(),M.Lod==2?6.5:4.4,I%4?0xffffff:0xffd6e4,0xffffff,0xf7ca4a);
    }
}

// Low cushions of bedding flowers. Variant = colour: summer bedding, chrysanthemums in autumn, frosted pansies in winter.
constexpr C BedTone[3][8][2]={
    {{0xf2609f,0xffb0d0},{0xffffff,0xfff3da},{0xffcb2e,0xffe88a},{0x7d6be6,0xb8aefb},{0xf5533d,0xff9a6c},{0xd843a6,0xf79ad8},{0x4f9cf0,0xa9d4ff},{0xff8f2e,0xffc36a}},
    {{0xd8527e,0xf3a3b8},{0xfff4dc,0xffe3a6},{0xffb728,0xffd970},{0x9a68c8,0xcaa8e8},{0xd6452c,0xf58a52},{0xb23a78,0xe286b2},{0x8c86dc,0xbfbcf4},{0xf07c20,0xffb452}},
    {{0xe08fb0,0xf6cddd},{0xffffff,0xf1f5ff},{0xf3d98c,0xfbf0c8},{0x958be0,0xccc8f6},{0xcf6a72,0xf0b0b0},{0xb878b0,0xe6bfdf},{0x86b0e2,0xcadff7},{0xe6b07e,0xf6dabb}}};
void Bedding(FMaker& M,int Tone)
{
    M.Tall=30;M.Flex=.6;
    const FPaint Q=ShrubPaint[M.Season==2?1:M.Season][0];
    FCrown K;K.Paint=Q;K.Length=9;K.Width=5.6;K.Bunch=10;K.Leaves=6;K.Density=.8;K.Core=.84;K.Hang=0;K.Loose=0;K.Snow=M.Season==3?.55:0;
    const FPuff Dome[]={{V(0,0,5),V(25,25,14)}};
    Crown(M,Dome,K,Tone*7+3);
    FRandomStream L(Tone*13+5);
    const int Count=(M.Lod==0?24:M.Lod==1?19:9)*(M.Season==3?2:3)/3;const auto& Petals=BedTone[FMath::Max(0,M.Season-1)][Tone&7];
    for(int I=0;I<Count;++I)
    {
        const double Z=1.-.86*(I+.5)/Count,A=I*2.39996+L.FRand()*.4,Ring=FMath::Sqrt(1.-Z*Z);
        const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z);
        Blossom(M,V(0,0,5)+V(26,26,15.5)*U,(U+V(0,0,.4)).GetSafeNormal(),(M.Lod==2?11.:7.6)*L.FRandRange(.85f,1.15f),Petals[0],Petals[1],I%2?0xffe27a:0xfff6d8);
    }
}

void Berry(FMaker& M,int Shape)
{
    const bool Ripe=(Shape&1)==0;
    M.Tall=90;M.Flex=1.4;
    for(int I=0;I<5;++I){const double A=I*1.257+.3;const V Path[]={Rad(A,4,-4),Rad(A,15,26),Rad(A,30,54)};const double Rr[]={4.5,3,1.6};M.Limb(Path,Rr,0x8a5b3c,0xa87a4e,5);}
    TArray<FPuff> Q;Q.Add({V(2,0,54),V(42,40,32)});
    for(int I=0;I<4;++I){const double A=I*1.571+M.Rnd(0,.5);Q.Add({Rad(A,M.Rnd(30,37),M.Rnd(32,42)),V(M.Rnd(29,35),M.Rnd(28,33),M.Rnd(23,27))});}
    FCrown K;K.Paint=M.Season==2?FPaint{0x4b7a3d,0x93a946,0xe3c454}:M.Season==3?FPaint{0x3c7355,0x6d9d6a,0xb9d29a}:FPaint{0x2f8146,0x62b347,0xb9e35e};
    K.Length=15;K.Width=9.4;K.Bunch=17;K.Leaves=8;K.Core=.80;K.Hang=.25;K.Snow=M.Season==3?.5:0;K.Bark=0xa87a4e;
    Crown(M,Q,K,17);
    FRandomStream L(Shape*5+3);
    const int Count=Ripe?(M.Lod==2?12:28):7;const C Fresh=Goods[Tide::Berry].Shade;   // whatever fruit the shops call it
    for(int I=0;I<Count;++I)
    {
        const auto& X=Q[I%Q.Num()];const double Z=-.25+1.05*L.FRand(),A=I*2.4+L.FRand()*.7,Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
        const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z),At=X.At+X.R*U*1.06,Top=At+V(0,0,6);
        const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;
        const double Big=(Ripe?7.6:4.2)*(M.Lod==2?1.35:1.);
        M.Ball(At,Big,Ripe?(I%4==0?Shade(Fresh,.80):I%3?Fresh:Mix(Fresh,0xffffff,.22)):0xb9cf6a,0,M.Bend(At.Z),1.1,&Top);
        if(M.Lod==0&&Ripe)M.Ball(At+V(-2.4,-2.4,4.),2.,0xffd9de,0,M.Bend(At.Z),1.,&Top);
        M.B.Surf=Keep;
    }
}

// ---------------------------------------------------------------- trees

// Term rows for each species and shape. Winter crowns of leaf-dropping trees are never drawn.
FPaint TreePaint(ESpecies Kind,int Shape,int Term)
{
    switch(Kind)
    {
    case ESpecies::Camphor:
        if(Term==0)return Shape==1?FPaint{0x3b8a4a,0x7cc14e,0xd6ec6e}:FPaint{0x2f7f4c,0x5fb14d,0xb6e062};
        if(Term==1)return Shape==1?FPaint{0x2c764a,0x56a84a,0xb0dc58}:FPaint{0x256c4a,0x449a4c,0x98d057};
        if(Term==2)return Shape==0?FPaint{0x41804a,0x95ad48,0xf0cf52}:Shape==1?FPaint{0xa8402c,0xea7430,0xffc04a}:FPaint{0xb56a26,0xf0a42e,0xffe065};
        return FPaint{0x2f6d54,0x57916a,0xaacb93};
    case ESpecies::Pine:
        if(Term==2)return {0x235f50,0x44895a,0xa9c65e};
        if(Term==3)return {0x25605a,0x46846f,0x9cbf9c};
        return Term==0?FPaint{0x26744c,0x479c52,0x9ed65c}:FPaint{0x216a4c,0x3a8d50,0x86c658};
    case ESpecies::Citrus:
        if(Term==2)return {0x2f7644,0x62a243,0xc5d656};
        if(Term==3)return {0x316e50,0x5f9762,0xb0ce90};
        return Term==0?FPaint{0x358c47,0x6fbf49,0xc9ea65}:FPaint{0x297a45,0x50a647,0xa8db57};
    case ESpecies::Birch:
        if(Term==2)return {0xcf8b28,0xf8c338,0xffee8a};
        return Term==0?FPaint{0x5b9e4c,0x9bd156,0xe6f48c}:FPaint{0x4a9150,0x83c052,0xcfe874};
    case ESpecies::Cherry:
        if(Term==0)return Shape==0?FPaint{0xe07fa0,0xf9b4c8,0xffe9ee}:Shape==1?FPaint{0xe8a4b6,0xfdd6de,0xffffff}:FPaint{0xcf4f8a,0xf283b4,0xffc9de};
        if(Term==2)return Shape==1?FPaint{0xc05a28,0xf39a3a,0xffd96a}:FPaint{0xa83a34,0xea6440,0xffb060};
        return {0x2f7d4c,0x64b04d,0xbfe262};
    case ESpecies::Pandanus:return Term==3?FPaint{0x32705a,0x6a9c70,0xb8d29a}:Term==2?FPaint{0x3a7a48,0x7fae4a,0xdcd45e}:FPaint{0x2a7a4c,0x5aa84e,0xbce06a};
    case ESpecies::Frangipani:return Term==3?FPaint{0x32705a,0x66996e,0xb4cf9a}:Term==2?FPaint{0x47823f,0x9ab54a,0xecd55c}:FPaint{0x2c7f4a,0x58ad4c,0xb2e064};
    case ESpecies::Breadfruit:return Term==3?FPaint{0x2a6852,0x578f66,0xa6c890}:Term==2?FPaint{0x2f7443,0x72a446,0xd6cf58}:FPaint{0x1f6f45,0x3f9c4a,0x9ed659};
    case ESpecies::Banana:return Term==3?FPaint{0x35735a,0x74a578,0xbfd6a2}:Term==2?FPaint{0x47873f,0x93b548,0xe6d65e}:FPaint{0x2f8a46,0x6cbb48,0xcdec70};
    default:
        return Term==2?FPaint{0x2f7a48,0x6fa646,0xd8d45a}:Term==3?FPaint{0x2f7457,0x629a6c,0xb4d098}:FPaint{0x1d7446,0x3f9f4a,0xa6dc55};
    }
}
struct FBark {C Low,High;};
constexpr FBark Barks[]={{0x7a5b45,0xa07f5e},{0x8a5540,0xb87a55},{0x7c5a42,0xa07a56},{0xf0ece2,0xe2ddd2},{0x6d4a42,0x946a58},{0x9c8163,0xc2a681},
    {0x8f7f6a,0xb5a48a},{0x8d857b,0xb9b0a2},{0x7d6a58,0xa5917a},{0x8a9a4a,0xb9c468}};

// Bare boughs for winter: forks twice, ends in a spray of fine twigs, carries a line of snow.
void Twigs(FMaker& M,const V& From,const V& Along,double Length,double Radius,const FBark& Bark,int Depth,FRandomStream& L)
{
    const V End=From+(Along+V(0,0,.14)).GetSafeNormal()*Length,Mid=(From+End)*.5+V(0,0,-Length*.03)+Rad(L.FRand()*6.28,Length*.05);
    const V Path[]={From,Mid,End};const double Rr[]={Radius,Radius*.72,Radius*.40};
    M.Limb(Path,Rr,Bark.Low,Bark.High,5);
    const ESurf Keep=M.B.Surf;
    if(M.Lod<2)
    {
        M.B.Surf=ESurf::Leaf;
        const V Side=V::CrossProduct(End-From,V::UpVector).GetSafeNormal();int Row[3];
        for(int I=0;I<3;++I){const double W=Rr[I]*.95+.5;const V Q=Path[I]+V(0,0,Rr[I]*.80+.5);Row[I]=M.Put(Q-Side*W,(V::UpVector-Side*.3).GetSafeNormal(),SnowShade,1,0,M.Bend(Q.Z));M.Put(Q+Side*W,(V::UpVector+Side*.3).GetSafeNormal(),Snow,1,0,M.Bend(Q.Z));}
        for(int I=0;I<2;++I){M.Thin(Row[I],Row[I]+1,Row[I+1]);M.Thin(Row[I]+1,Row[I+1]+1,Row[I+1]);}
    }
    M.B.Surf=ESurf::Wood;
    const int Fine=Depth>0?3:7;
    for(int I=0;I<Fine;++I)
    {
        const double T=Depth>0?.35+.5*L.FRand():.15+.85*(I+1.)/Fine;const V Q=T<.5?FMath::Lerp(From,Mid,T*2):FMath::Lerp(Mid,End,T*2-1);
        const V D=(Along*.8+Rad(L.FRand()*6.28,.75,L.FRandRange(.05f,.65f))).GetSafeNormal();
        const double Len=L.FRandRange(24.f,46.f)*(M.Lod==2?1.5:1.),W=M.Lod==2?3.2:1.5;const V Side=V::CrossProduct(D,V(.3,.2,1)).GetSafeNormal()*W;
        const V N=(V::UpVector*.7+Side.GetSafeNormal()*.4).GetSafeNormal();const double Soft=M.Bend(Q.Z);
        const int G=M.Put(Q-Side,N,Bark.Low,.9,0,Soft);M.Put(Q+Side,N,Bark.Low,.9,0,Soft);M.Put(Q+D*Len,N,Shade(Bark.High,1.06),1,0,Soft);M.Thin(G,G+1,G+2);
    }
    M.B.Surf=Keep;
    if(Depth<=0||(M.Lod==2&&Depth<2))return;
    for(int I=0;I<3;++I)
    {
        const V Side=(Along*1.05+Rad(L.FRandRange(0.f,6.28f),.80,L.FRandRange(.05f,.60f))).GetSafeNormal();
        const double T=.42+.29*I;const V Q=T<.5?FMath::Lerp(From,Mid,T*2):FMath::Lerp(Mid,End,T*2-1);
        Twigs(M,Q,Side,Length*L.FRandRange(.58f,.74f),Radius*.55,Bark,Depth-1,L);
    }
}
void Roots(FMaker& M,double Radius,const FBark& Bark,int Count,double Reach)
{
    if(M.Lod==2)return;
    for(int I=0;I<Count;++I)
    {
        const double A=I*2*PI/Count+M.Rnd(-.3,.3),L=Reach*M.Rnd(.8,1.2);
        const V Path[]={Rad(A,Radius*.42,Radius*1.35),Rad(A,Radius*1.02,Radius*.40),Rad(A+M.Rnd(-.2,.2),L*.72,Radius*.06),Rad(A+M.Rnd(-.4,.4),L*1.05,-7)};
        const double Rr[]={Radius*.46,Radius*.36,Radius*.20,Radius*.09};
        M.Limb(Path,Rr,Shade(Bark.Low,.92),Bark.Low,7,0,0,.10);
    }
}
void FruitOn(FMaker& M,TConstArrayView<FPuff> Q,int Count,double Size,C A,C D,FRandomStream& L)
{
    const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;
    if(M.Lod==2)Count=Count*2/3;
    for(int I=0;I<Count;++I)
    {
        const auto& X=Q[I%Q.Num()];const double Z=-.55+1.25*L.FRand(),T=I*2.4+L.FRand(),Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
        const V U(Ring*FMath::Cos(T),Ring*FMath::Sin(T),Z),At=X.At+X.R*U*1.10-V(0,0,5),Top=At+V(0,0,Size);bool In=false;for(const auto& Y:Q)In|=&Y!=&X&&((At-Y.At)/Y.R).SizeSquared()<1.;if(In)continue;
        const double Big=Size*L.FRandRange(.86f,1.12f)*(M.Lod==2?1.25:1.);
        M.Ball(At,Big,Mix(A,D,L.FRand()),0,M.Bend(At.Z),.95,&Top);
        if(M.Lod==0)M.Petal(Top-V(0,0,1),(Rad(T)+V(0,0,.5)).GetSafeNormal(),V::UpVector,8,4.5,0x5fae45,0x8fd05a,M.Bend(At.Z),0.);
    }
    M.B.Surf=Keep;
}

// A frond of the coconut palm: a rib that rises and arches over, split leaflets that stand up in a V and hang at their ends.
// Rise is how steeply it starts, Sag how far it comes down. Withered ones are the brown skirt under the crown.
void PalmFrond(FMaker& M,const V& Hub,double A,double Rise,double Len,double Sag,C Low,C High,bool Withered,FRandomStream& L)
{
    const V Out=Rad(A),Side=Rad(A+PI*.5);const double Lean=L.FRandRange(-.10f,.10f);
    auto Along=[&](double S0){return Hub+Out*(Len*(S0-.13*S0*S0)*FMath::Cos(Rise*.62))+Side*(Len*Lean*S0*S0)+V(0,0,4+Len*(FMath::Sin(Rise*.62)*1.35*S0-Sag*S0*S0));};
    const int Pairs=M.Lod==0?(Withered?22:27):M.Lod==1?(Withered?9:14):5;
    const double Phase=.1+.8*L.FRand(),Soft=M.Bend(Hub.Z),Pitch=Len*.86/Pairs,Thick=Pitch*(M.Lod==0?(Withered?.95:.70):M.Lod==1?.84:1.);
    auto Dot=[&](const V& Q,const V& N,C K,double Open){return M.Put(Q,N,K,Open,Phase,Soft,(Q-Hub)*.36);};
    for(int J=0;J<Pairs;++J)
    {
        const double S0=.13+.85*(J+.5)/Pairs;const V At=Along(S0),Dir=(Along(S0+.04)-Along(S0-.04)).GetSafeNormal();
        const double Wide=(Withered?38.:58.)*FMath::Pow(FMath::Sin(PI*FMath::Min(1.,S0*.86+.17)),.75)+7;
        for(double Hand:{-1.,1.})
        {
            const double R1=L.FRandRange(.90f,1.08f),R2=L.FRand();const C K0=Mix(Low,High,S0*.62+.30*R2);
            const V D1=(Side*Hand*.92+Dir*(.42+.45*S0)+V(0,0,Withered?-.7:.24-.30*S0)).GetSafeNormal(),D2=(D1+V(0,0,Withered?-1.6:-.80-.35*S0)).GetSafeNormal();
            const V N=(V::UpVector*.84-Side*Hand*.30+Out*.18).GetSafeNormal(),N2=(N+Side*Hand*.75).GetSafeNormal(),W=Dir*Thick,Mid=At+D1*Wide*.55*R1;
            const double Shut=.70+.30*S0;
            if(M.Lod==2){const int G=Dot(At-W*.5,N,Shade(K0,.92),Shut);Dot(At+W*.5,N,Shade(K0,.96),Shut);Dot(Mid+D2*Wide*.45,N2,Shade(K0,1.05),1);M.Thin(G,G+1,G+2);continue;}
            const int G=Dot(At-W*.40,N,Shade(K0,.88),Shut);Dot(At+W*.40,N,Shade(K0,.94),Shut);
            Dot(Mid-W*.44,N,K0,.96);Dot(Mid+W*.40,N,Shade(K0,1.04),.98);Dot(Mid+D2*Wide*.46*R1+Dir*Thick*.3,N2,R2>.86&&!Withered?Mix(High,0xe9dc7a,.5):Shade(High,1.04),1);
            M.Thin(G,G+1,G+2);M.Thin(G+1,G+3,G+2);M.Thin(G+2,G+3,G+4);
        }
    }
    // The end of the rib carries a last pair that points forward.
    {const V End=Along(.985),Dir=(Along(1.)-Along(.94)).GetSafeNormal();for(double Hand:{-1.,1.}){const V D=(Dir+Side*Hand*.35+V(0,0,-.25)).GetSafeNormal();const int G=Dot(End-Side*Thick*.3,V::UpVector,High,1);Dot(End+Side*Thick*.3,V::UpVector,High,1);Dot(End+D*24,V::UpVector,Shade(High,1.05),1);M.Thin(G,G+1,G+2);}}
    if(M.Lod==2)return;
    const V P0[]={Along(-.01),Along(.12),Along(.34),Along(.62),Along(.98)};const double R0[]={5.,2.9,1.9,1.2,.4};const int Mark=M.B.Pos.Num();
    M.Limb(P0,R0,Withered?0x7a5c38:0x86a648,Withered?0x9a7a4e:0xb2cc6c,5);
    for(int G=Mark;G<M.B.Pos.Num();++G){M.B.UV[G]=P(double(uint8(ESurf::Leaf))+Phase*.9,Soft);const V Arm=(M.B.Pos[G]-Hub)*.36;M.S.Hinge[G]=FVector4f(float(Arm.X),float(Arm.Y),float(Arm.Z),1.f);}
}
// Coconut palm. The trunk leans and swells at the foot, every fallen frond has left a ring.
void CoconutPalm(FMaker& M,int Shape,bool InStreet,const FPaint& Paint,const FBark& Bark,double White,FRandomStream& L)
{
    const double Lean=Shape==0?34:Shape==1?14:-26,Top=Shape==1?392:Shape==2?330:362;
    const int Rings=M.Lod==0?24:M.Lod==1?9:4;
    TArray<V> Path;TArray<double> Rr;
    auto On=[&](double T){return V(-Lean*.5+Lean*T*T,6*FMath::Sin(T*2.6),-12+(Top+12)*T);};
    auto Thick=[&](double T){return FMath::Lerp(13.6,9.6,FMath::Sqrt(T))+12.*FMath::Square(FMath::Max(0.,1.-T*7.))+2.*FMath::SmoothStep(.93,1.,T);};
    if(M.Lod==0)for(int I=0;I<Rings;++I){const double T=double(I)/Rings,T1=T+.80/Rings;Path.Add(On(T));Rr.Add(Thick(T)*1.075);Path.Add(On(T1));Rr.Add(Thick(T1)*.93);}
    else for(int I=0;I<Rings;++I){const double T=double(I)/Rings;Path.Add(On(T));Rr.Add(Thick(T)*(I%2?.94:1.04));}
    Path.Add(On(1.));Rr.Add(Thick(1.));
    const int Mark=M.B.Pos.Num();M.Limb(Path,Rr,Bark.Low,Bark.High,M.Lod==0?13:9,.22,White,0,true);
    if(M.Lod==0){const int Sides=13;for(int I=Mark;I<M.B.Pos.Num();++I)if(((I-Mark)/Sides)%2)M.B.Col[I]=FColor(uint8(M.B.Col[I].R*.84),uint8(M.B.Col[I].G*.80),uint8(M.B.Col[I].B*.78),M.B.Col[I].A);}
    const V Hub=Path.Last();
    if(M.Lod<2)
    {
        // Brown fibre where the old stalks were, and the sheath the new ones come out of.
        const V P0[]={Hub+V(0,0,-16),Hub+V(0,0,-2),Hub+V(0,0,14)};const double R0[]={10.5,14.5,7.};M.Limb(P0,R0,0x8a6c48,0xb2a058,9,0,0,.22);
    }
    const int Fronds=M.Lod==2?11:Shape==1?19:17;
    for(int I=0;I<Fronds;++I)
    {
        const double T=double(I)/Fronds,A=I*2.39996+Shape*1.3+L.FRandRange(-.12f,.12f),Rise=FMath::Lerp(1.62,-.12,FMath::Pow(T,.8)),Len=FMath::Lerp(138.,184.,FMath::Sqrt(T))*L.FRandRange(.90f,1.07f);
        const C Low=Mix(Paint.Deep,Paint.Mid,.30+.45*(1.-T)),High=M.Season==3&&T<.4?Mix(Paint.Lit,Snow,.55):Mix(Paint.Mid,Paint.Lit,.50+.50*(1.-T));
        PalmFrond(M,Hub,A,Rise,Len,FMath::Lerp(.52,.86,T)*L.FRandRange(.9f,1.12f),Low,High,false,L);
    }
    if(M.Lod<2&&M.Season!=3){const V Tip=Hub+V(3,2,96);M.Strap(Hub+V(0,0,6),(Tip-Hub).GetSafeNormal(),92,9,.02,.5,Mix(Paint.Mid,Paint.Lit,.6),0xe4ee8e,M.Lod?2:3,M.Bend(Hub.Z),M.Bend(Hub.Z));}   // the spear in the middle
    if(InStreet)return;
    for(int I=0;I<(Shape==1?4:3);++I)if(M.Lod<2)PalmFrond(M,Hub-V(0,0,8),I*2.1+Shape*2.1+.7,-.72,L.FRandRange(84.f,112.f),1.30,0x7d5c34,0xb08a52,true,L);
    const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;const double Soft=M.Bend(Hub.Z);
    for(int B0=0;B0<2;++B0)
    {
        // Two bunches on their stalks, not all of them ripe.
        const double A0=B0*2.6+Shape+.4;const V Root=Hub+Rad(A0,7,2),Low=Hub+Rad(A0,19,-9);
        if(M.Lod==0){const V P0[]={Root,Hub+Rad(A0,17,4),Low};const double R0[]={1.7,1.4,1.1};M.Limb(P0,R0,0xb09a52,0xc9bb68,5);}
        for(int I=0;I<(M.Lod==2?2:5);++I){const V At=Low+Rad(A0+(I-2)*.62,I%2?9.5:4,I%2?-7:-13-I);M.Ball(At,M.Lod==2?13:9.2,I%3==0?0xb9954e:I%3==1?0x86a93d:0x9fb84a,0,Soft,1.16);if(M.Lod==0)M.Ball(At+V(0,0,9.6),3.,0x8d7440,0,Soft,.5);}
    }
    M.B.Surf=Keep;
}
// Pandanus: stands on stilts, forks like a candlestick and ends in whorls of long folded leaves. The fruit looks like a pineapple.
void PandanusTree(FMaker& M,int Shape,const FPaint& Paint,const FBark& Bark,FRandomStream& L)
{
    const double High=Shape==1?1.12:Shape==2?.92:1.;const V Fork(10-Shape*9.,Shape*6.-4,176*High);
    {const V P0[]={V(0,0,34),V(-4,2,92),Fork};const double R0[]={12.5,11.5,11.};M.Limb(P0,R0,Bark.Low,Bark.High,9,0,0,.09);}
    const int Stilts=M.Lod==2?5:9;
    for(int I=0;I<Stilts;++I){const double A=I*2*PI/Stilts+L.FRandRange(-.2f,.2f),Z=52+I%3*15.,R=L.FRandRange(34.f,56.f);const V P0[]={V(-2,0,Z),Rad(A,R*.52,Z*.72),Rad(A,R,-8)};const double R0[]={3.8,3.6,3.1};M.Limb(P0,R0,Shade(Bark.Low,.95),Bark.High,6);}
    const int Arms=Shape==0?4:Shape==1?5:3;
    for(int I=0;I<Arms;++I)
    {
        const double A=I*2*PI/Arms+Shape*.8,Out=L.FRandRange(58.f,84.f),Z=(262+L.FRandRange(-30.f,36.f))*High;const V Hub=Fork+Rad(A,Out,Z-Fork.Z);
        {const V P0[]={Fork-V(0,0,8),Fork+Rad(A,Out*.62,(Z-Fork.Z)*.34),Hub-V(0,0,4)};const double R0[]={8.6,7.4,6.8};M.Limb(P0,R0,Bark.Low,Bark.High,8,0,0,.08);}
        const int Leaves=M.Lod==0?22:M.Lod==1?15:9;const double Soft=M.Bend(Hub.Z);
        for(int J=0;J<Leaves;++J)
        {
            const double T=(J+.5)/Leaves,A2=J*2.39996+I,Up=FMath::Lerp(1.35,-.15,T);const V Along=Rad(A2,FMath::Cos(Up),FMath::Sin(Up)).GetSafeNormal();
            const C K=M.Season==3&&T<.5?Mix(Paint.Lit,Snow,.6):Mix(Paint.Mid,Paint.Lit,.9-.8*T);
            M.Strap(Hub+V(0,0,(1.-T)*13-5),Along,L.FRandRange(84.f,112.f)*(M.Lod==2?1.05:1.),M.Lod==2?17:M.Lod==1?11.5:9.4,.34+.34*T,.42,Mix(Paint.Deep,Paint.Mid,.45),K,M.Lod==0?5:M.Lod==1?3:2,Soft,Soft,.22,0,-1,&Hub);
        }
        if(M.Lod<2&&I%2==0)
        {
            const V At=Hub+Rad(A+.5,13,-20);const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;M.Ball(At,10.5,M.Season==3?0xc9a24a:0xe8963a,0,Soft,1.18,&Hub);
            if(M.Lod==0)for(int J=0;J<26;++J){const double Zz=1.-2.*(J+.5)/26,A3=J*2.4,Q=FMath::Sqrt(1.-Zz*Zz);const V U(Q*FMath::Cos(A3),Q*FMath::Sin(A3),Zz);M.Ball(At+U*V(10.4,10.4,12.2),2.7,J%3?0xf2a648:0xd9d05c,0,Soft,1,&Hub);}
            M.B.Surf=Keep;
        }
    }
}
// Frangipani: thick grey arms that fork again and again, bare to the last hand's breadth, and there a whorl of leaves with flowers in it.
void FrangipaniTree(FMaker& M,int Shape,bool InStreet,const FPaint& Paint,const FBark& Bark,double White,FRandomStream& L)
{
    const double Up=InStreet?168:64;const C Petal=Shape==0?0xfffaf0:Shape==1?0xffb7c6:0xfff3cf,Edge=Shape==1?0xff8fae:0xffffff,Heart=Shape==1?0xffc65a:0xffc93c;
    const V Fork=InStreet?V(3,0,Up):V(8,-4,Up);
    {const V P0[]={V(0,0,-12),V(-2,1,Up*.45),Fork};const double R0[]={InStreet?15.:19.,InStreet?12.:15.,InStreet?11.:14.};M.Limb(P0,R0,Bark.Low,Bark.High,10,.34,White,.06);}
    if(!InStreet)Roots(M,15,Bark,4,34);
    struct FTip {V At,Dir;};TArray<FTip> Tips;
    TFunction<void(const V&,const V&,double,double,int)> Grow=[&](const V& From,const V& Dir,double Long,double R,int Depth)
    {
        const V End=From+Dir*Long,Mid=(From+End)*.5+V(0,0,-Long*.06);const V P0[]={From-Dir*R*.6,Mid,End};const double R0[]={R,R*.86,R*.80};M.Limb(P0,R0,Bark.Low,Bark.High,Depth?8:6);
        if(!Depth){Tips.Add({End,Dir});return;}
        const int Arms=Depth==2?3:Depth==1&&L.FRand()<.5?3:2;const double Turn=L.FRand()*6.28;
        for(int I=0;I<Arms;++I)Grow(End,(Dir*.62+Rad(Turn+I*2*PI/Arms,.80,.20)).GetSafeNormal(),Long*L.FRandRange(.62f,.80f),R*.74,Depth-1);
    };
    const int Main=3;const double Turn=Shape*.9;
    for(int I=0;I<Main;++I){const double A=Turn+I*2*PI/Main;Grow(Fork-V(0,0,4),Rad(A,.74,Shape==2?.92:.70).GetSafeNormal(),InStreet?52:66,InStreet?8.:9.6,2);}
    FBox All(ForceInit);for(const auto& X:Tips)All+=X.At;const V Center=All.GetCenter()-V(0,0,40);
    if(M.Lod==2)M.Core(All.GetCenter(),All.GetExtent()*V(.8,.8,.5)+V(6),Mix(Paint.Deep,Paint.Mid,.35),.7,1.);
    for(const auto& X:Tips)
    {
        const V Out=(X.At-Center).GetSafeNormal(),Dir=(X.Dir*.5+V(0,0,.7)).GetSafeNormal(),E1=V::CrossProduct(V::RightVector,Dir).GetSafeNormal(),E2=V::CrossProduct(Dir,E1);const int Leaves=M.Lod==0?13:M.Lod==1?9:5;const double Spin=L.FRand()*6.28,Tone0=L.FRandRange(-.14f,.14f);
        for(int J=0;J<Leaves;++J)
        {
            const double T=(J+.5)/Leaves,A=Spin+J*2.39996,R1=L.FRand();const V Way=E1*FMath::Cos(A)+E2*FMath::Sin(A),Along=(Way*(.55+.5*T)+Dir*(.80-.85*T)).GetSafeNormal(),Side=V::CrossProduct(Dir,Way),Face=V::CrossProduct(Along,Side).GetSafeNormal()*(V::DotProduct(V::CrossProduct(Along,Side),Dir)<0?-1.:1.);
            C K=Ramp(Paint,.56+Tone0+(R1-.5)*.22+(.5-T)*.25+.16*Out.Z);if(M.Season==3&&R1<.5)K=Mix(SnowShade,Snow,R1*2);
            M.Leaf(X.At-Dir*(T*9),Along,Face,(M.Lod==2?50:37)*FMath::Lerp(.72,1.08,T),(M.Lod==2?21:12.5)*FMath::Lerp(.8,1.05,T),(Dir*.5+Out*.45+Way*.25).GetSafeNormal(),Shade(Mix(K,Paint.Deep,.34),.97),Shade(K,1.05),.74+.26*(1.-T),1.,L,.20,.26);
        }
        if(M.Season<3&&L.FRand()<(M.Season==2?.35:.78))for(int J=0;J<(M.Lod==0?5:M.Lod==1?3:2);++J)
        {
            const V Dome=(Dir+(E1*FMath::Cos(J*2.4+Spin)+E2*FMath::Sin(J*2.4+Spin))*.75).GetSafeNormal();Blossom(M,X.At+Dir*7+Dome*9,Dome,M.Lod==0?7.2:M.Lod==1?9.:13.,Petal,Edge,Heart);
        }
    }
}
// A clump of bananas: stems wrapped in their own leaves, paddles as long as a person that the wind has torn, one bunch with its purple bud.
void BananaClump(FMaker& M,int Shape,const FPaint& Paint,FRandomStream& L)
{
    const int Stems=Shape==1?2:3;M.Tall=300;
    for(int I=0;I<Stems;++I)
    {
        const double A=I*2.2+Shape,High=(I==0?196.:I==1?150.:104.)*(Shape==2?1.1:1.);const V Foot=Rad(A,I?26+I*7.:4,-8),Hub=Foot+Rad(A,High*.09,High);
        const V P0[]={Foot,FMath::Lerp(Foot,Hub,.45)+V(1.5,-1,0),Hub};const double R0[]={12.5-I*1.6,9.6-I,6.2};M.Limb(P0,R0,0x8f8a4c,0xb9c86a,9,.12,0,.07);
        if(M.Lod==0)for(int J=0;J<3;++J){const double T=.18+J*.22,A2=A+J*2.1;const V At=FMath::Lerp(Foot,Hub,T)+Rad(A2,9.4-J);M.Strap(At,Rad(A2,.35,.9).GetSafeNormal(),34,9,.9,.1,0xa3874c,0xc9ad6a,3,0,.1);}   // dry sheaths
        const int Leaves=M.Lod==2?6:I==2?6:9;const double Soft=M.Bend(Hub.Z);
        for(int J=0;J<Leaves;++J)
        {
            const double T=(J+.5)/Leaves,A2=J*2.39996+A,Up=FMath::Lerp(1.42,.10,T),Long=(I==2?92.:134.)*L.FRandRange(.86f,1.08f);const V Along=Rad(A2,FMath::Cos(Up),FMath::Sin(Up)).GetSafeNormal(),Stalk=Hub+Along*(M.Lod==2?6.:19.);
            if(M.Lod<2){const V Q0[]={Hub-V(0,0,6),Stalk+Along*4};const double Q1[]={2.9,1.7};M.Limb(Q0,Q1,0x9db257,0xb9ca6a,5);}
            const bool Old=T>.86&&M.Season!=0;const C Low=Old?0x9c8a44:Mix(Paint.Deep,Paint.Mid,.62-.3*T),K=Old?0xd8bb5a:M.Season==3&&T<.5?Mix(Paint.Lit,Snow,.55):Mix(Paint.Mid,Paint.Lit,.95-.75*T);
            M.Strap(Stalk,Along,Long,(I==2?25.:34.)*(M.Lod==2?1.1:1.),.30+.52*T,.26,Low,K,M.Lod==0?9:M.Lod==1?6:3,Soft*.9,FMath::Min(1.2,Soft*1.25),.42,M.Lod==2?0:J%3==0?1:3,-1,&Hub);
        }
        if(I==0&&M.Season>0&&M.Lod<2)
        {
            const V Q0[]={Hub+V(0,0,2),Hub+Rad(A+1.2,26,12),Hub+Rad(A+1.2,34,-22),Hub+Rad(A+1.2,33,-64)};const double Q1[]={2.6,2.4,2.,1.5};M.Limb(Q0,Q1,0x8fa04c,0x9fae58,6);
            const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;const C Ripe=M.Season==1?0x9cc24a:0xf2cd3c;
            for(int R=0;R<4;++R)for(int J=0;J<(M.Lod?5:8);++J){const double A3=J*2*PI/(M.Lod?5:8)+R*.4,Q=10.5-R*1.3;const V At=Hub+Rad(A+1.2,33.6,-18-R*9.5)+Rad(A3,Q);const int Mark=M.B.Pos.Num();M.B.Tube(At-Rad(A3,5)-V(0,0,3),At+Rad(A3,.6)+V(0,0,5.5),2.4,1.3,J%2?Ripe:Shade(Ripe,.93),5,true);M.Firm(Mark,0,Soft);}
            M.Ball(Hub+Rad(A+1.2,33,-70),6.4,0x8a3a63,0,Soft,1.5);M.B.Surf=Keep;
        }
    }
    if(M.Lod<2)for(int I=0;I<3;++I){const double A=I*2.1+1.1;for(int J=0;J<3;++J)M.Strap(Rad(A,30,0),Rad(A+J*2.1,.45,1.).GetSafeNormal(),42+J*8,12,.25,.4,Paint.Mid,Paint.Lit,M.Lod?3:4,0,.4);}                    // young shoots
}

void Tree(FMaker& M,ESpecies Kind,int Variant)
{
    const int Shape=Variant&7;const bool InStreet=(Variant&Street)!=0;
    const int Term=M.Season;
    const FPaint Paint=TreePaint(Kind,Shape,Term);
    const FBark Bark=Barks[int(Kind)];
    const double White=InStreet?150.:0.;
    M.Tall=430;M.Flex=1.;
    FRandomStream L(int(Kind)*97+Variant*13+5);
    const bool Drops=Kind==ESpecies::Birch||Kind==ESpecies::Cherry||(Kind==ESpecies::Camphor&&Shape!=0);
    const bool Bare=Term==3&&Drops;
    TArray<FPuff> Q;FCrown K;K.Paint=Paint;K.Snow=Term==3?.80:0;K.Order=Term==2&&Drops?1.:0;K.Bark=Bark.High;
    if(Kind==ESpecies::Palm){CoconutPalm(M,Shape,InStreet,Paint,Bark,White,L);return;}
    if(Kind==ESpecies::Pandanus){PandanusTree(M,Shape,Paint,Bark,L);return;}
    if(Kind==ESpecies::Frangipani){FrangipaniTree(M,Shape,InStreet,Paint,Bark,White,L);return;}
    if(Kind==ESpecies::Banana){BananaClump(M,Shape,Paint,L);return;}
    const bool Pink=Kind==ESpecies::Cherry&&Term==0;
    if(Pink){K.Kind=FCrown::Flowers;K.Length=23;K.Bunch=25;K.Leaves=7;K.Core=M.Lod==0?.82:.88;K.Inside=.97;K.Gap=.03;K.Loose=.14;K.Heart=Shape==1?0xf3a9bd:0xe0608a;}
    if(Kind==ESpecies::Breadfruit){K.Kind=FCrown::Fingers;K.Length=47;K.Width=40;K.Bunch=40;K.Leaves=6;K.Core=.68;K.Hang=.55;K.Gap=.04;}
    if(InStreet)
    {
        // Nursery tree: straight clear stem, crown lifted off the pavement. Round, spreading or upright.
        const V Path[]={V(0,0,-14),V(2,0,60),V(-1,2,150),V(2,0,232),V(0,0,316)};const double Rr[]={14.5,12,10.8,9,4};
        M.Limb(Path,Rr,Bark.Low,Bark.High,9,.36,White,.085);
        const int Form=Kind==ESpecies::Cherry&&Shape==2?0:Shape;                     // blossom stays round
        const double Wide=Form==1?1.10:Form==2?.84:.97,High=Form==1?.86:Form==2?1.20:1.03;
        for(int I=0;I<5;++I){const double A=I*1.2566+.4+Shape,Z=196+I%3*18.;const V P0[]={V(0,0,Z),Rad(A,30*Wide,Z+42*High),Rad(A,68*Wide,Z+88*High)};const double R0[]={6.4,4.8,2.2};M.Limb(P0,R0,Bark.Low,Bark.High,6);}
        if(M.Lod<2)
        {
            // Two stakes and a strap hold it until the roots do.
            const int Mark=M.B.Pos.Num();const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Wood;for(double E:{-1.,1.})M.B.Tube(V(0,E*25,-6),V(0,E*24,112),2.7,2.5,0xc9a06c,6,true);M.Firm(Mark,0,0,.95);
            const int Tie=M.B.Pos.Num();M.B.Surf=ESurf::Paint;for(double E:{-1.,1.})M.B.Tube(V(0,E*24,98),V(0,E*9,101),1.5,1.5,0x3c5a4a,5,false);M.B.Tube(V(1,0,98),V(1,0,104),12.6,12.6,0x3c5a4a,10,false);M.Firm(Tie,0,0,.95);M.B.Surf=Keep;
        }
        if(Bare){for(int I=0;I<6;++I){const double A=I*1.047+.3;Twigs(M,V(0,0,225+I*14.),Rad(A,.75,.8).GetSafeNormal(),78,5.5,Bark,2,L);}Twigs(M,V(0,0,300),V::UpVector,80,5,Bark,2,L);return;}
        if(Form==1)
        {
            Q.Add({V(-8,6,322),V(74,70,48)});
            for(int I=0;I<6;++I){const double A=I*1.0472+L.FRand()*.5,R=L.FRandRange(66.f,84.f);Q.Add({Rad(A,R,276+L.FRand()*34.),V(56,53,40)*L.FRandRange(.88f,1.12f)});}
        }
        else if(Form==2)
        {
            Q.Add({V(6,-4,384),V(62,60,54)});Q.Add({V(-10,8,342),V(72,70,56)});
            for(int I=0;I<5;++I){const double A=I*1.2566+L.FRand()*.5;Q.Add({Rad(A,L.FRandRange(44.f,58.f),268+L.FRand()*46.),V(54,51,46)*L.FRandRange(.90f,1.10f)});}
        }
        else
        {
            Q.Add({V(10,-8,356),V(70,66,56)});Q.Add({V(-14,10,318),V(80,78,66)});
            for(int I=0;I<6;++I){const double A=I*1.0472+L.FRand()*.5;Q.Add({Rad(A,L.FRandRange(58.f,76.f),268+L.FRand()*62.),V(52,50,44)*L.FRandRange(.86f,1.14f)});}
        }
        if(Kind==ESpecies::Breadfruit)for(auto& X:Q)X.R*=.94;
        Crown(M,Q,K,Variant*3+int(Kind)+11);
        return;
    }
    if(Kind==ESpecies::Camphor||Kind==ESpecies::Breadfruit)
    {
        const bool Bread=Kind==ESpecies::Breadfruit;
        const V Tilt=Rad(Shape*2.1+.4,12);
        const V Path[]={V(0,0,-16),V(3,1,34),Tilt*.6+V(0,0,92),Tilt+V(0,0,Bread?168:140)};const double Rr[]={Bread?25.:30.,Bread?19.:24.,Bread?16.:21.,Bread?14.:19.};
        M.Limb(Path,Rr,Bark.Low,Bark.High,11,.62,0,Bread?.05:.13);Roots(M,Bread?19:25,Bark,Bread?5:7,Bread?46:66);
        const int Arms=Bread?4:5;const double Wide=(Shape==2?1.12:Shape==1?.94:1.02)*(Bread?.84:1.),High=(Shape==1?1.12:Shape==2?.88:1.)*(Bread?1.10:1.);
        for(int I=0;I<Arms;++I)
        {
            const double A=I*2*PI/Arms+Shape*.7+L.FRandRange(-.24f,.24f),Out=L.FRandRange(82.f,116.f)*Wide,Z=(252+L.FRandRange(-26.f,34.f))*High;
            const V P0[]={Tilt+V(0,0,(Bread?142:114)+I*5.),Tilt+Rad(A,Out*.42,186*High),Rad(A,Out,Z)};const double R0[]={12.5,9.2,4.2};
            M.Limb(P0,R0,Bark.Low,Bark.High,8,0,0,.08);
            if(Bare){Twigs(M,P0[1],(Rad(A,.8,.75)).GetSafeNormal(),84,7,Bark,2,L);continue;}
            // Three lumps to an arm, none like the other.
            Q.Add({Rad(A,Out*.95,Z+14),V(66,62,47)*V(Wide,Wide,High)*L.FRandRange(.86f,1.12f)});
            Q.Add({Rad(A+.46,Out*.74,Z+50*High),V(54,51,40)*L.FRandRange(.88f,1.12f)});
            if(I%2==0||Shape==2)Q.Add({Rad(A-.42,Out*1.16,Z-30),V(47,44,31)*L.FRandRange(.9f,1.1f)});
        }
        if(Bare){Twigs(M,Tilt+V(0,0,138),V(.08,0,1).GetSafeNormal(),130,12,Bark,2,L);return;}
        Q.Add({V(6,-4,342*High),V(84,80,54)*V(Wide,Wide,1)});Q.Add({V(-30,26,314*High),V(68,64,48)});if(Shape==1)Q.Add({V(12,8,374*High),V(66,62,46)});
        Crown(M,Q,K,Shape*7+3+Bread*40);
        if(Bread&&Term!=0)FruitOn(M,Q,Term==3?6:14,Term==1?9.5:11.5,0x9cc54c,0xc9d264,L);
        if(!Bread&&Shape==0)for(int I=0;I<(M.Lod==0?18:8);++I)   // hanging roots of the old banyan
        {
            const double A=I*2.4,D=L.FRandRange(36.f,96.f),Top=L.FRandRange(196.f,232.f),Low=L.FRandRange(44.f,134.f);
            const V From=Rad(A,D,Top),Mid=Rad(A+.05,D+2,(Top+Low)*.5);const V Side=Rad(A+1.57,1.5);const double S0=M.Bend(Top);
            const int J=M.Put(From-Side,Rad(A),0x9a7a5a,.7,0,S0);M.Put(From+Side,Rad(A),0x8a6a4c,.7,0,S0);M.Put(Mid-Side*.8,Rad(A),0xa98a66,.8,0,S0);M.Put(Mid+Side*.8,Rad(A),0x9a7a5a,.8,0,S0);M.Put(Rad(A,D+3,Low),Rad(A),0xc0a27c,.9,0,S0);M.Thin(J,J+1,J+2);M.Thin(J+1,J+3,J+2);M.Thin(J+2,J+3,J+4);
        }
    }
    else if(Kind==ESpecies::Pine)
    {
        // Coastal pine, pushed over by years of sea wind. Loose plates of needles on bare arms.
        const double Push=Shape==0?1.:Shape==1?.65:1.25,High=Shape==1?1.10:Shape==2?.90:1.;
        const V Path[]={V(-26,0,-14),V(-20,2,40),V(-6,-5,118*High),V(16*Push,4,200*High),V(38*Push,-2,280*High),V(58*Push,2,350*High)};
        const double Rr[]={23,18,15,12.2,9,4.5};
        M.Limb(Path,Rr,Bark.Low,Bark.High,10,.55,0,.14);Roots(M,19,Bark,6,52);
        struct FPad {double X,Y,Z,R,T;};
        const FPad Pads[]={{66*Push,0,366,80,5},{102*Push,54,316,66,4},{108*Push,-48,296,62,4},{20*Push,78,286,66,4},{28*Push,-84,262,66,3},{-46,22,248,56,3},{116*Push,20,246,50,3}};
        for(int I=0;I<(Shape==1?7:6);++I)
        {
            const auto& X=Pads[I];const V At(FMath::Min(X.X,128.),X.Y,X.Z*High);
            const V Joint=Path[int(X.T)-1]+(Path[int(X.T)]-Path[int(X.T)-1])*.55;
            const V P0[]={Joint,FMath::Lerp(Joint,At,.55)+V(0,0,-12),At-V(0,0,8)};const double R0[]={7.2,5,2.5};
            M.Limb(P0,R0,Bark.Low,Bark.High,7,0,0,.08);
            if(M.Lod<2)for(int J=0;J<4;++J){const V End=At+Rad(J*1.571+I,X.R*.66,-3);const V P1[]={FMath::Lerp(Joint,At,.72)-V(0,0,8),End};const double R1[]={2.6,1.1};M.Limb(P1,R1,Bark.Low,Bark.High,4);}
            // A plate is two or three lumps, never a disc.
            const double Way=I*1.9+Shape;const FPuff Lumps[]={{At,V(X.R*.80,X.R*.72,X.R*.27)},{At+Rad(Way,X.R*.52,-5),V(X.R*.54,X.R*.50,X.R*.21)},{At+Rad(Way+2.5,X.R*.50,5),V(X.R*.50,X.R*.46,X.R*.22)}};
            for(int P1=0;P1<3;++P1)
            {
                const auto& Pad=Lumps[P1];M.Core(Pad.At-V(0,0,3),Pad.R*V(.80,.80,.52),Mix(Paint.Deep,Paint.Mid,.30),.62,1.);
                const int Tufts=(M.Lod==0?64:M.Lod==1?27:9)*(P1?55:100)/100,Needles=M.Lod==0?9:M.Lod==1?6:4;
                for(int J=0;J<Tufts;++J)
                {
                    const double Z=1.-1.20*(J+.5)/Tufts,A=J*2.39996+I+P1,Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
                    const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z),From=Pad.At+Pad.R*U*L.FRandRange(.72f,1.f);bool In=false;for(int K0=0;K0<3;++K0)In|=K0!=P1&&((From-Lumps[K0].At)/Lumps[K0].R).SizeSquared()<.55;if(In)continue;
                    const V Out=(U*V(1,1,1.5)+V(0,0,.62)+V(L.FRand()-.5,L.FRand()-.5,0)*.5).GetSafeNormal(),Light=((U/Pad.R).GetSafeNormal()*.6+V(0,0,.55)).GetSafeNormal();
                    const double Lit=.40+.26*FMath::Max(0.,Z)+L.FRandRange(-.18f,.18f)-I*.012;
                    const bool White2=Term==3&&Z>.35&&L.FRand()<.8;const C Tone=White2?Mix(SnowShade,Snow,L.FRand()):Ramp(Paint,Lit);
                    const V X2=V::CrossProduct(FMath::Abs(Out.Z)>.9?V::ForwardVector:V::UpVector,Out).GetSafeNormal(),Y2=V::CrossProduct(Out,X2);const double Spin=L.FRand()*6.28,Phase=.1+.85*L.FRand(),Soft=M.Bend(From.Z);
                    for(int N=0;N<Needles;++N)
                    {
                        const double A2=Spin+N*2.39996,Wide=.32+.62*double(N)/Needles;const V Ray=X2*FMath::Cos(A2)+Y2*FMath::Sin(A2),Along=(Out*(1.05-Wide*.75)+Ray*Wide).GetSafeNormal();
                        const double Len=(M.Lod==0?20.:M.Lod==1?26.:44.)*L.FRandRange(.78f,1.16f),Wid=M.Lod==0?3.3:M.Lod==1?6.2:15.;const V Side=V::CrossProduct(Along,Out+Ray*.01).GetSafeNormal()*Wid*.5,N0=(Light+Ray*.35).GetSafeNormal();
                        const int G=M.Put(From-Side,N0,Shade(Mix(Tone,Paint.Deep,.45),.95),.66+.24*FMath::Max(0.,Z),Phase,Soft,-Side);
                        M.Put(From+Side,N0,Shade(Mix(Tone,Paint.Deep,.45),.95),.66+.24*FMath::Max(0.,Z),Phase,Soft,Side);
                        M.Put(From+Along*Len,N0,Shade(Tone,1.06),1.,Phase,Soft,Along*Len);
                        M.Thin(G,G+1,G+2);
                    }
                }
            }
            if(M.Lod==0&&Term>0)for(int J=0;J<2;++J){const V Cone=At+Rad(J*2.7+I,X.R*.6,-X.R*.16);M.B.Surf=ESurf::Wood;M.Ball(Cone,4.6,0x8a5c3a,0,M.Bend(Cone.Z),1.35);M.B.Surf=ESurf::Leaf;}
        }
    }
    else if(Kind==ESpecies::Citrus)
    {
        const V Path[]={V(0,0,-10),V(3,0,30),V(4,1,72)};const double Rr[]={17.5,14.5,12.5};
        M.Limb(Path,Rr,Bark.Low,Bark.High,9,.5,0,.07);Roots(M,15,Bark,5,40);
        const double Wide=Shape==1?1.10:1.,High=Shape==2?1.14:1.;
        for(int I=0;I<5;++I)
        {
            const double A=I*1.2566+Shape*.5;const V P0[]={V(4,1,62+I*2.),Rad(A,38,112*High),Rad(A,76*Wide,158*High)};const double R0[]={7.6,5.3,2.4};
            M.Limb(P0,R0,Bark.Low,Bark.High,7);
            Q.Add({Rad(A,78*Wide,(160+L.FRandRange(-14.f,18.f))*High),V(56,53,45)*L.FRandRange(.88f,1.12f)});
            Q.Add({Rad(A+.6,48*Wide,(206+L.FRandRange(-10.f,14.f))*High),V(48,46,38)*L.FRandRange(.9f,1.1f)});
        }
        Q.Add({V(0,0,236*High),V(66*Wide,64*Wide,44)});
        K.Length=20;K.Width=12.4;K.Bunch=23;K.Hang=.32;K.Core=.78;
        Crown(M,Q,K,Shape*5+9);
        if(Term==0)for(int I=0;I<(M.Lod==0?84:M.Lod==1?46:18);++I)
        {
            const auto& X=Q[I%Q.Num()];const double Z=-.1+1.05*L.FRand(),A=I*2.4+L.FRand(),Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
            const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),FMath::Min(1.,Z)),At=X.At+X.R*U*1.12;bool In=false;for(const auto& Y:Q)In|=&Y!=&X&&((At-Y.At)/Y.R).SizeSquared()<1.;if(In)continue;
            Blossom(M,At,(U+V(0,0,.3)).GetSafeNormal(),M.Lod==2?9.:6.4,0xffffff,0xfff2ea,0xffd65a);
        }
        FruitOn(M,Q,Term==0?5:Term==1?16:Term==2?34:20,Term==1?7.4:10.2,Term==1?0xb6d23e:0xff8a1f,Term==1?0xe8d64a:0xffb02e,L);
    }
    else if(Kind==ESpecies::Birch)
    {
        const int Stems=Shape==2?3:2;
        for(int I=0;I<Stems;++I)
        {
            const double A=I*2*PI/Stems+Shape*.9,Top=I==0?438:I==1?380:330;
            const V Foot=Rad(A,15,-8),Lean=Rad(A,30+I*8.);
            const V Path[]={Foot,Foot+Lean*.18+V(0,0,Top*.28),Foot+Lean*.55+V(0,0,Top*.62),Foot+Lean+V(0,0,Top)};const double Rr[]={12.5,9.5,7,2};
            M.Limb(Path,Rr,Bark.Low,Bark.High,9,.42);
            if(M.Lod<2)for(int J=0;J<(M.Lod?8:20);++J)
            {
                const double T=.05+.72*J/(M.Lod?8.:20.),A2=J*2.2+I;
                const V At=T<.36?FMath::Lerp(Path[0],Path[1],T/.36):FMath::Lerp(Path[1],Path[2],(T-.36)/.42);
                const double Q0=FMath::Lerp(11.5,7.,T)+.7;const V Out=Rad(A2),Side=Rad(A2+1.57,3.2+J%3*1.6);
                const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Wood;const double S0=M.Bend(At.Z);const V N=(Out+V(0,0,.1)).GetSafeNormal();
                const int G=M.Put(At+Out*Q0*.93-Side,N,0x5b5650,1,0,S0);M.Put(At+Out*Q0*1.04+V(0,0,1.9),N,0x4a4642,1,0,S0);M.Put(At+Out*Q0*.93+Side,N,0x5b5650,1,0,S0);M.Put(At+Out*Q0*1.04-V(0,0,1.9),N,0x4a4642,1,0,S0);
                M.Thin(G,G+1,G+2);M.Thin(G,G+2,G+3);M.B.Surf=Keep;
            }
            const int Boughs=I==0?8:6;
            for(int J=0;J<Boughs;++J)
            {
                const double T=.36+.58*J/(Boughs-1.),A2=A+J*2.4;
                const V From=T<.62?FMath::Lerp(Path[1],Path[2],(T-.28)/.34):FMath::Lerp(Path[2],Path[3],(T-.62)/.38);
                const V Along=Rad(A2,.82,.62).GetSafeNormal();
                if(Bare){Twigs(M,From,Along,78*(1.15-T*.6),3.8,Bark,2,L);continue;}
                const double Out=76*(1.16-T*.70)*L.FRandRange(.80f,1.16f);
                const V P0[]={From,From+Along*Out*.6,From+Along*Out};const double R0[]={3.4,2.3,1.1};M.Limb(P0,R0,0xb9aa92,0xd0c2a8,5);
                Q.Add({From+Along*Out*.78-V(0,0,6),V(35,33,38)*(1.18-T*.40)*L.FRandRange(.86f,1.12f)});
            }
            if(!Bare)for(int J=0;J<3;++J){const double T=.60+.17*J;const V Mid=T<.62?FMath::Lerp(Path[1],Path[2],(T-.28)/.34):FMath::Lerp(Path[2],Path[3],(T-.62)/.38);Q.Add({Mid,V(44-J*8.,42-J*8.,52)});}
        }
        if(Bare)return;
        K.Length=16.5;K.Width=11.5;K.Bunch=20;K.Leaves=8;K.Core=.44;K.Inside=.3;K.Hang=1.05;K.Gap=.08;K.Loose=.20;
        Crown(M,Q,K,Shape*3+21);
    }
    else
    {
        const V Path[]={V(0,0,-14),V(-4,2,30),V(-9,4,84)};const double Rr[]={24,18.5,16.5};
        M.Limb(Path,Rr,Bark.Low,Bark.High,10,.60,0,.09);Roots(M,19,Bark,6,50);
        const int Arms=Shape==1?6:5;const double High=Shape==2?1.12:1.;
        const bool Plum=Bare&&Shape==2;   // plum blossom opens on bare wood in winter
        for(int I=0;I<Arms;++I)
        {
            const double A=I*2*PI/Arms+Shape*.6+L.FRandRange(-.2f,.2f),Out=L.FRandRange(100.f,130.f),Z=(186+I%2*34.+L.FRandRange(-8.f,14.f))*High;
            const V P0[]={V(-9,4,70+I*3.),Rad(A,Out*.44,(126+I%2*14.)*High),Rad(A+.12,Out*.80,Z-20),Rad(A+.16,Out,Z)};const double R0[]={10.6,7.8,5,2.4};
            M.Limb(P0,R0,Bark.Low,Bark.High,8,0,0,.07);
            if(Bare)
            {
                Twigs(M,P0[1],Rad(A+.3,.6,.9).GetSafeNormal(),88,6,Bark,2,L);Twigs(M,P0[2],Rad(A-.4,.9,.5).GetSafeNormal(),62,4,Bark,1,L);
                if(Plum)for(int J=0;J<(M.Lod==0?16:M.Lod==1?11:6);++J){const V At=FMath::Lerp(P0[1],P0[3],L.FRand())+Rad(L.FRand()*6.28,L.FRandRange(4.f,46.f),L.FRandRange(0.f,62.f));Blossom(M,At,(V(0,0,1)+Rad(J*2.4,.7)).GetSafeNormal(),M.Lod==2?13:8.5,0xe83a5e,0xff7f98,0xffd76a);}
                continue;
            }
            Q.Add({Rad(A+.14,Out*.94,Z+12),V(66,62,37)*L.FRandRange(.88f,1.12f)});
            Q.Add({Rad(A+.70,Out*.62,Z+42*High),V(56,54,35)*L.FRandRange(.9f,1.1f)});
            if(I%2)Q.Add({Rad(A-.34,Out*1.18,Z-22),V(40,38,25)});
        }
        if(Bare){Twigs(M,V(-9,4,84),V(.1,0,1).GetSafeNormal(),120,11,Bark,2,L);return;}
        Q.Add({V(0,0,262*High),V(80,76,42)});
        if(!Pink){K.Length=21;K.Width=12.5;}
        Crown(M,Q,K,Shape*9+2);
    }
}

// ---------------------------------------------------------------- rocks and stumps

// A boulder: a ball with flat faces cut into it, so light catches planes and edges. Ledges run round it where the layers meet, cracks go through it,
// lichen sits on the weather side and moss on top.
void Stone(FMaker& M,const V& At,const V& Radius,C Paint,int Seed,double Moss,bool Small=false)
{
    static const auto Balls=[]
    {
        TArray<TPair<TArray<V>,TArray<FIntVector>>> All;
        const double T=(1.+FMath::Sqrt(5.))*.5;
        TArray<V> Q={V(-1,T,0),V(1,T,0),V(-1,-T,0),V(1,-T,0),V(0,-1,T),V(0,1,T),V(0,-1,-T),V(0,1,-T),V(T,0,-1),V(T,0,1),V(-T,0,-1),V(-T,0,1)};
        for(auto& X:Q)X.Normalize();
        TArray<FIntVector> F={{0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}};
        for(int Level=0;Level<4;++Level)
        {
            All.Add({Q,F});
            TMap<uint64,int> Seen;TArray<FIntVector> Next;
            auto Half=[&](int A,int B0){const uint64 Id=uint64(FMath::Min(A,B0))<<32|uint32(FMath::Max(A,B0));if(const int* I=Seen.Find(Id))return *I;const int I=Q.Add(((Q[A]+Q[B0])*.5).GetSafeNormal());Seen.Add(Id,I);return I;};
            for(const auto& X:F){const int A=Half(X.X,X.Y),B0=Half(X.Y,X.Z),D=Half(X.Z,X.X);Next.Add({X.X,A,D});Next.Add({X.Y,B0,A});Next.Add({X.Z,D,B0});Next.Add({A,B0,D});}
            F=MoveTemp(Next);
        }
        return All;
    }();
    const bool Big=!Small&&Radius.X>40;
    const auto& [Dirs,Faces]=Balls[Small?(M.Lod?0:1):M.Lod==2?(Big?1:0):M.Lod==0?(Big?3:2):Big?2:1];
    FRandomStream L(Seed*37+11);
    struct FCut {V N;double D;};
    TArray<FCut> Cuts;
    for(int I=0;I<(Small?6:Big?14:10);++I)
    {
        const double Z=L.FRandRange(-.35f,1.f),A=I*2.39996+L.FRandRange(-.5f,.5f),Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
        Cuts.Add({V(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z),L.FRandRange(.62f,.88f)});
    }
    // Two planes along which it has begun to split.
    FCut Splits[2];for(auto& X:Splits){const double A=L.FRand()*6.28;X={(Rad(A)+V(0,0,L.FRandRange(-.5f,.5f))).GetSafeNormal(),L.FRandRange(-.30f,.35f)};}
    const V Bed=(V::UpVector+Rad(L.FRand()*6.28,.28)).GetSafeNormal();const double Layers=L.FRandRange(4.2f,6.f),Edge0=M.Lod==0?.075:.14;
    TArray<V> Pts;TArray<int> Plane;TArray<double> Grooves;Pts.Reserve(Dirs.Num());
    for(const V& U:Dirs)
    {
        double Reach=1.;int Which=-1;
        for(int I=0;I<Cuts.Num();++I){const double D=V::DotProduct(U,Cuts[I].N);if(D>.05&&Cuts[I].D/D<Reach){Reach=Cuts[I].D/D;Which=I;}}
        V X=U*Reach;double Deep=0;
        if(Big&&M.Lod<2)
        {
            const double Q=V::DotProduct(X,Bed)*Layers+.35*double(FMath::PerlinNoise3D(X*2.1+V(Seed*1.3))),Step=Q-FMath::FloorToDouble(Q),Flank=1.-FMath::Abs(V::DotProduct(U,Bed));
            X*=1.+(Step-.5)*.026*Flank;Deep=FMath::Max(0.,1.-Step*8.)*.34*Flank;
            for(const auto& S0:Splits)
            {
                const double D=V::DotProduct(X,S0.N)-S0.D-.07*double(FMath::PerlinNoise3D(X*3.+V(Seed*2.7)));
                if(FMath::Abs(D)<Edge0){X-=S0.N*D;X*=.945;Deep=1.;}
            }
        }
        X.Z=FMath::Max(X.Z,-.45);
        Pts.Add(At+X*Radius);Plane.Add(Which);Grooves.Add(Deep);
    }
    TArray<V> Smooth;Smooth.SetNumZeroed(Pts.Num());
    auto Normal=[&](const FIntVector& F){V N=V::CrossProduct(Pts[F.Y]-Pts[F.X],Pts[F.Z]-Pts[F.X]);const V Out=(Pts[F.X]+Pts[F.Y]+Pts[F.Z])/3.-At;return V::DotProduct(N,Out)<0?-N:N;};
    for(const auto& F:Faces){const V N=Normal(F);Smooth[F.X]+=N;Smooth[F.Y]+=N;Smooth[F.Z]+=N;}
    const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Stone;
    for(const auto& F:Faces)
    {
        const V N=Normal(F).GetSafeNormal();if(N.IsNearlyZero())continue;
        const double Tone=.94+.13*Noise(Plane[F.X]+2,Seed,3)+.10*N.Z;
        const C Base=Shade(Paint,Tone);
        int Index[3];const int Ids[3]={F.X,F.Y,F.Z};
        for(int J=0;J<3;++J)
        {
            const V Q=Pts[Ids[J]];
            const double Low=FMath::SmoothStep(-.35,.5,(Q.Z-At.Z)/Radius.Z);
            const V Soft=Smooth[Ids[J]].GetSafeNormal();
            C K=Shade(Base,(.95+.08*Noise(Ids[J],Seed,8))*(1.-.42*Grooves[Ids[J]]));
            // Earth has splashed up at the foot.
            K=Mix(K,0x8a7a58,.34*(1.-FMath::SmoothStep(-.30,.10,(Q.Z-At.Z)/Radius.Z)));
            if(M.Season==3)K=Mix(K,Snow,FMath::SmoothStep(.40,.72,Soft.Z*.6+N.Z*.4+.2*double(FMath::PerlinNoise3D(Q*.05))));
            else
            {
                const double Spot=double(FMath::PerlinNoise3D(Q*.075+V(Seed*9.1)));if(Moss>0)K=Mix(K,Spot>0?0xe6e2c0:0xd9a94e,FMath::SmoothStep(.34,.46,FMath::Abs(Spot))*.34*Moss);
                K=Mix(K,M.Season==2?0xa9a350:0x7fae58,.90*Moss*FMath::SmoothStep(.38,.72,Soft.Z)*FMath::SmoothStep(.02,.14,double(FMath::PerlinNoise3D(Q*.022+V(Seed*3.7)))+.40*double(FMath::PerlinNoise3D(Q*.08))));
            }
            Index[J]=M.Put(Q,(N*.72+Soft*.28).GetSafeNormal(),K,.45+.55*Low,0,0);
        }
        const bool Flip=V::DotProduct(V::CrossProduct(Pts[F.Y]-Pts[F.X],Pts[F.Z]-Pts[F.X]),N)<0;
        M.B.TriangleIndex(Index[0],Index[Flip?2:1],Index[Flip?1:2]);
    }
    M.B.Surf=Keep;
}
constexpr C Granite[]={0xc6c2b8,0xb9bcba,0xd2cabb,0xaeb4b6,0xcdc0ae};
void Rock(FMaker& M,int Shape)
{
    const C K=Granite[Shape%5];
    const double A=Shape*1.3;
    Stone(M,{0,0,30},V(82,64,Shape==1?78:60),K,Shape*3+1,1.);
    Stone(M,Rad(A+2.4,66,14),V(46,40,38),Shade(K,.97),Shape*3+2,.8);
    Stone(M,Rad(A-.5,74,8),V(34,30,24),Shade(K,1.03),Shape*3+3,.5);
    if(Shape%2)Stone(M,Rad(A+.9,60,20),V(38,46,44),Shade(K,.95),Shape*3+4,.9);
    if(M.Lod<2)for(int I=0;I<4;++I)Stone(M,Rad(A+I*1.7+.4,94+I%2*9.,2),V(11,9,7)*M.Rnd(.7,1.3),Shade(K,M.Rnd(.94,1.06)),Shape*9+I,.2,true);
}
void Pebble(FMaker& M,int Shape)
{
    for(int I=0;I<5;++I)
    {
        const double S0=M.Rnd(.5,1.25);
        Stone(M,Rad(I*2.4+Shape,I*7.5,1.5*S0),V(12,9.5,7)*S0,Shape%2&&I%2?0xe9dcc4:Granite[(I+Shape)%5],Shape*11+I,0,true);
    }
}
void Rubble(FMaker& M,int Shape)
{
    for(int I=0;I<8;++I)
    {
        const double S0=I<2?1.6:M.Rnd(.6,1.1);
        Stone(M,Rad(I*2.4+Shape,14+I*8.,4*S0),V(17,14,11)*S0,Shade(Granite[Shape%5],M.Rnd(.96,1.08)),Shape*13+I,.0,I>1);
    }
}
// The ring of wet stones around a tide pool.
void Basin(FMaker& M,int Shape)
{
    for(int I=0;I<11;++I)
    {
        const double S0=M.Rnd(.75,1.55),A=I*2*PI/11.+M.Rnd(-.12,.12);
        Stone(M,Rad(A,M.Rnd(64,79),3*S0),V(15,12,10)*S0,Shade(Granite[(Shape+I)%5],M.Rnd(.86,1.)),Shape*17+I,.35,true);
    }
    if(M.Lod==2)return;
    // Who lives in it: anemones, an urchin, mussels in the cracks, green weed over the wet stones.
    const int Mark=M.B.Pos.Num();const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Plastic;const int Arms=M.Lod?6:11;
    for(int I=0;I<3;++I)
    {
        const double A=Shape*1.3+I*2.2,S0=I==0?1.25:.9;const V At=Rad(A,I==2?20:41,4);const C Body=I%2?0xd8567a:0x4fb08c,Tip=I%2?0xffd0dc:0xd6f7c6;M.B.Oval(At+V(0,0,2),V(5.4,5.4,4)*S0,Body,10,5);
        for(int J=0;J<Arms;++J){const double Q=J*2*PI/Arms+I;const V Knee=At+(Rad(Q,6.4)+V(0,0,6.4))*S0;M.B.Tube(At+(Rad(Q,3)+V(0,0,3.6))*S0,Knee,1.25*S0,1.*S0,Shade(Body,1.1),5,false);M.B.Tube(Knee,At+(Rad(Q+.25,10.4)+V(0,0,6.8+J%3))*S0,1.*S0,.5*S0,Tip,5);}
    }
    {const V At=Rad(Shape*2.1+4.1,30,6.5);M.B.Oval(At,V(5.6,5.6,4.6),0x3a2a4e,9,6);const int Spikes=M.Lod?12:26;for(int I=0;I<Spikes;++I){const double Z=1.-1.25*(I+.5)/Spikes,A=I*2.39996,Q=FMath::Sqrt(1.-Z*Z);const V N(Q*FMath::Cos(A),Q*FMath::Sin(A),Z);M.B.Tube(At+N*4,At+N*12.5,.75,.12,I%4?0x4a355f:0x7a5c92,3,false);}}
    for(int I=0;I<(M.Lod?7:15);++I){const double A=Shape+I/5*2.05+I%5*.09;M.B.Oval(Rad(A,59.5+I%3*3.,5.4+I%2*3.4),V(4.6,2.3,2.7),I%3?0x2c3a55:0x44587c,8,5);}
    M.B.Surf=ESurf::Cloth;for(int I=0;I<(M.Lod?8:16);++I){const double A=I*2.39996+Shape;M.B.Oval(Rad(A,62+I%4*4.5,4.+I%3*3.4),V(9.-I%3*2.,6.4,2.),I%2?0x6fa83e:0x4f8a38,9,4,.30);}
    M.B.Surf=Keep;M.Firm(Mark,0,0,.96);
}
// ---------------------------------------------------------------- small finds

// Mushrooms in company. 0 fly agaric, 1 brown caps, 2 pale little ones on a bit of dead wood.
void Toadstool(FMaker& M,int Shape)
{
    Shape%=3;const int Count=M.Lod==2?2:Shape==2?7:5;M.B.Surf=ESurf::Paint;
    if(Shape==2){const V P0[]={V(-24,-5,1),V(-3,2,4),V(24,6,0)};const double R0[]={5,5.6,3.6};M.Limb(P0,R0,0x7a5b45,0xa07f5e,7,0,0,.12);}
    for(int I=0;I<Count;++I)
    {
        const double A=I*2.39996,D=Shape==2?0:4.+I*4.6,S0=(Shape==2?.46:I==0?1.15:1.-I*.12)*M.Rnd(.85,1.15);const V Foot=Shape==2?V(-18+I*6.,M.Rnd(-4,4),5):Rad(A,D,-1),Lean=Rad(A,2.2*S0);
        const double H=(Shape==1?11.:15.)*S0,R1=(Shape==1?8.6:9.4)*S0;const V Top=Foot+Lean+V(0,0,H);const C Cap=Shape==0?0xe2402f:Shape==1?0xb97b46:0xf1dfba,Rim=Shape==0?0xf0705a:Shape==1?0xd9a66c:0xfff4dc;
        const int Mark=M.B.Pos.Num(),Seg=M.Lod==0?12:M.Lod==1?7:5;
        M.B.Tube(Foot,Top,2.7*S0,1.9*S0,0xf6ecd8,FMath::Max(5,Seg-4),false);if(M.Lod==0&&Shape==0)M.B.Tube(Foot+(Top-Foot)*.62,Foot+(Top-Foot)*.54,2.2*S0,4.2*S0,0xfffaf0,8,false);
        // Cap: gills below, a rolled rim, a dome.
        const double Ring[]={.18,.92,1.,.90,.62,.30},Up[]={-.04,-.20,-.10,.16,.42,.55};const int Base=M.B.Pos.Num();
        for(int J=0;J<6;++J)for(int K=0;K<Seg;++K){const double A2=K*2*PI/Seg;M.B.Vertex(Top+Rad(A2,Ring[J]*R1,Up[J]*R1*1.25),(Rad(A2,J<2?.2:J<5?.9-J*.1:.3)+V(0,0,J<2?-1.:.25+J*.2)).GetSafeNormal(),J<2?Shade(0xe9dcc4,K%2?.86:1.):J==2?Rim:Mix(Rim,Cap,(J-1)*.3));}
        const int Peak=M.B.Vertex(Top+V(0,0,R1*.76),V::UpVector,Cap);
        for(int K=0;K<Seg;++K){const int K1=(K+1)%Seg;for(int J=0;J<5;++J){const int Q=Base+J*Seg;M.B.TriangleIndex(Q+K,Q+K1,Q+Seg+K1);M.B.TriangleIndex(Q+K,Q+Seg+K1,Q+Seg+K);}M.B.TriangleIndex(Base+5*Seg+K,Base+5*Seg+K1,Peak);}
        if(Shape==0&&M.Lod==0)for(int J=0;J<7;++J){const double A2=J*2.4,R2=.24+.10*J;M.B.Oval(Top+Rad(A2,R2*R1*.88,R1*(.70-.62*R2*R2)),V(1.2,1.2,.6)*S0,0xfffaf0,6,3);}
        M.Firm(Mark,0,0,1.);
    }
    M.B.Surf=ESurf::Leaf;
}
// What the sea has left. 0 scallops, 1 a starfish, 2 a whelk, 3 cockles and a sand dollar.
void Shell(FMaker& M,int Shape)
{
    Shape&=3;M.B.Surf=ESurf::Stone;const int Mark=M.B.Pos.Num();
    auto Scallop=[&](const V& At,double Yaw,double R1,C K,C Band)
    {
        // A fan of ribs, hinge at the back. Lies with the hollow side down.
        const FTransform Lie(FRotator(-9,Yaw,0),At);const int Ribs=M.Lod==0?9:M.Lod==1?5:3,N=Ribs*2,Rows=M.Lod==0?4:2,Base=M.B.Pos.Num();
        for(int J=0;J<=Rows;++J)for(int I=0;I<=N;++I)
        {
            const double T=double(J)/Rows,A=(double(I)/N-.5)*2.5,Groove=I%2?-.055:.03,Wave=J==Rows?(I%2?.93:1.):1.;const double R2=R1*(.10+.90*T)*Wave;
            const V Q(R2*FMath::Cos(A),R2*FMath::Sin(A)*1.06,R1*(.34*FMath::Sin(PI*(.12+.80*T))+Groove*T));const V N0=V(FMath::Cos(A)*(T-.45),FMath::Sin(A)*(T-.2)+(I%2?0:.0),1).GetSafeNormal();
            M.B.Vertex(Lie.TransformPosition(Q),Lie.TransformVectorNoScale(N0),Shade(Mix(K,Band,J%2?.55:.05),I%2?.86:1.04));
            if(J&&I){const int D=Base+J*(N+1)+I,C0=D-N-1;M.B.TriangleIndex(C0-1,D-1,D);M.B.TriangleIndex(C0-1,D,C0);}
        }
        const int Q=M.B.Pos.Num();M.B.Oval(Lie.TransformPosition(V(-R1*.06,0,R1*.05)),V(R1*.17,R1*.36,R1*.10),Shade(K,.95),6,3);(void)Q;
    };
    if(Shape==0){Scallop(V(0,0,0),20,10.5,0xffb8a0,0xe9806a);Scallop(V(19,9,0),130,7,0xfff0dc,0xe6b48c);Scallop(V(-14,15,0),250,5.4,0xf6d2e0,0xd98aa8);}
    else if(Shape==1)
    {
        for(int Star=0;Star<2;++Star)
        {
            const double R1=Star?8.5:15.;const V At=Star?V(28,-13,0):V::ZeroVector;const C K=Star?0xf2c14e:0xf0713f;const int N=M.Lod==0?30:M.Lod==1?20:10,Rows=3,Base=M.B.Pos.Num();const int Hub=M.B.Vertex(At+V(0,0,R1*.30),V::UpVector,Shade(K,1.12));
            for(int J=1;J<=Rows;++J)for(int I=0;I<N;++I){const double A=I*2*PI/N+Star,R2=R1*(.34+.66*FMath::Pow(.5+.5*FMath::Cos(A*5.),2.2)),T=double(J)/Rows;M.B.Vertex(At+Rad(A,R2*T,R1*.28*(1.-T*T)-(J==Rows?1.:0)),(Rad(A,.5+T)+V(0,0,1.1-.8*T)).GetSafeNormal(),Shade(K,1.10-.30*T+(I%2?.05:0)));}
            for(int I=0;I<N;++I){const int I1=(I+1)%N;M.B.TriangleIndex(Hub,Hub+1+I,Hub+1+I1);for(int J=0;J+1<Rows;++J){const int Q=Hub+1+J*N;M.B.TriangleIndex(Q+I,Q+N+I,Q+N+I1);M.B.TriangleIndex(Q+I,Q+N+I1,Q+I1);}}(void)Base;
            if(M.Lod==0)for(int I=0;I<5;++I)for(int J=1;J<4;++J){const double A=I*2*PI/5.+Star;M.B.Oval(At+Rad(A,R1*J*.22,R1*(.28-.05*J)),V(.9,.9,.6)*R1/12.,0xffe3c0,5,3);}
        }
    }
    else if(Shape==2)
    {
        // A whelk: a tube that winds up and gets narrower.
        const int Turns=M.Lod==0?26:M.Lod==1?14:8,Seg=M.Lod==0?9:6;const int Base=M.B.Pos.Num();const FTransform Lie(FRotator(24,35,64),V(0,0,7));
        for(int I=0;I<=Turns;++I)
        {
            const double T=double(I)/Turns,A=T*3.3*2*PI,R1=7.4*FMath::Pow(1.-T,1.25)+.3,Off=6.4*FMath::Pow(1.-T,1.2);const V Mid=Rad(A,Off,T*21.-7.),Way=Rad(A);
            for(int K=0;K<Seg;++K){const double A2=K*2*PI/Seg;const V D=Way*FMath::Cos(A2)+V(0,0,FMath::Sin(A2));M.B.Vertex(Lie.TransformPosition(Mid+D*R1),Lie.TransformVectorNoScale(D),Mix(0xf7ead2,0xc98a58,FMath::Clamp(.5+.6*FMath::Sin(A2*2.+A),0.,1.)));if(I){const int Q=Base+(I-1)*Seg,K1=(K+1)%Seg;M.B.TriangleIndex(Q+K,Q+K1,Q+Seg+K1);M.B.TriangleIndex(Q+K,Q+Seg+K1,Q+Seg+K);}}
        }
        Scallop(V(-22,10,0),80,5.6,0xfff4e4,0xe0b088);
    }
    else
    {
        for(int I=0;I<6;++I)Scallop(Rad(I*2.4,5+I*4.6),I*77.,3.8+I%3*1.2,I%3==0?0xfff4e4:I%3==1?0xf3d4b4:0xe8c0c6,I%2?0xd9a07c:0xc9b8a8);
        const V At(15,-15,0);M.B.Tube(At,At+V(0,0,2),7.4,6.8,0xf3ecdc,14,true);if(M.Lod==0)for(int I=0;I<5;++I)M.B.Oval(At+Rad(I*1.257,3.4,2.1),V(2.2,.9,.4),0xcdbfa2,5,2);
    }
    M.Firm(Mark,0,0,1.);M.B.Surf=ESurf::Leaf;
}
// A bough the sea has carried around until it was silver.
void Driftwood(FMaker& M,int Shape)
{
    Shape%=3;const C Low=0xa39a8c,High=0xd6cfc0;const double L=Shape==1?64:Shape==2?98:80;
    const V Path[]={V(-L,-6,4),V(-L*.45,5,10),V(L*.15,-3,12),V(L*.7,7,7),V(L,2,13)};const double Rr[]={9.5,8.8,7.6,5.2,2.6};M.Limb(Path,Rr,Low,High,10,0,0,.17);
    {const int Mark=M.B.Pos.Num();M.B.Surf=ESurf::Wood;M.B.Tube(V(-L-1.5,-6,4),V(-L+.5,-6,4),8.2,9.2,0xc9b692,10,true);M.Firm(Mark,0,0,.95);}
    const V A0[]={V(-L*.3,4,12),V(-L*.12,24,20),V(L*.10,40,30)};const double A1[]={5.2,3.8,1.6};M.Limb(A0,A1,Low,High,7,0,0,.14);
    const V B0[]={V(L*.3,0,12),V(L*.42,-18,14),V(L*.62,-30,6)};const double B1[]={4.4,3.2,1.4};M.Limb(B0,B1,Low,High,7,0,0,.14);
    if(Shape==2){const V C0[]={V(-L*.72,0,6),V(-L*.80,-16,16),V(-L*.76,-24,30)};const double C1[]={4.6,3.,1.2};M.Limb(C0,C1,Low,High,6);}
    for(int I=0;I<2;++I)Stone(M,V(-L*.4+I*L*.9,-14+I*30,1),V(6,5,4),0xc9c0ae,I+Shape*5,0,true);
}
// Weed along the line of the last high tide: brown ribbons with floats, a green sheet, a cork.
void Wrack(FMaker& M,int Shape)
{
    const C Tone[]={0x6d5a2c,0x8a7434,0x54502a,0x5f8a3c};const int Count=M.Lod==2?5:M.Lod==1?11:18;
    for(int I=0;I<Count;++I)
    {
        const double X=M.Rnd(-46,46),Y=M.Rnd(-9,9)*(1.-FMath::Abs(X)/70.),Yaw=M.Rnd(-.9,.9)+(I%2?PI:0),Len=M.Rnd(16,34),W=M.Lod==2?9.:M.Rnd(3.2,6);const C K=Tone[(I+Shape)%4==3?3:I%3];
        const V D=Rad(Yaw),Side=Rad(Yaw+PI*.5);int Last=-1;const int Rows=M.Lod==0?5:2;
        for(int J=0;J<=Rows;++J)
        {
            const double T=double(J)/Rows,Wave=FMath::Sin(T*7.+I)*3.4,Half=W*.5*(J==Rows?.2:1.-.35*T);const V At=V(X,Y,1.3+I%4*.5+FMath::Abs(FMath::Sin(T*8.+I*1.7))*2.)+D*Len*T+Side*Wave;
            const int Q=M.Put(At-Side*Half,(V::UpVector-Side*.4).GetSafeNormal(),Shade(K,1.12),.9,1,0);M.Put(At+Side*Half,(V::UpVector+Side*.4).GetSafeNormal(),Shade(K,.84),.9,1,0);if(J){M.Thin(Last,Last+1,Q);M.Thin(Last+1,Q+1,Q);}Last=Q;
        }
        if(M.Lod==0&&I%3==0){const int Mark=M.B.Pos.Num();for(int J=0;J<3;++J)M.B.Oval(V(X,Y,3)+D*Len*(.3+.2*J)+Side*(J%2?3.:-2.),V(1.9,1.9,1.7),0xa08a3e,6,4);M.Firm(Mark,1,0,1);}
    }
}
// Under trees: 0 twigs and bark, 1 cones and needles, 2 coconuts, 3 a fallen branch with stones.
void Litter(FMaker& M,int Shape)
{
    Shape&=3;
    if(Shape==0||Shape==3)
    {
        for(int I=0;I<(Shape==3?2:5);++I){const double A=I*2.1+Shape,L=Shape==3?34-I*10:M.Rnd(9,20);const V At=Rad(I*2.4,I*8.,1.6),D=Rad(A,L);const V P0[]={At-D*.5,At+V(0,0,2)+Rad(A+1.57,2),At+D*.5};const double R0[]={Shape==3?3.4:1.5,Shape==3?2.6:1.2,.6};M.Limb(P0,R0,0x7a5f48,0xa5876a,5);if(Shape==3){const V P1[]={At+D*.1,At+D*.35+Rad(A+1.2,13,3)};const double R1[]={1.8,.7};M.Limb(P1,R1,0x7a5f48,0xa5876a,4);}}
        for(int I=0;I<(Shape==3?4:2);++I)Stone(M,Rad(I*2.1+.8,20+I*6.,1),V(5,4,3)*M.Rnd(.7,1.4),Granite[I%5],Shape*9+I,0,true);
    }
    else if(Shape==1)for(int I=0;I<(M.Lod==2?3:6);++I)
    {
        const V At=Rad(I*2.4,6+I*7.,3);const int Mark=M.B.Pos.Num();M.B.Surf=ESurf::Wood;const V D=Rad(I*1.7,1,.15).GetSafeNormal();
        for(int R=0;R<(M.Lod==0?4:1);++R)M.B.Tube(At+D*(R*2.6-5),At+D*(R*2.6-1),M.Lod?3.4:1.8+R*.9,M.Lod?3.4:3.4-R*.3,R%2?0x9a6b44:0x7d5232,7,true);M.Firm(Mark,0,0,1);M.B.Surf=ESurf::Leaf;
    }
    else for(int I=0;I<3;++I)
    {
        const V At=Rad(I*2.3,I*15.,8);M.B.Surf=ESurf::Wood;M.Ball(At,I==2?8.:9.6,I==1?0x9aa84e:0x8d6844,0,0,.92);if(M.Lod==0){for(int J=0;J<3;++J)M.Ball(At+Rad(I+J*2.1,2.2,8.),1.1,0x3e2c20,0,0,.5);}M.B.Surf=ESurf::Leaf;
    }
}

// ---------------------------------------------------------------- plants for tubs, sills and roofs

// Up to 40 cm around the middle, root at zero. Blossom is painted by whoever stamps it: Order 2 the petal, 3 its paler edge.
void Potted(FMaker& M,int Variant)
{
    const int Kind=Variant/4,Look=Variant&3;M.Tall=60;M.Flex=.8;FRandomStream L(Variant*61+5);
    const FPaint Green=ShrubPaint[M.Season][Look==2?2:Look==1?3:0];
    auto Dab=[&](const V& At,const V& Out,double R1)
    {
        const int From=M.B.Pos.Num();const V X=V::CrossProduct(FMath::Abs(Out.Z)>.9?V::RightVector:V::UpVector,Out).GetSafeNormal(),Y=V::CrossProduct(Out,X);const double Turn=L.FRand()*6.28,Tone=L.FRandRange(.88f,1.04f);
        M.Put(At+Out*R1*.10,Out,0xf6c63e,1,0,.5);for(int I=0;I<10;++I){const double A=Turn+I*PI/5.;const V D=X*FMath::Cos(A)+Y*FMath::Sin(A);const int G=int(235*Tone*(I%2?1.:.86));M.Put(At+D*R1*(I%2?1.:.52)+Out*R1*(I%2?.20:.08),(Out+D*.4+V(0,0,.3)).GetSafeNormal(),C(G<<16|G<<8|G),1,0,.5,V::ZeroVector,I%2?3:2);}
        for(int I=0;I<10;++I)M.Thin(From,From+1+I,From+1+(I+1)%10);
    };
    switch(Kind)
    {
    case PotShrub:case PotBloom:
    {
        const bool Ball=Kind==PotShrub&&Look==1;const int Count=M.Lod?34:58;
        const FPuff Puffs[]={{V(0,0,18),Ball?V(19,19,18):V(17,18,16)},{V(9,-6,14),V(13,12,12)},{V(-8,9,13),V(13,13,11)}};
        for(int J=0;J<(Ball?1:3);++J)M.Core(Puffs[J].At,Puffs[J].R*.74,Mix(Green.Deep,Green.Mid,.35),.7,1.);
        for(int I=0;I<Count;++I)
        {
            const auto& X=Puffs[Ball?0:I%3];const double Z=1.-1.55*(I+.5)/Count,A=I*2.39996+L.FRand()*.5,Ring=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z);
            const V At=X.At+X.R*U*L.FRandRange(.72f,Ball?.90f:1.02f),Along=(U*.7+Rad(A+1.2+L.FRand(),.7)+V(0,0,Ball?.1:.35)).GetSafeNormal();V Face=U+V(0,0,.4);Face=(Face-Along*V::DotProduct(Face,Along)).GetSafeNormal();
            const double Lit=.36+.34*Z+(L.FRand()-.5)*.36+.2*(At.Z/34.-.5);C K=Ramp(Green,Lit);if(M.Season==3&&Z>.2&&L.FRand()<.6)K=Mix(SnowShade,Snow,L.FRand());
            M.Leaf(At-Along*4,Along,Face,(Ball?8.5:12.)*L.FRandRange(.8f,1.2f),(Ball?5.6:7.)*L.FRandRange(.85f,1.15f),(U*.7+V(0,0,.5)).GetSafeNormal(),Shade(Mix(K,Green.Deep,.35),.97),Shade(K,1.05),.72+.28*FMath::Max(0.,Z),1.,L,.18,.18,M.Lod?2:1);
        }
        if(Kind==PotBloom)for(int I=0;I<(M.Lod?9:15);++I)
        {
            const auto& X=Puffs[I%3];const double Z=.10+.88*L.FRand(),A=I*2.39996,Ring=FMath::Sqrt(1.-Z*Z);const V U(Ring*FMath::Cos(A),Ring*FMath::Sin(A),Z);Dab(X.At+X.R*U*1.10,(U+V(0,0,.35)).GetSafeNormal(),L.FRandRange(4.f,5.6f));
        }
        break;
    }
    case PotPalm:
    {
        // A kentia for a tub: thin stems, split fronds.
        const V Top(3,1,Look==1?34:58);{const V P0[]={V(0,0,-2),V(2,0,Top.Z*.5),Top};const double R0[]={5.6,4.6,3.6};M.Limb(P0,R0,0x8a6a4c,0xb39470,M.Lod?6:8,.2);}
        const FPaint Q=M.Season==3?FPaint{0x356f58,0x6a9d72,0xb4d098}:FPaint{0x2c7f48,0x58ab4a,0xb0de62};const int Fronds=M.Lod?7:10;
        for(int I=0;I<Fronds;++I)
        {
            const double T=double(I)/Fronds,A=I*2.39996+Look,Rise=FMath::Lerp(1.35,.18,T),Len=FMath::Lerp(46.,62.,T)*L.FRandRange(.9f,1.1f);const V Out=Rad(A),Side=Rad(A+PI*.5);const int Pairs=M.Lod?5:8;
            auto Along=[&](double S0){return Top+Out*(Len*S0*FMath::Cos(Rise*.7))+V(0,0,Len*(FMath::Sin(Rise*.7)*1.25*S0-.72*S0*S0));};
            const C Low=Mix(Q.Deep,Q.Mid,.4),High=Mix(Q.Mid,Q.Lit,.85-.6*T);
            for(int J=0;J<Pairs;++J)for(double Hand:{-1.,1.})
            {
                const double S0=.22+.76*(J+.5)/Pairs,W=22.*FMath::Pow(FMath::Sin(PI*FMath::Min(1.,S0*.80+.16)),.8)+4;const V At=Along(S0),Dir=(Along(S0+.05)-At).GetSafeNormal(),D=(Side*Hand*.9+Dir*(.5+.4*S0)+V(0,0,-.22-.3*S0)).GetSafeNormal(),N=(V::UpVector-Side*Hand*.35).GetSafeNormal();
                const double Thick=Len*.76/Pairs*.44;const C K=Mix(Low,High,.25+.75*S0);const int G=M.Put(At-Dir*Thick,N,Shade(K,.86),.8,0,S0*.6);M.Put(At+Dir*Thick,N,Shade(K,.95),.8,0,S0*.6);M.Put(At+D*W+Dir*Thick*.6,N,Shade(High,1.04),1,0,S0*.8);M.Thin(G,G+1,G+2);
            }
            const V W=Side*.8;const int G=M.Put(Along(0)-W,V::UpVector,0x9fb256,.8,0,0);M.Put(Along(0)+W,V::UpVector,0x9fb256,.8,0,0);M.Put(Along(.5)-W*.8,V::UpVector,0xb4c866,1,0,.3);M.Put(Along(.5)+W*.8,V::UpVector,0xb4c866,1,0,.3);M.Put(Along(1.),V::UpVector,High,1,0,.7);M.Thin(G,G+1,G+2);M.Thin(G+1,G+3,G+2);M.Thin(G+2,G+3,G+4);
        }
        break;
    }
    case PotBlades:
        // Mother-in-law's tongue: stiff leaves with a yellow edge, or an agave.
        for(int I=0;I<(M.Lod?7:11);++I)
        {
            const bool Agave=Look>1;const double A=I*2.39996,T=(I+.5)/11.,H=Agave?L.FRandRange(26.f,36.f):FMath::Lerp(62.,34.,T)*L.FRandRange(.9f,1.1f);const V Along=Rad(A,Agave?.25+.75*T:.05+.20*T,1.-(Agave?.6*T:0)).GetSafeNormal();
            const C K=M.Season==3?0x7f9f88:Agave?0x8fc0a4:I%3?0x5f9d58:0x86b85c;M.Strap(Rad(A,2+T*4,-2),Along,H,Agave?8.5:6.4,.03,.55,Shade(K,.8),Mix(K,0xe8ec9a,.35),M.Lod?2:4,0,.3,.40,0,0);
        }
        break;
    case PotReeds:
        for(int I=0;I<(M.Lod?9:16);++I){const double A=I*2.39996;M.Strap(Rad(A,3+I%3,-2),Rad(A,L.FRandRange(.18f,.62f),1.).GetSafeNormal(),L.FRandRange(44.f,72.f),2.9,L.FRandRange(.16f,.42f),.3,M.Season==3?0x8a9a78:0x5f9a48,M.Season==3?0xc9cfb0:I%4?0xa9d864:0xd2e67e,M.Lod?3:4,0,1.,.25,0,0);}
        if(Look==1)for(int I=0;I<4;++I){const V Tip=Rad(I*1.7,9,56+I*4);Stem(M,Rad(I*1.7,3,0),Tip,1.1,0x7fae52,0xb9d070,.8);for(int J=0;J<3;++J)M.Petal(Tip-V(0,0,4+J*4),(Rad(I+J*2.1,.4)+V(0,0,1)).GetSafeNormal(),Rad(I*1.),11,3.2,0xd9b878,0xf3dfb0,.8,0);}
        break;
    default:
        // Hangs over the edge of whatever it stands in.
        for(int I=0;I<(M.Lod?6:9);++I)
        {
            const double A=I*2.39996,Long=L.FRandRange(24.f,44.f);V At=Rad(A,6,3);
            for(int J=0;J<(M.Lod?4:7);++J){const double T=J/7.;const V Next=At+Rad(A+.3*FMath::Sin(J*1.3+I),Long*.16*(1.-T))+V(0,0,Long*(.06-.34*T));const V Way=Rad(A+(J%2?1.1:-1.1),.8,-.1).GetSafeNormal();const C K=Ramp(Green,.4+.3*L.FRand()+.2*(1.-T));M.Leaf(At,Way,(V::UpVector+Rad(A,.8)).GetSafeNormal(),8.5,6.6,(V::UpVector+Rad(A,.7)).GetSafeNormal(),Shade(K,.88),K,1,1,L,.12,.2,2);At=Next;}
        }
    }
}

// Variant: shape*2 + (1 when new shoots have come up).
void Stump(FMaker& M,int Variant)
{
    const bool Shoots=Variant&1;
    const FBark Bark=Barks[Variant/2%3];
    const V Path[]={V(0,0,-10),V(0,0,14),V(1,0,33)};const double Rr[]={31,23,21.5};
    M.Limb(Path,Rr,Bark.Low,Bark.High,M.Lod==2?9:12,.35);Roots(M,24,Bark,6,54);
    const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Wood;
    const int Mark=M.B.Pos.Num();
    const C Rings[]={0xf3d3a0,0xe2b67c,0xf0cc96,0xd9a96c,0xf5daae};
    for(int I=0;I<5;++I)M.B.Tube(V(1,0,31),V(1,0,33.4+I*.25),21.8-I*4.2,21.4-I*4.2,Rings[I],12,true);
    M.Firm(Mark);
    for(int I=0;I<5;++I){const double A=I*1.7+.4;const int Q=M.B.Pos.Num();M.B.Box(Rad(A,46+I*4.,2),V(11,5,2.4),0xecc68e,FRotator(0,A*57,I*9.));M.Firm(Q);}
    M.B.Surf=ESurf::Leaf;
    if(Shoots)for(int I=0;I<9;++I)
    {
        const double A=I*2.4;const V At=Rad(A,20,20+I%3*7.);const V Along=(Rad(A,.55)+V(0,0,1)).GetSafeNormal();
        M.Petal(At,Along,Rad(A,.8,.6).GetSafeNormal(),20+I%3*5.,10,0x5fae48,0xb5e368,0,0.,.55,1);M.Petal(At+Along*10,(Along+Rad(A+1.3,.9)).GetSafeNormal(),V::UpVector,15,8,0x6fbc4e,0xc3ea74,0,0.);
    }
    M.B.Surf=Keep;
}

// ---------------------------------------------------------------- street furniture for plants

void Grate(FMaker& M)
{
    // Square cast frame around a street tree, soil showing through the slots.
    const int Mark=M.B.Pos.Num();const int Keep=M.B.Detail;M.B.Detail=0;
    M.B.Surf=ESurf::Soil;M.B.Box({0,0,-3},{92,92,8},0x6a5442);
    M.B.Surf=ESurf::Metal;const C Iron=0x59666e,Light=0x7a8890;
    for(double S0:{-1.,1.}){M.B.Box({S0*48,0,1},{8,104,9},Light);M.B.Box({0,S0*48,1},{88,8,9},Light);}
    if(M.Lod<2)for(int I=1;I<=2;++I){const double Q=48-I*13.;for(double S0:{-1.,1.}){M.B.Box({S0*Q,0,2.2},{4.5,Q*2+4.5,4},Iron);M.B.Box({0,S0*Q,2.2},{Q*2-4.5,4.5,4},Iron);}}
    for(int I=0;I<4;++I){const double A=I*90.;M.B.Box(FRotator(0,A,0).RotateVector(V(33,0,2.6)),I%2?V(5,30,4.4):V(30,5,4.4),Iron);}
    M.B.Detail=Keep;M.Firm(Mark,0,0,.95);
}
void Planter(FMaker& M,int Shape)
{
    // Precast planter, white or warm grey, with a shadow gap at the foot.
    const C Wall=Shape%2?0xd9d5cc:0xf4f3ee;
    const int Mark=M.B.Pos.Num();
    M.B.Surf=ESurf::Stone;
    M.B.Box({0,0,1},{104,34,8},0x6f7478);M.B.Box({0,0,22},{118,46,36},Wall);
    for(double S0:{-1.,1.}){M.B.Box({0,S0*20.5,42},{118,5,6},Shade(Wall,1.03));M.B.Box({S0*56.5,0,42},{5,36,6},Shade(Wall,1.03));}
    M.B.Surf=ESurf::Soil;M.B.Box({0,0,40},{106,35,5},0x5f4a3a);
    M.Firm(Mark,0,0,.95);
}
void Kerb(FMaker& M)
{
    // Low round ring for palms along the promenade.
    const int Mark=M.B.Pos.Num(),Seg=M.Lod==2?10:18;
    M.B.Surf=ESurf::Stone;
    for(int I=0;I<Seg;++I)
    {
        const double A=2*PI*I/Seg,D=2*PI*(I+1)/Seg;const C K=I%2?0xf4f3ee:0xe9e7df;
        M.B.Quad(Rad(A,58,18),Rad(D,58,18),Rad(D,46,18),Rad(A,46,18),K);
        M.B.Quad(Rad(D,58,18),Rad(A,58,18),Rad(A,61,-8),Rad(D,61,-8),K);
        M.B.Quad(Rad(A,46,18),Rad(D,46,18),Rad(D,46,6),Rad(A,46,6),Shade(K,.9));
    }
    M.B.Surf=ESurf::Soil;M.B.Disk({0,0,9},47,0x7a6048,Seg);
    M.Firm(Mark,0,0,.95);
}
}
void GrowCrop(FShape& Out,uint32 Id,int Lod);   // IslandPlots.cpp
C LeafPaint(ESpecies Species,int Shape,int Term){return TreePaint(Species,Shape%TreeShapes,Term).Mid;}

void Grow(FShape& Out,uint32 Id,int Lod)
{
    const EPlant Kind=KindOf(Id);const int N=VariantOf(Id);
    if(Kind==EPlant::Crop){GrowCrop(Out,Id,Lod);return;}
    FMaker M(Out,Id,Lod);
    const auto& Green=Turf[M.Season];
    switch(Kind)
    {
    case EPlant::Lawn:Tuft(M,34,31,8,16,.74,M.Lod==1?5.8:4.4,Green,2,1,.55,0,.46);break;
    case EPlant::Meadow:Tuft(M,18,29,18,36,.56,5.2,Green,3,2,.85,0,.36);break;
    case EPlant::Tall:
    {
        Tuft(M,19,28,38,70,.52,5.6,Green,4,3,1.,.10,.55);
        const C Seed=M.Season==2?0xe2ae4e:M.Season==3?0xdccfa6:0xe2ec98;
        for(int I=0;I<3;++I){const double A=I*1.9+N;const V Root=Rad(A,12,-2),Tip=Root+Rad(A,16,M.Rnd(66,84));if(M.Lod<2)Stem(M,Root,Tip,1.7,Green.Low,Seed,1.);if(M.Lod){M.Petal(Tip,(Rad(A,.35)+V(0,0,1)).GetSafeNormal(),Rad(A),23,4.2,Mix(Seed,Green.High[1],.35),Seed,1.);continue;}
            // The ear: slim grains, left and right by turns, the last one on top.
            const V Down=(Root-Tip).GetSafeNormal();for(int J=0;J<6;++J)M.Petal(Tip+Down*(J*4.2-3.),(Rad(A+1.57+J*PI,J?.42:.05)-Down).GetSafeNormal(),Rad(A+J*.4),J?9.5:11,2.3,Mix(Seed,Green.High[1],.40),J%3?Seed:Shade(Seed,1.05),1.);
        }
        break;
    }
    case EPlant::Clover:Clover(M);break;
    case EPlant::Bloom:Bloom(M,Blooms[M.Season][N%5],30,1.,0,Turf[M.Season==3?0:M.Season]);break;
    case EPlant::Fern:Fern(M);break;
    case EPlant::Reed:Reed(M);break;
    case EPlant::Dune:Dune(M);break;
    case EPlant::Creeper:Creeper(M);break;
    case EPlant::Fallen:Fallen(M,N&7);break;
    case EPlant::Toadstool:M.Flex=0;Toadstool(M,N);break;
    case EPlant::Shell:M.Flex=0;Shell(M,N);break;
    case EPlant::Driftwood:M.Flex=0;Driftwood(M,N);break;
    case EPlant::Wrack:Wrack(M,N);break;
    case EPlant::Litter:M.Flex=0;Litter(M,N);break;
    case EPlant::Potted:Potted(M,N);break;
    case EPlant::Bouquet:Bouquet(M,N);break;
    case EPlant::Tree:Tree(M,ESpecies(FMath::Clamp(N/16,0,int(ESpecies::Count)-1)),N&15);break;
    case EPlant::Shrub:Shrub(M,N);break;
    case EPlant::Hedge:Hedge(M,N);break;
    case EPlant::Bedding:Bedding(M,N);break;
    case EPlant::Berry:Berry(M,N);break;
    case EPlant::Rock:Rock(M,N);break;
    case EPlant::Pebble:Pebble(M,N);break;
    case EPlant::Rubble:Rubble(M,N);break;
    case EPlant::Basin:Basin(M,N);break;
    case EPlant::Stump:Stump(M,N);break;
    case EPlant::Grate:Grate(M);break;
    case EPlant::Planter:Planter(M,N);break;
    case EPlant::Kerb:Kerb(M);break;
    default:break;
    }
}
const FShape& Cached(uint32 Id,int Lod)
{
    // Tiles are planted on several threads. Shapes stay where they are once grown, so only the lookup needs the lock.
    static FCriticalSection Door;static TMap<uint64,TUniquePtr<FShape>> Store;
    const FScopeLock Lock(&Door);
    auto& Slot=Store.FindOrAdd(uint64(Id)<<8|uint32(Lod));
    if(!Slot){Slot=MakeUnique<FShape>();Grow(*Slot,Id,Lod);}
    return *Slot;
}
void Stamp(Batch& Into,uint32 Id,const FTransform& At,int Lod,C Petal)
{
    const FShape& Shape=Cached(Id,Lod);
    const int Base=Into.Pos.Num();const bool Grained=!Into.Deform&&Into.Tangents.Num()==Base;
    Into.Append(Shape.B,At);
    if(Grained)Into.Tangents.SetNum(Into.Pos.Num());                                                   // plants have no grain, but the planks next to them do
    if(Petal)for(int I=Base;I<Into.Col.Num();++I)if(Shape.Hinge[I-Base].W>1.5f)
    {
        // Blossom of any colour: the shape only knows how light each petal is.
        const FColor Was=Into.Col[I];const FColor K=RGB(Shape.Hinge[I-Base].W>2.5f?Mix(Petal,0xffffff,.42):Petal).ToFColor(false);const float T=Was.R/235.f;
        Into.Col[I]=FColor(uint8(FMath::Min(255.f,K.R*T)),uint8(FMath::Min(255.f,K.G*T)),uint8(FMath::Min(255.f,K.B*T)),Was.A);
    }
    // Plain meshes know nothing about leaf phases, keep the surface id whole and the sway gentle.
    for(int I=Base;I<Into.UV.Num();++I){Into.UV[I].X=FMath::FloorToDouble(Into.UV[I].X);Into.UV[I].Y*=.8;}
    Into.Ind.Reserve(Into.Ind.Num()+Shape.Thin.Num()*2);
    for(int I=0;I+2<Shape.Thin.Num();I+=3)
    {
        const int A=Base+Shape.Thin[I],D=Base+Shape.Thin[I+1],E=Base+Shape.Thin[I+2];
        Into.Ind.Append({A,D,E,A,E,D});
    }
}
void Posy(Batch& Into,V At,double Size,C Petal,int Seed)
{
    FShape Shape;FMaker M(Shape,Key(EPlant::Bloom,Seed%5,Into.SeasonId==3?0:Into.SeasonId),1);
    FBloomKind K=Blooms[M.Season][Seed%5];
    K.Petal=Petal;K.Edge=Mix(Petal,0xffffff,.35);K.Stems=4;K.Height=30;K.Head=9;if(K.Form==4)K.Form=0;K.Petals=FMath::Max(5,K.Petals);
    Bloom(M,K,15,1.,0,Turf[Into.SeasonId==3?0:Into.SeasonId]);
    const int Base=Into.Pos.Num();const bool Grained=!Into.Deform&&Into.Tangents.Num()==Base;
    Into.Append(Shape.B,FTransform(FRotator(0,Seed*67.,0),At,V(Size)));if(Grained)Into.Tangents.SetNum(Into.Pos.Num());
    for(int I=Base;I<Into.UV.Num();++I)Into.UV[I]=P(double(uint8(ESurf::Leaf)),Into.UV[I].Y*.5);
    for(int I=0;I+2<Shape.Thin.Num();I+=3){const int A=Base+Shape.Thin[I],D=Base+Shape.Thin[I+1],E=Base+Shape.Thin[I+2];Into.Ind.Append({A,D,E,A,E,D});}
}
}

// The older Batch calls keep working for thumbnails, previews, islets and window boxes.
namespace Tide::Clay
{
void Batch::TreeModel(V O,double Size,int Type,int Var)
{
    const auto Species=Flora::ESpecies(FMath::Clamp(Type,0,int(Flora::ESpecies::Count)-1));
    Flora::Stamp(*this,Flora::TreeKey(Species,Var,SeasonId),FTransform(FRotator(0,Var*41.,0),O,V(Size)),Detail?1:2);
}
void Batch::Grass(V O,double Size,int Var)
{
    Flora::Stamp(*this,Flora::Key(Flora::EPlant::Meadow,Var&1,SeasonId),FTransform(FRotator(0,Var*77.,0),O,V(Size*.55,Size*.55,Size*.85)),Detail?1:2);
}
void Batch::Flowers(V O,double Size,C K,int Var){Flora::Posy(*this,O,Size,K,Var);}
void Batch::Stone(V O,double Size,int Var)
{
    Flora::Stamp(*this,Flora::Key(Flora::EPlant::Rock,Var%5,SeasonId),FTransform(FRotator(0,Var*23.,0),O,V(Size*.94)),Detail?1:2);
}
void Batch::Crop(V O,int Type,double Phase,int Seed)
{
    Type=FMath::Clamp(Type,0,5);
    const int Stage=Phase>=.995?3:Phase>=.6?2:Phase>=.25?1:0;
    Flora::Stamp(*this,Flora::CropKey(Type,Stage),FTransform(FRotator(0,Seed*37.,0),O,V(.8)),Detail?1:2);
}
}
