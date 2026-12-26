#include "HarborShift.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandCrowd.h"
#include "IslandPose.h"
#include "IslandShift.h"
#include "IslandShops.h"
#include "IslandStage.h"
#include "Algo/Sort.h"
#include "Engine/Canvas.h"

using namespace Harbor;
using Tide::FRush;
using Tide::FRushNote;

namespace
{
struct FShiftView {Tide::FRushPay Pay;bool Paid=false;double Shake=0,Over=0;bool Hidden=false;} ShiftView;

// Where people stand, in tiles. The counter side of the lot faces the street.
FVector2D CounterSpot(const FTIPlace& B,int Seat)
{
    const double Side=(Seat-2)*.19,Out=.60+.05*(Seat%2);
    const FVector Local=FRotator(0,B.Turn*90.,0).RotateVector(FVector(-Out,Side,0));
    return Tide::Pt(B.Cell)+FVector2D(Local.X,Local.Y);
}
void Ring(AHarborHUD& UI,double X,double Y,double R,double From,double To,double Thick,uint32 Paint,double Alpha=1)
{
    const int Count=FMath::Max(2,FMath::CeilToInt((To-From)*46));
    FVector2D Last=FVector2D::ZeroVector;
    for(int I=0;I<=Count;++I)
    {
        const double A=(FMath::Lerp(From,To,double(I)/Count)-.25)*2*PI;const FVector2D At(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R);
        if(I)UI.Stroke(Last.X,Last.Y,At.X,At.Y,Thick,Paint,Alpha);
        Last=At;
    }
}
double BurnerX(const AHarborHUD& UI,const FRush& R,int I){return UI.W*.5+(I-(R.Burners.Num()-1)*.5)*118;}
void Guests(AHarborHUD& UI,const FRush& R)
{
    auto& P=*UI.Captain;const auto* B=P.Game.Here().ById(R.Place);if(!B)return;
    // Bubbles sit over the heads and push each other aside where it gets tight.
    double Head[FRush::Places],Top[FRush::Places],At[FRush::Places],Half[FRush::Places];
    for(int S=0;S<R.Line.Num();++S)
    {
        const FVector Point=UI.Surface()->Project(Tide::WorldAt(P.Game.S.Local,CounterSpot(*B,S),214));
        Head[S]=At[S]=Point.X/UI.Sc;Top[S]=Point.Y/UI.Sc;Half[S]=R.Line[S].Id?(R.Line[S].Wants.Num()*62.+22)*.5:0;
    }
    int Order[FRush::Places]={0,1,2,3,4};Algo::Sort(Order,[&](int A,int C){return Head[A]<Head[C];});
    for(int Pass=0;Pass<14;++Pass)for(int I=0;I+1<FRush::Places;++I)
    {
        const int A=Order[I],C=Order[I+1];if(!R.Line[A].Id||!R.Line[C].Id)continue;
        const double Over=Half[A]+Half[C]+9-(At[C]-At[A]);if(Over>0){At[A]-=Over*.5;At[C]+=Over*.5;}
    }
    for(int S=0;S<R.Line.Num();++S)
    {
        const auto& Guest=R.Line[S];if(!Guest.Id)continue;
        const double X=At[S],Anchor=Head[S],Y=FMath::Clamp(Top[S]-16,214.,UI.H*.52);
        const double Age=R.Clock-Guest.Born,In=P.Subtle?1.:FMath::Clamp(Age*4.,0.,1.),Pop=In<1?1.1-.1*FMath::Cos(In*PI*2):1.;
        const double Out=Guest.Gone>=0?FMath::Clamp((R.Clock-Guest.Gone)*1.6,0.,1.):0,Alpha=In*(1.-Out);
        const double Share=FMath::Clamp(Guest.Left/Guest.Patience,0.,1.),Wide=(Guest.Wants.Num()*62.+22)*Pop,Tall=88*Pop;
        const double Nervous=Guest.Gone<0&&Share<.3&&!P.Subtle?FMath::Sin(P.T*34)*3*(1-Share/.3):0,L=X-Wide*.5+Nervous,U=Y-Tall-Out*26;
        UI.Shade(L,U,Wide,Tall,20,.24*Alpha);UI.Round(L,U,Wide,Tall,20,Guest.Gone>=0?(Guest.Happy?Leaf:Blush):Fresh,.97*Alpha);
        {
            const double Root=FMath::Clamp(Anchor,L+22,L+Wide-22);
            for(int K=0;K<9;++K)UI.Rect(Root-8+K*.9+(Anchor-Root)*K*.04,U+Tall-1+K*1.5,16-K*1.8,1.6,Guest.Gone>=0?(Guest.Happy?Leaf:Blush):Fresh,.97*Alpha);
        }
        if(Guest.Gone>=0)
        {
            UI.Icon(Guest.Happy?Love:Angry,X-(Guest.Happy?34:0),U+Tall*.5,46,Alpha);
            if(Guest.Happy)UI.Txt(TEXT("+")+N(Guest.Paid+Guest.Tip),X-4,U+Tall*.5,23,0x0b7d73,0,0,Alpha,true);
            continue;
        }
        for(int I=0;I<Guest.Wants.Num();++I)
        {
            const double C=L+11+62*Pop*(I+.5),M=U+39;
            UI.Product(R.Menu[Guest.Wants[I]],C,M,54,Guest.Got[I]?.28:Alpha);
            if(Guest.Got[I]){UI.Dot(C,M,14,Sea,Alpha);UI.Stroke(C-6,M,C-1.5,M+5,3,White,Alpha);UI.Stroke(C-1.5,M+5,C+7,M-5,3,White,Alpha);}
            else UI.Txt(N(Guest.Wants[I]+1),C+22,U+16,13,Ghost,1,0,Alpha,true);
        }
        UI.Meter(L+13,U+Tall-14,Wide-26,6,Share,Share>.55?Jade:Share>.28?Gold:Coral,Rule);
    }
}
void PlayScreen(AHarborHUD& UI,FRush& R)
{
    auto& P=*UI.Captain;
    UI.Opacity=1;UI.ShiftY=0;
    UI.ShiftX=P.Subtle?0:FMath::Sin(P.T*61)*ShiftView.Shake*7;
    UI.Mask(6,0,0,UI.W,150,0x0d2230,.30);UI.Mask(5,0,UI.H-330,UI.W,330,0x0d2230,.46);
    Guests(UI,R);
    // Clock, money and combo
    const double Left=R.Stage==1?FRush::Length:R.Left();
    UI.Dot(UI.W*.5,60,42,Fresh,.97);Ring(UI,UI.W*.5,60,34,0,FMath::Max(.004,Left/FRush::Length),7,Left<10?Coral:Sea);
    UI.Txt(N(FMath::CeilToInt(Left)),UI.W*.5,61,27,Left<10?Red:Ink,1,0,1,true);
    UI.Round(UI.W*.5+62,38,178,44,18,Fresh,.97);UI.Icon(Coin,UI.W*.5+86,60,32);UI.Txt(N(R.Sales+R.Tips),UI.W*.5+108,60.5,21,Ink,0,122,1,true);
    UI.Round(UI.W*.5-240,38,178,44,18,Fresh,.97);UI.Icon(Friends,UI.W*.5-215,60,32);UI.Txt(N(R.Served),UI.W*.5-192,60.5,18,Ink,0,0,1,true);
    if(R.Lost)UI.Icon(Angry,UI.W*.5-104,60,24);UI.Txt(N(R.Lost),UI.W*.5-72,60.5,16,Red,2,0,1,true);
    if(R.Combo>=2)
    {
        const double Beat=P.Subtle?0.:FMath::Abs(FMath::Sin(P.T*6.))*3.;
        UI.Txt(TEXT("×")+N(R.Combo),UI.W*.5,122,24+FMath::Min(10,R.Combo)*.8+Beat*.4,R.Combo>=10?0xffd23f:White,1,0,1,true);
    }
    // The other stalls in the contest
    if(R.Contest())
    {
        struct FStall {FString Name;int Face,Points;bool Me;};TArray<FStall> Row;Row.Add({TEXT("你"),-1,R.Points(),true});for(const auto& One:R.Rivals)Row.Add({One.Name,One.Face,One.Points(R.Stage==1?0:R.Clock),false});
        Row.StableSort([](const FStall& A,const FStall& B){return A.Points>B.Points;});int Most=20;for(const auto& One:Row)Most=FMath::Max(Most,One.Points);
        UI.Shade(24,92,248,196,22,.24);UI.Round(24,92,248,196,22,Fresh,.97);UI.Txt(TEXT("烧烤大赛"),44,114,15.5,Muted,0,0,1,true);
        for(int I=0;I<Row.Num();++I)
        {
            const uint32 Key=0xc0a7+GetTypeHash(Row[I].Name);double& U=UI.Motion.FindOrAdd(Key,136+I*38.);U=P.Subtle?136+I*38.:FMath::FInterpTo(U,136+I*38.,UI.Dt,8.);
            if(Row[I].Me)UI.Round(32,U-17,232,34,12,0xfff1cc);UI.Txt(N(I+1),46,U,16,I==0?Amber:Ghost,1,0,1,true);
            if(Row[I].Face>=0)UI.Face(Row[I].Face,72,U,31);else UI.Icon(Crown,72,U,25);UI.Txt(Row[I].Name,92,U,15,Ink,0,86,1,true);
            UI.Round(182,U-4,44,8,4,Rule);UI.Round(182,U-4,FMath::Max(4.,44.*Row[I].Points/Most),8,4,Row[I].Me?Gold:Sea);UI.Txt(N(Row[I].Points),256,U,15.5,Ink,2,28,1,true);
        }
    }
    // Burners
    const double By=UI.H-236;
    for(int I=0;I<R.Burners.Num();++I)
    {
        const auto& Burner=R.Burners[I];const double X=BurnerX(UI,R,I),Share=Burner.Slot<0?0:FMath::Clamp(Burner.T/Burner.Need,0.,1.);
        const bool Gold_=Burner.Slot>=0&&Share>=R.Window;
        const double Grow=(Gold_&&!P.Subtle?3+2*FMath::Sin(P.T*22):0)+Burner.Flash*10;
        UI.Shade(X-46,By-42,92,92,46,.3);UI.Dot(X,By,48+Grow,Burner.Flash>0?0xffe9a8:Fresh,.98);
        Ring(UI,X,By,40+Grow*.8,0,1,8,0xe3e9ed);Ring(UI,X,By,40+Grow*.8,R.Window,1,8,0xffd873);
        if(Burner.Slot>=0){Ring(UI,X,By,40+Grow*.8,0,FMath::Max(.004,Share),8,Gold_?0xf59f00:Sea);UI.Product(R.Menu[Burner.Slot],X,By,52+Grow);}
    }
    // Waiting on the shelf
    for(int I=0;I<R.Ready.Num();++I)
    {
        const double X=UI.W*.5+(R.Burners.Num()*.5)*118+44+I*66;const auto& Item=R.Ready[I];
        UI.Round(X-29,By-29,58,58,16,Fresh,.95);UI.Product(R.Menu[Item.Slot],X,By-3,44);UI.Meter(X-20,By+19,40,4,Item.Left/9.,Item.Left<3?Coral:Jade,Rule);
    }
    if(R.Ready.Num())UI.Txt(TEXT("备餐"),UI.W*.5+(R.Burners.Num()*.5)*118+44+(R.Ready.Num()-1)*33,By-42,13.5,White,1,0,.9,true);
    // What can be made
    const double Cw=148,Total=R.Menu.Num()*(Cw+12)-12,Cy=UI.H-152;bool Free=false;for(const auto& Burner:R.Burners)Free|=Burner.Slot<0;
    for(int I=0;I<R.Menu.Num();++I)
    {
        int Asked=0;for(const auto& Guest:R.Line)if(Guest.Id&&Guest.Gone<0)for(int K=0;K<Guest.Wants.Num();++K)Asked+=Guest.Wants[K]==I&&!Guest.Got[K];
        for(const auto& Burner:R.Burners)Asked-=Burner.Slot==I;
        for(const auto& Item:R.Ready)Asked-=Item.Slot==I;
        const double X=UI.W*.5-Total*.5+I*(Cw+12),A=UI.Hover(X,Cy,Cw,128,TEXT("ShiftMake"),I),Up=Cy-A*4;
        UI.Shade(X+4,Up+4,Cw-8,122,20,.26);if(Asked>0)UI.Round(X-3,Up-3,Cw+6,134,22,Gold);
        UI.Round(X,Up,Cw,128,20,Free?Fresh:0xe9eef1);
        UI.Product(R.Menu[I],X+Cw*.5,Up+48,74+A*5,Free?1.:.6);
        UI.Txt(Tide::Products[R.Menu[I]].Label,X+Cw*.5,Up+97,16.5,Ink,1,Cw-16,1,true);
        UI.Txt(FString::Printf(TEXT("%.1fs"),R.Make[I]),X+Cw*.5,Up+115,12.5,Muted,1);
        UI.Round(X+9,Up+9,27,27,9,Deep);UI.Txt(N(I+1),X+22.5,Up+23,16,White,1,0,1,true);
        if(Asked>0){UI.Dot(X+Cw-20,Up+21,14,Coral);UI.Txt(N(Asked),X+Cw-20,Up+21,15,White,1,0,1,true);}
    }
    {
        const double X=UI.W*.5+Total*.5+22,A=UI.Hover(X,Cy+30,132,68,TEXT("ShiftHit"),0);
        UI.Shade(X+4,Cy+34,124,62,20,.26);UI.Round(X,Cy+30-A*3,132,68,20,0xffd23f);UI.Txt(TEXT("空格"),X+66,Cy+64-A*3,21,0x4a3200,1,0,1,true);
        const double Q=UI.W*.5-Total*.5-154,B=UI.Hover(Q,Cy+38,132,52,TEXT("ShiftQuit"),0);
        UI.Round(Q,Cy+38,132,52,18,Deep,.62+.3*B);UI.Txt(TEXT("退出"),Q+66,Cy+64,16.5,White,1,0,1,true);
    }
    // What just happened
    for(const auto& Note:R.Notes)
    {
        const double Age=R.Clock-Note.Born,Alpha=FMath::Clamp((1.4-Age)*2.,0.,1.);if(Alpha<=0)continue;
        if(Note.Kind==FRushNote::Golden&&Note.Burner>=0)UI.Txt(TEXT("漂亮"),BurnerX(UI,R,Note.Burner),By-62-Age*34,22,0xffd23f,1,0,Alpha,true);
        if(Note.Kind==FRushNote::Waste)UI.Txt(TEXT("浪费"),UI.W*.5+(R.Burners.Num()*.5)*118+90,By-66-Age*24,17,0xffb0a6,1,0,Alpha,true);
        if(Note.Kind==FRushNote::Combo)UI.Txt(FString::Printf(TEXT("连击 %d"),Note.Value),UI.W*.5,158-Age*8,21,0xffd23f,1,0,Alpha,true);
        if(Note.Kind==FRushNote::Miss)UI.Txt(TEXT("过早"),UI.W*.5+Total*.5+88,Cy+16-Age*20,18,0xffb0a6,1,0,Alpha,true);
    }
    if(R.Stage==1)
    {
        const int Count=3-int(R.Clock);const double Beat=FMath::Frac(R.Clock),Big=P.Subtle?1.:1.5-.5*FMath::Min(1.,Beat*4.);
        UI.Dot(UI.W*.5,UI.H*.42,74*Big,Deep,.72);UI.Txt(N(Count),UI.W*.5,UI.H*.42,84*Big,White,1,0,1,true);
        const FString Text=TEXT("按数字键制作，圈到黄色时按空格");
        const double Wide=UI.Len(Text,18,0,true)+48;UI.Round(UI.W*.5-Wide*.5,UI.H*.42+100,Wide,42,19,Deep,.86);UI.Txt(Text,UI.W*.5,UI.H*.42+121.5,18,White,1,0,1,true);
    }
    UI.ShiftX=0;
}
void ResultScreen(AHarborHUD& UI,const FRush& R)
{
    auto& P=*UI.Captain;const auto* B=P.Game.Here().ById(R.Place);
    const double W=560,H=430,X=(UI.W-W)*.5,Y=(UI.H-H)*.5;const int Stars=R.Stars();
    UI.Hits.Add({0,0,UI.W,UI.H,NAME_None,0,0});
    UI.Shade(X,Y,W,H,30,.36);UI.Round(X,Y,W,H,30,Fresh);
    if(B)UI.Drawing(B->Kind,X+W*.5,Y+30,150,1,B->Level);
    for(int I=0;I<3;++I)
    {
        const double T=FMath::Clamp((ShiftView.Over-.25-I*.22)*4.,0.,1.),Pop=P.Subtle?1.:T<1?T*(1.7-.7*T):1.;
        UI.Icon(Star,X+W*.5+(I-1)*74,Y+138-(I==1?8:0),62,.16);if(I<Stars&&Pop>0)UI.Icon(Star,X+W*.5+(I-1)*74,Y+138-(I==1?8:0),62*Pop);
    }
    static const TCHAR* Says[4][2]={{TEXT("“总统，要不您还是回府里批文件吧。”"),TEXT("“没事没事，第一回都这样。锅我来刷。”")},{TEXT("“比我第一天强，我第一天哭了两回。”"),TEXT("“还行，就是围裙穿反了。”")},
        {TEXT("“手挺快。明天还来不来？”"),TEXT("“有客人问您是不是新来的店长。”")},{TEXT("“总统您这手速，以前练过吧？”"),TEXT("“要不我去当总统，您来颠勺？”")}};
    static const TCHAR* Judges[]={TEXT("“冠军在这儿！围裙签个名吧？”"),TEXT("“差一点，就差一串。”"),TEXT("“第三，有奖牌，铜的，能吸冰箱上。”"),TEXT("“重在参与，剩下的烤串你自己带走。”")};
    UI.Txt(R.Contest()?Judges[FMath::Clamp(R.Rank(),1,4)-1]:Says[Stars][R.Served%2],X+W*.5,Y+194,18,Ink,1,W-60);
    const FString Names[]={TEXT("完成"),TEXT("流失"),TEXT("连击"),R.Contest()?TEXT("名次"):TEXT("小费")};
    const FString Values[]={N(R.Served),N(R.Lost),N(R.Best),N(R.Contest()?R.Rank():R.Tips)};
    for(int I=0;I<4;++I){const double A=X+28+I*127;UI.Round(A,Y+222,121,76,16,Soft);UI.Txt(Names[I],A+60.5,Y+244,14.5,Muted,1);UI.Txt(Values[I],A+60.5,Y+274,21,I==1&&R.Lost?Red:Ink,1,112,1,true);}
    if(!R.Contest())UI.Txt(TEXT("收入 +")+N(R.Sales)+TEXT("   效率提升 1 小时"),X+W*.5,Y+324,16,Muted,1,W-50);
    UI.Button(X+W*.5-120,Y+354,240,54,TEXT("完成"),TEXT("ShiftDone"),0,0,Primary);
}
}
namespace Harbor
{
bool ShiftPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Shift)return false;
    auto& R=UI.Captain->Rush;
    if(R.Stage==3)ResultScreen(UI,R);else PlayScreen(UI,R);
    return true;
}
bool ShiftCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;auto& R=P.Rush;(void)B;
    if(A<0)A=P.Focus;
    if(Id==TEXT("Shift")){if(Tide::OpenRush(G,A,R)){P.Focus=A;ShiftView=FShiftView();P.Show(EPage::Shift,A);P.Sfx(1);}return true;}
    if(Id==TEXT("Contest")){if(Tide::OpenContest(G,R)){P.Focus=R.Place;ShiftView=FShiftView();P.Show(EPage::Shift,R.Place);P.Sfx(1);}return true;}
    if(Id==TEXT("ShiftMake")){if(R.Start(A))P.Sfx(1);return true;}
    if(Id==TEXT("ShiftHit")){P.Sfx(R.Hit()?5:6);return true;}
    if(Id==TEXT("ShiftQuit")){R.Stage=0;P.Show(EPage::Play);return true;}
#if TIDE_TOOLS
    if(Id==TEXT("ShiftSkip")){if(R.Stage==1)R.Stage=2;R.Clock=A;return true;}
#endif
    if(Id==TEXT("ShiftDone"))
    {
        const FString Shop=Tide::Plans[R.Kind].Label;
        if(R.Contest())
        {
            const int Rank=R.Rank();const auto Prize=Tide::CloseRush(G,R);P.Show(EPage::Play);P.Sfx(8);
            G.Report(FString::Printf(TEXT("烧烤大赛第 %d 名  +%s"),Rank,*N(Prize.Tips)));P.Advance(60);return true;
        }
        const auto Pay=Tide::CloseRush(G,R);P.Show(EPage::Play);P.Sfx(8);
        G.Report(FString::Printf(TEXT("%s +%s"),*Shop,*N(Pay.Sales+Pay.Tips)));
        P.Advance(60);
        return true;
    }
    return false;
}
void ShiftTick(AIslandCaptain& P,float Dt)
{
    auto& R=P.Rush;
    if(P.Page!=EPage::Shift)
    {
        if(R.Stage)R.Stage=0;
        if(ShiftView.Hidden&&P.Scene){for(auto& House:P.Scene->Houses)if(House)House->SetVisibility(true);ShiftView.Hidden=false;}
        return;
    }
    ShiftView.Hidden=true;
    ShiftView.Shake=FMath::Max(0.,ShiftView.Shake-Dt*3.2);
    if(R.Stage==0){P.Show(EPage::Play);return;}
    if(R.Stage==3){if(ShiftView.Over==0)P.Sfx(R.Stars()>=2?SfxWin:SfxFlop);ShiftView.Over+=Dt;return;}
    const int Before=R.Stage==1?int(R.Clock):-1;
    R.Tick(FMath::Min(Dt,.05f));
    if(Before>=0&&(R.Stage==2||int(R.Clock)!=Before))P.Sfx(R.Stage==2?SfxGo:SfxTick);
    for(const auto& Note:R.Notes)if(Note.Born>=R.Clock-1e-6)
    {
        if(Note.Kind==FRushNote::Money)P.Sfx(8);
        if(Note.Kind==FRushNote::Walkout||Note.Kind==FRushNote::Waste){P.Sfx(6);ShiftView.Shake=1;}
        if(Note.Kind==FRushNote::Combo)P.Sfx(5);
    }
}
void ShiftCast(AIslandCaptain& P,double Time)
{
    auto& R=P.Rush;if(P.Page!=EPage::Shift||!R.Stage||!P.Scene||!P.Scene->Crowd)return;
    const auto* B=P.Game.Here().ById(R.Place);if(!B)return;
    using namespace Tide::Folk;
    auto& Crowd=*P.Scene->Crowd;const double Way=B->Turn*90.;
    // Whatever stands across the street would be in the picture.
    const auto& Places=P.Game.Here().Places;
    for(int I=0;I<Places.Num()&&I<P.Scene->Houses.Num();++I)if(auto* House=P.Scene->Houses[I].Get())
    {
        const FVector Off=FRotator(0,-Way,0).RotateVector(FVector(Tide::Pt(Places[I].Cell)-Tide::Pt(B->Cell),0));
        House->SetVisibility(!(Off.X<-.6&&Off.X>-4.5&&FMath::Abs(Off.Y)<2.3&&!Tide::OpenTile(Places[I].Kind)));
    }
    auto Ground=[&](FVector2D At){return Tide::WorldAt(P.Game.S.Local,At,14);};
    for(int S=0;S<R.Line.Num();++S)
    {
        const auto& Guest=R.Line[S];if(!Guest.Id)continue;
        FTIGuest Fake;Fake.Id=Guest.Id;Fake.Type=Guest.Look%7;Fake.Look=Guest.Look;Fake.Size=1;
        const FVector2D Spot=CounterSpot(*B,S),Off=FVector2D(FRotator(0,Way,0).RotateVector(FVector(-1,0,0)));
        const double In=FMath::Clamp((R.Clock-Guest.Born)*1.9,0.,1.),Out=Guest.Gone>=0?FMath::Clamp(R.Clock-Guest.Gone-.25,0.,1.):0;
        const FVector2D At=Spot+Off*(.62*(1.-In)+.7*Out);const bool Walks=(In<1&&In>0)||Out>0;
        FPose Pose=Walks?Walk(R.Clock*1.9+S*.3,170):Act(Guest.Gone>=0?(Guest.Happy?EAct::Cheer:EAct::Impatient):Guest.Left/Guest.Patience<.35?EAct::Impatient:EAct::Wait,Time,Guest.Look);
        Crowd.Show(UIslandCrowd::Extra(31,S),LookOf(Fake,0),Pose,FTransform(FRotator(0,Out>0?Way+180:Way,0),Ground(At)));
    }
    // The boss, dressed for the job
    FLook Look=PlayerLook(P.Game.S.Color,P.Game.S.Hair,P.Game.S.Hat);Uniform(Look,B->Kind);
    bool Working=false;for(const auto& Burner:R.Burners)Working|=Burner.Slot>=0;
    const EAct Do=!Working?EAct::Serve:B->Kind==Tide::Kitchen?EAct::Wok:B->Kind==Tide::Barbecue?EAct::Grill:B->Kind==Tide::JuiceBar?EAct::Shake:B->Kind==Tide::Bakery?EAct::Knead:EAct::Serve;
    // Out front, where everybody can see who is cooking today.
    const FVector Local=FRotator(0,Way,0).RotateVector(FVector(-.33,0,0));
    Crowd.Show(UIslandCrowd::Extra(31,20),Look,Act(Do,Time*1.4,3),FTransform(FRotator(0,Way+180,0),Ground(Tide::Pt(B->Cell)+FVector2D(Local.X,Local.Y))));
}
}
