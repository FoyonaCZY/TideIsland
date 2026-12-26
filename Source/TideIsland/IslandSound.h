#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "IslandSfx.h"
#include "IslandSoundDesk.h"
#include "IslandSound.generated.h"
class AIslandCaptain;
class UAudioComponent;
class UIslandMix;
namespace Tide {struct FSim;struct FSurfCue;struct FTideEvent;}
// Small sounds of the fishing rod. They may follow each other quickly.
enum class EFishCue : uint8 {Whoosh,Plop,Tick,Bite,Splash,Heavy,Creak,Snap};
// Where something is in the picture, for the ear.
struct FHeard {float Gain=0,Pan=0,Low=0;};

// The sound of the game. The clips are real recordings (Content/Audio/README.md), Tide::Sound::FDesk mixes them.
//   IslandSoundDesk.cpp   the mixer: loops, one-shots, the low-pass behind a page, the limiter. No engine objects, runs in tests
//   IslandSound.cpp       bank, the ear at the camera, everything the hand does on the screen
//   IslandSoundEvents.cpp what happens on the island, fireworks
//   IslandSoundGames.cpp  the counter, the deliveries, the run, the games of the big days
//   IslandSoundscape.cpp  the island around the camera: up to six loops with a place, sea and weather everywhere, single sounds
UCLASS()
class TIDEISLAND_API UIslandSound : public UObject
{
    GENERATED_BODY()
public:
    void Start(AIslandCaptain* Captain);
    void Update(AIslandCaptain& Captain,float Dt);
    void Stop();
    void Play(int I,float Gain=1.f);                                            // one of ESfx
    void Cue(EFishCue What,float Gain=1.f,float Pitch=1.f);
    void Thunder(double In);                                                    // the lightning says when
    void Gull(){NextGull=FMath::Min(NextGull,Clock);}                           // one of them is up to something

    // The effects say when their picture shows: something happened, a shell goes up, coins jump out of a door
    void Hear(AIslandCaptain& Captain,const Tide::FTideEvent& Event);
    void Rocket(const FVector& From,const FVector& Top,double Delay,double Climb,int Type,double Size);
    void Clink(const FVector& From,int Coins,double In);
    void Surf(const Tide::FSurfCue& Cue);                                       // the surfing contest

    // For everybody who has a sound of their own. A clip, or Any(first take, number of takes)
    void Afar(int Clip,const FVector& World,float Close0,float Far,float Pitch=1,float Delay=0); // carries over the whole island, duller from a distance
    void Lines(AIslandCaptain& Captain);                         // aeroplanes, big ships and the rocket
    int NoiseSeen=-1;
    void Shoot(int Clip,float Gain,float Pitch=1,float Delay=0,Tide::Sound::EBus Bus=Tide::Sound::EBus::Hand,float Pan=0,float To=0,float Low=0);
    bool ShootAt(int Clip,const FVector& World,float Gain,float Pitch=1,float Delay=0,Tide::Sound::EBus Bus=Tide::Sound::EBus::Town); // in the town. False when nobody can hear it
    int Any(int First,int Takes);                                               // not the take of last time
    float Vary(float By=.04f){return 1.f+Dice.FRandRange(-By,By);}
    FHeard Heard(const FVector& World)const;
    static FVector Square(const Tide::FSim& G,int Festival);                    // where everybody is on a big day
    static UIslandSound* Live();                                                // for those who do not know the captain

    TSharedPtr<Tide::Sound::FDesk,ESPMode::ThreadSafe> Desk;                    // empty until the bank is read, and without a sound card
    static TArray<Tide::Sound::FPcm> ReadBank(TArray<FString>* Broken=nullptr); // from Content/Audio
    double Time()const{return Clock;}
    int Placed()const;                                                          // loops with a place in the picture right now
    TArray<FString>* Diary=nullptr;                                             // a review wants to know what was started when
    double Cost=0,Worst=0;                                                      // ms on the game thread: smoothed, and the slowest frame
private:
    void Listen(const AIslandCaptain& P);                                       // where the ear is
    void Hands(AIslandCaptain& P);                                              // buttons, pages, tabs, money
    void Air(AIslandCaptain& P,double Dt);                                      // everything around the camera
    void Traffic(AIslandCaptain& P);
    void Afterwards(AIslandCaptain& P);
    void Games(AIslandCaptain& P,double Dt);
    bool Mine(int I)const;
    void Mixture(AIslandCaptain& P,double Night,double Gust,double Wet,double Calm);
    void Faders(AIslandCaptain& P);
    UPROPERTY() TObjectPtr<AIslandCaptain> Source;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UIslandMix> Mix;
    TFuture<TSharedPtr<Tide::Sound::FDesk,ESPMode::ThreadSafe>> Loading;
    FRandomStream Dice;
    TArray<double> Last;                                                        // when a sound was last started, by the first take of its family
    TArray<int> Kin,Take;                                                       // the first take of every clip, and the last take used
    FVector Eye=FVector::ZeroVector,Ahead=FVector::ForwardVector,Aside=FVector::RightVector,Focus=FVector::ZeroVector;
    double Slope=.33,Half=2800,Near=1;                                          // half the width of the picture on the ground, in cm. Near: 1 up close, 0 from far above
    // The hand: what the screen looked like when we last heard it
    struct FSeen {int Page=-1,Tab=0,Purse=0,Epoch=-1,Speed=1,Dials=0,Flips=0,Mail=0;} Seen;
    int Asked=-1;
    TSharedPtr<struct FSoundscape> Scape;
    TSharedPtr<struct FPlayed> Played;
    float Fry=0,Surge=0;bool Rolling=false;                                     // the pan in front of us, the wave and the scooter under us
    double Clock=0,Loaded=0,NextGull=22,NextThunder=28,Trip=0;
    double NextGoods=0,NextOoh=0,LastLift=-9,Barrage=0,BarrageAt=0,Applause=0;
    int Foot=0;
};
