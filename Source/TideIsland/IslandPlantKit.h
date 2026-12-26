#pragma once
#include "IslandFlora.h"

// Private toolbox for the files that model plants. Use IslandFlora.h everywhere else.
namespace Tide::Flora
{
using namespace Clay;
struct FPaint {C Deep,Mid,Lit;};
inline C Ramp(const FPaint& Q,double T){T=FMath::Clamp(T,0.,1.);return T<.5?Mix(Q.Deep,Q.Mid,T*2.):Mix(Q.Mid,Q.Lit,T*2.-1.);}
constexpr C Snow=0xf4f8fb,SnowShade=0xcfdfea;

struct FMaker
{
    FShape& S;Batch& B;FRandomStream R;
    int Lod,Season;
    double Flex=1.,Tall=100.,Curve=.7;
    FMaker(FShape& Shape,uint32 Id,int InLod):S(Shape),B(Shape.B),R(int32(HashCombine(Id&0xffffff00u,7919u))),Lod(InLod),Season(int(Id&3))
    {
        B.Detail=InLod==0?1:0;B.SeasonId=Season;B.Surf=ESurf::Leaf;
    }
    double Rnd(double A=0.,double Z=1.){return FMath::Lerp(A,Z,double(R.FRand()));}
    double Bend(double Z)const{return Flex*FMath::Pow(FMath::Clamp(Z/Tall,0.,1.),Curve);}
    int Put(const V& At,const V& N,C K,double Open,double Extra,double Soft,const V& Arm=V::ZeroVector,double Order=1.)
    {
        FColor Q=RGB(K).ToFColor(false);Q.A=uint8(FMath::Clamp(Open,0.,1.)*255.);
        B.Nrm.Add(N);B.Col.Add(Q);B.UV.Add({double(uint8(B.Surf))+FMath::Clamp(Extra,0.,1.)*.9,Soft});
        S.Hinge.Add(FVector4f(float(Arm.X),float(Arm.Y),float(Arm.Z),float(Order)));
        return B.Pos.Add(At);
    }
    void Thin(int A,int D,int E){S.Thin.Add(A);S.Thin.Add(D);S.Thin.Add(E);}
    // Finishes solid parts made with ordinary Batch calls since Mark. Soft<0 bends with height.
    void Firm(int Mark,double Extra=0,double Soft=-1.,double Open=1.,const V* Pivot=nullptr,double Order=1.)
    {
        for(int I=Mark;I<B.Pos.Num();++I)
        {
            const V Arm=Pivot?B.Pos[I]-*Pivot:V::ZeroVector;
            B.UV[I]=P(double(uint8(B.Surf))+Extra*.9,Soft<0?Bend(Pivot?Pivot->Z:B.Pos[I].Z):Soft);
            B.Col[I].A=uint8(FMath::Clamp(Open,0.,1.)*255.);
            S.Hinge.Add(FVector4f(float(Arm.X),float(Arm.Y),float(Arm.Z),float(Order)));
        }
    }
    // A blade of grass: rises, then leans over. Extra runs from root to tip so the root can take the ground's colour.
    int Blade(const V& Root,double Yaw,double Height,double Reach,double Width,C Low,C High,int Segs,double Soft=1.,double Droop=0.,double RiseTop=.95,double RiseLow=0.)
    {
        const V Out=Rad(Yaw),Side=Rad(Yaw+PI*.5+Rnd(-.6,.6));
        const V Knee=Root+Out*(Reach*.28)+V(0,0,Height*.80),Tip=Root+Out*Reach+V(0,0,Height*(1.-Droop));
        int Last=-1;
        for(int I=0;I<=Segs;++I)
        {
            const double T=double(I)/Segs;
            const V At=FMath::Lerp(FMath::Lerp(Root,Knee,T),FMath::Lerp(Knee,Tip,T),T);
            const V N=(V::UpVector+Out*(.08+.26*T)).GetSafeNormal();
            const C K=Mix(Low,High,T);
            const double Open=.66+.34*T,Rise=FMath::Lerp(RiseLow,RiseTop,T);
            if(I==Segs){Last=Put(At,N,K,Open,Rise,Soft*T);Thin(Last-2,Last-1,Last);}
            else
            {
                const double Half=Width*.5*(T<.4?.80+.5*T:FMath::Pow((1.-T)/.6,.65));
                const int A=Put(At-Side*Half,N,K,Open,Rise,Soft*T);Put(At+Side*Half,N,K,Open,Rise,Soft*T);
                if(I){Thin(A-2,A-1,A);Thin(A-1,A+1,A);}
            }
        }
        return Last;
    }
    // A flat pointed petal or leaf without a hinge, for things that move with their stem.
    void Petal(const V& From,const V& Along,const V& Face,double Length,double Width,C Base,C Tip,double Soft,double Extra=1.,double Belly=.5,double Cup=0.)
    {
        const V Side=V::CrossProduct(Face,Along).GetSafeNormal()*Width*.5,N=(Face*.38+V(0,0,.9)).GetSafeNormal();
        const V Mid=From+Along*(Length*Belly)+Face*Cup;
        const int A=Put(From,N,Base,.82,Extra,Soft);
        Put(Mid-Side,N,Mix(Base,Tip,.6),1,Extra,Soft);Put(Mid+Side,N,Mix(Base,Tip,.5),1,Extra,Soft);Put(From+Along*Length,N,Tip,1,Extra,Soft);
        Thin(A,A+1,A+2);Thin(A+1,A+3,A+2);
    }
    // A petal with a rounded end. Hollow lifts its sides, Curl turns the end up or, below zero, down.
    void Round(const V& From,const V& Along,const V& Face,double Length,double Width,C Base,C Tip,double Soft,double Hollow=.1,double Curl=0.,double Extra=1.)
    {
        if(Lod){Petal(From,Along,Face,Length,Width*.96,Base,Tip,Soft,Extra,.64,Length*Hollow*.4);return;}
        const V Side=V::CrossProduct(Face,Along).GetSafeNormal(),N=(Face*.45+V(0,0,.85)).GetSafeNormal();
        auto Dot=[&](double T,double W,C K,double Open){return Put(From+Along*(Length*T)+Side*(Width*W)+Face*(Length*(Hollow*4.*W*W+Curl*T*T)),(N+Side*(W*-.55)).GetSafeNormal(),K,Open,Extra,Soft);};
        const int I=Dot(0,0,Base,.80);Dot(.50,-.44,Mix(Base,Tip,.55),1);Dot(.50,.44,Shade(Mix(Base,Tip,.45),.96),1);Dot(.87,-.34,Tip,1);Dot(.87,.34,Shade(Tip,.97),1);Dot(1.,0,Shade(Tip,1.03),1);
        Thin(I,I+1,I+2);Thin(I+1,I+3,I+4);Thin(I+1,I+4,I+2);Thin(I+3,I+5,I+4);
    }
    // The last vertices were made for a crown, but this plant bends as a whole.
    void Grow(int Count,double Extra,double Soft){for(int I=FMath::Max(0,B.Pos.Num()-Count);I<B.Pos.Num();++I){B.UV[I]=P(double(uint8(B.Surf))+Extra*.9,Soft);S.Hinge[I]=FVector4f(0,0,0,1);}}
    // One leaf of a crown: two halves folded along the rib, bowed towards the tip. It hinges at its base so the shader can rock, shrink or drop it.
    // Fold lifts the edges, Bow lets the tip hang, both as a share of the leaf. Up close it has a round outline, further away it is a kite with a crease.
    void Leaf(const V& At,const V& Along,const V& Face,double Length,double Width,const V& Light,C Base,C Tip,double Open,double Order,FRandomStream& Q,double Fold=.16,double Bow=.16,int Cut=-1)
    {
        const V Side=V::CrossProduct(Face,Along).GetSafeNormal();
        const double Soft=Bend(At.Z),Phase=.08+.92*Q.FRand();if(Cut<0)Cut=Lod;
        // One half looks at the light a little more than the other, that is what makes the crease readable.
        const V NL=(Light-Side*.34).GetSafeNormal(),NR=(Light+Side*.34).GetSafeNormal();
        auto Dot=[&](double T,double W,const V& N,C K){const V X=At+Along*(Length*T)+Side*(Width*W)+Face*(Width*Fold*2.*FMath::Abs(W)-Length*Bow*T*T);return Put(X,N,K,Open,Phase,Soft,X-At,Order);};
        const C Lit=Mix(Base,Tip,.75),Dim=Shade(Mix(Base,Tip,.42),.95);
        if(Cut==0)
        {
            const int I=Dot(0,0,Light,Shade(Base,.90));
            Dot(.27,-.41,NL,Lit);Dot(.30,0,Light,Mix(Base,Tip,.5));Dot(.27,.41,NR,Dim);
            Dot(.64,-.40,NL,Mix(Lit,Tip,.6));Dot(.66,0,Light,Mix(Base,Tip,.8));Dot(.64,.40,NR,Mix(Dim,Tip,.5));
            Dot(1.,0,Light,Shade(Tip,1.03));
            Thin(I,I+1,I+2);Thin(I,I+2,I+3);Thin(I+1,I+4,I+5);Thin(I+1,I+5,I+2);Thin(I+2,I+5,I+6);Thin(I+2,I+6,I+3);Thin(I+4,I+7,I+5);Thin(I+5,I+7,I+6);
        }
        else if(Cut==1)
        {
            const int I=Dot(0,0,Light,Shade(Base,.94));Dot(.44,-.50,NL,Lit);Dot(.44,0,Light,Mix(Base,Tip,.6));Dot(.44,.50,NR,Dim);Dot(1.,0,Light,Tip);
            Thin(I,I+1,I+2);Thin(I,I+2,I+3);Thin(I+1,I+4,I+2);Thin(I+2,I+4,I+3);
        }
        else
        {
            const int I=Dot(0,0,Light,Base);Dot(.47,-.5,NL,Lit);Dot(.47,.5,NR,Dim);Dot(1.,0,Light,Tip);
            Thin(I,I+1,I+2);Thin(I+1,I+3,I+2);
        }
    }
    // A small blossom in one piece: five round petals with a notch between them, a shallow bowl around a heart.
    void Star(const V& At,const V& Out,double R1,double Turn,C Petal,C Edge,C Heart,const V& Light,double Open,double Order)
    {
        const V X=V::CrossProduct(FMath::Abs(Out.Z)>.9?V::RightVector:V::UpVector,Out).GetSafeNormal(),Y=V::CrossProduct(Out,X);const double Soft=Bend(At.Z),Phase=.08+.9*FMath::Frac(FMath::Abs(Turn)*.37);
        auto Dot=[&](double A,double R2,double Up,C K){const V D=X*FMath::Cos(A)+Y*FMath::Sin(A),Q=At+D*(R1*R2)+Out*(R1*Up);return Put(Q,(Light+D*(R2*.34)).GetSafeNormal(),K,Open,Phase,Soft,Q-At,Order);};
        const int J=Dot(0,0,0,Mix(Petal,Heart,.60));
        if(Lod==2){for(int I=0;I<5;++I)Dot(Turn+I*2*PI/5.,1.,.15,I%2?Edge:Mix(Petal,Edge,.6));for(int I=0;I<5;++I)Thin(J,J+1+I,J+1+(I+1)%5);return;}
        for(int I=0;I<5;++I){const double A=Turn+I*2*PI/5.;const C K=I%2?Edge:Mix(Petal,Edge,.7);Dot(A-PI/5.,.47,.08,Petal);Dot(A-.30,.96,.20,K);Dot(A+.30,.96,.24,Shade(K,.97));}
        for(int I=0;I<15;++I)Thin(J,J+1+I,J+1+(I+1)%15);
    }
    // A big leaf cut into fingers, for breadfruit, papaya and other broad things.
    void Fingered(const V& At,const V& Along,const V& Face,double Length,double Width,const V& Light,C Base,C Tip,double Open,FRandomStream& Q)
    {
        if(Lod==2){Leaf(At,Along,Face,Length,Width*.8,Light,Base,Tip,Open,1.,Q,.1,.2);return;}
        const V Side=V::CrossProduct(Face,Along).GetSafeNormal();const double Soft=Bend(At.Z),Phase=.08+.92*Q.FRand();
        auto Dot=[&](double T,double W,C K,double Lean){const V X=At+Along*(Length*T)+Side*(Width*W)+Face*(Width*.22*FMath::Abs(W)-Length*.20*T*T-Width*.30*W*W);return Put(X,(Light+Side*Lean).GetSafeNormal(),K,Open,Phase,Soft,X-At,1.);};
        static constexpr double Rib[]={0,.26,.50,.74,1.};static constexpr double Tips[][2]={{.33,.47},{.60,.50},{.85,.35}},Dips[][2]={{.18,.17},{.42,.19},{.68,.17},{.90,.08}};
        const int R0=B.Pos.Num();for(int I=0;I<5;++I)Dot(Rib[I],0,Mix(Shade(Tip,1.06),Base,I==0?.5:.15),0);
        for(double E:{-1.,1.})
        {
            const C Lit=E<0?Tip:Mix(Base,Tip,.55);int D[4],X[3];
            for(int I=0;I<4;++I)D[I]=Dot(Dips[I][0],Dips[I][1]*E,Mix(Base,Lit,.45),E*.2);
            for(int I=0;I<3;++I)
            {
                // A finger ends round: two corners up close, one from further away.
                X[I]=Dot(Tips[I][0],Tips[I][1]*E,Lit,E*.34);if(Lod==0){const int Y=Dot(Tips[I][0]+.115,Tips[I][1]*E*.90,Shade(Lit,1.03),E*.3);Thin(D[I],X[I],Y);Thin(D[I],Y,D[I+1]);}
            }
            for(int I=0;I<3;++I){if(Lod)Thin(D[I],X[I],D[I+1]);Thin(R0+I,D[I],R0+I+1);Thin(D[I],D[I+1],R0+I+1);}Thin(R0+3,D[3],R0+4);
        }
    }
    // A long leaf folded along its rib that rises and bends over under its own weight: banana, pandanus, strelitzia, reeds.
    // Droop is how far the tip sinks, Belly where it is widest. Torn: how many slits the wind has made in a side.
    void Strap(const V& From,const V& Along,double Length,double Width,double Droop,double Fold,C Low,C High,int Segs,double Soft0,double Soft1,double Belly=.45,int Torn=0,double Extra=-1.,const V* Pivot=nullptr)
    {
        const V Flat=V(Along.X,Along.Y,0).GetSafeNormal(UE_SMALL_NUMBER,V::ForwardVector),Side(-Flat.Y,Flat.X,0);const double Phase=Extra<0?.1+.85*Rnd():Extra;const V Hub=Pivot?*Pivot:From;
        auto Mid=[&](double T){return From+Along*(Length*T)+V(0,0,-Length*Droop*T*T)-Flat*(Length*Droop*.22*T*T*T);};
        auto Half=[&](double T){return Width*.5*FMath::Pow(FMath::Max(0.,FMath::Sin(PI*FMath::Pow(FMath::Clamp(T,0.,1.),FMath::Loge(.5)/FMath::Loge(Belly)))),.72)+Width*.05*(1.-T);};
        int Before=-1;
        for(int I=0;I<=Segs;++I)
        {
            const double T=double(I)/Segs;const V At=Mid(T),Dir=(Mid(FMath::Min(1.,T+.04))-Mid(FMath::Max(0.,T-.04))).GetSafeNormal(),Up=V::CrossProduct(Dir,Side).GetSafeNormal()*(V::CrossProduct(Dir,Side).Z<0?-1.:1.);
            const V N=(Up*.75+V(0,0,.5)).GetSafeNormal();const double Bend0=FMath::Lerp(Soft0,Soft1,T),W=Half(T);const C K=Shade(Mix(Low,High,.15+.85*T),I&1?1.03:.965);
            if(I==Segs){const int Q=Put(At,N,High,1,Phase,Bend0,(At-Hub)*.35);Thin(Before,Q,Before+1);Thin(Before+1,Q,Before+2);break;}
            const V Lift=Up*(W*Fold);
            const int Q=Put(At-Side*W+Lift,(N-Side*.36).GetSafeNormal(),Shade(K,1.05),.92+.08*T,Phase,Bend0,(At-Hub)*.35);
            Put(At,N,Shade(Mix(K,High,.35),.97+.05*T),.86+.14*T,Phase,Bend0,(At-Hub)*.35);Put(At+Side*W+Lift,(N+Side*.36).GetSafeNormal(),Shade(K,.90),.92+.08*T,Phase,Bend0,(At-Hub)*.35);
            if(Before>=0)
            {
                Thin(Before,Q,Before+1);Thin(Before+1,Q,Q+1);Thin(Before+1,Q+1,Before+2);Thin(Before+2,Q+1,Q+2);
                if(Torn>0&&I>1&&(I*7+int(Phase*50))%(Segs+1)<Torn)
                {
                    // A slit: the part behind it hangs a little lower.
                    const int E=(I+int(Phase*31))&1?0:2;B.Pos[Before+E]=FMath::Lerp(B.Pos[Before+E],B.Pos[Before+1],.72);B.Pos[Q+E]-=Up*(W*.22);
                }
            }
            Before=Q;
        }
    }
    // Rounds off the corners of a path. Between is how many points come between two given ones.
    static void Smooth(TConstArrayView<V> Path,TConstArrayView<double> Radius,int Between,TArray<V>& P0,TArray<double>& R0)
    {
        P0.Reset();R0.Reset();const int N=Path.Num();
        for(int I=0;I+1<N;++I)for(int J=0;J<=Between;++J)
        {
            const double T=double(J)/(Between+1),T2=T*T,T3=T2*T;const V A=Path[FMath::Max(0,I-1)],B0=Path[I],D=Path[I+1],E=Path[FMath::Min(N-1,I+2)];
            P0.Add((B0*2.+(D-A)*T+(A*2.-B0*5.+D*4.-E)*T2+(B0*3.-A-D*3.+E)*T3)*.5);R0.Add(FMath::Lerp(Radius[I],Radius[I+1],T));
        }
        P0.Add(Path.Last());R0.Add(Radius.Last());
    }
    // A bough or trunk through a few points. Relief is how deep the bark is furrowed, as a share of the radius.
    void Limb(TConstArrayView<V> Path0,TConstArrayView<double> Radius0,C Low,C High,int Sides,double Flare=0.,double White=0.,double Relief=0.,bool Even=false)
    {
        TArray<V> Path;TArray<double> Radius;
        Smooth(Path0,Radius0,Even||Path0.Num()<3||Lod==2?0:Lod==0?(Radius0[0]>6?3:2):1,Path,Radius);
        if(Lod==0&&Relief>0)Sides=FMath::Max(Sides,Radius0[0]>14?18:12);
        if(Lod==1)Sides=FMath::Max(4,Sides-2);else if(Lod==2)Sides=FMath::Max(3,Sides-4);
        const ESurf Keep=B.Surf;B.Surf=ESurf::Wood;
        const int Rows=Path.Num();int Before=-1;V Right=V::ZeroVector;double Widest=.01;for(double R1:Radius)Widest=FMath::Max(Widest,R1);
        for(int I=0;I<Rows;++I)
        {
            const V T=(Path[FMath::Min(Rows-1,I+1)]-Path[FMath::Max(0,I-1)]).GetSafeNormal();
            if(I==0)Right=V::CrossProduct(FMath::Abs(T.Z)>.9?V::RightVector:V::UpVector,T).GetSafeNormal();
            Right=(Right-T*V::DotProduct(Right,T)).GetSafeNormal();
            const V Across=V::CrossProduct(T,Right);
            const int Row=B.Pos.Num();const double Run=double(I)/FMath::Max(1,Rows-1);
            const double Foot=Flare*FMath::Square(FMath::Clamp(1.-Run*3.2,0.,1.));      // the foot spreads into the ground instead of ending in a cone
            for(int J=0;J<Sides;++J)
            {
                const double A=J*2*PI/Sides,Toe=1.+Foot*(.55+.45*FMath::Cos(A*3.+1.1+Run*2.));
                // Furrows run up the stem and wander a little from row to row.
                const double Rough=Relief>0&&Lod==0?((J+(Noise(J/2,I/3,31)>.72))%2?-.62:.38)+.55*(Noise(J,I,Rows)-.5):.5*(Noise(J,I,Rows)-.5);
                const double Out=Toe*(1.+(Relief>0?Relief:.07)*Rough);
                const V N=(Right*FMath::Cos(A)+Across*FMath::Sin(A));
                C K=Shade(Mix(Low,High,Run),(Relief>0&&Lod==0?.93+.20*Rough:.90+.17*Noise(J,I/2,5))+.06*N.Z);
                const V At=Path[I]+N*Radius[I]*Out;
                if(At.Z<White)K=Mix(0xf3f2ea,K,.06+.05*Noise(J,I,9)+(Relief>0?.10*FMath::Max(0.,-Rough):0.));
                Put(At,N,K,FMath::Lerp(.62,.92,FMath::Min(1.,Run*4.)),0,Bend(Path[I].Z));
            }
            if(Before>=0)for(int J=0;J<Sides;++J)
            {
                const int J1=(J+1)%Sides;
                B.TriangleIndex(Before+J,Before+J1,Row+J1);B.TriangleIndex(Before+J,Row+J1,Row+J);
            }
            Before=Row;
        }
        B.Surf=Keep;
    }
    // The shaded mass inside a crown, so gaps between leaves show depth instead of sky.
    void Core(const V& At,const V& Radius,C K,double Open,double Order)
    {
        const int Mark=B.Pos.Num(),Seed=B.TileSeed;B.TileSeed=Mark;
        B.Oval(At,Radius,K,Lod==0?12:Lod==1?9:6,Lod==0?7:Lod==1?5:3,Lod==2?.12:.17);
        B.TileSeed=Seed;
        Firm(Mark,0,Bend(At.Z),Open,&At,Order);
    }
    void Ball(const V& At,double Radius,C K,double Extra,double Soft,double Squash=1.,const V* Pivot=nullptr,double Order=1.)
    {
        const int Mark=B.Pos.Num();
        B.Oval(At,V(Radius,Radius,Radius*Squash),K,Lod==0?8:Lod==1?6:4,Lod==0?5:Lod==1?3:2);
        Firm(Mark,Extra,Soft,1.,Pivot,Order);
    }
};

struct FPuff {V At,R;};
struct FCrown
{
    FPaint Paint{};
    double Length=23,Width=14.5,Density=1.,Core=.76,Hang=.4,Snow=0,Order=0;           // Order: share of leaves that may fall
    double Inside=.22;                                                                // 0 dark heart .. 1 as light as the leaves
    double Bunch=27,Gap=.07,Loose=.13;                                                // leaves grow in sprays of this radius. Gap: share left out, Loose: share that sticks out of the outline
    int Leaves=9;                                                                     // in one spray
    enum EKind : uint8 {Plain,Fingers,Flowers} Kind=Plain;                            // Flowers: blossom instead of leaves
    C Heart=0xd84f7c,Bark=0x6d4a42,Petal=0,Petal2=0;double Bloom=0;                    // Bloom: share of leaves in another colour
};
struct FBladePaint {C Low;C High[4];};
struct FBloomKind {C Petal,Edge,Heart;double Height,Head;int Petals,Form,Stems;};
extern const FBladePaint Turf[4];       // lawn and meadow colours per season
extern const FBloomKind Blooms[4][5];
void Crown(FMaker& M,TConstArrayView<FPuff> Puffs,const FCrown& Q,int Seed);
void Blossom(FMaker& M,const V& At,const V& Out,double Size,C Petal,C Edge,C Heart,double Order=1.,const V* Light=nullptr);
void Clipped(FMaker& M,const V& Mid,const V& Half,double Round,const FPaint& Paint,double Leaf,int Seed,double Fill=1.);   // a hedge or a ball under the shears
void Tuft(FMaker& M,int Blades,double Spread,double Low,double High,double Lean,double Width,const FBladePaint& Q,int S0,int S1,double Soft,double Droop=0.,double Deep=0.);
void Head(FMaker& M,const V& At,const V& Up,double Yaw,const FBloomKind& K,double Size,double Soft);
void Stem(FMaker& M,const V& Root,const V& Tip,double Width,C Low,C High,double Soft);
}
