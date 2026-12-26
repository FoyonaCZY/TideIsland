#include "IslandFair.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandCrowd.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandFlag.h"
#include "IslandRiders.h"
#include "IslandRoads.h"
#include "IslandStorm.h"
#include "IslandVisitors.h"

// Everybody a festival brings along. Visitors come in the order of their rank, as many as there are guests on the island for.
namespace Tide::Fest
{
using namespace Folk;
constexpr int Everybody=50,OnStage=35;                                  // our ranges of UIslandCrowd::Extra
static double Dice(int A,int B){return Clay::Noise(A,B,83);}
EAct Pick(std::initializer_list<EAct> Row,int Seed,double Time,double Long){const int N=FMath::FloorToInt(Time/Long+Dice(Seed,1)*7);return Row.begin()[FMath::Min(int(Row.size())-1,int(Dice(Seed*31+N,2)*Row.size()))];}
void CopyArms(FPose& Q,const FPose& From){for(int J=HandLX;J<=GripR;++J)Q.J[J]=From.J[J];for(int J=ThingLPitch;J<=FollowR;++J)Q.J[J]=From.J[J];Q.Left=From.Left;Q.Right=From.Right;}
}
using namespace Tide;
using namespace Tide::Fest;
using namespace Tide::Folk;

void UIslandFair::Wardrobe(AIslandCaptain& Captain)
{
    const auto& S=Captain.Game.S;static constexpr int Young[]={Student,Student,Couple,Blogger,Surfer,Student,Couple,Remote},Mixed[]={Couple,Family,Tide::Worker,Student,Couple,Angler,Family,Surfer};
    for(int I=0;I<Parts.Num();++I)
    {
        auto& A=Parts[I];const int Type=A.Type>=0?A.Type:A.Rank<0?int(Tide::Worker):Now.Festival==MusicFest?Young[(I*5+A.Group)%8]:Mixed[(I*3+A.Group)%8];A.Look=A.Type>=0?Clay::Fleet::Cast(Type,A.Seed*53+Now.Festival*101+11,A.Member):Clay::Fleet::Cast(Type,I*13+Now.Festival*101+7,I%2);
        if(A.Duty==EDuty::Paddler||A.Duty==EDuty::Drummer){CrewLook(A,Clay::Kit::Flying());A.Size=0;continue;}
        if(A.Duty==EDuty::Wisher&&A.Rank<0){YearLook(A);A.Size=0;continue;}
        if(A.Rank<0)
        {
            Uniform(A.Look,A.Kind);A.Look.Bag=EBag::None;if(A.Kind==-4){A.Look.Top=ETop::Tee;A.Look[ESlot::Top]=0xf7f8f6;A.Look.Over=EOver::Vest;A.Look[ESlot::Trim]=0xe8443a;A.Look.Hat=EHat::Cap;A.Look[ESlot::Hat]=0xe8443a;}if(A.Kind==-3){A.Look.Top=ETop::Tee;A.Look[ESlot::Top]=0x2b3138;A.Look[ESlot::Trim]=0xffc53d;A.Look.Over=EOver::Lanyard;A.Look.Hat=EHat::Headphones;A.Look[ESlot::Hat]=0x3b444d;}
            if(A.Kind==-5){A.Look.Top=ETop::Tee;A.Look[ESlot::Top]=0x55616a;A.Look.Over=EOver::Vest;A.Look[ESlot::Trim]=0xc9a877;A.Look.Hat=I%2?EHat::CapBack:EHat::Bucket;A.Look[ESlot::Hat]=I%2?0x2f3b45:0xc9a877;}                    // press
            if(A.Kind==-6){A.Look.Top=ETop::Polo;A.Look[ESlot::Top]=0xf7f8f6;A.Look[ESlot::Trim]=0x2f7fe0;A.Look.Over=EOver::Lanyard;A.Look.Hat=EHat::Visor;A.Look[ESlot::Hat]=0x2f7fe0;A.Look.Wear=EWear::None;}   // judges
        }
        else if(A.Duty==EDuty::Bench||A.Duty==EDuty::Ground||A.Duty==EDuty::Fan){if(A.Look.Bag==EBag::Backpack||A.Look.Bag==EBag::Ring||I%2)A.Look.Bag=EBag::None;}
        if(A.Duty==EDuty::Fan||A.Thing==EHold::Balloon||A.Thing==EHold::Lolly||A.Thing==EHold::Trolley||A.Thing==EHold::Case)A.Look[ESlot::Thing]=Clay::Fair::Party[(I*5)%6];if(A.Thing==EHold::Trolley&&A.Look.Bag==EBag::Tote)A.Look.Bag=EBag::None;
        if(A.Duty==EDuty::Guide){A.Look[ESlot::Thing]=0xff6b5b;A.Look.Bag=EBag::None;}
        if(A.Kind==-7)
        {
            // Whoever runs: something light, bright shoes, a number. Two of them have lost a bet.
            const int No=A.Group*7+int(A.Off);auto& L=A.Look;static constexpr C Tops[]={0xff6b5b,0x12b5a6,0xffc53d,0x3d8bff,0xf7f8f6,0x8b6fe0,0xff8fb8,0x7fc24a};static constexpr ETop Cuts[]={ETop::Tank,ETop::Tee,ETop::Track,ETop::Tee};
            L.Top=Cuts[(No*3+A.Group)%4];L[ESlot::Top]=Tops[(No*5+A.Group)%8];L[ESlot::Trim]=0xffffff;L.Low=No%4==1?ELow::Track:ELow::Shorts;L[ESlot::Low]=No%3?0x2b3540:0x3a5f9f;L.Shoe=EShoe::Sneaker;L[ESlot::Shoe]=Tops[(No*3+2)%8];L.Over=EOver::None;L.Bag=EBag::None;if(L.Hat!=EHat::Cap&&L.Hat!=EHat::Visor)L.Hat=No%5==0?EHat::Visor:No%5==2?EHat::Cap:EHat::None;if(L.Hat!=EHat::None)L[ESlot::Hat]=Tops[(No+4)%8];if(No%6==1)L.Wear=EWear::Shades;L.No=1+(No*37+11)%98;L[ESlot::Thing]=Clay::Fair::Party[No%6];
            if(No==5||No==17){L.Bag=EBag::Ring;L[ESlot::Bag]=No==5?0xffc53d:0xff8fb0;L.Wear=EWear::Shades;}A.Size=0;continue;
        }
        DressForWeather(A.Look,S.Season(),Sunny);A.Size=0;
    }
}
// Singer, guitar, keyboard and drums. In the game the boss has them in the light, on any other evening they play for whoever is there.
void UIslandFair::Band(AIslandCaptain& Captain,double T)
{
    auto& Crowd=*Scene()->Crowd;const double Yaw=Sea.Shore.Yaw;const bool Play=Show.Playing;
    auto Guest=[&](int I){FTIGuest One;One.Id=I+1;One.Look=I*7919+13;One.Type=I%5==0?int(Family):I%3==0?int(Couple):int(Student);One.Size=2;FLook L=LookOf(One,I%2);L.Bag=EBag::None;return L;};
    {
        FLook L=PlayerLook(2,2,0);L.Top=ETop::Jacket;L[ESlot::Top]=0xfdfcf8;L[ESlot::Trim]=0xffc53d;L.Hat=EHat::None;L.Bag=EBag::None;
        FPose Q=Play?Act(EAct::Sing,T,3):Act(EAct::Chat,T,3);if(!Play){const FPose Voice=Act(EAct::Sing,.4,3);for(int J=HandRX;J<=GripR;++J)Q.J[J]=Voice.J[J];for(int J=ThingRPitch;J<=FollowR;++J)Q.J[J]=Voice.J[J];}
        if(Show.Pace>90){const FPose Voice=Q;Q=Walk(T*StrideAt(Show.Pace).Rate,Show.Pace,.2);for(int J=HandLX;J<=GripR;++J)Q.J[J]=Voice.J[J];for(int J=ThingRPitch;J<=FollowR;++J)Q.J[J]=Voice.J[J];Q[Talking]=Voice[Talking];Q[HeadPitch]=Voice[HeadPitch];}
        Q.Right=EHold::Mic;Crowd.Show(UIslandCrowd::Extra(OnStage,0),L,Q,FTransform(FRotator(0,Yaw+Show.Turned,0),Sea.Stage(Show.Singer)));
    }
    static const FVector2D Spots[]={{-.72,.50},{.70,.50},{-.04,.56}};static constexpr EAct Does[]={EAct::Strum,EAct::Keys,EAct::Drum};
    for(int I=0;I<3;++I)
    {
        FPose Q=Act(Does[I],T,I);
        if(!Play){if(I<2){const FPose Hold0=Q;Q=Act(I?EAct::Phone:EAct::LookAround,T,I*7);if(I==0)CopyArms(Q,Act(EAct::Strum,.0,0));(void)Hold0;}else {Q=Act(EAct::Sit,T,21);Perch(Q,Guest(42),46,EAct::Sit);Q.Right=Q.Left=EHold::Sticks;}}
        Crowd.Show(UIslandCrowd::Extra(OnStage,1+I),Guest(40+I),Q,FTransform(FRotator(0,Yaw+(I==0?-18:I==1?18:0),0),Sea.Stage(Spots[I],I==2?Clay::Fair::Riser:0)));
    }
}
// ---------------------------------------------------------------- real guests in the crowd

static bool Hosts(EDuty Duty){return Duty==EDuty::Fan||Duty==EDuty::Bench||Duty==EDuty::Ground||Duty==EDuty::Toast||Duty==EDuty::Watch||Duty==EDuty::Cheer||Duty==EDuty::Tier;}
const Fest::FPart* UIslandFair::Host(const FTIGuest& Guest,int Member,int Minute)
{
    auto Serves=[&](const Fest::FPart& A){return A.Rank>=0&&A.Route<0&&A.Group!=61&&Hosts(A.Duty)&&Minute>=A.From&&Minute+4<A.Until;};
    auto* Mine=Hosted.Find(Guest.Id);if(Mine)for(int I:*Mine)if(!Parts.IsValidIndex(I)||!Serves(Parts[I])){for(int J:*Mine)if(Parts.IsValidIndex(J))Parts[J].Guest=0;Hosted.Remove(Guest.Id);Mine=nullptr;break;}
    if(!Mine)
    {
        // Close to where they were heading, in front rather than at the back, and together.
        const int N=FMath::Clamp(Guest.Size,1,6);const P From(Guest.Position.X*Unit,Guest.Position.Y*Unit);int Best=-1;double Least=1e18;TArray<int,TInlineAllocator<6>> Row;
        auto Mates=[&](int First,TArray<int,TInlineAllocator<6>>& Out)
        {
            Out.Reset();Out.Add(First);const auto& A=Parts[First];const bool Sits=A.Duty==EDuty::Bench||A.Duty==EDuty::Ground||A.High>0;
            while(Out.Num()<N){int Next=-1;double Near0=Sits?320.:240.;for(int I=0;I<Parts.Num();++I)if(!Parts[I].Guest&&Parts[I].Duty==A.Duty&&(!Sits||Parts[I].Group==A.Group)&&!Out.Contains(I)&&Serves(Parts[I]))if(const double D=FVector::Dist2D(Parts[I].At,A.At);D<Near0){Near0=D;Next=I;}if(Next<0)break;Out.Add(Next);}
        };
        for(int I=0;I<Parts.Num();++I)if(!Parts[I].Guest&&Serves(Parts[I]))
        {
            const double Cost=P::Distance(P(Parts[I].At),From)/Unit+Parts[I].Rank*.05+Dice(Guest.Id,I)*1.4;if(Cost>=Least||Cost>14)continue;
            TArray<int,TInlineAllocator<6>> With;Mates(I,With);const double All=Cost+(N-With.Num())*2.2;if(All<Least){Least=All;Best=I;Row=With;}
        }
        if(Best<0)return nullptr;for(int I:Row)Parts[I].Guest=Guest.Id;Mine=&Hosted.Add(Guest.Id,Row);
    }
    Asked.Add(Guest.Id,Before);return Mine->IsValidIndex(Member)?&Parts[(*Mine)[Member]]:nullptr;
}
void UIslandFair::Arrived(const Fest::FPart& Place,const FLook& Look)
{
    const int I=int(&Place-Parts.GetData());if(!Parts.IsValidIndex(I))return;auto& A=Parts[I];
    if(!A.Here||A.Own[ESlot::Top]!=Look[ESlot::Top]||A.Own[ESlot::Hair]!=Look[ESlot::Hair]){A.Own=Look;if(A.Duty==EDuty::Bench||A.Duty==EDuty::Ground||A.Duty==EDuty::Fan)if(A.Own.Bag==EBag::Backpack||A.Own.Bag==EBag::Ring)A.Own.Bag=EBag::None;}
    A.Here=true;A.Size=1;
}
void UIslandFair::Cast(AIslandCaptain& Captain,double Time)
{
    for(auto It=Asked.CreateIterator();It;++It)if(Time-It.Value()>.6){if(const auto* Row=Hosted.Find(It.Key()))for(int I:*Row)if(Parts.IsValidIndex(I))Parts[I].Guest=0;Hosted.Remove(It.Key());It.RemoveCurrent();}
    auto* Crowd=Scene()->Crowd.Get();if(!Key||!Crowd||!Pieces.Num())return;
    const double Began=FPlatformTime::Seconds(),Dt=FMath::Clamp(Time-Before,0.,.1);Before=Time;const auto& S=Captain.Game.S;Drawn=0;Sticks.Reset();Horns.Reset();Props.Reset();if(Now.Phase==Open&&Action.Long>1){Beats(Time,Action.Long);if(Now.Festival==SurfCup)SurfWave();}if(Now.Festival==CanoeRace)CanoeSail(Captain,Time,Dt);
    if(FMath::Abs(Time-Counted)>1.){Counted=Time;Company=0;for(const auto& Q:S.VisitorBook.Guests)if(Q.Island==0&&Q.State!=GuestAsleep)Company+=Q.Size;Real.Reset();if(Near)for(const auto& Q:Scene()->GuestPos)if(const P At(Q.Value.X*Unit,Q.Value.Y*Unit);P::Distance(At,P(Captain.LookAt))<Captain.LensReach*1.2)Real.Add(At);}
    if(Show.Lit&&Show.Band&&Near)Band(Captain,Time);
    if(!Near&&!Snap){for(auto& A:Parts)A.Size=A.Size>.5?1:0;return;}
    const bool Wet=Raining(S)&&S.Weather!=Gale,Rough0=S.Weather==Gale||StormIndoors(S),Dark=S.Minute>=18*60+20;const int Nation=Now.Festival==CanoeRace||Now.Festival==NewYear?S.Lands[0].People.Num()/4:0,Most=FMath::Clamp(FMath::RoundToInt((Company*.36+Nation)*(Wet?.5:1.)),5,30);   // on some days everybody who lives here comes as well
    const double Beat=Time*2.1;                                          // the band counts like this too
    int Waiting=0;for(const auto& A:Parts)Waiting+=A.Duty==EDuty::Line&&A.Rank<Most;Waiting=FMath::Max(4,Waiting);
    auto Burden=[&](FPose& Q,const FLook& L,EHold What,bool Moves)      // a suitcase behind them, a balloon or a lolly in the hand
    {
        const double K=L.Tall;if(What==EHold::None)return;
        if(What==EHold::Trolley){if(!Moves)return;Q[HandRX]=-12.5f;Q[HandRY]=-.5f;Q[HandRZ]=0;Q[ElbowR]=0;Q[PalmRPitch]=26;Q[PalmRRoll]=0;Q[GripR]=0;Q.Right=EHold::Trolley;return;}
        if(What==EHold::Case)return;const FPose Was=Q;Clay::Fleet::Hands(Q,L,V(10,-20,84)*K,What==EHold::Lolly?V(24,12,112)*K:What==EHold::Flaglet||What==EHold::Sparkler||What==EHold::Glowstick?V(20,22,126+7*FMath::Sin(Time*6+L.Tall*40))*K:V(19,20,104)*K);for(int J=HandLX;J<=GripL;++J)Q.J[J]=Was.J[J];Q.Right=What;Q[ThingRPitch]=0;Q[FollowR]=0;
    };
    for(int I=0;I<Parts.Num();++I)
    {
        auto& A=Parts[I];bool In=S.Minute>=A.From&&S.Minute<A.Until&&A.Rank<Most&&!Rough0;if(Wet&&(A.Duty==EDuty::Bench||A.Duty==EDuty::Ground))In=false;if(Show.ByHand&&(A.Rank>=0||A.Duty==EDuty::Mixer))In=false;
        if(In&&(A.Duty==EDuty::Fan||A.Duty==EDuty::Queue||A.Duty==EDuty::Toast||A.Duty==EDuty::Watch||(A.Duty==EDuty::Tier&&A.High<=0)))for(const P& Q:Real)if(P::DistSquared(Q,P(A.At))<48*48){In=false;break;}
        const bool Known=A.Here;A.Here=false;if(Known)In=true;else if(A.Guest)In=false;
        A.Size=Snap?(In?1.:0.):FMath::FInterpConstantTo(A.Size,In?1.:0.,Dt,2.2);if(A.Size<=0&&A.Duty!=EDuty::Rider&&A.Duty!=EDuty::Pacer)continue;if(A.Route<0&&A.Duty!=EDuty::Rider&&A.Duty!=EDuty::Runner&&A.Duty!=EDuty::Pacer&&A.Duty!=EDuty::Paddler&&A.Duty!=EDuty::Drummer&&FVector::Dist2D(A.At,Captain.LookAt)>Captain.LensReach*1.15)continue;
        const FLook* L=Known?&A.Own:&A.Look;FLook Coat;if(Wet&&A.Rank>=0){Coat=*L;Raincoat(Coat);L=&Coat;}
        FTurn X;FPose Q;V Feet=A.At;double Yaw=A.Yaw,Whole=1;const double K=L->Tall;const FRoute* Path=Routes.IsValidIndex(A.Route)?&Routes[A.Route]:nullptr;if(A.Route>=0&&!Path)continue;
        auto Turned=[](const V& D){return FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));};
        if(A.Duty>=EDuty::Tier){X.Feet=Feet;X.Yaw=Yaw;X.L=L;if(!Perform(Captain,A,I,X,Time,Dt))continue;Q=X.Q;Feet=X.Feet;Yaw=X.Yaw;Whole=X.Whole;L=X.L;if(A.Duty==EDuty::Tier&&A.Thing!=EHold::None&&Q.Right==EHold::None){const bool Lit=A.Thing==EHold::Sparkler||A.Thing==EHold::Glowstick;if(!Lit||Dark){Burden(Q,*L,A.Thing,false);if(Lit)Sticks.Add({Feet+FRotator(0,Yaw,0).RotateVector(V(24,22,140+7*FMath::Sin(Time*6+K*40))*K),V(.15,0,1).GetSafeNormal(),A.Thing==EHold::Sparkler?C(0xffdf9a):A.Look[ESlot::Thing]});}}}
        else switch(A.Duty)
        {
        case EDuty::Fan:
        {
            // Before it starts they talk. Then everybody is on the beat, but not everybody does the same.
            const double Drive=Show.Playing?Show.Drive:0,Mood=FMath::Frac(I*.618+FMath::FloorToInt(Time/Phrase+I*.37)*.414),S0=FMath::Sin((Beat*.5+Dice(I,7)*.07)*PI);
            if(Drive<.2){const EAct Does=Pick({EAct::Chat,EAct::Listen,EAct::Phone,EAct::LookAround,EAct::Sip,EAct::Laugh},I,Time,6);Q=Act(Does,Time,I);if(Does==EAct::Chat||Does==EAct::Listen||Does==EAct::Laugh)Yaw+=I%2?46:-46;}
            else if(Mood<.08+.30*Show.Chorus*Drive){Q=Act(EAct::Cheer,Time*(1.+.08*Dice(I,9)),I);if(Dark&&I%2)Q.Right=EHold::Glowstick;}
            else if(Mood<.68)
            {
                // One arm up, swaying with the rest. After dark most of them have a glow stick.
                Q=Act(EAct::Idle,Time,I);Q[HipY]+=float(S0*8);Q[HipZ]-=float((1-FMath::Abs(S0))*3);Q[RibRoll]+=float(-S0*7);Q[HeadRoll]+=float(-S0*6);Q[HeadPitch]-=6;Q[Mirth]=1;Q[Talking]=float(.4+.4*FMath::Sin(Time*3.1+I));if(I%3==0)Q[EyesHappy]=1;
                const bool Both=I%5==0;const V Up(7,17+S0*21,188+Q[HipZ]);Clay::Fleet::Hands(Q,*L,(Both?V(7,-17+S0*21,187+Q[HipZ]):V(17,-20,101))*K,Up*K,1);Q[PalmRPitch]=168;Q[ThingRRoll]=float(S0*24);if(Dark&&I%4!=3){Q.Right=EHold::Glowstick;Sticks.Add({Feet+FRotator(0,Yaw,0).RotateVector(Up*K+V(2,0,0)),FRotator(0,Yaw,0).RotateVector(V(.06,FMath::Sin(S0*.42),FMath::Cos(S0*.42))),A.Look[ESlot::Thing]});}if(Both){Q[PalmLPitch]=168;}
            }
            else if(Mood<.84)Q=Act(EAct::Dance,Time,I);
            else if(Mood<.92)Q=Act(EAct::Clap,Time,I);
            else Q=Act(EAct::Photo,Time,I);
            break;
        }
        case EDuty::Bench:
        {
            // Every table raises its glasses now and then, all together.
            const double Round=12.5+A.Group%3*2.3,T=FMath::Frac(Time/Round+A.Group*.37)*Round,Up=FMath::SmoothStep(.1,.6,T)*(1-FMath::SmoothStep(2.1,2.7,T));const int Mine=I+A.Group*13;
            const EAct Does=T<2.8?EAct::SitChat:Pick({EAct::SitSip,EAct::SitChat,Now.Festival==BeerFest?EAct::SitEat:EAct::SitSip,EAct::SitChat,EAct::Sit},Mine,Time,5.2);Q=Act(Does,Time,Mine);
            if(Does==EAct::SitSip)Q.Right=EHold::Beer;Perch(Q,*L,A.High,Does);
            if(T>=.62&&T-Dt<.62&&A.Yaw>=0&&Yaw>-1e8&&(Told!=A.Group||Time-ToldAt>2.)){Told=A.Group;ToldAt=Time;Tell(Feet+FRotator(0,Yaw,0).RotateVector(V(64,0,122)),NewsToast);}
            if(Up>.01){Clay::Fleet::Hands(Q,*L,V(26,-15,84)*K,FMath::Lerp(V(28,12,88),V(41,3,124+3*FMath::Sin(Time*9)*Up),Up)*K);Q.Right=EHold::Beer;Q[ThingRPitch]=0;Q[FollowR]=0;Q[Mirth]=1;Q[EyesHappy]=Up>.8?1.f:0.f;Q[Talking]=float(.7*Up);Q[HeadPitch]=-4;}
            break;
        }
        case EDuty::Ground:{const EAct Does=Pick({EAct::Sit,EAct::SitChat,EAct::SitSip,EAct::SitPhone},I,Time,8);Q=Act(Does,Time,I);Perch(Q,*L,7,Does);break;}
        case EDuty::Queue:{const EAct Does=Pick({EAct::Phone,EAct::Wait,EAct::LookAround,EAct::Phone,EAct::Chat},I,Time,7);Q=Act(Does,Time,I);if(Does==EAct::Chat)Yaw+=150;break;}
        case EDuty::Pose:Q=Act(Pick({EAct::Cheer,EAct::Wave,EAct::Selfie},I,Time,3.4),Time,I);break;
        case EDuty::Toast:
        {
            // Three around a barrel: talk, drink, and now and then all glasses in the middle.
            const double T=FMath::Frac(Time/11.+A.Group*.31)*11.,Up=FMath::SmoothStep(.1,.6,T)*(1-FMath::SmoothStep(1.9,2.5,T));Q=Act(Pick({EAct::Chat,EAct::Laugh,EAct::Sip,EAct::Listen},I+A.Group,Time,4.6),Time,I);if(Q.Right==EHold::Tea||Q.Right==EHold::Coffee)Q.Right=EHold::Beer;
            if(Up>.01){Clay::Fleet::Hands(Q,*L,V(16,-22,96)*K,FMath::Lerp(V(24,14,104),V(46,2,146),Up)*K);Q.Right=EHold::Beer;Q[ThingRPitch]=0;Q[FollowR]=0;Q[Mirth]=1;Q[EyesHappy]=1;Q[Talking]=float(.6*Up);}break;
        }
        case EDuty::Watch:
            Q=Act(A.Group==61?Pick({EAct::Photo,EAct::Photo,EAct::Snap,EAct::Point},I,Time,5):Pick({EAct::Photo,EAct::Cheer,EAct::Point,EAct::Clap},I,Time,5),Time,I);
            if(A.Group==61&&FMath::Frac(Time/4.7)<Dt/4.7)Tell(Feet+FRotator(0,Yaw,0).RotateVector(V(34,0,140)),NewsFlash);break;
        case EDuty::Cook:Q=Act(A.Group==Clay::Fair::SellRice?EAct::Wok:EAct::Grill,Time,I);break;
        case EDuty::Cheer:Q=Act(Pick({EAct::Cheer,EAct::Clap,EAct::Wave,EAct::Cheer,EAct::Point},I,Time,3.6),Time,I);if(A.Thing!=EHold::None)Burden(Q,*L,A.Thing,false);break;
        case EDuty::Guard:Q=Act(Pick({EAct::Wave,EAct::Check,EAct::Point,EAct::LookAround},I,Time,5),Time,I);break;
        case EDuty::Helper:
        {
            // Talks into the megaphone, the other arm shows where to go.
            const double Says=FMath::SmoothStep(.0,.08,FMath::Frac(Time/9.))*(1-FMath::SmoothStep(.56,.64,FMath::Frac(Time/9.)));Q=Act(EAct::Idle,Time,I);const double Way=FMath::Sin(Time*1.6);
            const V Left=FMath::Lerp(V(9,-22,82),V(20,-46,118+Way*7),Says)*K,Right=FMath::Lerp(V(14,17,92),V(25,5,137),Says)*K;Clay::Fleet::Hands(Q,*L,Left,Right);Q[Talking]=float(Says*FMath::Clamp(.4+.5*FMath::Sin(Time*12)+.2*FMath::Sin(Time*19),0.,1.));
            {const FRotator To(-26*(1-Says),Yaw,0);Horns.Add({Feet+FRotator(0,Yaw,0).RotateVector(Right+V(2,0,1)),To.Vector(),uint32(100*K)});}break;
        }
        case EDuty::Line:
        {
            // The line moves up one place at a time. Whoever is first goes aboard, somebody else joins at the end.
            constexpr double Step=61,Beat0=5.4,Quick=.2;const double T=Time/Beat0;const int N=Waiting,Turn0=FMath::FloorToInt(T),Slot=((int(A.Off)-Turn0)%N+N)%N;const double Part=T-Turn0,F=FMath::SmoothStep(0.,Quick,Part);V D;const bool Leaves=Slot==N-1;
            if(Leaves&&F<1){Feet=Path->At(0,D);Feet-=D*(F*150);Whole=1-FMath::SmoothStep(.55,1.,F);}else{Feet=Path->At((Slot+(Leaves?0:1-F))*Step,D);if(Leaves)Whole=FMath::SmoothStep(Quick,Quick+.12,Part);}
            Yaw=Turned(-D)+(Clay::Noise(I,3,5)-.5)*26;const bool Moves=F>0&&F<1;if(Moves){constexpr double Pace=58;Q=Walk(Time*StrideAt(Pace/K,L->Legs).Rate+I*.3,Pace/K);Yaw=Turned(-D);}
            else {const EAct Does=Pick({EAct::Phone,EAct::Wait,EAct::Chat,EAct::LookAround,EAct::Listen,EAct::FanSelf},I,Time,6.5);Q=Act(Does,Time,I);if(Does==EAct::Chat||Does==EAct::Listen)Yaw+=A.Member%2?120:-130;}
            Burden(Q,*L,A.Thing,Moves);if(A.Thing==EHold::Trolley&&!Moves&&Whole>.5){FLook Bare;Bare.Only=EHold::Case;Bare[ESlot::Thing]=A.Look[ESlot::Thing];Crowd->Show(UIslandCrowd::Extra(Everybody+1,I),Bare,FPose(),FTransform(FRotator(0,Turned(-D),0),Feet+V(-D.Y,D.X,0)*34));}
            break;
        }
        case EDuty::Arrive:
        {
            const double Long=Path->Long(),Gone=FMath::Frac(Time*A.Pace/Long+A.Off)*Long-A.Back;if(Gone<0)continue;V D;Feet=Path->At(Gone,D);Feet+=V(-D.Y,D.X,0)*A.Side;Yaw=Turned(D);Whole=FMath::SmoothStep(0.,80.,Gone)*(1-FMath::SmoothStep(Long-170.,Long-60.,Gone+A.Back));
            const double Pace=A.Pace/K;Q=Walk(Gone/K/StrideAt(Pace,L->Legs).Length+Clay::Noise(I,3,8),Pace,A.Member==2?.4:0);Q[HeadYaw]=float(FMath::Sin(Time*.5+I)*18);Burden(Q,*L,A.Thing,true);break;
        }
        case EDuty::Guide:case EDuty::Follow:
        {
            // There with three stops, and back again. The others keep behind the flag, whichever way it goes.
            const double Long=FMath::Max(400.,Path->Long()-60),Leg=Long/A.Pace;constexpr double Stop=11,Rest=13;const double Lap=2*Leg+2*Stop+2*Rest;auto Lead=[&](double At0,bool& Home,bool& Halt)
            {
                double T=FMath::Fmod(At0,Lap);Home=false;Halt=false;for(double Mark:{.36,.70}){if(T<Leg*Mark)return T*A.Pace;if(T<Leg*Mark+Stop){Halt=true;return Leg*Mark*A.Pace;}T-=Stop;}if(T<Leg)return T*A.Pace;T-=Leg;
                if(T<Rest){Halt=true;return Long;}T-=Rest;Home=true;if(T<Leg)return Long-T*A.Pace;Halt=true;return 0.;
            };
            auto Mine=[&](double At0,bool& Home,bool& Halt){const double G=Lead(At0,Home,Halt);return A.Back<=0?G:Home?FMath::Min(Long-A.Back,G+A.Back):FMath::Max(A.Back,G-A.Back);};
            bool Home=false,Halt=false,X0,X1;const double Gone=Mine(Time,Home,Halt),Pace=FMath::Abs(Gone-Mine(FMath::Max(0.,Time-.05),X0,X1))/.05;const bool Moves=Pace>12&&Pace<260;V D;Feet=Path->At(Gone,D);if(Home)D=-D;Feet+=V(-D.Y,D.X,0)*A.Side;Yaw=Turned(D);
            if(Moves)Q=Walk(Gone*(Home?-1:1)/K/StrideAt(A.Pace/K,L->Legs).Length+(A.Back>0?Clay::Noise(I,3,8):0),A.Pace/K);
            if(A.Duty==EDuty::Guide)
            {
                // Flag up all the time. At a stop round to the others and the megaphone at the mouth.
                if(!Moves){Yaw+=168;Q=Act(EAct::Idle,Time,I);}const bool Says=!Moves&&FMath::Frac(Time/3.7)<.8;const V Left=(Says?V(25,-5,137):Moves?V(4,-24,82):V(14,-18,92))*K;Clay::Fleet::Hands(Q,*L,Left,V(13,25,Moves?122:134+4*FMath::Sin(Time*2.2))*K);Q.Right=EHold::Flag;Q[ThingRPitch]=0;Q[FollowR]=0;
                if(Says)Q[Talking]=float(FMath::Clamp(.4+.5*FMath::Sin(Time*12)+.2*FMath::Sin(Time*19),0.,1.));if(!Moves)Horns.Add({Feet+FRotator(0,Yaw,0).RotateVector(Left+V(2,0,1)),FRotator(Says?0:-24,Yaw,0).Vector(),uint32(100*K)});
            }
            else if(!Moves){const EAct Does=Pick({EAct::Listen,EAct::Photo,EAct::LookAround,EAct::Listen,EAct::Point,EAct::Laugh},I,Time,4.2);Q=Act(Does,Time,I);if(Does!=EAct::Listen)Yaw+=(I%2?1:-1)*70*Clay::Noise(I,4,4);}
            break;
        }
        case EDuty::Parent:case EDuty::Kid:
        {
            if(!Toys.IsValidIndex(A.Group))continue;const auto& Toy0=Toys[A.Group];const auto X0=Play(Toy0,Time);
            if(A.Duty==EDuty::Kid)
            {
                Feet=X0.Kid;Yaw=X0.KidYaw;const double Pace=X0.KidPace/K;Q=Pace>14?Walk(X0.Gone/K/StrideAt(Pace,L->Legs).Length,Pace,.55):Act(Pick({EAct::Cheer,EAct::Wait,EAct::Clap},I,Time,3),Time,I);
                if(X0.Low>.01){Q[RibPitch]+=float(46*X0.Low);Q[HipZ]-=float(16*X0.Low);Q[HeadPitch]-=float(18*X0.Low);}
                if(X0.Hold>.01){const V Ball=FRotator(0,-Yaw,0).RotateVector(X0.Ball-Feet);const V L0=FMath::Lerp(V(12,-20,80)*K,V(Ball.X*.9,-15,Ball.Z),X0.Hold),R0=FMath::Lerp(V(12,20,80)*K,V(Ball.X*.9,15,Ball.Z),X0.Hold);Clay::Fleet::Hands(Q,*L,L0,R0);}
            }
            else
            {
                Q=Act(X0.Kick>.02?EAct::Idle:X0.Catch>.02?EAct::Idle:Pick({EAct::Clap,EAct::Cheer,EAct::Wave,EAct::Laugh},I,Time,3.4),Time,I);
                if(X0.Kick>.02){Q[FootRX]+=float(34*X0.Kick);Q[FootRZ]+=float(20*X0.Kick);Q[RibPitch]-=float(8*X0.Kick);}
                if(X0.Catch>.01){const V Ball=FRotator(0,-Yaw,0).RotateVector(X0.Ball-Feet);const double H=FMath::Clamp(Ball.Z,40.,150.);Clay::Fleet::Hands(Q,*L,FMath::Lerp(V(12,-20,86)*K,V(24,-24,H),X0.Catch),FMath::Lerp(V(12,20,86)*K,V(24,24,H),X0.Catch));Q[Mirth]=1;}
            }
            break;
        }
        case EDuty::Flyer:
        {
            // Both hands on the line, eyes up.
            if(!Toys.IsValidIndex(A.Group))continue;const auto X0=Sail(Toys[A.Group],Time);const V D=X0.At-Feet;Yaw=Turned(D);Q=Act(EAct::Idle,Time,I);const double Pull=6*FMath::Sin(Time*1.7)*X0.Up;Clay::Fleet::Hands(Q,*L,V(17,-8,104-Pull)*K,V(24,7,114+Pull)*K);Q[HeadPitch]-=float(10+18*X0.Up);Q[Mirth]=1;break;
        }
        case EDuty::Till:Q=Act(Pick({EAct::Serve,EAct::Type,EAct::Serve,EAct::Shake},I,Time,8),Time,I);if(Now.Festival==BeerFest&&(Q.Right==EHold::Tea||Q.Right==EHold::Coffee))Q.Right=EHold::Beer;break;
        case EDuty::Mixer:Q=Act(Show.Band?EAct::Type:Pick({EAct::Phone,EAct::Type,EAct::Check},I,Time,9),Time,I);if(Show.Playing)Q[HeadPitch]+=float(4*FMath::Abs(FMath::Sin(Beat*.5*PI)));break;
        case EDuty::Hammer:case EDuty::Drill:Q=Act(A.Duty==EDuty::Hammer?EAct::Hammer:EAct::Drill,Time,I);break;
        case EDuty::Foreman:Q=Act(Pick({EAct::Check,EAct::Point,EAct::Check,EAct::Phone},I,Time,7),Time,I);break;
        case EDuty::Tour:case EDuty::Carry:case EDuty::Waiter:case EDuty::Sweep:
        {
            // To the other end and back, with a rest in between.
            if(A.Way.Num()<2)break;double Long=0;for(int J=1;J<A.Way.Num();++J)Long+=FMath::Max(1.,V::Dist2D(A.Way[J-1],A.Way[J]));const double Pace=A.Duty==EDuty::Sweep?20:A.Duty==EDuty::Tour?84:112,Rest=A.Duty==EDuty::Sweep?.5:A.Duty==EDuty::Tour?9:3.2,Leg=Long/Pace,Lap=2*(Leg+Rest);double T=FMath::Fmod(Time+A.Group*Lap*.37+Dice(I,4)*9,Lap);
            const bool Home=T>=Leg+Rest;if(Home)T-=Leg+Rest;const bool Moves=T<Leg;const double Gone=FMath::Min(T,Leg)/Leg,Along=Home?1-Gone:Gone;
            V D=V::ForwardVector;double Left=Along*Long;for(int J=1;J<A.Way.Num();++J){const double Piece=FMath::Max(1.,V::Dist2D(A.Way[J-1],A.Way[J]));if(Left<=Piece||J+1==A.Way.Num()){Feet=FMath::Lerp(A.Way[J-1],A.Way[J],FMath::Min(1.,Left/Piece));D=A.Way[J]-A.Way[J-1];break;}Left-=Piece;}
            const double Soil=Clay::Roads::Relief(0).At(P(Feet.X,Feet.Y)/Unit);Feet.Z=A.Way.Num()>2&&A.Duty==EDuty::Carry?FMath::Max(Soil,Feet.Z):Soil;                       // over the gangway onto the stage
            const double To=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X))+(Home?180:0);Yaw=To+(Moves?0:180*FMath::SmoothStep(.35,.85,(T-Leg)/Rest));
            if(A.Duty==EDuty::Sweep){Q=Act(EAct::Sweep,Time,I);Yaw=To+24*FMath::Sin(Time*.4);break;}
            if(Moves)Q=Walk(T*Pace/K/StrideAt(Pace/K,L->Legs).Length,Pace/K);
            else Q=A.Duty==EDuty::Tour?Act(Pick({EAct::Photo,EAct::LookAround,EAct::Point,EAct::Sip},I,Time,4),Time,I):Act(EAct::Idle,Time,I);
            if(A.Duty==EDuty::Tour&&!Moves)Yaw=To+90;
            if(A.Duty==EDuty::Carry&&!Home)CopyArms(Q,Act(Moves?EAct::Carry:EAct::Stack,Time,I));
            if(A.Duty==EDuty::Waiter&&!Home){Clay::Fleet::Hands(Q,*L,V(24,-13,100)*K,V(26,13,100)*K);Q.Right=EHold::Tray;}
            break;
        }
        default:Q=Act(Pick({EAct::Chat,EAct::Listen,EAct::LookAround,EAct::Sip},I,Time,6),Time,I);if(A.Thing==EHold::Case){FLook Bare;Bare.Only=EHold::Case;Bare[ESlot::Thing]=A.Look[ESlot::Thing];Crowd->Show(UIslandCrowd::Extra(Everybody+1,I),Bare,FPose(),FTransform(FRotator(0,Yaw+40,0),Feet+FRotator(0,Yaw,0).RotateVector(V(12,42,0))));}else if(A.Thing!=EHold::None)Burden(Q,*L,A.Thing,false);break;
        }
        if(Whole<=.01||(Path&&FVector::Dist2D(Feet,Captain.LookAt)>Captain.LensReach*1.15))continue;
        if(X.Lies)X.Root.SetScale3D(V(FMath::SmoothStep(0.,1.,A.Size)*Whole));else X.Root=FTransform(FRotator(0,Yaw,0),Feet,V(FMath::SmoothStep(0.,1.,A.Size)*Whole));Crowd->Show(UIslandCrowd::Extra(Everybody,I),*L,Q,X.Root);++Drawn;
    }
    Snap=false;Acting+=((FPlatformTime::Seconds()-Began)*1000.-Acting)*.05;
}
#if TIDE_TOOLS
// Tide.FairGuests: the real guests at the festival and where they are in the picture, 0..1. For a mouse that wants to meet one.
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "TideIsland.h"
#include "GameFramework/PlayerController.h"
void UIslandFair::Meet()const
{
    auto* PC=Scene()->GetWorld()->GetFirstPlayerController();if(!PC)return;int Wide=1,High=1,Heads=0;PC->GetViewportSize(Wide,High);
    for(const auto& X:Hosted)for(int I=0;I<X.Value.Num();++I)if(Parts.IsValidIndex(X.Value[I]))
    {
        const auto& A=Parts[X.Value[I]];FVector2D At(-1,-1);PC->ProjectWorldLocationToScreen(A.At+FVector(0,0,120),At);++Heads;
        UE_LOG(LogTideIsland,Display,TEXT("FAIR GUEST %d member %d duty %d there %d size %.1f at %.3f,%.3f"),X.Key,I,int(A.Duty),int(A.Here||A.Own.Tall!=1),A.Size,At.X/Wide,At.Y/High);
    }
    int States[8]={},Near0=0,All=0;for(TActorIterator<AIslandCaptain> It(Scene()->GetWorld());It;++It)for(const auto& Q:It->Game.S.VisitorBook.Guests)if(Q.Island==0){++All;++States[FMath::Clamp(Q.State,0,7)];P Eye;const bool There=Watches(It->Game,Q.Position,Eye);Near0+=There;UE_LOG(LogTideIsland,Display,TEXT("FAIR WATCHES %d: %d size %d state %d place %d need %d until %d room %d last day %d leaves %d at %.2f,%.2f"),int(There),Q.Id,Q.Size,Q.State,Q.Place,Q.Need,Q.Until,Q.Room,Q.LastDay,Q.LeaveAt,Q.Position.X,Q.Position.Y);}
    UE_LOG(LogTideIsland,Display,TEXT("FAIR GUESTS %d parties, %d people, %d parts in the layout. On the island %d parties: idle %d walking %d queue %d inside %d looking %d leaving %d asleep %d, %d of them at the festival"),Hosted.Num(),Heads,Parts.Num(),All,States[0],States[1],States[2],States[3],States[4],States[5],States[6],Near0);
}
static FAutoConsoleCommandWithWorld GFairGuests(TEXT("Tide.FairGuests"),TEXT("Real guests in the crowd of the festival, into the log."),FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Fair)It->Fair->Meet();}));
#endif
