#pragma once
#include "CoreMinimal.h"

struct FTISession;
namespace Tide
{
struct FSim;
// How warm it is, and what falls from the sky because of it. Rain or snow is decided here and nowhere else:
// light, air, ground, sound, umbrellas, photographs, what people say and the name of the weather all ask.
int Degrees(int Day,int Weather,bool High);          // the warmest or the coldest hour of a day with this weather
int DegreesNow(const FTISession& S);
enum class EFall : uint8 {Dry,Rain,Snow};
EFall Falls(int Day,int Weather);                    // what a day with this weather brings
bool Raining(const FTISession& S);                   // right now. Not in the eye of a typhoon
bool Snowing(const FTISession& S);
// A day of showers in the wet half of the year is not grey from morning to night: it pours a few times, short, warm and hard, and the sun
// comes back in between. On some days it never quite leaves. In the dry half it rains quietly all day.
struct FShower {double Rain=0,Cloud=0,Wet=0,Bow=0,Steam=0;};     // how hard it falls, how much of the sky is shut, water on the ground, a rainbow, steam from warm asphalt. 0 to 1
FShower ShowerAt(const FTISession& S,double Minute);
bool SnowLies(int SeasonId);                         // it stays cold enough all season for the ground to stay white
const TCHAR* SkyName(int Day,int Weather);           // Sky[], with the right word when the showers come down as snow
int SkyIcon(int Day,int Weather);                    // cell in the icon sheet

// Parasols, awnings and shade sails fold before the wind comes, one house after the other, and open again when it is over.
// House: any number that stays the same for one shop. 0 gives the first of them.
bool Furled(const FSim& G,int Island,uint32 House);
bool CarriedIn(const FSim& G,int Island,uint32 House); // before a typhoon what is light enough goes indoors, some hours after it was folded
int FurlTurn(const FSim& G,int Island);              // another number whenever some house may have changed its mind
}
