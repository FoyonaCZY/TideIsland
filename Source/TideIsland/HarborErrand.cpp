#include "HarborErrand.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandCrowd.h"
#include "IslandErrand.h"
#include "IslandPose.h"
#include "IslandRiders.h"
#include "IslandRoads.h"
#include "IslandShops.h"
#include "IslandTraffic.h"
#include "Engine/Canvas.h"

using namespace Harbor;
using Tide::FErrand;

namespace
{
struct FErrandView {double Over=0,Pace=0;bool Auto=false;TArray<FIntPoint> Path;double Think=0;} ErrandView;
constexpr uint32 DropTint[]={0xff6b5b,0x2f80ed,0xffc53d,0x8267d6,0x14b8a6};

// Streets, houses that wait for something, and where we are. North is where the camera looks.
void StreetMap(AHarborHUD& UI,const FErrand& R,double X,double Y,double Size)
{
    auto& P=*UI.Captain;const auto& L=P.Game.Here();
    UI.Shade(X,Y,Size,Size,24,.30);UI.Round(X,Y,Size,Size,24,Fresh,.95);UI.Round(X+6,Y+6,Size-12,Size-12,19,0xdcefe3);
    FVector2D Low(1e9,1e9),High(-1e9,-1e9);
    auto Turn=[&](FVector2D At){return At.GetRotated(-P.LiveYaw);};
    auto Grow=[&](FVector2D At){const auto Q=Turn(At);Low.X=FMath::Min(Low.X,Q.X);Low.Y=FMath::Min(Low.Y,Q.Y);High.X=FMath::Max(High.X,Q.X);High.Y=FMath::Max(High.Y,Q.Y);};
    for(const auto& Drop:R.Drops)Grow(Drop.At);for(const auto& At:R.Course)Grow(At);Grow(R.At);
    const double Span=FMath::Max3(High.X-Low.X,High.Y-Low.Y,8.)+5.,Scale=(Size-26)/Span;const FVector2D Mid=(Low+High)*.5;
    auto Map=[&](FVector2D At){const auto Q=Turn(At)-Mid;return FVector2D(X+Size*.5+Q.Y*Scale,Y+Size*.5-Q.X*Scale);};
    auto Inside=[&](FVector2D At,double M){return At.X>X+M&&At.Y>Y+M&&At.X<X+Size-M&&At.Y<Y+Size-M;};
    static const FIntPoint Next[]={{1,0},{0,1}};
    for(int Pass=0;Pass<2;++Pass)for(const auto& B:L.Places)if(Tide::IsRoad(B.Kind))
    {
        const auto A=Map(Tide::Pt(B.Cell));if(!Inside(A,12))continue;
        for(const auto& Step:Next)if(const auto* Other=L.At(B.Cell+Step);Other&&Tide::IsRoad(Other->Kind))if(const auto C=Map(Tide::Pt(Other->Cell));Inside(C,12))UI.Stroke(A.X,A.Y,C.X,C.Y,Pass?Scale*.52:Scale*.78,Pass?0xffffff:0xb8c7cd);
    }
    if(R.Mode==FErrand::Race)
    {
        for(int I=1;I<R.Course.Num();++I){const auto A=Map(R.Course[I-1]),C=Map(R.Course[I]);UI.Stroke(A.X,A.Y,C.X,C.Y,4,R.Far[I]<=R.Mine?0x14b8a6:0xffc53d);}
        for(const auto& One:R.Field){const auto A=Map(R.Along(One.Way));UI.Dot(A.X,A.Y,5,0x5f707b);}
    }
    for(int I=0;I<R.Drops.Num();++I)
    {
        const auto A=Map(R.Drops[I].At);const bool Done=R.Drops[I].Done;const double Beat=Done||P.Subtle?0:1.5*FMath::Sin(P.T*5+I);
        UI.Dot(A.X,A.Y,Done?6:10+Beat,Done?0xa7b3bb:DropTint[I%5]);if(!Done)UI.Dot(A.X,A.Y,4,White);
    }
    const auto Me=Map(R.At);const double A=FMath::DegreesToRadians(R.Yaw-P.LiveYaw);const FVector2D Way(FMath::Sin(A),-FMath::Cos(A)),Side(-Way.Y,Way.X);
    UI.Dot(Me.X,Me.Y,10,White);UI.Stroke(Me.X-Way.X*5+Side.X*5,Me.Y-Way.Y*5+Side.Y*5,Me.X+Way.X*7,Me.Y+Way.Y*7,4,Ink);UI.Stroke(Me.X-Way.X*5-Side.X*5,Me.Y-Way.Y*5-Side.Y*5,Me.X+Way.X*7,Me.Y+Way.Y*7,4,Ink);
}
void RideScreen(AHarborHUD& UI,FErrand& R)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& L=G.Here();
    UI.Opacity=1;UI.ShiftY=0;UI.ShiftX=P.Subtle?0:FMath::Sin(P.T*61)*R.Shake*6;
    UI.Mask(6,0,0,UI.W,140,0x0d2230,.26);UI.Mask(5,0,UI.H-220,UI.W,220,0x0d2230,.34);
    const bool Race=R.Mode==FErrand::Race;
    // Markers in the world, arrows at the edge for what is out of sight
    if(!Race)for(int I=0;I<R.Drops.Num();++I)
    {
        const auto& Drop=R.Drops[I];const double Since=R.Clock-Drop.Took;
        if(Drop.Done&&Since>1.6)continue;
        const FVector At=UI.Surface()->Project(Tide::WorldAt(L.Id,Drop.At,250));
        double X=At.X/UI.Sc,Y=At.Y/UI.Sc;const bool Out=At.Z<=0||X<60||X>UI.W-60||Y<150||Y>UI.H-170;
        const double Bob=P.Subtle?0:FMath::Sin(P.T*4+I)*5;
        if(Drop.Done)
        {
            const double Show=FMath::Clamp((1.6-Since)*2,0.,1.);UI.Txt(TEXT("+")+N(Drop.Tip),X,Y-30-Since*34,26,0xffd23f,1,0,Show,true);continue;
        }
        const double Far_=FVector2D::Distance(R.At,Drop.At);
        if(!Out)
        {
            UI.Shade(X-29,Y-58+Bob,58,58,29,.26);UI.Dot(X,Y-29+Bob,29,DropTint[I%5]);UI.Dot(X,Y-29+Bob,24,Fresh);UI.Icon(R.Mode==FErrand::Ice?int(Crate):int(Parcel),X,Y-30+Bob,36);
            UI.Stroke(X,Y+1+Bob,X,Y+13+Bob,6,DropTint[I%5]);
        }
        else
        {
            // Direction on screen from the middle
            const FVector2D D=(Drop.At-R.At).GetRotated(-P.LiveYaw);const double A=FMath::Atan2(D.Y,D.X);const FVector2D Way(FMath::Sin(A),-FMath::Cos(A));
            const double K=FMath::Min((UI.W*.5-74)/FMath::Max(.01,FMath::Abs(Way.X)),(UI.H*.5-150)/FMath::Max(.01,FMath::Abs(Way.Y)));
            X=UI.W*.5+Way.X*K;Y=UI.H*.5+Way.Y*K;const FVector2D Side(-Way.Y,Way.X);
            UI.Dot(X,Y,25,DropTint[I%5]);UI.Dot(X,Y,20,Fresh);UI.Icon(R.Mode==FErrand::Ice?int(Crate):int(Parcel),X,Y,28);
            for(double Q:{-1.,1.})UI.Stroke(X+Way.X*30+Side.X*9*Q,Y+Way.Y*30+Side.Y*9*Q,X+Way.X*41,Y+Way.Y*41,5,DropTint[I%5]);
            const FString Long=N(FMath::RoundToInt(Far_*5))+TEXT(" 米");const double Room=UI.Len(Long,14,0,true)+16;
            UI.Round(X-Way.X*47-Room*.5,Y-Way.Y*42-11,Room,22,10,Deep,.74);UI.Txt(Long,X-Way.X*47,Y-Way.Y*42+.5,14,White,1,0,1,true);
        }
    }
    // Clock, count, battery
    const double Left=R.Stage==1?R.Limit:R.Left();const bool Hurry=Left<12&&!Race;
    UI.Dot(UI.W*.5,60,42,Fresh,.97);
    const int Steps=44;for(int I=0;I<Steps;++I){const double T=double(I)/Steps;if(!Race&&T>Left/R.Limit)break;const double A=(T-.25)*2*PI,B=(T+1./Steps-.25)*2*PI;UI.Stroke(UI.W*.5+FMath::Cos(A)*34,60+FMath::Sin(A)*34,UI.W*.5+FMath::Cos(B)*34,60+FMath::Sin(B)*34,7,Hurry?Coral:Sea);}
    UI.Txt(N(Race?FMath::FloorToInt(R.Stage==1?0:R.Clock):FMath::CeilToInt(Left)),UI.W*.5,61,27,Hurry?Red:Ink,1,0,1,true);
    UI.Round(UI.W*.5+62,38,170,44,18,Fresh,.97);UI.Icon(Race?int(Trophy):R.Mode==FErrand::Ice?int(Crate):int(Parcel),UI.W*.5+87,60,32);
    UI.Txt(Race?FString::Printf(TEXT("第 %d 名"),R.Rank()):Ratio(R.Made(),R.Drops.Num()),UI.W*.5+110,60.5,20,Ink,0,116,1,true);
    UI.Round(UI.W*.5-232,38,170,44,18,Fresh,.97);UI.Icon(Race?int(Heart):int(Bolt),UI.W*.5-208,60,30);
    UI.Meter(UI.W*.5-186,55,108,10,R.Battery,R.Battery<.2?Coral:R.Boost?Gold:Jade,Rule);
    StreetMap(UI,R,UI.W-262,UI.H-262,236);
    // Speed and keys
    if(!Race){UI.Round(28,UI.H-104,196,70,22,Deep,.74);UI.Txt(N(FMath::RoundToInt(ErrandView.Pace*8.5)),104,UI.H-69,38,White,2,0,1,true);UI.Txt(TEXT("km/h"),112,UI.H-60,14.5,0xc3d0d8,0,0,1,true);if(!R.Paved)UI.Txt(TEXT("草地"),112,UI.H-81,14.5,Wheat,0,0,1,true);else if(R.Boost)UI.Txt(TEXT("加速"),112,UI.H-81,15,Wheat,0,0,1,true);}
    if(R.Stage==1||R.Clock<6)
    {
        const FString Keys=TEXT("W A S D 或鼠标左键移动，Shift 加速");const double Wide=UI.Len(Keys,17,0,true)+46;
        UI.Round(UI.W*.5-Wide*.5,UI.H-86,Wide,42,19,Deep,.84);UI.Txt(Keys,UI.W*.5,UI.H-64.5,17,White,1,0,1,true);
    }
    {
        const double A=UI.Hover(28,98,100,40,TEXT("ErrandQuit"),0);UI.Round(28,98,100,40,16,Deep,.6+.3*A);UI.Txt(TEXT("退出"),78,118.5,16,White,1,0,1,true);
    }
    if(R.Shake>.02&&!Race)
    {
        static const TCHAR* Drivers[]={TEXT("“看着点路啊！”"),TEXT("“我刚喷的漆！”"),TEXT("“总统，您有驾照吗？”")};const FString Text=R.Hard?Drivers[FMath::Max(0,R.Knocks-1)%3]:TEXT("撞了！");
        const double Alpha=FMath::Min(1.,R.Shake*2.5),Wide=UI.Len(Text,24,0,true)+40,Y=UI.H*.36-(P.Subtle?0:(1-R.Shake)*18);UI.Round(UI.W*.5-Wide*.5,Y-23,Wide,46,20,0xe8424e,.92*Alpha);UI.Txt(Text,UI.W*.5,Y+.5,24,White,1,0,Alpha,true);
    }
    if(R.Stage==1)
    {
        const int Count=3-int(R.Clock);const double Beat=FMath::Frac(R.Clock),Big=P.Subtle?1.:1.5-.5*FMath::Min(1.,Beat*4.);
        UI.Dot(UI.W*.5,UI.H*.42,74*Big,Deep,.72);UI.Txt(N(Count),UI.W*.5,UI.H*.42,84*Big,White,1,0,1,true);
        const FString Text=Race?FString(TEXT("环岛一圈")):R.Mode==FErrand::Ice?FString::Printf(TEXT("%d 箱冰块  %d 秒"),R.Drops.Num(),int(R.Limit)):FString::Printf(TEXT("%d 件快递  %d 秒"),R.Drops.Num(),int(R.Limit));
        const double Wide=UI.Len(Text,19,0,true)+48;UI.Round(UI.W*.5-Wide*.5,UI.H*.42+98,Wide,44,20,Deep,.86);UI.Txt(Text,UI.W*.5,UI.H*.42+120.5,19,White,1,0,1,true);
    }
    UI.ShiftX=0;
}
void ErrandResult(AHarborHUD& UI,const FErrand& R)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const bool Race=R.Mode==FErrand::Race;
    const double W=600,H=436,X=(UI.W-W)*.5,Y=(UI.H-H)*.5;const int Stars=R.Stars();
    UI.Hits.Add({0,0,UI.W,UI.H,NAME_None,0,0});
    UI.Shade(X,Y,W,H,30,.36);UI.Round(X,Y,W,H,30,Fresh);
    UI.Icon(Race?int(Trophy):int(Scooter),X+W*.5,Y+44,92);
    for(int I=0;I<3;++I)
    {
        const double T=FMath::Clamp((ErrandView.Over-.25-I*.22)*4.,0.,1.),Pop=P.Subtle?1.:T<1?T*(1.7-.7*T):1.;
        UI.Icon(Star,X+W*.5+(I-1)*72,Y+126-(I==1?8:0),58,.16);if(I<Stars&&Pop>0)UI.Icon(Star,X+W*.5+(I-1)*72,Y+126-(I==1?8:0),58*Pop);
    }
    FString Say;
    if(Race){const int Rank=R.Home>0?R.Rank():0;Say=Rank==1?TEXT("“第一？你平时偷偷练了吧？”"):Rank&&Rank<=3?TEXT("“上领奖台了！鞋带都没系，厉害。”"):Rank?TEXT("“跑完就行，后面还有几个走着呢。”"):TEXT("“没事，扫尾车接你回来的，车上还有西瓜。”");}
    else if(R.Mode==FErrand::Ice)Say=R.Made()==R.Drops.Num()?TEXT("“冰块一到，奶茶店那边就喊起来了。”"):R.Made()?TEXT("“剩下那几箱……现在是几箱水。”"):TEXT("“你这是给马路降温去了？”");
    else Say=R.Made()==R.Drops.Num()?(R.Bumps>4?TEXT("“全送到了。就是这车，怎么瘪了一块？”"):TEXT("“这么快？你是不是抄近道了？”")):R.Made()?TEXT("“还有几件明天送吧，人家说不急。其实挺急的。”"):TEXT("“你绕着岛兜了一圈风，是吧？”");
    UI.Txt(Say,X+W*.5,Y+178,18,Ink,1,W-60);
    const FString Names[]={Race?TEXT("名次"):TEXT("送达"),TEXT("用时"),Race?TEXT("距离"):TEXT("碰撞"),Race?TEXT("奖金"):TEXT("小费")};
    static const int Prize[]={0,1000,600,400,200,100,50};
    const int Rank=Race?(R.Home>0?R.Rank():6):0;
    const FString Values[]={Race?(R.Home>0?FString::Printf(TEXT("第 %d"),Rank):FString(TEXT("未完成"))):Ratio(R.Made(),R.Drops.Num()),N(FMath::RoundToInt(Race&&R.Home>0?R.Home:FMath::Min(R.Clock,R.Limit)))+TEXT(" 秒"),Race?FString::Printf(TEXT("%.1f 公里"),(R.Far.Num()?R.Far.Last():0)*.05):N(R.Bumps),N(Race?Prize[FMath::Clamp(Rank,1,6)]:R.Tips())};
    for(int I=0;I<4;++I){const double A=X+28+I*137;UI.Round(A,Y+208,131,78,16,Soft);UI.Txt(Names[I],A+65.5,Y+231,14.5,Muted,1);UI.Txt(Values[I],A+65.5,Y+262,20,!Race&&I==2&&R.Bumps>4?Red:Ink,1,122,1,true);}
    UI.Txt(Race?TEXT(""):R.Mode==FErrand::Ice?TEXT("效率提升 3 小时"):TEXT("收件人心情 +"),X+W*.5,Y+314,15.5,Muted,1,W-50);
    UI.Button(X+W*.5-120,Y+344,240,54,TEXT("完成"),TEXT("ErrandDone"),0,0,Primary);
    (void)G;
}
}
namespace Harbor
{
bool ErrandPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Errand)return false;
    auto& R=UI.Captain->Errand;
    if(R.Stage==3)ErrandResult(UI,R);else RideScreen(UI,R);
    return true;
}
bool ErrandCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;auto& R=P.Errand;(void)B;
    if(A<0)A=P.Focus;
    if(Id==TEXT("Errand")||Id==TEXT("Race")||Id==TEXT("IceRun"))
    {
#if TIDE_TOOLS
        // For screenshots: the right day, or a station where there is none.
        if(Id==TEXT("Race")&&B==7)G.S.Day=34;
        if(Id==TEXT("Errand")&&B==7)for(auto& Place:G.Here().Places)if(Place.Kind==Tide::JuiceBar){Place.Kind=Tide::ParcelStation;A=Place.Id;break;}
#endif
        if(Id==TEXT("Errand")?Tide::OpenErrand(G,A,R):Id==TEXT("Race")?Tide::OpenRace(G,R):Tide::OpenRestock(G,R)){ErrandView=FErrandView();G.S.Player=R.At;P.Route.Reset();P.Show(EPage::Errand);P.Sfx(1);}
        return true;
    }
#if TIDE_TOOLS
    if(Id==TEXT("ErrandAuto")){ErrandView.Auto=A!=0;return true;} // rides by itself, for pictures and the playthrough
#endif
    if(Id==TEXT("ErrandQuit")){R.Stage=0;P.Show(EPage::Play);return true;}
    if(Id==TEXT("ErrandDone"))
    {
        const bool Race=R.Mode==FErrand::Race,Ice=R.Mode==FErrand::Ice;const int Made=R.Made();
        const auto Pay=Tide::CloseErrand(G,R);P.Show(EPage::Play);P.Sfx(8);
        if(Ice)G.Report(FString::Printf(TEXT("补冰 %d 家  +%s"),Made,*N(Pay.Yuan)));else
        G.Report(Race?FString::Printf(TEXT("环岛跑 +%s  人气 +%d"),*N(Pay.Yuan),Pay.Fame):FString::Printf(TEXT("送达 %d 件  +%s"),Made,*N(Pay.Yuan)));
        return true;
    }
    return false;
}
void ErrandTick(AIslandCaptain& P,float Dt)
{
    auto& R=P.Errand;
    if(P.Page!=EPage::Errand){if(R.Stage)R.Stage=0;return;}
    if(R.Stage==0){P.Show(EPage::Play);return;}
    if(R.Stage==3){if(ErrandView.Over==0)P.Sfx(R.Stars()>=2?SfxWin:SfxFlop);ErrandView.Over+=Dt;return;}
    const int Count=int(R.Clock),Stage=R.Stage,Made=R.Made();const double Shake=R.Shake,Home=R.Home;
    FVector2D Steer=P.Steer;bool Fast=P.Fast;
#if TIDE_TOOLS
    if(ErrandView.Auto&&R.Stage==2)
    {
        FVector2D Goal=R.At;Fast=R.Battery>.4;
        if(R.Mode==FErrand::Race)Goal=R.Along(R.Mine+.9);
        else if(const int Next=R.Nearest();Next>=0)
        {
            ErrandView.Think-=Dt;if(ErrandView.Think<=0){ErrandView.Think=.4;ErrandView.Path=P.Game.Map().Path(Tide::Cell(R.At),Tide::Cell(R.Drops[Next].At));}
            while(ErrandView.Path.Num()>1&&FVector2D::Distance(R.At,Tide::Pt(ErrandView.Path[0]))<.55)ErrandView.Path.RemoveAt(0);
            Goal=ErrandView.Path.Num()>1?Tide::Pt(ErrandView.Path[0]):R.Drops[Next].At;
        }
        Steer=(Goal-R.At).GetSafeNormal();
    }
#endif
    if(R.Mode!=FErrand::Race&&P.Scene&&P.Scene->Traffic)P.Scene->Traffic->Vehicles(R.Cars);else R.Cars.Reset();
    R.Tick(P.Game,Steer,Fast,FMath::Min(Dt,.05f));
    if(Stage==1&&(int(R.Clock)!=Count||R.Stage==2))P.Sfx(R.Stage==2?SfxGo:SfxTick);
    if(R.Made()>Made)P.Sfx(8);
    if(R.Home>0&&Home<=0)P.Sfx(12);
    if(R.Shake>Shake+.5)P.Sfx(6);
    ErrandView.Pace=FMath::Lerp(ErrandView.Pace,R.Way.Size(),FMath::Min(1.,Dt*9.));
    P.Game.S.Player=R.At;P.Heading=R.Yaw;
    if(R.Mode==FErrand::Race){P.Moving=R.Way.Size()>.2;P.Gait+=R.Way.Size()*Dt*7.3;}
    // Life in the town goes on, a little slower than usual.
    P.ClockDelta+=Dt*24./P.Duration;
    if(P.ClockDelta>=1.&&P.Game.S.Minute<Tide::Dusk-10){const int Minutes=int(P.ClockDelta);P.ClockDelta-=Minutes;P.Game.Progress(Minutes);}
}
static FTransform Bike(const AIslandCaptain& P)
{
    const auto& R=P.Errand;const double Yaw=R.Yaw+180;
    return FTransform(FRotator(0,Yaw,0).Quaternion()*FRotator(0,0,-R.Lean).Quaternion(),Tide::WorldAt(P.Game.S.Local,R.At,R.Paved?6:3)+FVector(0,0,R.Shake>0?FMath::Abs(FMath::Sin(R.Shake*9))*9:0));
}
void ErrandProps(AIslandCaptain& P,Tide::Clay::Batch& M,double Time)
{
    using namespace Tide::Clay;
    if(P.Page!=EPage::Errand||P.Errand.Stage==0)return;
    const auto& R=P.Errand;
    if(R.Mode!=FErrand::Race)
    {
        const auto Saved=M.Frame;M.Frame=Bike(P);Fleet::Model(M,Fleet::EModel::CourierRed);M.Frame=Saved;
        // A ring on the ground where somebody waits
        for(int I=0;I<R.Drops.Num();++I)if(!R.Drops[I].Done)
        {
            const double Beat=P.Subtle?.5:FMath::Frac(Time*.9+I*.3);M.Set(Tide::WorldAt(P.Game.S.Local,R.Drops[I].At,9));M.Surf=ESurf::Glow;
            M.Ring({0,0,0},150,14,DropTint[I%5],34);M.Ring({0,0,2},150*Beat+20,9*(1-Beat)+2,DropTint[I%5],30);
        }
        M.Surf=ESurf::Paint;
        return;
    }
}
void ErrandCast(AIslandCaptain& P,double Time)
{
    const auto& R=P.Errand;if(P.Page!=EPage::Errand||!R.Stage||!P.Scene||!P.Scene->Crowd)return;
    using namespace Tide::Folk;namespace Fleet=Tide::Clay::Fleet;
    auto& Crowd=*P.Scene->Crowd;const auto& G=P.Game;const auto& L=G.Here();
    if(R.Mode!=FErrand::Race)
    {
        FLook Me=PlayerLook(G.S.Color,G.S.Hair,G.S.Hat);Me.Hat=EHat::Helmet;Me[ESlot::Hat]=0xffc53d;Me.Bag=EBag::None;
        const auto Seats=Fleet::Seats(Fleet::EModel::CourierRed);
        if(Seats.Num()){auto Seat=Seats[0];Seat.Lean+=R.Boost?14:0;Fleet::Ride(P.Scene->Crowd,900,Me,Bike(P),Seat,Time);}
        for(int I=0;I<R.Drops.Num();++I)
        {
            const auto& Drop=R.Drops[I];const auto* Who=L.Person(Drop.Person);if(!Who)continue;
            const FVector2D In(FMath::Cos(FMath::DegreesToRadians(Drop.Yaw)),FMath::Sin(FMath::DegreesToRadians(Drop.Yaw)));const FVector2D At=Drop.At+In*.17;
            const FVector2D To=R.At-At;const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));const double Since=R.Clock-Drop.Took;
            if(Drop.Done&&Since>3.2)continue;
            FPose Pose=Act(Drop.Done?EAct::Cheer:To.Size()<6?EAct::Wave:EAct::Wait,Time,Who->Id);if(Drop.Done)Pose.Right=EHold::Box;
            Crowd.Show(UIslandCrowd::Extra(32,I),LookOf(*Who),Pose,FTransform(FRotator(0,Yaw,0),Tide::WorldAt(L.Id,At,6)));
        }
        return;
    }
    for(int I=0;I<R.Field.Num();++I)
    {
        const auto& One=R.Field[I];const double Way=FMath::Max(0.,One.Way);const FVector2D At=R.Along(Way),Ahead=R.Along(Way+.6)-R.Along(FMath::Max(0.,Way-.1));
        const FVector2D Dir=Ahead.GetSafeNormal(),Side(-Dir.Y,Dir.X);FTIGuest Fake;Fake.Id=I+1;Fake.Type=I%3==0?int(Tide::Surfer):int(Tide::Student);Fake.Look=One.Look;Fake.Size=1;
        FLook Look=LookOf(Fake,0);Look.Top=ETop::Tank;Look.Low=ELow::Shorts;Look.Shoe=EShoe::Sneaker;Look.Over=EOver::Bib;Look.Bag=EBag::None;Look[ESlot::Top]=DropTint[I%5];
        const bool Runs=R.Stage==2&&One.Home<=0;const double Pace=One.Pace*Tide::Unit;
        const FPose Pose=Runs?Walk(One.Way*Tide::Unit/FMath::Max(1.,StrideAt(Pace).Length)+I*.31,Pace):Act(One.Home>0?EAct::Cheer:EAct::Stretch,Time,I);
        Crowd.Show(UIslandCrowd::Extra(33,I),Look,Pose,FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),0),Tide::WorldAt(0,At+Side*((I-2)*.17),6)));
    }
}
}
