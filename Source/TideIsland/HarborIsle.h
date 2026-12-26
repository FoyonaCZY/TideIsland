#pragma once
#include "CoreMinimal.h"

class AHarborHUD;
class UTexture2D;
struct FTISession;

// A whole island in one small picture, seen from above: the real coast, streets, roofs, fields and trees, painted once and
// painted again when the town has changed. North is up, as on the map page.
namespace Harbor
{
UTexture2D* IslePicture(AHarborHUD& UI,int Island);
void DrawIsle(AHarborHUD& UI,int Island,double CX,double CY,double Size,double Alpha=1);
FVector2D IslePoint(int Island,FVector2D Tile,double CX,double CY,double Size); // where a tile lies in the drawing
UTexture2D* IsleThen(AHarborHUD& UI,const FTISession& Then,int Island,uint32 Key); // the same from a save, for saves without a photograph
UTexture2D* RoundedPicture(AHarborHUD& UI,const FString& File,double Radius,bool* Coming=nullptr); // an image file with round corners, radius in its own pixels. One is read per frame, Coming says it is not its turn yet
void ForgetPicture(AHarborHUD& UI,const FString& File);                            // the file has changed
const TArray<FVector2D>& IsleCoast(int Island);                                 // a line in the shallows all around, in tiles
UTexture2D* SeaPicture(AHarborHUD& UI,int Wide,int Tall,double Radius);        // open water with rounded corners, in logical pixels
}
