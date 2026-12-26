#include "HarborParty.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "HarborSurf.h"
#include "IslandAvatar.h"
#include "IslandCrowd.h"
#include "IslandErrand.h"
#include "IslandFestival.h"
#include "IslandFestivalSite.h"
#include "IslandFlora.h"
#include "IslandFx.h"
#include "IslandHarbour.h"
#include "IslandParty.h"
#include "IslandPose.h"
#include "IslandShift.h"
#include "IslandShops.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

using namespace Harbor;
using Tide::FParty;
using Tide::FPartyNote;

namespace
{
constexpr uint32 PartyInk[]={0xff5b6e,0x2f9bff,0xffc53d,0xb06bff};   // the four colours, 1 to 4
const TCHAR* PartyInkNames[]={TEXT("红"),TEXT("蓝"),TEXT("黄"),TEXT("紫")};
struct FSentBox {int Size=0;double Born=0;};
struct FPartyScene
{
    double Over=0,Think=0,Beat=0,Glow=0;bool Auto=false;int Counted=-1;
    int Gala=-1;double Galaxy=0;                          // the big show after midnight: how many shells are up, and for how long it runs
    FString Quip;double Quipped=-99;                      // what the parcel man has to say
    void Speak(const FString& Text,double Now){Quip=Text;Quipped=Now;}
    TMap<int,double> Slide;TArray<FSentBox> Sent;int Packed=0;
    FVector2D Aim=FVector2D::ZeroVector;int Hover=-1;
    TArray<int> Lit;Tide::Fest::FSea Sea;   // the stretch of beach it all happens on
} Set;
double EaseOut(double T){T=FMath::Clamp(T,0.,1.);return 1.-FMath::Pow(1.-T,3.);}
void PartyRing(AHarborHUD& UI,double X,double Y,double R,double From,double To,double Thick,uint32 Paint,double Alpha=1)
{
    const int Count=FMath::Max(2,FMath::CeilToInt((To-From)*44));FVector2D Last=FVector2D::ZeroVector;
    for(int I=0;I<=Count;++I)
    {
        const double A=(FMath::Lerp(From,To,double(I)/Count)-.25)*2*PI;const FVector2D At(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R);
        if(I)UI.Stroke(Last.X,Last.Y,At.X,At.Y,Thick,Paint,Alpha);Last=At;
    }
}
void PartyHead(AHarborHUD& UI,const FParty& R,int Picture,const FString& Count,int Second,const FString& Other,bool Clock=true,bool Night=false)
{
    const double Left=R.Stage==1?R.Length:R.Left();
    if(Clock)
    {
        UI.Shade(UI.W*.5-42,18,84,84,42,.24);UI.Dot(UI.W*.5,60,42,Fresh,.98);PartyRing(UI,UI.W*.5,60,34,0,FMath::Max(.004,Left/R.Length),7,Left<10?Coral:Sea);
        UI.Txt(N(FMath::CeilToInt(Left)),UI.W*.5,61,27,Left<10?Red:Ink,1,0,1,true);
    }
    const double Room=Clock?62:12;
    UI.Round(UI.W*.5+Room,38,184,44,18,Fresh,.97);UI.Icon(Picture,UI.W*.5+Room+25,60,32);UI.Txt(Count,UI.W*.5+Room+48,60.5,19,Ink,0,128,1,true);
    UI.Round(UI.W*.5-Room-184,38,184,44,18,Fresh,.97);UI.Icon(Second,UI.W*.5-Room-159,60,32);UI.Txt(Other,UI.W*.5-Room-136,60.5,17,Ink,0,128,1,true);
    if(R.Combo>=3)
    {
        const double Beat=UI.Captain->Subtle?0.:FMath::Abs(FMath::Sin(UI.Captain->T*6.))*3.;
        UI.Txt(TEXT("×")+N(R.Combo),UI.W*.5,124,24+FMath::Min(10,R.Combo)*.8+Beat*.4,R.Combo>=10?0xffc53d:Night?uint32(White):uint32(Sea),1,0,1,true);
    }
}
void PartyFoot(AHarborHUD& UI,const FParty& R,const TCHAR* Text)
{
    auto& P=*UI.Captain;
    {const double A=UI.Hover(28,28,100,40,TEXT("PartyQuit"),0);UI.Round(28,28,100,40,16,Deep,.6+.3*A);UI.Txt(TEXT("退出"),78,48.5,16,White,1,0,1,true);}
    if(R.Stage!=1)return;
    const int Count=3-int(R.Clock);const double Beat=FMath::Frac(R.Clock),Big=P.Subtle?1.:1.5-.5*FMath::Min(1.,Beat*4.);
    UI.Rect(0,0,UI.W,UI.H,0x0f1f29,.35);
    UI.Dot(UI.W*.5,UI.H*.42,74*Big,Deep,.80);UI.Txt(N(Count),UI.W*.5,UI.H*.42,84*Big,White,1,0,1,true);
    const auto Rows=UI.Wrapped(Text,19,620,2,true);double Wide=60;for(const auto& Row:Rows)Wide=FMath::Max(Wide,UI.Len(Row,19,0,true)+52);
    UI.Round(UI.W*.5-Wide*.5,UI.H*.42+98,Wide,18+Rows.Num()*27,20,Deep,.90);for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],UI.W*.5,UI.H*.42+121+I*27,19,White,1,0,1,true);
}
// ------------------------------------------------------------------ parcels
void Carton(AHarborHUD& UI,double X,double Y,double S,double Open,double Tape,double Alpha=1) // X, Y: middle of the bottom edge
{
    const double W=S,H=S*.74,L=X-W*.5,T=Y-H;
    if(Open>0)
    {
        UI.Round(L+2,T-S*.05,W-4,S*.12,3,0x8b6136,Alpha);
        for(double Q:{-1.,1.})for(int I=0;I<5;++I){const double K=I/4.;UI.Stroke(X+Q*W*.5-Q*3,T+3-K*S*.02,X+Q*(W*.5+S*.24*Open),T-S*.17*Open+K*S*.10,S*.045,I==4?0xc9985e:0xe3b57c,Alpha);}
    }
    UI.Round(L,T,W,H,S*.045,0xd9a76c,Alpha);UI.Rect(X+W*.33,T+S*.03,W*.15,H-S*.06,0xbf8c53,.38*Alpha);UI.Rect(L+3,T+2,W-6,S*.022,0xf0cd9c,.9*Alpha);
    if(Tape>0){UI.Rect(X-S*.055,T,S*.11,H*.42*Tape,0xf6e8c6,.92*Alpha);}
    UI.Round(L+W*.08,Y-H*.36,W*.36,H*.25,2,0xfdfcf8,.95*Alpha);for(int I=0;I<3;++I)UI.Rect(L+W*.11,Y-H*.31+I*H*.065,W*(.28-I*.07),H*.022,0xa7b3bb,Alpha);
    UI.Icon(Harbor::Umbrella,X+W*.24,Y-H*.24,S*.16,.5*Alpha);
}
void Bubblewrap(AHarborHUD& UI,double X,double Y,double S,double T)
{
    const double R=S*.5*EaseOut(T);UI.Round(X-R,Y-R,R*2,R*2,S*.16,0xd8f1fb,.50);
    const int Many=6;for(int I=0;I<Many;++I)for(int J=0;J<Many;++J){const double A=X-R+(I+.5)*R*2/Many,B=Y-R+(J+.5)*R*2/Many;UI.Dot(A,B,R/Many*.72,White,.42);UI.Dot(A-R*.03,B-R*.03,R/Many*.26,White,.75);}
}
void PackScreen(AHarborHUD& UI,const FParty& R,bool Bare=false)
{
    auto& P=*UI.Captain;const auto& Q=R.Pack;const double T=P.T,Line=UI.H*.545;
    UI.ShiftX=P.Subtle?0:FMath::Sin(T*61)*R.Shake*7;
    // A bright room behind the parcel station
    UI.Rect(-20,0,UI.W+40,UI.H,0xdcebee);UI.Mask(5,-20,UI.H*.30,UI.W+40,UI.H*.36,0xb9d3da,.55);
    UI.Rect(-20,Line+64,UI.W+40,UI.H-Line-64,0xb9c8ce);UI.Mask(6,-20,Line+64,UI.W+40,130,0x8ea4ad,.55);
    for(int I=0;I<9;++I)UI.Rect(I*UI.W/8.-1,Line+66,2,UI.H,0xa7b8bf,.5);
    {
        // Window, shelf and a banner nobody has straightened
        const double X=UI.W*.70,Y=118;UI.Shade(X,Y,330,196,14,.18);UI.Round(X,Y,330,196,14,White);UI.Round(X+10,Y+10,310,176,8,0x9fd9f0);UI.Mask(5,X+10,Y+70,310,116,0x39b7c4,.95);UI.Rect(X+10,Y+118,310,3,White,.8);
        for(int I=0;I<3;++I)UI.Round(X+40+I*96+(P.Subtle?0:FMath::Sin(T*.2+I)*8),Y+32+I%2*18,60,15,8,White,.85);UI.Rect(X+162,Y+8,7,180,White);
        UI.Icon(Harbor::Boat,X+70+FMath::Fmod(T*4.,190.),Y+112,38);
        for(int S=0;S<2;++S){const double Sy=250+S*96;UI.Round(UI.W*.045,Sy,UI.W*.25,11,4,0xcfa06a);for(int I=0;I<5;++I){const double B=44+(I*37+S*23)%26;Carton(UI,UI.W*.045+38+I*UI.W*.048,Sy,B,0,1);}}
        UI.Shade(UI.W*.045,106,UI.W*.25,54,12,.2);UI.Round(UI.W*.045,106,UI.W*.25,54,12,0xe8424e);UI.Txt(TEXT("海岛大促"),UI.W*.17,134,20,White,1,UI.W*.235,1,true);
        // Two lamps over the table
        for(double Q0:{.345,.43}){const double L0=UI.W*Q0;UI.Rect(L0-1.5,0,3,112,0x8ea4ad);UI.Round(L0-46,108,92,20,10,0x2b3d49);UI.Mask(7,L0-150,100,300,250,0xfff3cf,.55);UI.Round(L0-24,124,48,9,4,0xfff3cf);}
    }
    // The belt
    const double Bx=UI.W*.555;
    UI.Shade(Bx,Line-4,UI.W-Bx+40,58,18,.25);UI.Round(Bx,Line,UI.W-Bx+60,50,22,0x3a4a55);UI.Round(Bx+6,Line+5,UI.W-Bx+60,16,8,0x55677a);
    for(int I=0;I<14;++I){const double X=Bx+20+FMath::Fmod(I*56.-T*74.+5600.,56.*14);if(X<UI.W+20)UI.Round(X,Line+8,22,10,4,0x6b7f92);}
    for(int I=0;I<9;++I){UI.Dot(Bx+36+I*92,Line+38,9,0x222f38);UI.Dot(Bx+36+I*92,Line+38,4,0x8fa1ad);}
    for(int I=0;I<Q.Belt.Num();++I)
    {
        const auto& Job=Q.Belt[I];const auto& Thing=Tide::PackThings[Job.Thing];const int Key=int(Job.Born*1000)+Job.Thing*7+1;
        double& X=Set.Slide.FindOrAdd(Key,UI.W+70);const double Goal=Bx+66+I*104;X=P.Subtle?Goal:FMath::FInterpTo(X,Goal,UI.Dt,7.);
        const double Hop=P.Subtle?0:FMath::Abs(FMath::Sin(T*9+I))*2;UI.Mask(3,X-40,Line-10,80,20,0x15212a,.35);UI.Product(Thing.Product,X,Line-38-Hop,84);
        if(Job.Hurry){UI.Round(X-27,Line-100,54,24,8,0xe8424e);UI.Txt(TEXT("加急"),X,Line-88,14,White,1,0,1,true);}
        if(Q.Belt.Num()>=5&&I==0&&!P.Subtle)UI.Txt(TEXT("即将堆满"),X+190,Line-124,18,Red,0,0,.6+.4*FMath::Sin(T*10),true);
    }
    // The table
    const double Tx=UI.W*.40,Ty=Line;
    UI.Shade(Tx-190,Ty-8,380,60,16,.28);UI.Round(Tx-190,Ty,380,34,12,0xeccb9b);UI.Round(Tx-190,Ty+20,380,18,8,0xc99a63);for(double S:{-1.,1.})UI.Round(Tx+S*158-9,Ty+34,18,96,5,0xb98852);
    const double Close=Q.Closing>0?1.-Q.Closing/.34:0,Nudge=Q.Stuck>0&&!P.Subtle?FMath::Sin(T*70)*6:0;
    const double Sizes[]={104,146,196},Px[]={UI.W*.5-262,UI.W*.5-20,UI.W*.5+260};const double Base=UI.H-56;
    if(Q.Busy)
    {
        const auto& Thing=Tide::PackThings[Q.Now.Thing];const double In=P.Subtle?1.:EaseOut(Q.Since*6.),X=FMath::Lerp(Bx+60.,Tx,In)+Nudge;
        const double Look=104+Thing.Size*34;
        if(Q.Closing<=0)
        {
            const double Y=Ty-Look*.46-(1-In)*20;UI.Mask(3,X-Look*.45,Ty-14,Look*.9,26,0x7a5426,.35);UI.Product(Thing.Product,X,Y,Look);
            if(Q.Wrapped)Bubblewrap(UI,X,Y,Look*1.02,Q.Since);
            else if(Thing.Breaks){const double Beat=P.Subtle?0:FMath::Sin(T*7)*2;UI.Round(X-Look*.5-22,Y-Look*.5-10-Beat,66,30,9,White);UI.Round(X-Look*.5-20,Y-Look*.5-8-Beat,62,26,8,0xe8424e);UI.Txt(TEXT("易碎"),X-Look*.5+11,Y-Look*.5+5.5-Beat,15,White,1,0,1,true);}
            UI.Txt(Thing.Label,X,Ty-Look-14,19,Ink,1,0,1,true);
            if(Q.Now.Hurry){UI.Round(X+Look*.5-6,Ty-Look*.98,62,28,9,0xe8424e);UI.Txt(TEXT("加急"),X+Look*.5+25,Ty-Look*.98+14.5,15,White,1,0,1,true);}
        }
        else
        {
            // Into the box, flaps down, tape on
            const int B=FMath::Clamp(Q.Box,0,2);const double Come=EaseOut(Close*2.6),Bs=FMath::Lerp(Sizes[B],Sizes[B]*.92,Come),X0=FMath::Lerp(Px[B],Tx,Come),Y0=FMath::Lerp(Base,Ty+2,Come);
            const double Fall=FMath::Clamp((Close-.22)*2.6,0.,1.);
            if(Fall<1)UI.Product(Thing.Product,Tx,Ty-Look*.46-120*(1-Fall)*FMath::Min(1.,Close*5)-Bs*.3,Look*(1-.45*Fall),1-Fall*.4);
            Carton(UI,X0,Y0,Bs,1.-FMath::Clamp((Close-.5)*3.4,0.,1.),FMath::Clamp((Close-.72)*4.,0.,1.));
        }
    }
    // Finished ones ride out on the left
    for(int I=Set.Sent.Num()-1;I>=0;--I)
    {
        const double Age=R.Clock-Set.Sent[I].Born,Run=Age*Age*1500+Age*180;const double X=Tx-40-Run;if(X<-140){Set.Sent.RemoveAt(I);continue;}
        Carton(UI,X,Ty+2,Sizes[FMath::Clamp(Set.Sent[I].Size,0,2)]*.92,0,1);
    }
    // Three boxes to choose from
    const TCHAR* Names[]={TEXT("小箱"),TEXT("中箱"),TEXT("大箱")};
    for(int I=0;I<3;++I)
    {
        const double Wide=Sizes[I]+70,A=UI.Hover(Px[I]-Wide*.5,Base-Sizes[I]*.95,Wide,Sizes[I]*.95+30,TEXT("PartyBox"),I);const bool Away=Q.Closing>0&&Q.Box==I;
        UI.Mask(3,Px[I]-Sizes[I]*.62,Base-14,Sizes[I]*1.24,30,0x4a5a63,.35);if(!Away)Carton(UI,Px[I],Base-A*7,Sizes[I]*(1+A*.04),1,0);
        UI.Round(Px[I]-52,Base+10,30,30,10,Deep);UI.Txt(N(I+1),Px[I]-37,Base+25.5,17,White,1,0,1,true);UI.Txt(Names[I],Px[I]-14,Base+25.5,18,Ink,0,0,1,true);
    }
    {
        const double X=UI.W*.5+430,Y=UI.H-128,A=UI.Hover(X,Y,196,76,TEXT("PartyWrap"),0);const bool Need=Q.Busy&&!Q.Wrapped&&Q.Closing<=0&&Tide::PackThings[Q.Now.Thing].Breaks;
        UI.Shade(X,Y,196,76,22,.25);UI.Round(X,Y-A*3,196,76,22,Need?Gold:Fresh);for(int I=0;I<8;++I)UI.Dot(X+26+I%4*13,Y+31+I/4*14-A*3,5.4,Need?White:0xbfe6f4);
        UI.Txt(TEXT("空格"),X+90,Y+27-A*3,17,Need?0x4a3200:Ink,0,0,1,true);UI.Txt(TEXT("包装"),X+90,Y+51-A*3,15,Need?0x7a5600:Muted,0,0,1,true);
    }
    for(const auto& Note:R.Notes)
    {
        const double Age=R.Clock-Note.Born,Alpha=FMath::Clamp((1.5-Age)*2.4,0.,1.);if(Alpha<=0)continue;const bool Bad=Note.Kind==FPartyNote::Bad;const double Size=Note.Kind==FPartyNote::Great?26:23,Wide=UI.Len(Note.Text,Size,0,true)+34;
        const double X=Note.At.X>.5?Bx+120:Tx,Y=Ty-236-Age*30;UI.Round(X-Wide*.5,Y-21,Wide,42,18,Bad?0xe8424e:Note.Kind==FPartyNote::Great?Gold:Deep,Alpha*.95);UI.Txt(Note.Text,X,Y+.5,Size,Note.Kind==FPartyNote::Great?0x4a3200:White,1,0,Alpha,true);
    }
    // The man from the parcel service has an opinion on everything
    {
        const auto& L=P.Game.S.Lands[0];int Face_=12;for(const auto& One:L.People)if(One.Name==Tide::Names[12])Face_=Tide::PortraitIndex(One);
        const double X=UI.W*.095,Y=UI.H-118,Nod=P.Subtle?0:FMath::Sin(T*2.2)*3;UI.Mask(3,X-70,Y+52,140,26,0x4a5a63,.3);UI.Dot(X,Y+Nod*.4,66,White);UI.Dot(X,Y+Nod*.4,61,0x9fd9f0);UI.Face(Face_,X,Y+Nod*.4,122);
        const double Age=R.Clock-Set.Quipped;if(!Set.Quip.IsEmpty()&&Age>=0&&Age<3.4)
        {
            const double Pop=P.Subtle?1.:EaseOut(Age*5.),Alpha=FMath::Clamp((3.4-Age)*3.,0.,1.),Wide=UI.Len(Set.Quip,17,0,true)+32;UI.Shade(X-40,Y-128+(1-Pop)*14,Wide,44,18,.2*Alpha);UI.Round(X-40,Y-128+(1-Pop)*14,Wide,44,18,Fresh,Alpha);
            for(int I=0;I<9;++I)UI.Rect(X-8+I*.9,Y-85+(1-Pop)*14+I*1.4,16-I*1.8,1.6,Fresh,Alpha);UI.Txt(Set.Quip,X-24,Y-105.5+(1-Pop)*14,17,Ink,0,0,Alpha,true);
        }
    }
    UI.ShiftX=0;if(Bare)return;
    PartyHead(UI,R,Harbor::Parcel,TEXT("完成 ")+N(Q.Packed),Harbor::Warn,FString::Printf(TEXT("出错 %d"),Q.Big+Q.Broken+Q.Fallen));
    PartyFoot(UI,R,Tide::PartyOf(Tide::CanoeRace).How);UI.ShiftX=0;
}
// ------------------------------------------------------------------ front desk
constexpr uint32 DeskInk[]={0x14b8a6,0x2f80ed,0xff6b5b,0x8267d6,0xf0a020,0x3aa655,0xe05a9b,0x5b7c99};
void Nights(AHarborHUD& UI,double X,double Y,const Tide::FDeskGuest& Guest,double Cell,uint32 Paint)
{
    for(int D=0;D<3;++D){const bool On=D>=Guest.From&&D<Guest.From+Guest.Nights;UI.Round(X+D*(Cell+4),Y,Cell,20,6,On?Paint:Soft);UI.Txt(N(D+1),X+D*(Cell+4)+Cell*.5,Y+10.5,12.5,On?White:Ghost,1,0,1,true);}
}
void ViewTag(AHarborHUD& UI,double X,double Y,int Wish,bool Want)
{
    if(!Wish)return;const FString Text=FString(Wish==1?TEXT("海景"):TEXT("安静"));(void)Want;const double Wide=UI.Len(Text,13.5,0,true)+18;
    UI.Round(X,Y-11,Wide,22,8,Wish==1?Sky:Leaf);UI.Txt(Text,X+Wide*.5,Y+.5,13.5,Wish==1?0x1f62c4:0x0b7d73,1,0,1,true);
}
void DeskScreen(AHarborHUD& UI,FParty& R)
{
    auto& P=*UI.Captain;auto& Q=R.Desk;const double W=1130,H=640,X=(UI.W-W)*.5+(P.Subtle?0:FMath::Sin(P.T*61)*R.Shake*6),Y=148;
    UI.Rect(0,0,UI.W,UI.H,0x0f1f29,.52);UI.Shade(X,Y,W,H,28,.4);UI.Round(X,Y,W,H,28,Paper);
    // Who is at the desk
    UI.Txt(TEXT("前台"),X+28,Y+32,21,Ink,0,0,1,true);UI.Txt(FString::Printf(TEXT("排队 %d"),Q.Queue.Num()),X+330,Y+33,15,Muted,2);
    for(int I=0;I<3;++I)
    {
        const double U=Y+58+I*146;const bool On=Q.Chosen==I&&Q.Hand[I]>=0;UI.Round(X+20,U,318,136,18,Soft,.7);
        if(Q.Hand[I]<0)continue;
        const auto& Guest=Q.Guests[Q.Hand[I]];const double In=P.Subtle?1.:EaseOut((R.Clock-Guest.Born)*4.),A=UI.Hover(X+20,U,318,136,TEXT("PartyHand"),I),L=X+20-(1-In)*60;UI.Opacity=In;
        const double Share=FMath::Clamp(Guest.Left/Guest.Patience,0.,1.),Hurry=Share<.3&&!P.Subtle?FMath::Sin(P.T*30)*2.4*(1-Share/.3):0;
        if(On)UI.Round(L-4+Hurry,U-4,326,144,21,Gold);UI.Shade(L+Hurry,U-A*2,318,136,18,.16);UI.Round(L+Hurry,U-A*2,318,136,18,Fresh);
        const uint32 Paint=DeskInk[Q.Hand[I]%8];UI.Dot(L+46+Hurry,U+48,31,0xdceff2);UI.Face(1+Guest.Look%48,L+46+Hurry,U+48,62);
        UI.Txt(N(Guest.Party)+TEXT(" 人  ")+N(Guest.Nights)+TEXT(" 晚"),L+88+Hurry,U+30,18,Ink,0,0,1,true);
        Nights(UI,L+88+Hurry,U+50,Guest,40,Paint);ViewTag(UI,L+88+Hurry,U+90,Guest.Wish,true);if(!Guest.Wish)UI.Txt(TEXT(""),L+88+Hurry,U+90,14.5,Muted);
        UI.Round(L+276+Hurry,U+12,28,28,9,On?Gold:Soft);UI.Txt(N(I+1),L+290+Hurry,U+26.5,15.5,On?0x4a3200:Muted,1,0,1,true);
        UI.Meter(L+18+Hurry,U+118,282,7,Share,Share>.55?Jade:Share>.28?Gold:Coral,Rule);UI.Opacity=1;
    }
    UI.Button(X+20,Y+H-108,318,44,TEXT("拒绝   R"),TEXT("PartyNo"),0,0,OnLight);
    UI.Txt(TEXT("1 2 3 选人   ↑ ↓ 选房   回车"),X+179,Y+H-36,13.5,Ghost,1,318);
    // The plan
    const double Gx=X+362,Gy=Y+58,Head=178,Cell=(W-362-24-Head)/3.,Tall=84;const TCHAR* Days[]={TEXT("第 1 晚"),TEXT("第 2 晚"),TEXT("第 3 晚")};
    for(int D=0;D<3;++D)UI.Txt(Days[D],Gx+Head+Cell*(D+.5),Y+33,17,Ink,1,0,1,true);
    const auto* Now=Q.Hand[Q.Chosen]>=0?&Q.Guests[Q.Hand[Q.Chosen]]:nullptr;Set.Hover=-1;
    for(int I=0;I<Q.Rooms.Num();++I)
    {
        const auto& Room=Q.Rooms[I];const double U=Gy+I*(Tall+6);const bool Over=UI.Mx>=Gx&&UI.Mx<Gx+Head+Cell*3&&UI.My>=U&&UI.My<U+Tall;if(Over){Set.Hover=I;Q.Row=I;}
        UI.Hover(Gx,U,Head+Cell*3,Tall,TEXT("PartyRoom"),I);const bool At=Q.Row==I,Fits=Now&&Q.Fits(*Now,I);
        UI.Round(Gx,U,Head+Cell*3,Tall,16,Fresh);if(At)UI.Round(Gx,U,Head+Cell*3,Tall,16,Fits?0xdff6ee:0xffece8);
        UI.Txt(Room.Label,Gx+18,U+27,22,Ink,0,0,1,true);for(int B=0;B<Room.Beds;++B)UI.Icon(Harbor::Bed,Gx+30+B*27,U+59,25);ViewTag(UI,Gx+82,U+27,Room.View,false);
        for(int D=0;D<3;++D)UI.Round(Gx+Head+D*Cell+4,U+8,Cell-8,Tall-16,12,Soft,Room.Who[D]>=0?0:.85);
        for(int D=0;D<3;)
        {
            const int Who=Room.Who[D];if(Who<0){++D;continue;}
            const auto& Guest=Q.Guests[Who];const double Age=R.Clock-Guest.Gone,Grow=P.Subtle?1.:FMath::Clamp(Age*6.,0.,1.),Wide=(Cell*Guest.Nights-8)*Grow;const bool Glad=Guest.Wish&&Guest.Wish==Room.View;
            UI.Round(Gx+Head+D*Cell+4,U+8,Wide,Tall-16,12,DeskInk[Who%8]);
            if(Grow>.8){UI.Dot(Gx+Head+D*Cell+38,U+Tall*.5,25,White,.92);UI.Face(1+Guest.Look%48,Gx+Head+D*Cell+38,U+Tall*.5,49);UI.Txt(N(Guest.Party)+TEXT(" 人"),Gx+Head+D*Cell+72,U+Tall*.5-(Glad?9:0),16.5,White,0,0,1,true);if(Glad)UI.Txt(Guest.Wish==1?TEXT("海景"):TEXT("安静"),Gx+Head+D*Cell+72,U+Tall*.5+12,13,White,0,Cell*Guest.Nights-84);}
            D+=Guest.Nights;
        }
        if(At&&Now){const double A=Gx+Head+Now->From*Cell+4,B=Cell*Now->Nights-8;const uint32 K=Fits?Sea:Coral;const double Beat=P.Subtle?.7:.55+.25*FMath::Sin(P.T*8);for(double V:{U+8.,U+Tall-8.})UI.Stroke(A+10,V,A+B-10,V,3.4,K,Beat);for(double V:{A,A+B})UI.Stroke(V,U+18,V,U+Tall-18,3.4,K,Beat);if(Fits)UI.Rect(A+4,U+12,B-8,Tall-24,K,.12);}
    }
    for(const auto& Note:R.Notes)
    {
        const double Age=R.Clock-Note.Born,Alpha=FMath::Clamp((1.3-Age)*2.6,0.,1.);if(Alpha<=0)continue;const bool Bad=Note.Kind==FPartyNote::Bad;const double Size=Note.Kind==FPartyNote::Great?22:19,Wide=UI.Len(Note.Text,Size,0,true)+30;
        const double Nx=Note.At.X<0?X+179:Note.At.X>0?Gx+Head+Cell*Note.At.X:Gx+Head+Cell*1.5,Ny=(Note.At.X<0?Y+126+Note.At.Y*146:Gy+Note.At.Y*(Tall+6)+Tall*.5)-(P.Subtle?40:18+EaseOut(Age*3.5)*30);
        UI.Round(Nx-Wide*.5,Ny-19,Wide,38,16,Bad?0xe8424e:Note.Kind==FPartyNote::Great?Gold:Deep,Alpha*.95);UI.Txt(Note.Text,Nx,Ny+.5,Size,Note.Kind==FPartyNote::Great?0x4a3200:White,1,0,Alpha,true);
    }
    UI.Meter(Gx,Y+H-28,Head+Cell*3,12,Q.Filled()/18.,Q.Filled()>=17?Gold:Sea,Rule);
    PartyHead(UI,R,Harbor::Bed,FString::Printf(TEXT("入住 %d%%"),Q.Filled()*100/18),Harbor::Love,FString::Printf(TEXT("满意 %d"),Q.Pleased));
    PartyFoot(UI,R,Tide::PartyOf(Tide::NationalDay).How);
}
// ------------------------------------------------------------------ fireworks
void FireScreen(AHarborHUD& UI,FParty& R)
{
    auto& P=*UI.Captain;const auto& Q=R.Fire;UI.Opacity=1;const double Now=R.Stage==1?R.Clock-FParty::CountIn:R.Clock;
    UI.Mask(5,0,UI.H-200,UI.W,200,0x0a1420,.55);UI.Mask(6,0,0,UI.W,140,0x0a1420,.45);
    const double Left=Tide::FFireGame::Midnight-Now;
    for(int I=Q.Shots.Num()-1;I>=0;--I)
    {
        const auto& Shot=Q.Shots[I];const double To=Shot.At-Now,X=Shot.P.X*UI.W,Y=Shot.P.Y*UI.H,Size=Shot.Large?92:46;const uint32 K=Shot.Large?0xffe28a:PartyInk[Shot.Lane];
        if(Shot.State)
        {
            const double Age=Now-Shot.Done;if(Age>.7)continue;
            if(Shot.State==3){UI.Txt(TEXT("错过"),X,Y-Age*20,18,0xb7c3cc,1,0,1-Age*1.4,true);continue;}
            const double Spread=Size*(1+EaseOut(Age*2.)*1.6);PartyRing(UI,X,Y,Spread,0,1,(Shot.State==1?7:4)*(1-Age*1.4)+.5,K,1-Age*1.4);continue;
        }
        if(To>1.35||To<-.3)continue;
        const double In=FMath::Clamp((1.35-To)*4.,0.,1.),Close_=FMath::Clamp(To/1.35,0.,1.);
        UI.Dot(X,Y,Size,0x0a1420,.38*In);PartyRing(UI,X,Y,Size,0,1,5,K,In);PartyRing(UI,X,Y,Size+Close_*118,0,1,3.4,White,.75*In*(1-Close_*.55));
        if(!Shot.Large){UI.Txt(N(Shot.Lane+1),X,Y,30,White,1,0,In,true);}else UI.Txt(TEXT("放！"),X,Y,40,White,1,0,In,true);
        // The rocket on its way up
        const double T=1-Close_,Sx=X+(Shot.Lane-1.5)*26,Sy=UI.H*.86;const FVector2D Head(FMath::Lerp(Sx,X,T),FMath::Lerp(Sy,Y,1-FMath::Square(1-T)));
        for(int J=0;J<11;++J){const double Tj=FMath::Max(0.,T-J*.028);const FVector2D B(FMath::Lerp(Sx,X,Tj)+(P.Subtle?0:FMath::Sin(P.T*40+J*2+I)*J*.28),FMath::Lerp(Sy,Y,1-FMath::Square(1-Tj)));UI.Dot(B.X,B.Y,5.2-J*.42,J<3?0xfff2c8:0xff9a4a,(1-J/11.)*In);}
        UI.Mask(10,Head.X-26,Head.Y-26,52,52,0xffe6b0,.8*In);
    }
    const double Keys=FMath::Clamp((Left+1.4)*2.5,0.,1.);if(Keys>0)for(int I=0;I<4;++I) // nothing left to press after midnight
    {
        const double X=UI.W*.5+(I-1.5)*104,Y=UI.H-66,A=UI.Hover(X-44,Y-36,88,72,TEXT("PartyFire"),I);double Hot=0;for(const auto& Shot:Q.Shots)if(!Shot.State&&(Shot.Large||Shot.Lane==I)&&FMath::Abs(Shot.At-Now)<.3)Hot=1;
        UI.Shade(X-40,Y-32,80,64,20,.3*Keys);UI.Round(X-40,Y-32-A*3,80,64,20,PartyInk[I],.92*Keys);if(Hot>0)UI.Round(X-40,Y-32-A*3,80,64,20,White,.35*Keys);UI.Txt(N(I+1),X,Y-A*3,30,White,1,0,Keys,true);
    }
    for(const auto& Note:R.Notes)
    {
        const double Age=R.Clock-Note.Born,Alpha=FMath::Clamp((1.2-Age)*2.6,0.,1.);if(Alpha<=0)continue;const bool Great=Note.Kind==FPartyNote::Great;
        const double X=Note.At.IsNearlyZero()?UI.W*.5:Note.At.X*UI.W,Y=Note.At.IsNearlyZero()?UI.H-140:Note.At.Y*UI.H-64-Age*30;UI.Txt(Note.Text,X,Y,Great?52:21,Great?0xffe28a:Note.Kind==FPartyNote::Bad?0xffb0a6:White,1,0,Alpha,true);
    }
    if(R.Stage==2&&Left>0&&Left<=10.2)
    {
        const int Count=FMath::CeilToInt(Left);UI.Txt(N(Count),UI.W*.5,UI.H*.64,130*(P.Subtle?1.:1.35-.35*FMath::Min(1.,(Count-Left)*4.)),White,1,0,.55+.4*(1-(Count-Left)),true);
    }
    if(R.Stage==2&&Left<=0&&Left>-4.5){const double Pop=P.Subtle?1.:FMath::Min(1.,-Left*3.);UI.Txt(TEXT("新年快乐"),UI.W*.5,UI.H*.64,96*(1.4-.4*Pop),0xffe28a,1,0,FMath::Clamp(4.5+Left,0.,1.),true,.12);}
    PartyHead(UI,R,Harbor::Star,FString::Printf(TEXT("成功 %d"),Q.Perfect+Q.Fine),Harbor::Tick,FString::Printf(TEXT("完美 %d"),Q.Perfect),false,true);
    PartyFoot(UI,R,Tide::PartyOf(Tide::NewYear).How);
}
// ------------------------------------------------------------------ the stage on the water
using Tide::Fest::StageDeep;using Tide::Fest::StageUp;using Tide::Fest::StageWide;   // the stage belongs to the festival, see IslandFair.h. The game only takes place on it
FVector2D OnSite(double X,double Y){return Set.Sea.On(X,Y);}                       // tiles: X inland from the edge of the sand, Y to the right for whoever looks at the sea
FVector StageAt(FVector2D On,double Up=0){return Set.Sea.Stage(On,Up);}
void FindSite(const Tide::FSim& G,bool City){Set.Sea=Tide::Fest::Waterside(G,City?Tide::NewYear:Tide::MusicFest);}
void LightScreen(AHarborHUD& UI,FParty& R)
{
    auto& P=*UI.Captain;const auto& Q=R.Lights;UI.Opacity=1;UI.Mask(6,0,0,UI.W,150,0x0a1420,.5);UI.Mask(5,0,UI.H-210,UI.W,210,0x0a1420,.62);
    auto Put=[&](const FVector& At){const FVector V=UI.Surface()->Project(At);return FVector2D(V.X/UI.Sc,V.Y/UI.Sc);};
    const uint32 K=PartyInk[Q.Paint];const auto Spot=Put(StageAt(Q.Lamp,2)),Edge=Put(StageAt(Q.Lamp+FVector2D(Tide::FLightGame::Radius,0),2));const double Rx=FMath::Abs(Edge.X-Spot.X),Ry=Rx*.42;
    const bool On=FVector2D::Distance(Q.Lamp,Q.Singer)<Tide::FLightGame::Radius;
    // Two beams from above that meet where the lamp points
    for(double Side:{-1.,1.})
    {
        const FVector2D From(UI.W*(.5+Side*.36),-40);
        for(int Layer=0;Layer<2;++Layer)
        {
            const double Half=Rx*(Layer?.55:1.08),Top=Layer?5:13,Power=Layer?.42:.50;const FVector2D To(Spot.X,Spot.Y+Ry*.25),L0=From-FVector2D(Top,0),R0=From+FVector2D(Top,0),L1=To-FVector2D(Half,0),R1=To+FVector2D(Half,0);
            const FVector2D Points[]={L0,From,To,L0,To,L1,From,R0,R1,From,R1,To};const double Low=Power*.72,Shares[]={0,Power,Low,0,Low,0,Power,0,0,Power,0,Low};UI.Fan(Points,Shares,Layer?uint32(White):K);
        }
        UI.Mask(10,From.X-90,From.Y-40,180,180,K,.8);UI.Mask(10,From.X-34,From.Y+16,68,68,White,.9);
    }
    UI.Mask(7,Spot.X-Rx*1.5,Spot.Y-Ry*1.6,Rx*3,Ry*3.2,K,.55);
    for(int I=0;I<40;++I){const double A=I/40.*2*PI,B=(I+1)/40.*2*PI;UI.Stroke(Spot.X+FMath::Cos(A)*Rx,Spot.Y+FMath::Sin(A)*Ry,Spot.X+FMath::Cos(B)*Rx,Spot.Y+FMath::Sin(B)*Ry,On?4.:2.4,On?White:K,On?.95:.7);}
    // What the crowd shouts
    if(Q.Ask>=0)
    {
        const double Age=R.Clock-Q.Asked,Left=1-Age/3.4,Pop=P.Subtle?1.:1.+.25*FMath::Max(0.,1-Age*5.);const FString Text=FString(PartyInkNames[Q.Ask])+TEXT("的！");
        const double X=UI.W*.5,Y=UI.H-206;UI.Shade(X-92*Pop,Y-34*Pop,184*Pop,68*Pop,26,.35);UI.Round(X-92*Pop,Y-34*Pop,184*Pop,68*Pop,26,PartyInk[Q.Ask]);UI.Txt(Text,X,Y,34*Pop,White,1,0,1,true);UI.Meter(X-70,Y+40,140,6,Left,White,Petrol);
    }
    for(int I=0;I<4;++I)
    {
        const double X=UI.W*.5+(I-1.5)*112,Y=UI.H-66,A=UI.Hover(X-48,Y-36,96,72,TEXT("PartyInk"),I);
        if(Q.Paint==I)UI.Round(X-48,Y-38-A*3,96,76,24,White);UI.Shade(X-43,Y-33,86,66,20,.3);UI.Round(X-43,Y-33-A*3,86,66,20,PartyInk[I]);UI.Txt(N(I+1),X-14,Y-A*3,27,White,1,0,1,true);UI.Txt(PartyInkNames[I],X+16,Y-A*3,20,White,1,0,1,true);
    }
    for(const auto& Note:R.Notes)
    {
        const double Age=R.Clock-Note.Born,Alpha=FMath::Clamp((1.4-Age)*2.4,0.,1.);if(Alpha<=0)continue;const bool Bad=Note.Kind==FPartyNote::Bad;const double Wide=UI.Len(Note.Text,22,0,true)+32;
        UI.Round(UI.W*.5-Wide*.5,UI.H*.30-20-Age*26,Wide,40,17,Bad?0xe8424e:Gold,Alpha*.95);UI.Txt(Note.Text,UI.W*.5,UI.H*.30+.5-Age*26,22,Bad?White:0x4a3200,1,0,Alpha,true);
    }
    PartyHead(UI,R,Harbor::Flame,TEXT("气氛 ")+N(FMath::RoundToInt(Q.Cheer*100)),Harbor::Lantern,FString::Printf(TEXT("照中 %d%%"),R.Clock>1&&R.Stage>=2?int(100*Q.Lit/R.Clock+.5):0),true,true);
    PartyFoot(UI,R,Tide::PartyOf(Tide::MusicFest).How);
}
void PartyResult(AHarborHUD& UI,const FParty& R)
{
    auto& P=*UI.Captain;const double W=600,H=436,X=(UI.W-W)*.5,Y=(UI.H-H)*.5;const int Stars=R.Stars();
    if(R.Game==Tide::GamePack)PackScreen(UI,R,true);
    UI.Rect(0,0,UI.W,UI.H,0x0f1f29,.45);UI.Hits.Add({0,0,UI.W,UI.H,NAME_None,0,0});UI.Shade(X,Y,W,H,30,.36);UI.Round(X,Y,W,H,30,Fresh);
    const int Picture=R.Game==Tide::GameSurf?int(Harbor::Surfboard):R.Game==Tide::GamePack?int(Harbor::Parcel):R.Game==Tide::GameDesk?int(Harbor::Bed):R.Game==Tide::GameFire?int(Harbor::Star):int(Harbor::Music);UI.Icon(Picture,X+W*.5,Y+44,92);
    for(int I=0;I<3;++I){const double T=FMath::Clamp((Set.Over-.25-I*.22)*4.,0.,1.),Pop=P.Subtle?1.:T<1?T*(1.7-.7*T):1.;UI.Icon(Star,X+W*.5+(I-1)*72,Y+128-(I==1?8:0),58,.16);if(I<Stars&&Pop>0)UI.Icon(Star,X+W*.5+(I-1)*72,Y+128-(I==1?8:0),58*Pop);}
    static const TCHAR* Says[6][4]={{TEXT(""),TEXT(""),TEXT(""),TEXT("")},
        {TEXT("“灯呢？灯在哪儿呢？”"),TEXT("“有一半时间照着人了，挺好。”"),TEXT("“台下都站起来了。后排的也站了。”"),TEXT("“总统，下一场巡演去东澜，您去不去？”")},
        {TEXT("“这批先别发，我重新打一遍。”"),TEXT("“发是能发，就是费纸箱。”"),TEXT("“行啊，比上一个临时工强。他是我儿子。”"),TEXT("“您这手速，去年怎么不来？”")},
        {TEXT("“大厅还坐着好几家呢，您先别走。”"),TEXT("“差不多吧，剩下的让他们睡帐篷。”"),TEXT("“快满了，就剩一间朝马路的。”"),TEXT("“一间不剩。门口那块“有房”的牌子我收了啊。”")},
        {TEXT("“是不是没点着？我去看看……哎呀。”"),TEXT("“中间那几个哑了，没事，都在看手机。”"),TEXT("“小孩说还要看一遍。”"),TEXT("“手都拍红了。新年快乐啊总统！”")},
        {TEXT("“水挺咸吧？明年再来。”"),TEXT("“站起来就算赢，我头一年光喝水了。”"),TEXT("“可以啊总统，就差那么一点。”"),TEXT("“奖杯放店里行不行？能多租出去好几块板。”")}};
    UI.Txt(Says[FMath::Clamp(R.Game,0,5)][Stars],X+W*.5,Y+180,18,Ink,1,W-60);
    FString Names[4],Values[4];auto Row=[&](int I,const TCHAR* Name,const FString& Value){Names[I]=Name;Values[I]=Value;};
    if(R.Game==Tide::GamePack){Row(0,TEXT("完成"),N(R.Pack.Packed));Row(1,TEXT("箱子过大"),N(R.Pack.Big));Row(2,TEXT("破损"),N(R.Pack.Broken+R.Pack.Fallen));Row(3,TEXT("连击"),N(R.Best));}
    if(R.Game==Tide::GameDesk){Row(0,TEXT("住满"),N(R.Desk.Filled()*100/18)+TEXT("%"));Row(1,TEXT("入住"),N(R.Desk.Placed));Row(2,TEXT("流失"),N(R.Desk.Lost));Row(3,TEXT("满意"),Ratio(R.Desk.Pleased,R.Desk.Wishes));}
    if(R.Game==Tide::GameFire){Row(0,TEXT("完美"),N(R.Fire.Perfect));Row(1,TEXT("良好"),N(R.Fire.Fine));Row(2,TEXT("错过"),N(R.Fire.Missed));Row(3,TEXT("连击"),N(R.Best));}
    if(R.Game==Tide::GameLights){Row(0,TEXT("照中"),N(FMath::RoundToInt(100*R.Lights.Lit/FMath::Max(1.,R.Clock)))+TEXT("%"));Row(1,TEXT("气氛"),N(FMath::RoundToInt(R.Lights.Cheer*100)));Row(2,TEXT("换色"),Ratio(R.Lights.Right,R.Lights.Calls));Row(3,TEXT("连击"),N(R.Best));}
    if(R.Game==Tide::GameSurf){Row(0,TEXT("名次"),FString::Printf(TEXT("第 %d"),R.Surf.Rank()));Row(1,TEXT("总分"),FString::Printf(TEXT("%.1f"),R.Surf.Total()));Row(2,TEXT("浪管"),FString::Printf(TEXT("%.1f 秒"),R.Surf.Deepest));Row(3,TEXT("摔倒"),N(R.Surf.Falls));}
    for(int I=0;I<4;++I){const double A=X+28+I*137;UI.Round(A,Y+210,131,78,16,Soft);UI.Txt(Names[I],A+65.5,Y+233,14.5,Muted,1);UI.Txt(Values[I],A+65.5,Y+264,20,Ink,1,122,1,true);}
    UI.Button(X+W*.5-120,Y+346,240,54,TEXT("完成"),TEXT("PartyDone"),0,0,Primary);
}
// The machine that plays for pictures and the playthrough
void Robot(AIslandCaptain& P,FParty& R,double Dt)
{
#if TIDE_TOOLS
    if(!Set.Auto||R.Stage!=2)return;Set.Think-=Dt;
    if(R.Game==Tide::GameLights){Set.Aim=R.Lights.Singer+FVector2D(.05*FMath::Sin(P.T*3),0);if(R.Lights.Ask>=0&&R.Clock-R.Lights.Asked>.8)R.Colour(R.Lights.Ask);return;}
    if(R.Game==Tide::GameFire){for(const auto& Shot:R.Fire.Shots)if(!Shot.State&&R.Clock>=Shot.At-.03&&R.Clock<Shot.At+.2){R.Burst(Shot.Lane);break;}return;}
    if(Set.Think>0)return;
    if(R.Game==Tide::GamePack&&R.Pack.Busy&&R.Pack.Closing<=0){const auto& Thing=Tide::PackThings[R.Pack.Now.Thing];if(Thing.Breaks&&!R.Pack.Wrapped){R.Wrap();Set.Think=.25;}else{R.Close(Thing.Size);Set.Think=.75;}}
    if(R.Game==Tide::GameDesk&&R.Desk.Hand[R.Desk.Chosen]>=0)
    {
        const auto& Guest=R.Desk.Guests[R.Desk.Hand[R.Desk.Chosen]];int Best=-1;double Good=1e9;
        for(int I=0;I<R.Desk.Rooms.Num();++I)if(R.Desk.Fits(Guest,I)){const double V=R.Desk.Rooms[I].Beds-Guest.Party+(Guest.Wish&&Guest.Wish!=R.Desk.Rooms[I].View?1.5:0);if(V<Good){Good=V;Best=I;}}
        if(Best>=0){R.Desk.Row=Best;R.Assign(Best);}else R.Refuse();Set.Think=1.5;
    }
#else
    (void)P;(void)R;(void)Dt;
#endif
}
}
namespace Harbor
{
Tide::Clay::Harbour::FShore PartyShore(const Tide::FSim& G){return Tide::Fest::Waterside(G,Tide::SurfCup).Shore;}
bool PartyPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Festival)return false;
    auto& R=UI.Captain->Party;UI.Opacity=1;UI.ShiftY=0;
    if(R.Stage==3){PartyResult(UI,R);return true;}
    switch(R.Game){case Tide::GamePack:PackScreen(UI,R);break;case Tide::GameDesk:DeskScreen(UI,R);break;case Tide::GameFire:FireScreen(UI,R);break;case Tide::GameSurf:SurfScreen(UI,R);break;default:LightScreen(UI,R);break;}
    return true;
}
bool PartyCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;auto& R=P.Party;
    if(Id==TEXT("Party"))
    {
#if TIDE_TOOLS
        if(B>0&&B<=Tide::CountFestivals)   // for pictures: the last day of festival B-1 at a fitting hour
        {
            G.S.Day=Tide::Festivals[B-1].Until;G.S.Festivals.PlayedDay=0;G.S.Weather=Tide::Sunny;G.S.Minute=B-1==Tide::MusicFest?19*60+30:B-1==Tide::NewYear?21*60:14*60+30;++G.SceneRevision;
            if(A==7)for(auto& Place:G.Here().Places)if(Place.Kind==Tide::JuiceBar){Place.Kind=Tide::ParcelStation;break;}
        }
#endif
        const int Festival=Tide::FestivalOn(G.S.Day);
        if(const FString Issue=Tide::PartyIssue(G);!Issue.IsEmpty()){G.Fail(Issue);return true;}
        if(Festival==Tide::IslandRun){P.Command(TEXT("Race"));return true;}
        if(Festival==Tide::MayDay){P.Command(TEXT("IceRun"));return true;}
        if(Festival==Tide::BeerFest){P.Command(TEXT("Contest"));return true;}
        if(Tide::OpenParty(G,R)){const bool Auto=Set.Auto;Set=FPartyScene();Set.Auto=Auto;FindSite(G,R.Game==Tide::GameFire);if(R.Game==Tide::GameSurf)BeginSurf(P);P.Route.Reset();P.Show(EPage::Festival);P.Sfx(1);}
        return true;
    }
#if TIDE_TOOLS
    if(Id==TEXT("PartyAuto")){Set.Auto=A!=0;SurfSkill(A==2?1.:A==3?1.9:.65);return true;}
    if(Id==TEXT("PartySkip")){if(R.Stage==1){R.Stage=2;R.Clock=0;}const double To=A;while(R.Stage==2&&R.Clock<To){SurfHand(P,1./30,R.Game==Tide::GameSurf);R.Tick(1./30,Set.Aim);Robot(P,R,1./30);if(R.Game==Tide::GameSurf)SurfTick(P,1./30);}return true;}
#endif
    if(Id==TEXT("PartyQuit")){R.Stage=0;P.Show(EPage::Play);return true;}
    if(Id==TEXT("PartyDone"))
    {
        const auto Pay=Tide::CloseParty(G,R);P.Show(EPage::Play);P.Sfx(8);
        G.Report(Pay.Fame?FString::Printf(TEXT("收入 +%s  人气 +%d"),*N(Pay.Yuan),Pay.Fame):FString::Printf(TEXT("收入 +%s"),*N(Pay.Yuan)));return true;
    }
    if(Id==TEXT("PartyBox")){P.Sfx(R.Close(A)?(R.Pack.Result==3?6:5):1);return true;}
    if(Id==TEXT("PartyWrap")){if(R.Wrap())P.Sfx(2);return true;}
    if(Id==TEXT("PartyHand")){R.Turn(A);P.Sfx(1);return true;}
    if(Id==TEXT("PartyRoom")){P.Sfx(R.Assign(A)?8:6);return true;}
    if(Id==TEXT("PartyNo")){R.Refuse();P.Sfx(1);return true;}
    if(Id==TEXT("PartyFire")){P.Sfx(R.Burst(A)?3:6);return true;}
    if(Id==TEXT("PartyInk")){const int Right=R.Lights.Right;R.Colour(A);P.Sfx(R.Lights.Right>Right?8:1);return true;}
    return false;
}
bool PartyKeys(AIslandCaptain& P,APlayerController& PC,bool Left)
{
    auto& R=P.Party;auto* UI=Cast<AHarborHUD>(PC.GetHUD());auto Press=[&](const FKey& K){return PC.WasInputKeyJustPressed(K);};
    if(R.Stage==3){if(Press(EKeys::Enter)||Press(EKeys::SpaceBar)){P.Command(TEXT("PartyDone"));return true;}if(Left&&UI)UI->Click();return true;}
    if(R.Game==Tide::GameSurf){SurfKeys(P,PC,Left);return true;}
    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four},Pads[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour};
    for(int I=0;I<4;++I)if(Press(Digits[I])||Press(Pads[I]))P.Command(R.Game==Tide::GamePack?FName(TEXT("PartyBox")):R.Game==Tide::GameDesk?FName(TEXT("PartyHand")):R.Game==Tide::GameFire?FName(TEXT("PartyFire")):FName(TEXT("PartyInk")),I);
    if(Press(EKeys::SpaceBar)&&R.Game==Tide::GamePack)P.Command(TEXT("PartyWrap"));
    if(R.Game==Tide::GameDesk)
    {
        const int Rows=FMath::Max(1,R.Desk.Rooms.Num());if(Press(EKeys::Down)||Press(EKeys::S))R.Desk.Row=(R.Desk.Row+1)%Rows;if(Press(EKeys::Up)||Press(EKeys::W))R.Desk.Row=(R.Desk.Row+Rows-1)%Rows;
        if(Press(EKeys::Enter)||Press(EKeys::SpaceBar))P.Command(TEXT("PartyRoom"),R.Desk.Row);if(Press(EKeys::R))P.Command(TEXT("PartyNo"));
    }
    if(R.Game==Tide::GameLights)
    {
        // The lamp follows the pointer, or the keys when there is no pointer about.
        const FVector2D Keys(double(PC.IsInputKeyDown(EKeys::D)||PC.IsInputKeyDown(EKeys::Right))-double(PC.IsInputKeyDown(EKeys::A)||PC.IsInputKeyDown(EKeys::Left)),double(PC.IsInputKeyDown(EKeys::W)||PC.IsInputKeyDown(EKeys::Up))-double(PC.IsInputKeyDown(EKeys::S)||PC.IsInputKeyDown(EKeys::Down)));
        static FVector2D Before=FVector2D::ZeroVector;
        if(!Keys.IsNearlyZero())Set.Aim+=Keys*FVector2D(1.9,1.1)*P.GetWorld()->GetDeltaSeconds();
        else if(P.MouseOK&&FVector2D::Distance(Before,P.Cursor)>.5)
        {
            FVector2D L0,R0,F0,B0;PC.ProjectWorldLocationToScreen(StageAt({-1,0}),L0);PC.ProjectWorldLocationToScreen(StageAt({1,0}),R0);PC.ProjectWorldLocationToScreen(StageAt({0,-.4}),F0);PC.ProjectWorldLocationToScreen(StageAt({0,.4}),B0);
            const double Across=R0.X-L0.X,Along=B0.Y-F0.Y;if(FMath::Abs(Across)>1&&FMath::Abs(Along)>1)Set.Aim=FVector2D(2*(P.Cursor.X-L0.X)/Across-1,-.4+.8*(P.Cursor.Y-F0.Y)/Along);Before=P.Cursor;
        }
        Set.Aim.X=FMath::Clamp(Set.Aim.X,-1.05,1.05);Set.Aim.Y=FMath::Clamp(Set.Aim.Y,-.45,.45);
    }
    if(!Left||!UI)return true;
    if(R.Game==Tide::GameFire&&P.Cursor.Y<UI->H*UI->Sc*.82&&!(P.Cursor.X<140*UI->Sc&&P.Cursor.Y<80*UI->Sc)){if(R.Burst(FVector2D(P.Cursor.X/(UI->W*UI->Sc),P.Cursor.Y/(UI->H*UI->Sc))))P.Sfx(3);return true;}
    UI->Click();return true;
}
bool PartyView(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift)
{
    if(P.Page!=EPage::Festival||!P.Party.Stage)return false;const double T=P.Subtle?0:P.T;
    if(P.Party.Game==Tide::GameLights){Look=OnSite(-2.15,0);Yaw=Set.Sea.Shore.Yaw+180+FMath::Sin(T*.12)*3;Pitch=-11;Zoom=1720;Lift=205;return true;}
    if(P.Party.Game==Tide::GameFire){Look=OnSite(-2.2,0);Yaw=Set.Sea.Shore.Yaw+180+FMath::Clamp(FMath::FindDeltaAngleDegrees(Set.Sea.Shore.Yaw+180,141.),-13.,13.)+FMath::Sin(T*.08)*2;Pitch=4;Zoom=1480;Lift=520;return true;}
    if(const auto* B=P.Game.Here().ById(P.Party.Place)){Look=Tide::Pt(B->Cell);Zoom=3300;Pitch=-40;return true;}
    return false;
}
void PartyTick(AIslandCaptain& P,float Dt)
{
    auto& R=P.Party;if(P.Page!=EPage::Festival){if(R.Stage)R.Stage=0;return;}
    if(!R.Stage){P.Show(EPage::Play);return;}
    if(R.Stage==3){if(Set.Over==0)P.Sfx(R.Stars()>=2?SfxWin:SfxFlop);Set.Over+=Dt;if(R.Game==Tide::GameSurf)SurfTick(P,FMath::Min(Dt,.05f));return;}
    if(R.Game==Tide::GameSurf)SurfHand(P,FMath::Min(Dt,.05f),Set.Auto);
    const int Count=R.Stage==1?int(R.Clock):-1,Stage=R.Stage,Packed=R.Pack.Packed+R.Pack.Big,Fallen=R.Pack.Fallen,Missed=R.Fire.Missed,Ask=R.Lights.Ask,Broken=R.Pack.Broken,Big=R.Pack.Big,Combo=R.Combo;const double Was=R.Clock;
    Robot(P,R,Dt);R.Tick(FMath::Min(Dt,.05f),Set.Aim);if(R.Game==Tide::GameSurf)SurfTick(P,FMath::Min(Dt,.05f));
    if(Stage==1&&(int(R.Clock)!=Count||R.Stage==2))P.Sfx(R.Stage==2?SfxGo:SfxTick);
    if(R.Game==Tide::GamePack){if(Set.Packed<Packed&&R.Pack.Closing<=0&&R.Pack.Result!=3){Set.Sent.Add({R.Pack.Box>=0?R.Pack.Box:Set.Hover>=0?Set.Hover:1,R.Clock});Set.Packed=Packed;}if(R.Pack.Closing>0)Set.Hover=R.Pack.Box;if(R.Pack.Fallen>Fallen)P.Sfx(6);}
    if(R.Game==Tide::GamePack)
    {
        const auto& K=R.Pack;const double Now=R.Clock;if(R.Stage==2&&Stage==1)Set.Speak(TEXT("都堆到门口了，快搭把手！"),0);
        if(K.Fallen>Fallen)Set.Speak(TEXT("又掉一个！"),Now);else if(K.Broken>Broken)Set.Speak(TEXT("轻点轻点！那是玻璃罐子！"),Now);else if(K.Big>Big)Set.Speak(TEXT("这箱子，能把我也装进去。"),Now);
        else if(R.Combo!=Combo&&R.Combo==10)Set.Speak(TEXT("可以啊总统！"),Now);else if(R.Combo!=Combo&&R.Combo==20)Set.Speak(TEXT("别停别停！"),Now);else if(R.Combo!=Combo&&R.Combo==32)Set.Speak(TEXT("我录下来给我儿子看。"),Now);
        else if(K.Stuck>.4&&Now-Set.Quipped>3)Set.Speak(TEXT("塞不进去就换个大的。"),Now);
    }
    if(R.Game==Tide::GameLights&&R.Lights.Ask>=0&&Ask<0)P.Sfx(9);
    if(R.Game==Tide::GameLights&&P.Scene&&P.Scene->Fx&&(Set.Glow-=Dt)<=0)
    {
        // The lamp really lights whoever stands in it
        Set.Glow=.05;P.Scene->Fx->Light(StageAt(R.Lights.Lamp,150),PartyInk[R.Lights.Paint],.16,4.5f,700,460);P.Scene->Fx->Light(StageAt({0,.1},330),0xdfe8ff,.16,.55f,1500,900);
    }
    if(R.Game==Tide::GameFire&&R.Stage==2)
    {
        const double Left=Tide::FFireGame::Midnight-R.Clock,Then=Tide::FFireGame::Midnight-Was;if(Left>0&&Left<10&&FMath::CeilToInt(Left)!=FMath::CeilToInt(Then))P.Sfx(1);
        // What was hit bursts for real, over the sea
        auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;auto* PC=Cast<APlayerController>(P.GetController());int X=0,Y=0;if(PC)PC->GetViewportSize(X,Y);
        if(Set.Lit.Num()!=R.Fire.Shots.Num())Set.Lit.Init(0,R.Fire.Shots.Num());
        for(int I=0;I<R.Fire.Shots.Num();++I)
        {
            const auto& Shot=R.Fire.Shots[I];if(!Shot.State||Set.Lit[I])continue;Set.Lit[I]=1;if(Shot.State==3||!Fx||!PC)continue;
            FVector From,Dir;if(!PC->DeprojectScreenPositionToWorld(float(Shot.P.X*X),float(Shot.P.Y*Y),From,Dir))continue;
            const FVector At=From+Dir*(P.LensReach*1.55);static const int Kinds[]={Tide::Fx::Peony,Tide::Fx::Halo,Tide::Fx::Willow,Tide::Fx::Posy,Tide::Fx::Palms,Tide::Fx::HeartShell,Tide::Fx::FishShell};
            Fx->Firework(At-FVector(0,0,420),420,PartyInk[Shot.Lane],Kinds[(I*3+Shot.Lane)%7],-.95,Shot.State==1?1.15:.72);
            if(Shot.Large){Set.Gala=0;Set.Galaxy=0;}
        }
        if(R.Fire.Missed>Missed)P.Sfx(6);
    }
    if(R.Game!=Tide::GameFire||!R.Stage)Set.Gala=-1;
    if(Set.Gala>=0)
    {
        // Midnight: the whole sky, one shell after the other, as many at a time as the particle pool can hold. Goes on behind the result card.
        auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;auto* PC=Cast<APlayerController>(P.GetController());int X=0,Y=0;if(PC)PC->GetViewportSize(X,Y);Set.Galaxy+=Dt;constexpr int Shells=44;
        static const int Kinds[]={Tide::Fx::Crown,Tide::Fx::Peony,Tide::Fx::Willow,Tide::Fx::Halo,Tide::Fx::Posy,Tide::Fx::Peony,Tide::Fx::HeartShell,Tide::Fx::Palms};
        while(Fx&&PC&&Set.Gala<Shells&&Set.Galaxy>=Set.Gala*(Set.Gala<8?.09:.17))
        {
            const int J=Set.Gala++;FVector From,Dir;const double U=.07+.86*FMath::Frac(J*.618034+.21),V=.10+.34*FMath::Frac(J*.754877+.1);if(!PC->DeprojectScreenPositionToWorld(float(U*X),float(V*Y),From,Dir))continue;
            Fx->Firework(From+Dir*(P.LensReach*(1.5+.3*(J%3)))-FVector(0,0,620),620,PartyInk[J%4],Kinds[J%8],J<8?-.95:-.6,J%8==0?1.3:1.);if(J%3==0)P.Sfx(12);
        }
    }
}
void PartyCast(AIslandCaptain& P,double Time)
{
    SurfCast(P,Time);const auto& R=P.Party;if(P.Page!=EPage::Festival||!R.Stage||!P.Scene||!P.Scene->Crowd||(R.Game!=Tide::GameLights&&R.Game!=Tide::GameFire))return;
    using namespace Tide::Folk;auto& Crowd=*P.Scene->Crowd;const bool Show=R.Game==Tide::GameLights;const double Cheer=Show?R.Lights.Cheer:FMath::Min(1.,.3+R.Combo*.07);
    auto Guest=[&](int I){FTIGuest One;One.Id=I+1;One.Look=I*7919+13;One.Type=I%5==0?int(Tide::Family):I%3==0?int(Tide::Couple):int(Tide::Student);One.Size=2;return LookOf(One,I%2);};
    // Everybody else stands on the beach and looks out to sea
    for(int I=0;I<(Show?26:20);++I)
    {
        const double Row=I%3,Y=(I/3-(Show?4:3))*.30+(Row*.1)+FMath::Sin(I*3.7)*.05;const FVector2D At=OnSite((Show?-.12:.0)+Row*.34+FMath::Sin(I*1.9)*.05,Y);
        const double Mood=FMath::Frac(I*.618);const EAct What=Show?(Mood<Cheer*.55?EAct::Cheer:Mood<Cheer*.9?EAct::Dance:Mood<.93?EAct::Clap:EAct::Snap):(Mood<Cheer*.6?EAct::Cheer:Mood<.7?EAct::Admire:EAct::Snap);
        FLook Look=Guest(I);FPose Pose=Act(What,Time*(1+.1*Mood)+I,I);if(What==EAct::Cheer&&I%2==0){Look[ESlot::Thing]=PartyInk[Show?R.Lights.Paint:I%4];Pose.Right=Show?EHold::Glowstick:EHold::Sparkler;}
        Crowd.Show(UIslandCrowd::Extra(34,I),Look,Pose,FTransform(FRotator(0,Set.Sea.Shore.Yaw+180+FMath::Sin(I*5.1)*9,0),Tide::WorldAt(0,At,5)));
    }
}
}
