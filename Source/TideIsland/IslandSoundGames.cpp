#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "IslandCaptain.h"
#include "IslandErrand.h"
#include "IslandParty.h"
#include "IslandShift.h"

// The games: the counter, the round with the parcels, the run, packing, the front desk, the lamp, the fireworks. Their rules live
// in plain structs, so this file only watches them and the pages need no line of their own. While a game is on, the small
// clicks and thuds its page still asks for stay silent (UIslandSound::Mine). The rod has its own cues, see Cue.
using namespace Tide;
using namespace Tide::Sound;
struct FPlayed
{
    int Page=-1,Stage=0,Ended=0,Made=0,Bumps=0,LastId=0,Home=0,Belt=0,Fallen=0,Box=0,Broken=0,Placed=0,Hand[3]={-1,-1,-1},Lost=0,Paint=0,Right=0,Ask=-1,Rows=0,Left=99,Missed=0;
    double Note=-1,Pace=0,Step=0,Cheer=0,Slots[8]={},Said=0;int Slot[8];bool Wrapped=false,Gold[8]={};
    FPlayed(){for(int& S:Slot)S=-1;}
};
// Asked for by a page whose game speaks for itself.
bool UIslandSound::Mine(int I)const
{
    if(!Source||!(Source->Page==EPage::Errand||Source->Page==EPage::Shift||(Source->Page==EPage::Festival&&Source->Party.Game>=GameLights&&Source->Party.Game<=GameSurf)))return false;
    return I==SfxPress||I==SfxPlant||I==SfxChop||I==SfxHarvest||I==SfxSave||I==SfxError||I==SfxCoin||I==SfxTalk||I==SfxStart||I==SfxReward;
}
void UIslandSound::Games(AIslandCaptain& P,double Dt)
{
    if(!Played)Played=MakeShared<FPlayed>();
    auto& X=*Played;const EPage Page=P.Page;const bool Fresh=X.Page!=int(Page);if(Fresh){X=FPlayed();X.Page=int(Page);X.Cheer=Clock+2;}
    constexpr EBus Town=EBus::Town;Fry=Surge=0;
    auto Leaves=[&](float Loud,float Side){for(int I=0;I<4;++I)Shoot(Clips::step_road_0+I%3,Loud*(1.f-.2f*I),1.04f*Vary(),.10f+I*.27f,Town,Side,Side*1.8f);}; // somebody walks off
    const bool Riding=Page==EPage::Errand&&P.Errand.Stage>0&&P.Errand.Mode!=FErrand::Race;
    if(Desk&&(Riding||Rolling))
    {
        // An electric motor sings higher the faster it turns. Off the road it has to work harder.
        const auto& R=P.Errand;const double Pace=Riding&&R.Stage<3?R.Way.Size():0;X.Pace=FMath::Lerp(X.Pace,Pace,1.-FMath::Exp(-Dt*7.));Rolling=Riding&&R.Stage<3;
        const double Load=R.Boost?1.25:1.;Desk->Loop(Clips::motor,{Rolling?float((.06+.30*FMath::Min(1.,X.Pace/5.))*Load*(R.Paved?1.:1.2)):0.f,float(FMath::Clamp(R.Lean/70.,-.3,.3)),float((.62+.17*X.Pace)*(R.Boost?1.08:1.)*(R.Paved?1.:.93)),0,Rolling?.18f:.5f,Town});
    }
    if(Page==EPage::Errand)
    {
        const auto& R=P.Errand;const int Made=R.Made();
        if(R.Mode!=FErrand::Race)
        {
            if(Made>X.Made){Shoot(Any(Clips::box_0,3),.28f,Vary(),0,Town);Shoot(Clips::chime,.10f,1.1f,.12f,Town);}
            if(R.Bumps>X.Bumps)
            {
                Shoot(Clips::box_heavy,R.Hard?.46f:.34f,R.Hard?.95f:1.15f,0,Town);Shoot(Any(Clips::box_0,3),.26f,1.2f,.09f,Town);
                if(R.Hard){Shoot(Clips::rattle_1,.26f,1.1f,.02f,Town);Shoot(Clips::car_horn,.24f,Vary(),.35f,Town);}
            }
            // Somebody in the way: the bell, not the brakes.
            if(R.Stage==2&&X.Pace>2.2&&Clock>X.Cheer)for(const auto& Car:R.Cars)if(const FVector2D To=Car.At-R.At;To.Size()<2.6&&FVector2D::DotProduct(To.GetSafeNormal(),R.Way.GetSafeNormal())>.8){Shoot(Clips::bike_bell,.24f,Vary(),0,Town);X.Cheer=Clock+4.5;break;}
        }
        else if(R.Stage==2||R.Stage==3)
        {
            const double Pace=R.Way.Size();
            if(X.Stage==1){Shoot(Clips::pop_table,.42f,1,0,Town);Shoot(Clips::cheer_0,.26f,1,.1f,Town);}
            // Two and a half steps a second, faster when it goes faster. The others run too, somewhere around.
            if(R.Stage==2&&Pace>.4&&(X.Step+=Pace*Dt)>.62){X.Step=0;Foot^=1;const float Side=Foot?.08f:-.08f;Shoot(Any(R.Paved?Clips::step_road_0:Clips::step_grass_0,3),.24f,1.06f*Vary(.05f),0,Town,Side,Side);}
            if(R.Stage==2&&Clock>X.Said)
            {
                X.Said=Clock+Dice.FRandRange(.13f,.30f);int Close0=0;for(const auto& Other:R.Field)Close0+=!Other.Home&&FMath::Abs(Other.Way-R.Mine)<5.;
                if(Close0){const float Side=Dice.FRandRange(-.6f,.6f);Shoot(Clips::step_road_0+Dice.RandRange(0,2),.07f*Vary(.4f),Vary(.12f),Dice.FRandRange(.05f,.12f),Town,Side,Side,4000);}
            }
            // People stand along the road. The nearer the arch, the louder.
            if(R.Stage==2&&Clock>X.Cheer&&R.Far.Num()){const double Done=FMath::Clamp(R.Mine/FMath::Max(1.,R.Far.Last()),0.,1.);X.Cheer=Clock+FMath::Lerp(6.5,2.6,Done)*Vary(.3f);const float Side=Dice.FRandRange(-.8f,.8f);Shoot(Dice.FRand()<.6?Any(Clips::cheer_0,2):int(Clips::clap_few),float(.09+.15*Done*Done),Vary(.04f),0,Town,Side,-Side);}
            if(R.Home>0&&!X.Home){X.Home=1;Shoot(Clips::clap_many,.34f,1,0,Town);Shoot(Clips::cheer_1,.32f,1,.1f,Town);Shoot(Clips::pop_table,.30f,1.05f,.05f,Town);}
        }
        X.Made=Made;X.Bumps=R.Bumps;X.Stage=R.Stage;
    }
    else if(Page==EPage::Shift)
    {
        const auto& R=P.Rush;const bool Hot=R.Kind==Barbecue||R.Kind==Kitchen||R.Kind==Bakery,Cups=R.Kind==Cafe,Cold=R.Kind==JuiceBar;int Busy=0;
        for(int I=0;I<R.Burners.Num()&&I<8;++I)
        {
            const auto& B=R.Burners[I];const float Side=R.Burners.Num()>1?float(I)/(R.Burners.Num()-1)*.7f-.35f:0.f;Busy+=B.Slot>=0;
            if(B.Slot>=0&&(X.Slot[I]<0||B.T<X.Slots[I]))    // something goes on
            {
                X.Gold[I]=false;
                if(Hot)Shoot(Clips::hiss,.24f,1.25f*Vary(.06f),0,Town,Side,Side);else if(Cups)Shoot(Clips::froth,.17f,Vary(),0,Town,Side,Side);else if(Cold){if(Dice.FRand()<.6)Shoot(Clips::ice,.24f,Vary(),0,Town,Side,Side);else Shoot(Clips::blender,.20f,Vary(),0,Town,Side,Side);}else Shoot(Any(Clips::ui_press_0,3),.26f,Vary());
            }
            if(B.Slot>=0&&!X.Gold[I]&&!B.Hit&&B.T/FMath::Max(.1,B.Need)>=R.Window){X.Gold[I]=true;Shoot(Clips::ui_count,.17f,.92f+.04f*I,0,Town,Side,Side);} // now
            X.Slot[I]=B.Slot;X.Slots[I]=B.T;
        }
        Fry=Hot&&R.Stage==2?FMath::Min(1.f,.25f+.32f*Busy):0.f;
        for(const auto& N:R.Notes)if(N.Born>X.Note)switch(N.Kind)
        {
        case FRushNote::Serve:Shoot(Cups?Any(Clips::cup_0,2):Any(Clips::plate_0,2),.24f,Vary(),0,Town);break;
        case FRushNote::Money:Shoot(Any(Clips::coins_in_0,3),.24f,Vary(.03f));if(N.Value>=60)Shoot(Clips::till,.17f,1,.06f);break;
        case FRushNote::Golden:Shoot(Clips::bell_ready,.17f,Vary(.02f));break;
        case FRushNote::Miss:Shoot(Clips::ui_deny,.22f,1.05f);break;
        case FRushNote::Waste:if(Hot)Shoot(Clips::hiss,.40f,.72f,0,Town);else Shoot(Clips::box_1,.30f,.9f,0,Town);Shoot(Clips::ui_deny,.18f,.9f,.10f);break; // burnt
        case FRushNote::Walkout:Shoot(Clips::ui_deny,.16f,.94f);Leaves(.20f,N.Guest<2?-.4f:.4f);break;
        case FRushNote::Combo:Shoot(Clips::clap_few,.17f,1.02f,.1f,Town);break;
        default:break;
        }
        for(const auto& N:R.Notes)X.Note=FMath::Max(X.Note,N.Born);
        if(R.LastId>X.LastId&&R.Stage==2)Shoot(Clips::chime,.085f,1.1f*Vary(.06f),0,Town,-.3f,-.1f);  // the door
        X.LastId=R.LastId;
    }
    else if(Page==EPage::Festival)
    {
        const auto& R=P.Party;
        if(R.Game==GamePack)
        {
            const auto& K=R.Pack;const int Box=K.Packed+K.Big+K.Broken;
            if(K.Wrapped&&!X.Wrapped)Shoot(Clips::ui_open,.30f,1.05f,0,Town);                       // paper
            if(Box>X.Box&&!Fresh)
            {
                Shoot(Clips::box_0+Dice.RandRange(0,2),.30f,K.Box==0?1.25f:K.Box==2?.88f:1.05f,0,Town);
                if(K.Broken>X.Broken){Shoot(Clips::dishes,.34f,1.2f,.03f,Town);Shoot(Clips::ui_deny,.18f,.95f,.12f);}else Shoot(Any(Clips::tape_0,2),.30f,Vary(),.10f,Town);
            }
            if(K.Belt.Num()>X.Belt&&R.Stage==2&&!Fresh)Shoot(Clips::box_1,.10f,1.25f*Vary(.08f),0,Town,-.45f,-.45f);
            if(K.Fallen>X.Fallen){Shoot(Clips::box_heavy,.38f,Vary(),0,Town,.4f,.4f);Shoot(Clips::ui_deny,.17f,1,.12f);}
            X.Wrapped=K.Wrapped;X.Box=Box;X.Broken=K.Broken;X.Belt=K.Belt.Num();X.Fallen=K.Fallen;
        }
        else if(R.Game==GameDesk)
        {
            const auto& K=R.Desk;
            for(int I=0;I<3;++I){if(K.Hand[I]>=0&&K.Hand[I]!=X.Hand[I]&&R.Stage==2&&Clock>X.Cheer){X.Cheer=Clock+4;const float Side=(I-1)*.3f;Shoot(Clips::bell_desk,.15f,Vary(.02f),.25f,Town,Side,Side);}X.Hand[I]=K.Hand[I];} // they ring the bell, not every one of them
            if(K.Placed>X.Placed){Shoot(Clips::keys,.32f,Vary(),0,Town);Shoot(Any(Clips::coins_in_0,3),.18f,1,.45f);}
            else if(K.Lost>X.Lost)Leaves(.20f,.4f);
            if(K.Row!=X.Rows)Shoot(Clips::ui_tick,.20f,Vary(.02f));
            X.Placed=K.Placed;X.Lost=K.Lost;X.Rows=K.Row;
        }
        else if(R.Game==GameLights)
        {
            const auto& K=R.Lights;
            if(K.Paint!=X.Paint)Shoot(Clips::ui_switch,.28f,.9f,0,Town);
            if(K.Right>X.Right)Shoot(Any(Clips::cheer_0,2),.30f,Vary(.03f),.05f,Town);
            else if(K.Ask>=0&&X.Ask<0)Shoot(Clips::kids_wow,.16f,Vary(.03f),0,Town,-.2f,.2f);
            // The better the lamp, the louder the square.
            if(R.Stage==2&&Clock>X.Cheer){X.Cheer=Clock+FMath::Lerp(9.,3.4,FMath::Clamp(K.Cheer,0.,1.))*Vary(.25f);const float Side=Dice.FRandRange(-.7f,.7f);Shoot(Dice.FRand()<.5?Any(Clips::cheer_0,2):int(Clips::clap_few),float(.06+.17*FMath::Clamp(K.Cheer,0.,1.)),Vary(.04f),0,Town,Side,-Side*.5f);}
            X.Paint=K.Paint;X.Right=K.Right;X.Ask=K.Ask;
        }
        else if(R.Game==GameFire&&R.Stage==2)
        {
            // The bursts come from the shells themselves, see Rocket. Here is the clock.
            const int Left=FMath::CeilToInt(FFireGame::Midnight-R.Clock);if(Left!=X.Left&&Left>=0&&Left<10){if(Left)Shoot(Clips::ui_count,.30f,1.f+(9-Left)*.02f);else {Shoot(Clips::cheer_0,.30f,1,0,Town);Shoot(Clips::kids_wow,.20f,1,.1f,Town);}}
            X.Left=Left;if(R.Fire.Missed>X.Missed)Shoot(Clips::hiss,.14f,1.5f,0,Town);X.Missed=R.Fire.Missed;
        }
        else if(R.Game==GameSurf)
        {
            // The wave is the loop of the beach, louder the faster he goes. What he does on it: Surf, below.
            const auto& Q=R.Surf;const bool Rides=Q.Do==FSurfGame::Rise||Q.Do==FSurfGame::Ride||Q.Do==FSurfGame::Air;
            Surge=R.Stage==2?Rides?float(FMath::Clamp(.55+Q.Speed*.05,0.,1.)):.40f:.25f;
        }
        X.Stage=R.Stage;
    }
    // The card at the end: one tick for every star, when it pops up.
    const int Ended=Page==EPage::Errand?P.Errand.Stage:Page==EPage::Shift?P.Rush.Stage:Page==EPage::Festival?P.Party.Stage:0;
    if(Ended==3&&X.Ended!=3)for(int I=0,Stars=Page==EPage::Errand?P.Errand.Stars():Page==EPage::Shift?P.Rush.Stars():P.Party.Stars();I<Stars;++I)Shoot(Clips::ui_count,.26f,1.f+I*.09f,.27f+I*.22f);
    X.Ended=Ended;
}
// HarborSurf hands over every cue of the contest before it throws the spray for it.
void UIslandSound::Surf(const FSurfCue& C)
{
    const float Much=float(FMath::Clamp(C.Much,0.,1.));
    switch(C.Kind)
    {
    case FSurfCue::Near:case FSurfCue::Passed:Shoot(Clips::ui_deny,.18f,1.05f);break;
    case FSurfCue::Up:Shoot(Clips::splash_0,.32f,Vary(),0,EBus::Town);if(Much>.9f)Shoot(Clips::ui_count,.24f,1.1f);break;
    case FSurfCue::Snap:Shoot(Clips::splash_1,.18f+.26f*Much,1.12f*Vary(),0,EBus::Town);break;
    case FSurfCue::Launch:Shoot(Clips::splash_0,.26f,1.2f,0,EBus::Town);Shoot(Clips::swish,.30f,.8f,.05f,EBus::Town);break;
    case FSurfCue::Wobble:case FSurfCue::Land:Shoot(Clips::splash_1,.42f,.96f*Vary(),0,EBus::Town);if(C.Kind==FSurfCue::Land&&C.What>0)Shoot(Any(Clips::cheer_0,2),.20f,1,.15f,EBus::Town,.3f,.3f,6000);break;
    case FSurfCue::Spit:Shoot(Clips::splash_1,.44f,.78f,0,EBus::Town);Shoot(Any(Clips::cheer_0,2),.24f,1,.2f,EBus::Town,.3f,.3f,6000);break;
    case FSurfCue::Fall:Shoot(Clips::splash_1,.54f,.74f,.42f,EBus::Town);Shoot(Clips::splash_0,.30f,.9f,.72f,EBus::Town);Shoot(Any(Clips::ooh_0,2),.12f,1,.5f,EBus::Town,.3f,.3f,5000);break;
    case FSurfCue::Surface:Shoot(Any(Clips::plop_0,2),.30f,.9f,0,EBus::Town);break;
    case FSurfCue::Over:Shoot(Clips::clap_few,.18f,1,.2f,EBus::Town,.3f,.3f,6000);break;
    case FSurfCue::Cards:for(int I=0;I<3;++I)Shoot(Clips::ui_count,.24f,1.f+I*.06f,I*.16f);if(C.Much>=7)Shoot(Clips::clap_many,.22f,1,.5f,EBus::Town,.2f,.2f);break;
    default:break;
    }
}
