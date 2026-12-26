#include "IslandFairArt.h"

namespace Tide::Clay::Fair
{
// ---------------------------------------------------------------- lettering
namespace
{
struct FSign {double Wide=1000;TArray<P> Points;TArray<TArray<int32>> Rings;TArray<int32> Faces;};
const FSign* SignOf(TCHAR What)
{
    struct FRow {int Code;int Wide;const char* Rings;const char* Faces;};
    static const FRow Rows[]={
#include "IslandLetters.inl"
    };
    static TMap<int,FSign> Known;if(const auto* Found=Known.Find(int(What)))return Found;
    for(const auto& Row:Rows)if(Row.Code==int(What))
    {
        FSign S;S.Wide=Row.Wide;double Value[2]={0,0};int At=0;bool Minus=false,Digit=false;TArray<int32> Ring;
        for(const char* C0=Row.Rings;;++C0)
        {
            if(*C0>='0'&&*C0<='9'){Value[At]=Value[At]*10+(*C0-'0');Digit=true;continue;}
            if(*C0=='-'){Minus=true;continue;}
            if(Digit){if(Minus)Value[At]=-Value[At];if(*C0==',')At=1;else{Ring.Add(S.Points.Add(P(Value[0],Value[1])));At=0;Value[0]=0;}Value[At]=0;Digit=false;Minus=false;}
            if(*C0==';'||!*C0){S.Rings.Add(Ring);Ring.Reset();if(!*C0)break;}
        }
        int Now=0;Digit=false;for(const char* C0=Row.Faces;;++C0){if(*C0>='0'&&*C0<='9'){Now=Now*10+(*C0-'0');Digit=true;continue;}if(Digit)S.Faces.Add(Now);Now=0;Digit=false;if(!*C0)break;}
        return &Known.Add(int(What),MoveTemp(S));
    }
    return nullptr;
}
constexpr double Sink=62;                         // how far characters reach below their base line
void Flat(Batch& M,V At,const FSign& S,double K,double X,bool Turned,C Tint)
{
    const int A=M.Pos.Num();for(const P& Q:S.Points)M.Vertex(At+V(X,(Q.X-S.Wide*.5)*K,(Q.Y+Sink)*K),V(Turned?1:-1,0,0),Tint);
    for(int I=0;I+2<S.Faces.Num();I+=3)if(Turned)M.TriangleIndex(A+S.Faces[I],A+S.Faces[I+1],A+S.Faces[I+2]);else M.TriangleIndex(A+S.Faces[I],A+S.Faces[I+2],A+S.Faces[I+1]);
}
}
double TextWide(const TCHAR* Text,double Size){double W=0;for(;*Text;++Text)if(const auto* S=SignOf(*Text))W+=S->Wide;else W+=320;return W*Size/1000.;}
void Letters(Batch& M,V At,const TCHAR* Text,double Size,double Deep,C Face0,C Side0)
{
    const double K=Size/1000.;double Y=-TextWide(Text,Size)*.5;
    for(;*Text;++Text)
    {
        const auto* S=SignOf(*Text);if(!S){Y+=320*K;continue;}
        const V Mid=At+V(0,Y+S->Wide*.5*K,0);Y+=S->Wide*K;
        {const FSkin Shine(M,ESurf::Glow);Flat(M,Mid,*S,K,-Deep*.5,false,Face0);}
        const FSkin Shell(M,ESurf::Plastic);Flat(M,Mid,*S,K,Deep*.5,true,Shade(Side0,.9));
        for(const auto& Ring:S->Rings)for(int I=0;I<Ring.Num();++I)
        {
            const P A=S->Points[Ring[I]],B=S->Points[Ring[(I+1)%Ring.Num()]],D=B-A;const V N=V(0,D.Y,-D.X).GetSafeNormal();
            const V Q0=Mid+V(0,(A.X-S->Wide*.5)*K,(A.Y+Sink)*K),Q1=Mid+V(0,(B.X-S->Wide*.5)*K,(B.Y+Sink)*K),X(Deep*.5,0,0);const int J=M.Pos.Num();
            M.Vertex(Q0-X,N,Side0);M.Vertex(Q1-X,N,Side0);M.Vertex(Q1+X,N,Side0);M.Vertex(Q0+X,N,Side0);M.TriangleIndex(J,J+1,J+2);M.TriangleIndex(J,J+2,J+3);
        }
    }
}
void Print(Batch& M,V At,const TCHAR* Text,double Size,C K,ESurf Surf)
{
    const FSkin Skin(M,Surf,M.Sway);const double Q=Size/1000.;double Y=-TextWide(Text,Size)*.5;
    for(;*Text;++Text){const auto* S=SignOf(*Text);if(!S){Y+=320*Q;continue;}Flat(M,At+V(0,Y+S->Wide*.5*Q,0),*S,Q,0,false,K);Y+=S->Wide*Q;}
}
void PrintDown(Batch& M,V Top,const TCHAR* Text,double Size,C K,ESurf Surf)
{
    const FSkin Skin(M,Surf,M.Sway);double Z=0;for(;*Text;++Text)if(const auto* S=SignOf(*Text)){Z-=Size;Flat(M,Top+V(0,0,Z),*S,Size/1000.,0,false,K);Z-=Size*.06;}
}

// ---------------------------------------------------------------- cloth and light

static void Foot(Batch& M,double R,C K){Lathe(M,V::ZeroVector,{{0,0,K},{R,0,K},{R*.94,R*.3,Shade(K,1.06)},{R*.3,R*.42,K},{0,R*.42,K}},10);}
void Feather(Batch& M,V At,double Yaw,double High,C K,C K2,const TCHAR* Text)
{
    const FSpot Spot(M,At,Yaw);auto Bend=[&](double T){return V(0,FMath::Pow(FMath::Max(0.,(T-.70)/.30),2.2)*46.,High*(T<.70?T:T-.055*FMath::Pow((T-.70)/.30,2.)));};
    {const FSkin Shell(M,ESurf::Plastic);Foot(M,24,Ink);TArray<V> Line;for(double T:{.03,.4,.70,.80,.88,.95,1.})Line.Add(Bend(T));Pipe(M,Line,2.4,White,5,1.2);}
    // Cloth on both sides: straight along the pole, round at the top, cut at a slant below. The colours meet in a clean line.
    const double Old=M.Sway;const ESurf Was=M.Surf;M.Surf=ESurf::Cloth;
    auto Edge=[&](double T){const V Q=Bend(T);return FMath::Max(1.,(54.-Q.Y)*FMath::Pow(FMath::Clamp((1.-T)*7.5,0.,1.),.55));};
    auto Part=[&](double T0,double T1,double Slant0,double Slant1,C Tint,int Rows)
    {
        for(int Side=0;Side<2;++Side)
        {
            const int A=M.Pos.Num();
            for(int I=0;I<=Rows;++I){const double S=double(I)/Rows,T=FMath::Lerp(T0,T1,S),Slant=FMath::Lerp(Slant0,Slant1,S);const V Q=Bend(T);const double Wide=Edge(T);for(int J=0;J<3;++J){const double U=J*.5;M.Sway=.05+J*.16;M.Vertex(Q+V(Side?.35:-.35,2+Wide*U,Slant*U),V(Side?1:-1,0,0),Shade(Tint,.95+.08*S));}}
            for(int I=0;I<Rows;++I)for(int J=0;J<2;++J){const int Q=A+I*3+J;if(Side){M.TriangleIndex(Q,Q+1,Q+4);M.TriangleIndex(Q,Q+4,Q+3);}else{M.TriangleIndex(Q,Q+4,Q+1);M.TriangleIndex(Q,Q+3,Q+4);}}
        }
    };
    Part(.20,.40,34,46,K2,2);Part(.40,.435,46,46,White,1);Part(.435,.985,46,0,K,7);
    if(Text){M.Sway=.2;PrintDown(M,V(-1.7,31,High*.90),Text,40,White,ESurf::Cloth);}
    M.Sway=Old;M.Surf=Was;
}
void Pennants(Batch& M,V A,V B,double Drop,int Count,int Seed)
{
    Cord(M,A,B,Drop,1.1,White,8);const FSkin Cloth0(M,ESurf::Cloth);const V Way=(B-A).GetSafeNormal2D(),N=V::CrossProduct(V::UpVector,Way);
    for(int I=0;I<Count;++I)
    {
        const double T=(I+.5)/Count;const V Q=FMath::Lerp(A,B,T)-V(0,0,Drop*4*T*(1-T));const C K=Party[(I+Seed)%6];
        for(int S=0;S<2;++S){const int J=M.Pos.Num();const V Out=S?N:-N;M.Sway=.04;M.Vertex(Q-Way*13,Out,K);M.Vertex(Q+Way*13,Out,K);M.Sway=.42;M.Vertex(Q-V(0,0,32),Out,Shade(K,.9));if(S)M.TriangleIndex(J,J+1,J+2);else M.TriangleIndex(J,J+2,J+1);}
    }
}
void Bulbs(Batch& M,V A,V B,double Drop,int Count,C K)
{
    {const FSkin Wire(M,ESurf::Plastic);Cord(M,A,B,Drop,1.2,Ink,8);}
    const FSkin Shine(M,ESurf::Glow);for(int I=0;I<Count;++I){const double T=(I+.5)/Count;M.Oval(FMath::Lerp(A,B,T)-V(0,0,Drop*4*T*(1-T)+8),V(5.6,5.6,7),K,6,4);}
}
void Pole(Batch& M,V At,double High,C K)
{
    const FSpot Spot(M,At);const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{0,0,Concrete},{23,0,Concrete},{21,11,Concrete},{4,12,K},{3.2,High,K},{0,High+2,K}},8);Ball(M,V(0,0,High+4),V(6),Yellow,6,4);
}
void Banner(Batch& M,V At,double Yaw,double Wide,double High,double Up,C K,C Rim,const TCHAR* Text,C Ink0)
{
    const FSpot Spot(M,At,Yaw);const double W=Wide*.5;
    {const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.}){Rod(M,V(0,S*(W+5),0),V(0,S*(W+5),Up+High+8),3.4,Alu,6);Rod(M,V(-34,S*(W+5),1),V(34,S*(W+5),1),3,Steel,4);Rod(M,V(30,S*(W+5),2),V(0,S*(W+5),FMath::Max(40.,Up)),2,Steel,4);}for(double Z:{Up,Up+High})Rod(M,V(0,-W-5,Z),V(0,W+5,Z),2.6,Alu,5);}
    {const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(0,0,Up+High*.5),{3,Wide,High-6},K,FRotator::ZeroRotator,.6);}
    const FSkin Cloth0(M,ESurf::Cloth);const FFace F{V(-1.7,W,0),V(0,-1,0),V(-1,0,0)};PlateOn(M,F,5,Wide-5,Up+8,Up+13,.4,Rim);PlateOn(M,F,5,Wide-5,Up+High-13,Up+High-8,.4,Rim);
    const double Size=FMath::Min(High*.62,Wide*.86/FMath::Max(1.,TextWide(Text,1.)));Print(M,V(-2.6,0,Up+High*.5-Size*.44),Text,Size,Ink0,ESurf::Cloth);
}
void PostFlags(Batch& M,double High,C K,C K2)
{
    for(double S:{-1.,1.})
    {
        {const FSkin Metal0(M,ESurf::Metal);for(double Z:{High,High-104})Rod(M,V(0,S*3,Z),V(0,S*47,Z),1.4,Alu,4);}
        const FSkin Cloth0(M,ESurf::Cloth);const V T0(0,S*7,High-2),T1(0,S*45,High-2),Down(0,0,-100);
        if(S>0)Flap(M,T0,T1,T1+Down,T0+Down,K,.02,.10);else Flap(M,T1,T0,T0+Down,T1+Down,K,.02,.10);
        for(double E:{-1.,1.}){const V Out(E*1.2,0,0);const V A=FMath::Lerp(T0,T1,.0)+V(0,0,-70)+Out,B=FMath::Lerp(T0,T1,1.)+V(0,0,-58)+Out,D=B+V(0,0,-14),Q=A+V(0,0,-14);M.Sway=.08;const bool Way=(E*S)<0;if(Way)M.Quad(Q,D,B,A,K2);else M.Quad(D,Q,A,B,K2);}
    }
}

// ---------------------------------------------------------------- barriers and arches

void Barrier(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);const FSkin Metal0(M,ESurf::Metal);constexpr double W=102,H=106;constexpr C K=0xd3dbdf;
    for(double S:{-1.,1.}){Rod(M,V(0,S*W,2),V(0,S*W,H-8),2.6,K,5);Soft(M,V(0,S*(W-22),2),{54,5,4},K,FRotator::ZeroRotator,1.4);}
    for(double Z:{16.,H})Rod(M,V(0,-W+(Z>50?8:0),Z),V(0,W-(Z>50?8:0),Z),2.6,K,5);for(double S:{-1.,1.})Rod(M,V(0,S*W,H-8),V(0,S*(W-8),H),2.6,K,4);
    for(int I=0;I<11;++I){const double Y=(I-5)*17.5;Rod(M,V(0,Y,16),V(0,Y,H),1.1,Shade(K,.95),3);}
}
void Gate(Batch& M,V At,double Yaw,double Wide,double High,const TCHAR* Text,C K,C K2,bool Both)
{
    const FSpot Spot(M,At,Yaw);const double W=Wide*.5;
    for(double S:{-1.,1.}){Truss(M,V(0,S*W,0),V(0,S*W,High),30);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,S*W,5),{84,84,10},Ink,FRotator::ZeroRotator,3);}
    Truss(M,V(0,-W,High-15),V(0,W,High-15),30);
    // Printed cloth on the legs, solid letters on top.
    {const FSkin Cloth0(M,ESurf::Cloth);for(double S:{-1.,1.}){Soft(M,V(0,S*W,High*.45),{37,37,High*.62},S<0?K:K2,FRotator::ZeroRotator,3);for(int I=0;I<4;++I)Soft(M,V(0,S*W,High*(.20+I*.14)),{38,38,9},S<0?K2:K,FRotator::ZeroRotator,3);}}
    const double Size=FMath::Min(150.,(Wide-20)/FMath::Max(1.,TextWide(Text,1.)));Letters(M,V(-10,0,High+3),Text,Size,20,White,K);if(Both){const FSpot Back0(M,V(14,0,High+3),180);Letters(M,V::ZeroVector,Text,Size,12,White,K2);}
    const FSkin Shine(M,ESurf::Glow);for(double X:{-17.,17.})Soft(M,V(X,0,High-15),{3,Wide-40,5},Yellow,FRotator::ZeroRotator,1);
}
void Balloons(Batch& M,V At,double Size,int Count,int Seed)
{
    const FSpot Spot(M,At,0,Size);const double Old=M.Sway;
    for(int I=0;I<Count;++I)
    {
        const double A=I*2.4+Seed,R=I?26+8*(I%2):0,Z=190+(I%3)*26+(I?0:34);const V Top(FMath::Cos(A)*R,FMath::Sin(A)*R,Z);const C K=Party[(I+Seed)%6];M.Sway=0;Rod(M,V(0,0,6),Top-V(0,0,20),.5,White,3);
        const FSkin Skin0(M,ESurf::Plastic,.25);M.Oval(Top,V(17,17,21),K,8,6);
    }
    M.Sway=Old;const FSkin Shell(M,ESurf::Plastic);Foot(M,14,Teal);
}

// ---------------------------------------------------------------- trade
const TCHAR* StallNames[Stalls]={TEXT("烤串"),TEXT("奶茶"),TEXT("扎啤"),TEXT("鱿鱼"),TEXT("冰粉"),TEXT("周边"),TEXT("炒饭")};
void Marquee(Batch& M,V At,double Yaw,V S,C K,C K2)
{
    const FSpot Spot(M,At,Yaw);const double X=S.X*.5,Y=S.Y*.5,H=S.Z,Up=S.X*.26;
    {const FSkin Metal0(M,ESurf::Plastic);for(double A:{-1.,1.})for(double B:{-1.,1.}){Rod(M,V(A*(X-4),B*(Y-4),-12),V(A*(X-4),B*(Y-4),H),2.6,White,5);Soft(M,V(A*(X-4),B*(Y-4),2),{13,13,4},White,FRotator::ZeroRotator,1);}}
    // Striped roof with a hanging edge, a paler inside.
    const FSkin Cloth0(M,ESurf::Cloth,.02);const V Peak(0,0,H+Up);const V Rim[4]={V(-X-9,-Y-9,H),V(X+9,-Y-9,H),V(X+9,Y+9,H),V(-X-9,Y+9,H)};
    for(int I=0;I<4;++I)
    {
        const V A=Rim[I],B=Rim[(I+1)%4];const int N=FMath::Max(3,int(V::Dist(A,B)/52)|1);const V Low(0,0,24),Out=V::CrossProduct(B-A,V::UpVector).GetSafeNormal();
        for(int J=0;J<N;++J)
        {
            const V P0=FMath::Lerp(A,B,double(J)/N),P1=FMath::Lerp(A,B,double(J+1)/N);const C T=J%2?K2:K;
            M.Gradient(P0,P1,Peak,Shade(T,.98),Shade(T,.98),Shade(T,1.05));M.Gradient(P1-V(0,0,1.5),P0-V(0,0,1.5),Peak-V(0,0,1.5),Shade(T,.74),Shade(T,.74),Shade(T,.8));
            M.Quad(P0-Low,P1-Low,P1,P0,Shade(T,.95));M.Quad(P1-Low-Out,P0-Low-Out,P0-Out,P1-Out,Shade(T,.8));
        }
    }
    if(!M.Furled)return;
    // Wind: walls all round, laced to the legs, a sandbag on every foot and a line from every corner.
    for(int I=0;I<4;++I)
    {
        const V A=Rim[I]*V(.97,.97,1),B=Rim[(I+1)%4]*V(.97,.97,1),Out=V::CrossProduct(B-A,V::UpVector).GetSafeNormal();const int N=FMath::Max(3,int(V::Dist(A,B)/62)|1);
        for(int J=0;J<N;++J)
        {
            const V P0=FMath::Lerp(A,B,double(J)/N),P1=FMath::Lerp(A,B,double(J+1)/N),Mid=(P0+P1)*.5+Out*3.5;const V Low(0,0,H+8);const C T=Shade(K2,J%2?.97:.93);
            Face(M,P0-Low,Mid-Low,Mid,P0,Shade(T,.86),T,T,Shade(T,.86));Face(M,Mid-Low,P1-Low,P1,Mid,T,Shade(T,.86),Shade(T,.86),T);
        }
        const FSkin Line(M,ESurf::Plastic);const V Foot=Rim[I]*V(1.,1.,0)+Rim[I].GetSafeNormal2D()*58;Rod(M,Rim[I],Foot,1.1,0xf4f6f6,3);Rod(M,Foot-V(0,0,6),Foot+V(0,0,9),2.2,Coral,4);
        Soft(M,Rim[I]*V(.95,.95,0)+V(0,0,13),{34,22,13},0xc9ab77,FRotator(0,I*90.+38,0),5);
    }
}
void Stall(Batch& M,V At,double Yaw,int What,int Seed)
{
    const FSpot Spot(M,At,Yaw);static constexpr C Coat[Stalls]={0xe8443a,0xff8fb8,0xf4a51f,0x3d8bff,0x12b5a6,0x8b6fe0,0xf08a2c};const C K=Coat[What%Stalls];constexpr double H=212;
    Marquee(M,V::ZeroVector,0,V(220,300,H),K,White);
    // Counter with a printed front, a name above it, a lamp under the roof.
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-92,-138,-14),V(-42,138,84),5,2,White,White,2);RoundBox(M,V(-100,-144,84),V(-34,144,90),6,2,Shade(Decking,1.02),Decking,2);Soft(M,V(-93.2,0,40),{2,262,62},K,FRotator::ZeroRotator,.8);}
    {const FFace F{V(-94.6,131,0),V(0,-1,0),V(-1,0,0)};static constexpr int Icons[Stalls]={5,1,18,3,13,17,5};for(int I=0;I<3;++I)SignIcon(M,F,40+I*91,41,.4,44,Icons[What%Stalls],White);}
    for(int E=0;E<2;++E){const FSpot Name(M,V::ZeroVector,E*180.);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-122,0,H+22),{7,206,64},E?K:Ink,FRotator::ZeroRotator,2);}Print(M,V(-126.2,0,H-4),StallNames[What%Stalls],54,E?White:C(0xfff4d2),ESurf::Glow);}
    {const FSkin Shine(M,ESurf::Glow);Soft(M,V(-20,0,H-6),{8,180,5},0xfff0cf,FRotator::ZeroRotator,1.4);}
    const V Top(-64,0,90);
    switch(What)
    {
    case SellSkewers:Grill(M,V(-132,30,0),0,150,Seed);GasBottle(M,V(60,110,0));{const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<3;++I)Soft(M,Top+V(0,-90+I*70,7),{36,52,12},I%2?0xb5472c:0x8d3a26,FRotator::ZeroRotator,3);}break;
    case SellTea:
        for(int I=0;I<9;++I){const FSkin Shell(M,ESurf::Plastic);const C Drink=I%3==0?0xd9a066:I%3==1?0xffb3c7:0x9ad27a;Lathe(M,Top+V((I%3-1)*13,-96+I/3*15,0),{{4.4,0,Drink},{6,14,Drink},{6.4,14.5,White},{0,17,White}},8);}
        for(int I=0;I<3;++I){const FSkin Shell(M,ESurf::Plastic);constexpr C Juice[]={0xffb02e,0xff7a5c,0x8ccf5a};RoundBox(M,Top+V(-14,-10+I*42,0),Top+V(14,20+I*42,46),5,2,Juice[I],White,2);}break;
    case SellBeer:
        {const FSkin Metal0(M,ESurf::Metal);RoundBox(M,Top+V(-9,-64,0),Top+V(9,64,44),6,3,Alu,0xe5ecef,2);for(int I=0;I<4;++I){Rod(M,Top+V(-9,-45+I*30,32),Top+V(-22,-45+I*30,28),2.2,Alu,5);Soft(M,Top+V(-14,-45+I*30,46),{5,7,22},Party[I],FRotator(-10,0,0),2);}}
        for(int I=0;I<5;++I){const FSkin Shine(M,ESurf::Glow);Lathe(M,Top+V(6,78+I*11,0),{{4.6,0,0xf6b02c},{5,13,0xf6b02c},{5.2,13.5,0xfffaf0},{4.4,18,0xfffaf0},{0,19,0xfffaf0}},8);}KegHeap(M,V(52,-84,0),0,3);break;
    case SellSquid:
        {const FSkin Metal0(M,ESurf::Metal);RoundBox(M,Top+V(-26,-82,0),Top+V(26,40,16),3,1.5,Steel,0x3a4147,2);}{const FSkin Food(M,ESurf::Skin);for(int I=0;I<7;++I)Soft(M,Top+V((I%2-.5)*18,-70+I*15,19),{17,10,5},I%3?0xe0785a:0xf0a58c,FRotator(0,I*31,0),2.4);}
        {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I)Lathe(M,Top+V(10,62+I*13,0),{{3.6,0,C(I%2?0xc33a2c:0xf4d24a)},{3.6,17,C(I%2?0xc33a2c:0xf4d24a)},{1.4,22,White},{0,23,White}},6);}break;
    case SellIce:
        {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I)RoundBox(M,Top+V(-20,-104+I*40,0),Top+V(18,-72+I*40,15),4,2,White,Party[(I+1)%6],2);}for(int I=0;I<4;++I){const FSkin Food(M,ESurf::Plastic);const V Q=Top+V(-4,66+I*18,0);Lathe(M,Q,{{4,0,White},{8,8,White},{8,9,0xdff3f7}},8);M.Oval(Q+V(0,0,10),V(7,7,6),Party[(I*2+4)%6],7,4);}break;
    case SellRice:
        // A burner with a wok, rice in boxes.
        {const FSkin Metal0(M,ESurf::Metal);RoundBox(M,Top+V(-26,-60,0),Top+V(24,10,12),4,2,Steel,0x3a4147,2);Lathe(M,Top+V(-2,-26,12),{{9,0,0x33393f},{20,5,0x33393f},{29,14,0x454c53},{27,14,0x2b3036},{0,5,0x2b3036}},14);}{const FSkin Food(M,ESurf::Skin);for(int I=0;I<12;++I){const double A=I*2.4,R0=5+I*1.3;M.Oval(Top+V(-2+R0*FMath::Cos(A),-26+R0*FMath::Sin(A),22),V(4.6,4.6,3),I%4==0?0xe06a3a:I%4==1?0x7fb04a:0xf6dc9a,6,3);}}
        for(int I=0;I<6;++I){const FSkin Shell(M,ESurf::Plastic);const V Q=Top+V((I%2-.5)*22,44+I/2*24,0);RoundBox(M,Q+V(-9,-10,0),Q+V(9,10,9),3,1.5,White,0xf6dc9a,2);}GasBottle(M,V(60,110,0));break;
    default:
        for(int I=0;I<4;++I)Garment(M,V(-46,-105+I*70,196),0,Party[I],180);{const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<3;++I)Soft(M,Top+V(0,-92+I*48,6),{34,38,12},Party[I+2],FRotator::ZeroRotator,3);}{const FSkin Shine(M,ESurf::Glow);for(int I=0;I<9;++I)Rod(M,Top+V((I%3-1)*7,74+I*5,0),Top+V((I%3-1)*10,74+I*6,30),1.5,Party[I%6],4);}break;
    }
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(66,-120,-6),V(100,-40,58),4,2,0x2f6fb0,White,2);RoundBox(M,V(66,20,-6),V(98,72,40),4,2,Coral,White,2);}   // cool boxes at the back
}
void KegHeap(Batch& M,V At,double Yaw,int Count)
{
    const FSpot Spot(M,At,Yaw);const FSkin Metal0(M,ESurf::Metal);
    for(int I=0;I<Count;++I){const bool Up=I>=(Count+1)/2+(Count>3);const int J=Up?I-((Count+1)/2+(Count>3)):I;const V Q((J%2)*37,(J/2)*37+(Up?18:0)+(J%2)*6,Up?47:0);Lathe(M,Q,{{0,0,Alu},{15,0,Alu},{17.5,4,0xdfe6e9},{17.5,20,0xdfe6e9},{18.6,22,Party[I%2?3:1]},{18.6,26,Party[I%2?3:1]},{17.5,28,0xdfe6e9},{17.5,42,0xdfe6e9},{15,46,Alu},{12,46,Steel},{12,41,Steel},{0,41,Steel}},12);}
}
void BeerTruck(Batch& M,V At,double Yaw,bool Kegs)
{
    // A van with its side flipped up: counter, taps, a mug on the roof.
    const FSpot Spot(M,At,Yaw);constexpr C Body=0xf4a51f,Trim=0xfff6e2;constexpr double L=180,X=74,Low=26,H=214;
    for(double Y:{-112.,96.})for(double S:{-1.,1.})Wheel(M,V(S*(X-10),Y,24),24,16);{const FSkin Under(M,ESurf::Plastic);Soft(M,V(0,-4,28),{130,330,18},Ink,FRotator::ZeroRotator,5);}
    {
        // Shell around an open middle, so that somebody can stand inside.
        const FSkin Paint0(M,ESurf::Plastic);RoundBox(M,V(-X,-L,Low),V(X,-L+34,H),16,7,Body,Trim,3);RoundBox(M,V(-X,L-96,Low),V(X,L,H-16),22,9,Body,Shade(Body,1.05),3);
        Soft(M,V(0,-31,Low+34),{2*X-2,230,68},Body,FRotator::ZeroRotator,3);Soft(M,V(X-4,-31,(Low+H)*.5+20),{8,232,H-Low-44},Body,FRotator::ZeroRotator,2);RoundBox(M,V(-X-2,-L,H-14),V(X+2,L-92,H),12,4,Trim,Trim,3);
        Soft(M,V(-X-1.2,-31,Low+26),{3,226,14},Trim,FRotator::ZeroRotator,1);Soft(M,V(X-9,-31,132),{2,214,82},0x6b4a34,FRotator::ZeroRotator,.6);
    }
    {const FSkin Clear(M,ESurf::Glass);const FFace F=SideOf(V(-X,L-96,Low),V(X,L,H-16),Right);Pillow(M,F,16,2*X-16,118,176,.4,2.4,6,Pane,.1);for(int D:{Front,Back}){const FFace G=SideOf(V(-X,L-96,Low),V(X,L,H-16),D);Pillow(M,G,18,76,118,172,.4,2,5,Pane,.1);}}
    {const FSkin Shine(M,ESurf::Glow);for(double S:{-1.,1.})Lathe(M,V(S*(X-24),L-2,58),{{9,0,0xfff0c8},{9,4,0xfff0c8},{0,6,0xfff0c8}},8);Soft(M,V(-X+12,-31,H-20),{6,206,5},0xffe3ac,FRotator::ZeroRotator,1.4);}
    {const FSkin Wood0(M,ESurf::Wood);Soft(M,V(-X-12,-31,98),{40,226,6},Decking,FRotator::ZeroRotator,2);}
    // The flap, held up by two struts, with the name on its edge.
    {const FSpot Lid(M,V(-X,-31,H-8),FRotator(M.Furled?88:-14,0,0));const FSkin Paint0(M,ESurf::Plastic);Soft(M,V(-46,0,0),{92,230,5},Trim,FRotator::ZeroRotator,2);for(int I=0;I<5;++I)Soft(M,V(-46,-92+I*46,3),{90,22,2},Body,FRotator::ZeroRotator,.7);}
    if(!M.Furled){const FSkin Metal0(M,ESurf::Metal);for(double Y:{-140.,78.})Rod(M,V(-X,Y,150),V(-X-78,Y,H-26),1.8,Alu,4);}
    if(!M.Furled){const V Tap(-X-6,-31,101);const FSkin Metal0(M,ESurf::Metal);RoundBox(M,Tap+V(-7,-52,0),Tap+V(7,52,40),6,3,Alu,0xe5ecef,2);for(int I=0;I<4;++I){Rod(M,Tap+V(-6,-39+I*26,28),Tap+V(-18,-39+I*26,24),2,Alu,5);Soft(M,Tap+V(-11,-39+I*26,42),{5,7,20},Party[I],FRotator(-10,0,0),2);}}
    if(!M.Furled)for(int I=0;I<4;++I){const FSkin Shine(M,ESurf::Glow);Lathe(M,V(-X-20,42+I*12,101),{{4.6,0,0xf6b02c},{5,13,0xf6b02c},{5.2,13.5,0xfffaf0},{4.4,18,0xfffaf0},{0,19,0xfffaf0}},8);}
    Print(M,V(-X-3.2,-31,Low+38),TEXT("鲜啤酒"),40,Trim,ESurf::Plastic);HighMug(M,V(4,-60,H),0,.34);
    if(Kegs){KegHeap(M,V(-118,-206,0),8,5);KegHeap(M,V(-96,-262,0),-6,3);}
}
void HighMug(Batch& M,V At,double Yaw,double Size)
{
    // Blown up like a bouncy castle: soft seams, a fat handle, foam that runs over.
    const FSpot Spot(M,At,Yaw,Size);constexpr C Gold=0xffb52e,Deep=0xf09a14,Foam=0xfffaf0;const FSkin Skin0(M,ESurf::Plastic,.012);constexpr int N=12;
    for(int I=0;I<N;++I){const double A=(I+.5)*2*PI/N;const V Q(FMath::Cos(A)*82,FMath::Sin(A)*82,0);Worm(M,{{Q*.98+V(0,0,8),14,Deep},{Q*1.04+V(0,0,26),25,Deep},{Q*1.04+V(0,0,120),26,Gold},{Q*1.02+V(0,0,212),25,Gold},{Q*.98+V(0,0,226),16,Gold}},8);}
    Lathe(M,V::ZeroVector,{{78,6,Deep},{84,20,Deep},{84,214,Gold},{70,226,Foam}},16);
    for(int I=0;I<11;++I){const double A=I*2*PI/11;const double Up=226+10*Noise(I,3,5);M.Oval(V(FMath::Cos(A)*76,FMath::Sin(A)*76,Up),V(34,34,30),Foam,9,6);}for(int I=0;I<5;++I){const double A=I*2*PI/5+.4;M.Oval(V(FMath::Cos(A)*36,FMath::Sin(A)*36,254+8*(I%2)),V(38,38,30),Foam,9,6);}
    M.Oval(V(-96,-34,190),V(16,18,34),Foam,8,6);M.Oval(V(-92,42,204),V(14,15,22),Foam,8,6);
    Worm(M,Curve({{V(0,96,186),19,Gold},{V(0,142,182),20,Gold},{V(0,164,126),20,Gold},{V(0,140,72),20,Gold},{V(0,96,66),19,Gold}},4),9);
    for(int I=0;I<9;++I)M.Oval(V(-107,-52+(I%3)*46+(I/3%2)*18,58+I/3*46),V(3,7,7),0xffe9a8,7,4);
    for(int I=0;I<4;++I){const double A=I*PI*.5+.78;Rod(M,V(FMath::Cos(A)*104,FMath::Sin(A)*104,60),V(FMath::Cos(A)*170,FMath::Sin(A)*170,2),.9,White,3);}
}
void LongTable(Batch& M,V At,double Yaw,int Seed,int Laid)
{
    if(M.Furled)Laid=0;const FSpot Spot(M,At,Yaw);constexpr double L=125,T=72;constexpr C Plank=0xd9a463;
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<3;++I)Soft(M,V((I-1)*21,0,T-2),{20,2*L,5},Vary(Plank,I,1,Seed),FRotator::ZeroRotator,1.6);for(double S:{-1.,1.})for(int I=0;I<2;++I)Soft(M,V(S*(58+I*13),0,43),{12,2*L,4.5},Vary(Plank,I,S>0?3:4,Seed),FRotator::ZeroRotator,1.4);}
    {const FSkin Metal0(M,ESurf::Metal);constexpr C Leg=0x3f7a63;for(double Y:{-88.,88.}){for(double S:{-1.,1.}){Rod(M,V(S*27,Y,0),V(S*14,Y,T-4),2,Leg,4);Rod(M,V(S*(54),Y,0),V(S*56,Y,41),1.9,Leg,4);Rod(M,V(S*(76),Y,0),V(S*74,Y,41),1.9,Leg,4);}Rod(M,V(-20,Y,36),V(20,Y,36),1.4,Leg,4);}}
    for(double S:{-1.,1.})for(int I=0;I<4;++I)Use(M,V(S*64,-90+I*60,0),S<0?0:180,45,EUse::Bench);
    if(!Laid)return;
    for(int I=0;I<8;++I)
    {
        const V Q(I%2?17:-17,-92+(I/2)*60+Noise(I,1,Seed)*14,T+.6);const FSkin Shine(M,ESurf::Glow);const bool Full=Noise(I,2,Seed)<.75;
        Lathe(M,Q,{{4.8,0,C(Full?0xf6b02c:0xe8eef0)},{5.4,Full?12.:15.,C(Full?0xf6b02c:0xe8eef0)},{5.6,Full?12.5:15.,0xfffaf0},{4.8,17,0xfffaf0},{0,18,0xfffaf0}},8);
    }
    if(Laid<2)return;
    for(int I=0;I<4;++I)
    {
        const V Q((I%2-.5)*8,-78+I*52,T+.8);constexpr C Food[]={0xe2502f,0xf0a04a,0xd96a3a,0xb7c96a};{const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{0,0,White},{10,0,White},{15,3,White},{14,3.4,0xe6ecee},{0,2.4,0xe6ecee}},12);}
        const FSkin Dish0(M,ESurf::Skin);if(I%2==0)for(int J=0;J<7;++J){const double A=J*.9;M.Oval(Q+V(FMath::Cos(A)*7,FMath::Sin(A)*7,6),V(5,3.4,3),0xe2432b,6,4);}else for(int J=0;J<5;++J)Soft(M,Q+V((J-2)*4.4,0,6),{3.6,17,4},Vary(Food[(I+J)%4],J,I,Seed),FRotator(0,J*7.-14,0),1.4);
    }
}
void Loo(Batch& M,V At,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-52,-52,-6),V(52,52,206),7,3,K,Shade(K,1.05),2);RoundBox(M,V(-56,-56,204),V(56,56,222),12,8,White,White,3);Soft(M,V(-53,0,98),{4,76,184},Shade(K,.88),FRotator::ZeroRotator,1.4);Soft(M,V(-56,26,100),{4,6,18},White,FRotator::ZeroRotator,1.4);for(double Z:{178.,186.})Soft(M,V(-55.4,0,Z),{1.4,44,3},Shade(K,.6),FRotator::ZeroRotator,.4);}
    const FFace F{V(-55.4,38,0),V(0,-1,0),V(-1,0,0)};SignIcon(M,F,38,142,.6,38,14,White);const FSkin Shine(M,ESurf::Glow);Soft(M,V(-57,26,118),{2,9,5},0x4fd06a,FRotator::ZeroRotator,.6);
}
void LooSign(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Shell(M,ESurf::Plastic);Foot(M,18,Ink);Rod(M,V(0,0,6),V(0,0,196),2.8,Alu,6);Soft(M,V(-3,14,172),{5,96,42},0x2f7fd8,FRotator::ZeroRotator,3);}
    const FFace F{V(-5.8,60,0),V(0,-1,0),V(-1,0,0)};SignIcon(M,F,74,172,.4,30,14,White);SignIcon(M,F,25,172,.4,28,12,White);
}
void Mat(Batch& M,V At,double Yaw,C K,C K2,int Seed)
{
    const FSpot Spot(M,At,Yaw);const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(0,0,1),{150,190,3},K,FRotator::ZeroRotator,1);for(int I=0;I<4;++I)Soft(M,V(0,-72+I*48,2.2),{148,12,2.4},K2,FRotator::ZeroRotator,.8);for(int I=0;I<3;++I)Soft(M,V(-50+I*50,0,2.4),{10,188,2.4},K2,FRotator::ZeroRotator,.8);
    const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(38,52,2),V(72,86,30),4,2,Party[Seed%6],White,2);for(int I=0;I<3;++I)Lathe(M,V(-10+I*9,60+I*5,3),{{3.2,0,Party[(Seed+I)%6]},{3.2,12,Party[(Seed+I)%6]},{0,13,White}},6);
}

void Tent(Batch& M,V At,double Yaw,C K,C K2)
{
    const FSpot Spot(M,At,Yaw);constexpr int N=8;constexpr double X=115,Y=100,H=132;auto High=[](double U,double W){const double R=FMath::Pow(FMath::Pow(FMath::Abs(U),3.2)+FMath::Pow(FMath::Abs(W),3.2),1./3.2);return FMath::Pow(FMath::Max(0.,1-R*R),.56);};
    auto Q=[&](double U,double W){U=FMath::Clamp(U,-1.,1.);W=FMath::Clamp(W,-1.,1.);const double Tuck=1-.10*FMath::Abs(U*W);return V(U*X*Tuck,W*Y*Tuck,H*High(U,W)-2);};
    {
        // Two colours meet along the poles, that is how one knows a tent from above.
        const FSkin Cloth0(M,ESurf::Cloth);
        for(int I=0;I<N;++I)for(int J=0;J<N;++J)
        {
            const double U0=-1+2.*I/N,U1=U0+2./N,W0=-1+2.*J/N,W1=W0+2./N;const V A=Q(U0,W0),B=Q(U1,W0),D=Q(U1,W1),E=Q(U0,W1);
            auto Half=[&](const V& P0,const V& P1,const V& P2,double U,double W){const C Tint=FMath::Abs(U)>FMath::Abs(W)?K2:K;const int J0=M.Pos.Num();for(const V& X0:{P0,P1,P2})M.Vertex(X0,V(X0.X/X*1.1,X0.Y/Y*1.1,.25+X0.Z/H).GetSafeNormal(),Shade(Tint,.90+.14*X0.Z/H));M.TriangleIndex(J0,J0+1,J0+2);};
            const double UM=(U0+U1)*.5,WM=(W0+W1)*.5,D0=.33/N;
            if((UM*WM)>0){Half(A,B,D,UM+D0,WM-D0);Half(A,D,E,UM-D0,WM+D0);}else{Half(A,B,E,UM-D0,WM-D0);Half(B,D,E,UM+D0,WM+D0);}
        }
    }
    {const FSkin Rod0(M,ESurf::Metal);for(double S:{-1.,1.}){TArray<V> Line;for(int I=0;I<=10;++I){const double T=-1+I*.2;Line.Add(Q(T,T*S)+V(0,0,2.4));}Pipe(M,Line,1.7,0xf4f6f6,4);}}
    // Door with a light inside and a small roof over it, guy ropes, shoes in front.
    {const FSkin Shine(M,ESurf::Glow);const int A=M.Vertex(V(-X*1.005,0,4),V(-1,0,.1),0xffd98f);for(int I=0;I<=8;++I){const double T=PI*I/8;M.Vertex(V(-X*(1.01-.30*FMath::Sin(T)),-FMath::Cos(T)*Y*.42,3+FMath::Sin(T)*H*.62),V(-1,0,.3).GetSafeNormal(),0xf2b868);if(I)M.TriangleIndex(A,A+I,A+I+1);}}
    {const FSkin Cloth0(M,ESurf::Cloth,.05);const V T0(-X*.66,-46,H*.66),T1(-X*.66,46,H*.66),L0(-X-52,-52,84),L1(-X-52,52,84);Flap(M,T0,T1,L1,L0,Shade(K,1.04),0,.06);}
    {const FSkin Rod0(M,ESurf::Metal);for(double S:{-1.,1.}){Rod(M,V(-X-52,S*52,0),V(-X-52,S*52,85),1.4,0xf4f6f6,4);Rod(M,V(-X-52,S*52,84),V(-X-92,S*66,0),.7,White,3);Rod(M,Q(1,S)+V(-20,-S*16,40),V(X+34,S*(Y+30),0),.7,White,3);}}
    const FSkin Shell(M,ESurf::Plastic);for(double S:{-1.,1.})Soft(M,V(-X-26,S*8+20,4),{22,9,7},S>0?K2:K,FRotator(0,S*8,0),3);
}
void Stake(Batch& M,V At,C K)
{
    const FSpot Spot(M,At);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{4,0,Ink},{4,34,Ink},{0,34,Ink}},7);Lathe(M,V(0,0,50),{{11,0,Ink},{9,5,Ink},{0,8,Ink}},9);}const FSkin Shine(M,ESurf::Glow);Lathe(M,V(0,0,34),{{6.5,0,K},{8,8,K},{8,16,K}},9);
}
void BarrelTable(Batch& M,V At,int Seed)
{
    const FSpot Spot(M,At,Seed*47);{const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);Lathe(M,V::ZeroVector,{{27,0,0x9a6238},{33,20,0xb87a48},{35,46,0xbf8250},{33,72,0xb87a48},{27,92,0x9a6238}},14);}{const FSkin Metal0(M,ESurf::Metal);for(double Z:{10.,28.,64.,82.}){const double R=35.4-FMath::Square((Z-46)/46.)*8.2;Lathe(M,V(0,0,Z),{{R,0,Steel},{R+.8,2.5,Steel},{R,5,Steel}},14);}}
    {const FSkin Wood0(M,ESurf::Wood);Lathe(M,V(0,0,92),{{40,0,0xd9a463},{41,2,0xd9a463},{40,5,0xe2b070},{0,5,0xe2b070}},18);}
    for(int I=0;I<4;++I){const double A=I*1.6+Seed;const FSkin Shine(M,ESurf::Glow);Lathe(M,V(FMath::Cos(A)*24,FMath::Sin(A)*24,97.5),{{4.8,0,0xf6b02c},{5.4,12,0xf6b02c},{5.6,12.5,0xfffaf0},{4.8,17,0xfffaf0},{0,18,0xfffaf0}},8);}
}

// ---------------------------------------------------------------- stage

void Truss(Batch& M,V A,V B,double Wide,C K)
{
    const FSkin Metal0(M,ESurf::Metal);const V Way=(B-A).GetSafeNormal(),Side=(FMath::Abs(Way.Z)>.9?V::RightVector:V::CrossProduct(V::UpVector,Way)).GetSafeNormal(),Up=V::CrossProduct(Way,Side);const double H=Wide*.5,Long=V::Dist(A,B);
    const V Edge[4]={Side*H+Up*H,-Side*H+Up*H,-Side*H-Up*H,Side*H-Up*H};for(const V& E:Edge)Rod(M,A+E,B+E,2.4,K,4);
    const int N=FMath::Max(1,FMath::RoundToInt(Long/(Wide*1.25)));
    for(int I=0;I<N;++I){const V P0=FMath::Lerp(A,B,double(I)/N),P1=FMath::Lerp(A,B,double(I+1)/N);for(int S=0;S<4;++S){const V E0=Edge[(S+(I&1))%4==S?S:(S+1)%4],E1=(I&1)?Edge[S]:Edge[(S+1)%4];Rod(M,P0+((I&1)?Edge[(S+1)%4]:Edge[S]),P1+E1,1.2,Shade(K,.94),3);(void)E0;}}
}
void FlightCase(Batch& M,V At,double Yaw,V S)
{
    const FSpot Spot(M,At,Yaw);const V H=S*.5;const V Mid(0,0,H.Z+8);{const FSkin Shell(M,ESurf::Plastic);Soft(M,Mid,S,0x2b3138,FRotator::ZeroRotator,1.4);for(double X:{-1.,1.})for(double Y:{-1.,1.})Lathe(M,V(X*(H.X-8),Y*(H.Y-8),0),{{5,0,Ink},{5,7,Ink},{0,8,Ink}},6);}
    const FSkin Metal0(M,ESurf::Metal);for(double Z:{-1.,.35,1.})for(double E:{-1.,1.}){Soft(M,Mid+V(E*H.X,0,Z*H.Z),{3,S.Y+2,3.4},Alu,FRotator::ZeroRotator,.8);Soft(M,Mid+V(0,E*H.Y,Z*H.Z),{S.X+2,3,3.4},Alu,FRotator::ZeroRotator,.8);}for(double X:{-1.,1.})for(double Y:{-1.,1.})Soft(M,Mid+V(X*H.X,Y*H.Y,0),{3.4,3.4,S.Z+2},Alu,FRotator::ZeroRotator,.8);
}
void StageFloor(Batch& M,double W,double D,double Up)
{
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I)for(int J=0;J<7;++J)RoundBox(M,V(-D+26+I*(2*D-140)/3.,-W+30+J*(2*W-150)/6.,-46),V(-D+114+I*(2*D-140)/3.,-W+120+J*(2*W-150)/6.,26),16,8,0x2f6fd0,0x2f6fd0,2);Soft(M,V(0,0,34),{2*D-24,2*W-24,18},Ink,FRotator::ZeroRotator,3);}
    {const FSkin Cloth0(M,ESurf::Cloth);for(double S:{-1.,1.}){Soft(M,V(S*(D-6),0,Up*.5+18),{4,2*W-16,Up-46},0x20262d,FRotator::ZeroRotator,1);Soft(M,V(0,S*(W-6),Up*.5+18),{2*D-16,4,Up-46},0x20262d,FRotator::ZeroRotator,1);}}
    const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);constexpr int N=15;for(int I=0;I<N;++I)Soft(M,V(-D+(I+.5)*2*D/N,0,Up-6),{2*D/N-1.5,2*W,12},Vary(0x6a6f7c,I,3,7,.05),FRotator::ZeroRotator,1.4);
}
static void Can(Batch& M,V At,double Lean,C K)      // a stage lamp that hangs from a beam
{
    const FSpot Spot(M,At,FRotator(Lean,0,0));{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,-6),{6,34,5},Ink,FRotator::ZeroRotator,1.4);Lathe(M,V(0,0,-44),{{15,0,Ink},{17,6,Ink},{13,30,Ink},{0,34,Ink}},10);}
    const FSkin Shine(M,ESurf::Glow);Lathe(M,V(0,0,-45.5),{{0,0,K},{13,0,K},{14,2,K}},10);
}
static void Speaker(Batch& M,V At,double Yaw,V S)   // front at local -X
{
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,S.Z*.5),S,0x232a31,FRotator::ZeroRotator,3);const double X=-S.X*.5-1;Soft(M,V(X+.6,0,S.Z*.5),{1.6,S.Y-8,S.Z-8},0x353e47,FRotator::ZeroRotator,.6);
    const double R=FMath::Min(S.Y,S.Z)*.36;const FSpot Cone(M,V(X,0,S.Z*.5),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{R,0,0x1b2127},{R,2,0x59656f},{R*.86,2.6,0x59656f},{R*.3,-1,0x2a323a},{R*.24,1.6,0x9fb0bb},{0,2.6,0x9fb0bb}},14);
}
void StageFrame(Batch& M,double W,double D,double Up,double High,double Share)
{
    const double B=-D+30,F=D-60,Y=W-20,Top=FMath::Lerp(Up+150,High,FMath::Clamp(Share*1.4,0.,1.));
    for(double S:{-1.,1.}){for(double X:{B,F}){Truss(M,V(X,S*Y,Up),V(X,S*Y,Top),30);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(X,S*Y,Up+4),{70,70,8},Ink,FRotator::ZeroRotator,2);}}
    if(Share<.7)return;
    for(double S:{-1.,1.})Truss(M,V(B,S*Y,High),V(F,S*Y,High),30);for(double X:{B,F})Truss(M,V(X,-Y,High),V(X,Y,High),30);Truss(M,V((B+F)*.5,-Y,High),V((B+F)*.5,Y,High),24);
    if(Share<1)return;
    for(int I=0;I<8;++I)Can(M,V(F,(I-3.5)*W*.23,High-14),-10,0xfff0d2);for(int I=0;I<6;++I)Can(M,V((B+F)*.5,(I-2.5)*W*.29,High-11),0,Party[I]);
    // Loudspeakers: bass on the floor, a curved row hanging on both sides.
    for(double S:{-1.,1.})
    {
        for(int I=0;I<2;++I)Speaker(M,V(D-66,S*(W-74),Up+I*82),180,V(74,84,80));Speaker(M,V(D-66,S*(W-166),Up),180,V(74,84,80));
        for(int I=0;I<6;++I){const double A=I*3.4-3;Speaker(M,V(D-20-I*I*1.6,S*(W+18),High-46-I*29),180,V(44,78,27));(void)A;}{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(F,S*(W+18),High+4),V(D-16,S*(W+18),High+4),3,Steel,5);Rod(M,V(D-24,S*(W+18),High+4),V(D-24,S*(W+18),High-18),2,Steel,4);}
    }
}
void StageGear(Batch& M,double W,double D,double Up)
{
    // The places are those of the band in IslandFairCast.cpp, counted from the middle of the boards: X=83-460y, Y=-430x in stage coordinates.
    {const V R(-128,17,Up);const FSkin Shell(M,ESurf::Plastic);Soft(M,R+V(0,0,Riser*.5),{176,214,Riser},0x3a424c,FRotator::ZeroRotator,2.4);const FSkin Shine(M,ESurf::Glow);Soft(M,R+V(88.6,0,Riser*.55),{2,206,3.4},0xffb86b,FRotator::ZeroRotator,.8);}
    {
        const FSpot Kit0(M,V(-83,17,Up+Riser));const FSkin Shell(M,ESurf::Plastic);constexpr C Dye=0xe8424e;
        auto Drum0=[&](V At,double Rd,double H0,FRotator Lean){const FSpot T(M,At,Lean);Lathe(M,V::ZeroVector,{{0,0,Alu},{Rd,0,Alu},{Rd+1.2,1.6,Alu},{Rd,3,Dye},{Rd,H0-3,Dye},{Rd+1.2,H0-1.6,Alu},{Rd,H0,0xf7f8f6},{0,H0,0xf7f8f6}},16);};
        Drum0(V(-8,0,30),29,38,FRotator(-90,0,0));{const FSkin Shine(M,ESurf::Glow);const FSpot T(M,V(30.6,0,30),FRotator(-90,0,0));Lathe(M,V::ZeroVector,{{21,0,0xffc53d},{0,.6,0xffc53d}},18);}
        Drum0(V(-26,-30,40),17,17,FRotator::ZeroRotator);Drum0(V(-8,-19,66),14,16,FRotator(-10,0,0));Drum0(V(-8,18,66),15,17,FRotator(-10,0,0));Drum0(V(-30,42,24),21,34,FRotator::ZeroRotator);
        Lathe(M,V(-90,0,0),{{17,0,Ink},{3,4,Ink},{3,38,Alu},{20,39,Ink},{21,45,Ink},{0,46,Ink}},12);
        const FSkin Metal0(M,ESurf::Metal);for(const V& Q:{V(-20,-58,78),V(6,-54,112),V(4,56,116)}){Rod(M,V(Q.X,Q.Y,0),Q,1.4,Alu,5);const FSpot T(M,Q,FRotator(10,0,Q.Y>0?-8:8));Lathe(M,V::ZeroVector,{{24,0,0xffcf64},{23,1.2,0xffcf64},{7,2.4,0xf1b94a},{3,5,0xf1b94a},{0,5.4,0xf1b94a}},16);}
        for(double Y:{-18.,18.})Rod(M,V(-6,Y*.4,58),V(-8,Y,68),1.6,Alu,4);
    }
    {
        const V K(-83,-301,Up);{const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.}){Rod(M,K+V(-8,S*44,1),K+V(12,-S*44,84),2.6,Steel,5);Rod(M,K+V(-14,S*44,2),K+V(18,S*44,2),2.2,Steel,4);}}
        const FSkin Shell(M,ESurf::Plastic);Soft(M,K+V(2,0,89),{32,118,10},0x2a333c,FRotator::ZeroRotator,3);Soft(M,K+V(-5,0,94.4),{17,106,1.6},White,FRotator::ZeroRotator,.5);for(int I=0;I<20;++I)if(I%7!=2&&I%7!=6)Soft(M,K+V(-1,-49+I*5.2,95.6),{9,2.6,1.8},Ink,FRotator::ZeroRotator,.4);
        const FSkin Shine(M,ESurf::Glow);for(int I=0;I<6;++I)Spark(M,K+V(12,-36+I*14.,94.6),1.5,I%2?0xff5b6e:0x37d2ff);
    }
    // Amplifiers at the back, wedges along the edge, a cable here and there.
    for(double Y:{-392.,-268.,322.,402.}){const V A(-D+84,Y,Up);const FSkin Shell(M,ESurf::Plastic);Soft(M,A+V(0,0,36),{42,70,72},0x232a31,FRotator::ZeroRotator,3);Soft(M,A+V(21.6,0,29),{2,60,52},0x59656f,FRotator::ZeroRotator,.8);Soft(M,A+V(21.6,0,63),{2,60,8},0xe5c779,FRotator::ZeroRotator,.8);}
    for(double Y:{-.55,0.,.55}){const FSpot T(M,V(D-24,Y*W,Up),FRotator::ZeroRotator);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,11),{36,62,20},0x232a31,FRotator(-24,0,0),3);Soft(M,V(-12,0,17),{3,52,20},0x59656f,FRotator(-52,0,0),.8);}
    {const FSkin Wire(M,ESurf::Plastic);const V Path0[]={V(-D+110,-268,Up+1),V(-150,-230,Up+1),V(-60,-250,Up+1),V(60,-200,Up+1),V(D-40,-150,Up+1)};Pipe(M,Path0,1.2,Ink,3);const V Path1[]={V(-D+110,322,Up+1),V(-120,250,Up+1),V(20,270,Up+1),V(D-40,180,Up+1)};Pipe(M,Path1,1.2,Ink,3);}
}
void Gangway(Batch& M,V A,V B,double Wide)
{
    const V Way=(B-A).GetSafeNormal(),Side=V::CrossProduct(V::UpVector,Way).GetSafeNormal();const double Long=V::Dist(A,B);const int N=FMath::Max(2,int(Long/46));const FRotator Lean=Way.Rotation();
    {const FSkin Wood0(M,ESurf::Wood,0,Side);for(int I=0;I<N;++I)Soft(M,FMath::Lerp(A,B,(I+.5)/N),{Long/N-2,Wide,6},Vary(Decking,I,2,9),Lean,1.4);}
    const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I){const V Q=FMath::Lerp(A,B,(I+.4)/4.4);Soft(M,V(Q.X,Q.Y,FMath::Min(Q.Z-22,8.)),{84,Wide-8,38},0x2f6fd0,FRotator(0,Lean.Yaw,0),9);}
    for(int I=0;I<=4;++I)for(double S:{-1.,1.}){const V Q=FMath::Lerp(A,B,I/4.)+Side*S*(Wide*.5-5);Rod(M,Q,Q+V(0,0,86),2,White,5);if(I){const V O=FMath::Lerp(A,B,(I-1)/4.)+Side*S*(Wide*.5-5);Cord(M,O+V(0,0,84),Q+V(0,0,84),9,1.6,0xffc53d,4);}}
}
void DeskTent(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);Marquee(M,V::ZeroVector,0,V(250,320,226),0x3f5a86,0x35496f);
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-70,0,40),{60,250,80},0x232a31,FRotator::ZeroRotator,3);const FSpot Lean(M,V(-70,0,86),FRotator(-9,0,0));Soft(M,V::ZeroVector,{66,190,10},0x3b444d,FRotator::ZeroRotator,2);for(int I=0;I<16;++I){Soft(M,V(8,-84+I*11.2,6),{30,1.4,1},0x11161b,FRotator::ZeroRotator,.3);Soft(M,V(-2+Noise(I,1,5)*22,-84+I*11.2,7),{6,5,4},White,FRotator::ZeroRotator,1);}}
    {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<3;++I){const FSpot Lean(M,V(-88,-84+I*84,104),FRotator(-14,0,0));Soft(M,V(0,0,0),{3,58,36},I==1?0x37d2ff:I?0x7dff9a:0xffa24a,FRotator::ZeroRotator,1);}for(int I=0;I<16;++I)Spark(M,V(-92,-84+I*11.2,90),1.8,I%4==1?0xff5b6e:0x7dff9a);}
    FlightCase(M,V(70,-104,0),0,V(60,90,70));FlightCase(M,V(74,100,0),4,V(56,80,54));for(double Y:{-1.,1.})Barrier(M,V(-150,Y*106,0),0);
}
void LampTower(Batch& M,V At,double Yaw,double High,const TCHAR* Text,C K)
{
    const FSpot Spot(M,At,Yaw);Truss(M,V::ZeroVector,V(0,0,High),34);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,6),{130,130,12},Ink,FRotator::ZeroRotator,3);for(double S:{-1.,1.})for(double E:{-1.,1.})Soft(M,V(S*44,E*44,24),{38,38,26},0xc9ced2,FRotator::ZeroRotator,4);}
    {const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(-19,0,High*.52),{2.4,74,High*.66},K,FRotator::ZeroRotator,.8);}for(int E=0;E<2;++E){const FSpot Turn(M,V::ZeroVector,E*180.);if(E){const FSkin Cloth1(M,ESurf::Cloth);Soft(M,V(-19,0,High*.52),{2.4,74,High*.66},K,FRotator::ZeroRotator,.8);}PrintDown(M,V(-21.4,0,High*.82),Text,FMath::Min(62.,High*.6/FMath::Max(1,FCString::Strlen(Text))),White,ESurf::Cloth);}
    {const FSkin Metal0(M,ESurf::Metal);Rod(M,V(0,-78,High+6),V(0,78,High+6),4,Alu,6);}for(int I=0;I<4;++I)Can(M,V(-6,-60+I*40,High+4),-46,0xfff0d2);
}

// ---------------------------------------------------------------- before and after

void Crates(Batch& M,V At,double Yaw,int Seed)
{
    const FSpot Spot(M,At,Yaw);FlightCase(M,V(0,0,0),4,V(74,112,64));FlightCase(M,V(-4,6,74),-6,V(66,84,46));FlightCase(M,V(-10,122,0),12,V(66,92,78));Carton(M,V(6,-104,0),V(56,60,44),8);Carton(M,V(2,-100,44),V(44,46,34),-12);if(Seed%2)PlasticCrate(M,V(76,20,0),14,Party[Seed%6],Party[(Seed+2)%6],Seed);
}
void Folded(Batch& M,V At,double Yaw,int Count)
{
    const FSpot Spot(M,At,Yaw);Pallet(M,V::ZeroVector,0);for(int I=0;I<Count;++I){const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);Soft(M,V(Noise(I,1,3)*6,Noise(I,2,3)*8,18+I*8),{I%3?58.:28.,240,5},Vary(0xd9a463,I,1,5),FRotator(0,(Noise(I,3,3)-.5)*3,0),1.4);const FSkin Metal0(M,ESurf::Metal);for(double Y:{-84.,84.})Rod(M,V(-20,Y,22+I*8),V(20,Y,22+I*8),1.6,0x3f7a63,4);}
}
void Bags(Batch& M,V At,int Count,int Seed)
{
    const FSpot Spot(M,At,Seed*37);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<Count;++I){const double A=I*2.4+Seed,R=I?34+10*(I%2):0;const V Q(FMath::Cos(A)*R,FMath::Sin(A)*R,17);const C K=I%3==1?0x3fae6a:0x2f3b45;M.Oval(Q,V(21,20,20),K,9,6,.1);Lathe(M,Q+V(0,0,17),{{5,0,K},{2.4,5,K},{6,11,Shade(K,1.1)},{0,10,K}},7);}
}
}
