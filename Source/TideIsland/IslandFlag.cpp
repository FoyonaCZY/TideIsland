#include "IslandFlag.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "HarborHUD.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

namespace Tide
{
const TCHAR* FlagPatternNames[FlagPatterns]={TEXT("纯色"),TEXT("横条"),TEXT("竖条"),TEXT("斜带"),TEXT("十字"),TEXT("方角"),TEXT("三角"),TEXT("日出")};
const TCHAR* FlagEmblemNames[FlagEmblems]={TEXT("无"),TEXT("椰树"),TEXT("海龟"),TEXT("独木舟"),TEXT("太阳"),TEXT("鱼钩"),TEXT("贝壳"),TEXT("军舰鸟"),TEXT("群星"),TEXT("海浪"),TEXT("椰子")};
FTINation DefaultFlag(){FTINation N;N.Pattern=1;N.Emblem=1;N.Colours={0,6,5};return N;}
FTINation ForeignFlag(int Country)
{
    auto Make=[](int Pattern,int Emblem,int A,int B,int D){FTINation N;N.Pattern=Pattern;N.Emblem=Emblem;N.Colours={A,B,D};return N;};
    switch(Country)
    {
    case Jinsha:return Make(7,8,5,4,8);          // gold and orange rays, a purple sun full of stars
    case Donglan:return Make(3,0,10,4,1);        // slate, a glowing orange bar, steel blue
    case Norland:return Make(4,0,11,6,2);        // pale blue, white cross, navy line
    case Balon:return Make(1,4,5,4,10);          // noon, dusk and night over the dunes, a dark sun
    case Moru:return Make(0,2,9,6,7);            // pink, with a white turtle
    default:return DefaultFlag();
    }
}

namespace
{
using P=FVector2D;
double Luma(uint32 C){auto F=[](uint32 V){const double T=(V&255)/255.;return T<=.04?T/12.9:FMath::Pow((T+.055)/1.055,2.4);};return .2126*F(C>>16)+.7152*F(C>>8)+.0722*F(C);}
double Apart(uint32 A,uint32 B){const double X=Luma(A)+.05,Y=Luma(B)+.05;return X>Y?X/Y:Y/X;}
struct FPen
{
    TArray<FFlagPiece>& Out;bool Fine=false,Rough=false;P Mid=P::ZeroVector;double R=1,Tilt=0;int Layer=0;
    P At(P Q)const{const double S=FMath::Sin(Tilt),C=FMath::Cos(Tilt);return Mid+P(Q.X*C-Q.Y*S,Q.X*S+Q.Y*C)*R;}
    FFlagPiece& Add(FFlagPiece::EForm Form,uint32 K){auto& Q=Out.AddDefaulted_GetRef();Q.Form=Form;Q.Paint=K;Q.Layer=Layer;return Q;}
    void Poly(std::initializer_list<P> E,uint32 K){auto& Q=Add(FFlagPiece::Convex,K);for(const P& X:E)Q.Edge.Add(At(X));}
    void Star(std::initializer_list<P> E,P Core,uint32 K){auto& Q=Add(FFlagPiece::Fan,K);for(const P& X:E)Q.Edge.Add(At(X));Q.Core=At(Core);}
    void Disc(P C,double RX,uint32 K,double RY=0,double Turn=0,int Seg=0)
    {
        if(RY<=0)RY=RX;if(!Seg)Seg=Fine?FMath::Clamp(int(16+RX*R*130),16,64):Rough?8:FMath::Clamp(int(10+RX*R*46),10,22);auto& Q=Add(FFlagPiece::Convex,K);const double S=FMath::Sin(Turn),D=FMath::Cos(Turn);
        for(int I=0;I<Seg;++I){const double A=I*2*PI/Seg,X=FMath::Cos(A)*RX,Y=FMath::Sin(A)*RY;Q.Edge.Add(At(C+P(X*D-Y*S,X*S+Y*D)));}
    }
    // A band along a path, with a width at every point of it.
    void Band(TConstArrayView<P> Given,TConstArrayView<double> Thick,uint32 K)
    {
        // Close to the eye the path is rounded off between its points.
        TArray<P,TInlineAllocator<48>> Path;TArray<double,TInlineAllocator<48>> Wide;const int M=Given.Num(),More=Fine&&M>2&&M<10?5:1;
        for(int I=0;I+1<M;++I)for(int J=0;J<More;++J)
        {
            const double U=double(J)/More;const P& A=Given[FMath::Max(0,I-1)],&B=Given[I],&C=Given[I+1],&D=Given[FMath::Min(M-1,I+2)];
            Path.Add(.5*((2*B)+(C-A)*U+(2*A-5*B+4*C-D)*U*U+(3*B-A-3*C+D)*U*U*U));Wide.Add(FMath::Lerp(Thick[I],Thick[I+1],U));
        }
        Path.Add(Given[M-1]);Wide.Add(Thick[M-1]);const int N=Path.Num();auto& Q=Add(FFlagPiece::Strip,K);TArray<P,TInlineAllocator<24>> Low;
        for(int I=0;I<N;++I){const P D=(Path[FMath::Min(N-1,I+1)]-Path[FMath::Max(0,I-1)]).GetSafeNormal(),S(-D.Y,D.X);Q.Edge.Add(At(Path[I]+S*Wide[I]*.5));Low.Add(At(Path[I]-S*Wide[I]*.5));}
        for(int I=N-1;I>=0;--I)Q.Edge.Add(Low[I]);
    }
    // A leaf, a wing, a flipper: a curved blade that is thickest at Fat.
    void Blade(P A,P B,P C,double Wide,uint32 K,double Fat=.42,double Butt=0,int Seg=7)
    {
        if(Fine)Seg=16;else if(Rough)Seg=4;
        TArray<P,TInlineAllocator<16>> Path;TArray<double,TInlineAllocator<16>> W;
        for(int I=0;I<=Seg;++I)
        {
            const double T=double(I)/Seg,S=T<Fat?T/Fat*.5:.5+(T-Fat)/(1-Fat)*.5;Path.Add(A*(1-T)*(1-T)+B*2*T*(1-T)+C*T*T);
            W.Add(Wide*FMath::Max(T<Fat?FMath::Lerp(Butt,1.,T/Fat):0.,FMath::Pow(FMath::Max(0.,FMath::Sin(S*PI)),.85)));
        }
        Band(Path,W,K);
    }
    void Sparkle(P C,double Size,uint32 K,double Turn=0){auto& Q=Add(FFlagPiece::Fan,K);Q.Core=At(C);for(int I=0;I<10;++I){const double A=-PI*.5+Turn+I*PI/5,D=Size*(I%2?.42:1.);Q.Edge.Add(At(C+P(FMath::Cos(A),FMath::Sin(A))*D));}}
};
// K: the figure, D: a second colour that also reads on the ground, G: the ground itself, for lines cut out of the figure.
void Emblem(FPen& M,int Id,uint32 K,uint32 D,uint32 G)
{
    switch(Id)
    {
    case 1: // palm on its own little island
    {
        M.Band(TArray<P>{P(-.82,.86),P(-.42,.74),P(0,.70),P(.42,.74),P(.82,.86)},TArray<double>{.02,.2,.26,.2,.02},D);
        M.Band(TArray<P>{P(.20,.72),P(.14,.40),P(.04,.08),P(-.10,-.24)},TArray<double>{.23,.15,.125,.11},K);
        const P Top(-.12,-.30);M.Blade(Top,P(-.52,-.70),P(-.98,-.20),.24,K);M.Blade(Top,P(-.62,-.32),P(-.80,.28),.22,K);
        M.Blade(Top,P(-.18,-.92),P(-.66,-.92),.23,K);M.Blade(Top,P(.16,-.98),P(.62,-.84),.23,K);M.Blade(Top,P(.44,-.72),P(.94,-.24),.24,K);M.Blade(Top,P(.40,-.34),P(.62,.26),.22,K);
        M.Disc(P(-.24,-.17),.105,D);M.Disc(P(.01,-.15),.105,D);break;
    }
    case 2: // turtle, swimming up to the fly
    {
        const double Old=M.Tilt;M.Tilt=.62;
        for(double E:{-1.,1.}){M.Blade(P(E*.30,-.30),P(E*.86,-.62),P(E*.98,.06),.30,K,.4,.6);M.Blade(P(E*.32,.42),P(E*.60,.52),P(E*.66,.90),.24,K,.45,.5);}
        M.Disc(P(0,-.76),.20,K,.24);M.Poly({P(-.09,.62),P(.09,.62),P(0,.94)},K);M.Disc(P(0,.02),.50,G,.66);M.Disc(P(0,.02),.44,K,.60);
        M.Poly({P(0,-.30),P(.20,-.16),P(.20,.14),P(0,.28),P(-.20,.14),P(-.20,-.16)},D==K?G:D);
        for(int I=0;I<6;++I){const double A=PI/6+I*PI/3;const P Q(FMath::Cos(A),FMath::Sin(A));const P S(-Q.Y*.022,Q.X*.022),I0(Q.X*.22,Q.Y*.27),O0(Q.X*.45,Q.Y*.60+.02);M.Poly({I0-S,O0-S,O0+S,I0+S},G);}
        M.Tilt=Old;break;
    }
    case 3: // outrigger under a claw sail
        M.Blade(P(-.96,.34),P(0,.92),P(.96,.34),.25,K,.5);M.Band(TArray<P>{P(-.40,.88),P(0,.95),P(.44,.88)},TArray<double>{.06,.10,.06},D);
        M.Band(TArray<P>{P(-.03,.62),P(-.06,-.66)},TArray<double>{.065,.05},K);
        M.Blade(P(-.01,.50),P(.52,.10),P(.70,-.98),.46,D,.5);M.Blade(P(-.11,.50),P(-.48,.10),P(-.60,-.80),.38,K,.5);break;
    case 4: // sun
        for(int I=0;I<14;++I){const double A=I*PI/7;auto Q=[&](double T,double R){return P(FMath::Cos(T),FMath::Sin(T))*R;};M.Poly({Q(A-.15,.62),Q(A,I%2?.86:1.02),Q(A+.15,.62)},I%2?D:K);}
        M.Disc(P(0,0),.50,K);break;
    case 5: // carved hook
        M.Band(TArray<P>{P(.02,-.60),P(.10,-.28),P(.20,.10),P(.18,.46),P(-.08,.72),P(-.42,.66),P(-.60,.38),P(-.58,.10),P(-.42,-.16)},TArray<double>{.17,.20,.25,.31,.35,.32,.26,.18,.01},K);
        M.Poly({P(-.52,.08),P(-.24,.16),P(-.46,.30)},K);M.Disc(P(0,-.74),.21,K);M.Disc(P(0,-.74),.085,G);
        M.Band(TArray<P>{P(-.13,-.50),P(.17,-.56)},TArray<double>{.06,.06},D==K?G:D);M.Band(TArray<P>{P(-.09,-.38),P(.21,-.45)},TArray<double>{.06,.06},D==K?G:D);break;
    case 6: // scallop
        M.Poly({P(-.30,.92),P(-.36,.64),P(.36,.64),P(.30,.92)},D);
        for(int I=0;I<7;++I)
        {
            const double A=-PI*.5+(I-3)*.33,W=.142,L=1.42-FMath::Abs(I-3)*.11;const P O(0,.72);auto Q=[&](double T,double R){return O+P(FMath::Cos(T),FMath::Sin(T))*R;};
            M.Poly({Q(A-W,.10),Q(A-W,L*.90),Q(A-W*.55,L*.985),Q(A,L),Q(A+W*.55,L*.985),Q(A+W,L*.90),Q(A+W,.10)},I%2&&D!=K?D:K);
        }
        break;
    case 7: // frigate bird, wings wide
        for(double E:{-1.,1.})
        {
            M.Band(TArray<P>{P(0,-.06),P(E*.26,-.22),P(E*.50,-.42),P(E*.76,-.36),P(E*1.02,.02)},TArray<double>{.40,.32,.25,.17,.01},K);M.Blade(P(E*.03,.26),P(E*.05,.60),P(E*.24,.98),.17,K,.3,.8,5);
        }
        M.Blade(P(0,-.58),P(0,-.1),P(0,.52),.28,K,.4);M.Disc(P(0,-.50),.115,K);M.Band(TArray<P>{P(.02,-.56),P(.10,-.72),P(.10,-.88)},TArray<double>{.09,.06,.02},K);M.Disc(P(0,-.27),.10,D==K?G:D,.15);break;
    case 8: // a big star and the little ones it steers by
        M.Sparkle(P(-.20,.22),.62,K,-.12);M.Sparkle(P(.44,-.62),.27,D,.1);M.Sparkle(P(.76,-.12),.23,K,-.1);M.Sparkle(P(.70,.42),.19,D,.2);M.Sparkle(P(-.12,-.74),.22,K,.1);break;
    case 9: // breaker
        M.Band(TArray<P>{P(-.98,.44),P(-.62,.22),P(-.34,-.16),P(.04,-.44),P(.44,-.42),P(.64,-.12),P(.50,.14),P(.28,.10),P(.26,-.06)},TArray<double>{.03,.34,.52,.50,.36,.25,.17,.10,.03},K);
        M.Band(TArray<P>{P(-.98,.60),P(-.66,.50),P(-.34,.56),P(0,.66),P(.34,.60),P(.66,.46),P(.98,.50)},TArray<double>{.05,.15,.18,.17,.18,.16,.05},K);
        M.Band(TArray<P>{P(-.80,.86),P(-.52,.78),P(-.20,.84),P(.12,.92),P(.44,.86),P(.80,.76)},TArray<double>{.03,.11,.13,.13,.12,.03},D);break;
    case 10: // coconut, looking surprised
        M.Disc(P(0,.02),.84,K);M.Band(TArray<P>{P(-.52,-.44),P(-.28,-.62),P(0,-.68)},TArray<double>{.02,.09,.02},D==K?G:D);
        M.Disc(P(-.27,-.12),.135,G,.165);M.Disc(P(.27,-.12),.135,G,.165);M.Disc(P(0,.32),.165,G,.20);break;
    default:break;
    }
}
void Compose(const FTINation& N,double A,int Detail,TArray<FFlagPiece>& Out)
{
    uint32 C[3];for(int I=0;I<3;++I)C[I]=FlagShades[N.Colours.IsValidIndex(I)?FMath::Clamp(N.Colours[I],0,FlagColours-1):I==0?0:I==1?6:5];
    const int Pattern=FMath::Clamp(N.Pattern,0,FlagPatterns-1),Sign=FMath::Clamp(N.Emblem,0,FlagEmblems-1);const bool With=Sign>0;
    const bool Fine=Detail>1;FPen M{Out,Fine,Detail<1};constexpr double Tuck=.02;auto Rect=[&](double X0,double Y0,double X1,double Y1,uint32 K){M.Poly({P(X0,Y0),P(X1,Y0),P(X1,Y1),P(X0,Y1)},K);};
    uint32 Ground=C[0];P Mid(A*.5,.5);double R=.34;
    // Every colour runs on a little below the next one, so no soft edge lets the page shine through.
    switch(Pattern)
    {
    case 0:Rect(0,0,A,1,C[0]);break;
    case 1:{const double T=With?.25:1./3;Rect(0,0,A,T+Tuck,C[0]);M.Layer=1;Rect(0,T,A,1-T+Tuck,C[1]);M.Layer=2;Rect(0,1-T,A,1,C[2]);Ground=C[1];R=.215;break;}
    case 2:{const double T=A*(With?.25:1./3);Rect(0,0,T+Tuck,1,C[0]);M.Layer=1;Rect(T,0,A-T+Tuck,1,C[1]);M.Layer=2;Rect(A-T,0,A,1,C[2]);Ground=C[1];R=.27;break;}
    case 3:{const double W=.20,L=W-Tuck,U=W+Tuck;M.Poly({P(0,0),P(A*(1-L),0),P(0,1-L)},C[0]);M.Layer=1;M.Poly({P(0,1-W),P(A*(1-W),0),P(A,0),P(A,U),P(A*U,1),P(0,1)},C[1]);M.Layer=2;M.Poly({P(A*W,1),P(A,W),P(A,1)},C[2]);Mid=P(A*.235,.33);R=.215;break;}
    case 4:
    {
        // With a figure the bars move over and leave it a field of its own.
        const double X=A*(With?.46:.36),Y=With?.57:.5,W=With?.10:.13,T=With?.040:.052;Rect(0,0,A,1,C[0]);M.Layer=1;Rect(X-W,0,X+W,1,C[1]);Rect(0,Y-W,A,Y+W,C[1]);M.Layer=2;Rect(X-T,0,X+T,1,C[2]);Rect(0,Y-T,A,Y+T,C[2]);
        Mid=P((X-W)*.5,(Y-W)*.5);R=.19;break;
    }
    case 5:for(int I=0;I<5;++I){Rect(0,I*.2,A,I<4?(I+1)*.2+Tuck:1,C[I%2]);M.Layer=I/2;}M.Layer=3;Rect(0,0,.68,.6,C[2]);Ground=C[2];Mid=P(.34,.3);R=.215;break;
    case 6:Rect(0,0,A,.5+Tuck,C[0]);M.Layer=1;Rect(0,.5,A,1,C[2]);M.Layer=2;M.Poly({P(0,0),P(.78,.5),P(0,1)},C[1]);Ground=C[1];Mid=P(.275,.5);R=.19;break;
    default:
    {
        // The sun comes up over the lower edge. Rays run on to the rim of the cloth.
        Rect(0,0,A,1,C[1]);M.Layer=1;const P O(A*.5,1.);constexpr int Rays=11;
        auto Rim=[&](double T){const P D(FMath::Cos(T),-FMath::Sin(T));const double S=FMath::Min(D.Y<-1.e-6?1./-D.Y:1.e9,FMath::Abs(D.X)>1.e-6?A*.5/FMath::Abs(D.X):1.e9);return O+D*S;};
        for(int I=0;I<Rays;I+=2)
        {
            const double T0=PI*I/Rays,T1=PI*(I+1)/Rays,Corner=FMath::Atan2(1.,A*.5);auto& Q=M.Add(FFlagPiece::Convex,C[0]);Q.Edge.Add(O);Q.Edge.Add(Rim(T0));
            for(double Tc:{Corner,PI-Corner})if(Tc>T0+1.e-4&&Tc<T1-1.e-4)Q.Edge.Add(Rim(Tc));Q.Edge.Add(Rim(T1));
        }
        M.Layer=2;{auto& Q=M.Add(FFlagPiece::Convex,C[2]);const int Seg=Fine?56:20;const double B=With?.56:.44;for(int I=0;I<=Seg;++I){const double T=PI*I/Seg;Q.Edge.Add(O+P(FMath::Cos(T)*B,-FMath::Sin(T)*B));}}
        Ground=C[2];Mid=P(A*.5,.73);R=.20;break;
    }
    }
    if(!With)return;
    // The emblem takes the first of the three colours that can be read on its ground. When all are alike, white or ink.
    uint32 K=0,Best=0;double Most=0;for(int I:{2,1,0}){const double T=Apart(C[I],Ground);if(!K&&T>=1.9)K=C[I];if(T>Most){Most=T;Best=C[I];}}
    if(!K)K=Most>=1.3?Best:Apart(FlagShades[6],Ground)>Apart(FlagShades[10],Ground)?FlagShades[6]:FlagShades[10];
    uint32 D=K;for(int I:{2,1,0})if(C[I]!=K&&C[I]!=Ground&&Apart(C[I],Ground)>=1.25){D=C[I];break;}
    M.Layer=4;M.Mid=Mid;M.R=R;const int From=Out.Num();Emblem(M,Sign,K,D,Ground);
    for(int I=From;I<Out.Num();++I)Out[I].Layer=4+FMath::Min(I-From,12)/3;     // figures overlap themselves
}
// Splits a convex shape at upright lines, so it can follow the folds.
template<class F> void Slice(TConstArrayView<P> Shape,double Step,F&& Put)
{
    if(Step<=0){Put(Shape);return;}
    double Lo=1.e9,Hi=-1.e9;for(const P& Q:Shape){Lo=FMath::Min(Lo,Q.X);Hi=FMath::Max(Hi,Q.X);}
    using FShape=TArray<P,TInlineAllocator<32>>;
    auto Clip=[](const FShape& In,double X,double Sign,FShape& Out){Out.Reset();for(int I=0;I<In.Num();++I){const P& A=In[I],&B=In[(I+1)%In.Num()];const double DA=(A.X-X)*Sign,DB=(B.X-X)*Sign;if(DA>=0)Out.Add(A);if((DA>0&&DB<0)||(DA<0&&DB>0))Out.Add(FMath::Lerp(A,B,DA/(DA-DB)));}};
    const int K0=FMath::FloorToInt32(Lo/Step+1.e-6),K1=FMath::CeilToInt32(Hi/Step-1.e-6);if(K1-K0<=1){Put(Shape);return;}
    FShape All;All.Append(Shape.GetData(),Shape.Num());for(int K=K0;K<K1;++K){FShape A,B;Clip(All,K*Step,1,A);if(A.Num()<3)continue;Clip(A,(K+1)*Step,-1,B);if(B.Num()>=3)Put(TConstArrayView<P>(B));}
}
template<class F> void Parts(const FFlagPiece& Q,TConstArrayView<P> Edge,F&& Put)
{
    const int N=Edge.Num();
    if(Q.Form==FFlagPiece::Convex){Put(Edge);return;}
    if(Q.Form==FFlagPiece::Fan){for(int I=0;I<N;++I){const P T[3]={Q.Core,Edge[I],Edge[(I+1)%N]};Put(TConstArrayView<P>(T,3));}return;}
    for(int I=0;I+1<N/2;++I){const P T[4]={Edge[I],Edge[I+1],Edge[N-2-I],Edge[N-1-I]};if((T[0]-T[3]).IsNearlyZero(1.e-5)){const P S[3]={T[0],T[1],T[2]};Put(TConstArrayView<P>(S,3));}else if((T[1]-T[2]).IsNearlyZero(1.e-5)){const P S[3]={T[0],T[1],T[3]};Put(TConstArrayView<P>(S,3));}else Put(TConstArrayView<P>(T,4));}
}
}
const TArray<FFlagPiece>& FlagPieces(const FTINation& N,double Aspect,int Detail)
{
    static TMap<uint64,TArray<FFlagPiece>> Book;uint64 Key=uint64(FMath::RoundToInt32(Aspect*100))*4+Detail;Key=Key*64+N.Pattern;Key=Key*64+N.Emblem;for(int I=0;I<3;++I)Key=Key*32+(N.Colours.IsValidIndex(I)?N.Colours[I]:31);
    if(const auto* Known=Book.Find(Key))return *Known;
    if(Book.Num()>400)Book.Reset();
    auto& Out=Book.Add(Key);Compose(N,FMath::RoundToInt32(Aspect*100)*.01,Detail,Out);return Out;
}
}

namespace Harbor
{
void DrawFlag(AHarborHUD& UI,double X,double Y,double W,double H,const FTINation& N,double Wave)
{
    using P=FVector2D;auto* Surface=UI.Surface();if(!Surface||W<1||H<1)return;
    const double Aspect=FMath::RoundToInt32(FMath::Clamp(W/H,.5,3.)*100)*.01;const auto& Pieces=Tide::FlagPieces(N,Aspect,H*UI.Sc>70?2:1);Wave=FMath::Clamp(Wave,0.,1.);
    const bool Calm=UI.Captain&&UI.Captain->Subtle;const double T=(UI.Captain?UI.Captain->T:0.)*(Calm?1.1:3.1),Amp=Wave*(Calm?.03:.052);
    auto Phase=[&](const P& Q){return Q.X/Aspect*7.4-T+Q.Y*.7;};
    auto Map=[&](const P& Q){const double U=Q.X/Aspect,Loose=FMath::Pow(FMath::Clamp(U,0.,1.),.75);return P((X+UI.ShiftX+(U-Wave*.018*FMath::Sin(Phase(Q)*2)*Loose)*W)*UI.Sc,(Y+UI.ShiftY+(Q.Y+Loose*Amp*FMath::Sin(Phase(Q))+Wave*.03*U*U)*H)*UI.Sc);};
    auto Paint=[&](const P& Q,uint32 K,double Alpha)
    {
        // Light runs over the folds.
        const double U=Q.X/Aspect,L=Wave*FMath::Cos(Phase(Q)-.5)*(.05+.10*FMath::Clamp(U*2,0.,1.));const uint32 C=L>0?Tide::Clay::Mix(K,0xffffff,L*1.1):Tide::Clay::Mix(K,0x14283c,-L*1.15);
        FLinearColor Out=FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C),255));Out.A=float(Alpha*UI.Opacity);return Out;
    };
    TArray<FCanvasUVTri> List;List.Reserve(1200);
    auto Tri=[&](const P& A,double SA,const P& B,double SB,const P& C,double SC,uint32 K){auto& Q=List.AddDefaulted_GetRef();Q.V0_Pos=Map(A);Q.V1_Pos=Map(B);Q.V2_Pos=Map(C);Q.V0_Color=Paint(A,K,SA);Q.V1_Color=Paint(B,K,SB);Q.V2_Color=Paint(C,K,SC);};
    const double Pixel=1./FMath::Max(1.,H*UI.Sc),Strip=Wave>0?Aspect/18:0;
    for(const auto& Piece:Pieces)
    {
        // Half a pixel inside the outline is full colour, half a pixel outside is nothing.
        const int Count=Piece.Edge.Num();double Area=0;for(int I=0;I<Count;++I)Area+=P::CrossProduct(Piece.Edge[I],Piece.Edge[(I+1)%Count]);const double Way=Area>0?1:-1;
        TArray<P,TInlineAllocator<32>> In,Out;
        for(int I=0;I<Count;++I)
        {
            const P& Q=Piece.Edge[I];P A=Q,B=Q;for(int J=1;J<Count&&(A-Q).SizeSquared()<1.e-10;++J)A=Piece.Edge[(I+Count-J)%Count];for(int J=1;J<Count&&(B-Q).SizeSquared()<1.e-10;++J)B=Piece.Edge[(I+J)%Count];
            const P DA=(Q-A).GetSafeNormal(),DB=(B-Q).GetSafeNormal();P Side=(P(DA.Y,-DA.X)+P(DB.Y,-DB.X))*Way;const double Long=Side.Size();Side=Long>.05?Side/Long:P(DB.Y,-DB.X)*Way;
            const double Miter=FMath::Min(2.,2./FMath::Max(.6,Long));In.Add(Q-Side*Pixel*.5*Miter);Out.Add(Q+Side*Pixel*.5*Miter);
        }
        Tide::Parts(Piece,In,[&](TConstArrayView<P> Shape){Tide::Slice(Shape,Strip,[&](TConstArrayView<P> Bit){for(int I=1;I+1<Bit.Num();++I)Tri(Bit[0],1,Bit[I],1,Bit[I+1],1,Piece.Paint);});});
        for(int I=0;I<Count;++I)
        {
            const int J=(I+1)%Count;if((Piece.Edge[J]-Piece.Edge[I]).SizeSquared()<1.e-10)continue;
            // Cut where the filling is cut, or the folds leave gaps along the rim.
            TArray<double,TInlineAllocator<24>> Stops;Stops.Add(0);const double X0=In[I].X,X1=In[J].X;
            if(Strip>0&&FMath::Abs(X1-X0)>1.e-6){for(int K=FMath::FloorToInt32(FMath::Min(X0,X1)/Strip)+1;K*Strip<FMath::Max(X0,X1)-1.e-6;++K)Stops.Add((K*Strip-X0)/(X1-X0));Stops.Sort();}
            Stops.Add(1);for(int S=0;S+1<Stops.Num();++S){const double T0=Stops[S],T1=Stops[S+1];const P A=FMath::Lerp(In[I],In[J],T0),B=FMath::Lerp(In[I],In[J],T1),C=FMath::Lerp(Out[I],Out[J],T1),D=FMath::Lerp(Out[I],Out[J],T0);Tri(A,1,B,1,C,0,Piece.Paint);Tri(A,1,C,0,D,0,Piece.Paint);}
        }
    }
    if(List.IsEmpty())return;
    FCanvasTriangleItem Item(List,GWhiteTexture);Item.BlendMode=SE_BLEND_Translucent;Surface->DrawItem(Item);
}
}

namespace Tide::Clay::Kit
{
static FTINation Home=DefaultFlag();static uint32 Stamp=1;
bool Hoist(const FTINation& N)
{
    if(N.Colours.Num()!=3||(N.Pattern==Home.Pattern&&N.Emblem==Home.Emblem&&N.Colours==Home.Colours))return false;
    Home.Pattern=N.Pattern;Home.Emblem=N.Emblem;Home.Colours=N.Colours;++Stamp;return true;
}
const FTINation& Flying(){return Home;}
uint32 FlagStamp(){return Stamp;}

void PaintFlag(Batch& M,const FTINation& N,double Aspect,int Strips,TFunctionRef<V(P At,double Off)> At,bool Both,double Step,int Detail)
{
    const double Wide=FMath::RoundToInt32(Aspect*100)*.01,Cut=Strips>1?Wide/Strips:0;
    for(const auto& Piece:FlagPieces(N,Wide,Detail))for(int Side=0;Side<(Both?2:1);++Side)
    {
        const double Off=(Side?-1:1)*(Piece.Layer+.5)*Step;
        Parts(Piece,Piece.Edge,[&](TConstArrayView<P> Shape){Slice(Shape,Cut,[&](TConstArrayView<P> Bit)
        {
            const int Count=Bit.Num(),I0=M.Pos.Num();P Flat=P::ZeroVector;for(const P& Q:Bit)Flat+=Q/Count;
            // Which way round: seen from the side it is painted on.
            const P Uv0(Flat.X/Wide,Flat.Y);const V Out=(At(Uv0,Off)-At(Uv0,Off-(Side?-1:1)*Step)).GetSafeNormal();
            V Turned=V::ZeroVector;TArray<V,TInlineAllocator<32>> Q3;for(const P& Q:Bit)Q3.Add(At(P(Q.X/Wide,Q.Y),Off));for(int I=1;I+1<Count;++I)Turned+=V::CrossProduct(Q3[I]-Q3[0],Q3[I+1]-Q3[0]);
            if(Turned.SizeSquared()<1.e-8)return;
            for(int I=0;I<Count;++I)
            {
                const P Uv(Bit[I].X/Wide,Bit[I].Y);const V Du=At(P(Uv.X+.01,Uv.Y),0)-At(P(Uv.X-.01,Uv.Y),0),Dv=At(P(Uv.X,Uv.Y+.01),0)-At(P(Uv.X,Uv.Y-.01),0);V Nn=V::CrossProduct(Du,Dv).GetSafeNormal();if(V::DotProduct(Nn,Out)<0)Nn=-Nn;
                M.Vertex(Q3[I],Nn,Side?Shade(Piece.Paint,.94):Piece.Paint,Uv);
            }
            const bool Flip=V::DotProduct(Turned,Out)<0;for(int I=1;I+1<Count;++I)if(Flip)M.TriangleIndex(I0,I0+I+1,I0+I);else M.TriangleIndex(I0,I0+I,I0+I+1);
        });});
    }
}
void Banner(Batch& M,V Top,double Wide,double High,const FTINation& N,double Time)
{
    const FSkin Cloth0(M,ESurf::Cloth);const V Spot=M.Frame.TransformPosition(Top);const bool Still=Time<0;
    const double T=(Still?0.:Time*4.1)+Spot.X*.004+Spot.Y*.0031,Gust=Still?.8:.82+.18*FMath::Sin(Time*.61+Spot.X*.002),Amp=Wide*.085*Gust;
    auto At=[&](P Q,double Off)
    {
        const double U=FMath::Clamp(Q.X,-.02,1.02),Loose=FMath::Pow(FMath::Max(0.,U),.7);auto Side=[&](double X){return Amp*FMath::Pow(FMath::Max(0.,X),.7)*(FMath::Sin(X*7.2-T+Q.Y*.8)+.28*FMath::Sin(X*13.-T*1.7+Q.Y*2.1));};
        const double S=Side(U),Slope0=(Side(U+.02)-Side(FMath::Max(0.,U-.02)))/(Wide*(U+.02-FMath::Max(0.,U-.02)));const V Nn=V(-1,Slope0,0).GetSafeNormal();
        return Top+V(S,U*Wide*.965,-Q.Y*High-High*.10*U*U-Loose*High*.022*FMath::Sin(U*7.2-T))+Nn*Off;
    };
    const int From=M.Pos.Num();PaintFlag(M,N,Wide/High,FMath::Clamp(int(Wide/12),5,14),At,true,FMath::Clamp(High*.0045,.22,.8),Wide>120?1:0);
    // Baked cloth is moved by the wind of the material, more at the fly than at the pole.
    if(Still)for(int I=From;I<M.Pos.Num();++I){const double U=(M.Frame.InverseTransformPosition(M.Pos[I]).Y-Top.Y)/Wide;M.UV[I].Y=FMath::Clamp(.06+U*.8,0.,.9);}
}
void FlagPlate(Batch& M,const FFace& F,double A,double Z,double Wide,double High,double D,const FTINation& N,bool Mirror)
{
    // A runs from right to left for whoever stands in front, so the hoist is on the left of the picture unless it is mirrored.
    PaintFlag(M,N,Wide/High,1,[&](P Q,double Off){return F.At(A+(Mirror?Q.X-.5:.5-Q.X)*Wide,Z+(.5-Q.Y)*High,D+Off);});
}
V FlagMast(Batch& M,V At,double High,double Thick)
{
    const FSkin Metal0(M,ESurf::Plastic);const double T=Thick;Lathe(M,At,{{13*T,0,White},{12*T,6*T,White},{3*T,8*T,White},{2.4*T,High,White},{0,High+1,White}},T>1.3?12:8);Ball(M,At+V(0,0,High+4*T),V(5*T),Yellow,8,5);
    return At+V(0,0,High-4*T);
}
double Lee(const FSite& S,V At,double Wide)
{
    // The usual camera looks along world +X, so cloth along world Y is seen in full.
    const double Lot=S.Root.Rotator().Yaw;
    for(double World:{90.,-90.})
    {
        const V Dir=FRotator(0,World-Lot-90.,0).RotateVector(V::RightVector),Tip=At+Dir*(Wide+6);if(FMath::Abs(Tip.X)<S.HX-3&&FMath::Abs(Tip.Y)<S.HY-3)return FRotator::NormalizeAxis(World-Lot-90.);
    }
    for(double Local:{0.,180.,90.,-90.}){const V Tip=At+FRotator(0,Local,0).RotateVector(V::RightVector)*(Wide+6);if(FMath::Abs(Tip.X)<S.HX-3&&FMath::Abs(Tip.Y)<S.HY-3)return Local;}
    return 0;
}
static V ClothAt(V At,double High,double Yaw,double Thick){return At+V(0,0,High-4*Thick)+FRotator(0,Yaw,0).RotateVector(V(0,2.2*Thick,0));}
static double Thickness(double High){return FMath::Clamp(High/280.,.8,2.4);}
void Fly(FSite& S,V At,double High,double Wide,const FTINation& N)
{
    const double T=Thickness(High),Yaw=Lee(S,At,Wide);FlagMast(S.M,At,High,T);const FSpot Spot(S.M,ClothAt(At,High,Yaw,T),Yaw);Banner(S.M,V::ZeroVector,Wide,Wide/1.5,N,-1);
}
void FlyMoving(FSite& S,V At,double High,double Wide,const FTINation& N,double Time)
{
    const double Yaw=Lee(S,At,Wide);const FSpot Spot(S.M,ClothAt(At,High,Yaw,Thickness(High)),Yaw);Banner(S.M,V::ZeroVector,Wide,Wide/1.5,N,FMath::Max(0.,Time));
}
}

#if TIDE_TOOLS
// Every pattern, emblem and foreign flag on one sheet: Tide.FlagSheet 1, 2 or 3, 0 takes it away.
namespace
{
int Sheet=0;FDelegateHandle Drawn;
FTINation Mixed(int Pattern,int Emblem,int Set){static const int Sets[][3]={{0,6,5},{2,5,3},{7,6,4},{8,9,6},{1,11,6},{3,6,10},{4,10,5},{6,1,3}};FTINation N;N.Pattern=Pattern;N.Emblem=Emblem;const auto& C=Sets[Set%8];N.Colours={C[0],C[1],C[2]};return N;}
void DrawSheet(AHUD* Hud,UCanvas*)
{
    auto* UI=Cast<AHarborHUD>(Hud);if(!UI||!UI->Surface()||!Sheet)return;UI->Opacity=1;UI->ShiftX=UI->ShiftY=0;UI->Rect(0,0,UI->W,UI->H,0xe9eef0);
    if(Sheet==1)
    {
        Harbor::DrawFlag(*UI,60,50,600,400,Tide::DefaultFlag(),0);Harbor::DrawFlag(*UI,720,60,540,360,Tide::DefaultFlag(),1);
        for(int I=0;I<5;++I)Harbor::DrawFlag(*UI,60+I*300,510,240,160,Tide::ForeignFlag(I),0);
        double X=60;for(int Size:{20,30,40,60,90,120}){Harbor::DrawFlag(*UI,X,740,Size,Size/1.5,Tide::DefaultFlag(),0);Harbor::DrawFlag(*UI,X+Size+8,740,Size,Size/1.5,Tide::ForeignFlag(3),1);X+=Size*2+40;}
        for(int I=0;I<5;++I)Harbor::DrawFlag(*UI,1300,60+I*70,84,56,Tide::ForeignFlag(I),1);
    }
    else if(Sheet==2)for(int I=0;I<Tide::FlagPatterns;++I)for(int J=0;J<6;++J)Harbor::DrawFlag(*UI,40+J*258,20+I*109,144,96,Mixed(I,J==0?0:1+(I*3+J*2)%10,J+I),J==5?1:0);
    else if(Sheet==3)for(int J=1;J<Tide::FlagEmblems;++J)for(int S=0;S<2;++S)Harbor::DrawFlag(*UI,30+(J-1)%5*312,20+(J-1)/5*430+S*208,288,192,Mixed(S?2:0,J,S?J:J*3+2),0);
}
FAutoConsoleCommandWithWorldAndArgs GNation(TEXT("Tide.Nation"),TEXT("Tide.Nation <pattern> <emblem> <colour> <colour> <colour>: another flag for the running country."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* World)
{
    if(A.Num()==5)for(TActorIterator<AIslandCaptain> It(World);It;++It){auto N=[&](int I,int Most){return FMath::Clamp(FCString::Atoi(*A[I]),0,Most-1);};auto& Q=It->Game.S.Nation;Q.Pattern=N(0,Tide::FlagPatterns);Q.Emblem=N(1,Tide::FlagEmblems);Q.Colours={N(2,Tide::FlagColours),N(3,Tide::FlagColours),N(4,Tide::FlagColours)};}
}));
FAutoConsoleCommand GFlagSheet(TEXT("Tide.FlagSheet"),TEXT("Tide.FlagSheet <1|2|3>: flags over the whole screen, for judging them. 0 takes them away."),FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
    Sheet=A.Num()?FCString::Atoi(*A[0]):1;if(!Drawn.IsValid())Drawn=AHUD::OnHUDPostRender.AddStatic(&DrawSheet);
}));
}
#endif
