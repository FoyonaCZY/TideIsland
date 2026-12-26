#include "HarborIsle.h"
#include "HarborHUD.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"

using namespace Tide;

namespace
{
constexpr int Pixels=512,Fine=2,Raw=Pixels*Fine;
struct FKeep {uint32 Key=0;double Checked=-9;int Epoch=-1;} Kept[Islands];
FVector2D Middle(int I){return {I==0?8.:5.,I==1?-1.5:0.};}
double Span(int I){return I==2?37.:44.;}
double Smooth(double A,double B,double X){const double T=FMath::Clamp((X-A)/(B-A),0.,1.);return T*T*(3-2*T);}
double Hash(int X,int Y,int Salt=0){uint32 H=uint32(X)*374761393u+uint32(Y)*668265263u+uint32(Salt)*2246822519u;H=(H^(H>>13))*1274126177u;return ((H^(H>>16))&0xffffff)/double(0x1000000);}
double Speck(double X,double Y,int Salt=0)
{
    const int I=FMath::FloorToInt(X),J=FMath::FloorToInt(Y);const double U=Smooth(0,1,X-I),V=Smooth(0,1,Y-J);
    return FMath::Lerp(FMath::Lerp(Hash(I,J,Salt),Hash(I+1,J,Salt),U),FMath::Lerp(Hash(I,J+1,Salt),Hash(I+1,J+1,Salt),U),V);
}
struct FInk
{
    float R=0,G=0,B=0,A=0;
    FInk()=default;
    explicit FInk(uint32 C,double Alpha=1):R(float((C>>16)&255)),G(float((C>>8)&255)),B(float(C&255)),A(float(Alpha)){}
    void Over(const FInk& Top){const float T=Top.A,Out=T+A*(1-T);if(Out<=0)return;const float K=A*(1-T);R=(Top.R*T+R*K)/Out;G=(Top.G*T+G*K)/Out;B=(Top.B*T+B*K)/Out;A=Out;}
};
FInk Mix(uint32 A,uint32 B,double T){const FInk X(A),Y(B);FInk O;const float K=float(FMath::Clamp(T,0.,1.));O.R=FMath::Lerp(X.R,Y.R,K);O.G=FMath::Lerp(X.G,Y.G,K);O.B=FMath::Lerp(X.B,Y.B,K);O.A=1;return O;}
uint32 Dim(uint32 C,double K){auto F=[&](int S){return uint32(FMath::Clamp(int(((C>>S)&255)*K),0,255))<<S;};return F(16)|F(8)|F(0);}
uint32 Pale(uint32 C,double K){auto F=[&](int S){return uint32(FMath::Lerp(double((C>>S)&255),255.,K))<<S;};return F(16)|F(8)|F(0);}

// Painter's algorithm on a square of tiles. One unit is one tile, screen up is +X on the island and right is +Y.
struct FCanvas_
{
    TArray<FInk> Ink;FVector2D Mid;double Wide,Unit_;
    FCanvas_(int I):Mid(Middle(I)),Wide(Span(I)),Unit_(Raw/Span(I)){Ink.SetNum(Raw*Raw);}
    FVector2D At(FVector2D Tile)const{return {((Tile.Y-Mid.Y)/Wide+.5)*Raw,(.5-(Tile.X-Mid.X)/Wide)*Raw};}
    void Box(FVector2D Tile,double HX,double HY,double Round,uint32 C,double Alpha=1,double DX=0,double DY=0)
    {
        // HX across the screen, HY along it. DX and DY shift on the screen, in tiles, down is positive.
        const FVector2D P=At(Tile)+FVector2D(DX,DY)*Unit_;const double A=HX*Unit_,B=HY*Unit_,R=FMath::Min(Round*Unit_,FMath::Min(A,B));
        for(int Y=FMath::Max(0,int(P.Y-B-1));Y<=FMath::Min(Raw-1,int(P.Y+B+1));++Y)for(int X=FMath::Max(0,int(P.X-A-1));X<=FMath::Min(Raw-1,int(P.X+A+1));++X)
        {
            const double QX=FMath::Max(0.,FMath::Abs(X+.5-P.X)-A+R),QY=FMath::Max(0.,FMath::Abs(Y+.5-P.Y)-B+R),D=FMath::Sqrt(QX*QX+QY*QY)-R;
            if(D<.5)Ink[Y*Raw+X].Over(FInk(C,Alpha*FMath::Clamp(.5-D,0.,1.)));
        }
    }
    void Disc(FVector2D Tile,double Radius,uint32 C,double Alpha=1,double DX=0,double DY=0){Box(Tile,Radius,Radius,Radius,C,Alpha,DX,DY);}
    void Tree(FVector2D T,double Size,uint32 C)
    {
        Disc(T,Size*1.02,0x1d3a24,.26,.16,.14);Disc(T,Size,Dim(C,.80));Disc(T,Size*.80,C,1,-.05*Size,-.1*Size);Disc(T,Size*.42,Pale(C,.26),.9,-.2*Size,-.32*Size);
    }
    void House(const FTIPlace& B,double High,uint32 Roof,double Half=.37)
    {
        const FVector2D T=Pt(B.Cell);const double Up=High*.42;
        Box(T,Half,Half,.07,0x16302c,.28,.13+High*.10,.10+High*.10);
        Box(T,Half,Half+Up*.5,.05,Dim(Roof,.66),1,0,-Up*.5);          // the walls that face us
        Box(T,Half,.06,.03,0xffffff,.20,0,Half-.14);                 // a strip of windows
        Box(T,Half+.015,Half+.015,.06,Dim(Roof,.86),1,0,-Up);Box(T,Half-.045,Half-.045,.045,Roof,1,0,-Up);
    }
};
uint32 RoofOf(const FTIPlace& B)
{
    static const uint32 Walls[]={0xf6f4ee,0xff9d86,0xb9c2c7,0xcf9f6c,0xc06a55};
    if(IsHome(B.Kind)||B.Kind==Inn||B.Kind==Hotel)return Walls[FMath::Clamp(B.Style,0,4)];
    return Pale(Plans[B.Kind].Tint,.14);
}
double HighOf(int K){return K==Hotel||K==Ferris?1.5:K==Apt||K==Wind||K==Beacon||K==Mast?1.1:K==Home||K==Inn||K==Hall||K==Museum||K==School?.7:.45;}
void PaintPlace(FCanvas_& C,const FTIPlace& B,const FTILand& L)
{
    const FVector2D T=Pt(B.Cell);const int K=B.Kind;
    if(B.Hours>0&&!B.Upgrade&&!IsRoad(K)){C.Box(T,.44,.44,.08,0xb98a5a);for(int I=0;I<3;++I)C.Box(T,.40,.035,.02,0xf2b53c,1,0,-.26+I*.26);return;}
    switch(K)
    {
    case Garden:case Fountain:case PhotoSign:case Court:case Beach:case Pier:case Camp:case Barbecue:case Cinema:case EbikeDock:case Park:case Grove:case Fence:case Field:case Farm:case Orchard:case Hive:case Solar:case Duck:case Greenhouse:break;
    default:
        if(Large(K))
        {
            // A big lot: the ground it covers, a roof in proportion, and a second one behind when it is long
            FVector2D Lo(1.e9),Hi(-1.e9);ForCells(B,[&](FIntPoint P){Lo=FVector2D::Min(Lo,Pt(P)-.5);Hi=FVector2D::Max(Hi,Pt(P)+.5);});const FVector2D M=(Lo+Hi)*.5;const double HX=(Hi.Y-Lo.Y)*.5,HY=(Hi.X-Lo.X)*.5;
            C.Box(M,HX-.03,HY-.03,.1,K==Airport?0x9fc27c:0xd3d8d3);
            if(K==Airport){const bool Long=HX>HY;C.Box(M,Long?HX-.12:.42,Long?.42:HY-.12,.04,0x5d6870,1,Long?0:HX*.35,Long?HY*.35:0);for(int I=-3;I<=3;++I)C.Box(M,Long?.16:.03,Long?.03:.16,0,0xffffff,.9,(Long?I*HX*.26:HX*.35),(Long?HY*.35:I*HY*.26));}
            FTIPlace One=B;const double Half=FMath::Min(HX,HY)*(K==Airport?.3:.62),Up=HighOf(K)*.42;const FVector2D At=M+(K==Airport?FVector2D(HY*.42,-HX*.3):FVector2D::ZeroVector);const uint32 Roof=RoofOf(One);
            C.Box(At,Half,Half,.1,0x16302c,.28,.2,.16);C.Box(At,Half,Half+Up*.5,.07,Dim(Roof,.66),1,0,-Up*.5);C.Box(At,Half,.07,.03,0xffffff,.2,0,Half-.16);C.Box(At,Half+.015,Half+.015,.08,Dim(Roof,.86),1,0,-Up);C.Box(At,Half-.07,Half-.07,.06,Roof,1,0,-Up);C.Box(At,Half*.4,Half*.4,.05,Pale(Plans[K].Tint,.55),1,0,-Up);
            return;
        }
        C.Box(T,.47,.47,.08,0xd3d8d3);C.House(B,HighOf(K),RoofOf(B));
        if(Sells(K)||Plans[K].Group==3){C.Box(T,.17,.17,.04,Pale(Plans[K].Tint,.55),1,0,-HighOf(K)*.42);}
        else if(IsHome(K)){C.Box(T,.12,.09,.03,0x3f6f9c,1,-.12,-HighOf(K)*.42-.1);}
        return;
    }
    if(K==Field||K==Farm||K==Greenhouse)
    {
        C.Box(T,.45,.45,.05,0x7a5136);const uint32 Green=K==Farm?0xe3bd4b:B.Crop<0?0x8f6345:B.Ripe()?0xf0b93a:0x79b84a;
        for(int I=0;I<4;++I)C.Box(T,.38,.045,.04,Green,1,0,-.29+I*.19);
        if(K==Greenhouse){C.Box(T,.42,.42,.06,0xd8f3f5,.62);C.Box(T,.42,.02,.01,0xffffff,.9);C.Box(T,.02,.42,.01,0xffffff,.9);}
        if(K==Farm)C.Box(T,.15,.13,.04,0x4f8fc0,1,-.25,-.25);
        return;
    }
    if(K==Garden){C.Box(T,.44,.44,.1,0x7fbf55);static const uint32 Dots[]={0xff7f9d,0xffd24c,0xffffff,0x9b7be0,0x5fb7f0};for(int I=0;I<16;++I)C.Disc(T,.065,Dots[I%5],1,-.31+(I%4)*.205,-.31+(I/4)*.205);return;}
    if(K==Orchard){C.Box(T,.45,.45,.06,0x8ec95a);for(int I=0;I<4;++I)C.Tree(T+FVector2D(I/2?-.21:.21,I%2?-.21:.21),.17,0x4f8f63);return;}
    if(K==Grove){for(int I=0;I<4;++I)C.Tree(T+FVector2D(I/2?-.2:.2,I%2?-.22:.18),.23,0x3f8f4a);return;}
    if(K==Park){C.Box(T,.46,.46,.1,0x9bd66a);C.Box(T,.07,.44,.05,0xeadfc4);C.Tree(T+FVector2D(.22,-.24),.19,0x57a845);C.Tree(T+FVector2D(-.2,.26),.17,0xf29ab5);C.Disc(T,.1,0x7fd0e6,1,.24,-.2);return;}
    if(K==Fountain){C.Box(T,.44,.44,.12,0xdfe3df);C.Disc(T,.33,0xffffff);C.Disc(T,.28,0x58c3e6);C.Disc(T,.1,0xd9f5fb);return;}
    if(K==Court){C.Box(T,.44,.44,.05,0xe08a4e);C.Box(T,.36,.36,.02,0xffffff,.8);C.Box(T,.33,.33,.02,0x2f8f86);C.Disc(T,.1,0xffffff,.8);return;}
    if(K==Beach){C.Box(T,.46,.46,.08,0xf6e3b4);static const uint32 Shades[]={0xf0504a,0x2fb7e0,0xffcf3a,0xffffff};for(int I=0;I<4;++I)C.Disc(T,.14,Shades[I],1,I%2?.2:-.2,I/2?.2:-.2);return;}
    if(K==Pier){C.Box(T,.26,.5,.03,0xb77950);for(int I=0;I<5;++I)C.Box(T,.26,.012,.005,0x7f4f30,.8,0,-.4+I*.2);return;}
    if(K==Camp){C.Box(T,.45,.45,.1,0xa7d873);C.Box(T,.14,.14,.05,0xff9b4a,1,-.2,-.16);C.Box(T,.14,.14,.05,0x3f8fe0,1,.2,-.1);C.Disc(T,.06,0xffcf3a,1,0,.22);return;}
    if(K==Solar){C.Box(T,.45,.45,.05,0xcfd6d2);for(int I=0;I<4;++I)C.Box(T,.18,.16,.02,0x2f66a8,1,I%2?.21:-.21,I/2?.2:-.2);return;}
    if(K==Duck){C.Disc(T,.36,0xffcf3a);C.Disc(T,.2,0xffe07a,1,0,-.18);C.Box(T,.08,.04,.03,0xf07f2a,1,0,-.08);return;}
    if(K==Fence){C.Box(T,.42,.05,.02,0x9c6b45);return;}
    if(K==Hive){C.Box(T,.44,.44,.1,0xa7d873);for(int I=0;I<3;++I)C.Box(T,.1,.1,.03,0xf2b941,1,-.24+I*.24,.05);return;}
    C.Box(T,.44,.44,.07,0xd9d3c6);C.Box(T,.26,.2,.05,Pale(Plans[K].Tint,.1));(void)L;
}
UTexture2D* Bake(TArray<FColor> Level,int X,int Y)
{
    UTexture2D* Tex=UTexture2D::CreateTransient(X,Y,PF_B8G8R8A8);if(!Tex)return nullptr;auto* Data=Tex->GetPlatformData();
    for(int Index=0;Index<4;++Index)
    {
        if(Index)
        {
            const int NX=FMath::Max(1,X/2),NY=FMath::Max(1,Y/2);TArray<FColor> Small;Small.SetNumUninitialized(NX*NY);
            for(int J=0;J<NY;++J)for(int I=0;I<NX;++I)
            {
                int R=0,G=0,B=0,A=0;for(int K=0;K<4;++K){const FColor& C=Level[FMath::Min(Y-1,J*2+K/2)*X+FMath::Min(X-1,I*2+K%2)];R+=C.R*C.A;G+=C.G*C.A;B+=C.B*C.A;A+=C.A;}
                const FColor& First=Level[FMath::Min(Y-1,J*2)*X+FMath::Min(X-1,I*2)];Small[J*NX+I]=A?FColor(uint8(R/A),uint8(G/A),uint8(B/A),uint8(A/4)):FColor(First.R,First.G,First.B,0);
            }
            Level=MoveTemp(Small);X=NX;Y=NY;Data->Mips.Add(new FTexture2DMipMap(X,Y,1));
        }
        auto& Mip=Data->Mips[Index];Mip.BulkData.Lock(LOCK_READ_WRITE);FMemory::Memcpy(Mip.BulkData.Realloc(Level.Num()*sizeof(FColor)),Level.GetData(),Level.Num()*sizeof(FColor));Mip.BulkData.Unlock();
        if(X<8||Y<8)break;
    }
    Tex->NeverStream=true;Tex->SRGB=true;Tex->Filter=TF_Trilinear;Tex->AddressX=TA_Clamp;Tex->AddressY=TA_Clamp;Tex->UpdateResource();return Tex;
}
uint32 KeyOf(const FSim& G,const FTILand& L)
{
    uint32 K=GetTypeHash(L.Nodes.Num()*7+int(L.Owned))+uint32(G.S.Season())*977u;
    for(const auto& B:L.Places)K=HashCombineFast(K,uint32(B.Kind)*131071u+uint32(B.Cell.X+64)*257u+uint32(B.Cell.Y+64)*65537u+uint32(B.Style)*17u+uint32(B.Hours>0)*5u+uint32(B.Kind==Field?B.Crop+2+int(B.Ripe())*9:0)*8191u);
    return K;
}
UTexture2D* Paint(int SeasonNow,const FTILand& L,int Island)
{
    FCanvas_ C(Island);
    // The coast on a coarse net, read off smoothly in between
    constexpr int Net=112;TArray<float> Shore;Shore.SetNumUninitialized((Net+1)*(Net+1));
    for(int J=0;J<=Net;++J)for(int I=0;I<=Net;++I)Shore[J*(Net+1)+I]=float(Coast(Island,C.Mid+FVector2D((.5-double(J)/Net)*C.Wide,(double(I)/Net-.5)*C.Wide)));
    static const uint32 Lawn[]={0x93d35c,0x86c84f,0xb7bf55,0xa9c39a};const int Quarter=FMath::Clamp(SeasonNow,0,3);
    ParallelFor(Raw,[&](int Y){for(int X=0;X<Raw;++X)
    {
        const double U=double(X)/Raw*Net,V=double(Y)/Raw*Net;const int I=FMath::Min(Net-1,int(U)),J=FMath::Min(Net-1,int(V));const double A=U-I,B=V-J;
        const double S=FMath::Lerp(FMath::Lerp(double(Shore[J*(Net+1)+I]),double(Shore[J*(Net+1)+I+1]),A),FMath::Lerp(double(Shore[(J+1)*(Net+1)+I]),double(Shore[(J+1)*(Net+1)+I+1]),A),B);
        const double TX=X/C.Unit_,TY=Y/C.Unit_,N=Speck(TX*.55,TY*.55,Island)-.5,M=Speck(TX*2.3,TY*2.3,Island+9)-.5;
        auto& P=C.Ink[Y*Raw+X];
        const double D=S+M*.22;
        if(D<0)
        {
            P=Mix(0x3faccb,0xa6ece3,Smooth(-4.2,-.15,D));P.A=float(Smooth(-5.2,-1.6,D)*.92);
            P.Over(FInk(0xffffff,.85*FMath::Exp(-FMath::Square((D+.17)/.13))));P.Over(FInk(0xffffff,.32*FMath::Exp(-FMath::Square((D+1.15+N*.5)/.10))));
        }
        else
        {
            P=Mix(0xe3c892,0xf8e6b9,Smooth(0,.55,D));
            const double Grass=Smooth(1.05,1.55,D+N*.7);if(Grass>0){FInk Green=Mix(Dim(Lawn[Quarter],.86),Pale(Lawn[Quarter],.12),.5+N*.9+M*.35);Green.A=float(Grass);P.Over(Green);}
        }
    }});
    // Ground first, then trees and roofs from far to near
    for(const auto& B:L.Places)if(IsRoad(B.Kind)&&(B.Hours<=0||B.Upgrade))C.Box(Pt(B.Cell),.5,.5,.02,0xdfe0da);
    for(const auto& B:L.Places)if(IsRoad(B.Kind)&&(B.Hours<=0||B.Upgrade))
    {
        const FVector2D T=Pt(B.Cell);C.Box(T,.33,.33,.08,0x5d6870);
        for(const auto& Step:Cardinal)if(const auto* Next=L.At(B.Cell+Step);Next&&IsRoad(Next->Kind))C.Box(T+FVector2D(Step)*.25,Step.Y?.27:.33,Step.X?.27:.33,0,0x5d6870);
    }
    for(const auto& B:L.Places)if(IsRoad(B.Kind)&&(B.Hours<=0||B.Upgrade))for(const auto& Step:Cardinal)if(const auto* Next=L.At(B.Cell+Step);Next&&IsRoad(Next->Kind))C.Box(Pt(B.Cell)+FVector2D(Step)*.5,Step.Y?.13:.022,Step.X?.13:.022,0,0xf2f2ee,.75);
    struct FThing {double Depth;const FTIPlace* Place;const FTINode* Node;FVector2D Tree;double Size;uint32 Tint;};TArray<FThing> Things;
    for(const auto& B:L.Places)if(!IsRoad(B.Kind)||(B.Hours>0&&!B.Upgrade))Things.Add({double(B.Cell.X),&B,nullptr,FVector2D::ZeroVector,0,0});
    for(const auto& N:L.Nodes)Things.Add({double(N.Cell.X),nullptr,&N,FVector2D::ZeroVector,0,0});
    if(L.Nodes.IsEmpty())for(int X=-12;X<=26;++X)for(int Y=-20;Y<=20;++Y)if(Hash(X,Y,Island+50)<.20&&Coast(Island,FVector2D(X,Y))>2.4)Things.Add({double(X),nullptr,nullptr,FVector2D(X+Hash(X,Y,1)*.5,Y+Hash(X,Y,2)*.5),.30+Hash(X,Y,3)*.18,Island==1?0x5f9f43u:0x3f8a5cu});
    Things.StableSort([](const FThing& A,const FThing& B){return A.Depth>B.Depth;});
    for(const auto& Thing:Things)
    {
        if(Thing.Place)PaintPlace(C,*Thing.Place,L);
        else if(Thing.Node)
        {
            const auto& N=*Thing.Node;const FVector2D T=Pt(N.Cell);const double R=Hash(N.Cell.X,N.Cell.Y,7);
            if(N.Kind==Tree)C.Tree(T,.36+R*.1,Quarter==2?(R>.5?0xe09a3au:0xc8743au):R>.78?0xf0a0bcu:0x55a344u);
            else if(N.Kind==Boulder){C.Box(T,.24,.19,.14,0x1d3a24,.25,.09,.08);C.Box(T,.23,.18,.14,0x99a3a6);C.Box(T,.14,.09,.08,0xc6cdce,1,-.04,-.05);}
            else if(N.Kind==Fruit){C.Disc(T,.22,0x5f9f4a);for(int I=0;I<3;++I)C.Disc(T,.055,0x5b6fd0,1,-.09+I*.09,I%2?.06:-.05);}
        }
        else C.Tree(Thing.Tree,Thing.Size,Thing.Tint);
    }
    TArray<FColor> Out;Out.SetNumUninitialized(Pixels*Pixels);
    ParallelFor(Pixels,[&](int Y){for(int X=0;X<Pixels;++X)
    {
        // The shallows run out before the picture does
        const float Rim=float(Smooth(0,Pixels*.055,FMath::Min(FMath::Min(X,Y),FMath::Min(Pixels-1-X,Pixels-1-Y))));
        float R=0,Gr=0,B=0,A=0;for(int J=0;J<Fine;++J)for(int I=0;I<Fine;++I){const auto& P=C.Ink[(Y*Fine+J)*Raw+X*Fine+I];R+=P.R*P.A;Gr+=P.G*P.A;B+=P.B*P.A;A+=P.A;}
        Out[Y*Pixels+X]=A>0?FColor(uint8(FMath::Clamp(R/A,0.f,255.f)),uint8(FMath::Clamp(Gr/A,0.f,255.f)),uint8(FMath::Clamp(B/A,0.f,255.f)),uint8(FMath::Clamp(A/(Fine*Fine)*255.f*Rim,0.f,255.f))):FColor(90,190,210,0);
    }});
    return Bake(MoveTemp(Out),Pixels,Pixels);
}
}
namespace Harbor
{
UTexture2D* IslePicture(AHarborHUD& UI,int Island)
{
    if(Island<0||Island>=Islands)return nullptr;
    auto& P=*UI.Captain;auto& K=Kept[Island];const FString Name=FString::Printf(TEXT("isle:%d"),Island);
    const auto* Known=UI.Sheets.Find(Name);UTexture2D* Tex=Known?Known->Get():nullptr;
    if(Tex&&K.Epoch==P.Epoch&&P.T-K.Checked<.8&&P.T>=K.Checked)return Tex;
    const uint32 Key=KeyOf(P.Game,P.Game.S.Lands[Island]);K.Checked=P.T;
    if(Tex&&K.Key==Key&&K.Epoch==P.Epoch)return Tex;
    // One picture a frame, so a page with three islands opens without a hitch
    static uint64 Busy=0;if(Busy==GFrameCounter){K.Checked=-9;return Tex;}Busy=GFrameCounter;
    K.Key=Key;K.Epoch=P.Epoch;Tex=Paint(P.Game.S.Season(),P.Game.S.Lands[Island],Island);if(Tex)UI.Sheets.Add(Name,Tex);return Tex;
}
void DrawIsle(AHarborHUD& UI,int Island,double CX,double CY,double Size,double Alpha)
{
    if(auto* Tex=IslePicture(UI,Island))UI.Blit(Tex,CX-Size*.5,CY-Size*.5,Size,Size,0,0,Pixels,Pixels,White,Alpha);
}
FVector2D IslePoint(int Island,FVector2D Tile,double CX,double CY,double Size)
{
    const FVector2D M=Middle(Island);const double S=Span(Island);return {CX+(Tile.Y-M.Y)/S*Size,CY-(Tile.X-M.X)/S*Size};
}
UTexture2D* IsleThen(AHarborHUD& UI,const FTISession& Then,int Island,uint32 Key)
{
    if(!Then.Lands.IsValidIndex(Island))return nullptr;
    const FString Name=FString::Printf(TEXT("then:%d:%u"),Island,Key);if(const auto* Known=UI.Sheets.Find(Name))if(Known->Get())return Known->Get();
    auto* Tex=Paint(Then.Season(),Then.Lands[Island],Island);if(Tex)UI.Sheets.Add(Name,Tex);return Tex;
}
UTexture2D* RoundedPicture(AHarborHUD& UI,const FString& File,double Radius,bool* Coming)
{
    const FString Name=TEXT("round:")+File;if(const auto* Known=UI.Sheets.Find(Name))return Known->Get();
    static uint64 Busy=0;if(Busy==GFrameCounter){if(Coming)*Coming=true;return nullptr;}Busy=GFrameCounter;
    FImage Image;UTexture2D* Tex=nullptr;
    if(FImageUtils::LoadImage(*File,Image))
    {
        Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);const int X=Image.SizeX,Y=Image.SizeY;const auto Seen=Image.AsBGRA8();TArray<FColor> Out(Seen.GetData(),int(Seen.Num()));
        for(int J=0;J<Y;++J)for(int I=0;I<X;++I)
        {
            const double QX=FMath::Max(0.,FMath::Abs(I+.5-X*.5)-X*.5+Radius),QY=FMath::Max(0.,FMath::Abs(J+.5-Y*.5)-Y*.5+Radius);
            Out[J*X+I].A=uint8(255*FMath::Clamp(.5-(FMath::Sqrt(QX*QX+QY*QY)-Radius),0.,1.));
        }
        Tex=Bake(MoveTemp(Out),X,Y);
    }
    UI.Sheets.Add(Name,Tex);return Tex;
}
void ForgetPicture(AHarborHUD& UI,const FString& File){UI.Sheets.Remove(TEXT("round:")+File);}
const TArray<FVector2D>& IsleCoast(int Island)
{
    static TArray<FVector2D> Known[Islands];auto& Out=Known[Island];
    if(Out.IsEmpty())for(int I=0;I<120;++I)
    {
        const FVector2D Way(FMath::Cos(I*PI/60),FMath::Sin(I*PI/60)),M=Middle(Island);double In=0,Off=Span(Island);
        for(int K=0;K<18;++K){const double R=(In+Off)*.5;(Coast(Island,M+Way*R)>-1.5?In:Off)=R;}
        Out.Add(M+Way*In);
    }
    return Out;
}
UTexture2D* SeaPicture(AHarborHUD& UI,int Wide,int Tall,double Radius)
{
    const FString Name=FString::Printf(TEXT("sea:%dx%d"),Wide,Tall);if(const auto* Known=UI.Sheets.Find(Name))if(Known->Get())return Known->Get();
    TArray<FColor> Out;Out.SetNumUninitialized(Wide*Tall);
    for(int Y=0;Y<Tall;++Y)for(int X=0;X<Wide;++X)
    {
        const double N=Speck(X*.011,Y*.017,3)-.5,M=Speck(X*.05+Y*.02,Y*.075,5)-.5,Glint=FMath::Pow(1.-FMath::Abs(FMath::Sin((Speck(X*.028,Y*.04,8)*6+Y*.06)*1.0)),14.)*.10;
        FInk P=Mix(0x7fd9de,0x37a2c8,.12+.8*(double(Y)/Tall*.62+double(X)/Wide*.25)+N*.35+M*.06);P.Over(FInk(0xffffff,Glint));
        const double QX=FMath::Max(0.,FMath::Abs(X+.5-Wide*.5)-Wide*.5+Radius),QY=FMath::Max(0.,FMath::Abs(Y+.5-Tall*.5)-Tall*.5+Radius),Edge=FMath::Clamp(.5-(FMath::Sqrt(QX*QX+QY*QY)-Radius),0.,1.);
        Out[Y*Wide+X]=FColor(uint8(P.R),uint8(P.G),uint8(P.B),uint8(Edge*255));
    }
    auto* Tex=Bake(MoveTemp(Out),Wide,Tall);if(Tex)UI.Sheets.Add(Name,Tex);return Tex;
}
}
