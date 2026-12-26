#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// The island group chat on the phone, and fresh messages that pop up over the world.
namespace Harbor
{
struct FScreen {double X=0,Y=0,W=0,H=0;}; // the lit part of the phone
FScreen PhoneApp(AHarborHUD& UI,uint32 Paint);                                        // phone body with one app filling the screen
void PhoneHeader(AHarborHUD& UI,const FScreen& S,const FString& Title,uint32 Paint);  // status bar, title and the way back. Draw it after the content
bool ChatCommand(AIslandCaptain& P,FName Id,int A,int B);
bool ChatPages(AHarborHUD& UI,EPage Page);
void ChatBanner(AHarborHUD& UI);
void ChatTick(AIslandCaptain& P,float Dt); // people keep typing while the phone is open
}
