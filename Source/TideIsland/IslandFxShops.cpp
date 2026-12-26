#include "IslandFx.h"
#include "CoastalScene.h"
#include "IslandBuildProps.h"
#include "IslandCaptain.h"
#include "IslandFair.h"
#include "IslandFestival.h"
#include "IslandInside.h"
#include "IslandRoads.h"
#include "IslandShops.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// What goes on all the time: steam over the bakery, smoke at the grill, bubbles over the tea, the film in the evening,
// rubbish that smells, lights that flicker when the power is short, festivals, building work and the delivery drone.
using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Fx;
using Tide::Fest::Phrase;
using Tide::Fest::NewsToast;
using Tide::Fest::NewsPaper;
using Tide::Fest::NewsPuff;
using Tide::Fest::NewsSplash;

namespace
{
inline float Paint(C K){return float(K&0xffffff);}
constexpr double Everlasting=1.e7;
uint32 KeyOf(const FTIPlace& B,int Salt){return HashCombine(uint32(B.Id)*7919u+uint32(Salt)*131u,uint32(FMap::Id(B.Cell)*64+B.Level*8+B.Turn));}
// One puff of a plume: it starts small at the outlet, rises, spreads, tears and is gone.
FMote Plume(int Look,C Tint,double Life,double Rise,double From,double To,double Power,double Wind,C Under=0)
{
    FMote M;M.Look=float(Look+Loose);M.Tint=Paint(Tint);M.Tint2=Paint(Under);M.Life=float(Life);M.Speed=FVector3f(0,0,float(Rise));M.Drag=.42f;M.From=float(From);M.To=float(To);M.Power=float(Power);M.Wind=float(Wind);M.Spin=.35f;M.Sway=float(To*.16);M.Spread=float(From*.5);return M;
}
}

void UIslandFx::Survey(AIslandCaptain& Captain)
{
    for(auto& R:Runs)R.Value.Wanted=false;
    Blazes(Captain);                                         // first: a fire never goes without its flames
    Shops(Captain);
    Cinema(Captain);
    Trees(Captain);
    Nature(Captain);
    Candles(Captain);
    const double Now=Clock();
    for(auto It=Runs.CreateIterator();It;++It)
    {
        auto& R=It.Value();if(R.Wanted)continue;
        if(R.Ended<0)
        {
            // Nobody asked for it: no new round starts, what is in the air finishes.
            R.Ended=Now;for(const auto& X:R.Slots)if(auto* Part=Parts[Pools[X.Key].Part].Get()){Part->SetCustomDataValue(X.Value,16,float(Now));Part->MarkRenderInstancesDirty();}
        }
        else if(Now>R.Ended+(R.Life>1.e5?0.:R.Life)+.3){for(const auto& X:R.Slots)Pools[X.Key].Free.Add(X.Value);It.RemoveCurrent();}
    }
    Fresh=false;Filling=nullptr;
}
void UIslandFx::Shops(AIslandCaptain& Captain)
{
    auto& G=Captain.Game;const auto& L=G.Here();const int Minute=G.S.Minute;
    const bool Day=Minute>=7*60&&Minute<19*60,Evening=Minute>=17*60;
    // What a festival brings along smokes and steams as well.
    if(const auto* Fair=Scene()->Fair.Get();Fair&&Fury<.3&&G.S.Weather!=Gale)for(int I=0;I<Fair->Plumes.Num();++I)
    {
        const auto& X=Fair->Plumes[I];if(Minute<X.From||Minute>=X.Until||Steady(HashCombine(uint32(Fair->Now.Festival*64+I+7000),uint32(FMath::RoundToInt(X.At.X+X.At.Y*3)))))continue;
        if(X.Kind==Kit::Steam)for(int J=0;J<5;++J)Keep(Plume(Fx::Steam,0xffffff,2.7,66,13*X.Size,66*X.Size,.66,.85),X.At,J/5.);
        else
        {
            for(int J=0;J<7;++J)Keep(Plume(Fx::Puff,0xdfe3e8,3.4,84,17*X.Size,104*X.Size,.62,.85,0xffb070),X.At,J/7.);
            for(int J=0;J<4;++J){FMote M;M.Look=float(Fx::Dab+Loose);M.Tint=Paint(0xffb04a);M.Tint2=Paint(0xff4a1a);M.Life=float(1.1+J*.13);M.Speed=FVector3f(0,0,150);M.Drag=.5f;M.From=3.4f;M.To=2.f;M.Spread=float(30*X.Size);M.Sway=20;M.Power=1.7f;M.Wind=.5f;Keep(M,X.At-V(0,0,14),J/4.);}
        }
    }
    if(const auto* Fair=Scene()->Fair.Get();Fair&&Fair->Sparks.Num()&&Scene()->Nightfall()>.12f&&!Steady(HashCombine(Fair->Paper(),9001u)))
        for(const auto& X:Fair->Sparks){FMote M;M.Look=float(Fx::Glow+Loose);M.Life=1.e6f;M.Tint=Paint(X.Value);M.From=M.To=26;M.Power=.40f;Keep(M,X.Key,-.5);}      // half way through its endless life, where it has faded in
    for(const auto& B:L.Places)
    {
        if(!B.Ready()||IsRoad(B.Kind)||Tide::Inside::Bare(B.Id))continue;
        const auto* Known=Kit::LifeOf(B);const FRotator Turned(0,B.Turn*90.,0);const V Base=Middle(B);
        auto At=[&](const V& Q){return Base+Turned.RotateVector(Q);};
        const bool Open=Sells(B.Kind)?Trading(G,L,B,Minute):Plans[B.Kind].Jobs?B.Jobs>0&&Day:true;
        if(Known&&Open&&Fury<.3)for(int I=0;I<Known->Vents.Num();++I)            // nobody cooks in a typhoon
        {
            const auto& Vent=Known->Vents[I];const double Size=Vent.Size;const V Spot=At(Vent.At);
            const int Kind=B.Kind==Kitchen&&Evening?int(Kit::GrillSmoke):Vent.Kind;
            if(Vent.Kind==Kit::GrillSmoke&&!Evening)continue;                    // the grill is lit at five
            if(Steady(KeyOf(B,I+Kind*32)))continue;
            if(Kind==Kit::Steam)for(int J=0;J<6;++J)Keep(Plume(Fx::Steam,0xffffff,3.1,74,17*Size,86*Size,.74,.85),Spot,J/6.);
            else if(Kind==Kit::Smoke)for(int J=0;J<7;++J)Keep(Plume(Fx::Puff,B.Kind==Camp?0xd9dde2:0xeef0f1,3.7,78,13*Size,66*Size,B.Kind==Camp?.40:.55,.95),Spot,J/7.);
            else
            {
                for(int J=0;J<8;++J)Keep(Plume(Fx::Puff,0xdfe3e8,3.4,86,17*Size,92*Size,.48,.85,0xff8433),Spot,J/8.);
                for(int J=0;J<5;++J){FMote M;M.Look=float(Fx::Dab+Loose);M.Tint=Paint(0xffb04a);M.Tint2=Paint(0xff4a1a);M.Life=float(1.1+J*.13);M.Speed=FVector3f(0,0,150);M.Drag=.5f;M.From=3.6f;M.To=2.f;M.Spread=float(34*Size);M.Sway=20;M.Power=1.7f;M.Wind=.5f;Keep(M,Spot-V(0,0,14),J/5.);}
            }
        }
        if(B.Kind==JuiceBar&&Open&&Fury<.3&&Known&&Known->Lamps.Num()>1&&!Steady(KeyOf(B,900)))
        {
            // The cup on the roof blows bubbles. Its lamp stands 40 before and 120 above its foot.
            const V Cup=At(Known->Lamps.Last().At+V(48,-24,150+B.Level*26));
            for(int J=0;J<8;++J){FMote M;M.Look=float(Fx::Bubble+Loose);M.Tint=Paint(J%2?0xffb9d3:0xffe3c2);M.Tint2=Paint(J%3?0xc7b6ff:0xa7ecff);M.Life=float(3.6+J*.21);M.Speed=FVector3f(0,0,float(58+J%3*14));M.Drag=.25f;M.From=float(9+J%3*3);M.To=float(27+J%4*8);M.Spread=26;M.Sway=30;M.Wind=.45f;M.Power=1;Keep(M,Cup,J/8.);}
        }
        if(B.Kind==Fountain&&!Steady(KeyOf(B,901)))
        {
            for(int J=0;J<5;++J)Keep(Plume(Fx::Steam,0xe9fbff,2.2,34,34,96,.30,.5),At(V(0,0,34)),J/5.);
            for(int J=0;J<7;++J){FMote M;M.Look=float(Fx::Foam+Flat);M.Tint=Paint(0xffffff);M.Life=float(1.3+J*.12);M.From=8;M.To=float(34+J%3*9);M.Spread=118;M.Power=.7f;Keep(M,At(V(0,0,15)),J/7.);}
        }
        if(B.Kind==Hive&&Day&&G.S.Season()!=3&&!Steady(KeyOf(B,902)))
            for(int J=0;J<14;++J){FMote M;M.Look=float(Fx::Fly+Wander);M.Tint=Paint(J%3?0xf2b01e:0x3b2c12);M.Life=5;M.From=M.To=float(4.6+J%3);M.Spread=float(56+J%4*22);M.Spin=float(2.1+J%5*.35);Keep(M,At(V(-120+J%4*70,-90+J%3*90,78+J%2*26)),0);}
        if(B.Kind==Camp&&Evening&&!Steady(KeyOf(B,903)))
            for(const auto& Lit:Known?Known->Lamps:TArray<Kit::FLamp>())if(Lit.Paint==0xffa050)for(int J=0;J<8;++J){FMote M;M.Look=float(Fx::Dab+Loose);M.Tint=Paint(0xffc05a);M.Tint2=Paint(0xff4a1a);M.Life=float(1.5+J*.11);M.Speed=FVector3f(0,0,125);M.Drag=.4f;M.From=3.4f;M.To=1.8f;M.Spread=15;M.Sway=26;M.Power=1.8f;M.Wind=.5f;Keep(M,At(Lit.At)-V(0,0,26),J/8.);}
    }
    // Rubbish nobody has picked up. Bins on the street overflow when the place is a mess.
    if(L.Clean<62||L.Waste>45)
    {
        TArray<V> Piles;
        for(const auto& N:L.Nodes)if(N.Kind==Litter&&N.RestUntil<=G.S.Day&&Piles.Num()<14)Piles.Add(WorldAt(Island,Pt(N.Cell),30));
        if(L.Clean<50||L.Waste>60)if(auto* S=Scene();S->Streets)if(auto* Bins=S->Streets->Gear.FindRef(int(Roads::EGear::Bins)).Get())
            for(int I=0;I<Bins->GetInstanceCount()&&Piles.Num()<26;++I){FTransform T;if(Bins->GetInstanceTransform(I,T,true))Piles.Add(T.GetLocation()+V(0,0,84));}
        for(const V& Q:Piles)if(!Steady(HashCombine(GetTypeHash(int(Q.X)),uint32(int(Q.Y)+90000))))
        {
            for(int J=0;J<4;++J){FMote M;M.Look=float(Fx::Fly+Wander);M.Tint=Paint(0x1f2420);M.Life=4;M.From=M.To=float(4.2+J%2);M.Spread=float(20+J*7);M.Spin=float(4.6+J*.7);Keep(M,Q+V(0,0,16+J*7),0);}
            for(int J=0;J<2;++J){FMote M;M.Look=float(Fx::Smell+Icon);M.Tint=Paint(0x9fb548);M.Life=float(2.4+J*.3);M.Speed=FVector3f(0,0,30);M.From=M.To=15;M.Aspect=2.1f;M.Spread=16;M.Power=.55f;Keep(M,Q+V(0,0,52),J*.5);}
        }
    }
}
// The typhoon took the line down. Whoever sits inside has found a candle, a few only a torch.
void UIslandFx::Candles(AIslandCaptain& Captain)
{
    Wicks.Reset();const auto& G=Captain.Game;if(Island!=0||G.S.Storm.Dark<=G.S.Minute)return;
    for(const auto& B:G.Here().Places)
    {
        if(!B.Ready()||IsRoad(B.Kind)||OpenTile(B.Kind))continue;const auto* Known=Kit::LifeOf(B);if(!Known)continue;
        const uint32 Luck=KeyOf(B,905);if(Luck%100>=72)continue;const bool Torch=Luck%6==0;V Spot=V::ZeroVector;
        // On the sill of the hatch things are sold through, else beside the door, where it can be seen from the street.
        for(int Round=0;Round<2&&Spot.IsZero();++Round)for(const auto& X:Known->Doors)if(X.Hatch==(Round==0)){const V Out=X.Out.GetSafeNormal2D();Spot=X.At+Out*18.+V(-Out.Y,Out.X,0)*(X.Hatch?0.:(Luck&1?1.:-1.)*(X.Wide*.5+30.));Spot.Z=FMath::Max(X.At.Z,0.)+(X.Hatch?116.:112.);break;}
        if(Spot.IsZero()&&Known->Lamps.Num()){const V Q=Known->Lamps[0].At;Spot=V(Q.X-8.,Q.Y*.6+(int(Luck%3)-1)*36.,112);}
        if(Spot.IsZero())continue;
        const V At=Middle(B)+FRotator(0,B.Turn*90.,0).RotateVector(Spot);Wicks.Add({B.Id,At});if(Steady(KeyOf(B,905)))continue;
        FMote M;M.Look=float(Fx::Flame+Wander);M.Life=1.e6f;M.Tint=Paint(Torch?0xe6f2ff:0xffb65a);M.From=M.To=Torch?64.f:88.f;M.Spread=Torch?34.f:1.2f;M.Spin=Torch?.6f:5.f;M.Power=.95f;Keep(M,At,0);
    }
    Wicks.Sort([&](const auto& A,const auto& X){return FVector::DistSquared2D(A.Value,Focus)<FVector::DistSquared2D(X.Value,Focus);});if(Wicks.Num()>9)Wicks.SetNum(9);
}
// The film starts when it gets dark: a moving picture, a cone of light from the popcorn stand and its colours on the lawn.
void UIslandFx::Cinema(AIslandCaptain& Captain)
{
    auto& G=Captain.Game;const auto& L=G.Here();const bool On=G.S.Minute>=18*60+20&&G.S.Weather!=Showers&&G.S.Weather!=Gale;uint32 Key=1;
    if(On)for(const auto& B:L.Places)if(B.Kind==Tide::Cinema&&B.Ready())Key=HashCombine(Key,KeyOf(B,B.Style));
    if(Key==ScreenKey)return;
    ScreenKey=Key;Reels.Reset();Screens->ClearAllMeshSections();if(Key==1)return;
    if(!Shaft)
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Beam.M_Beam"));
        Shaft=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),this);
    }
    Batch Picture,Rays;Picture.RawUV=Rays.RawUV=true;
    for(const auto& B:L.Places)if(B.Kind==Tide::Cinema&&B.Ready())
    {
        // Same numbers as StarCinema() in IslandBuildings_Leisure.cpp.
        Batch None;None.Set(Middle(B),B.Turn*90.);const Kit::FSite Site(None,B,Island,B.Kind);const int N=Site.Level;const double Y=Site.Side,Wide=N==1?300:N==2?344:392,Tall0=Wide*.5,Low=N==1?58:66,X=192.6;
        Picture.Set(Middle(B),B.Turn*90.);const V Out(-1,0,0);
        const int I=Picture.Vertex({X,-Wide*.5,Low},Out,0xffffff,{0,0});Picture.Vertex({X,-Wide*.5,Low+Tall0},Out,0xffffff,{0,1});Picture.Vertex({X,Wide*.5,Low+Tall0},Out,0xffffff,{1,1});Picture.Vertex({X,Wide*.5,Low},Out,0xffffff,{1,0});
        Picture.TriangleIndex(I,I+1,I+2);Picture.TriangleIndex(I,I+2,I+3);
        const V Lens(-138,Y*(N>1?150:140),104),Mid(X-2,0,Low+Tall0*.5);Rays.Set(Middle(B),B.Turn*90.);
        for(int Blade=0;Blade<4;++Blade)
        {
            const V Half=Blade==0?V(0,Wide*.5,0):Blade==1?V(0,0,Tall0*.5):V(0,Wide*.42,(Blade==2?1.:-1.)*Tall0*.42);int Last=0;
            for(int Step=0;Step<=10;++Step)
            {
                const double A=Step/10.;const int First=Rays.Pos.Num();
                for(int Row=-1;Row<=1;++Row)Rays.Vertex(FMath::Lerp(Lens,Mid,A)+Half*(Row*(.03+.97*A)),V::UpVector,0xdfe8ff,{.03+A*.72,double(Row)});
                if(Step)for(int Row=0;Row<2;++Row){Rays.TriangleIndex(Last+Row,Last+Row+1,First+Row+1);Rays.TriangleIndex(Last+Row,First+Row+1,First+Row);}Last=First;
            }
        }
        Reels.Add(None.Frame.TransformPosition(V(60,0,130)));
    }
    Picture.Bake(Screens,Movie,0,false);Rays.Bake(Screens,Shaft,1,false);
}
void UIslandFx::Festival(AIslandCaptain& Captain,double Dt)
{
    auto& G=Captain.Game;const auto& L=G.Here();auto* S=Scene();const double Now=Clock();const int Minute=G.S.Minute;const double Big=FMath::Pow(Closeness,.5);
    Shining.Reset();
    // The film throws its colours over the beanbags.
    if(Reels.Num())
    {
        static constexpr C Glow0[]={0xffa060,0x7a7cff,0x9fdcff,0xff8fae};const double T=Now/9.;const int Scene0=int(T)%4;const double Cut=FMath::Frac(T),Dim=FMath::SmoothStep(0.,.04,Cut)*(1.-FMath::SmoothStep(.96,1.,Cut));
        const double Flick=(.86+.14*FMath::Sin(Now*7.3)*FMath::Sin(Now*11.7))*Dim;for(int I=0;I<Reels.Num();++I)Shining.Add(1810000+I,{Reels[I],Glow0[Scene0],float(1.5*Flick),760,330,0,0});
        if(Shaft)Shaft->SetScalarParameterValue(TEXT("Amount"),float((Calm?.62:.72+.14*FMath::Sin(Now*13.)*FMath::Sin(Now*31.))*Dim));
    }
    // The boss runs the show with their own hands: rockets in the New Year game, the lamp at the music festival. No second one on top of it.
    const bool Hands=Captain.Party.Stage>0&&(Captain.Party.Game==GameFire||Captain.Party.Game==GameLights);
    // Short of power: everything that burns stutters now and then.
    const bool Short=L.Demand>L.Power||Now<Brown,Out=Island==0&&G.S.Storm.Dark>Minute&&Now>=Brown;float Want=1;
    if(Out)Want=.02f;                                        // the typhoon took the line down
    else if(Short){const double T=FMath::Fmod(Now,3.4);if(T<.75)Want=T<.08?.25f:T<.16?.9f:T<.34?.12f:T<.42?.8f:T<.52?.3f:1.f;else Want=.92f;if(Calm)Want=.8f;}
    if(Out)
    {
        // Candlelight on whatever stands around it, and the boss carries a torch.
        for(int I=0;I<Wicks.Num();++I){const double Q=Wicks[I].Key*1.7;Shining.Add(1830000+Wicks[I].Key,{Wicks[I].Value,0xffa850,float(1.7*(.84+.16*FMath::Sin(Now*9.1+Q)*FMath::Sin(Now*5.7+Q*.7))),560,0,0,0});}
        const double A=FMath::DegreesToRadians(double(Captain.Heading));Shining.Add(1839999,{WorldAt(0,G.S.Player,130)+V(FMath::Cos(A),FMath::Sin(A),0)*170.,0xfff0d4,1.25f,680,0,0,0});
    }
    if(Want!=Grid){Grid=Want;S->Base->SetScalarParameterValue(TEXT("Power"),Grid);}
    // Building work: sparks from the welder, dust, a knock here and there.
    if(Now>=NextWork)
    {
        NextWork=Now+.28+Dice.FRand()*.4;TArray<const FTIPlace*,TInlineAllocator<16>> Sites;
        if(Minute>=7*60&&Minute<20*60)for(const auto& B:L.Places)if(B.Hours>0&&!IsRoad(B.Kind)&&Seen(Middle(B),1.))Sites.Add(&B);
        if(Sites.Num())
        {
            const auto& B=*Sites[Dice.RandRange(0,Sites.Num()-1)];const V Mid=Middle(B);const double High=FMath::Clamp(Tall(B),60.,420.);
            if(Dice.FRand()<.5)
            {
                const double A=Dice.FRand()*2*PI;const V At=Mid+V(FMath::Clamp(FMath::Cos(A)*260,-175.,175.),FMath::Clamp(FMath::Sin(A)*260,-175.,175.),40+Dice.FRand()*FMath::Min(High,260.)*.8);
                for(int I=0;I<9;++I){FMote M;M.Look=float(Fx::Spark+Along);M.Life=float(.35+Dice.FRand()*.4);M.Tint=Paint(0xfff1c0);M.Tint2=Paint(0xff9a3a);const V D=Dice.GetUnitVector();M.Speed=FVector3f(D*170.+V(0,0,70));M.Weight=760;M.Drag=.6f;M.From=float(5*Big);M.To=float(2*Big);M.Power=1.7f;M.Aspect=1.6f;Throw(M,At,I*.03);}
                FMote F;F.Look=float(Fx::Twinkle+Loose);F.Life=.24f;F.Tint=Paint(0xcfeaff);F.From=float(34*Big);F.To=float(22*Big);F.Power=2;Throw(F,At);Throw(F,At,.12);Light(At,0xcfe6ff,.3,1.1f,520,0);
            }
            else Dust(Mid+V(Dice.FRandRange(-150.f,150.f),Dice.FRandRange(-150.f,150.f),6),24,4,30,0xd8c7a4,0,50);
        }
    }
    if(Hands)NextShow=FMath::Max(NextShow,Now+2.);            // two breaths of quiet after it, then the programme goes on
    const int Fest=FestivalOn(G.S.Day);if(Fest==NoFestival||Island!=0)return;
    const bool Running=FestivalOpen(G);const V Middle0=WorldAt(0,Pt(FestivalGround(G)),8);
    // What the people of the festival report: glasses that meet, somebody's flash, a splash.
    if(auto* Fair=S->Fair.Get())
    {
        for(const auto& X:Fair->News)
        {
            if(X.What==NewsPaper){for(double E:{-1.,1.})Confetti(X.At+V(E*90,E*30,0),Calm?16:44,Festive(Dice.RandRange(0,5)),860,.5);continue;}
            if(X.What==NewsPuff||X.What==NewsSplash)
            {
                // White water: soft balls that fall back, and drops around them when something really fell in.
                const bool Fell=X.What==NewsSplash;const int Balls=Fell?13:3,Drops=Fell?26:2;
                for(int I=0;I<Balls;++I){FMote M;M.Look=float(Fx::Puff+Loose);M.Life=float(.45+Dice.FRand()*.4);M.Tint=Paint(0xf6fdff);M.Speed=FVector3f(Dice.FRandRange(-90.f,90.f)*(Fell?1.5f:.6f),Dice.FRandRange(-90.f,90.f)*(Fell?1.5f:.6f),float((Fell?190:60)+Dice.FRand()*120));M.Weight=420;M.Drag=1.4f;M.From=float((Fell?15:11)*Big);M.To=float((Fell?46:34)*Big);M.Power=.72f;Throw(M,X.At+V(Dice.FRandRange(-26.f,26.f),Dice.FRandRange(-26.f,26.f),0),Dice.FRand()*.06);}
                for(int I=0;I<Drops;++I){FMote D;D.Look=float(Fx::Drop+Along);D.Life=float(.5+Dice.FRand()*.4);D.Tint=Paint(0xe9fbff);D.Tint2=D.Tint;D.Speed=FVector3f(Dice.FRandRange(-210.f,210.f)*(Fell?1.f:.5f),Dice.FRandRange(-210.f,210.f)*(Fell?1.f:.5f),float((Fell?300:120)+Dice.FRand()*190));D.Weight=900;D.From=D.To=float(5*Big);D.Aspect=1.3f;Throw(D,X.At);}
                continue;
            }
            FMote M;M.Look=float(Fx::Twinkle+Loose);M.Life=X.What==NewsToast?.55f:.20f;M.Tint=Paint(X.What==NewsToast?0xffe29a:0xffffff);M.From=float((X.What==NewsToast?30:46)*Big);M.To=float((X.What==NewsToast?58:20)*Big);M.Power=X.What==NewsToast?1.5f:2.f;Throw(M,X.At);
            if(X.What==NewsToast)for(int I=0;I<7;++I){FMote D;D.Look=float(Fx::Drop+Along);D.Life=float(.45+Dice.FRand()*.3);D.Tint=Paint(I%2?0xffd25a:0xfff6e0);D.Tint2=D.Tint;D.Speed=FVector3f(Dice.FRandRange(-70.f,70.f),Dice.FRandRange(-70.f,70.f),float(130+Dice.FRand()*110));D.Weight=620;D.From=D.To=float(4.5*Big);D.Aspect=1.3f;Throw(D,X.At);}
        }
        Fair->News.Reset();
    }
    if(Now<NextShow)return;
    auto Around=[&](double R){const double A=Dice.FRand()*2*PI;const V Q=Middle0+V(FMath::Cos(A),FMath::Sin(A),0)*R*FMath::Sqrt(Dice.FRand());return V(Q.X,Q.Y,Top(FVector2D(Q))+4);};
    auto Balloon0=[&](const V& At,C K){FMote M;M.Look=float(Hover);M.Life=float(6.5+Dice.FRand()*2.);M.Tint=Paint(K);M.Speed=FVector3f(Dice.FRandRange(-16.f,16.f),Dice.FRandRange(-16.f,16.f),float(135+Dice.FRand()*60));M.From=M.To=float(1.05*Big);M.Sway=9;Throw(EBit::Balloon,M,At+V(0,0,90));};
    switch(Fest)
    {
    case MusicFest:
    {
        // Notes come out of the loudspeakers, paper flies over the audience when the chorus starts, coloured spots wander over the sand.
        const auto* Fair=S->Fair.Get();if(!Fair||!Fair->Show.Playing){NextShow=Now+.4;break;}
        NextShow=Now+.26+Dice.FRand()*.3;const auto& Sea=Fair->Sea;const bool Loud=Fair->Show.Chorus>.4;
        for(double E:{-1.,1.})if(Dice.FRand()<(Loud?.9:.45)){FMote M;M.Look=float(Fx::Note+Icon);M.Life=2.6f;M.Tint=Paint(Festive(Dice.RandRange(0,5)));M.From=M.To=float((30+Dice.FRand()*14)*Big);const FVector Forth=Sea.Shore.Frame().TransformVectorNoScale(V(70,E*-40,0));M.Speed=FVector3f(Forth+V(Dice.FRandRange(-20.f,20.f),Dice.FRandRange(-20.f,20.f),105));M.Drag=.5f;M.Sway=16;M.Spin=.3f;M.Wind=.3f;Throw(M,Sea.Stage(FVector2D(E*1.02,-.3),130+Dice.FRand()*180));}
        if(Loud&&!Calm&&Minute>=18*60&&Now>LastConfetti+Phrase*.8){LastConfetti=Now;for(double E:{-1.,1.})Confetti(Sea.Stage(FVector2D(E*.8,-.5),30),46,Festive(Dice.RandRange(0,5)),940,.5);}
        if(Minute>=18*60+30&&!Calm)for(int I=0;I<2;++I)
        {
            const double A=Now*(.55+.13*I)+I*2.1;auto Spot=[&](double T){return Sea.Shore.Frame().TransformPosition(V(330+190*FMath::Sin(A*1.3+T*1.1),430*FMath::Cos(A+T*.9),0));};
            const V A0=Spot(0),A1=Spot(1);FMote M;M.Look=float(Fx::Spotlight+Flat);M.Life=1.25f;M.Tint=Paint(Festive(int(Now*.8)+I*2));M.From=float(130);M.To=float(165);M.Power=.8f;M.Speed=FVector3f(A1-A0);Throw(M,V(A0.X,A0.Y,Roads::Relief(0).At(FVector2D(A0)/Unit)+9));
        }
        break;
    }
    case BeerFest:
        NextShow=Now+.16+Dice.FRand()*.16;if(!Running)break;
        {
            // Golden bubbles rise over every counter that pours, foam slops over now and then.
            TArray<V,TInlineAllocator<12>> Bars;for(const auto& B:L.Places)if((B.Kind==Kitchen||B.Kind==Barbecue)&&B.Ready())Bars.Add(Front(B,110,60));if(const auto* Fair=S->Fair.Get();Fair&&Fair->Green.Wide){const V Q=V(Fair->Green.Tile(Fair->Green.Deep*250.-230,60)*Unit,0);for(int I=0;I<3;++I)Bars.Add(V(Q.X,Q.Y,Roads::Relief(0).At(FVector2D(Q)/Unit)+110));}if(Bars.IsEmpty())break;const V At=Bars[Dice.RandRange(0,Bars.Num()-1)]; // nobody pours: every kitchen is shut and there is no fairground
            for(int I=0;I<3;++I){FMote M;M.Look=float(Fx::Bubble+Loose);M.Tint=Paint(0xffd25a);M.Tint2=Paint(0xfff3c8);M.Life=float(2.2+Dice.FRand());M.Speed=FVector3f(Dice.FRandRange(-24.f,24.f),Dice.FRandRange(-24.f,24.f),float(90+Dice.FRand()*50));M.Drag=.3f;M.From=float(8*Big);M.To=float((18+Dice.FRand()*20)*Big);M.Sway=15;M.Wind=.3f;Throw(M,At+V(Dice.FRandRange(-170.f,170.f),Dice.FRandRange(-170.f,170.f),0),I*.06);}
        }
        break;
    case NewYear:
    {
        // The last hour of the year is half a minute long. It has a programme, then nobody breathes for the last numbers on the beach (IslandFairYear.cpp), and at
        // half past nine everything goes up at once. The evening before a few go up early.
        const int Last=Minute-(20*60+20);if(Last<0){NextShow=Now+1.6+Dice.FRand()*1.8;Show=0;if(Minute>10*60&&Dice.FRand()<.5)Balloon0(Around(500),Festive(Dice.RandRange(0,5)));break;}
        // Everything goes up in the upper half of whatever the player looks at, from roofs, streets and boats. X runs across the picture, Y up from its middle.
        const double Reach0=FMath::Max(Closeness*8571.,5200.),Far=Reach0*.86,Hx=Far*FMath::Tan(FMath::DegreesToRadians(Captain.Lens?Captain.Lens->FieldOfView*.5:18.)),Hy=Hx*.5625;
        const V Right=V::CrossProduct(V::UpVector,Sight).GetSafeNormal(),Up=V::CrossProduct(Sight,Right).GetSafeNormal(),Eye0=Focus-Sight*Reach0;
        auto Shell=[&](double X,double Y,C K,int Type,double Later,double Size){const V To=Eye0+Sight*Far+Right*(X*Hx*.84)+Up*(Hy*(.10+.70*Y));const double Foot=FMath::Max(Top(FVector2D(To)),Scene()->WaterHeight)+10.;Firework(V(To.X,To.Y,Foot),FMath::Max(300.,To.Z-Foot),K,Type,Later,Size);};
        const int K=Show++;const C A=Festive(K),B=Festive(K+2),D=Festive(K+4);const bool Finale=Last>=67&&Last<90;
        if((G.S.Day-1)%(SeasonDays*4)+1!=Festivals[NewYear].Until){NextShow=Now+2.2+Dice.FRand()*1.6;Shell(Dice.FRandRange(-.9f,.9f),.2+Dice.FRand()*.6,A,K%4,0,.72+Dice.FRand()*.2);break;}
        if(Last>=60&&Last<67){Show=1;NextShow=Now+.1;break;}
        if(Last>=90){NextShow=Now+1.3+Dice.FRand()*.9;Shell(Dice.FRandRange(-.9f,.9f),.25+Dice.FRand()*.6,A,K%4,0,.8+Dice.FRand()*.25);break;}
        if(Finale)
        {
            // One wall of gold with colour in front of it.
            NextShow=Now+(Calm?1.6:.62);Shell(Dice.FRandRange(-1.f,1.f),.55+Dice.FRand()*.45,0xffd36a,K%2?Willow:Crown,0,1.15+Dice.FRand()*.3);if(!Calm){Shell(-.9+(K%5)*.45,.15+Dice.FRand()*.5,A,K%3==0?Posy:Peony,.16,.82);if(K%2)Shell(.9-(K%5)*.45,.1+Dice.FRand()*.4,B,K%4==1?Palms:Halo,.34,.84);}
            break;
        }
        switch(K%8)
        {
        case 0:NextShow=Now+1.52;for(int I=-1;I<=1;++I)Shell(I*.72,.55-FMath::Abs(I)*.12,0xffd36a,Crown,FMath::Abs(I)*.10,1.12);break;                                  // three crowns to open with
        case 1:NextShow=Now+1.58;for(int I=0;I<5;++I)Shell(-.9+I*.45,.28+.55*FMath::Sin((I+.5)/5.*PI),Festive(I),Peony,I*.15,.78);break;                               // a fan from left to right
        case 2:NextShow=Now+1.65;Shell(0,.52,0xff4f74,HeartShell,.25,1.2);Shell(-.82,.40,A,Halo,0,.82);Shell(.82,.40,A,Halo,.08,.82);break;
        case 3:NextShow=Now+1.45;Shell(-.55,.62,0x7dff9a,Palms,0,1.05);Shell(.5,.70,0xffc53d,Palms,.28,1.15);Shell(0,.22,D,Posy,.55,.8);break;
        case 4:NextShow=Now+1.72;Shell(-.35,.72,0xffc65a,Willow,0,1.5);Shell(.78,.36,A,Posy,.5,.95);Shell(.15,.16,B,Peony,.8,.7);break;
        case 5:NextShow=Now+1.58;Shell(-.62,.44,0x3fd6ff,FishShell,0,1.);Shell(.12,.66,0xffc53d,FishShell,.30,1.1);Shell(.82,.40,0xff5b6e,FishShell,.6,.95);break;       // the island's own
        case 6:NextShow=Now+1.58;for(int I=4;I>=0;--I)Shell(-.9+I*.45,.70-.42*FMath::Sin((I+.5)/5.*PI),Festive(I+3),I%2?Halo:Peony,(4-I)*.15,.80);break;               // and back again
        default:NextShow=Now+1.58;for(int I=0;I<4;++I)Shell(I%2?.72:-.72,I<2?.80:.20,Festive(K+I),Posy,I*.12,.85);Shell(0,.5,0xffffff,Peony,.5,1.25);break;
        }
        break;
    }
    case SurfCup:
        NextShow=Now+.8+Dice.FRand()*.7;if(!Running)break;
        for(const auto& B:L.Places)if((B.Kind==Beach||B.Kind==SurfShop)&&B.Ready()&&Dice.FRand()<.6){Confetti(Front(B,170,40),6,Festive(Dice.RandRange(0,5)),470,.4);if(Dice.FRand()<.3)Balloon0(Front(B,200,0),Festive(++Show));}
        break;
    default:   // the long weekends, the run and the canoes: balloons and paper all over the square
        if(const auto* Fair=S->Fair.Get();Fair&&Fair->Pops.Num())
        {
            // Where there is scenery: a balloon that got away, now and then a handful of paper, wherever people have their pictures taken.
            NextShow=Now+2.4+Dice.FRand()*2.6;if(!Running)break;
            const V At=Fair->Pops[Dice.RandRange(0,Fair->Pops.Num()-1)]+V(Dice.FRandRange(-90.f,90.f),Dice.FRandRange(-90.f,90.f),0);++Show;
            for(int I=0;I<(Show%4==0?5:2);++I)Balloon0(At+V(Dice.FRandRange(-60.f,60.f),Dice.FRandRange(-60.f,60.f),-60),Festive(Show*3+I));if(Show%3==0&&!Calm)for(double E:{-1.,1.})Confetti(At+V(E*110,E*40,-80),26,Festive(Dice.RandRange(0,5)),760,.45);break;
        }
        NextShow=Now+.7+Dice.FRand()*.8;if(!Running)break;
        Balloon0(Around(420),Festive(++Show));if(Dice.FRand()<.4)Confetti(Around(380)+V(0,0,30),10,Festive(Dice.RandRange(0,5)),520,.45);break;
    }
    (void)Dt;
}
