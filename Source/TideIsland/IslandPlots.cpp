#include "IslandPlantKit.h"
#include "IslandBuildKit.h"
#include "IslandSim.h"

// Crops with their stages, the drip-irrigated field, flower beds, windbreak, berry rows and pocket park.
// Plot space: 500 x 500 cm around the origin, street side towards -X. Keep everything within 250.
namespace Tide::Flora
{
namespace
{
constexpr double RidgeTop=18.;
constexpr double RidgeY(int I){return 68.*I-170.;}
constexpr C Dry=0x8f6a4e,DryLow=0x5d4434,Wet=0x5a4234,WetLow=0x3a2a22;
constexpr C White=0xf4f6f6,Alu=0xdde4e7,Steel=0x8d9aa3,Hose=0x2c3236,Film=0xa9b5bb,Teal=0x12b5a6;

// ---------------------------------------------------------------- crop parts

// A round lobed leaf held almost level, for pumpkins and melons.
void Lobe(FMaker& M,const V& At,const V& Up,double Radius,C Low,C High,double Soft)
{
    const int N=M.Lod==0?11:M.Lod==1?7:4;
    const V X=V::CrossProduct(V::RightVector,Up).GetSafeNormal(),Y=V::CrossProduct(Up,X);
    const double Turn=M.Rnd(0,6.28);
    const int Heart=M.Put(At-Up*Radius*.10,(Up+V(0,0,.4)).GetSafeNormal(),Mix(Low,High,.15),.86,1,Soft);
    for(int I=0;I<N;++I)
    {
        const double A=Turn+I*2*PI/N,R=Radius*(M.Lod?1.:(I==0?.55:1.+.16*FMath::Cos(A*5.)));
        const V D=X*FMath::Cos(A)+Y*FMath::Sin(A);
        M.Put(At+D*R+Up*Radius*(I%2?.10:-.02),(Up+D*.35+V(0,0,.4)).GetSafeNormal(),Mix(Low,High,I%2?.95:.65),1,1,Soft);
    }
    for(int I=0;I<N;++I)M.Thin(Heart,Heart+1+I,Heart+1+(I+1)%N);
}
// Ribbed or netted fruit. Ribs=0 gives a smooth melon with a pale net.
void Gourd(FMaker& M,const V& At,const V& Radius,double Yaw,int Ribs,C Main,C Low,C High)
{
    const int Seg=M.Lod==0?18:M.Lod==1?12:7,Rows=M.Lod==0?8:M.Lod==1?5:4;
    const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;
    const FRotator Turn(0,Yaw,0);const int Base=M.B.Pos.Num();
    for(int J=0;J<=Rows;++J)for(int I=0;I<Seg;++I)
    {
        const double L=-PI*.5+PI*J/Rows,A=I*2*PI/Seg;
        const double Groove=Ribs?FMath::Abs(FMath::Cos(A*Ribs*.5)):1.;
        const V N(FMath::Cos(L)*FMath::Cos(A),FMath::Cos(L)*FMath::Sin(A),FMath::Sin(L));
        const double Dent=Ribs?(.86+.14*Groove)*(1.-.14*FMath::Pow(FMath::Abs(FMath::Sin(L)),8.)):1.;
        const V Local=N*Radius*Dent;
        C K=Mix(Low,Main,.35+.65*Groove);K=Mix(K,High,FMath::Clamp(N.Z*.55,0.,1.));
        if(!Ribs)K=Mix((I+J)%2?Mix(Main,High,.85):Shade(Main,.97),Low,FMath::Pow(FMath::Abs(FMath::Cos(L)*FMath::Cos(A)),4.)*.75);
        M.Put(At+Turn.RotateVector(Local),Turn.RotateVector((N/Radius).GetSafeNormal()),K,.62+.38*FMath::Clamp(N.Z+.55,0.,1.),1,0);
        if(J){const int A0=Base+(J-1)*Seg+I,B0=Base+(J-1)*Seg+(I+1)%Seg;M.B.TriangleIndex(A0,B0,B0+Seg);M.B.TriangleIndex(A0,B0+Seg,A0+Seg);}
    }
    M.B.Surf=Keep;
}
void Frond(FMaker& M,const V& Root,double Yaw,double Length,double Up,C Low,C High)
{
    const V Out=Rad(Yaw),Side=Rad(Yaw+PI*.5);
    auto Along=[&](double T){return Root+Out*(Length*T*.86)+V(0,0,Length*Up*(T*1.12-T*T*.86));};
    if(M.Lod)
    {
        for(int J=0;J<(M.Lod==1?2:1);++J){const double T=J*.42;const V D=(Along(T+.45)-Along(T)).GetSafeNormal();M.Petal(Along(T),D,(V::UpVector-Out*.3).GetSafeNormal(),Length*(M.Lod==1?.62:1.05),Length*(M.Lod==1?(J?.44:.26):.5),Mix(Low,High,T),Mix(Low,High,T+.5),.3+T*.6,.3+T);}
        return;
    }
    for(int J=2;J<8;++J)
    {
        const double T=J/8.,W=Length*.30*FMath::Sin(PI*FMath::Min(1.,T*.86+.10));const V At=Along(T);
        for(double Q:{-1.,1.})M.Petal(At,(Side*Q+Out*.7+V(0,0,.12)).GetSafeNormal(),V::UpVector,W,Length*.13,Mix(Low,High,T),Mix(Low,High,T+.25),T*.9,.45+T*.55,.55);
    }
    M.Petal(Along(.84),(Along(1.)-Along(.84)).GetSafeNormal(),V::UpVector,Length*.24,Length*.14,High,High,.95,1);
    const V D=(Along(.9)-Root).GetSafeNormal();M.Petal(Root,D,V::CrossProduct(Side,D).GetSafeNormal(),Length*.8,1.6,Low,High,.5,.4,.5);
}

// ---------------------------------------------------------------- the six crops

void Wheat(FMaker& M,int Stage)
{
    if(Stage<2)
    {
        const FBladePaint Young={0x6fb548,{0xa4db58,0x8dcb52,0xc0ea70,0x79bd4e}};
        Tuft(M,Stage?26:15,23,Stage?27:8,Stage?44:14,Stage?.34:.6,Stage?4.4:3.6,Young,3,2,.9);
        return;
    }
    const bool Ripe=Stage==3;
    const FBladePaint Under=Ripe?FBladePaint{0xcf9f34,{0xf0c44c,0xe2b13e,0xffdc74,0xcf9a34}}:FBladePaint{0x6bb04a,{0x9ed558,0x84c351,0xbbe46c,0x74b64c}};
    const C Low=Ripe?0xd9a336:0x7fbe50,High=Ripe?0xf5cb55:0xa9d862,Ear=Ripe?0xf9c53f:0xb4d957,Tip=Ripe?0xffeb9c:0xe9f3a4;
    const int Count=M.Lod==2?11:24;
    for(int I=0;I<Count;++I)
    {
        const V Root((I%5-2)*10.+M.Rnd(-5,5),(I/5-2)*9.5+M.Rnd(-5,5),-2);
        const double H=Ripe?M.Rnd(66,82):M.Rnd(56,72),Yaw=M.Rnd(-1.,1.),Nod=Ripe?.95:.25,A=M.Rnd(0,6.28);
        const V Top=Root+Rad(Yaw,H*.10,H);
        if(M.Lod<2)Stem(M,Root,Top,1.9,Low,High,.82);
        const V Along=(V::UpVector+Rad(Yaw,Nod)).GetSafeNormal(),Face=Rad(A);
        const double L=M.Lod==2?29:Ripe?23:18,W=M.Lod==2?13:Ripe?8.6:6.8;
        M.Petal(Top-Along*2,Along,(V::UpVector+Face*.6-Along*.7).GetSafeNormal(),L,W,Ear,Tip,1,1,.42);
        if(M.Lod==0)
        {
            const V F2=V::CrossProduct(Along,Face).GetSafeNormal();
            M.Petal(Top-Along*2,Along,F2,L,W*.9,Shade(Ear,.94),Tip,1,1,.42);
            for(int J=0;J<3;++J)M.Petal(Top+Along*(5+J*4),(Along+F2*(J-1)*.45+Face*.1).GetSafeNormal(),Face,14,1.1,Tip,Tip,1,1);
        }
    }
    const double Knee=Ripe?34.:28.;
    Tuft(M,M.Lod==2?6:12,24,Knee,Knee+18,.42,4.2,Under,3,2,.75);
}

void CarrotTop(FMaker& M,int Stage)
{
    const int Count[]={4,7,10,10};const double Len[]={12,23,34,34};
    const double Lift=Stage==3?9:0;
    for(int I=0;I<(M.Lod==2?FMath::Min(6,Count[Stage]):Count[Stage]);++I)
        Frond(M,Rad(I*2.4,2.2,Lift-1),I*2.39996+M.Rnd(-.3,.3),Len[Stage]*M.Rnd(.85,1.12),Stage==3?1.25:M.Rnd(.85,1.25),0x4fae46,I%3?0x97dc5e:0xbdee78);
    if(Stage<3)return;
    const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;
    const int Mark=M.B.Pos.Num(),Sides=M.Lod==0?12:M.Lod==1?8:6;
    M.B.Tube({0,0,-4},{0,0,8},12.6,11.8,0xff8a2a,Sides,false);M.B.Tube({0,0,8},{0,0,12.5},11.8,5.2,0xffa24a,Sides,false);M.B.Tube({0,0,12.5},{0,0,14},5.2,4.4,0x86b84a,Sides,true);
    if(M.Lod==0)for(int I=0;I<5;++I)M.B.Box(Rad(I*1.4,12.0,1+I%3*2.4),{.8,5,.9},0xe06f1c,FRotator(0,I*80.2,0));
    M.Firm(Mark,1,0);M.B.Surf=Keep;
}

void Leaflet(FMaker& M,const V& At,double Yaw,double Rise,double L,double W,C Low,C High,double Soft)
{
    const V Along=Rad(Yaw,1,Rise).GetSafeNormal(),Side=Rad(Yaw+PI*.5),Face=V::CrossProduct(Side,Along).GetSafeNormal()*-1.;
    const V Up=Face.Z<0?-Face:Face;
    M.Petal(At,Along,Up,L,W,Low,High,Soft,1,.44,1);
    if(M.Lod==0){M.Petal(At+Along*L*.34,(Along*.6+Side*.9).GetSafeNormal(),Up,L*.52,W*.62,Low,High,Soft);M.Petal(At+Along*L*.34,(Along*.6-Side*.9).GetSafeNormal(),Up,L*.52,W*.62,Low,Shade(High,.95),Soft);}
}
void Fruitlet(FMaker& M,const V& At,double R,C K,double Soft)
{
    const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;M.Ball(At,R,K,1,Soft,.90);
    if(M.Lod==0){const V Top=At+V(0,0,R*.86);for(int J=0;J<4;++J)M.Petal(Top,(Rad(J*1.57+R)+V(0,0,.15)).GetSafeNormal(),V::UpVector,R*.8,R*.34,0x4f9e42,0x7cc552,Soft);}
    M.B.Surf=Keep;
}
void TomatoPlant(FMaker& M,int Stage)
{
    if(Stage==0){for(int I=0;I<6;++I)Leaflet(M,V(0,0,3+I*1.8),I*2.4,.55,10,6.5,0x4fa548,0x93d65c,.4);return;}
    const double H=Stage==1?50:Stage==2?92:106;
    {
        // Slim white cane with a clip.
        const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Metal;const int Mark=M.B.Pos.Num();
        M.B.Tube({5,0,-4},{5,0,124},1.5,1.3,White,M.Lod==0?6:4,M.Lod<2);if(M.Lod==0)M.B.Box({4,0,H*.62},{5,5,2.4},Teal);
        M.Firm(Mark,1,0);M.B.Surf=Keep;
    }
    Stem(M,V(0,0,-2),V(4,1,H),3,0x5b9c44,0x8cc858,.10);
    const int Leaves=(Stage==1?16:Stage==2?31:31);
    for(int I=0;I<Leaves;++I)
    {
        if(M.Lod==2&&I%2)continue;
        const double T=(I+.5)/Leaves,Z=(Stage==3?22:9)+T*(H-(Stage==3?20:8)),A=I*2.39996;
        const double L=(Stage==1?20:28)*(1.12-.42*T)*(M.Lod==2?1.6:M.Lod==1?1.16:1.);
        Leaflet(M,Rad(A,3,Z),A,.30-.35*T+M.Rnd(-.12,.12),L,L*.60,Mix(0x3c8f45,0x57ab4b,T),Mix(0x74bf52,0xb2e263,T),.05+.12*T);
    }
    if(Stage==2)
    {
        FBloomKind K={0xffdf3a,0xfff08a,0xf2a524,0,6.6,5,0,1};
        for(int I=0;I<7;++I){const double A=I*2.4+.7;Head(M,Rad(A,17,32+I*9.),(Rad(A)+V(0,0,.5)).GetSafeNormal(),I,K,6.4,.1);}
        for(int I=0;I<4;++I)Fruitlet(M,Rad(I*2.2,15,24+I*11.),5.2,0xa9d357,.05);
    }
    if(Stage==3)for(int I=0;I<12;++I)
    {
        const double A=I*2.39996+.4;
        Fruitlet(M,Rad(A,16+I%3*2.5,20+I*7.),I%5==4?7.4:8.9,I%6==5?0xffa030:I%2?0xf23a2c:0xff5740,.04+.06*I/12.);
    }
}

void CottonPlant(FMaker& M,int Stage)
{
    if(Stage==0){for(int I=0;I<5;++I)Leaflet(M,V(0,0,3+I),I*2.4,.5,9,8,0x56a64b,0x98d765,.4);return;}
    const double H=Stage==1?30:Stage==2?52:58;
    Stem(M,V(0,0,-2),V(0,0,H*.9),3.4,0x7d6a48,0x86a950,.5);
    const int Leaves=Stage==1?15:Stage==2?28:20;
    for(int I=0;I<Leaves;++I)
    {
        if(M.Lod==2&&I%2)continue;
        const double T=(I+.5)/Leaves,A=I*2.39996,R=6+(1.-T)*16;
        const double L=(Stage==1?15:18)*(M.Lod==2?1.55:M.Lod==1?1.15:1.);
        const C High=Stage==3&&I%4==0?0xd89a58:Mix(0x7cc254,0xb0e06a,T);
        Leaflet(M,Rad(A,R*.7,6+T*H*.9),A,.25-.3*(1-T)+.2*T,L,L*.86,Mix(0x43924a,0x5fae50,T),High,.25+.4*T);
    }
    if(Stage==2)
    {
        FBloomKind K={0xfff0b8,0xfffbe6,0xf3c54a,0,9,5,2,1};FBloomKind Pink=K;Pink.Petal=0xf99ab9;Pink.Edge=0xffc8d8;
        for(int I=0;I<6;++I){const double A=I*2.4+.5;Head(M,Rad(A,13,27+I*5.5),(Rad(A,.6)+V(0,0,1)).GetSafeNormal(),I,I%3==2?Pink:K,8.8,.5);}
    }
    if(Stage==3)for(int I=0;I<9;++I)
    {
        const double A=I*2.39996,Q=I<2?4:17;const V At=Rad(A,Q,24+I*4.6);const double Soft=.35+.03*I;
        for(int J=0;J<(M.Lod==2?0:3);++J)M.Petal(At-V(0,0,6),(Rad(A+J*2.09)+V(0,0,.45)).GetSafeNormal(),V::UpVector,12,6,0x8d6a44,0xb58a58,Soft);
        const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Cloth;
        if(M.Lod==0)for(int J=0;J<4;++J)M.Ball(At+Rad(J*1.571+A,4.4,J%2*1.6),6.4,J%2?0xffffff:0xf6f7f4,1,Soft);
        else M.Ball(At,M.Lod==2?11:9.6,0xfdfdfb,1,Soft,.85);
        M.B.Surf=Keep;
    }
}

// Sprawling vines. Gourds=true pumpkins, false melons.
void Vine(FMaker& M,int Stage,bool Pumpkin)
{
    const C Low=Pumpkin?0x3f9247:0x57a84b,High=Pumpkin?0x92d05a:0xb6e36a;
    const int Leaves[]={4,9,16,14};const double Spread[]={9,38,74,76},Big[]={6.5,13,17.5,18.5};
    const double Size=Pumpkin?1.:.80;
    if(Stage>0)for(int I=0;I<4;++I)
    {
        const double A=I*1.571+.5;V Last(0,0,2);
        for(int J=1;J<=(M.Lod==2?1:3);++J)
        {
            const double T=J/(M.Lod==2?1.:3.);const V Next=Rad(A+.55*FMath::Sin(T*3.+I),Spread[Stage]*T,3.5);
            const V Side=V::CrossProduct(Next-Last,V::UpVector).GetSafeNormal()*1.5;
            const int G=M.Put(Last-Side,V::UpVector,0x6aa34a,.8,1,0);M.Put(Last+Side,V::UpVector,0x6aa34a,.8,1,0);M.Put(Next-Side,V::UpVector,0x9cd05c,1,1,0);M.Put(Next+Side,V::UpVector,0x9cd05c,1,1,0);
            M.Thin(G,G+1,G+2);M.Thin(G+1,G+3,G+2);Last=Next;
        }
    }
    for(int I=0;I<Leaves[Stage];++I)
    {
        const double A=I*2.39996+.2,D=Spread[Stage]*FMath::Sqrt((I+.4)/Leaves[Stage]),Z=(Stage==0?5:10+M.Rnd(0,13)*(Stage>1?1.25:1.))*Size;
        const double R=Big[Stage]*Size*M.Rnd(.82,1.18)*(M.Lod==2?1.15:1.);
        if(M.Lod==0&&Stage>0)Stem(M,Rad(A,D*.95,0),Rad(A,D,Z),1.5,0x74ad4c,0xa2d160,.12);
        Lobe(M,Rad(A,D,Z),(V::UpVector+Rad(A+M.Rnd(-1,1),.32)).GetSafeNormal(),R,Low,High,.12);
    }
    if(Stage==2)
    {
        const FBloomKind K={Pumpkin?0xffb81f:0xffe04a,Pumpkin?0xffd75a:0xfff29a,0xf08a1a,0,Pumpkin?13.5:8.5,5,2,1};
        for(int I=0;I<(Pumpkin?4:6);++I){const double A=I*2.4+1.1;Head(M,Rad(A,26+I*9.,20*Size),(V::UpVector+Rad(A,.35)).GetSafeNormal(),I,K,K.Head,.12);}
        if(Pumpkin)Gourd(M,Rad(2.6,30,8),V(11,11,9),0,9,0x9cc94e,0x6fa53e,0xcbe57c);
        else for(int I=0;I<2;++I)Gourd(M,Rad(I*2.6+.6,34,7),V(11,8.5,8.5),I*70.,0,0xa9d36a,0x79b04c,0xdcefa6);
    }
    if(Stage<3)return;
    if(Pumpkin)
    {
        const double R[]={30,25,20};
        for(int I=0;I<3;++I)
        {
            const V At=Rad(I*2.2+.5,I?48:22,R[I]*.66);
            Gourd(M,At,V(R[I],R[I],R[I]*.76),I*31.,M.Lod==2?0:10,I==1?0xff9a2c:0xff8420,0xd9600f,0xffc062);
            const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Wood;const int Mark=M.B.Pos.Num();
            M.B.Tube(At+V(0,0,R[I]*.60),At+V(R[I]*.12,0,R[I]*1.0),R[I]*.17,R[I]*.10,0x7d9a4a,M.Lod==2?4:6,true);M.Firm(Mark,1,0);M.B.Surf=Keep;
        }
    }
    else for(int I=0;I<3;++I)
    {
        // Hami melons rest on clean white trays.
        const V At=Rad(I*2.1+.4,I?50:16,20);
        const ESurf Keep=M.B.Surf;M.B.Surf=ESurf::Paint;const int Mark=M.B.Pos.Num();
        M.B.Tube(At-V(0,0,20),At-V(0,0,14.5),22,24,White,M.Lod==0?14:8,true);M.Firm(Mark,1,0);M.B.Surf=Keep;
        Gourd(M,At,V(30,22,21),I*47.,0,0xd9cf58,0x86ad46,0xfbf3c6);
        if(M.Lod<2)M.Petal(At+V(0,0,19),V(.5,.2,1).GetSafeNormal(),V(1,0,0),10,2.6,0x8fae4c,0xb9d066,0);
    }
}

// ---------------------------------------------------------------- field

void SoilBed(Batch& M,bool Damp,int Seed,double Far=219.)
{
    // Six machine-made ridges with crumbly shoulders.
    constexpr int NX=18;
    const C High=Damp?Wet:Dry,Low=Damp?WetLow:DryLow;
    TArray<double> Ys;Ys.Add(-219);
    for(int I=0;I<6;++I)for(double D:{-31.,-22.,-13.,0.,13.,22.})Ys.Add(RidgeY(I)+D);
    Ys.Add(RidgeY(5)+31);Ys.Add(219);
    auto Height=[&](double X,double Y)
    {
        const double Row=(Y+170.)/68.,Near=FMath::Abs(Row-FMath::RoundToDouble(Row))*68.;
        const bool In=Row>-.5&&Row<5.5;
        const double Up=In?1.-FMath::SmoothStep(9.,30.,Near):0.;
        const double End=1.-FMath::Max(FMath::SmoothStep(192.,212.,-X),FMath::SmoothStep(Far-27.,Far-7.,X));
        return 3.+(RidgeTop-3.)*Up*End+(Noise(int(X*.31)+91,int(Y*.37)+77,Seed)-.5)*4.2;
    };
    const int Base=M.Pos.Num();const ESurf Keep=M.Surf;M.Surf=ESurf::Soil;
    for(int I=0;I<=NX;++I)for(int J=0;J<Ys.Num();++J)
    {
        const double X=-219.+(Far+219.)*I/NX,Y=Ys[J],H=Height(X,Y);
        const V N=V(Height(X-6,Y)-Height(X+6,Y),Height(X,Y-6)-Height(X,Y+6),12).GetSafeNormal();
        const double T=FMath::Clamp((H-3.)/(RidgeTop-3.),0.,1.);
        C K=Shade(Mix(Low,High,T),.90+.20*Noise(I,J,Seed+3));
        if(M.SeasonId==3)K=Mix(K,0xf1f6fa,.62*FMath::SmoothStep(.25,.80,Noise(I/2,J/2,Seed+9)*.55+(1.-T)*.55)); // snow stays in the furrows
        M.Vertex({X,Y,H},N,K);
        M.Col.Last().A=uint8(255*(.66+.34*T));
        if(I&&J){const int A=Base+(I-1)*Ys.Num()+J-1,D=Base+I*Ys.Num()+J-1;M.TriangleIndex(A,D,D+1);M.TriangleIndex(A,D+1,A+1);}
    }
    M.Surf=Keep;
}
void MulchFilm(Batch& M,double Y,int Seed,double Far=203.)
{
    const double Across[]={-30,-23,-14,0,14,23,30},Up[]={5,12,18.6,20.2,18.6,12,5};
    const int Base=M.Pos.Num();const ESurf Keep=M.Surf;M.Surf=ESurf::Paint;constexpr int NX=9;
    for(int I=0;I<=NX;++I)for(int J=0;J<7;++J)
    {
        const double X=-203.+(Far+203.)*I/NX,Slack=(Noise(I,J,Seed)-.5)*1.4;
        const V N(0,J<3?-.55:J>3?.55:0,1);
        M.Vertex({X,Y+Across[J]+Slack,Up[J]+Slack*.4},N.GetSafeNormal(),Mix(Film,0xe9eff1,J==3?.62:J==2||J==4?.30+.3*Noise(I,J,Seed+5):0.));
        if(I&&J){const int A=Base+(I-1)*7+J-1,D=Base+I*7+J-1;M.TriangleIndex(A,D,D+1);M.TriangleIndex(A,D+1,A+1);}
    }
    M.Surf=Keep;
}
bool OnFilm(int Type,int Row,int Id){return Type==Pumpkin||Type==Melon?Row%2==0:Type==Tomato?true:Type==Cotton?(Row+Id)%3==0:false;}

FSprig At(uint32 Id,double X,double Y,double Z,double Yaw,double Size,C Tint,bool Flat)
{
    FSprig Q;Q.Id=Id;Q.At=V(X,Y,Z);Q.Yaw=Yaw;Q.Size=V(Size);Q.Tint=RGB(Tint);Q.Flat=Flat;return Q;
}
}
int CropStage(int Type,int Growth)
{
    const double T=double(Growth)/(2.*GrowHours[FMath::Clamp(Type,0,5)]);
    return T>=1.?3:T>=.55?2:T>=.22?1:0;
}
// Sugar cane: a clump of jointed stalks taller than people, long blades that lean over at the top.
void CaneStand(FMaker& M)
{
    M.Tall=190;const int Count=M.Lod==2?4:M.Lod==1?6:8;
    for(int I=0;I<Count;++I)
    {
        const V Root=Rad(I*2.4,8+I*3.6,-2);const double H=M.Rnd(118,152),Yaw=M.Rnd(0,6.28);const V Top=Root+Rad(Yaw,H*.09,H);const bool Red=I%3==1;const C Low=Red?0xa8607a:0x9aa84a,High=Red?0xc98a7a:0xc2cf62;
        if(M.Lod==2){Stem(M,Root,Top,6.4,Low,High,.6);Stem(M,Root+V(3,-3,0),Top+V(3,-3,0),6.4,Shade(Low,.9),Shade(High,.92),.6);}
        else
        {
            const int Rows=M.Lod==0?6:3;TArray<V> Path;TArray<double> Rr;for(int J=0;J<=Rows;++J){Path.Add(FMath::Lerp(Root,Top,double(J)/Rows));Rr.Add(3.5-.7*J/Rows);}const ESurf Keep=M.B.Surf;M.Limb(Path,Rr,Low,High,6);M.B.Surf=Keep;
            if(M.Lod==0)for(int J=1;J<Rows;++J)M.Ball(Path[J],4.1,Shade(High,1.1),.6,M.Bend(Path[J].Z),.4);
        }
        const int Blades=M.Lod==2?4:M.Lod==1?5:7;for(int J=0;J<Blades;++J){const V From=FMath::Lerp(Root,Top,.62+.38*J/Blades);const double Up=M.Rnd(44,66);M.Blade(From,Yaw+J*2.4+M.Rnd(-.3,.3),Up,M.Rnd(30,46),M.Lod==2?10.:7.4,J%2?0x5f9f3a:0x6fae42,J%3?0x9ed558:0xb9e06a,M.Lod==0?5:M.Lod==1?4:3,.9,.34);}
    }
    static const FBladePaint Under={0x6f9a3c,{0x9ed558,0x84c351,0xbbe46c,0x74b64c}};Tuft(M,M.Lod==2?5:10,26,16,34,.5,4.4,Under,3,2,.6);
    for(int I=0;I<M.B.Pos.Num();++I)if(M.B.Pos[I].Z>7)M.B.UV[I].X=FMath::FloorToDouble(M.B.UV[I].X)+.9;   // only the feet take the colour of the soil
}

void GrowCrop(FShape& Out,uint32 Id,int Lod)
{
    FMaker M(Out,Id,Lod);const int Type=VariantOf(Id)/4,Stage=VariantOf(Id)%4;
    switch(Type)
    {
    case Grain:Wheat(M,Stage);break;
    case Carrot:CarrotTop(M,Stage);break;
    case Tomato:TomatoPlant(M,Stage);break;
    case Cotton:CottonPlant(M,Stage);break;
    case Pumpkin:Vine(M,Stage,true);break;
    case CaneCrop:CaneStand(M);break;
    default:Vine(M,Stage,false);break;
    }
}

void FieldPlot(Batch& M,const FTIPlace& B)
{
    const bool Damp=B.WaterDay>=0||B.Kind!=Field;
    const int Type=B.Kind==Field?B.Crop:FMath::Clamp(B.Crop,0,5);
    const auto Saved=M.Surf;const int Fine=M.Detail;
    // On a farm the back half of the lot is a paved yard with the barn.
    const double Far=B.Kind==Farm?Clay::Kit::FarmYard-8.:219.;
    SoilBed(M,Damp,B.Id,Far);
    for(int I=0;I<6;++I)if(OnFilm(Type,I,B.Id))MulchFilm(M,RidgeY(I),B.Id*7+I,Far-16.);
    M.Detail=0;
    // Low aluminium edging.
    M.Surf=ESurf::Metal;
    for(double S:{-1.,1.})M.Box({(Far-222.)*.5,S*222,0},{Far+227.,5,24},Alu);
    for(double X:{-222.,Far+3.})M.Box({X,0,0},{5,439,24},Alu);
    for(double X:{-222.,Far+3.})for(double Y:{-222.,222.})M.Box({X,Y,2},{10,10,30},0xbcc8cf);
    // Header pipe and drip lines.
    M.Surf=ESurf::Paint;
    M.Tube({-207,-196,13},{-207,196,13},3.4,3.4,White,8,true);
    for(int I=0;I<6;++I)
    {
        const double Y=RidgeY(I)+(Type==Grain?0:9);
        M.Box({-207,Y,16},{7,7,7},0x2f86e0);
        V Last(-203,Y,17);
        for(int J=1;J<=3;++J){const V Next(-203+J*(Far+189.)/3.,Y+(Noise(I,J,B.Id)-.5)*4.,(OnFilm(Type,I,B.Id)?21.4:RidgeTop+1.4));M.Tube(Last,Next,1.7,1.7,Hose,5,J==3);Last=Next;}
    }
    // Every other plot has the valve box and tap, some carry a soil sensor.
    if(B.Id%2==0)
    {
        M.Box({-198,205,10},{36,22,16},0x2f9e68);M.Box({-198,205,19},{38,24,3},0x3fbf7f);
        M.Tube({-172,206,0},{-172,206,56},2.6,2.6,0x3f8fe0,7,true);M.Tube({-174,206,50},{-160,206,50},2.4,2.1,0xc9d3d8,7,true);
        M.Tube({-160,206,51},{-160,206,44},2.1,2.3,0xc9d3d8,7,true);M.Box({-168,206,56},{12,3,2.4},0xff6b5b);
    }
    else if(B.Id%4==1&&B.Kind!=Farm)
    {
        M.Tube({203,-205,0},{203,-205,104},2,1.7,White,7,true);M.Box({203,-205,80},{9,12,17},White);M.Box({203,-198.7,82},{5,1,5},Teal);
        M.Box({201,-205,108},{22,30,2.4},0x27384c,FRotator(24,0,0));
    }
    // Plant labels at the street end of the rows.
    if(Type>=0)for(int I=0;I<6;I+=2)
    {
        const double Y=RidgeY(I)-15;
        M.Box({-187,Y,20},{1.6,2.6,26},White);M.Box({-188,Y,35},{2,19,12},White,FRotator(-12,0,0));M.Box({-189.4,Y,35},{1,14,6},Goods[Type].Shade,FRotator(-12,0,0));
    }
    // Trellis wires for tomatoes.
    if(Type==Tomato&&(B.Kind!=Field||CropStage(Type,B.Growth)>0))
    {
        M.Surf=ESurf::Metal;
        for(int I=0;I<6;++I)
        {
            const double End=FMath::Min(196.,Far-4.);
            for(double X:{-196.,End})M.Tube({X,RidgeY(I),4},{X,RidgeY(I),128},2.2,2.2,0xe9eef0,6,true);
            for(double Z:{76.,120.})M.Tube({-196,RidgeY(I),Z},{End,RidgeY(I),Z},.8,.8,0xf4f7f8,3,false);
        }
    }
    M.Detail=Fine;M.Surf=Saved;
    if(!M.Instanced){TArray<FSprig> List;PlantPlot(B,M.SeasonId,List);for(const auto& Q:List)Stamp(M,Q.Id,FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size),2);}
}

// ---------------------------------------------------------------- flower beds, windbreak, berries, park

static void KerbLine(Batch& M,TConstArrayView<P> Path,bool Closed,double Width,double Height,C K)
{
    M.Surf=ESurf::Stone;
    const int N=Path.Num();
    auto Side=[&](int I)
    {
        const P A=Path[Closed?(I+N-1)%N:FMath::Max(0,I-1)],D=Path[Closed?(I+1)%N:FMath::Min(N-1,I+1)];
        const P T=(D-A).GetSafeNormal();return P(-T.Y,T.X)*Width*.5;
    };
    for(int I=0;I<(Closed?N:N-1);++I)
    {
        const int J=(I+1)%N;const P A=Path[I]-Side(I),D=Path[I]+Side(I),E=Path[J]-Side(J),F=Path[J]+Side(J);
        M.Quad(V(D.X,D.Y,Height),V(F.X,F.Y,Height),V(E.X,E.Y,Height),V(A.X,A.Y,Height),K);
        M.Quad(V(E.X,E.Y,Height),V(E.X,E.Y,-12),V(A.X,A.Y,-12),V(A.X,A.Y,Height),Shade(K,.96));
        M.Quad(V(D.X,D.Y,Height),V(D.X,D.Y,-12),V(F.X,F.Y,-12),V(F.X,F.Y,Height),Shade(K,.93));
    }
}
static TArray<P> Rounded(double Half,double Corner)
{
    TArray<P> Q;const int Steps=5;
    const P Centers[]={P(Half-Corner,Half-Corner),P(-Half+Corner,Half-Corner),P(-Half+Corner,-Half+Corner),P(Half-Corner,-Half+Corner)};
    for(int I=0;I<4;++I)for(int J=0;J<=Steps;++J){const double A=(I+double(J)/Steps)*PI*.5;Q.Add(Centers[I]+P(FMath::Cos(A),FMath::Sin(A))*Corner);}
    return Q;
}
static void SoilFill(Batch& M,TConstArrayView<P> Path,double Height,C K)
{
    M.Surf=ESurf::Soil;
    for(int I=0;I<Path.Num();++I){const P& A=Path[I];const P& D=Path[(I+1)%Path.Num()];M.Tri(V(0,0,Height+5),V(A.X,A.Y,Height),V(D.X,D.Y,Height),K);}
}
void GardenPlot(Batch& M,const FTIPlace& B)
{
    const auto Saved=M.Surf;const int Look=B.Id&3;
    if(Look==0)
    {
        TArray<P> Ring;for(int I=0;I<28;++I)Ring.Add(P(FMath::Cos(I*2*PI/28),FMath::Sin(I*2*PI/28))*203.);
        SoilFill(M,Ring,7,0x6a4c38);KerbLine(M,Ring,true,13,19,White);
        TArray<P> Inner;for(int I=0;I<18;++I)Inner.Add(P(FMath::Cos(I*2*PI/18),FMath::Sin(I*2*PI/18))*62.);
        KerbLine(M,Inner,true,11,42,0xe6ebec);SoilFill(M,Inner,38,0x6a4c38);
    }
    else
    {
        const auto Edge=Rounded(209,Look==2?70:34);
        SoilFill(M,Edge,7,0x6a4c38);KerbLine(M,Edge,true,13,Look==3?15:19,White);
        if(Look==3)for(int I=0;I<3;++I)
        {
            // Raised boxes stepping up towards the back.
            const double X=-112+I*112.,H=26+I*17.;M.Surf=ESurf::Stone;
            M.Box({X,0,H*.5},{78,356,H},I%2?0xe3e8ea:White);M.Surf=ESurf::Soil;M.Box({X,0,H+.4},{66,344,3},0x6a4c38);
        }
    }
    // Two low garden lights.
    M.Surf=ESurf::Metal;
    for(double Y:{-1.,1.}){M.Tube({-224,Y*188,0},{-224,Y*188,40},3.2,3.2,0x46535d,8,true);M.Surf=ESurf::Glow;M.Tube({-224,Y*188,40},{-224,Y*188,49},4.4,4.4,0xfff0c4,8,true);M.Surf=ESurf::Metal;M.Tube({-224,Y*188,49},{-224,Y*188,52},5.2,5.2,0x46535d,8,true);}
    M.Surf=Saved;
    if(!M.Instanced){TArray<FSprig> List;PlantPlot(B,M.SeasonId,List);for(const auto& Q:List)Stamp(M,Q.Id,FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size),2);}
}
void GrovePlot(Batch& M,const FTIPlace& B)
{
    if(!M.Instanced){TArray<FSprig> List;PlantPlot(B,M.SeasonId,List);for(const auto& Q:List)Stamp(M,Q.Id,FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size),2);}
}
void OrchardPlot(Batch& M,const FTIPlace& B)
{
    // Berry rows: raised beds, drip line, white posts with bird-net wires, stacking crates.
    const auto Saved=M.Surf;const int Fine=M.Detail;M.Detail=0;
    for(int I=0;I<4;++I)
    {
        const double Y=-159+I*106.;
        M.Surf=ESurf::Soil;
        const int Base=M.Pos.Num();const double Across[]={-37,-24,0,24,37},Up[]={-3,11,15,11,-3};
        for(int J=0;J<=10;++J)for(int K=0;K<5;++K)
        {
            const double X=-198+J*39.6,Taper=J==0||J==10?.35:1.;
            M.Vertex({X,Y+Across[K],Up[K]*Taper},V(0,Across[K]*.016,1).GetSafeNormal(),Shade(0x7a5236,.90+.2*Noise(J,K,B.Id+I)));
            if(J&&K){const int A=Base+(J-1)*5+K-1,D=Base+J*5+K-1;M.TriangleIndex(A,D,D+1);M.TriangleIndex(A,D+1,A+1);}
        }
        M.Surf=ESurf::Paint;M.Tube({-204,Y+15,15},{196,Y+15,15},1.7,1.7,Hose,5,true);
        M.Surf=ESurf::Metal;
        const double Last_=I==3?92.:206.; // the last row stops at the packing hut
        for(double X:{-206.,I==3?-57.:0.,Last_}){M.Tube({X,Y,-6},{X,Y,116},2.6,2.4,0xeef2f3,7,true);M.Box({X,Y,104},{4,46,4},0xeef2f3);}
        for(double Q:{-21.,21.})M.Tube({-206,Y+Q,106},{Last_,Y+Q,106},.8,.8,0xf7fafa,3,false);
    }
    M.Surf=ESurf::Paint;M.Tube({-210,-178,12},{-210,190,12},3.4,3.4,White,8,true);
    for(int I=0;I<2;++I)
    {
        // Plastic picking crates.
        const V O(-226+I*4.,-206+I*6.,I*23.);const C K=I?0x3d8bff:0xff6b5b;
        M.Box(O+V(0,0,3),{38,54,5},Shade(K,.85));for(double S:{-1.,1.}){M.Box(O+V(S*18,0,14),{4,54,20},K);M.Box(O+V(0,S*26,14),{40,4,20},Shade(K,1.05));}
        if(I)for(int J=0;J<8;++J)M.Oval(O+V((J%2-.5)*15,(J/2-1.5)*12,19+J%3),V(7,7,6),Mix(Goods[Berry].Shade,0xffffff,J%3*.10),6,3);
    }
    M.Detail=Fine;M.Surf=Saved;
    if(!M.Instanced){TArray<FSprig> List;PlantPlot(B,M.SeasonId,List);for(const auto& Q:List)Stamp(M,Q.Id,FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size),2);}
}
void ParkPlot(Batch& M,const FTIPlace& B)
{
    // Light paving: a round place, a path to the street, a path through.
    const auto Saved=M.Surf;const int Fine=M.Detail;
    const C Pave=0xd3d9da,Line=0xf1f4f4;
    M.Surf=ESurf::Stone;
    for(int I=0;I<24;++I)
    {
        const double A=I*2*PI/24,D=(I+1)*2*PI/24;
        M.Quad(Rad(A,104,5),Rad(D,104,5),Rad(D,56,5.4),Rad(A,56,5.4),Shade(Pave,I%2?1.02:.97));
        M.Quad(Rad(A,56,5.6),Rad(D,56,5.6),Rad(D,47,5.6),Rad(A,47,5.6),Teal);
        M.Tri({0,0,5.4},Rad(A,47,5.4),Rad(D,47,5.4),I%2?Line:Pave);
        M.Quad(Rad(D,104,5),Rad(A,104,5),Rad(A,107,-9),Rad(D,107,-9),0xb4bdc0);
    }
    M.Detail=0;
    for(int I=0;I<3;++I)M.Box({-124.-I*48.,0,-1.},{45,88,12},Shade(Pave,I%2?1.02:.97));
    for(int I=0;I<3;++I)M.Box({0,124.+I*48.,-1.},{88,45,12},Shade(Pave,I%2?1.02:.97));
    M.Detail=Fine;
    M.Bench({66,-128,2},.80);
    {
        const auto F=M.Frame;M.Local({128,40,2},FRotator(0,-90,0),.80);M.Bench(V::ZeroVector,1.);M.Frame=F;
    }
    // Slim lamp and a bin.
    M.Surf=ESurf::Metal;M.Tube({-96,86,0},{-96,86,214},3.4,2.6,0x46535d,8,true);M.Box({-84,86,214},{44,11,5},0x46535d);M.Surf=ESurf::Glow;M.Box({-78,86,210.5},{28,8,2.4},0xfff3d2);
    M.Surf=ESurf::Paint;M.Tube({-104,-78,2},{-104,-78,44},12,13,0x2f9e68,12,false);M.Tube({-104,-78,44},{-104,-78,49},14,12,0xf4f6f6,12,true);
    M.Surf=Saved;
    if(!M.Instanced){TArray<FSprig> List;PlantPlot(B,M.SeasonId,List);for(const auto& Q:List)Stamp(M,Q.Id,FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size),2);}
}

void ExportPlot(Batch& M,const FTIPlace& B){if(M.Instanced)return;TArray<FSprig> List;PlantPlot(B,M.SeasonId,List);for(const auto& Q:List)Stamp(M,Q.Id,FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size),2);}

// Slides a plant inwards until its crown stays on its own lot.
static void Settle(FSprig& Q)
{
    constexpr double Lot=246.;
    const FTransform Turned(FRotator(0,Q.Yaw,0),FVector::ZeroVector,Q.Size);
    FBox Box(ForceInit);for(const V& X:Cached(Q.Id,2).B.Pos)Box+=Turned.TransformPosition(X);
    for(int A=0;A<2;++A)
        Q.At[A]=Box.GetSize()[A]>Lot*2?-(Box.Min[A]+Box.Max[A])*.5:FMath::Clamp(Q.At[A],-Lot-Box.Min[A],Lot-Box.Max[A]);
}
void PlantPlot(const FTIPlace& B,int Term,TArray<FSprig>& Out)
{
    FRandomStream R(B.Id*977+B.Cell.X*31+B.Cell.Y*17);
    auto Rnd=[&](double A,double Z){return FMath::Lerp(A,Z,double(R.FRand()));};
    const int K=B.Kind;
    if(B.Hours>0&&!B.Upgrade)return;
    if(K==Field||K==Farm||K==Greenhouse)
    {
        const bool Auto=K!=Field;
        if(B.Crop<0&&!Auto)return;
        const int Type=FMath::Clamp(B.Crop,0,5);
        const int Grown=CropStage(Type,B.Growth);
        const double T=Auto?1.:FMath::Min(1.,double(B.Growth)/(2.*GrowHours[Type]));
        constexpr double From[]={0,.22,.55,1.,1.01};
        // Plants keep growing a little inside every stage.
        const double Within=Auto||Grown==3?1.:FMath::FloorToDouble(4.*(T-From[Grown])/(From[Grown+1]-From[Grown]))/4.;
        const bool Damp=B.WaterDay>=0||Auto;
        const int PerRow[]={9,7,5,5,2,3};
        for(int I=0;I<6;++I)
        {
            const bool Vines=Type>=Pumpkin;
            if(Vines&&I%2)continue;
            const int Stage=Auto?(I<3?3:2):Grown;
            const int N=PerRow[Type];
            for(int J=0;J<N;++J)
            {
                const double Pitch=Type==Grain?43.:Type==Carrot?57.:Type==Pumpkin?196.:Type==Melon?130.:80.;
                double X=(J-(N-1)*.5)*Pitch+Rnd(-4,4),Y=RidgeY(I)+(Vines?26:0)+Rnd(-3,3);
                if(Vines)X+=(I%4?18:-14);
                if(K==Farm&&X>Clay::Kit::FarmYard-30){R.FRand();R.FRand();continue;}
                const double Size=(Auto||Stage==3?1.:FMath::Lerp(.80,1.06,Within))*Rnd(.93,1.08);
                const bool Bagged=OnFilm(Type,I,B.Id);
                auto Q=At(CropKey(Type,Stage),X,Y,Bagged?20.:RidgeTop-1.,Type==Grain?Rnd(-9,9):Rnd(0,360),Size,Bagged?Film:Damp?Wet:Dry,true);
                if(Type==Grain)Q.Size.Y*=1.22;
                Out.Add(Q);
            }
        }
        return;
    }
    if(K==CoconutGrove)
    {
        // Three palms, then four, then five. The hut and the heaps keep their corner free, see PalmGrove() in IslandBuildings_Fields.cpp.
        const double Y=(B.Cell.X+B.Cell.Y)&1?1:-1;const V Spots[]={V(150,-Y*130,0),V(-60,-Y*168,0),V(-168,Y*158,0),V(16,-Y*30,0),V(196,-Y*20,0)};
        for(int I=0;I<FMath::Min(5,2+FMath::Clamp(B.Level,1,3));++I)Out.Add(At(TreeKey(ESpecies::Palm,I+B.Id,Term),Spots[I].X+Rnd(-10,10),Spots[I].Y+Rnd(-10,10),-2,Rnd(0,360),Rnd(.66,.80),0xffffff,false));
        for(int I=0;I<4;++I)Out.Add(At(Key(EPlant::Shrub,(I+B.Id)&3,Term),I<2?214:-206+I*30,Y*(I<2?-196+I*90:-214),-2,Rnd(0,360),Rnd(.7,.9),0xffffff,false));
        for(auto& Q:Out)Settle(Q);
        return;
    }
    if(K==CaneField)
    {
        // Rows with a lane between them. Clumps close up with the levels.
        const double Y=(B.Cell.X+B.Cell.Y)&1?1:-1;const int N=FMath::Clamp(B.Level,1,3),PerRow=N+6;const double Rows[]={-206,-150,-94,-38,172,222};
        for(int J=0;J<(N>1?6:5);++J)for(int I=0;I<PerRow;++I){const double X=-212+424.*(I+.5)/PerRow;if(J>3&&N>1&&X>70)continue;Out.Add(At(CropKey(CaneCrop,3),X+Rnd(-7,7),Y*Rows[J]+Rnd(-6,6),4,Rnd(0,360),Rnd(.90,1.08)*(N>1?1.04:.96),Dry,true));}
        for(auto& Q:Out)Settle(Q);
        return;
    }
    if(K==Garden)
    {
        static const int Scheme[5][3]={{0,1,3},{2,7,1},{4,2,1},{6,1,5},{3,0,1}};
        const auto& Tone=Scheme[(B.Id/4+B.Style)%5];const int Look=B.Id&3;
        auto Mound=[&](double X,double Y,double Z,int Colour,double Size=1.){Out.Add(At(Key(EPlant::Bedding,Colour,Term),X,Y,Z,Rnd(0,360),Size*Rnd(.94,1.07),0xffffff,true));};
        if(Look==0)
        {
            for(int Ring=0;Ring<3;++Ring){const double D=172-Ring*41.;const int N=int(2*PI*D/43.);for(int I=0;I<N;++I){const V O=Rad(I*2*PI/N+Ring*.2,D);Mound(O.X,O.Y,8,Tone[Ring]);}}
            Out.Add(At(TreeKey(Term==1?ESpecies::Palm:ESpecies::Cherry,B.Id/4,Term,true),0,0,38,Rnd(0,360),.50,0xffffff,true));
            for(int I=0;I<5;++I){const V O=Rad(I*1.257,40);Mound(O.X,O.Y,39,Tone[0],.85);}
        }
        else if(Look==1)
        {
            for(int I=0;I<9;++I)for(int J=0;J<9;++J){const double X=(I-4)*44.,Y=(J-4)*44.;if(FMath::Abs(X)+FMath::Abs(Y)>300)continue;Mound(X+Rnd(-3,3),Y+Rnd(-3,3),8,Tone[((I+J)/2)%3]);}
            for(double X:{-1.,1.})for(double Y:{-1.,1.})Out.Add(At(Key(EPlant::Shrub,3,Term),X*170,Y*170,6,Rnd(0,360),.92,0xffffff,true));
        }
        else if(Look==2)
        {
            for(int I=0;I<9;++I)for(int J=0;J<8;++J){const double X=(I-4)*43.-6,Y=(J-3.5)*46.;if(X>132||P(X,Y).Size()>238)continue;const double Wave=(X+190.+34.*FMath::Sin(Y*.021+B.Id))/98.;Mound(X+Rnd(-3,3),Y+Rnd(-3,3),8,Tone[FMath::Clamp(int(Wave),0,2)]);}
            for(int I=0;I<3;++I)Out.Add(At(Key(EPlant::Hedge,1,Term),176,(I-1)*122.,6,90,.95,0xffffff,true));
        }
        else for(int I=0;I<3;++I)
        {
            const double X=-112+I*112.,Z=29+I*17.;
            for(int J=0;J<8;++J)
            {
                const double Y=(J-3.5)*43.;
                if(I==2)Out.Add(At(Key(J%2?EPlant::Bloom:EPlant::Tall,3,Term==3?1:Term),X,Y,Z,Rnd(0,360),.82,0x6a4c38,true));
                else for(double D:{-16.,16.})Mound(X+D,Y+Rnd(-3,3),Z,Tone[(I+J/4)%3],.80);
            }
        }
        return;
    }
    if(K==Grove)
    {
        // Two staggered lines of wind trees, shrubs in between. The wild ground cover follows by itself.
        const V Spots[]={V(-128,-132,0),V(-118,22,0),V(-134,158,0),V(66,-62,0),V(78,96,0),V(108,-176,0)};
        for(int I=0;I<6;++I)
        {
            const int Pick=(I+B.Id)%5;const ESpecies Kind=Pick==1?ESpecies::Camphor:Pick==3?ESpecies::Birch:ESpecies::Pine;
            Out.Add(At(TreeKey(Kind,I+B.Id,Term),Spots[I].X+Rnd(-14,14),Spots[I].Y+Rnd(-14,14),-2,Kind==ESpecies::Pine?25.8-B.Turn*90.+Rnd(-16,16):Rnd(0,360),Kind==ESpecies::Pine?Rnd(.70,.82):Rnd(.58,.66),0xffffff,false));
        }
        for(int I=0;I<7;++I){const V O=Rad(I*2.4+.8,70+I*21.);Out.Add(At(Key(EPlant::Shrub,(I+B.Id)&3,Term),O.X*.92,O.Y*.92,-2,Rnd(0,360),Rnd(.75,1.05),0xffffff,false));}
        for(auto& Q:Out)Settle(Q);
        return;
    }
    if(K==Orchard)
    {
        for(int I=0;I<4;++I)for(int J=0;J<(I==3?4:5);++J)
            Out.Add(At(Key(EPlant::Berry,Term==3||(I*5+J+B.Id)%6==5?1:0,Term),-164+J*82.+Rnd(-4,4),-159+I*106.+Rnd(-3,3),12,Rnd(0,360),Rnd(.62,.72),0xffffff,true));
        return;
    }
    if(K==Park)
    {
        const ESpecies Shade[]={ESpecies::Camphor,ESpecies::Cherry,ESpecies::Camphor};
        const V Spots[]={V(158,158,0),V(-158,-160,0),V(164,-150,0)};
        for(int I=0;I<3;++I)Out.Add(At(TreeKey(Shade[(I+B.Id)%3],I+B.Id,Term,true),Spots[I].X,Spots[I].Y,-2,Rnd(0,360),Rnd(.64,.72),0xffffff,false));
        for(int I=0;I<3;++I)Out.Add(At(Key(EPlant::Hedge,I==1?1:0,Term),226,(I-1)*126.,-1,90,.96,0xffffff,false));
        const int Colour=(B.Id*3)&7;
        for(int I=2;I<9;++I){const V O=Rad(2.35+I*.135,132+I%2*26.);Out.Add(At(Key(EPlant::Bedding,I%2?Colour:1,Term),O.X,O.Y,-1,Rnd(0,360),Rnd(.86,1.),0xffffff,false));}
        for(int I=0;I<7;++I){const V O=Rad(5.05+I*.15,134+I%2*26.);Out.Add(At(Key(EPlant::Bedding,I%2?1:(Colour+3)&7,Term),O.X,O.Y,-1,Rnd(0,360),Rnd(.86,1.),0xffffff,false));}
        for(auto& Q:Out)Settle(Q);
    }
}
}
