#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "CoastalScene.h"
#include "HarborIntro.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandCrowd.h"
#include "IslandErrand.h"
#include "IslandFair.h"
#include "IslandFestival.h"
#include "IslandSights.h"
#include "IslandFx.h"
#include "IslandShops.h"
#include "IslandTraffic.h"
#include "Algo/Sort.h"
#include "Components/StaticMeshComponent.h"

// What there is to hear around the spot the camera looks at. Five times a second the shops, trees, people, cars and boats of the
// island say how much they add. Everything of one kind becomes one loop whose side and level follow all of its sources, and
// only the six strongest are on. Between them single sounds: a plate, a bark, a car that goes past.
using namespace Tide;
using namespace Tide::Sound;
namespace
{
constexpr int Together=6;                             // loops with a place in the picture at the same time
double Ease(double From,double To,double X){return FMath::SmoothStep(From,To,X);}
// Things that make a sound now and then. How long until the next one, with a single source in the picture.
enum EHabit : int {Table,Coffee,Ice,Sewing,Bench,Site,Hoop,Vend,Toy,HenYard,Dawn,Cattle,Mouser,Dog,Post,Laugh,Toast,Song,Feast,CountHabits};
struct FHabit {double Least,Most;float Gain;};
constexpr FHabit Habits[CountHabits]={
    {1.4,4.2,.27f},{9,22,.16f},{4,11,.22f},{8,20,.17f},{6,15,.20f},{.9,3.2,.28f},{.7,1.6,.26f},{14,38,.20f},{18,50,.18f},
    {4,12,.18f},{9,26,.24f},{14,40,.20f},{22,70,.20f},{24,80,.17f},{4,13,.24f},{14,45,.18f},{8,26,.20f},{5,16,.19f},{5,13,.24f}};
}
struct FSoundscape
{
    struct FPart {double Power=0,Side=0,Open=0,Pitch=1,Most=0;};
    FPart Now[Clips::Loops],Next[Clips::Loops];
    bool On[Clips::Loops]={};
    TArray<FVector,TInlineAllocator<12>> Spots[CountHabits],Found[CountHabits];
    double Due[CountHabits]={};
    struct FPass {FVector2D At=FVector2D::ZeroVector;double Spoke=-60;};
    TArray<FPass> Cars;TArray<FObstacle> Out;
    TMap<FName,FVector> Boats;
    TMap<int,bool> Trade;
    double Look=0,Since=0,Shutter=0,Pass=0,Ring=20,CarsAt=0,Tell=0,Clatter=0;int Turn=0,Island=-1,Bounces=0,Lit=0;FVector Bounce=FVector::ZeroVector;
};

void UIslandSound::Air(AIslandCaptain& P,double Dt)
{
    if(!Scape)Scape=MakeShared<FSoundscape>();
    auto& X=*Scape;auto& G=P.Game;const auto& S=G.S;const auto& L=G.Here();const int Minute=S.Minute,Here=S.Local,Quarter=S.Season();
    const auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;
    const double Night=1.-Ease(5.*60.,6.5*60.,Minute)*(1.-Ease(18.*60.+20,20.*60.,Minute)),Gust=Fx?Fx->Gusting():1.;
    const bool Storm=S.Weather==Gale,White=Snowing(S);const double Wet=White?0.:Storm?1.:S.Weather==Showers?FMath::Min(1.,ShowerAt(S,S.Minute).Rain*(S.Season()<2?2.:1.)):0.,Close=FMath::Min(1.,Near),Calm0=Storm?.25:White?.7:1.-.55*Wet;
    if(X.Island!=Here){X=FSoundscape();X.Island=Here;for(int I=0;I<CountHabits;++I)X.Due[I]=Clock+Dice.FRandRange(1.f,float(Habits[I].Most));}
    auto Add=[&](int Clip,const FVector& At,double Much,double Pitch=1.)
    {
        const auto H=Heard(At);const double V=H.Gain*Much;if(V<.003)return;
        auto& A=X.Next[Clip];A.Power+=V*V;A.Side+=V*V*H.Pan;A.Open+=V*V*(H.Low>0?H.Low:15000.);if(V>A.Most){A.Most=V;A.Pitch=Pitch;}
    };
    auto Spot=[&](int Habit,const FVector& At){auto& F=X.Found[Habit];if(F.Num()<12&&Heard(At).Gain>.10f)F.Add(At);};

    // ---- who is there, a third of it at a time
    if(Clock>=X.Look)
    {
        X.Look=Clock+.066;
        if(X.Turn==0&&!Here&&Wet<.1)if(const auto Fair=Fest::When(S.Day,Minute);Fair.Phase!=Fest::Quiet)
        {
            // The people of a festival are not in the simulation. The afternoon before it is hammered together, the morning after it goes.
            const FVector Crowd=Square(G,Fair.Festival);
            if(Fair.Phase!=Fest::Open)Spot(Site,Crowd);
            else if(FestivalOpen(G)){Add(Clips::murmur,Crowd,.75);Spot(Feast,Crowd);if(Fair.Festival==BeerFest)Add(Clips::sizzle,Crowd,.6);}
        }
        if(X.Turn==0)for(const auto& B:L.Places)
        {
            if(IsRoad(B.Kind))continue;
            const FVector At=LotRoot(Here,B).GetLocation()+FVector(0,0,118);if(Heard(At).Gain<.05f)continue;
            if(B.Hours>0){if(Minute>=7*60&&Minute<20*60&&!Storm)Spot(Site,At);continue;}
            const bool Till=Sells(B.Kind),Busy=Till?Trading(G,L,B,Minute):B.Ready();const bool Day=Minute>=7*60&&Minute<19*60;
            if(Till&&!Lodging(B.Kind)&&Plans[B.Kind].Jobs)
            {
                bool* Was=X.Trade.Find(B.Id);
                if(!Was)X.Trade.Add(B.Id,Busy);
                else if(*Was!=Busy){*Was=Busy;if(Clock>X.Shutter&&P.IsPlaying&&ShootAt(Busy?Clips::shutter_up:Clips::shutter_down,At,.20f,Vary(),0,EBus::Air))X.Shutter=Clock+1.4;} // half the street opens at nine
            }
            switch(B.Kind)
            {
            case Barbecue:if(Busy){Add(Clips::sizzle,At,1.+.1*FMath::Min(6,QueueAt(G,B.Id)));Spot(Table,At);Spot(Toast,At);}break;
            case Kitchen:if(Busy){Add(Clips::sizzle,At,.7);Spot(Table,At);Spot(Table,At);Spot(Toast,At);}if(S.Happenings.Cat&&!Here)Spot(Mouser,At);break;
            case Cafe:if(Busy){Spot(Table,At);Spot(Coffee,At);}break;
            case Bakery:if(Busy)Spot(Table,At);break;
            case JuiceBar:if(Busy)Spot(Ice,At);break;
            case Inn:case Hotel:if(Minute>=7*60&&Minute<21*60)Spot(Table,At);break;
            case Market:case SurfShop:break;
            case GiftShop:if(Busy)Spot(Toy,At);break;
            case Vending:if(Day||Night<.9)Spot(Vend,At);break;
            case ParcelStation:if(B.Jobs>0&&Day)Spot(Post,At);break;
            case Stadium:if(!Here&&Sight::Playing(G)){Add(Clips::murmur,At,.9);Spot(Feast,At);}break;
            case Loom:if(B.Jobs>0&&Day)Spot(Sewing,At);break;
            case Workshop:case Cannery:if(B.Jobs>0&&Day)Spot(Bench,At);break;
            case Fountain:Add(Clips::fountain,At,Storm?.4:1.);if(Quarter==1&&Day&&!Wet){Add(Clips::children,At,.7);Spot(Laugh,At);}break;
            case School:
            {
                const bool Break=(Minute>=10*60&&Minute<10*60+30)||(Minute>=12*60&&Minute<13*60)||(Minute>=15*60+30&&Minute<17*60);
                if(!Storm&&Minute>=8*60&&Minute<17*60)Add(Clips::children,At,Break?1.:.25);if(Break&&!Wet)Spot(Laugh,At);break;
            }
            case Park:if(Day&&!Wet){Add(Clips::children,At,.35);Add(Clips::birds,At,.5);Spot(Laugh,At);Spot(Dog,At);}break;
            case Court:if(!Wet&&Minute>=9*60&&Minute<21*60)Spot(Hoop,At);break;
            case Beach:if(Day&&!Wet&&Quarter!=3){Add(Clips::children,At,Quarter==1?.7:.4);Spot(Laugh,At);}break;
            case Camp:if(!Wet&&Minute>=18*60&&Minute<23*60+30)Add(Clips::fire,At,1.);break;
            case Pier:case Fishery:case Station:Add(Clips::sea_quay,At,.8);break;
            case Coop:if(Night<.5)Spot(HenYard,At);if(Minute>=5*60&&Minute<8*60)Spot(Dawn,At);break;
            case Ranch:if(Night<.7)Spot(Cattle,At);break;
            case Field:case Farm:case Orchard:case Grove:case Garden:case Hive:Add(Clips::birds,At,.35);Add(Clips::night,At,.45);if(B.Kind==Orchard||B.Kind==Grove)Add(Clips::leaves,At,.5);break;
            case Home:case Apt:if(Minute>=7*60&&Minute<22*60)Spot(Dog,At);break;
            default:break;
            }
        }
        else if(X.Turn==1)
        {
            for(const auto& N:L.Nodes)if(N.Kind==Tree||N.Kind==Fruit)
            {
                const FVector At=WorldAt(Here,Pt(N.Cell),250);if(Heard(At).Gain<.04f)continue;
                Add(Clips::birds,At,.30);Add(Clips::leaves,At,.40);Add(Clips::night,At,.40);if(Quarter==1||S.Weather==Heat)Add(Clips::cicadas,At,.45);Spot(Song,At);
            }
            // The sea is a line, not a place: wherever the picture shows some of it, it is heard from there.
            const FVector2D Right(Aside),Up=FVector2D(Ahead).GetSafeNormal();
            for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J)
            {
                const FVector2D Q=FVector2D(Focus)+Right*(I*Half*.72)+Up*(J*Half*.62);const double In=Coast(Here,Q/Unit);
                if(In<2.2&&In>-7.)Add(Clips::sea_beach,FVector(Q,0),.5*(1.-Ease(.2,2.2,In))*Ease(-7.,-1.5,In));
            }
            if(P.Scene&&P.Scene->Traffic)for(const auto& [Name,Hull]:P.Scene->Traffic->Afloat)
            {
                static const FName Quiet[]={TEXT("Ramp"),TEXT("Party"),TEXT("Banana"),TEXT("SailA"),TEXT("SailB")};
                bool Mute=!Hull||!Hull->IsVisible();for(const FName& Q:Quiet)Mute|=Name==Q;if(Mute)continue;
                const FVector At=Hull->GetComponentLocation();FVector& Was=X.Boats.FindOrAdd(Name,At);const double Pace=FVector::Dist2D(At,Was)/FMath::Max(.05,Clock-X.Since);Was=At;
                if(Pace<25||Pace>4000)continue;
                const bool Big=Name==TEXT("Ferry")||Name==TEXT("CargoShip"),Fast=Name==TEXT("Speedboat")||Name==TEXT("JetA")||Name==TEXT("JetB");
                Add(Clips::ferry,At,Big?1.:Fast?.55:.6,Big?.86:Fast?1.75:1.12);
            }
            X.Since=Clock;
        }
        else
        {
            if(P.Scene&&P.Scene->Crowd)P.Scene->Crowd->Everybody([&](int64,const FVector& At){Add(Clips::murmur,At,.17);});
            FMemory::Memcpy(X.Now,X.Next,sizeof(X.Now));for(auto& A:X.Next)A=FSoundscape::FPart();
            for(int I=0;I<CountHabits;++I){X.Spots[I]=X.Found[I];X.Found[I].Reset();}
            Traffic(P);Mixture(P,Night,Gust,Wet,Calm0);
        }
        X.Turn=(X.Turn+1)%3;
    }

    // ---- single sounds
    if(P.IsPlaying&&P.Speed==0&&P.Page==EPage::Play)return;
    if(Storm)
    {
        // Nobody is out. What nobody tied down answers the gusts.
        if(Clock>=NextThunder&&P.IsPlaying)Thunder(Dice.FRandRange(1.5f,3.5f));
        if(Clock>=X.Clatter)
        {
            X.Clatter=Clock+Dice.FRandRange(2.5f,8.f)/FMath::Max(1.,Gust);const FVector At=Focus+FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),0)*Half*.8;
            if(X.Now[Clips::sea_quay].Power>1e-4&&Dice.FRand()<.5)ShootAt(Clips::rigging,At,.20f,Vary(),0,EBus::Air);else ShootAt(Any(Clips::rattle_0,2),At,float(.15*Gust),Vary(.10f),0,EBus::Air);
        }
        return;
    }
    for(int I=0;I<CountHabits;++I)if(Clock>=X.Due[I])
    {
        const int Many=X.Spots[I].Num();X.Due[I]=Clock+Dice.FRandRange(float(Habits[I].Least),float(Habits[I].Most))/FMath::Clamp(FMath::Sqrt(double(FMath::Max(1,Many))),1.,2.2);
        if(!Many)continue;
        const FVector At=X.Spots[I][Dice.RandRange(0,Many-1)];const float V=Habits[I].Gain*Vary(.22f);auto Do=[&](int Clip,float Loud=1.f,float Pitch=1.f,float Later=0){return ShootAt(Clip,At,V*Loud,Pitch*Vary(),Later,EBus::Air);};
        switch(I)
        {
        case Table:{const double R=Dice.FRand();if(R<.35)Do(Any(Clips::plate_0,2),.8f);else if(R<.62)Do(Clips::cutlery,.8f);else if(R<.86)Do(Any(Clips::cup_0,2),.8f);else Do(Clips::dishes);break;}
        case Coffee:Do(Clips::froth);break;
        case Ice:if(Dice.FRand()<.4)Do(Clips::blender,.8f);else Do(Clips::ice);break;
        case Sewing:Do(Clips::sewing);break;
        case Bench:if(Dice.FRand()<.6)Do(Clips::saw);else Do(Any(Clips::hammer_0,3));break;
        case Site:{const double R=Dice.FRand();if(R<.62){const float Tone=Vary(.06f);const int Blows=Dice.RandRange(1,3),Head=Clips::hammer_1+Dice.RandRange(0,1);for(int B=0;B<Blows;++B)Do(Head,1.f-B*.1f,Tone,B*.34f);}else if(R<.86)Do(Any(Clips::drill_0,2),.8f);else Do(Clips::saw,.7f);break;}
        case Hoop:
            // Dribbling, a pause, dribbling somewhere else.
            if(X.Bounces<=0){X.Bounces=Dice.RandRange(3,8);X.Bounce=At;}
            ShootAt(Clips::ball,X.Bounce,V,Vary(),0,EBus::Air);if(--X.Bounces<=0)X.Due[I]=Clock+Dice.FRandRange(3.f,11.f);break;
        case Vend:Do(Clips::vending);break;
        case Toy:Do(Dice.FRand()<.7?Clips::chime:Clips::squeak);break;
        case HenYard:Do(Dice.FRand()<.6?Clips::hen:Clips::hens);break;
        case Dawn:Do(Clips::rooster);break;
        case Cattle:Do(Clips::cow);break;
        case Mouser:Do(Any(Clips::cat_0,2));break;
        case Dog:if(Night<.8)Do(Any(Clips::dog_0,2));break;
        case Post:if(Dice.FRand()<.45)Do(Any(Clips::tape_0,2));else Do(Any(Clips::box_0,3));break;
        case Laugh:Do(Clips::kids_laugh);break;
        case Toast:if(Minute>=17*60){Do(Clips::clink);if(Dice.FRand()<.3)Do(Clips::pop_cork,.8f,1,.6f);}break;
        case Feast:
        {
            // What a big day sounds like is people. The band on the stage stays without a sound: this game has no music.
            const int Fest=FestivalOn(S.Day);const double R=Dice.FRand();
            if(Fest==MusicFest&&P.Scene&&P.Scene->Fair&&P.Scene->Fair->Show.Chorus>.4)Do(Any(Clips::cheer_0,2),1.1f);
            else if(Fest==BeerFest&&R<.6){Do(Clips::clink);Do(Clips::pop_cork,.9f,1,Dice.FRandRange(.3f,.9f));}
            else if((Fest==MayDay||Fest==NationalDay)&&R<.35)Do(Clips::pop_balloon,.8f);
            else if(Fest==NewYear&&Minute<20*60+20&&R<.2)Do(Clips::bangers,.8f);
            else if(R<.5)Do(Any(Clips::cheer_0,2),.8f);else if(R<.8)Do(Clips::clap_few);else Do(Clips::kids_laugh,.8f);
            break;
        }
        case Song:if(Night<.4&&Wet<.1)Do(Any(Clips::bird_0,4));break;
        default:break;
        }
    }
    if(Clock>=NextGull)
    {
        NextGull=Clock+Dice.FRandRange(18.f,44.f);const double In=Coast(Here,FVector2D(Focus)/Unit);
        if(Night<.7&&Wet<.5&&In<7.+Half/Unit)Shoot(Any(Clips::gull_0,3),float(.14*(1.-.6*Ease(0.,9.,In))*(.35+.65*Close)),Vary(.05f),0,EBus::Air,Dice.FRandRange(-.8f,.8f),Dice.FRandRange(-.8f,.8f),Close<.3?3000.f:0.f);
    }
    (void)Dt;
}

// A car is heard when it goes past, not all the time: the recording has its loudest moment where the car is closest.
void UIslandSound::Traffic(AIslandCaptain& P)
{
    auto& X=*Scape;if(!P.Scene||!P.Scene->Traffic||(P.IsPlaying&&P.Speed==0))return;
    P.Scene->Traffic->Vehicles(X.Out);const double Gone=FMath::Clamp(Clock-X.CarsAt,.05,1.);X.CarsAt=Clock;const FVector2D Mid(Focus);
    if(X.Cars.Num()!=X.Out.Num()){X.Cars.SetNum(X.Out.Num());for(int I=0;I<X.Out.Num();++I)X.Cars[I].At=X.Out[I].At*Unit;return;}
    for(int I=0;I<X.Out.Num();++I)
    {
        auto& C=X.Cars[I];const FVector2D At=X.Out[I].At*Unit,V=(At-C.At)/Gone;C.At=At;const double Pace=V.Size();
        if(Pace<140||Pace>2600||Clock<X.Pass||Clock-C.Spoke<13.)continue;
        const bool Small=X.Out[I].Wide<.09;const int Clip=Small?Clips::car_2:I%3==0?Clips::car_1:I%3==1?Clips::car_0:Clips::car_2;const double Peak=2.5,Long=Peak*2;    // all three are cut so that the car is next to us after that
        const double Until=FVector2D::DotProduct(Mid-At,V)/(Pace*Pace);if(Until<Peak-.7||Until>Peak+.5)continue;
        auto Where=[&](double T){return Heard(FVector(At+V*T,60));};const auto Middle=Where(Until);if(Middle.Gain<.16f)continue;
        C.Spoke=Clock;X.Pass=Clock+2.4;Shoot(Clip,(Small?.13f:.23f)*Middle.Gain,(Small?1.3f:1.f)*Vary(.06f),0,EBus::Air,Where(0).Pan,Where(Long).Pan,Middle.Low);
        if(Small&&Clock>X.Ring){X.Ring=Clock+Dice.FRandRange(18.f,50.f);Shoot(Clips::bike_bell,.13f*Middle.Gain,Vary(),float(Until*.7),EBus::Air,Middle.Pan,Middle.Pan);}
        else if(!Small&&Dice.FRand()<.05)Shoot(Clips::car_horn,.11f*Middle.Gain,Vary(),float(Until*.6),EBus::Air,Middle.Pan,Middle.Pan,5000);
    }
}

// From what was found to the levels of the loops.
void UIslandSound::Mixture(AIslandCaptain& P,double Night,double Gust,double Wet,double Calm0)
{
    using namespace Clips;
    auto& X=*Scape;const auto& S=P.Game.S;const bool Storm=S.Weather==Gale,White=Snowing(S);const double Close=FMath::Min(1.,Near),Above=1.-Close,Dawn0=Ease(4.5*60,5.5*60,S.Minute)*(1.-Ease(8.*60,10.*60,S.Minute));
    double Want[Loops]={};auto Sum=[&](int I){return FMath::Sqrt(X.Now[I].Power);};
    const double People=X.Now[murmur].Power/(.17*.17),Packed=Ease(9.,30.,People),Warm=S.Season()==3?.12:S.Season()==1?1.:.6;
    Want[sea_beach]=FMath::Max(.30*FMath::Min(1.15,Sum(sea_beach))*(Storm?1.35:1.),.55*Surge);
    Want[sea_quay]=.16*FMath::Min(1.,Sum(sea_quay))*(1.-.6*FMath::Min(1.,Sum(sea_beach)));   // behind the surf nobody hears it lap
    Want[murmur]=.15*FMath::Min(1.15,Sum(murmur))*(1.-.45*Packed)*Calm0;
    Want[crowd]=.19*Packed*FMath::Min(1.1,Sum(murmur))*Calm0;
    Want[children]=.12*FMath::Min(1.1,Sum(children))*Calm0;
    if(const double Party=Harbor::FilmParty();Party>0){Want[crowd]=FMath::Max(Want[crowd],.24*Party);Want[children]=FMath::Max(Want[children],.07*Party);}   // the beach of the resort, in the opening film
    Want[sizzle]=FMath::Max(.20*FMath::Min(1.2,Sum(sizzle))*(Storm?.3:1.),.24*Fry);
    Want[fountain]=.14*FMath::Min(1.,Sum(fountain));
    Want[fire]=.38*FMath::Min(1.,Sum(fire));
    Want[birds]=.115*FMath::Min(1.2,Sum(birds))*(1.-Night)*(1.-Wet)*(White?.3:1.)*(.65+.6*Dawn0);     // snow swallows it
    Want[cicadas]=.045*FMath::Min(1.2,Sum(cicadas))*Ease(8.*60,10.*60,S.Minute)*(1.-Ease(18.*60,19.5*60,S.Minute))*(1.-Wet);
    Want[night]=.080*FMath::Min(1.2,Sum(night))*Night*(1.-.8*Wet)*Warm;
    Want[leaves]=.065*FMath::Min(1.2,Sum(leaves))*FMath::Min(2.,Gust)*(S.Weather==Cloudy?1.3:Storm?1.6:1.);
    Want[ferry]=.20*FMath::Min(1.1,Sum(ferry));
    // The six strongest. Whoever is on already has a little credit, so that nothing flickers.
    int Order[]={sea_beach,sea_quay,murmur,crowd,children,sizzle,fountain,fire,birds,cicadas,night,leaves,ferry};
    Algo::Sort(Order,[&](int A,int B){return Want[A]*(X.On[A]?1.3:1.)>Want[B]*(X.On[B]?1.3:1.);});X.Lit=0;
    for(int I=0;I<UE_ARRAY_COUNT(Order);++I)
    {
        const int C=Order[I];const auto& A=X.Now[C];X.On[C]=I<Together&&Want[C]>.004;X.Lit+=X.On[C];if(!Desk)continue;
        if(!X.On[C]){Desk->Loop(C,{0,0,1,0,1.6f});continue;}
        const double Side=A.Power>0?A.Side/A.Power:0,Low=A.Power>0?A.Open/A.Power:0;
        Desk->Loop(C,{float(Want[C]),float(C==crowd?X.Now[murmur].Side/FMath::Max(1e-9,X.Now[murmur].Power):Side),float(C==ferry?A.Pitch:1.),float(Low>12000||C==crowd?0.:Low),C==ferry?.5f:.9f});
    }
    if(Diary&&Clock>=X.Tell)
    {
        X.Tell=Clock+2;FString Line=FString::Printf(TEXT("%.2f loops"),Clock);for(int I=0;I<Loops;++I)if(X.On[I])Line+=FString::Printf(TEXT(" %s %.3f"),Clips::Names[I],Want[I]);
        Diary->Add(Line+FString::Printf(TEXT(" people %.0f near %.2f"),People,Near));
    }
    if(!Desk)return;
    // What is everywhere. From high up there is nothing else.
    const double Inland=Ease(1.,13.,Coast(S.Local,FVector2D(Focus)/Unit)),Wild=Storm?Gust*Gust:1.;
    auto Wide=[&](int C,double Level,float Glide=2.5f){Desk->Loop(C,{float(Level),0,1,0,Glide});};
    Wide(sea_far,(.062-.034*Inland)*(1.+1.5*Above)*(Storm?2.2:1.));
    Wide(wind_high,Storm?.08:(.018+.075*Above)*(S.Weather==Cloudy?1.5:1.)*Gust,1.5f);
    Wide(wind_storm,Storm?.26*Wild:0,1.2f);Wide(cloth,Storm?.16*Close*Wild:0,1.2f);
    Wide(rain,White?0:Storm?.08:Wet*.28,3.f);Wide(rain_hard,Storm&&!White?.17*(.45+.55*Wild):0,1.5f);   // snow makes no sound
    if(Clock<Trip)Desk->Loop(ferry,{float(.24*FMath::Clamp((Trip-Clock)/3.,0.,1.)),0,.86f,0,.6f});
}
int UIslandSound::Placed()const{return Scape?Scape->Lit:0;}
