#include "IslandAngling.h"
#include "IslandSim.h"

namespace Tide
{
namespace
{
double RodWrap(double A){return FMath::UnwindRadians(A);}
double RodEase(double Rate,double Dt){return 1.-FMath::Exp(-Rate*Dt);} // share of the way in this step
FVector2D RodCurve(const FVector2D& A,const FVector2D& B,const FVector2D& C,double T){return FMath::Lerp(FMath::Lerp(A,B,T),FMath::Lerp(B,C,T),T);}
double RodAngle(const FVector2D& D){return FMath::Atan2(D.Y,D.X);}
FVector2D RodUnit(const FVector2D& D,const FVector2D& Or){const double L=D.Size();return L>1e-6?D/L:Or;}

// How each kind of fight is built: a rest in which line is won, then something that wants line.
struct FFishTemper {double RestLeast,RestMost,RestPull,RunLeast,RunMost,RunPull,Turn,Deep,Reel;};
const FFishTemper& TemperOf(EFight Fight)
{
    static const FFishTemper All[]={
        {1.5,2.3,.20, 1.2,1.8,.76,  .55,.35,1.},     // Steady: long even pulls
        {.75,1.2,.15, .60,.95,1.00,1.75,.22,1.},     // Darting: left, right, left
        {1.6,2.4,.10, 1.8,2.6,.86,  .25,1.0,1.},     // Diving: straight down for a long time, then nothing
        {.90,1.4,.20, 2.0,3.1,.64,  .30,.62,.92},    // Bulldog: shakes its head all the way
        {1.1,1.7,.17, .80,1.2,.76,  .80,.12,1.},     // Jumper
        {2.0,2.9,.33, 1.4,2.1,.72,  .10,.85,.80}};   // DeadWeight: heavy, now and then flat on the bottom
    return All[int(Fight)];
}
}

void FAngling::Survey(const FTILand& L,double Out)
{
    Straight=Out;for(int I=0;I<Rays;++I)
    {
        const double A=Out+Fan*(2.*I/(Rays-1)-1.);const double From=WaterEdge(L,Stand,A,.15,2.4,false,.22);Begins[I]=float(From);Stops[I]=From<0?0:float(WaterEdge(L,Stand,A,From+.05,4.8,true,.20));
    }
    // The best way out has room on both sides and is not too far from straight ahead.
    double Best=-1e9;for(int I=8;I<Rays-8;++I){const double Off=Fan*(2.*I/(Rays-1)-1.),Score=Open(Out+Off)-.35*FMath::Abs(Off);if(Begins[I]>=0&&Begins[I]<1.9&&Score>Best){Best=Score;Sea=Out+Off;}}
    if(Best<-1e8)Sea=Out;
    auto Good=[&](double Off){const double E=Edge(Sea+Off);return E>=0&&E<1.9&&End(Sea+Off)-E>.7;};
    Port=Starboard=0;while(Starboard<1.15&&Good(Starboard+.05))Starboard+=.05;while(Port>-1.15&&Good(Port-.05))Port-=.05;
    Aim=Sea;
}
static double RayAt(double Angle,double Straight,int& I)
{
    const double Q=(FMath::Clamp(RodWrap(Angle-Straight)/FAngling::Fan,-1.,1.)+1)*.5*(FAngling::Rays-1);I=FMath::Min(int(Q),FAngling::Rays-2);return Q-I;
}
double FAngling::Edge(double Angle)const{int I;const double T=RayAt(Angle,Straight,I);if(Begins[I]<0||Begins[I+1]<0)return FMath::Max(Begins[I],Begins[I+1])<0?-1.:T<.5&&Begins[I]>=0?Begins[I]:T>=.5&&Begins[I+1]>=0?Begins[I+1]:-1.;return FMath::Lerp(Begins[I],Begins[I+1],float(T));}
double FAngling::End(double Angle)const{int I;const double T=RayAt(Angle,Straight,I);return T<.02?Stops[I]:T>.98?Stops[I+1]:FMath::Min(Stops[I],Stops[I+1]);}
double FAngling::Open(double Angle)const{double Sum=0;for(int K=-4;K<=4;++K){const double A=Angle+K*.09,E=Edge(A);Sum+=E<0?0:FMath::Clamp(End(A)-E,0.,2.8);}return Sum/9;}
FVector2D FAngling::Reach(double Much)const
{
    const double From=Edge(Aim),Most=FMath::Max(.5,FMath::Min(Longest(),End(Aim)-.14)),Least=FMath::Min(Most,FMath::Max(.7,From+.16));
    return Along(Aim,FMath::Lerp(Least,Most,FMath::Clamp(Much,0.,1.)));
}
FVector2D FAngling::Place()const
{
    if(Stage!=EAngle::Walk)return Stand;
    const double Long=FMath::Max(.12,(Stand-Start).Size()/2.5);
    return FMath::Lerp(Start,Stand,FMath::Clamp(Since/Long,0.,1.));
}
void FAngling::Bring(FHooked Hooked)
{
    Fish=Hooked;Shades.Reset();Under=false;Dip=DipSpeed=0;Gone=0;Snag=0;Float=Target;
    const bool Rubbish=IsRubbish(Fish.Species);
    Window=.64+.07*Rod+.25*Room-(Rubbish?-.5:.03*FishInfo(Fish.Species).Rarity)+(Novice?.4:0.);
    const int Roll=Dice.RandRange(0,99);Nudges=Roll<20?0:Roll<60?1:Roll<90?2:3;if(Novice)Nudges=1;
    if(Rubbish)Snag=1.7+Dice.FRand()*1.8;
    else
    {
        // The one that matters comes in from the open side, on a bend.
        FShade S;S.Real=true;S.Do=FShade::Come;S.Species=Fish.Species;S.Size=50+Fish.Length*.108;
        const double From=Sea+(Dice.FRand()-.5)*2.6,Away=.95+Dice.FRand()*.45;
        S.From=Float+FVector2D(FMath::Cos(From),FMath::Sin(From))*Away;
        for(int I=0;I<8&&Coast(Island,S.From)>-.3;++I)S.From+=Seaward(Island,S.From)*.12;
        const FVector2D Way=(S.From-Float).GetSafeNormal();
        S.To=Float+Way*(.10+S.Size*.0011);S.Knee=(S.From+S.To)*.5+FVector2D(-Way.Y,Way.X)*(Dice.FRand()-.5)*.9;
        S.At=S.From;S.Long=(Water&FromSchool?.75:1.05)+Dice.FRand()*1.05;S.Way=RodAngle(S.Knee-S.From);
        Shades.Add(S);
    }
    // Others only swim by.
    const int Company=Water&FromSchool?5:Water&FromDeep?1:Dice.RandRange(0,2);
    for(int I=0;I<Company;++I)
    {
        FShade S;S.Do=FShade::Pass;S.Species=Water&FromSchool?(Rubbish?1:Fish.Species):Dice.RandRange(0,1);
        S.Orbit=Dice.FRand()*6.28;S.Radius=.45+Dice.FRand()*.5;S.Pace=(Dice.FRand()<.5?-1:1)*(.26+Dice.FRand()*.16);
        S.Size=Water&FromSchool&&!Rubbish?50+Fish.Length*.108*(.7+Dice.FRand()*.4):50+Dice.FRand()*26;
        S.At=Float+FVector2D(FMath::Cos(S.Orbit),FMath::Sin(S.Orbit))*S.Radius;Shades.Add(S);
    }
}
void FAngling::Scatter()
{
    for(auto& S:Shades)if(S.Do!=FShade::Flee)
    {
        S.Do=FShade::Flee;S.Since=0;S.From=S.At;
        const FVector2D Out=(RodUnit(S.At-Float,FVector2D(1,0))+FVector2D(FMath::Cos(Sea),FMath::Sin(Sea))*.9).GetSafeNormal();
        S.To=S.At+Out*(1.1+Dice.FRand()*.5);S.Long=.75;
    }
}
void FAngling::Lose(EMiss Why)
{
    Miss=Why;MissAt=Clock;Ended=true;Armed=false;Under=false;Scatter();
    Say(FAngleNote::Miss,Why==EMiss::Snapped||Why==EMiss::Slack?FishAt:Float,double(int(Why)));
    Go(EAngle::Ready);
}
void FAngling::Watch(double Dt,const FAngleHand& Hand)
{
    // The float hangs on a spring.
    const double Goal=Under?24.:0.;
    DipSpeed+=((Goal-Dip)*(Under?260.:150.)-DipSpeed*(Under?26.:9.))*Dt;Dip+=DipSpeed*Dt;
    bool Close=false;
    for(auto& S:Shades)
    {
        S.Since+=Dt;const double T=FMath::Clamp(S.Since/FMath::Max(.05,S.Long),0.,1.);const FVector2D Was=S.At;double Speed=0;
        S.Seen=FMath::Clamp(S.Seen+(S.Do==FShade::Flee?-Dt*1.7:Dt*1.8),0.,1.);
        switch(S.Do)
        {
        case FShade::Pass:
            S.Orbit+=S.Pace*Dt/FMath::Max(.3,S.Radius)*1.1;S.At=Float+FVector2D(FMath::Cos(S.Orbit),FMath::Sin(S.Orbit)*.8)*(S.Radius+.10*FMath::Sin(S.Orbit*2.3+S.Size));
            if(Coast(Island,S.At)>-.22)S.At+=Seaward(Island,S.At)*FMath::Min(.5,Coast(Island,S.At)+.22);
            S.Way+=RodWrap(RodAngle(S.At-Was)-S.Way)*RodEase(7,Dt);Speed=1;break;
        case FShade::Come:
        {
            const double E=FMath::InterpEaseOut(0.,1.,T,1.7f);S.At=RodCurve(S.From,S.Knee,S.To,E);
            const FVector2D Way=RodCurve(S.From,S.Knee,S.To,FMath::Min(1.,E+.03))-S.At;
            S.Way+=RodWrap(RodAngle(T<.96?Way:Float-S.At)-S.Way)*RodEase(9,Dt);Speed=2.2*(1.-T)+.4;
            if(T>=1.){S.Do=FShade::Look;S.Since=0;S.Long=.34+Dice.FRand()*.45;}
            break;
        }
        case FShade::Look:
            Close=true;S.At=S.To+FVector2D(-FMath::Sin(S.Way),FMath::Cos(S.Way))*.012*FMath::Sin(Clock*4.);S.Way+=RodWrap(RodAngle(Float-S.At)-S.Way)*RodEase(8,Dt);Speed=.5;
            if(T>=1.){S.Since=0;S.From=S.To;if(Nudges-->0){S.Do=FShade::Nudge;S.Long=.56+Dice.FRand()*.22;}else {S.Do=FShade::Bite;S.Long=.16;}}
            break;
        case FShade::Nudge:
        {
            Close=true;const double Before=(S.Since-Dt)/S.Long,In=FMath::Sin(PI*FMath::Clamp(T*1.35,0.,1.));
            S.At=FMath::Lerp(S.To,Float,In*.72);Speed=1.4;
            if(Before<.36&&T>=.36){DipSpeed+=62;Say(FAngleNote::Nudge,Float);}
            if(T>=1.){S.Do=FShade::Look;S.Since=0;S.Long=.16+Dice.FRand()*.34;}
            break;
        }
        case FShade::Bite:
            Close=true;S.At=FMath::Lerp(S.From,Float,FMath::Min(1.,T*1.4));Speed=2;
            if(T>=1.&&!Under&&Gone<=0){Under=true;Gone=0;Say(FAngleNote::Bite,Float);}
            break;
        case FShade::Flee:S.At=FMath::Lerp(S.From,S.To,FMath::InterpEaseOut(0.,1.,T,1.6f));S.Way+=RodWrap(RodAngle(S.To-S.From)-S.Way)*RodEase(14,Dt);Speed=3;break;
        }
        S.Swim+=Dt*(3.+Speed*5.);
    }
    if(Snag>0&&!Under){Snag-=Dt;if(Snag<=0){Under=true;Gone=0;Say(FAngleNote::Bite,Float);}}
    if(Under)
    {
        Gone+=Dt;
        if(Hand.Press&&Armed)
        {
            Quick=Gone<.42;Struck=true;Armed=true;
            const FVector2D D=Float-Stand;Far=D.Size();Side=RodWrap(RodAngle(D)-Aim);FishAt=Float;FishWay=RodAngle(D);FishSwim=0;
            SideSpeed=High=HighSpeed=Strain=Slack=Effort=WorstStrain=WorstSlack=Dug=0;Deep=.45;Tension=.46;Tired=Quick?.1:0;Dashes=Leaps=0;
            Running=Stuck=Leaping=Airborne=false;Under=false;Dip=0;
            const auto& F=FishInfo(Fish.Species);const bool Thin=Fish.Species==8||Fish.Species==11; // a belt of 1.4 metres is no tuna
            const double Big=FMath::Pow(Fish.Length*(Thin?.0006:.001),.6);
            Strong=(.78+.40*Big+.03*FMath::Min(4,F.Rarity))/(1.+.07*Rod+Room)*(Novice?.84:1.);
            Stamina=8.2+14.*FMath::Pow(Big,1.45)+(IsRubbish(Fish.Species)?0.:1.9*F.Rarity);
            if(IsRubbish(Fish.Species)){Strong=.62;Stamina=.5;}
            if(Fish.Species==BigOne)Stamina*=1.25;
            for(auto& S:Shades)if(S.Real)S.Do=FShade::Flee; // it is on the hook now, the others are off
            Shades.RemoveAll([](const FShade& S){return S.Real;});Scatter();
            Say(FAngleNote::Strike,Float,Quick);Go(EAngle::Fight);NextPhase(true);return;
        }
        if(Gone>Window){Lose(EMiss::Late);return;}
    }
    else if(Hand.Press&&Armed&&Since>.12){Lose(Close?EMiss::Early:EMiss::Recalled);return;}
}
void FAngling::NextPhase(bool First)
{
    const auto& F=FishInfo(Fish.Species);const auto& Q=TemperOf(F.Fight);
    auto Some=[&](double A,double B){return FMath::Lerp(A,B,double(Dice.FRand()));};
    Stuck=false;
    if(IsRubbish(Fish.Species))
    {
        // Something that does not swim. Once in a while it catches on the bottom.
        const bool Catches=!Stuck&&Leaps==0&&Dice.FRand()<.45&&!First;if(Catches)++Leaps;
        Running=Stuck=Catches;Left=Whole=Catches?.8:1.6;Pull=Catches?.62:.34;Turn=0;Depth=.75;return;
    }
    if(Leaping) // it has come up fast, now it leaves the water
    {
        Leaping=false;Airborne=true;++Leaps;HighSpeed=250+40*Dice.FRand()+Fish.Length*.05;Running=true;Left=Whole=2.;Say(FAngleNote::Leap,FishAt,Fish.Length);return;
    }
    if(Running&&F.Fight==EFight::Jumper&&Tired<.95&&Dice.FRand()<.78)
    {
        Leaping=true;Left=Whole=.44;Pull=.45;Depth=0;return; // the shadow shoots up: let go
    }
    Running=!Running;
    if(Tired>=1.){Running=false;Left=Whole=1.4;Pull=.10;Turn*=.3;Depth=.12;return;}
    if(Running)
    {
        Left=Whole=Some(Q.RunLeast,Q.RunMost)*(First?.75:1.);Pull=Q.RunPull*Some(.92,1.08);Depth=Q.Deep;
        const double Hand0=Side>.35?-1.:Side<-.35?1.:F.Fight==EFight::Darting&&Turn!=0?-FMath::Sign(Turn):Dice.FRand()<.5?-1.:1.;
        Turn=Hand0*Q.Turn*Some(.8,1.15);Stuck=F.Fight==EFight::DeadWeight;
        Say(FAngleNote::Run,FishAt,Pull);
    }
    else {Left=Whole=Some(Q.RestLeast,Q.RestMost);Pull=Q.RestPull;Turn*=F.Fight==EFight::Darting?.15:.3;Depth=Q.Deep*(F.Fight==EFight::DeadWeight?.9:.45);}
}
void FAngling::Struggle(double Dt,const FAngleHand& Hand)
{
    const auto& F=FishInfo(Fish.Species);const auto& Q=TemperOf(F.Fight);const bool Rubbish=IsRubbish(Fish.Species);
    Reeling=Hand.Hold;Lean+=(FMath::Clamp(Hand.Lean,-1.,1.)-Lean)*RodEase(11,Dt);
    if(!Airborne){Left-=Dt;if(Left<=0)NextPhase();}
    // What it wants to do right now
    double Want=Pull*(1.-.62*FMath::Min(1.,Tired));
    if(F.Fight==EFight::Bulldog&&Running)Want+=.20*FMath::Sin(Clock*19.)+.08*FMath::Sin(Clock*31.);
    if(F.Fight==EFight::Diving&&Running)Want*=.72+.42*FMath::Min(1.,(1.-Left/Whole)*1.6); // gets heavier the deeper it goes
    Effort+=(Want-Effort)*RodEase(Running?10.:6.,Dt);
    const double Heft=Force();
    // The line answers with a little delay, so there is time to react and time to be too late.
    Dug=Running&&Reeling?Dug+Dt:FMath::Max(0.,Dug-Dt*2.5);
    double Goal=Reeling?.50+.85*Heft+.32*Dug:-.12+.72*Heft;
    if(Airborne)Goal=Reeling?1.5:.24;else if(Leaping)Goal=Reeling?.95:.30;
    if(!Reeling&&Far>=Longest()+1.)Goal+=.4; // the spool is empty
    Tension=Goal+(Tension-Goal)*FMath::Exp(-Dt/(Goal>Tension?(Airborne?.30:.42):.34));Tension=FMath::Clamp(Tension,0.,1.4);
    if(Tension>1.)Strain+=Dt*(1.+2.2*(Tension-1.));else Strain=FMath::Max(0.,Strain-Dt*1.1);
    if(Tension<.07&&!Airborne&&Since>.9)Slack+=Dt;else Slack=FMath::Max(0.,Slack-Dt*2.);
    WorstStrain=FMath::Max(WorstStrain,Strain);WorstSlack=FMath::Max(WorstSlack,Slack);
    if(Strain>SnapsAfter()){Lose(EMiss::Snapped);return;}
    if(Slack>SlipsAfter()&&!Rubbish){Lose(EMiss::Slack);return;}
    // In and out
    if(Airborne)
    {
        High+=HighSpeed*Dt;HighSpeed-=560.*Dt;Far-=Dt*.10;
        if(High<=0&&HighSpeed<0){High=0;HighSpeed=0;Airborne=false;Running=true;Left=0;Say(FAngleNote::Splash,FishAt,Fish.Length);}
    }
    else
    {
        const double Wind=.335*Q.Reel*(1.+.06*Rod);
        if(Reeling)Far-=Dt*(Tired>=1.?Wind*1.45:Stuck?0.:Wind*FMath::Clamp(1.-1.2*Heft,-.3,1.));
        else Far+=Dt*(Running&&!Stuck?.60*Heft+.05:.04*Heft);
        Far=FMath::Min(Far,Longest()+1.1);
    }
    // Sideways. Leaning the rod against a run slows it and wears the fish out.
    const double Against=Running&&!Stuck?FMath::Max(0.,-FMath::Sign(Turn)*Lean)*FMath::Min(1.,FMath::Abs(Turn)):0.,SideWas=Side;
    SideSpeed+=(Turn*(1.-.45*Against)*(1.-.5*FMath::Min(1.,Tired))-SideSpeed)*RodEase(5.5,Dt);
    Side+=Dt*(SideSpeed/FMath::Max(.8,Far)+Lean*.10);
    if(Reeling)Side*=1.-.22*Dt;
    Side=FMath::Clamp(Side,-.62,.62);
    if(Stuck&&FMath::Abs(Hand.Lean)>.5)Left-=Dt*.7; // working the rod to both sides gets it off the bottom
    Deep+=(Depth-Deep)*RodEase(Leaping?9.:2.6,Dt);
    const double Before=Tired;
    Tired+=Dt/Stamina*(Running?1.2:.8)*(Tension>.26&&Tension<=1.02?1.:.45)*(1.+.55*Against);
    if(Before<1.&&Tired>=1.&&!Rubbish)Say(FAngleNote::Tired,FishAt);
    // Where that is. It never swims up the beach or under the quay.
    const double Off=RodWrap(Aim+Side-Sea);if(Off>Starboard||Off<Port){Side=FMath::Clamp(Off,Port,Starboard)+RodWrap(Sea-Aim);SideSpeed*=-.35;Turn*=-.6;}
    // Only the line brings it ashore. When it runs into the beach or the quay by itself, it turns round.
    auto Beach=[&](double Q){const double E=Edge(Aim+Q);return FMath::Max(.34,(E<0?.5:E)+.06);};
    auto Swims=[&](double Q){return Far>Beach(Q)&&Far<End(Aim+Q)-.10;};
    if(!Swims(Side)&&Swims(SideWas)){Side=SideWas;SideSpeed*=-.35;Turn*=-.6;}
    const double Bank=Beach(Side);Far=FMath::Min(Far,FMath::Max(Bank+.05,End(Aim+Side)-.12));
    const FVector2D Was=FishAt;FishAt=Along(Aim+Side,FMath::Max(Far,Bank));
    const FVector2D Went=FishAt-Was,Out=(FishAt-Stand).GetSafeNormal();
    const FVector2D Look=Running||Airborne?Went.GetSafeNormal()*.75+Out*.45:Went.GetSafeNormal()*.5-Out*(Reeling?.9:.2); // led by the nose while it rests
    if(!Look.IsNearlyZero(.05))FishWay+=RodWrap(RodAngle(Look)-FishWay)*RodEase(Running?9.:4.,Dt);
    FishSwim+=Dt*(5.+17.*FMath::Min(1.4,Heft)+(Airborne?14.:0.));
    if(Far<=Bank&&!Airborne)
    {
        if(!Rubbish&&Tired<.62&&Dashes<2)
        {
            // It has seen who is standing there.
            ++Dashes;Leaping=false;Running=true;Stuck=false;Far=Bank+.05;Left=Whole=1.15;Pull=1.;Turn=(Side>0?-1.:1.)*.7;Depth=.3;Tired+=.12;Say(FAngleNote::Dash,FishAt);
        }
        else {Say(FAngleNote::Haul,FishAt,Fish.Length);Hauled=true;Go(EAngle::Haul);}
    }
}
void FAngling::Tick(double Dt,const FAngleHand& Hand)
{
    Threw=Fell=Struck=Ended=Hauled=false;
    Clock+=Dt;Since+=Dt;Time+=Dt;
    Notes.RemoveAll([&](const FAngleNote& N){return Clock-N.Born>3.;});
    if(!Hand.Hold)Armed=true;
    if(Stage==EAngle::Walk||Stage==EAngle::Ready||Stage==EAngle::Load)
    {
        // The pointer sets the direction, keys turn it. Either way it stays over water.
        double Goal=Aim;if(Hand.Pointed)Goal=Hand.Way;else Goal+=Hand.Lean*1.5*Dt;
        Goal=Sea+FMath::Clamp(RodWrap(Goal-Sea),Port,Starboard);
        Aim+=RodWrap(Goal-Aim)*(Hand.Pointed?RodEase(22,Dt):1.);
    }
    if(Stage!=EAngle::Wait) // the others are off, whoever it was that got the bait
        for(int I=Shades.Num()-1;I>=0;--I){auto& S=Shades[I];S.Since+=Dt;S.Seen-=Dt*1.7;S.Swim+=Dt*18;S.At=FMath::Lerp(S.From,S.To,FMath::InterpEaseOut(0.,1.,FMath::Clamp(S.Since/S.Long,0.,1.),1.6f));if(S.Seen<=0)Shades.RemoveAt(I);}
    switch(Stage)
    {
    case EAngle::Walk:if((Stand-Place()).SizeSquared()<.0001)Go(EAngle::Ready);break;
    case EAngle::Ready:
        if(Hand.Hold&&Armed){Loaded=0;Power=0;Go(EAngle::Load);}
        break;
    case EAngle::Load:
        // Up, a moment at the top, and down again, so a certain spot can be hit on purpose.
        Loaded+=Dt;Power=.5-.5*FMath::Cos(PI*Loaded/Swing);
        if(!Hand.Hold)
        {
            Target=Reach(Power);Flight=.40+.13*(Target-Stand).Size();Threw=true;Armed=true;Shades.Reset();
            Say(FAngleNote::Throw,Stand,Power);Go(EAngle::Fly);
        }
        break;
    case EAngle::Fly:
        Float=FMath::Lerp(Stand,Target,FMath::Clamp(Since/Flight,0.,1.));
        if(Since>=Flight){Float=Target;Fell=true;Say(FAngleNote::Plop,Target,Power);Go(EAngle::Wait);}
        break;
    case EAngle::Wait:Watch(Dt,Hand);break;
    case EAngle::Fight:Struggle(Dt,Hand);break;
    case EAngle::Haul:FishSwim+=Dt*22.;if(Since>=.72){Say(FAngleNote::Landed,Stand,Fish.Length);Go(EAngle::Show);}break;
    default:break;
    }
}

bool BeginAngling(FSim& G,FAngling& A,FIntPoint Spot,double Time)
{
    if(!G.CanCast(Spot))return false;
    const auto& M=G.Map();const int I=G.S.Local;FVector2D P=G.S.Player;
    if(!M.Stand(P))P=Pt(M.Approach(Cell(P),Cell(P)));
    // A few steps down to the water. Whoever stands on the pier stays there.
    const bool Boards=OnPier(G.Here(),P);
    for(int Step=0;Step<70;++Step)
    {
        if(Coast(I,P)<.40)break;
        const FVector2D Next=P+Seaward(I,P)*.04;
        if(!M.Stand(Next)||Coast(I,Next)<=.27||(Boards&&!OnPier(G.Here(),Next))||(Next-G.S.Player).Size()>1.7||(Next-Pt(Spot)).Size()>1.85)break;
        P=Next;
    }
    const FVector2D Out=Seaward(I,P);
    FAngling New;New.Island=I;New.Spot=Spot;New.Start=G.S.Player;New.Stand=P;New.Pier=OnPier(G.Here(),P);New.Time=Time;New.Survey(G.Here(),FMath::Atan2(Out.Y,Out.X));
    if(const double Edge=New.Edge(New.Sea);Edge<0||Edge>1.9)return G.Fail(TEXT("距离岸边过远"));
    A=New;
    A.Dice.Initialize(int32(G.S.Day*7919+G.S.Minute*31+G.S.Fishing.Casts*101+G.S.Seed));
    A.Go(EAngle::Walk);return true;
}
void AgainAngling(FAngling& A){A.Got=FLanded();A.Fish=FHooked();A.Armed=false;A.High=0;A.Go(EAngle::Ready);}
void AnglingStep(FSim& G,FAngling& A,const FAngleHand& Hand,double Dt)
{
    if(A.Stage==EAngle::Off)return;
    A.Rod=G.S.Rod;A.Room=G.Bonus(EBonus::FishRoom);A.Novice=G.S.Fishing.Fights<2;
    FAngleHand Now=Hand;
    // Out of bait or breath: say so before the rod is loaded.
    if(A.Stage==EAngle::Ready&&Now.Hold&&A.Armed&&!G.CanCast(A.Spot)){A.Armed=false;Now.Hold=Now.Press=false;A.Tick(Dt,Now);A.Armed=!Hand.Hold;return;}
    A.Tick(Dt,Now);
    if(A.Threw&&!G.Cast(A.Spot)){A.Go(EAngle::Ready);A.Armed=false;return;}
    if(A.Fell)
    {
        A.Water=WaterAt(G.Here(),A.Stand,A.Target,A.Time);
        if(!A.Water){G.S.Pack[Bait]=FMath::Min(999,G.S.Pack[Bait]+1);G.FishingPending=false;G.FishingIsland=-1;A.Miss=EMiss::Sand;A.MissAt=A.Clock;A.Armed=false;A.Go(EAngle::Ready);return;}
        A.Bring(PickFish(G,A.Water,A.Pier));
    }
    if(A.Struck&&!IsRubbish(A.Fish.Species))++G.S.Fishing.Fights;
    if(A.Ended)
    {
        G.FishingPending=false;G.FishingIsland=-1;
        if(A.Miss==EMiss::Recalled)G.S.Pack[Bait]=FMath::Min(999,G.S.Pack[Bait]+1); // nobody had touched it
        else {++G.S.Fishing.Lost;G.Emit(EHappen::FishLost,-1,0,0,A.Spot);}
    }
    if(A.Hauled)A.Got=LandFish(G,A.Fish,A.Rating(),A.Spot);
}

FAngleHand FAngler::Play(const FAngling& A,double Dt)
{
    FAngleHand H;Clock+=Dt;
    FSeen Now;Now.At=Clock;Now.Tension=A.Tension;Now.Turn=A.Running&&!A.Stuck?A.Turn:0;Now.Under=A.Under;Now.Give=A.Leaping||A.Airborne;
    for(const auto& N:A.Notes)Now.Dipped|=N.Kind==FAngleNote::Nudge&&A.Clock-N.Born<.1;
    Seen.Add(Now);while(Seen.Num()>1&&Seen[1].At<=Clock-React)Seen.RemoveAt(0);
    const FSeen& S=Seen[0];const bool Known=S.At<=Clock-React+.02;
    bool Want=false;
    switch(A.Stage)
    {
    case EAngle::Ready:Want=Kind!=Idle&&A.Since>.25&&!Down||Kind!=Idle&&Down&&A.Armed;break;
    case EAngle::Load:Want=A.Power<Wish&&A.Loaded<FAngling::Swing;break;
    case EAngle::Wait:if(A.Since>React+.05&&Known)Want=Kind==Hasty?S.Dipped||S.Under:Kind!=Idle&&S.Under;break;
    case EAngle::Fight:
        if(Kind==Careless||Kind==Hasty)Want=true;
        else if(Kind==Careful){Want=Down;if(Known){if(S.Give||S.Tension>.90)Want=false;else if(S.Tension<.72)Want=true;}}
        else if(Kind==Sloppy){Want=Down;if(Known){if(S.Tension>1.02)Want=false;else if(S.Tension<.52)Want=true;}}
        if(Leans&&Known)H.Lean=S.Turn==0?0:-FMath::Sign(S.Turn);
        break;
    default:break;
    }
    H.Hold=Want;H.Press=Want&&!Down;Down=Want;
    return H;
}
}
