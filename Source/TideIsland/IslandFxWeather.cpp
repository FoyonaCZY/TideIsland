#include "IslandFx.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandFlora.h"
#include "IslandRoads.h"
#include "IslandSound.h"
#include "IslandStorm.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Materials/MaterialInstanceDynamic.h"

// Rain with depth, splashes and dripping awnings, showers with a rainbow and steaming streets behind them, the gale, the typhoon with its eye,
// blossom and falling leaves.
// The light, the wet ground and the thin streaks on the lens belong to IslandMood.cpp and M_Finish.
using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Fx;

namespace
{
inline float Paint(C K){return float(K&0xffffff);}
const FVector2D Blow(.9,.436);
}

void UIslandFx::FillSky()
{
    // Rain and storm leaves never change their data. They fill a box around the camera and wrap at its sides.
    auto Fill=[&](int Pool,UMaterialInstanceDynamic* M,TFunctionRef<FMote(int)> Drop0)
    {
        auto& P0=Pools[Pool];auto* Part=Parts[P0.Part].Get();Part->SetMaterial(0,M);const int N=P0.Ends.Num();TArray<float> Data;Data.Reserve(N*Floats);
        for(int I=0;I<N;++I){FMote X=Drop0(I);X.Birth=-10;X.Life=1.e8f;X.Seed=float((I+.5)/N);Data.Append(reinterpret_cast<const float*>(&X),Floats);}
        Part->SetCustomData(0,N-1,Data);TArray<FTransform> Here;Here.Init(FTransform(FVector(0,0,0)),N);Part->BatchUpdateInstancesTransforms(0,Here,false,false,true);Part->MarkRenderInstancesDirty();
    };
    Fill(SkyRain,Wet,[](int){FMote M;M.Look=float(Fx::Streak+Rainfall);M.Power=.62f;return M;});
    static constexpr C Dead[]={0x9bb34a,0xc9a23c,0x7f9a3e,0xd98a3a,0xb5b04a};
    Fill(SkyLeaf,Blown,[](int I){FMote M;M.Look=float(Fx::Storm);M.Tint=Paint(Dead[I%5]);M.From=M.To=float(1.9+I%4*.34);return M;});
}
// One number runs the storm. It draws breath, then it leans in for a few seconds: rain, trees, sea, awnings, camera and sound listen to it.
void UIslandFx::Gusts(AIslandCaptain& Captain,double Dt)
{
    const auto& S=Captain.Game.S;const double Now=Clock();const bool Eye=Island==0&&StormEye(S);
    const bool Gale0=Captain.IsPlaying&&S.Weather==Tide::Gale&&!Eye,Typhoon=Gale0&&Island==0&&StormIndoors(S);double Lean=0;
    Fury=SkyFresh?(Typhoon?1.:0.):FMath::Lerp(Fury,Typhoon?1.:0.,1.-FMath::Exp(-Dt*(Typhoon?.8:1.6)));
    if(Gale0)
    {
        if(Now>=NextSquall)
        {
            SquallAt=Now;SquallTop=.74+Dice.FRand()*.26;SquallLong=Typhoon?2.6+Dice.FRand()*2.8:1.5+Dice.FRand()*1.5;
            NextSquall=Now+SquallLong+(Typhoon?1.9+Dice.FRand()*2.4:3.6+Dice.FRand()*4.);
            if(auto* Plants=Scene()->Flora.Get();Plants&&!Calm)Plants->Shake(FVector2D(Focus)/Unit,Typhoon?3000.:1700.);
            Debris(Typhoon?(Calm?4:13):Calm?0:3);
        }
        const double T=Now-SquallAt;Lean=(T<.8?FMath::SmoothStep(0.,.8,T):T<SquallLong?1.-.16*FMath::Abs(FMath::Sin(T*4.1)):FMath::Exp(-(T-SquallLong)*1.2))*SquallTop;
    }
    Blows=FMath::Lerp(Blows,Gale0?Lee:Blow,SkyFresh?1.:1.-FMath::Exp(-Dt*1.3)).GetSafeNormal();if(Blows.IsNearlyZero())Blows=Blow;
    Squall=FMath::Lerp(Squall,Lean,1.-FMath::Exp(-Dt*7.));Blowing=1.+Fury*.16+Squall*FMath::Lerp(.24,.46,Fury);
    const double Water=Typhoon?1.:0.;Flood=float(SkyFresh?Water:FMath::Lerp(double(Flood),Water,1.-FMath::Exp(-Dt*(Typhoon?.30:.045))));
}
FRotator UIslandFx::Tremble()const
{
    // Somebody holds this camera in the wind. A pixel or two, and never for players who asked for less motion.
    if(Calm||Fury<.02)return FRotator::ZeroRotator;
    const double T=Clock(),A=Fury*(.12+.88*Squall),K=T-KickAt<.6?FMath::Exp(-(T-KickAt)*7.)*1.6:0.;
    auto N=[&](double F,double Q){return FMath::Sin(T*F+Q)*.6+FMath::Sin(T*F*1.73+Q*2.1)*.4;};
    return FRotator(N(41,0)*.040*(A+K),N(37,2)*.046*(A+K),N(23,4)*.06*(A+K)+N(2.9,1)*.17*A);
}
FVector UIslandFx::Anywhere()
{
    const double Lens=Closeness*8571.,A=FMath::DegreesToRadians(double(Turn)*.01),Far=-.30+.74*Dice.FRand();const V Ahead(FMath::Cos(A),FMath::Sin(A),0),Aside(-Ahead.Y,Ahead.X,0);
    const V Q=Focus+Ahead*(Far*Lens)+Aside*((Dice.FRand()-.5)*2.*(.35+Far*.24)*Lens);return V(Q.X,Q.Y,0);
}
void UIslandFx::Weather(AIslandCaptain& Captain,double Dt)
{
    const auto& S=Captain.Game.S;auto* World0=Scene();const double Now=Clock();
    const bool Menu=!Captain.IsPlaying,Eye=!Menu&&Island==0&&StormEye(S),Gale0=!Menu&&S.Weather==Tide::Gale&&!Eye,Typhoon=Gale0&&Island==0&&StormIndoors(S);
    if(SkyFresh){Squall=0;NextSquall=Now+.5+Dice.FRand();NextBolt=Now+2.4;}
    // It drives across the picture, on the side the wind blows to. Along the line of sight, where the wind really goes in the
    // usual view, every streak would shrink to a dot.
    const double See=FMath::DegreesToRadians(double(Turn)*.01);const FVector2D Across(-FMath::Sin(See),FMath::Cos(See)),Away(FMath::Cos(See),FMath::Sin(See));
    if(const double To=FVector2D::DotProduct(Blow,Across);FMath::Abs(To)>.25)Leaning=To>0?1.:-1.;
    Lee=(Across*Leaning*.94+Away*.34).GetSafeNormal();const FVector2D Drive=Lee;
    Gusts(Captain,Dt);
    const FShower Pour=Menu?FShower():ShowerAt(S,S.Minute+Captain.ClockDelta);const bool Warm=S.Weather==Showers&&S.Term()>=2;      // Warm: the hard, short rain of the wet season
    const double WantRain=Menu||Eye?0:S.Weather==Showers?Pour.Rain:Typhoon?1.:Gale0?.72:0.;
    const double Soft=SkyFresh?1.:1.-FMath::Exp(-Dt*(Eye||Warm?1.5:.8));
    Rain=FMath::Lerp(Rain,WantRain,Soft);Sheets=FMath::Lerp(Sheets,Gale0?1.:0.,Soft);if(WantRain<.01&&Rain<.01)Rain=0;
    Damp=SkyFresh?(Rain>0||Eye?1.:0.):Rain>.1?FMath::Min(1.,Damp+Dt*.4):FMath::Max(0.,Damp-Dt/(Eye?240.:55.));            // roofs go on dripping
    const double Side=Typhoon?1500.+1350.*Squall:Gale0?1050.*(1.+.30*Squall):Warm?210.:S.Weather==Showers?330.:120.;const FVector Aim(Drive.X*Side,Drive.Y*Side,Gale0?1450.:Warm?1950.:1750.);
    Storm=FMath::Lerp(Storm,Aim,SkyFresh?1.:1.-FMath::Exp(-Dt*(Gale0?3.:1.4)));Drift+=Storm*Dt;
    for(int I:{0,1})Drift[I]=FMath::Fmod(Drift[I],4.e6);
    auto Turn0=[&](int Pool,double Share)
    {
        auto& P0=Pools[Pool];const bool On=Share>0;if(P0.Shown!=On){P0.Shown=On;Parts[P0.Part]->SetVisibility(On);}P0.Until=On?1.e12:0;
    };
    const FLinearColor Way0(float(Storm.X),float(Storm.Y),float(Storm.Z),1.f),Gone(float(Drift.X),float(Drift.Y),float(FMath::Fmod(Drift.Z,1700.*4000.)),float(Fury*(.25+.55*Squall)));
    Turn0(SkyRain,Rain);
    if(Rain>0){FLinearColor W=Way0;W.A=float((Calm?Rain*.6:Rain)*FMath::Lerp(1.-.5*Fury,1.,FMath::SmoothStep(.28,.75,Closeness)));      // close up a typhoon would hide everything
        Wet->SetVectorParameterValue(TEXT("Storm"),W);Wet->SetVectorParameterValue(TEXT("Drift"),Gone);Wet->SetScalarParameterValue(TEXT("Sheets"),float(Calm?0.:Sheets));}
    // Torn leaves fly in a gale.
    const double Leafy=!Gale0?0:Typhoon?1.:.62;Turn0(SkyLeaf,Leafy);
    if(Leafy>0)
    {
        Leeward+=FVector2D(Storm.X,Storm.Y)*Dt*.92;for(int I:{0,1})Leeward[I]=FMath::Fmod(Leeward[I],4.e6);
        Blown->SetVectorParameterValue(TEXT("Storm"),FLinearColor(0,0,0,float(Leafy*(Calm?.4:1.))));Blown->SetVectorParameterValue(TEXT("Drift"),FLinearColor(float(Leeward.X),float(Leeward.Y),0,0));
        Blown->SetVectorParameterValue(TEXT("Isle"),Air->K2_GetVectorParameterValue(TEXT("Isle")));Blown->SetScalarParameterValue(TEXT("Which"),float(Island));
    }
    // Cloud at the rim of the picture: dark scud in the typhoon, the sunlit wall around its eye. Trees() puts it there.
    const double WantWall=Eye?1.:Typhoon?.85:0.,Old=Wall;Wall=SkyFresh?WantWall:FMath::Lerp(Wall,WantWall,1.-FMath::Exp(-Dt*.7));if(WantWall==0&&Wall<.01)Wall=0;
    if(Wall!=Old||SkyFresh)Air->SetScalarParameterValue(TEXT("Wall"),float(Wall));
    const double Big=FMath::Pow(Closeness,.55);
    if(Rain>.05&&!Menu)
    {
        // Drops land on whatever is there: roofs, awnings, asphalt, the sea.
        Pending+=Dt*Rain*(Calm?130.:Typhoon?330.+300.*Squall:Gale0?410.:530.);
        for(;Pending>=1.;Pending-=1.)
        {
            V At=Anywhere();const double High=Top(FVector2D(At));FMote M;M.Tint=Paint(0xdff3fb);
            if(High<World0->WaterHeight+3.){if(Dice.FRand()<.75*Fury)continue;At.Z=World0->WaterHeight+4.;M.Look=float(Fx::Ring+Flat);M.Life=float(.55+Dice.FRand()*.3);M.From=float(3*Big);M.To=float((19+Dice.FRand()*14)*Big);M.Power=.55f;}
            else
            {
                const FIntPoint Tile=Cell(FVector2D(At)/Unit);
                if(FMap::Inside(Tile)&&LotAt.Num()&&LotAt[FMap::Id(Tile)]&&Dice.FRand()<.60-.48*Fury){FMote R;R.Tint=Paint(0xe6f7ff);R.Look=float(Fx::Ring+Flat);R.Life=float(.46+Dice.FRand()*.2);R.From=float(4*Big);R.To=float((22+Dice.FRand()*16)*Big);R.Power=.34f;Throw(R,V(At.X,At.Y,High+3));}
                At.Z=High+18.*Big;M.Look=float(Fx::Splash+Icon);M.Life=float(.32+Dice.FRand()*.12);M.From=M.To=float((18+Dice.FRand()*11)*Big);M.Power=float(.92-.40*Fury);
            }
            Throw(M,At);
        }
    }
    if(Gale0)Tempest(Captain,Dt);else NextBolt=Now+3.;
    if(Eye)Lull(Captain);else if(Pour.Steam>.05&&Now>=NextSteam)Steaming(Pour.Steam);
    // A rainbow stands over the town once the sun is back, for as long as there is water in the air.
    if(const double Old0=Rainbow;Old0!=Pour.Bow||SkyFresh){Rainbow=SkyFresh||FMath::Abs(Pour.Bow-Old0)<.004?Pour.Bow:FMath::Lerp(Old0,Pour.Bow,1.-FMath::Exp(-Dt*1.2));Air->SetScalarParameterValue(TEXT("Bow"),float(Rainbow));}
    if(Rainbow>.004)Air->SetScalarParameterValue(TEXT("Lens"),float(FMath::Tan(FMath::DegreesToRadians(Captain.Lens->FieldOfView*.5))));
    SkyFresh=false;
    if(Rumble>=0){if(Captain.Audio)Captain.Audio->Thunder(Rumble);Rumble=-1;}
    // Lightning: two quick flashes and a glow that dies away. It lights the town from the far side of the sun.
    const double T=Now-BoltAt;double Flash=0;if(BoltAt>.01&&T<.75)Flash=T<.07?1.:T<.11?.18:T<.18?.9:.55*FMath::Exp(-(T-.17)*7.);
    if(Calm)Flash=FMath::Min(Flash,.25);
    const float White=float(Flash*4.6);FLinearColor Hue(.54f*White,.73f*White,White);
    // Fireworks use the same lamp: for a moment every roof and every street takes their colour.
    for(int I=Suns.Num()-1;I>=0;--I){const auto& F=Suns[I];const double Q=(Now-F.Start)/F.Life;if(Q>=1){Suns.RemoveAtSwap(I);continue;}if(Q>=0)Hue+=FLinearColor(FColor(uint8(F.Tint>>16),uint8(F.Tint>>8),uint8(F.Tint)))*float(F.Power*.62*FMath::Square(1.-Q)*FMath::Min(1.,Q*16.));}
    const float Peak=FMath::Max3(Hue.R,Hue.G,Hue.B);const bool Lit=Peak>.015f;if(Bolt->IsVisible()!=Lit)Bolt->SetVisibility(Lit);if(Lit){Bolt->SetIntensity(Peak);Bolt->SetLightColor(Hue/Peak);}
    // A light breeze shows itself once in a while on any other day.
    if(!Gale0&&!Menu&&!Calm&&Rain<.05&&Now>=NextGust)
    {
        NextGust=Now+2.6+Dice.FRand()*4.;V At=Anywhere();At.Z=Top(FVector2D(At))+120.+Dice.FRand()*200.;
        FMote M;M.Look=float(Fx::Gust+Along);M.Life=float(1.5+Dice.FRand()*.7);M.Tint=Paint(0xffffff);M.Speed=FVector3f(float(Blow.X*110),float(Blow.Y*110),float(Dice.FRandRange(-6.f,8.f)));M.From=M.To=float((20+Dice.FRand()*10)*Big);M.Aspect=6.2f;M.Power=.20f;Throw(M,At);
    }
}
void UIslandFx::Tempest(AIslandCaptain& Captain,double Dt)
{
    const double Now=Clock(),Big=FMath::Pow(Closeness,.55),Sea0=Scene()->WaterHeight;const V Drive(Lee.X,Lee.Y,0);
    if(Now>=NextGust)
    {
        // Strokes of wind and torn spray that race along the ground.
        NextGust=Now+(Calm?1.2:(.26+Dice.FRand()*.30)*(1.-.5*Fury));V At=Anywhere();At.Z=Top(FVector2D(At))+60.+Dice.FRand()*240.;
        FMote M;M.Look=float(Fx::Gust+Along);M.Life=float(.75+Dice.FRand()*.4);M.Tint=Paint(0xffffff);M.Speed=FVector3f(float(Drive.X*300),float(Drive.Y*300),float(Dice.FRandRange(-14.f,18.f)));M.From=M.To=float((34+Dice.FRand()*24)*Big);M.Aspect=5.6f;M.Power=.62f;M.Seed=Dice.FRandRange(.01f,.99f);Throw(M,At);
        if(Fury<.2)for(int I=0;I<2;++I){V Q=Anywhere();Q.Z=Top(FVector2D(Q))+30;FMote W;W.Look=float(Fx::Steam+Loose);W.Life=1.3f;W.Tint=Paint(0xd8e6ee);W.Speed=FVector3f(float(Drive.X*860),float(Drive.Y*860),20);W.From=float(80*Big);W.To=float(270*Big);W.Power=.24f;Throw(W,Q);}
    }
    if(Fury>.2&&Now>=NextVeil&&!Calm)
    {
        // Curtains of rain, one behind the other. In a gust they stand so close that the far side of the street goes pale.
        NextVeil=Now+(Squall>.4?.070+Dice.FRand()*.080:.22+Dice.FRand()*.28);const double Wide=(520.+Dice.FRand()*580.)*Big,Life0=.85+Dice.FRand()*.45,Pace=.85+Dice.FRand()*.35;V At=Anywhere();
        FMote M;M.Look=float(Fx::Veil+Along);M.Life=float(Life0);M.Tint=Paint(0xffffff);M.Speed=FVector3f((Drive*(1500.+700.*Squall)+V(0,0,-1050))*Pace);M.From=float(Wide);M.To=float(Wide*1.2);M.Aspect=.50f;M.Power=float((.34+.38*Squall)*Fury);
        At.Z=FMath::Max(Top(FVector2D(At)),Sea0)+Wide*.55+1050.*Pace*Life0*.6;Throw(M,At-Drive*Wide*1.3);
    }
    if(Fury>.2&&Now>=NextSpray)
    {
        // The wind takes the water off the ground again, and in white rags off the sea.
        NextSpray=Now+(Squall>.4?.040:.13)*(Calm?4.:1.);const V At=Anywhere();const double High=Top(FVector2D(At));const bool Water=High<Sea0+3.;
        FMote M;M.Look=float(Fx::Steam+Along);M.Life=float(.7+Dice.FRand()*.45);M.Tint=Paint(Water?0xe6eff2:0xdfe9ee);M.Speed=FVector3f(Drive*(1000.+1050.*Squall)+V(0,0,Water?40:22));M.Drag=.2f;M.From=float((Water?46:34)*Big);M.To=float((Water?165:120)*Big);M.Aspect=.82f;M.Power=float((Water?.34:.22)+.12*Squall);
        Throw(M,V(At.X,At.Y,(Water?Sea0:High)+(Water?36:18)));
    }
    if(Now>=NextBolt){const bool Real=Fury>.4&&!Calm&&Dice.FRand()<.55;Strike(Real);NextBolt=Now+(Fury>.4?3.2+Dice.FRand()*6.:7.+Dice.FRand()*12.);}
    (void)Dt;
}
// What nobody tied down crosses the picture: big leaves, twigs, receipts, now and then a plastic bag.
void UIslandFx::Debris(int Count)
{
    const double Big=FMath::Pow(Closeness,.5),Lens=Closeness*8571.,A=FMath::DegreesToRadians(double(Turn)*.01);const V Ahead(FMath::Cos(A),FMath::Sin(A),0),Drive(Lee.X,Lee.Y,0);
    static constexpr C Green[]={0x7fa23c,0x9bb34a,0x5f8f3a,0xc9a23c};
    for(int I=0;I<Count;++I)
    {
        const double R=Dice.FRand();const EBit Kind=R<.42?EBit::Leaf:R<.68?EBit::Twig:R<.92?EBit::Paper:EBit::Bag;
        V At=Focus+Ahead*((-.24+.60*Dice.FRand())*Lens)-Drive*(Dice.FRandRange(.08f,.46f)*Lens);At.Z=FMath::Max(Top(P(At)),Scene()->WaterHeight)+30.+Dice.FRand()*260.;
        FMote M;M.Look=float(Tumble);M.Life=float(2.8+Dice.FRand()*1.6);M.Tint=Paint(Kind==EBit::Leaf?Green[Dice.RandRange(0,3)]:Kind==EBit::Paper?(I%3?0xffffff:0xffe9c4):0xffffff);
        M.Speed=FVector3f(Drive*(980.+Dice.FRand()*760.)+V(0,0,20.+Dice.FRand()*90.));M.Weight=22;M.Sway=float(40+Dice.FRand()*90);M.Spin=float(Kind==EBit::Bag?2.6:4.+Dice.FRand()*6.);
        M.From=M.To=float((Kind==EBit::Leaf?2.3+Dice.FRand()*1.5:Kind==EBit::Twig?1.5+Dice.FRand()*.9:Kind==EBit::Paper?2.1+Dice.FRand()*.9:2.1)*Big);Throw(Kind,M,At,Dice.FRand()*1.5);
    }
}
void UIslandFx::Strike(bool Real)
{
    BoltAt=Clock();NextBolt=BoltAt+9.;Rumble=Real?.12+Dice.FRand()*.35:.7+Dice.FRand()*1.3;if(!Real||Calm)return;
    // Into whatever stands highest, else out at sea or on open ground. There has to be room above for the bolt to be seen.
    TArray<V,TInlineAllocator<8>> Peaks;auto* S=Scene();auto Fits=[&](const V& At){const FVector2D Q=Screen(At);return FMath::Abs(Q.X)<.82&&Q.Y>-.62&&Q.Y<.42;};
    for(const auto& X:Tops)if(X.Value.Peak>520.f&&X.Value.Z.Num())
    {
        int Best=0;for(int I=0;I<X.Value.Z.Num();++I)if(X.Value.Z[I]>X.Value.Z[Best])Best=I;
        const V Q(X.Value.Low.X+(Best/20+.5)*25.,X.Value.Low.Y+(Best%20+.5)*25.,X.Value.Z[Best]);if(Fits(Q))Peaks.Add(Q);
    }
    if(Peaks.Num()&&Dice.FRand()<.45){Fork(Peaks[Dice.RandRange(0,Peaks.Num()-1)]);return;}
    for(int Try=0;Try<40;++Try)
    {
        const V At=Anywhere();if(!Fits(At))continue;
        const bool Water=Coast(Island,P(At)/Unit)<-1.;const FIntPoint Q=Cell(P(At)/Unit);if(!Water&&(!FMap::Inside(Q)||LotAt.IsEmpty()||LotAt[FMap::Id(Q)]))continue;
        Fork(V(At.X,At.Y,Water?S->WaterHeight:Top(P(At))));return;
    }
}
void UIslandFx::Fork(const FVector& Foot)
{
    const double Big=FMath::Pow(Closeness,.7);const V Lens=Focus-Sight*(Closeness*8571.);KickAt=Clock();
    auto Path=[&](const V& From,const V& To,int Rounds,double Wide)
    {
        TArray<V> Line{From,To};
        for(int R=0;R<Rounds;++R,Wide*=.54)
        {
            TArray<V> Next;Next.Reserve(Line.Num()*2);Next.Add(Line[0]);
            for(int I=1;I<Line.Num();++I){const V D=(Line[I]-Line[I-1]).GetSafeNormal(),X=V::CrossProduct(D,Dice.GetUnitVector()).GetSafeNormal();Next.Add((Line[I]+Line[I-1])*.5+X*Dice.FRandRange(-1.f,1.f)*Wide);Next.Add(Line[I]);}
            Line=MoveTemp(Next);
        }
        return Line;
    };
    auto Draw=[&](const TArray<V>& Line,double Wide,double Power,double Thin)
    {
        for(int I=1;I<Line.Num();++I)
        {
            const V D=Line[I]-Line[I-1];const double Long=D.Size();if(Long<1)continue;const V N=D/Long,Ray=((Line[I]+Line[I-1])*.5-Lens).GetSafeNormal();const double Flat0=(N-Ray*V::DotProduct(N,Ray)).Size(),W=Wide*FMath::Lerp(1.,Thin,double(I)/Line.Num());if(Flat0<.2)continue;
            FMote M;M.Look=float(Fx::Arc+Along);M.Life=.50f;M.Tint=Paint(0xb4c4ff);M.Speed=FVector3f(N*6.);M.From=M.To=float(W);M.Aspect=float((Long*.5*Flat0+W)/W);M.Power=float(Power);M.Seed=.5f;Throw(M,(Line[I]+Line[I-1])*.5);
        }
    };
    const V Sky0=Foot+V(Dice.FRandRange(-1100.f,1100.f),Dice.FRandRange(-1100.f,1100.f),5600);const auto Trunk=Path(Sky0,Foot,5,640);Draw(Trunk,140*Big,1.15,.72);
    for(int K=0;K<5;++K)
    {
        const int I=6+K*5+Dice.RandRange(-2,2);if(!Trunk.IsValidIndex(I+1))continue;V Way=(Trunk[I+1]-Trunk[I]).GetSafeNormal()*.75+Dice.GetUnitVector()*.8;Way.Z=-FMath::Abs(Way.Z)-.25;
        Draw(Path(Trunk[I],Trunk[I]+Way.GetSafeNormal()*(700.+Dice.FRand()*900.),3,230),78*Big,.62,.35);
    }
    // Where it lands: a white flash, sparks, steam or a column of spray.
    Light(Foot+V(0,0,260),0xcfdcff,.55,3.2f,2800,1700);Shock(Foot,300,0xe6ecff,.42,0,.9);const bool Water=Foot.Z<Scene()->WaterHeight+8.;
    FMote F;F.Look=float(Fx::Glow+Loose);F.Life=.34f;F.Tint=Paint(0xc6d4ff);F.From=float(240*Big);F.To=float(420*Big);F.Power=.9f;Throw(F,Foot+V(0,0,60));
    for(int I=0;I<18;++I)
    {
        const V D=Dice.GetUnitVector();FMote M;M.Look=float((Water?Fx::Drop:Fx::Spark)+Along);M.Life=float(.45+Dice.FRand()*.45);M.Tint=Paint(Water?0xd8f1f8:0xfff3c8);M.Tint2=Paint(0xff9a4a);M.Speed=FVector3f(V(D.X,D.Y,FMath::Abs(D.Z)*1.5+.3)*(Water?430.:360.));M.Weight=880;M.From=float((Water?10.:9.)*Big);M.To=M.From*.5f;M.Power=1.6f;M.Aspect=1.5f;Throw(M,Foot+V(0,0,12),Dice.FRand()*.05);
    }
    for(int I=0;I<6;++I){FMote M;M.Look=float(Fx::Steam+Loose);M.Life=float(1.5+Dice.FRand()*.6);M.Tint=Paint(0xdfe4e8);M.Tint2=Paint(0x8f989f);M.Speed=FVector3f(V(Lee.X,Lee.Y,0)*180.+Dice.GetUnitVector()*50.+V(0,0,90));M.Drag=.6f;M.From=float(34*Big);M.To=float(150*Big);M.Power=.24f;Throw(M,Foot+V(0,0,20),.06+I*.03);}
}
// Warm asphalt gives the rain back as steam.
void UIslandFx::Steaming(double Much)
{
    const double Now=Clock(),Big=FMath::Pow(Closeness,.55);NextSteam=Now+(Calm?.35:.13)/FMath::Max(.15,Much);
    for(int Try=0;Try<10;++Try)
    {
        const V At=Anywhere();const FIntPoint Q=Cell(P(At)/Unit);if(!FMap::Inside(Q)||LotAt.IsEmpty()||LotAt[FMap::Id(Q)]>=0)continue;
        FMote M;M.Look=float(Fx::Steam+Loose);M.Life=float(3.2+Dice.FRand()*1.4);M.Tint=Paint(0xffffff);M.Tint2=Paint(0xd5e2ec);M.Speed=FVector3f(0,0,float(46+Dice.FRand()*24));M.Drag=.25f;M.From=float(46*Big);M.To=float((190+Dice.FRand()*90)*Big);M.Power=.27f;M.Wind=.9f;M.Sway=26;M.Spin=float(Dice.FRandRange(-.25f,.25f));Throw(M,V(At.X,At.Y,Top(P(At))+16));break;
    }
}
// The eye. The sun is back at once, the asphalt steams, light falls between the clouds. Everybody knows that it will not last.
void UIslandFx::Lull(AIslandCaptain& Captain)
{
    const double Now=Clock(),Big=FMath::Pow(Closeness,.55);
    if(Now>=NextSteam)Steaming(1.);
    if(!Calm&&Now>=NextVeil&&Scene()->Sun)
    {
        NextVeil=Now+.8+Dice.FRand()*.9;const V Down=Scene()->Sun->GetActorForwardVector();const V At=Anywhere();
        FMote M;M.Look=float(Fx::Spotlight+Along);M.Life=float(5.+Dice.FRand()*2.);M.Tint=Paint(0xfff0c8);M.Speed=FVector3f(Down*7.);M.From=M.To=float((190+Dice.FRand()*170)*Big);M.Aspect=5.4f;M.Power=.10f;Throw(M,V(At.X,At.Y,Top(P(At)))-Down*900.*Big);
    }
    (void)Captain;
}
// Petals and leaves come down from the trees that really stand there, awnings drip along their edge.
void UIslandFx::Trees(AIslandCaptain& Captain)
{
    const auto& G=Captain.Game;const auto& S=G.S;if(!(GTideFx&4))return;
    if(Wall>.01)
    {
        // Two sorts of cloud, both only along the upper rim of the picture.
        const bool Eye=Island==0&&StormEye(S);
        if(!Steady(Eye?0x7e1f0001u:0x7e1f0002u))for(int I=0;I<(Eye?22:15);++I)
        {
            FMote M;M.Look=float(Fx::Bank+Rim);M.Life=1.e6f;M.Seed=float((I+.35+.3*Dice.FRand())/(Eye?22:15));M.Tint=Paint(Eye?0xf1f6ff:0x8593a0);M.Tint2=Paint(Eye?0xa9bbd2:0x46525e);
            M.From=M.To=float(Eye?.36+I%3*.07:.36+I%3*.06);M.Aspect=float(Eye?.74:.52);M.Spread=float(Eye?1.27+I%2*.12:1.10+I%2*.08);M.Spin=float(Eye?.0075:.052*Leaning);M.Power=Eye?1.f:.74f;Keep(M,Focus,0);
        }
    }
    if(Rainbow>.004&&!Steady(0x7e1f0003u)){Basin=2;FMote M;M.Look=float(Fx::Bow+Fx::Arch);M.Life=1.e6f;M.From=M.To=.58f;M.Power=1;M.Seed=.5f;Keep(M,Focus,0);Basin=1;}
    const bool Dry=S.Weather!=Showers&&S.Weather!=Gale;const int Term=S.Season();
    if((Term==0||Term==2)&&!Calm)
    {
        if(CanopyKey!=G.Revision*7+Term){CanopyKey=G.Revision*7+Term;Crowns.Reset();Flora::Canopies(G,Crowns);Crowns.RemoveAll([&](const Flora::FCanopy& X){return X.Bare||(Term==0&&!X.Bloom)||X.Species>=Flora::ESpecies::Palm||X.Species==Flora::ESpecies::Pine;});}
        const int Into=(S.Day-1)%SeasonDays;int Left=1050;
        for(const auto& X:Crowns)
        {
            const int Count=Term==0?22:6+Into/2;if((Left-=Count)<0)break;
            const uint32 Key=HashCombine(GetTypeHash(int(X.At.X)),uint32(int(X.At.Y)+77777+Term*1000003+Count*17));if(Steady(Key))continue;
            for(int I=0;I<Count;++I)
            {
                FMote M;M.Look=float(Flutter);M.Life=float((Term==0?6.2:7.4)+I%4*.7);M.Tint=Paint(Term==0?(I%3?0xffc4d6:0xffe6ee):Mix(X.Leaf,I%2?0xf2a93b:0xd9662f,.25+.12*(I%4)));M.Drag=2;M.Weight=float(Term==0?118:150);
                M.From=M.To=float(Term==0?1.50+I%3*.26:1.45+I%3*.28);M.Spin=float(1.6+I%3*.5);M.Spread=float(X.Radius*1.05);M.Sway=float(26+I%3*9);M.Wind=Dry?1.15f:1.5f;M.Floor=float(Roads::Relief(Island).At(FVector2D(X.At)/Unit)+(Term==0?1.:2.));
                Keep(Term==0?EBit::Petal:EBit::Leaf,M,X.At+V(0,0,X.Height*.62),double(I)/Count);
            }
        }
    }
    if(Damp<.25)return;
    for(const auto& B:G.Here().Places)
    {
        if(OpenTile(B.Kind)||B.Hours||B.Kind==Fence)continue;const auto* Roof=Tops.Find(B.Id);if(!Roof)continue;
        const uint32 Key=HashCombine(uint32(B.Id)*911u+77u,uint32(FMap::Id(B.Cell)*4+B.Turn+B.Level*16384));if(Steady(Key))continue;
        // Walk in from the street until something is overhead: that edge drips.
        if(Large(B.Kind))continue;const double Floor=LotRoot(Island,B).GetLocation().Z;const FRotator Turned(0,B.Turn*90.,0);int Made=0;
        for(int I=0;I<12&&Made<10;++I)
        {
            const double Y=-182.+I*33.+Dice.FRandRange(-12.f,12.f);
            for(double X=-236.;X<40.;X+=12.)
            {
                const V Q=Middle(B)+Turned.RotateVector(V(X,Y,0));const double High=Top(FVector2D(Q));if(High<Floor+118.||High>Floor+330.)continue;
                const V Edge(Q.X,Q.Y,High-5.);const double Fall=FMath::Sqrt(FMath::Max(1.,High-Floor-10.)/490.),Every=FMath::Max(1.05+Dice.FRand()*1.2,Fall/.36),Phase=Dice.FRand();
                FMote M;M.Look=float(Fx::Drop+Drip);M.Life=float(Every);M.Tint=Paint(0xc4ecfa);M.From=M.To=7.6f;M.Floor=float(Floor+6);M.Power=1;Keep(M,Edge,Phase);
                FMote R;R.Look=float(Fx::Splash+Icon);R.Life=float(Every);R.SpareA=float(1.-.34/Every);R.Tint=Paint(0xdff3fb);R.From=R.To=22;R.Power=.95f;Keep(R,V(Q.X,Q.Y,Floor+16),FMath::Frac(Phase-(.62*Every+Fall)/Every+2.));
                ++Made;break;
            }
        }
    }
}
// Butterflies over the beds by day, fireflies between the trees on summer nights.
void UIslandFx::Nature(AIslandCaptain& Captain)
{
    const auto& G=Captain.Game;const auto& S=G.S;const auto& L=G.Here();if(!(GTideFx&8))return;
    const bool Fair=S.Weather!=Showers&&S.Weather!=Gale;const int Term=S.Season();
    if(Fair&&Term<3&&S.Minute>=7*60+30&&S.Minute<18*60)
    {
        static constexpr C Wings[]={0xffffff,0xffd84a,0x8cc8ff,0xff9d4a,0xfff3b0,0xd9a6ff};int Left=84;
        auto Bed=[&](const V& At,int Count,double Wide,uint32 Salt)
        {
            if((Left-=Count)<0)return;if(Steady(HashCombine(GetTypeHash(int(At.X)),uint32(int(At.Y)+123457)+Salt)))return;
            for(int I=0;I<Count;++I){FMote M;M.Look=float(Flit);M.Life=1.e6f;M.Tint=Paint(Wings[int(Clay::Noise(int(At.X),int(At.Y),I)*5.99)]);M.From=M.To=float(1.55+I%3*.22);M.Spread=float(Wide);M.Spin=float(.85+I%3*.2);M.Sway=float(34+I%2*8);Keep(EBit::Butterfly,M,At,0);}
        };
        for(const auto& B:L.Places)if(B.Ready()&&(B.Kind==Garden||B.Kind==Park||B.Kind==Orchard||B.Kind==Hive))Bed(Middle(B),B.Kind==Garden?3:2,B.Kind==Garden?135:110,uint32(B.Kind));
        for(const auto& N:L.Nodes)if(N.Kind==Wildflower&&N.RestUntil<=S.Day)Bed(WorldAt(Island,Pt(N.Cell),0),2,90,99);
    }
    if(Fair&&Term==1&&S.Minute>=19*60+5)
    {
        int Left=44;
        auto Swarm=[&](const V& At,int Count,double Wide){if(--Left<0||Steady(HashCombine(GetTypeHash(int(At.X)+5),uint32(int(At.Y)+223457))))return;for(int I=0;I<Count;++I){FMote M;M.Look=float(Fx::Firefly+Wander);M.Life=1.e6f;M.Tint=Paint(I%4?0xd6ff63:0xffe98a);M.From=M.To=float(22+I%3*5);M.Spread=float(Wide);M.Spin=float(.42+I%4*.09);M.Power=1;Keep(M,At+V(Dice.FRandRange(-70.f,70.f),Dice.FRandRange(-70.f,70.f),70+I%3*34),0);}};
        for(const auto& B:L.Places)if(B.Kind==Park||B.Kind==Garden||B.Kind==Orchard||B.Kind==Grove)Swarm(Middle(B),9,170);
        for(int I=0;I<L.Nodes.Num();I+=2)if(L.Nodes[I].Kind==Tide::Tree||L.Nodes[I].Kind==Wildflower)Swarm(WorldAt(Island,Pt(L.Nodes[I].Cell),0),9,230);
    }
}
