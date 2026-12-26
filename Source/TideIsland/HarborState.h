#pragma once
#include "HarborHUD.h"
#include "HarborKit.h"

// What the pages of state have in common: a row of notches to set a rate, a line of the last weeks, faces, small facts.
namespace Harbor
{
constexpr int FactionFaces[6]={1,3,35,21,6,118};
constexpr int EnvoyFaces[5]={46,51,117,85,37};
constexpr int FanFace=101;
// A rate on a track of notches. Every notch can be pressed and sends Id,A,First+i*Step.
void Notches(AHarborHUD& UI,double X,double Y,double W,int First,int Last,int Step,int Value,FName Id,int A,uint32 Tint=Sea,bool Able=true);
// A line through the last days, newest value first in the list and last on the right. Shows the value under the pointer.
void Trail(AHarborHUD& UI,double X,double Y,double W,double H,const TArray<int32>& Newest,uint32 Tint,double Scale=1,const TCHAR* Unit=TEXT(""),int Decimals=0,const TArray<int32>* Second=nullptr);
double Fact(AHarborHUD& UI,double X,double Y,double W,int Icon,const FString& Label,const FString& Value,uint32 Tint=Ink); // one line, returns its height
void Pips(AHarborHUD& UI,double X,double Y,int Level,int Most=5);
uint32 GoodBad(double V);                     // Pine above zero, Brick below, Muted at zero
FString Dollars(int Tens);                    // $1,230, from tens
FString DollarSwing(int Tens);
void Pocket(AHarborHUD& UI,double X,double Y,double W,double H,int Icon,const FString& Label,const FString& Value,const FString& Change,double Way,uint32 Ground=Fresh);
}
