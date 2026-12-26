#pragma once
#include "CoreMinimal.h"
#include "Components/SkyLightComponent.h"
#include "IslandMood.generated.h"

class UTextureCube;

namespace Tide
{
// One moment of the day written as light. Colours are linear and carry their own brightness:
// a lit surface shows about pigment * (Key * facing * shadow + ambient).
struct FMood
{
    FVector Toward=FVector(.5,.5,.7);         // direction towards the sun or moon
    FLinearColor Key=FLinearColor::White;     // sun or moon on a white card that faces it
    FLinearColor Top=FLinearColor::Gray;      // ambient light from the sky
    FLinearColor Side=FLinearColor::Gray;     // ambient light from the horizon
    FLinearColor Under=FLinearColor::Gray;    // light thrown back by the ground
    FLinearColor Glow=FLinearColor::Black;    // extra ambient from the side the key light stands on
    FLinearColor Haze=FLinearColor::White;    // horizon colour, alpha is how thick the air is
    FLinearColor Glare=FLinearColor::White;   // haze towards the key light, alpha is its strength
    FLinearColor Zenith=FLinearColor::Blue;   // top of the sky, alpha is the stars
    FLinearColor Sea=FLinearColor::White;     // tint of the water, alpha is the glitter
    FLinearColor Lift=FLinearColor::Black;    // cool light in the deepest shade
    FLinearColor Gain=FLinearColor::White;    // final tint, alpha is saturation
    FLinearColor Shade=FLinearColor::Gray;    // what a cloud shadow leaves of the key light, alpha is its strength
    float Mist=0,Heat=0,Wet=0,Lamps=0,Night=0,Sun=1,Cover=.4f,Soft=1.f,Wind=.7f,Punch=.22f;
    float Rain=0;                             // what falls now. Wet is what lies there already
};
// Skies beyond the weather of the day: the typhoon, the quiet in its eye, the red evening before it comes.
enum ESkies : int {StormSky=100,EyeSky,EveSky};
// Hour runs 6..22. Weather and season change the light but keep the hour readable.
FMood MoodAt(double Hour,int SeasonId,int WeatherId);
FMood StudioMood();
FMood Blend(const FMood& A,const FMood& B,float T);
}

// Ambient light painted by hand: three colours up, level and down plus a lean towards the key light.
// Every lit material receives it, no emissive tricks needed.
UCLASS()
class UIslandSky : public USkyLightComponent
{
    GENERATED_BODY()
public:
    UIslandSky(const FObjectInitializer& Init);
    void Prepare();
    void Paint(const Tide::FMood& Mood);
private:
    UPROPERTY(Transient) TObjectPtr<UTextureCube> Mirror;
};
