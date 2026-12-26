#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "IslandSoundMix.h"
#include "IslandCaptain.h"
#include "TideIsland.h"
#include "Async/Async.h"
#include "Audio.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

using namespace Tide;
using namespace Tide::Sound;
namespace Tide::Sound::Clips
{
#define TIDE_NAME(Name) TEXT(#Name),
const TCHAR* const Names[Count]={TIDE_LOOPS(TIDE_NAME) TIDE_SHOTS(TIDE_NAME)};
#undef TIDE_NAME
}
namespace
{
TWeakObjectPtr<UIslandSound> Speaker;
double Ease(double From,double To,double X){return FMath::SmoothStep(From,To,X);}
// Pages that leave the town in view and running. The town keeps its full sound behind them.
bool Open(const AIslandCaptain& P)
{
    if(P.Beside())return true;
    switch(P.Page)
    {
    case EPage::Play:case EPage::Plan:case EPage::Build:case EPage::Chat:case EPage::Regular:case EPage::StoryReward:case EPage::Fishing:
    case EPage::Errand:case EPage::Shift:case EPage::Festival:case EPage::Postcard:case EPage::Title:case EPage::Film:return true;
    default:return false;
    }
}
}

int32 UIslandMix::OnGeneratePCMAudio(TArray<uint8>& Out,int32 Samples)
{
    const int Start=Out.Num();Out.AddZeroed(Samples*sizeof(float));
    if(Desk)Desk->Render(reinterpret_cast<float*>(Out.GetData()+Start),Samples/2);
    return Samples;
}
UIslandSound* UIslandSound::Live(){return Speaker.Get();}

// ---- bank
TArray<FPcm> UIslandSound::ReadBank(TArray<FString>* Broken)
{
    TArray<FPcm> Bank;Bank.SetNum(Clips::Count);int64 Total=0;
    for(int I=0;I<Clips::Count;++I)
    {
        TArray<uint8> File;FWaveModInfo Info;FString Error;auto& Clip=Bank[I];
        const FString Path=FPaths::ProjectContentDir()/TEXT("Audio")/(FString(Clips::Names[I])+TEXT(".wav"));
        const bool Fine=FFileHelper::LoadFileToArray(File,*Path)&&Info.ReadWaveInfo(File.GetData(),File.Num(),&Error)&&Info.pChannels&&Info.pSamplesPerSec&&Info.pBitsPerSample&&Info.pFormatTag&&
            (*Info.pChannels==1||*Info.pChannels==2)&&*Info.pSamplesPerSec==Rate&&*Info.pBitsPerSample==16&&*Info.pFormatTag==FWaveModInfo::WAVE_INFO_FORMAT_PCM&&
            Info.SampleDataStart&&Info.SampleDataSize>0&&Info.SampleDataSize%(*Info.pChannels*2)==0&&(Total+=Info.SampleDataSize)<=60ll*1024*1024;
        if(!Fine){UE_LOG(LogTideIsland,Warning,TEXT("Sound missing: %s %s"),*Path,*Error);if(Broken)Broken->Add(Clips::Names[I]);continue;}
        Clip.Channels=*Info.pChannels;Clip.Frames=int(Info.SampleDataSize/(Clip.Channels*2));
        Clip.Samples.SetNumUninitialized(Clip.Frames*Clip.Channels);FMemory::Memcpy(Clip.Samples.GetData(),Info.SampleDataStart,Info.SampleDataSize);
    }
    return Bank;
}
void UIslandSound::Start(AIslandCaptain* Captain)
{
    Stop();if(!Captain||!Captain->GetWorld())return;
    Source=Captain;Speaker=this;Dice.Initialize(1730626);Clock=0;Asked=-1;Seen=FSeen();NextGull=22;NextThunder=28;Loaded=NextGoods=NextOoh=Barrage=BarrageAt=Applause=Trip=0;LastLift=-9;
    Last.Init(-9.,Clips::Count);Take.Init(-1,Clips::Count);Kin.SetNum(Clips::Count);
    for(int I=0;I<Clips::Count;++I)
    {
        const FString Name=Clips::Names[I];const bool Numbered=Name.Len()>2&&Name[Name.Len()-2]=='_'&&FChar::IsDigit(Name[Name.Len()-1]);
        Kin[I]=Numbered&&I&&Name.LeftChop(1)==FString(Clips::Names[I-1]).LeftChop(1)?Kin[I-1]:I;
    }
    if(!Captain->GetWorld()->GetAudioDeviceRaw())return; // -nosound: everything is worked out, nothing is read or played
    Loading=Async(EAsyncExecution::ThreadPool,[]{return MakeShared<FDesk,ESPMode::ThreadSafe>(ReadBank(),int(Clips::Loops)).ToSharedPtr();});
}
void UIslandSound::Stop()
{
    if(Voice){Voice->Stop();Voice->DestroyComponent();}
    Voice=nullptr;Mix=nullptr;Desk.Reset();Loading.Reset();Scape.Reset();Played.Reset();Rolling=false;Source=nullptr;if(Speaker.Get()==this)Speaker=nullptr;
}

// ---- the ear
void UIslandSound::Listen(const AIslandCaptain& P)
{
    const auto At=P.Lens->GetComponentTransform();
    Eye=At.GetLocation();Ahead=At.GetUnitAxis(EAxis::X);Aside=At.GetUnitAxis(EAxis::Y);Focus=P.LookAt;
    Slope=FMath::Max(.05,FMath::Tan(FMath::DegreesToRadians(double(P.Lens->FieldOfView)*.5)));Half=FMath::Max(300.,P.LensReach*Slope);
    // The long lens stands far away, so it is the size of the picture that says how close we are.
    Near=FMath::Clamp(FMath::Pow(1750./Half,1.2),0.,1.25)*(1.-Ease(3800.,7600.,Half));
}
FHeard UIslandSound::Heard(const FVector& World)const
{
    const FVector D=World-Eye;const double Deep=FVector::DotProduct(D,Ahead),X=FVector::DotProduct(D,Aside)/(FMath::Max(150.,Deep)*Slope);
    const double Away=FVector2D::Distance(FVector2D(World),FVector2D(Focus))/Half,Out=FMath::Max(0.,Away-.45);
    FHeard H;H.Pan=float(FMath::Clamp(X*.8,-.92,.92));H.Gain=float(Near/(1.+FMath::Square(Out*1.9)));
    if(Out>.35)H.Low=float(FMath::Max(900.,14000.*FMath::Exp(-1.3*(Out-.35))));
    return H;
}

// ---- one-shots
int UIslandSound::Any(int First,int Takes)
{
    if(Takes<2||!Take.IsValidIndex(First))return First;
    int I=Dice.RandRange(0,Takes-1);if(I==Take[First])I=(I+1)%Takes;
    Take[First]=I;return First+I;
}
void UIslandSound::Shoot(int Clip,float Gain,float Pitch,float Delay,EBus Bus,float Pan,float To,float Low)
{
    if(!Kin.IsValidIndex(Clip)||Gain<.004f)return;
    double& Before=Last[Kin[Clip]];const double When=Clock+Delay;
    if(FMath::Abs(When-Before)<.04)return;            // the same thing twice at once is only louder
    Before=When;if(Desk)Desk->Shoot({Clip,Bus,Gain,Pan,To,Pitch,Delay,Low});
    if(Diary)Diary->Add(FString::Printf(TEXT("%.2f %s %.3f %+.1f"),When,Clips::Names[Clip],Gain,(Pan+To)*.5f));
}
bool UIslandSound::ShootAt(int Clip,const FVector& World,float Gain,float Pitch,float Delay,EBus Bus)
{
    const auto H=Heard(World);if(H.Gain*Gain<.008f)return false;
    Shoot(Clip,Gain*H.Gain,Pitch,Delay,Bus,H.Pan,H.Pan,H.Low);return true;
}
void UIslandSound::Play(int I,float Gain)
{
    if(!Source||Mine(I))return;
    auto& G=Source->Game;const bool Street=Source->Page==EPage::Play;
    switch(I)
    {
    case SfxPress:case SfxCoin:Asked=FMath::Max(Asked,I);break; // what it was is clear at the end of the frame, see Hands
    case SfxStep:
    {
        if(!Street){Shoot(Clips::ui_tick,.10f*Gain,Vary());break;}
        const auto* Lot=G.Here().At(Cell(G.S.Player));const bool Road=Lot&&(IsRoad(Lot->Kind)||Lot->Kind==Court||Lot->Kind==Fountain);
        const int Floor=Lot&&Lot->Kind==Pier?Clips::step_wood_0:Road?Clips::step_road_0:Coast(G.S.Local,G.S.Player)<1.9||(Lot&&Lot->Kind==Beach)?Clips::step_sand_0:Clips::step_grass_0;
        Foot^=1;Shoot(Any(Floor,3),(Floor==Clips::step_road_0?.15f:Floor==Clips::step_wood_0?.13f:.11f)*Gain*Vary(.18f),Vary(.05f),0,EBus::Town,Foot?.07f:-.07f,Foot?.07f:-.07f);break;
    }
    case SfxPlant:Shoot(Any(Clips::soil_0,2),.30f*Gain,Vary());Shoot(Any(Clips::rustle_0,2),.10f*Gain,Vary(),.05f);break;
    case SfxChop:
        if(!Street){Shoot(Any(Clips::hammer_0,3),.34f*Gain,Vary());break;}
        {
            const auto& L=G.Here();int Kind=Tree;double Best=9;
            for(const auto& N:L.Nodes)if(const double D=FVector2D::Distance(Pt(N.Cell),G.S.Player);(N.Kind==Tree||N.Kind==Boulder)&&D<Best){Best=D;Kind=N.Kind;}
            if(Kind==Boulder){Shoot(Clips::stone,.42f*Gain,Vary());Shoot(Clips::stone,.34f*Gain,Vary(),.30f);}
            else {Shoot(Clips::chop,.36f*Gain,Vary());Shoot(Any(Clips::rustle_0,2),.12f*Gain,.9f,.12f);}
        }
        break;
    case SfxHarvest:Shoot(Any(Clips::rustle_0,2),.22f*Gain,Vary());Shoot(Clips::snap,.24f*Gain,Vary(),.07f);break;
    case SfxSave:Shoot(Clips::ui_switch,.24f*Gain);break;
    case SfxError:Shoot(Clips::ui_deny,.25f*Gain,1.06f);Shoot(Clips::ui_deny,.21f*Gain,.92f,.13f);break;
    case SfxWater:Shoot(Clips::pour,.26f*Gain,Vary());break;
    case SfxTalk:Shoot(Clips::ui_tick,.12f*Gain,.92f);break;
    case SfxStart:Shoot(Clips::horn_two,.30f*Gain,1,.25f,EBus::Town,-.35f,-.35f,1500);break; // the ferry, out in the bay
    case SfxBoat:Shoot(Clips::horn_long,.42f*Gain,1,0,EBus::Town,.2f,.2f,3200);Trip=Clock+6;break;
    case SfxReward:Shoot(Clips::bell_desk,.26f*Gain);Shoot(Clips::clap_few,.16f*Gain,1,.18f);break;
    case SfxSign:Shoot(Clips::pencil,.30f*Gain,1.35f);break;
    case SfxWin:Shoot(Clips::bell_desk,.26f*Gain);Shoot(Any(Clips::cheer_0,2),.22f*Gain,1,.10f);Shoot(Clips::clap_few,.20f*Gain,1,.45f);break;
    case SfxFlop:Shoot(Clips::bell_desk,.20f*Gain,.68f);Shoot(Any(Clips::box_0,3),.24f*Gain,.80f,.10f);break;
    case SfxGo:Shoot(Clips::bell_ready,.26f*Gain);break;
    case SfxDay:Shoot(Clips::till,.20f*Gain);Shoot(Clips::receipt,.22f*Gain,1,.38f);break;
    case SfxBuzz:Shoot(Clips::buzz,.20f*Gain);break;
    case SfxShutter:Shoot(Clips::shutter,.34f*Gain);break;
    case SfxTick:Shoot(Clips::ui_tick,.15f*Gain,Vary(.02f));break;
    case SfxSwitch:Shoot(Clips::ui_switch,.18f*Gain);break;
    default:break;
    }
}
void UIslandSound::Cue(EFishCue What,float Gain,float Pitch)
{
    constexpr EBus B=EBus::Town;if(Source&&Source->Page==EPage::Festival)return;   // the surf has its own, see Games
    switch(What)
    {
    case EFishCue::Whoosh:Shoot(Any(Clips::whip_0,2),.40f*Gain,.86f*Pitch*Vary(),0,B);Shoot(Clips::swish,.24f*Gain,Pitch,.03f,B);break;
    case EFishCue::Plop:Shoot(Any(Clips::plop_0,2),.34f*Gain,Pitch*Vary(),0,B);break;
    case EFishCue::Tick:Shoot(Clips::reel,.46f*FMath::Pow(Gain,.6f),Pitch*Vary(.03f),0,B);break;
    case EFishCue::Bite:Shoot(Clips::plop_1,.42f*Gain,1.18f*Pitch,0,B);Shoot(Clips::bell_ready,.10f*Gain,1.1f,0,B);break; // the bell on the rod tip
    case EFishCue::Splash:Shoot(Clips::splash_0,.36f*Gain,Pitch*Vary(),0,B);break;
    case EFishCue::Heavy:Shoot(Clips::splash_1,.48f*Gain,Pitch*Vary(),0,B);break;
    case EFishCue::Creak:Shoot(Any(Clips::creak_0,2),.24f*Gain,1.15f*Pitch*Vary(),0,B);break;
    case EFishCue::Snap:Shoot(Clips::crack,.50f*Gain,1.2f*Pitch,0,B);Shoot(Clips::swish,.28f*Gain,1.2f,.02f,B);break;
    }
}
void UIslandSound::Thunder(double In)
{
    // Three seconds are a kilometre: the longer it takes, the duller and quieter it is.
    const float Far=float(FMath::Clamp((In-.3)/3.5,0.,1.));
    Shoot(Any(Clips::thunder_0,3),FMath::Lerp(.95f,.42f,Far),Vary(.06f),float(FMath::Max(0.,In)),EBus::Air,Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),FMath::Lerp(9000.f,900.f,Far));
    NextThunder=Clock+In+Dice.FRandRange(33.f,58.f);
}

// ---- the hand
void UIslandSound::Hands(AIslandCaptain& P)
{
    FSeen Now;Now.Page=int(P.Page);Now.Tab=P.Tab*100+P.Pick;Now.Purse=P.Game.S.Wallet;Now.Epoch=P.Epoch;Now.Speed=P.Speed;Now.Mail=P.Game.S.Group.Unread;
    Now.Dials=P.Volume+P.Ambience*128+P.HudScale*16384+P.Duration*2097152;Now.Flips=int(P.Labels)|int(P.ShowGuide)<<1|int(P.Subtle)<<2|P.Quality<<4;Now.Flips+=P.Qty*1024;
    const FSeen Was=Seen;const int Want=Asked;Seen=Now;Asked=-1;
    if(Was.Page<0||Was.Epoch!=Now.Epoch){Loaded=Clock;return;}       // another island, another game
    const int Cash=Now.Purse-Was.Purse;const auto Before=EPage(Was.Page);
    if(Was.Page!=Now.Page)
    {
        const bool Game=P.Page==EPage::Fishing||P.Page==EPage::Errand||P.Page==EPage::Shift||P.Page==EPage::Festival; // they begin with a sound of their own
        if(P.Page==EPage::Closing||P.Page==EPage::Failure||P.Page==EPage::Ending||P.Page==EPage::Film||Before==EPage::Film||Game){}
        else if(P.Page==EPage::Play||P.Page==EPage::Title){if(Before!=EPage::Closing||Cash==0)Shoot(Clips::ui_close,.15f,Vary(.03f));}
        else if((P.Page==EPage::Plan&&Before==EPage::Build)||(P.Page==EPage::Build&&Before==EPage::Plan))Shoot(Any(Clips::ui_press_0,3),.24f,Vary(.03f));
        else Shoot(Clips::ui_open,.15f,Vary(.03f));
    }
    if(Want>=0)
    {
        if(Cash<0)Shoot(Clips::coins_out,.26f,Vary(.03f));
        else if(Cash>0||Want==SfxCoin)
        {
            // Money comes in: the more, the more coins.
            Shoot(Any(Clips::coins_in_0,3),.26f,Vary(.03f));
            if(Cash>=60){Shoot(Clips::till,.20f);Shoot(Clips::coins_in_2,.22f,.95f,.16f);}
        }
        else if(Was.Page!=Now.Page){}
        else if(Now.Dials!=Was.Dials||Now.Flips/1024!=Was.Flips/1024)Shoot(Clips::ui_tick,.24f,.94f+.12f*float((Now.Dials+Now.Flips/1024)%11)/11.f);
        else if(Now.Flips!=Was.Flips||Now.Speed!=Was.Speed)Shoot(Clips::ui_switch,.18f,Now.Speed>Was.Speed?1.06f:Now.Speed<Was.Speed?.94f:1.f);
        else if(Now.Tab!=Was.Tab)Shoot(Clips::ui_tab,.24f,Vary(.03f));
        else Shoot(Any(Clips::ui_press_0,3),.24f,Vary(.03f));
    }
    if(Now.Mail>Was.Mail&&P.IsPlaying&&P.Page!=EPage::GroupChat&&Clock-Loaded>5.&&Clock-Last[Kin[Clips::buzz]]>9.)Shoot(Clips::buzz,.12f); // somebody wrote. Not for every line of a long talk
}

void UIslandSound::Faders(AIslandCaptain& P)
{
    if(!Desk)return;
    auto Level=[](int Percent){return Percent<=0?0.f:FMath::Pow(Percent*.01f,1.5f)*1.7f;};  // even steps for the ear. 70 percent is 1
    const bool Shut=!Open(P),Still=P.IsPlaying&&P.Speed==0&&!Shut&&P.Page==EPage::Play;
    const float Town=Shut?.55f:Still?.75f:P.IsPlaying?1.f:.8f;
    Desk->Faders(Level(P.Ambience)*Town,Level(P.Volume)*Town,Level(P.Volume),Shut?1.f:0.f);
}
void UIslandSound::Update(AIslandCaptain& Captain,float Dt)
{
    if(Source!=&Captain)return;
    const double Began=FPlatformTime::Seconds();Clock+=FMath::Max(0.f,Dt);
    if(!Desk&&Loading.IsValid()&&Loading.IsReady())
    {
        Desk=Loading.Get();Loading.Reset();Mix=NewObject<UIslandMix>(this);Mix->Desk=Desk;Mix->SetSampleRate(Rate);Mix->NumChannels=2;Mix->Duration=INDEFINITELY_LOOPING_DURATION;
        Mix->bLooping=true;Mix->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;Mix->SoundGroup=SOUNDGROUP_Effects;Mix->Priority=2;
        Voice=NewObject<UAudioComponent>(&Captain);Voice->bAutoActivate=false;Voice->bAutoDestroy=false;Voice->bStopWhenOwnerDestroyed=true;Voice->bAllowSpatialization=false;Voice->bIsUISound=true;
        Voice->RegisterComponentWithWorld(Captain.GetWorld());Voice->SetSound(Mix);
        // The engine takes a few decibels off for headroom (3 on Windows). Our own limiter keeps the headroom, so they come back.
        float Room=0;GConfig->GetFloat(TEXT("Audio"),TEXT("PlatformHeadroomDB"),Room,GEngineIni);Voice->SetVolumeMultiplier(FMath::Pow(10.f,-FMath::Clamp(Room,-12.f,0.f)/20.f));Voice->Play();
        int64 Bytes=0;int Found=0;for(const auto& Clip:Desk->Bank){Bytes+=Clip.Samples.Num()*2ll;Found+=Clip.Frames>0;}
        UE_LOG(LogTideIsland,Display,TEXT("Sound ready: %d of %d recordings, %.1f MB. No music."),Found,int(Clips::Count),Bytes/1048576.);
    }
    Listen(Captain);Hands(Captain);Games(Captain,Dt);Air(Captain,Dt);Lines(Captain);Afterwards(Captain);Faders(Captain);
    const double Ms=(FPlatformTime::Seconds()-Began)*1000.;Cost=FMath::Lerp(Cost,Ms,.05);Worst=FMath::Max(Worst,Ms);
}
