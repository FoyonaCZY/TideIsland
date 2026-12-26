#pragma once
#include "CoreMinimal.h"
#include "Containers/CircularQueue.h"
#include <atomic>

// The mixing desk. No UObject and no engine audio in here: the game thread posts sounds and moves faders, the sound thread
// asks for samples. The bank never changes once the desk has it, so both may read it. A test renders a whole evening from it
// without a sound card.
namespace Tide::Sound
{
constexpr int Rate=44100;
constexpr int VoiceSlots=40,VoiceLimit=28;        // slots beyond the limit are for voices that are just being faded out
enum class EBus : uint8 {Air,Town,Hand,Count};    // what is always there, what happens in the town, what the hand does on the screen
struct FPcm {TArray<int16> Samples;int Channels=1,Frames=0;double Seconds()const{return double(Frames)/Rate;}};
struct FShot                                      // one sound, once
{
    int Clip=-1;EBus Bus=EBus::Town;
    float Gain=1,Pan=0,To=0,Pitch=1,Delay=0,Low=0; // moves from Pan to To while it plays, -1 left, 1 right. Delay in seconds. Low: low-pass in Hz, 0 = open
};
struct FLevel {float Gain=0,Pan=0,Pitch=1,Low=0,Glide=1;EBus Bus=EBus::Air;}; // of a loop. Glide: about how many seconds it takes to get there
class FDesk
{
public:
    FDesk(TArray<FPcm>&& Clips,int Loops);        // the first clips are the loops, each has a place of its own on the desk
    const TArray<FPcm> Bank;
    // Game thread
    void Shoot(const FShot& Shot);
    void Loop(int Clip,const FLevel& Level);
    void Faders(float Air,float Town,float Hand,float Shut); // Shut: 0 out in the open, 1 behind a page
    // Sound thread. Stereo, interleaved, never louder than Ceiling
    void Render(float* Out,int Frames);
    static constexpr float Ceiling=.89f;
    // What it has been doing, for reviews and tests
    std::atomic<int> Voices{0},Most{0},Running{0},Dropped{0};
    std::atomic<float> Peak{0},Squeezed{1};       // loudest sample and the strongest push of the limiter since somebody reset them
private:
    static constexpr int Block=256,Look=220,Ahead=128; // the limiter sees 5 ms ahead. Ahead: sounds that wait for their moment
    struct FAim {std::atomic<float> Gain{0},Pan{0},Pitch{1},Low{0},Glide{1};std::atomic<int> Bus{0};};
    struct FSpot {float L=0,R=0,Side=0;};
    struct FVoice {int Clip=-1,Wait=0;EBus Bus=EBus::Town;double At=0;float Gain=0,Pan=0,To=0,Pitch=1,Low=0;FSpot Now;float Z[2]={0,0};bool Going=false,Fresh=true;uint32 Born=0;};
    struct FTurn {double At=0;float Gain=0,Pan=0,Pitch=1,Low=0;float Z[2]={0,0};};
    struct FLimit
    {
        float Line[Look*2]={},Need[Look]={},Env[Look]={};int Queue[Look+1]={},Head=0,Tail=0,At=0;int64 Count=0;float Env0=1;double Sum=Look;
        FLimit(){for(int I=0;I<Look;++I)Env[I]=Need[I]=1;}
        float Run(float* Frames,int N,float Top);
    };
    static FSpot Spot(float Gain,float Pan);
    static bool Pull(const FPcm& Clip,double& At,double Step,bool Round,const FSpot& From,const FSpot& To,float Low,float* Z,float* Bus,int N);
    struct FWait {FShot Shot;int Frames=0;};
    void Place(const FShot& Shot,int Wait);
    void Step(float* Out,int N);
    TCircularQueue<FShot> Posted{512};
    TUniquePtr<FAim[]> Aims;
    TArray<FTurn> Turns;
    FVoice Slots[VoiceSlots];
    FWait Waiting[Ahead];int Queued=0;
    std::atomic<float> Want[4]={0,0,0,0};
    float Have[4]={0,0,0,0},Wall[4]={0,0,0,0};
    FLimit World,All;
    uint32 Births=0;
};
}
