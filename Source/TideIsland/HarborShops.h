#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
struct FTILand;
struct FTIReview;
struct FTIPlace;
struct FTIShop;
enum class EPage : uint8;
namespace Tide {struct FSim;}

// Everything about running shops that is shown on screen: the shop page, reviews, the evening report and signs over the doors.
namespace Harbor
{
// A button that leads straight to where a problem gets fixed.
struct FFix {FString Label;FName Id;int A=0,B=0;};
struct FAlert {int Icon=0;FString Text;FFix Fix;int Weight=0;bool Bad=true,Common=false;}; // Common: one of the EMatter things, see HarborAdvice
struct FShopState {FString Text;uint32 Back=0xecf1f4,Fore=0x5f707b;int Weight=0;}; // Weight from 40 up: somebody should look at it
FShopState ShopState(const Tide::FSim& G,const FTILand& L,const FTIPlace& B,const FTIShop& Shop);
bool ShopCommand(AIslandCaptain& P,FName Id,int A,int B);
bool ShopPages(AHarborHUD& UI,EPage Page);
void ShopSigns(AHarborHUD& UI);
TArray<FAlert> Alerts(const Tide::FSim& G); // what needs the boss right now, most urgent first
FFix FixFor(const Tide::FSim& G,int Moment,int Need,int Place); // for an EMoment complaint
FString GripeText(int Moment,int Need,int Kind);
double Nice(double Top); // a round number for the top of an axis
void Column(AHarborHUD& UI,double CX,double Base,double Width,double Tall,uint32 Tint,double Alpha=1); // stands on its baseline, or hangs from it
void DrawReview(AHarborHUD& UI,const FTIReview& Post,double X,double Y,double Width,double Height,bool Answer);
}
