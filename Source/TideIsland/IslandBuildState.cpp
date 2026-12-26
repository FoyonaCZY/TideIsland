#include "IslandBuildState.h"
#include "IslandSim.h"

namespace Tide::Clay::Kit
{
double Rise(FSite& S,const FBlock& Q)
{
    Batch& M=S.M;double Z=Q.Lo.Z;const double W=Q.Hi.Y-Q.Lo.Y,D=Q.Hi.X-Q.Lo.X;
    for(int I=0;I<Q.Floors;++I)
    {
        const double High=I?Q.High:Q.First;if(!S.Done()&&I&&Z>S.Cut-8)break;
        FMass B(V(Q.Lo.X,Q.Lo.Y,Z),V(Q.Hi.X,Q.Hi.Y,Z+High+(I==Q.Floors-1?Q.Over:0)),I?Q.Skin2:Q.Skin,I?Q.Wall2:Q.Wall,Q.Frame);B.Round=Q.Round;B.Skip=Q.Skip;if(!I){B.Band=Q.Band;B.BandPaint=Q.BandPaint;}
        const double Sill=Q.Sill,Tall=FMath::Min(Q.Tall,High-Sill-12);
        if(!I&&Q.Own)B.Holes[Front]=Q.Ground;
        else for(int J=0;J<Q.Across;++J)B.Holes[Front].Add({Q.Lo.Y+W*(J+.5)/Q.Across,Sill,W/Q.Across*Q.Share,Tall,Q.Kind});
        for(int J=0;J<Q.Rear;++J)B.Holes[Back].Add({Q.Lo.Y+W*(J+.5)/Q.Rear,FMath::Max(Sill,30.),FMath::Min(W/Q.Rear*Q.Share,84.),FMath::Min(Tall,64.),EHole::Window});
        for(int Side:{Left,Right})for(int J=0;J<Q.Deep;++J)B.Holes[Side].Add({Q.Lo.X+D*(J+.5)/Q.Deep,Sill,FMath::Min(D/Q.Deep*Q.Share,130.),Tall,Q.Kind});
        for(int Side=0;Side<4;++Side)if(Q.Skip>>Side&1)B.Holes[Side].Reset();
        Raise(S,B);Z+=High;
        if(S.Done()&&Q.Belt&&I<Q.Floors-1){const FSkin Shell(M,ESurf::Plastic);Loop(M,V(Q.Lo.X,Q.Lo.Y,Z-5),V(Q.Hi.X,Q.Hi.Y,Z+4),Q.Round,2.6,1,Q.Belt,Q.Belt);}
    }
    const double Top=Q.Lo.Z+Q.First+(Q.Floors-1)*Q.High;
    if(Q.Roofed)Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),V(Q.Hi.X,Q.Hi.Y,Top+Q.Over),FMath::Max(5.,Q.Over),Q.Floors>1?Q.Wall2:Q.Wall,Q.Rim?Q.Rim:Q.Belt?Q.Belt:S.Look.Rim,Q.Deck,Q.Round);
    return Top;
}
void SlabRoof(FSite& S,V Lo,V Hi,double Out,double Thick,double Round,C Edge,C Top)
{
    if(S.Stage<2)return;Batch& M=S.M;const V A(Lo.X-Out,Lo.Y-Out,Lo.Z),B(Hi.X+Out,Hi.Y+Out,Lo.Z+Thick);
    {const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);RoundBox(M,A,B,Round,3,Edge,Top,4);}FlatTop(S,A,B,Round,Mix(Edge,Top,.35));
    if(S.Done()&&S.Place.Online&&S.Trace){const FSkin Shine(M,ESurf::Glow);Loop(M,V(A.X,A.Y,Lo.Z-3),V(B.X,B.Y,Lo.Z+.5),Round,-5,9,S.Trace,S.Trace);}
}
void GlassDome(FSite& S,V At,double R,double High,int Ribs,C Rim)
{
    Batch& M=S.M;if(S.Stage<2)return;constexpr int Rows=6;auto Q=[&](double A,double T,double Off){return At+Rad(A,FMath::Cos(T*PI*.5)*(R+Off),12+FMath::Sin(T*PI*.5)*(High+Off));};
    {const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);Lathe(M,At,{{R+12,-4,White},{R+12,8,White},{R+8,12,White},{R-4,12,White}},28);}
    if(S.Done()){const FSkin Clear(M,ESurf::Glass);TArray<FTurn,TInlineAllocator<10>> T;for(int I=0;I<=Rows;++I){const double A=double(I)/Rows;T.Add({FMath::Max(.0,FMath::Cos(A*PI*.5)*R),12+FMath::Sin(A*PI*.5)*High,Mix(Shade(Pane,.86),0xd9f2fa,A)});}Lathe(M,At,T,28);}
    const FSkin Metal0(M,S.Done()?ESurf::Plastic:ESurf::Metal);const C K=S.Done()?C(White):C(Steel);
    for(int I=0;I<Ribs;++I){TArray<V,TInlineAllocator<10>> Path;for(int J=0;J<=Rows;++J)Path.Add(Q(I*2*PI/Ribs,FMath::Min(.965,double(J)/Rows),1.5));Pipe(M,Path,FMath::Clamp(R*.032,2.2,4.4),K,4);}
    for(double T:{.24,.52}){TArray<V,TInlineAllocator<34>> Ring;const int Seg=S.Done()?28:14;for(int I=0;I<=Seg;++I)Ring.Add(Q(I*2*PI/Seg,T,1));Pipe(M,Ring,FMath::Clamp(R*.024,1.8,3.2),K,4);}
    if(!S.Done())return;
    {const FSkin Shine(M,ESurf::Glow);Lathe(M,At,{{R+9,9,LampWarm},{R+3,13,LampWarm}},28);}
    const double Top=12+High;Lathe(M,At,{{R*.20,Top-6,White},{R*.21,Top+3,Rim},{R*.12,Top+8,Rim},{0,Top+9,Rim}},16);
}
void HeliPad(FSite& S,V At,double R,double High)
{
    // Steel legs, a round deck with its letter, lamps along the rim.
    if(!S.Done())return;Batch& M=S.M;const FSpot Spot(M,At);{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<8;++I){Rod(M,Rad(I*PI/4,R*.74),Rad(I*PI/4,R*.80,High),3.4,Steel,5);Rod(M,Rad(I*PI/4,R*.74,4),Rad((I+1)*PI/4,R*.80,High),2,Steel,4);}}
    const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(0,0,High),{{R*.97,0,Steel},{R+3,4,White},{R+3,9,White},{R-2,11,0x46636a},{0,11,0x46636a}},32);Lathe(M,V(0,0,High+.8),{{R*.82,11,LineYellow},{R*.75,11,LineYellow}},32);
    const double U=R*.0052;for(double E:{-1.,1.})Soft(M,V(0,E*34*U,High+12.4),V(104*U,18*U,1),White,FRotator::ZeroRotator,.3);Soft(M,V(0,0,High+12.4),V(18*U,60*U,1),White,FRotator::ZeroRotator,.3);
    for(int I=0;I<10;++I)S.Blink(Rad(I*PI/5,R+1,High+13),4,I%2?0x8ff5dc:0xffe2a0,I*.1);
}
void Helicopter(Batch& M,V At,double Yaw,C K,C Stripe,double Blades)
{
    // Stands on skids, nose towards -X.
    const FSpot Spot(M,At,Yaw);
    {
        const FSkin Paint0(M,ESurf::Plastic);Worm(M,Curve({{V(-66,0,40),6,K},{V(-54,0,42),26,K},{V(-14,0,50),36,K},{V(26,0,54),31,K},{V(58,0,62),13,K},{V(122,0,74),6.5,K},{V(140,0,78),3,K}},2),12,V(1,.92,1));
        Soft(M,V(134,0,94),{26,5,38},Stripe,FRotator(-16,0,0),2);Soft(M,V(118,0,74),{16,46,4},Stripe,FRotator::ZeroRotator,1.4);for(double E:{-1.,1.}){Soft(M,V(6,E*31,42),{74,4,12},Stripe,FRotator(-3,0,0),1.6);}
        for(double E:{-1.,1.}){Pipe(M,{V(-62,E*30,9),V(-52,E*30,4),V(44,E*30,4)},3,Ink,5);for(double X:{-26.,26.})Rod(M,V(X,E*30,4),V(X,E*18,28),2.4,Ink,4);}
        Lathe(M,V(0,0,80),{{16,0,Shade(K,.95)},{13,10,Shade(K,.95)},{4,12,Ink},{4,24,Ink},{8,25,Steel},{8,29,Steel},{0,30,Steel}},10);
        for(int I=0;I<4;++I){const double A=Blades+I*PI*.5+.4;const V D=Rad(A),W=Rad(A+PI*.5,5);Face(M,V(0,0,107)+D*8-W,V(0,0,105)+D*112-W,V(0,0,105)+D*112+W,V(0,0,107)+D*8+W,Slate);Face(M,V(0,0,106)+D*8+W,V(0,0,104)+D*112+W,V(0,0,104)+D*112-W,V(0,0,106)+D*8-W,Ink);}
        for(int I=0;I<2;++I)Rod(M,V(138,6,82)+V(FMath::Cos(Blades+I*PI*.5),0,FMath::Sin(Blades+I*PI*.5))*19,V(138,6,82)-V(FMath::Cos(Blades+I*PI*.5),0,FMath::Sin(Blades+I*PI*.5))*19,1.8,Ink,4);
    }
    const FSkin Clear(M,ESurf::Glass);M.Oval(V(-44,0,56),V(25,25,21),Pane,12,7);
}
void Trees(FSite& S)
{
    if(!S.Done()||S.M.Instanced)return;TArray<Flora::FSprig> List;Flora::LotTrees(S.Place,S.M.SeasonId,List);for(const auto& Q:List)Flora::Stamp(S.M,Q.Id,FTransform(FRotator(0,Q.Yaw,0),Q.At,Q.Size),1);
}
void Tree(FSite& S,V At,double Size,Flora::ESpecies What,int Shape,int Lod)
{
    if(!S.Done())return;Flora::Stamp(S.M,Flora::TreeKey(What,Shape,S.M.SeasonId,What!=Flora::ESpecies::Palm),FTransform(FRotator(0,Shape*83+S.Seed%360,0),At,V(Size)),Lod);
}
void Trough(Batch& M,V At,double Long,double Yaw,C K,int Seed,C Flower)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Shell(M,ESurf::Concrete);Soft(M,V(0,0,12),V(Long,26,24),K,FRotator::ZeroRotator,3);}Band(M,V(-Long*.5,-13,24),V(Long*.5,13,0),3,{P(-4,.2),P(-3.4,1.6),P(1.2,1.6),P(1.2,-2.4),P(0,-3)},Shade(K,1.04));Clipped(M,V(-Long*.5+5,0,22),V(Long*.5-5,0,22),20,18,Seed);
    if(Flower){const FSkin Leaf(M,ESurf::Leaf,.08);const int N=int(Long/17);for(int I=0;I<N;++I)Spark(M,V(-Long*.5+10+(Long-20)*(I+.5)/N,(Noise(I,1,Seed)-.5)*15,41+Noise(I,2,Seed)*3),4.4,I%3==2?C(White):Flower);}
}
void LampPost(FSite& S,V At,double High,double Yaw,C K)
{
    Batch& M=S.M;const FSpot Spot(M,At,Yaw);{
        // Flange with four nuts, a thicker foot with the hatch for the cable, an arm that is bent and not broken, a flat head with fins.
        const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{10,0,Shade(K,.8)},{10,2.4,Shade(K,.86)},{5.6,3,Shade(K,.86)},{4.8,5,K},{4.6,34,K},{3.4,38,K},{2.7,High,K}},12);for(int I=0;I<4;++I)Lathe(M,Rad(PI*.25+I*PI*.5,7.6,2.2),{{1.5,0,Steel},{1.5,1.8,Steel},{0,2.2,Steel}},6);Pillow(M,FFace{V(-4.5,0,0),V(0,-1,0),V(-1,0,0)},-2,2,14,27,0,.7,.4,Shade(K,.84));
        Pipe(M,{V(0,0,High-3),V(-4,0,High+6),V(-22,0,High+7.4)},2.4,K,8);Soft(M,V(-32,0,High+6.6),{34,13,4.4},K,FRotator::ZeroRotator,1.8);for(int I=0;I<4;++I)Soft(M,V(-24-I*4.4,0,High+9.4),{1.4,10,1.8},Shade(K,.9),FRotator::ZeroRotator,.4);
    }
    {const FSkin Shine(M,ESurf::Glow);Soft(M,V(-31,0,High+2.6),{24,9,2},0xfff2d6,FRotator::ZeroRotator,.8);}S.Lamp(V(-34,0,High-20),0xfff0d2,.9);
}
void NoticeBoard(Batch& M,V At,double Yaw,C K,int Seed)
{
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V(0,E*48,50),{7,7,100},K,FRotator::ZeroRotator,1.6);Soft(M,V(0,0,70),{7,98,62},0xd9b383,FRotator::ZeroRotator,1.6);Soft(M,V(0,0,106),{22,112,6},K,FRotator::ZeroRotator,2);
    for(double E:{-1.,1.}){Soft(M,V(0,E*48,3),{13,13,6},Shade(Concrete,1.05),FRotator::ZeroRotator,2);Soft(M,V(0,E*48,101),{9,9,4},Shade(K,.9),FRotator::ZeroRotator,1);}for(int D:{Front,Back})Frame(M,SideOf(V(-3.5,-49,39),V(3.5,49,101),D),1,97,1,61,3,0,2.2,.7,K);constexpr C Notes0[]={0xffffff,0xffd65a,0xff9ebb,0x8ccbf2,0xbfe6da,0xff8a75};
    for(int Side=0;Side<2;++Side){const FFace F=SideOf(V(-3.5,-49,39),V(3.5,49,101),Side?Back:Front);for(int I=0;I<9;++I){const double A=12+I%5*17+Noise(I,1,Seed)*5,Z=I<5?36:9;const double Wi=11+Noise(I,2,Seed)*4,Hi0=14+Noise(I,3,Seed)*6;const C Paper=Notes0[(I*2+Seed+Side)%6];PlateOn(M,F,A,A+Wi,Z,Z+Hi0,.8+I*.05,Paper);for(int J=0;J<3;++J)PlateOn(M,F,A+2,A+Wi-2-J*1.4,Z+3+J*3.4,Z+4.2+J*3.4,1.1+I*.05,Shade(Paper,.7));Ball(M,F.At(A+Wi*.5,Z+Hi0-1.6,1.6),V(1.1),I%2?C(Coral):C(Azure),6,4);}}
}
void Kiosk(Batch& M,V At,double Yaw,C K,int Icon)
{
    const FSpot Spot(M,At,Yaw);const V Lo(-7,-24,0),Hi(7,24,128);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,5,3,K,Shade(K,1.04));RoundBox(M,V(-11,-28,-3),V(11,28,3.4),5,1.4,Shade(Concrete,1.06),Shade(Concrete,1.12));Band(M,Lo,V(Hi.X,Hi.Y,0),5,{P(-.4,12),P(1.2,11.4),P(1.2,3),P(-.4,3)},Shade(K,.74));Band(M,V(Lo.X,Lo.Y,69),V(Hi.X,Hi.Y,0),5,{P(-.4,.7),P(.5,.4),P(.5,-.4),P(-.4,-.7)},Shade(K,.7));}
    const FSkin Shine(M,ESurf::Glow);for(int D:{Front,Back}){const FFace F=SideOf(Lo,Hi,D);Pillow(M,F,4,44,74,122,0,1.6,3,White);SignIcon(M,F,24,98,2.2,34,Icon,K);for(int I=0;I<3;++I)PlateOn(M,F,8,40-I*7,54-I*11,59-I*11,.8,Mix(K,White,.6));}
}
void PicketFence(Batch& M,V A,V B,double High,C K)
{
    const FSkin Metal0(M,ESurf::Plastic);const double Len=(B-A).Size();const int N=FMath::Max(2,FMath::RoundToInt(Len/19));const V D=(B-A).GetSafeNormal();const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
    for(int I=0;I<=N;++I){const bool Post=I%6==0||I==N;Soft(M,FMath::Lerp(A,B,double(I)/N)+V(0,0,High*(Post?.55:.48)),V(Post?9:5,Post?9:5,High*(Post?1.1:.92)),K,FRotator(0,Yaw,0),1.6);if(Post)Soft(M,FMath::Lerp(A,B,double(I)/N)+V(0,0,High*1.12),V(12,12,3),Shade(K,1.03),FRotator(0,Yaw,0),1.2);}
    for(double Z:{.28,.76})Soft(M,(A+B)*.5+V(0,0,High*Z),V(Len,4,5),Shade(K,.96),FRotator(0,Yaw,0),1);
}

// ---------------------------------------------------------------- signs

void GiantCap(Batch& M,V At,double Size,double Yaw,C K,C Tassel)
{
    // Mortarboard, a little tipped.
    const FSpot Spot(M,At,FRotator(-9,Yaw,5),Size);const FSkin Shine(M,ESurf::Glow);
    Lathe(M,V::ZeroVector,{{0,0,Shade(K,.8)},{56,0,Shade(K,.8)},{60,6,K},{62,40,K},{56,52,K}},20,V(1,1.05,1));Loop(M,V(-61,-64,3),V(61,64,13),60,2,1,Tassel,Tassel);
    Soft(M,V(0,0,56),{168,168,11},Shade(K,1.06),FRotator(0,45,0),3);Ball(M,V(0,0,64),V(8,8,5),Tassel,10,5);
    Pipe(M,{V(0,0,66),V(-40,26,65),V(-78,48,62),V(-86,54,46),V(-87,55,22)},3.4,Tassel,6);Lathe(M,V(-87,55,-18),{{12,0,Shade(Tassel,.94)},{10,24,Tassel},{5,32,Tassel},{7,38,Tassel},{0,42,Tassel}},10);
}
void GiantHelmet(Batch& M,V At,double Size,double Yaw,C K,C Crest)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    Lathe(M,V::ZeroVector,{{62,4,Shade(K,.8)},{84,2,Shade(K,.9)},{87,7,K},{66,14,K},{60,20,K}},24,V(1.22,1,1));M.Oval(V(4,0,18),V(74,60,74),K,22,11);
    Worm(M,Curve({{V(-68,0,42),5,Crest},{V(-44,0,82),9,Crest},{V(4,0,100),11,Crest},{V(50,0,84),9,Crest},{V(76,0,44),5,Crest}},3),8,V(1,.7,1));
    for(double E:{-1.,1.})Pipe(M,{V(-18,E*56,40),V(0,E*44,66),V(4,E*22,86)},4,Shade(K,.9),6);
    {const FSpot Badge(M,V(-74,0,40),FRotator(24,0,0));const V Lo(-7,-25,-4),Hi(5,25,54);RoundBox(M,Lo,Hi,6,4,Crest,Crest,4);SignIcon(M,SideOf(Lo,Hi,Front),25,29,1,38,5,Shade(K,.92));}
}
void GiantSiren(Batch& M,V At,double Size,C K,double Time)
{
    const FSpot Spot(M,At,0,Size);const FSkin Shine(M,ESurf::Glow);
    if(Time>=0){for(int I=0;I<2;++I){const V D=Rad(Time*5+I*PI),W=Rad(Time*5+I*PI+PI*.5);const V A=V(0,0,60)+D*53;Face(M,A-W*17-V(0,0,26),A+W*17-V(0,0,26),A+W*14+V(0,0,20)-D*4,A-W*14+V(0,0,20)-D*4,Mix(K,White,.42));}return;}
    Lathe(M,V::ZeroVector,{{66,0,Ink},{66,12,Ink},{58,18,Slate},{52,22,Slate}},20);Lathe(M,V::ZeroVector,{{51,20,Shade(K,.9)},{51,66,K},{47,86,Mix(K,White,.12)},{32,102,Mix(K,White,.2)},{0,108,Mix(K,White,.26)}},20);
    for(double Z:{36.,52.})Lathe(M,V(0,0,Z),{{51.6,0,Mix(K,White,.3)},{51.6,5,Mix(K,White,.3)}},20);
}
void GiantCoin(Batch& M,V At,double Size,double Yaw,C K,C Rim)
{
    // Stands upright, a scallop on both faces.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    {const FSpot Flat(M,V(0,0,74),FRotator(90,0,0));Lathe(M,V(0,0,-9),{{0,0,K},{58,0,K},{60,-3,Rim},{72,-3,Rim},{74,0,Rim},{74,18,Rim},{72,21,Rim},{60,21,Rim},{58,18,K},{0,18,K}},32);}
    for(double E:{-1.,1.})
    {
        const FFace F=SideOf(V(-9,-74,0),V(9,74,148),E<0?Front:Back);
        for(int I=0;I<7;++I){const double A=PI*.5+(I-3)*.31,L=66-FMath::Abs(I-3)*5.;auto Q=[&](double T,double R,double D){return F.At(74+FMath::Cos(T)*R,44+FMath::Sin(T)*R,D);};const double W=.13;
            Face(M,Q(A-W,8,.6),Q(A-W,L,.6),Q(A,L+4,4.6),Q(A,8,4.6),Rim);Face(M,Q(A,8,4.6),Q(A,L+4,4.6),Q(A+W,L,.6),Q(A+W,8,.6),Mix(Rim,White,.3));Face(M,Q(A,8,4.6),Q(A,L+4,4.6),Q(A-W,L,.6),Q(A-W,8,.6),Rim);Face(M,Q(A+W,8,.6),Q(A+W,L,.6),Q(A,L+4,4.6),Q(A,8,4.6),Mix(Rim,White,.3));}
        Pillow(M,F,58,90,34,46,0,5,3,Rim);
        for(int I=0;I<24;++I){const double A=I*PI/12;Spark(M,F.At(74+FMath::Cos(A)*66,74+FMath::Sin(A)*66,3.4),2.6,Mix(Rim,White,.4));}
    }
}
void GiantPig(Batch& M,V At,double Size,double Yaw,C K)
{
    // Money box, looking at the street, a coin going in.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);const C Deep=Shade(K,.86);
    M.Oval(V(14,0,70),V(80,64,58),K,20,11);M.Oval(V(-54,0,76),V(38,42,38),K,16,9);for(double X:{-24.,54.})for(double E:{-1.,1.})Lathe(M,V(X,E*32,0),{{0,0,Deep},{14,0,Deep},{16,4,Deep},{15,40,K}},10);
    {const FSpot Snout(M,V(-88,0,70),FRotator(90,0,0));Lathe(M,V(0,0,-10),{{18,0,Deep},{21,14,Deep},{20,20,Mix(K,White,.2)},{0,20,Mix(K,White,.2)}},14,V(.8,1,1));}for(double E:{-1.,1.}){Ball(M,V(-99.4,E*7,70),V(1.6,3.4,5),Shade(K,.5),7,4);Ball(M,V(-85,E*22,92),V(4,5,6.4),Ink,8,5);Spark(M,V(-89,E*21,94),1.8,White);}
    for(double E:{-1.,1.}){const FSpot Ear(M,V(-48,E*30,104),FRotator(-14,0,E*24));Worm(M,Curve({{V(0,0,-8),13,K},{V(-3,0,10),13,K},{V(-9,0,26),.6,Deep}},2),9,V(.45,1,1));}
    Pipe(M,{V(92,0,78),V(102,4,86),V(108,-3,92),V(104,-8,84),V(112,-3,78)},3.4,Deep,6);Soft(M,V(14,0,127),{46,9,3},Shade(K,.45),FRotator::ZeroRotator,1);
    const FSpot Money(M,V(14,0,148),FRotator(0,0,90));Lathe(M,V(0,0,-4),{{0,0,Gold},{25,0,Gold},{28,2,Shade(Gold,.9)},{28,6,Shade(Gold,.9)},{25,8,Gold},{0,8,Gold}},22);
}
void GiantStamp(Batch& M,V At,double Size,double Yaw,C Rim,const FTINation& N)
{
    // A stamp with its teeth, 180 wide and 136 high.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr double W=84,H=62;Soft(M,V(0,0,H+6),{12,W*2,H*2},Rim,FRotator::ZeroRotator,2);
    for(int I=0;I<11;++I)for(double Z:{6.,H*2+6})Soft(M,V(0,-W+W*2*(I+.5)/11,Z),{12,8.6,9},Rim,FRotator::ZeroRotator,3);for(int I=0;I<8;++I)for(double E:{-W,W})Soft(M,V(0,E,6+H*2*(I+.5)/8),{12,9,8.6},Rim,FRotator::ZeroRotator,3);
    for(int D:{Front,Back}){const FFace F=SideOf(V(-6,-W,6),V(6,W,H*2+6),D);FlagPlate(M,F,W,H,138,92,.6,N);PlateOn(M,F,W+24,W+68,7,13,.8,0x9aa6ad);}
}
void GiantBall(Batch& M,V At,double Size,double Yaw,C K)
{
    const FSpot Spot(M,At,FRotator(18,Yaw,0),Size);const FSkin Shine(M,ESurf::Glow);TArray<FTurn,TInlineAllocator<14>> T;const FSpot Lie(M,V(0,0,54),FRotator(0,0,90));
    for(int I=0;I<=12;++I){const double A=(double(I)/12-.5)*PI,R=FMath::Cos(A)*50,Z=FMath::Sin(A)*82;T.Add({I==0||I==12?0.:R,Z,I<3||I>9?C(White):K});if(I==2||I==9)T.Add({R,Z,I<3?K:C(White)});}
    Lathe(M,V::ZeroVector,T,20);for(int I=0;I<4;++I){TArray<V,TInlineAllocator<12>> Seam;for(int J=1;J<10;++J){const double A=(J/10.-.5)*PI;Seam.Add(Rad(I*PI*.5,FMath::Cos(A)*50.6,FMath::Sin(A)*82));}Pipe(M,Seam,1.3,Shade(K,.7),4);}
}
}
namespace Tide::Flora
{
bool Treed(int K){return K==Capitol||K==Hospital||K==College||K==Stadium||K==NationalMuseum||K==Assembly||K==Embassy;}
void LotTrees(const FTIPlace& B,int Term,TArray<FSprig>& Out)
{
    if(B.Hours>0&&!B.Upgrade)return;const int N=FMath::Clamp(B.Level,1,3);const double Y=(B.Cell.X+B.Cell.Y)&1?1:-1;   // the same mirror as FSite::Side
    auto Put=[&](double X,double E,double Z,double Size,ESpecies What,int Shape){FSprig Q;Q.Id=TreeKey(What,Shape,Term,What!=ESpecies::Palm);Q.At=FVector(X,E,Z);Q.Size=FVector(Size);Q.Yaw=(Shape*83+B.Cell.X*37+B.Cell.Y*53+360*20)%360;Q.Flat=true;Out.Add(Q);};
    switch(B.Kind)
    {
    case Capitol:for(double E:{-1.,1.}){Put(-300,E*446,3,.92,ESpecies::Palm,E>0?0:1);if(N<3)Put(-60,E*(N==1?330.:474.),0,.84,ESpecies::Palm,E>0?2:0);if(N==1)Put(250,E*390,0,.86,ESpecies::Camphor,E>0?1:2);}break;
    case Hospital:Put(-420,Y*420,4,.9,ESpecies::Palm,0);Put(-150,Y*260,12,.8,ESpecies::Citrus,1);break;
    case College:Put(-150,164,0,.86,ESpecies::Camphor,0);Put(-150,-164,0,.86,ESpecies::Cherry,1);if(N>1)Put(104,-196,0,.62,ESpecies::Citrus,2);break;
    case Stadium:for(double E:{-1.,1.})Put(-640,E*620,4,.92,ESpecies::Palm,E>0?0:1);break;
    case NationalMuseum:Put(-190,-Y*180,10,.74,ESpecies::Palm,1);break;
    case Assembly:Put(-206,Y*204,4,.8,ESpecies::Palm,2);break;
    case Embassy:{const int Land=B.Style%5;Put(-40,Y*196,0,.7,Land==2?ESpecies::Pine:Land==4?ESpecies::Cherry:ESpecies::Palm,N%3);break;}
    default:break;
    }
}
}

#if TIDE_TOOLS
#include "IslandCaptain.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
// For looking at a building in a real town: Tide.Raise <kind> <x> <y> [turn] [level] [style]. Without numbers it lists what stands where.
static FAutoConsoleCommandWithWorldAndArgs GRaise(TEXT("Tide.Raise"),TEXT("Tide.Raise <kind> <x> <y> [turn] [level] [style]: puts a finished building into the running town, whatever it costs. No arguments: lists the lots."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* World)
{
    auto N=[&](int I,int Or){return A.IsValidIndex(I)?FCString::Atoi(*A[I]):Or;};
    for(TActorIterator<AIslandCaptain> It(World);It;++It)
    {
        auto& G=It->Game;auto& L=G.Here();if(A.Num()<3){for(const auto& B:L.Places)UE_LOG(LogTemp,Display,TEXT("LOT %d at %d,%d turn %d"),B.Kind,B.Cell.X,B.Cell.Y,B.Turn);continue;}
        if(N(0,0)<0||N(0,0)>=Tide::CountKinds)continue;auto& B=G.Add(L,N(0,0),FIntPoint(N(1,0),N(2,0)),N(5,0)%Tide::CountStyles,N(3,0)&3,true);B.Level=FMath::Clamp(N(4,1),1,3);G.Rebuild(L);++G.SceneRevision;
    }
}));
#endif
