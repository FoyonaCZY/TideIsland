#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandFestivalSite.h"
#include "IslandFx.h"
#include "IslandModules.h"
#include "IslandTraffic.h"
#include "IslandLines.h"
#include "IslandAviation.h"
#include "Components/StaticMeshComponent.h"

// What happens on the island, heard where it happens and when its picture shows: UIslandFx calls Hear, Rocket and Clink at the
// moment it throws the paper, the shell or the coins. Whatever the hand did already has its sound (UIslandSound::Play), and
// what nobody would hear in life stays silent. So does a death.
using namespace Tide;
using namespace Tide::Sound;

// In front of the stage on the beach, on the lawn with the stalls, or in the street.
FVector UIslandSound::Square(const FSim& G,int Festival)
{
    if(Fest::OnBeach(Festival))return WorldAt(0,Fest::Waterside(G,Festival).On(3.,0),120);
    if(Fest::OnLawn(Festival))if(const auto& Green=Fest::Lawn(G,Festival);Green.Wide)return WorldAt(0,Green.Mid,120);
    return WorldAt(0,Pt(FestivalGround(G)),120);
}
void UIslandSound::Hear(AIslandCaptain& P,const FTideEvent& E)
{
    const auto& G=P.Game;const auto& L=G.Here();const FVector Me=WorldAt(E.Island,G.S.Player,110),At=E.At.X>-90?WorldAt(E.Island,Pt(E.At),120):Me,Quay=WorldAt(E.Island,Pt(L.Dock),120);
    const auto* B=E.Id?L.ById(E.Id):nullptr;const bool Street=B&&IsRoad(B->Kind);
    switch(E.Kind)
    {
    // ---- building
    case EHappen::BuildStarted:
        if(!B||Street)break;                          // the paving stone was laid by hand, see SfxChop
        ShootAt(Clips::box_heavy,At,.34f,Vary());ShootAt(Clips::hammer_1,At,.24f,1,.55f);ShootAt(Clips::hammer_1,At,.26f,1.02f,.90f);break;
    case EHappen::BuildDone:case EHappen::Upgraded:
        if(!B||Street)break;
        ShootAt(Clips::hammer_2,At,.24f,.96f);ShootAt(Clips::pop_table,At,.40f,Vary(),.22f);ShootAt(Clips::clap_few,At,.22f,1,.40f);break;
    case EHappen::Demolished:if(IsRoad(E.A)||E.A==Garden||E.A==Fence||E.A==Grove||E.A==Field)ShootAt(Any(Clips::soil_0,2),At,.24f,Vary());else {ShootAt(Clips::crash,At,.42f,Vary());ShootAt(Clips::box_heavy,At,.26f,.8f,.18f);}break;
    case EHappen::CommunityDone:ShootAt(Clips::bangers,E.At.X>-90?At:Me,.30f,1,.3f);ShootAt(Clips::clap_many,At,.26f,1,1.2f);break;
    // ---- goods
    case EHappen::ProductionDone:
        if(!B||Clock<NextGoods)break;NextGoods=Clock+1.6;
        ShootAt(B->Kind==Coop?Clips::hen:B->Kind==Ranch?Clips::cow:B->Kind==Loom?Clips::rustle_1:Any(Clips::box_0,3),At,.15f,Vary());break;
    case EHappen::CargoArrived:case EHappen::ShipArrived:
        if(const auto* Depot=L.ById(L.Nearest(Warehouse,L.Dock)))for(int I=0;I<3;++I)ShootAt(Clips::box_0+I,WorldAt(E.Island,Pt(Depot->Cell),60),.20f,Vary(),.42f+I*.18f);break;
    case EHappen::ShipLeft:ShootAt(Clips::horn_long,Quay,.34f,.80f);break;
    case EHappen::Exported:ShootAt(Clips::box_heavy,Quay,.20f,1.1f);break;
    case EHappen::OrderDone:Shoot(Any(Clips::tape_0,2),.20f,Vary());Shoot(Any(Clips::box_0,3),.18f,1,.34f);break;
    case EHappen::Cooked:Shoot(Clips::hiss,.16f,1.12f);Shoot(Any(Clips::plate_0,2),.18f,1,.55f);break;
    case EHappen::Ate:Shoot(Clips::cutlery,.18f,Vary());break;
    // ---- guests and neighbours
    case EHappen::BoatIn:
    {
        FVector Ship=Quay;if(P.Scene&&P.Scene->Traffic)if(const auto* Hull=P.Scene->Traffic->Afloat.FindRef(TEXT("Ferry")).Get();Hull&&Hull->IsVisible())Ship=Hull->GetComponentLocation();
        const auto H=Heard(Ship);                     // a horn carries across the whole island
        Shoot(Clips::horn_two,.12f+.26f*H.Gain,1,0,EBus::Town,H.Pan,H.Pan,H.Gain<.2f?1600.f:H.Low);break;
    }
    case EHappen::RegularIn:ShootAt(Clips::chime,Quay,.16f,Vary());break;
    case EHappen::MovedIn:ShootAt(Clips::keys,At,.24f,Vary());ShootAt(Clips::box_1,At,.18f,1,.7f);break;
    case EHappen::Married:ShootAt(Clips::clap_many,At,.20f);ShootAt(Clips::clink,At,.24f,1,.5f);ShootAt(Clips::pop_cork,At,.24f,1,.2f);break;
    case EHappen::Born:case EHappen::Befriended:case EHappen::Stayed:ShootAt(Clips::chime,At,.17f,Vary());break;
    case EHappen::Gifted:ShootAt(Clips::rustle_1,At,.14f,1.2f);break;
    case EHappen::Trained:ShootAt(Clips::bell_ready,At,.15f);break;
    case EHappen::StoodIn:if(E.A>=4&&B)ShootAt(Clips::clap_few,At,.20f);break;
    // ---- progress
    case EHappen::LevelUp:Shoot(Clips::bell_ready,.20f);Shoot(Clips::cheer_0,.16f,1,.15f,EBus::Town);break;
    case EHappen::Medal:case EHappen::CommissionDone:Shoot(Clips::bell_desk,.20f);Shoot(Clips::clap_few,.14f,1,.15f,EBus::Town);break;
    case EHappen::ComboMade:ShootAt(Clips::chime,At,.22f);Shoot(Clips::clap_few,.10f,1,.5f,EBus::Town);break;
    case EHappen::Ranked:if(E.A<E.B)Shoot(Clips::clap_few,.18f,1,.1f,EBus::Town);break;
    case EHappen::Trending:Shoot(Clips::buzz,.16f);Shoot(Clips::buzz,.16f,1.02f,.62f);Shoot(Clips::cheer_1,.10f,1,.4f,EBus::Town);break;
    case EHappen::PhotoPosted:for(int I=0;I<FMath::Clamp(E.B/22,1,4);++I)Shoot(Clips::ui_count,.14f,1.1f+I*.06f,.12f+I*.17f);break;
    case EHappen::DealOpened:Shoot(Clips::chime,.18f);break;
    case EHappen::ErrandDone:case EHappen::PartyDone:if((E.Kind==EHappen::PartyDone?E.B:E.A>=10?14-E.A:E.A)>=2)Shoot(Clips::pop_table,.30f,Vary(),.12f,EBus::Town);break;
    // ---- big days
    case EHappen::FestivalStart:
    {
        // A string of firecrackers before anything else.
        const auto H=Heard(Square(G,FestivalOn(G.S.Day)));
        Shoot(Clips::bangers,.10f+.26f*H.Gain,1,.2f,EBus::Town,H.Pan,H.Pan,H.Gain<.2f?2200.f:H.Low);Shoot(Clips::cheer_0,.08f+.18f*H.Gain,1,1.5f,EBus::Town,H.Pan,H.Pan,H.Low);break;
    }
    case EHappen::FestivalEnd:ShootAt(Clips::clap_many,Square(G,Fest::When(G.S.Day,G.S.Minute).Festival),.24f);break;
    // ---- trouble
    case EHappen::Shortage:if(E.A==1)Shoot(Clips::ui_switch,.22f,.62f,0,EBus::Town);break;       // the fuse
    case EHappen::StormDamage:ShootAt(Any(Clips::rattle_0,2),At,.40f,Vary());ShootAt(Clips::crash,At,.50f,.94f,.12f);break;
    case EHappen::StormNear:Shoot(Clips::rattle_1,.10f,.9f,0,EBus::Town,Dice.FRandRange(-.6f,.6f),0,3500);if(E.A<=1)Shoot(Clips::shutter_down,.18f,1,.8f,EBus::Town,.3f,.3f);break;
    case EHappen::StormEye:if(E.A==1)Gull();else Thunder(.6);break;
    case EHappen::StormPassed:Gull();Shoot(Clips::bird_0,.14f,1,.8f,EBus::Air,-.4f,.2f);if(E.A!=TurnHit||E.B==0)Shoot(Clips::cheer_1,.12f,1,.5f,EBus::Town);break;
    // ---- the state
    case EHappen::FireStarted:Afar(Clips::siren,At,.30f,.07f);break;
    case EHappen::FireOut:ShootAt(Clips::hiss,At,.34f,.8f);if(E.B)ShootAt(Clips::clap_few,At,.20f,1,.8f);break;
    case EHappen::CrimeDone:Afar(Clips::siren,At,.22f,.04f,1.12f);break;
    case EHappen::Outbreak:Afar(Clips::ambulance,At,.24f,.06f);break;
    case EHappen::Flooded:if(E.B>0)Shoot(Clips::splash_big,.12f,.8f,0,EBus::Town,-.3f,.3f,2600);break;
    case EHappen::LevelRaised:Shoot(Clips::bell_ready,.18f);Shoot(Clips::clap_few,.16f,1,.2f,EBus::Town);break;
    case EHappen::Elected:if(E.A){Shoot(Clips::cheer_0,.24f,1,.1f,EBus::Town);Shoot(Clips::clap_many,.22f,1,.7f,EBus::Town);}else Shoot(Clips::ooh_0,.18f,.86f,0,EBus::Town);break;
    case EHappen::MoneyPrinted:for(int I=0;I<4;++I)Shoot(Clips::receipt,.15f,1.08f+I*.03f,I*.17f);break;
    case EHappen::Devalued:Shoot(Clips::coins_out,.24f,.8f);Shoot(Clips::ooh_1,.14f,.9f,.5f,EBus::Town);break;
    case EHappen::EnvoyCame:Shoot(Clips::bell_desk,.17f);break;
    case EHappen::DealKept:Shoot(Clips::till,.20f);ShootAt(Clips::box_heavy,Quay,.24f,1,.2f);break;
    case EHappen::StampIssued:Shoot(Clips::ui_press_2,.24f,.7f);Shoot(Clips::rustle_0,.16f,1,.25f);break;
    case EHappen::GameWon:case EHappen::GameLost:if(P.Page!=EPage::Match)Shoot(E.Kind==EHappen::GameWon?Clips::stadium:Clips::ooh_1,.15f,1,.2f,EBus::Town,0,0,3200);break;
    case EHappen::PoacherCaught:Afar(Clips::siren,Quay,.16f,.05f,.9f);break;
    case EHappen::CruiseIn:Afar(Clips::fog_horn,Quay,.40f,.16f,.84f);break;
    default:break;
    }
}
void UIslandSound::Afar(int Clip,const FVector& World,float Close0,float Far,float Pitch,float Delay)
{
    const auto H=Heard(World);Shoot(Clip,Far+(Close0-Far)*H.Gain,Pitch,Delay,EBus::Town,H.Pan,H.Pan,H.Gain<.2f?1500.f:H.Low);
}
void UIslandSound::Lines(AIslandCaptain& P)
{
    auto* X=P.Scene?P.Scene->Lines.Get():nullptr;if(!X||X->Noises.IsEmpty()){if(X&&NoiseSeen>0)NoiseSeen=0;return;}
    if(NoiseSeen<0||NoiseSeen>X->Noises.Last().Serial)NoiseSeen=X->Noises.Last().Serial-1;
    const bool Jet=P.Game.S.Aviation.Routes.ContainsByPredicate([](const auto& R){return R.Size>0;});using ENoise=UIslandLines::ENoise;
    for(const auto& Q:X->Noises)
    {
        if(Q.Serial<=NoiseSeen)continue;NoiseSeen=Q.Serial;
        switch(Q.What)
        {
        case ENoise::TouchDown:Afar(Jet?Clips::jet_in:Clips::prop,Q.At,.34f,.07f,Jet?1.f:1.05f);ShootAt(Clips::squeak,Q.At,.20f,.7f,Jet?.5f:.2f);break;
        case ENoise::TakeOff:Afar(Jet?Clips::jet_out:Clips::prop,Q.At,.38f,.09f,Jet?1.f:1.12f);break;
        case ENoise::Horn:Afar(Clips::fog_horn,Q.At,.30f,.09f,.94f);break;
        case ENoise::Hoist:ShootAt(Clips::box_heavy,Q.At,.16f,Vary());break;
        case ENoise::Rocket:Afar(Clips::rocket,Q.At,.62f,.34f,.86f);break;
        case ENoise::Boom:Afar(Clips::salute_1,Q.At,.55f,.30f,.7f);break;
        }
    }
}
// Coins jump out of a door.
void UIslandSound::Clink(const FVector& From,int Coins,double In)
{
    ShootAt(Any(Clips::coins_in_0,3),From,(.10f+.03f*FMath::Min(3,Coins))*(Mine(SfxCoin)?1.7f:1.f),Vary(.06f),float(In)); // in a game they are for you
    if(Coins>=3)ShootAt(Clips::till,From,.12f,Vary(),float(In)+.05f);
}
// A shell: the lift, the climb, the burst together with its picture, and what is left of it crackles down. Sound needs its time
// too, so from far above everything comes a little later.
void UIslandSound::Rocket(const FVector& From,const FVector& Top,double Delay,double Climb,int Type,double Size)
{
    using namespace Tide::Fx;
    const FVector D=Top-Eye;const double Deep=FMath::Max(300.,FVector::DotProduct(D,Ahead)),X=FVector::DotProduct(D,Aside)/(Deep*Slope),Late=FMath::Min(.5,FVector::Dist(Top,Focus)/34300.+.05*Half/2800.);
    const float Pan=float(FMath::Clamp(X*.7,-.85,.85)),Near0=float(FMath::Clamp(.42+.58*FMath::Min(1.,Near*1.6),0.,1.)),Low=Near0<.6f?5000.f:0.f,Big=float(FMath::Pow(FMath::Clamp(Size,.3,1.8),.6))*Near0;
    constexpr EBus Bus=EBus::Town;const bool Up=Delay>-.3,Fast=Clock-LastLift<.45;if(Up)LastLift=Clock;    // in the game of the last night the rocket is up already
    Barrage=FMath::Min(14.,FMath::Max(0.,Barrage-(Clock-BarrageAt)*2.)+1.);BarrageAt=Clock;const float Room=float(1./FMath::Sqrt(1.+.22*FMath::Max(0.,Barrage-3.))); // a wall of shells is not a sum of shells
    if(Up&&(!Fast||Barrage<4))
    {
        Shoot(Clips::lift,.16f*Big,Vary(.08f),float(Delay+Late),Bus,Pan,Pan,Low);
        Shoot(Dice.FRand()<.22?Clips::rise_1:Clips::rise_0,.075f*Big,Vary(.10f),float(Delay+Late+.05),Bus,Pan*.8f,Pan,Low);
    }
    const float At=float(FMath::Max(0.,Delay+Climb+Late));
    switch(Type)
    {
    case Posy:Shoot(Any(Clips::burst_0,4),.50f*Big*Room,1.12f*Vary(.05f),At,Bus,Pan,Pan,Low);Shoot(Any(Clips::salute_0,2),.44f*Big*Room,Vary(.05f),At+.5f,Bus,Pan,Pan,Low);break;      // small flowers, one after the other
    case Palms:Shoot(Clips::sparks,.72f*Big*Room,Vary(.05f),At,Bus,Pan,Pan,Low);break;
    case Willow:case Crown:
        Shoot(Clips::burst_3,.88f*Big*Room,.88f*Vary(.04f),At,Bus,Pan,Pan,Low);if(Barrage<9||Dice.FRand()<.35)Shoot(Clips::crackle,.13f*Big*Room,.86f*Vary(.08f),At+(Type==Willow?1.15f:.80f),Bus,Pan,Pan,Low);break;
    default:
        Shoot(Any(Clips::burst_0,4),.74f*Big*Room,Vary(.07f),At,Bus,Pan,Pan,Low);if(Type==Peony&&(Barrage<6||Dice.FRand()<.3))Shoot(Clips::crackle,.10f*Big*Room,Vary(.10f),At+1.05f,Bus,Pan,Pan,Low);break;
    }
    // Whoever stands below has something to say.
    if(Clock>=NextOoh)
    {
        NextOoh=Clock+Dice.FRandRange(4.5f,9.f);const double R=Dice.FRand();const float Much=(.05f+.13f*float(FMath::Min(1.,Near)))*(Barrage>6?1.25f:1.f);
        Shoot(R<.52?Any(Clips::ooh_0,2):R<.72?int(Clips::kids_wow):Any(Clips::cheer_0,2),Much,Vary(.03f),At+.35f,Bus,-.15f,.15f);
    }
    if(Barrage>7)Applause=Clock+3.2;
}
void UIslandSound::Afterwards(AIslandCaptain& P)
{
    // The last shell is out. Two breaths of quiet, then everybody claps.
    if(Applause>0&&Clock>=Applause){Applause=0;const float Much=.10f+.20f*float(FMath::Min(1.,Near));Shoot(Clips::clap_many,Much,1,0,EBus::Town);Shoot(Clips::cheer_1,Much*.9f,1,.3f,EBus::Town);}
    (void)P;
}
