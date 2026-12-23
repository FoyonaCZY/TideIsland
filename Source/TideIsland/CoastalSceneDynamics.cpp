#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "IslandAvatar.h"
using namespace Tide;
using namespace Tide::Clay;

void ACoastalScene::Animate(AIslandCaptain& Captain,float Delta)
{
    WorldTime+=Delta;PeopleTick+=Delta;
    const double Phase=FMath::Fmod(Captain.Game.S.Minute+Captain.ClockDelta+(Captain.Game.S.Day-1)*49.,720.);
    const double TargetWater=-2.-10.*FMath::Cos((Phase-525.)*(2.*PI/720.));
    WaterHeight=FMath::Lerp(WaterHeight,TargetWater,1.-FMath::Exp(-Delta*1.8));
    OceanLayer->SetWorldLocation(V(0,0,WaterHeight+FMath::Sin(WorldTime*.63)*.85));
    if(CloudLayer)CloudLayer->SetWorldLocation(FVector(FMath::Sin(WorldTime*.008)*420.,0,FMath::Sin(WorldTime*.003)*28.));
    if(PeopleTick<1./30.)return;
    const double Dt=FMath::Min(.15,PeopleTick);PeopleTick=0;
    auto& G=Captain.Game;auto& S=G.S;
    Batch Hero;Hero.Deform=true;Hero.SeasonId=Season;Hero.TileSeed=S.Seed;Hero.Reserve(11000);
    const double Action=Captain.ActionTime>0?2.+1.-Captain.ActionTime/.66:-WorldTime*.15;
    Hero.Person(WorldAt(S.Local,S.Player,8),Captain.Heading,Captain.Gait,Captain.Moving?1.:0.,0,S.Color,S.Hair,S.Hat,25,true,Action);
    Hero.Bake(PlayerLayer,Base,0,true);
    Batch Neighbors;Neighbors.Deform=true;Neighbors.SeasonId=Season;Neighbors.Reserve(G.Here().People.Num()*8500);
    for(const auto& R:G.Here().People)
    {
        FVector2D& At=RenderPos.FindOrAdd(R.Id,R.Position);
        double& Yaw=RenderYaw.FindOrAdd(R.Id,135.+R.Id*73);
        double& Gait=RenderGait.FindOrAdd(R.Id,R.Id*1.79);
        const FVector2D Old=At;
        FVector2D DeltaTile=R.Position-At;
        if(DeltaTile.Size()>4.)At=R.Position;
        else At+=DeltaTile*(1.-FMath::Exp(-Dt*4.5));
        double Speed=DeltaTile.Size();
        bool Walking=Speed>.007;
        if(Walking)
        {
            Yaw+=FMath::FindDeltaAngleDegrees(Yaw,FMath::RadiansToDegrees(FMath::Atan2(DeltaTile.Y,DeltaTile.X)))*(1.-FMath::Exp(-Dt*9.));
            Gait+=(At-Old).Size()*7.3;
        }
        const auto Look=Avatar(PortraitIndex(R));
        Neighbors.Person(WorldAt(Island,At,8),Yaw,Gait,Walking?FMath::Clamp(Speed*7.,.25,1.):0.,Look.Skin,Look.Coat,Look.Hair,Look.Hat,R.Age,false,-WorldTime*.15);
    }
    Neighbors.Bake(PeopleLayer,Base,0,true);
    Batch Life;Life.Deform=true;Life.SeasonId=Season;Life.Reserve(24000);Life.Set(V::ZeroVector);
    AddLife(Captain,Life,WorldTime);
    Life.Bake(MotionLayer,Base,0,true);
    Batch LampsGlow;LampsGlow.Deform=true;LampsGlow.Reserve(6000);
    const double Hour=S.Minute/60.;
    const bool Night=Captain.IsPlaying&&(Hour>17.55||Hour<6.6);
    if(Night)for(auto& B:G.Here().Places)if(B.Ready()&&B.Online)
    {
        LampsGlow.Set(WorldAt(Island,Pt(B.Cell),2),B.Turn*90.);
        if(B.Kind==Lamp)LampsGlow.Oval({-165,135,197},{8,8,12},0xffc870,8,5);
        if(B.Kind==Beacon)
        {
            LampsGlow.Drum({0,0,589},63,63,72,0xffdf91,12);
            continue;
        }
        if(IsRoad(B.Kind)||OpenTile(B.Kind)||B.Kind==Fence||B.Kind==Wind||B.Kind==Mill||B.Kind==Well)continue;
        bool Shop=B.Kind==Market||B.Kind==Bakery||B.Kind==Cafe||B.Kind==JuiceBar||B.Kind==Creamery||B.Kind==Kitchen||B.Kind==Fishery;
        bool Tall=B.Kind==Apt||B.Kind==Inn||B.Kind==School||B.Kind==Museum||B.Kind==Hall;
        if(B.Kind==Warehouse||B.Kind==Workshop||B.Kind==Cannery||B.Kind==Loom||B.Kind==Ranch||B.Kind==Coop||B.Kind==Hive||B.Kind==Recycle||B.Kind==Farm||B.Kind==Greenhouse||B.Kind==Grove||B.Kind==Orchard)continue;
        int Floors=FMath::Clamp((Tall?2:1)+B.Level-1,1,4);
        const double Width=B.Kind==Home?314.:355.,Depth=B.Kind==Home?247.:278.;
        const double H=Floors*(B.Kind==Home?161.:148.)+12;
        for(int J=0;J<Floors;J++)for(int Side:{-1,1})
        {
            const double HH=Shop&&J==0?80:68,WW=Shop&&J==0?74:51;
            double Z=18.+(J+.5)*H/Floors+7+HH*.11;
            LampsGlow.Box({23-Depth*.5-12.7,Side*Width*.304,Z},{1.5,WW-5,HH*.68},(B.Id+J)%3?0xffcc78:0xffe4aa);
        }
    }
    LampsGlow.Bake(LightsLayer,Glow,0,false);
    if(S.Weather==Showers||S.Weather==Gale)
    {
        Batch Rain;Rain.Deform=true;Rain.Set(V::ZeroVector);Rain.Reserve(3500);
        const int Count=S.Weather==Gale?180:120;
        for(int I=0;I<Count;I++)
        {
            const double X=S.Player.X+Noise(I,7,991)*20.-10.;
            const double Y=S.Player.Y+Noise(I,19,991)*20.-10.;
            const double Fall=FMath::Frac(WorldTime*(S.Weather==Gale?1.9:1.4)+Noise(I,11,991));
            V A=WorldAt(S.Local,P(X,Y),1000.-Fall*1050.);
            V B=A+V(S.Weather==Gale?-65:-20,6,-130);
            Rain.Tube(A,B,.75,0.1,S.Weather==Gale?0xa3d0d8:0xc4dfe0,3,false);
            if(I%4==0&&Fall>.75)Rain.Ring(WorldAt(S.Local,P(X,Y),3),(Fall-.75)*125.+3.,1.2,0xdae4d3,10);
        }
        Rain.Bake(WeatherLayer,Glass,0,false);
    }
    else if(WeatherLayer)WeatherLayer->ClearAllMeshSections();
}

void ACoastalScene::AddLife(AIslandCaptain& Captain,Batch& B,double Time)
{
    const auto& S=Captain.Game.S;
    auto& L=Captain.Game.Here();
    for(const auto& Site:L.Places)if(Site.Ready()&&Site.Online)
    {
        B.Set(WorldAt(Island,Pt(Site.Cell),2),Site.Turn*90.);
        if(Site.Kind==Mill)B.Fan({-127,0,312},Time*18.,184,true);
        else if(Site.Kind==Wind)B.Fan({-60,0,576},Time*31.,239,false);
        else if(Site.Kind==Coop)for(int I=0;I<3;I++)
        {
            double A=Time*.19+I*2.2;
            B.Local({-140+FMath::Cos(A)*43.,-78+I*68.+FMath::Sin(A)*23.,0.},FRotator(0,Time*7.+I*81,0),.73);
            B.Animal(V::ZeroVector,0,3,Time*.5+I);B.Set(WorldAt(Island,Pt(Site.Cell),2),Site.Turn*90.);
        }
        else if(Site.Kind==Ranch)for(int I=0;I<2;I++)
        {
            B.Local({-134,-90+I*158.,0},FRotator(0,130+FMath::Sin(Time*.16+I)*32.,0),.68);
            B.Animal(V::ZeroVector,0,I,Time*.21+I);B.Set(WorldAt(Island,Pt(Site.Cell),2),Site.Turn*90.);
        }
        else if(Site.Kind==Hive)for(int I=0;I<4;I++)
        {
            double A=Time*1.9+I*1.57;
            B.Oval({FMath::Cos(A)*91,FMath::Sin(A*1.27)*83,113+FMath::Sin(A*1.41)*29},{5,3,3},Saffron,6,3);
        }
        if(Site.Kind==Bakery||Site.Kind==Workshop||Site.Kind==Cannery)for(int I=0;I<3;I++)
        {
            double P=FMath::Frac(Time*.18+I/3.);
            B.Oval({87+P*48,87+FMath::Sin(P*4)*8,371+P*162},{12+P*28,11+P*24,17+P*34},Mix(0xc0c4ae,0xe1e1ca,P),8,5,.09);
        }
    }
    B.Set(V::ZeroVector);
    // Gulls circle at different heights, with a clear wing beat.
    int Birds=S.Weather==Gale?2:6;
    for(int I=0;I<Birds;I++)
    {
        double A=Time*.035+I*2*PI/Birds;
        V At=WorldAt(Island,P(11+12*FMath::Cos(A),12*FMath::Sin(A)),550+I%3*85);
        auto F=B.Frame;B.Local(At,FRotator(0,FMath::RadiansToDegrees(A)+90.,0));
        double Flap=FMath::Sin(Time*2.6+I*1.8)*13.;
        B.Oval({0,0,0},{15,6,6},Sail,8,4);
        for(int Side:{-1,1}){B.Beam({0,0,0},{-4,Side*25.,Flap},6,3,Chalk);B.Beam({-4,Side*25.,Flap},{-16,Side*45.,Flap-7},5,2,0xa7bdbe);}
        B.Tube({13,0,1},{21,0,0},3,0,Saffron,6);
        B.Frame=F;
    }
    // Delivery carts follow the simulation's route and quantity, with continuous hour interpolation.
    for(auto& C:S.Cargo)if(C.From==C.To&&C.From==Island&&C.Path.Num()>1)
    {
        const double Progress=1.-(C.Tick-FMath::Frac(S.Minute/60.))/FMath::Max(1,C.MaxTicks);
        double At=FMath::Clamp(Progress,0.,.999)*double(C.Path.Num()-1);
        const int N=FMath::Clamp(int(At),0,C.Path.Num()-2);
        P Pos=FMath::Lerp(Pt(C.Path[N]),Pt(C.Path[N+1]),FMath::Frac(At));
        P D=Pt(C.Path[N+1]-C.Path[N]);
        B.Set(WorldAt(Island,Pos,12),FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)));
        B.Box({0,0,36},{100,60,12},Board);B.Crate({-5,0,41},.58,Goods[C.Item].Shade);
        for(int Side:{-1,1}){B.Tube({0,Side*30.,23},{0,Side*39.,23},21,21,0x5c5143,10);B.Beam({43,Side*24.,36},{96,Side*24.,53},6,6,Wood);}
    }
    B.Set(V::ZeroVector);
    if(Captain.BurstLife>0)
    {
        const double T=1.25-Captain.BurstLife;
        const V At=WorldAt(Island,Pt(Captain.BurstAt),15);
        C Color=Captain.BurstKind==7?0x8cd3d5:Captain.BurstKind==3?Board:Saffron;
        for(int I=0;I<13;I++)
        {
            const double A=I*2.39996,Speed=37+Noise(I,9,7)*62;
            V P0=At+V(FMath::Cos(A)*Speed*T,FMath::Sin(A)*Speed*T,20+118*T-84*T*T);
            if(Captain.BurstKind==7)B.Oval(P0,{3,3,7},Color,5,3);
            else B.Box(P0,V((1.-T/1.3)*(4+I%3*3)),I%3?Color:Chalk,FRotator(I*23+T*80,I*31+T*41,I*72));
        }
    }
}

void ACoastalScene::Preview(AIslandCaptain& Captain)
{
    if(!Captain.Planning())
    {if(GridOn){GlassLayer->ClearMeshSection(0);CursorLayer->ClearMeshSection(0);GridOn=false;}return;}
    GridOn=true;FIntPoint Cell=Captain.Hover.P;if(!FMap::Inside(Cell))return;
    Batch Ghost;Ghost.Set(V::ZeroVector);Ghost.Reserve(6000);
    const int Code=Captain.BuildCode();
    bool Valid=false;
    if(Code==-2)Valid=Captain.Game.Here().At(Cell)!=nullptr;
    else if(Code>=100)Valid=Coast(Island,Pt(Cell))>.75;
    else Valid=Captain.Game.Quote(Code,Cell).Valid();
    C Tint=Valid?0x58b999:0xdb5e4b;V Center=WorldAt(Island,Pt(Cell),10);
    Ghost.Box(Center,V(486,486,9),Tint);
    if(Code>=0&&Code<CountKinds&&Valid)
    {
        FTIPlace Fake;Fake.Kind=Captain.Plan;Fake.Cell=Cell;Fake.Style=Captain.Style;Fake.Level=1;Fake.Turn=Captain.Rotate;
        Ghost.Build(Fake,Island,0);
    }
    Ghost.Bake(GlassLayer,Glass,0,false);
}
