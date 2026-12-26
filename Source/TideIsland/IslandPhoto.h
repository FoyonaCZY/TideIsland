#pragma once
#include "CoreMinimal.h"
#include "IslandPhoto.generated.h"

// Photos: what is in the frame, what it is worth, and what the island has to say about it.
USTRUCT()
struct FTIPhoto
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Minute=0;
    UPROPERTY() int32 Subject=0;  // Tide::ESubject
    UPROPERTY() int32 Info=0;     // building kind or person id
    UPROPERTY() int32 Mood=0;     // Tide::ELightMood
    UPROPERTY() int32 People=0;
    UPROPERTY() int32 Score=0;
    UPROPERTY() int32 Likes=0;
    UPROPERTY() int32 Fame=0;
    UPROPERTY() int32 Line=0;     // which wording
    UPROPERTY() bool Posted=false;
    UPROPERTY() FString Name;     // of a person, kept in case they move away
    UPROPERTY() FString File;     // in Saved/Photos
};
USTRUCT()
struct FTIAlbum
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Next=1;
    UPROPERTY() int32 PostDay=0;
    UPROPERTY() int32 PostedToday=0;
    UPROPERTY() int32 BestLikes=0;
    UPROPERTY() int32 Posted=0;
    UPROPERTY() TArray<FTIPhoto> Photos; // newest first
};
namespace Tide
{
struct FSim;
enum ESubject : int { SubNothing, SubShop, SubLandmark, SubFood, SubPerson, SubCrowd, SubCat, SubSea, SubFlowers, SubHome, SubStreet, SubFarm, CountSubjects };
enum ELightMood : int { LightPlain, LightDawn, LightGolden, LightNight, LightRain, LightSnow, LightStorm, LightFireworks, CountLights };
constexpr int AlbumSize=40,PostsADay=2;
struct FShotItem {int Subject=0,Info=0;double U=0,V=0,Big=0,Worth=0;FString Name;}; // U, V from -1 to 1 across the frame, Big its share of the frame's width
struct FShot
{
    TArray<FShotItem> Items;int Main=-1,People=0;bool Sea=false;
    double CrowdU=0,CrowdV=0,CrowdWide=1;                   // where the people are and how far apart
    int Mood=LightPlain,Theme=0;bool OnTheme=false,Stale=false;
    int Focus=0,Frame=0,Light=0,Life=0,Bonus=0,Score=0;     // 40, 25, 20, 10, 15 at best
};
int LightNow(const FSim& G);
extern const TCHAR* LightNames[CountLights];
int PhotoTheme(const FSim& G);                 // what people want to see today
const TCHAR* ThemeText(int Theme);
int InterestOf(int Kind,int& Subject);         // how much a building gives a picture, and as what
void Judge(const FSim& G,FShot& Shot);
FTIPhoto& KeepPhoto(FSim& G,const FShot& Shot,const FString& File);
bool PostPhoto(FSim& G,int Id);
bool DropPhoto(FSim& G,int Id);
FString PhotoCaption(const FTIPhoto& Photo);
struct FRemark {int Person=0,Face=0;FString Name,Text;};
TArray<FRemark> Remarks(const FSim& G,const FTIPhoto& Photo);
}
