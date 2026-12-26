#include "IslandSurf.h"
#include "IslandFestival.h"
#include "IslandHarbour.h"
#include "IslandParty.h"
#include "IslandSim.h"
#include "IslandStorm.h"

namespace Tide
{
// ------------------------------------------------------------------ the wave
static double FoamPace(int Wave){static constexpr double P[]={5.7,6.3,6.9};return P[FMath::Clamp(Wave,0,FSurfGame::Waves-1)];}
double FSurfGame::Pace()const
{
    double P=FoamPace(Wave);
    if(Here(FSurfPart::Steep,Foam+1.5))P*=1.36;                 // here it all comes down at once
    else if(Here(FSurfPart::Tube,Along))P*=1.05;
    return P*(1+.05*FMath::Max(0.,Ahead()-8.));                 // whoever runs far ahead is caught up with
}
const FSurfPart* FSurfGame::Here(FSurfPart::EKind Kind,double At)const{for(const auto& X:Parts)if(X.Kind==Kind&&At>=X.From&&At<=X.To)return &X;return nullptr;}
const FSurfPart* FSurfGame::Next(FSurfPart::EKind Kind)const{for(const auto& X:Parts)if(X.Kind==Kind&&Along<=X.To)return &X;return nullptr;}
double FSurfGame::Eye(const FSurfPart& T)const{return .40+.10*FMath::Sin(Clock*1.7+T.Phase)*FMath::Clamp(.4+Wave*.3,0.,1.);}
int SurfPrize(int Rank){static constexpr int P[]={0,1000,600,400,200,60};return P[FMath::Clamp(Rank,1,5)];}
FString SurfIssue(const FSim& G)
{
    if(Clay::Harbour::Shut(G.S))return TEXT("台风封海");
    if(G.S.Minute<9*60)return TEXT("9:00–18:30");
    if(G.S.Minute>=18*60+30)return TEXT("9:00–18:30");
    return FString();
}
void FParty::SurfLay()
{
    // What this wave does, one after the other. Far enough apart to get ready, close enough to stay busy.
    using P=FSurfPart;auto& Q=Surf;Q.Parts.Reset();
    static const P::EKind Orders[][4]={{P::Ramp,P::Tube,P::Steep,P::Ramp},{P::Steep,P::Ramp,P::Tube,P::Ramp},{P::Tube,P::Ramp,P::Steep,P::Ramp},{P::Ramp,P::Steep,P::Tube,P::Ramp},{P::Steep,P::Tube,P::Ramp,P::Tube}};
    const int Order=Q.Wave==0?0:Q.Wave==1?Dice.RandRange(1,2):Dice.RandRange(3,4);const double Pace=FoamPace(Q.Wave);double At=2.7+FSurfGame::Calm-Q.Wave*.2;    // nothing comes while he is still finding his feet
    for(const auto Kind:Orders[Order])
    {
        const double Take=Kind==P::Ramp?1.25:Kind==P::Tube?2.5+Q.Wave*.45:1.5+Q.Wave*.25;
        P X;X.Kind=Kind;X.From=At*Pace;X.To=(At+Take)*Pace;X.Phase=Dice.FRand()*6.28;Q.Parts.Add(X);At+=Take+2.55-Q.Wave*.18+Dice.FRand()*.3;
    }
}
void FParty::SurfSetup()
{
    auto& Q=Surf;Q=FSurfGame();Length=140;                        // ends by itself long before
    static const TCHAR* Names_[]={TEXT("蓝礁阿海"),TEXT("体院小唐"),TEXT("东澜陈姐"),TEXT("冲浪新手")};static constexpr int Faces[]={55,12,29,70};static constexpr double Did[]={24.4,21.0,17.6,7.2};
    for(int I=0;I<4;++I)Q.Rivals.Add({Names_[I],Faces[I],FMath::RoundToDouble((Did[I]+Dice.FRandRange(-.5f,.5f))*10)/10});
    SurfLay();
}
// ------------------------------------------------------------------ what he gets for it
double FParty::SurfWorth(int Kind,double Points)
{
    // The same thing again is worth less, a long chain without a fall more, and close to the foam everything is.
    auto& Q=Surf;const double Fresh=FMath::Max(.34,FMath::Pow(.84,Q.Count[Kind])),Near=1+.5*FMath::Clamp((4.6-Q.Ahead())/3.,0.,1.),Chain=1+.05*FMath::Min(Combo,8);
    ++Q.Count[Kind];++Q.Stunts;const double Got=Points*Fresh*Near*Chain;Q.Gain+=Got;Q.Worth[Kind]+=Got;Right(FMath::RoundToInt32(Got));return Got;
}
void FParty::SurfSpill(ESpill Why)
{
    auto& Q=Surf;static const TCHAR* Words[]={TEXT(""),TEXT("过早"),TEXT("被浪拍中"),TEXT("被浪追上"),TEXT("没转完"),TEXT("转过头")};
    Q.Spill=Why;++Q.Falls;Q.Gain*=.86;Slip();Shake=1;Q.Go(FSurfGame::Under);Q.Above=Q.Climb=Q.Twist=Q.Graze=0;Q.Boost=false;
    Q.Say(FSurfCue::Fall,1,int(Why));Note(FPartyNote::Bad,Words[int(Why)],FVector2D(Q.Along,Q.High));
}
void FParty::SurfOver()
{
    // The judges: one likes everybody, one counts exactly, one always gives less.
    auto& Q=Surf;FSurfCard C;const double Raw=Q.Raw();const bool Did=Q.Gain>.5;
    if(Did)
    {
        C.Give[0]=FMath::RoundToDouble((Raw*.96+.75+Dice.FRandRange(-.2f,.25f))*2)/2;C.Give[1]=FMath::RoundToDouble((Raw+Dice.FRandRange(-.12f,.12f))*10)/10;C.Give[2]=FMath::RoundToDouble((Raw*.92-.55+Dice.FRandRange(-.2f,.1f))*2)/2;
        C.Give[2]=FMath::Min(C.Give[2],C.Give[1]-.3);
    }
    for(double& X:C.Give)X=FMath::Clamp(X,0.,10.);
    Q.Cards.Add(C);Q.Go(FSurfGame::Out);Q.Say(FSurfCue::Over,Raw,Q.Wave);
}
// ------------------------------------------------------------------ one step
void FParty::SurfTick(double Dt)
{
    auto& Q=Surf;Q.Cues.Reset();const int Steps=FMath::Clamp(FMath::CeilToInt32(Dt*60-.01),1,12);
    for(int I=0;I<Steps&&Stage==2;++I){SurfStep(Dt/Steps);Q.Hand.Press=false;}
}
void FParty::SurfStep(double Dt)
{
    using G=FSurfGame;auto& Q=Surf;const FSurfHand H=Q.Hand;Q.Since+=Dt;Q.Clock+=Dt;
    const bool Resting=Q.Do==G::Ride&&Q.Settled<G::Calm+G::Handing*.6;if(Q.Do!=G::Out&&!Resting&&(Q.Do!=G::Wait||Q.Again))Q.Left-=Dt;
    const double Pace=Q.Pace();if(Q.Do!=G::Wait&&Q.Do!=G::Out)Q.Foam+=Pace*Dt;
    for(auto& X:Q.Parts)if(!X.Told&&(Q.Do==G::Ride||Q.Do==G::Air||Q.Do==G::Rise)&&X.To>Q.Along&&X.From-Q.Along<FMath::Max(5.,Q.Speed)*2.1){X.Told=true;Q.Say(FSurfCue::Told,X.From-Q.Along,int(X.Kind));}
    switch(Q.Do)
    {
    case G::Wait:
        Q.Due-=Dt;
        if(H.Press&&Q.Clock>=Q.Deaf)
        {
            const double Off=FMath::Abs(Q.Due);
            if(Q.Due>G::Early){Q.Deaf=Q.Clock+.25;Q.Say(FSurfCue::Near);Note(FPartyNote::Say,TEXT("等等"),FVector2D(Q.Along,Q.High));}
            else if(Q.Due>G::Fine){Q.High=.9;SurfSpill(ESpill::Nose);}
            else
            {
                Q.Neat=Off<=G::Perfect;Q.Speed=(Q.Neat?8.8:7.0)+Q.Wave*.4;Q.High=.92;Q.Angle=-.8;Q.Foam=Q.Along-3.4;Q.Primed=true;Q.Graze=Q.Settled=Q.Took=0;Q.Go(G::Rise);
                Q.Gain+=Q.Neat?7:3;if(Q.Neat)Right(7);Q.Say(FSurfCue::Up,Q.Neat?1:.5);Note(Q.Neat?FPartyNote::Great:FPartyNote::Good,Q.Neat?TEXT("完美！"):TEXT("起乘"),FVector2D(Q.Along,Q.High));
            }
        }
        else if(Q.Due<-G::Fine)
        {
            ++Q.Missed;Slip();Q.Say(FSurfCue::Passed);Note(FPartyNote::Bad,TEXT("错过"),FVector2D(Q.Along,Q.High));Q.Again=true;Q.Since=0;Q.Due=3.1;
            if(Q.Left<5)SurfOver();
        }
        break;
    case G::Rise:
    {
        // Down the face while he gets on his feet.
        const double T=FMath::Clamp(Q.Since/G::Stand,0.,1.);Q.High=FMath::Lerp(.92,.38,FMath::SmoothStep(0.,1.,T));Q.Angle=FMath::Lerp(-.8,0.,T);Q.Along+=Q.Speed*FMath::Lerp(.55,1.,T)*Dt;Q.Foam=FMath::Min(Q.Foam,Q.Along-3.3);
        if(T>=1)Q.Go(G::Ride);
        break;
    }
    case G::Ride:
    {
        const double Goal=H.Pointed?H.High:H.Steer>0?1.5:H.Steer<0?.07:Q.High,Hand=FMath::Clamp((Goal-Q.High)*Q.Arc()/1.15,-1.,1.)*(H.Pointed?1.06:.97);   // a key asks for the lip or for the trough, so both hands ride alike
        // Just got up: two seconds of steady glide in the middle of the face, whatever the hand does. Then it takes over bit by bit.
        Q.Settled+=Dt;if(H.Pointed||H.Steer!=0||Q.Took>0)Q.Took+=Dt;const double Own=Q.Own(),Want=FMath::Lerp(FMath::Clamp((.42-Q.High)*Q.Arc()/1.15,-.30,.30),Hand,Own);
        const double Rate=FMath::Lerp(1.1,3.5+.27*Q.Speed,Own);Q.Angle+=FMath::Clamp(Want-Q.Angle,-Rate*Dt,Rate*Dt);if(Q.Angle>.38&&Q.High>.5)Q.Peak=Q.Clock;
        const double S=FMath::Sin(Q.Angle),C=.3+.7*FMath::Cos(Q.Angle);          // curves cost less way than they should, or nobody would dare to turn
        // Down is speed, up spends it, a little less than down gave: whoever works the wave is faster than whoever stands on it.
        Q.Speed-=(S>0?5.3:7.3)*S*Dt;if(const double Safe=FMath::Lerp(3.3,.9,FMath::SmoothStep(G::Calm,G::Calm+G::Handing*1.5,Q.Settled));Q.Ahead()<Safe&&Q.Settled<G::Calm+G::Handing*1.5)Q.Foam=Q.Along-Safe;   // so long the foam waits
        const double Trim=FoamPace(Q.Wave)+2.2+.8*(1-Own)-.5*FMath::Max(0.,Q.Ahead()-2.);Q.Speed+=(Trim-Q.Speed)*(Q.Speed<Trim?1.05:.27)*Dt;
        if(Q.High<.06)Q.Speed-=2.3*Dt;Q.Speed=FMath::Clamp(Q.Speed,2.5,13.);
        Q.High+=Q.Speed*S*Dt/Q.Arc();Q.Along+=Q.Speed*C*Dt;
        if(Q.High<=0){Q.High=0;if(Q.Angle<0)Q.Angle=FMath::Min(0.,Q.Angle+Rate*2*Dt);}
        if(Q.High<.42)Q.Primed=true;
        // Under the lip: the best line wanders, too high hits the head, too low is outside in the open.
        bool Inside=false;
        for(auto& X:Q.Parts)if(X.Kind==FSurfPart::Tube)
        {
            if(Q.Along>=X.From&&Q.Along<=X.To)
            {
                Inside=true;if(X.In==0)Q.Say(FSurfCue::Cover,X.To-Q.Along);X.In+=Dt;const double Off=Q.High-Q.Eye(X);
                if(Off>G::Room){Q.Graze+=Dt;Q.High=FMath::Min(Q.High,Q.Eye(X)+G::Room+.13);if(Q.Graze>.36){SurfSpill(ESpill::Lip);return;}}
                else{Q.Graze=FMath::Max(0.,Q.Graze-Dt*2);if(Off>-G::Room){X.Rode+=Dt;const double Got=Dt*9.5*FMath::Max(.5,FMath::Pow(.8,Q.Count[G::Tubes]))*(1+.5*FMath::Clamp((4.2-Q.Ahead())/2.6,0.,1.));Q.Gain+=Got;Q.Worth[G::Tubes]+=Got;}}
            }
            else if(Q.Along>X.To&&X.In>0)
            {
                // Out again, and the wave blows him clear.
                const double Rode=X.Rode,All=Rode/FMath::Max(.01,X.In);X.In=0;X.Rode=0;Q.Graze=0;Q.Deepest=FMath::Max(Q.Deepest,Rode);
                if(Rode>.6){const bool Whole=All>.86;Q.Speed+=1.8;Q.Primed=true;SurfWorth(G::Tubes,Whole?11:5);Q.Say(FSurfCue::Spit,Rode);Note(Whole?FPartyNote::Great:FPartyNote::Good,Whole?FString::Printf(TEXT("浪管 %.1fs！"),Rode):FString::Printf(TEXT("浪管 %.1fs"),Rode),FVector2D(Q.Along,Q.High),int(Rode*10));}
            }
        }
        if(!Inside)
        {
            Q.Graze=FMath::Max(0.,Q.Graze-Dt*2);if(Q.Ahead()<3.2&&Q.High>.12&&Own>.5){Q.Gain+=Dt*1.7;Q.Worth[G::TrickCount]+=Dt*1.7;}     // standing right in front of the foam
            // A turn right under the lip throws water.
            if(Q.Primed&&Q.Angle<-.2&&Q.Clock-Q.Peak<.55&&Q.High>.62)
            {
                Q.Primed=false;const double Power=FMath::Clamp((Q.Speed-4.6)/5.,0.,1.)*(.55+.45*FMath::Clamp((Q.High-.62)/.3,0.,1.));
                if(Power>.18){SurfWorth(G::Turns,3.5+7.5*Power);Q.Say(FSurfCue::Snap,Power);if(Power>.55)Note(FPartyNote::Good,Power>.8?TEXT("大浪花"):TEXT("漂亮"),FVector2D(Q.Along,Q.High));}
            }
            if(Q.High>=1)
            {
                const double Up=Q.Speed*S;const bool Slope=Q.Here(FSurfPart::Ramp,Q.Along)!=nullptr;
                if(Up>Q.Lift()&&(!H.Pointed||H.High>1.))
                {
                    Q.Boost=Slope;Q.Climb=FMath::Min(Up*.80*(Slope?1.32:1.),8.4);Q.Above=Q.Top=Q.Turn=Q.Twist=0;Q.High=1;Q.Go(G::Air);Q.Say(FSurfCue::Launch,Q.Climb,int(Slope));
                }
                else{Q.High=1;Q.Angle=FMath::Min(Q.Angle,0.);Q.Speed-=2.6*Dt;}                        // hangs on the lip and slides back
            }
        }
        if(Q.Do==G::Ride&&Q.Ahead()<.55){SurfSpill(ESpill::Foam);return;}
        if(Q.Do==G::Ride&&Q.Left<=0&&!Inside)SurfOver();
        break;
    }
    case G::Air:
    {
        Q.Climb-=7.4*Dt;Q.Above+=Q.Climb*Dt;Q.Top=FMath::Max(Q.Top,Q.Above);Q.Along+=Q.Speed*.86*Dt;
        // Holds and turns. Lets go shortly before it is round: he swings on by himself.
        const double Full=FMath::CeilToDouble((Q.Turn-1)/360)*360,Rest=Full-Q.Turn;
        if(H.Hold)Q.Twist=FMath::Min(Q.Twist+2900*Dt,480.);
        else if(Q.Turn>1&&Rest<82)Q.Twist=FMath::Max(Rest*7.5,Rest>1?40.:0.);
        else Q.Twist*=FMath::Exp(-7*Dt);
        Q.Turn+=Q.Twist*Dt;if(!H.Hold&&Rest<82&&Q.Turn>Full)Q.Turn=Full;
        if(Q.Above<=0&&Q.Climb<0)
        {
            const double Round=FMath::RoundToDouble(Q.Turn/360),Off=Q.Turn-Round*360;const int Turns=int(Round);
            if(FMath::Abs(Off)>86){SurfSpill(Off<0?ESpill::Short:ESpill::Far);return;}
            const bool Crooked=FMath::Abs(Off)>40;Q.Best=FMath::Max(Q.Best,Q.Top);Q.Spins=FMath::Max(Q.Spins,Turns);
            Q.High=.95;Q.Angle=-.85;Q.Speed=FMath::Max(5.2,Q.Speed*(Crooked?.72:.98));Q.Above=Q.Climb=Q.Twist=0;Q.Primed=false;Q.Go(G::Ride);
            const double Got=SurfWorth(G::Jumps,(4.5+Q.Top*3.4+Turns*13+(Q.Boost?3:0))*(Crooked?.45:1.));
            Q.Say(Crooked?FSurfCue::Wobble:FSurfCue::Land,Got,Turns);
            Note(Crooked?FPartyNote::Say:Turns?FPartyNote::Great:FPartyNote::Good,Crooked?FString(TEXT("落水不稳")):Turns==0?FString(Q.Boost?TEXT("腾空"):TEXT("起飞")):Turns==1?FString(TEXT("360")):Turns==2?FString(TEXT("720！")):FString::Printf(TEXT("转了 %d 圈？！"),Turns),FVector2D(Q.Along,1.1));
            if(Q.Ahead()<.6)SurfSpill(ESpill::Foam);
        }
        break;
    }
    case G::Under:
        // Washed about for a moment. The next one of the set is already there.
        Q.Along+=(Q.Foam-1.2-Q.Along)*FMath::Min(1.,Dt*2.5);Q.High+=(.25-Q.High)*FMath::Min(1.,Dt*3);
        if(Q.Since>=2.1)
        {
            Q.Say(FSurfCue::Surface);
            if(Q.Left<5.5)SurfOver();else{Q.Again=true;Q.Due=1.95;Q.Along=Q.Foam+4;Q.High=.9;Q.Go(G::Wait);Q.Say(FSurfCue::Set,1);}
        }
        break;
    case G::Out:
        if(Q.Since-Dt<.7&&Q.Since>=.7)Q.Say(FSurfCue::Cards,Q.Cards.Last().Mean(),Q.Wave);
        if(Q.Since<(Q.Wave+1<G::Waves?1.7:3.4))break;
        if(++Q.Wave>=G::Waves){Q.Wave=G::Waves-1;Stage=3;break;}
        Q.Due=3.5;Q.Left=G::Long;Q.Along=0;Q.Foam=-4;Q.High=.9;Q.Angle=Q.Speed=Q.Gain=Q.Above=0;Q.Again=false;Q.Primed=true;Q.Spill=ESpill::None;for(int& N:Q.Count)N=0;for(double& X:Q.Worth)X=0;
        SurfLay();Q.Go(G::Wait);Q.Say(FSurfCue::Set);
        break;
    }
}
// ------------------------------------------------------------------ somebody who plays by himself
FSurfHand FSurfer::Play(const FSurfGame& Q,double Dt)
{
    using G=FSurfGame;FSurfHand H;Clock+=Dt;if(Idle)return H;
    const bool Was=Down;Down=false;H.Pointed=true;
    if(Q.Do==G::Wait)
    {
        if(!Chosen||Q.Due>1.5){Chosen=true;Offset=(Dice.FRand()+Dice.FRand()-1)*.32*Slow;}
        Down=Q.Due<=Offset&&Q.Due>-G::Fine;Aim=Goal=Next=.35;Look=0;Flying=false;H.High=Aim;H.Press=Down&&!Was;return H;
    }
    Chosen=false;
    if(Q.Do==G::Air)
    {
        // As many turns as fit into this jump, and a hand that is never quite exact.
        if(!Flying){Flying=true;Held=0;const double Up=2*Q.Climb/7.4,Spare=.09+.22*Slow;const int Turns=Up-Spare>1.62?2:Up-Spare>.80?1:0;Wish=Turns?.05+.17*Slow+Turns*.75-.11+(Dice.FRand()+Dice.FRand()-1)*.27*Slow:0;}
        Held+=Dt;const double Begin=.05+.17*Slow;Down=Wish>0&&Held>Begin&&Held<Wish+.02;H.Hold=Down;H.High=Aim=Goal=Next=.2;return H;
    }
    Flying=false;
    if((Look-=Dt)<=0)
    {
        // Looks up, decides, and the hand follows.
        // What he saw one look ago is what the hand does now.
        Look=(.12+.13*Dice.FRand())*Slow;Goal=Next;const double Slip_=(Dice.FRand()+Dice.FRand()-1)*.24*Slow;
        const auto* Tube=Q.Next(FSurfPart::Tube);const auto* Ramp=Q.Next(FSurfPart::Ramp);const double V=FMath::Max(3.,Q.Speed);
        const double ToTube=Tube?(Tube->From-Q.Along)/V:99,ToRamp=Ramp?(Ramp->From-Q.Along)/V:99;
        if(ToTube<.75+Look)Next=Q.Eye(*Tube)+Slip_*.8-.02;
        else if(ToRamp<1.45)
        {
            // Down for speed, then up so that the lip comes exactly on the slope.
            const double Rise=(1-Q.High)*Q.Arc()/(V*.80)+.12,Mid=ToRamp+(Ramp->To-Ramp->From)*.5/V-Look;Next=Mid<Rise+Slip_*1.8?1.4:.04;
        }
        else if(Q.Ahead()<2.6)Next=Q.High>.45?.12:Q.High<.2?.62:Next;            // the foam is close: short pumps for speed
        else
        {
            if(Side==0&&Q.High<.20+.04*Slow)Side=1;else if(Side==1&&(Q.High>.86-.05*Slow||Q.Speed<4.6))Side=0;
            const bool Flies=Slow<1.3&&Q.Speed>8.4&&ToTube>2.8&&Q.Ahead()>3;Next=Side?(Flies?1.35:.95+Slip_*.4):.06+Slip_*.3;
        }
    }
    Aim+=(Goal-Aim)*FMath::Min(1.,Dt*15./Slow);H.High=Aim;
    return H;
}
}
