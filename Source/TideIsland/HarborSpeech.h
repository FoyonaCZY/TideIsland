#pragma once
#include "HarborKit.h"

// Talking to somebody in the middle of the town: a bubble over their head that is written while they speak, answers along
// the bottom, and a glass heart at the top right that fills. Residents and regular guests use the same pieces.
namespace Harbor
{
struct FSpeech
{
    TArray<FString> Left;                       // sentences still to come
    FString Now;double Since=0;bool Told=false; // Told: this is what happens, nobody says it
    void Say(const AIslandCaptain& P,const FString& Text);  // one sentence
    void Read(const AIslandCaptain& P,const FString& Text); // paragraphs. What stands in quotes from end to end is speech, the rest is told
    bool Turn(AIslandCaptain& P);               // a click: finishes the sentence, or goes on to the next one
    double Typed(const AIslandCaptain& P)const; // letters written so far
    bool Done()const{return Left.IsEmpty();}
};
struct FAnswer {FString Text;FName Id;int A=0,B=0,Icon=-1,Item=-1;FString Under;bool Hot=false;int Product=-1;bool Able=true;};
struct FHeart {double Shown=0;int Value=0,By=0;double Rose=-9;void Follow(const AIslandCaptain& P,int Now);};
FString Bare(const FString& Text);              // without the quotes around a whole sentence
void Bubble(AHarborHUD& UI,FVector2D Mouth,const FSpeech& S,const FString& Name,int Face);
void Answers(AHarborHUD& UI,const FSpeech& S,const TArray<FAnswer>& List);
void HeartGlass(AHarborHUD& UI,double X,double Y,double Size,double Share,double Alpha=1); // fills from the bottom
void HeartPlate(AHarborHUD& UI,FHeart& H,const FString& Word);
void HeartsUp(AHarborHUD& UI,FVector2D Mouth,const FHeart& H);
void Dim(AHarborHUD& UI);                       // the light goes down a little at the top and the bottom
FVector2D MouthAt(AHarborHUD& UI,int Island,FVector2D At,double Height); // kept where a bubble fits above it
void SideView(const AIslandCaptain& P,FVector2D Speaker,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom); // both of them, seen from the side
}
