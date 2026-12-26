#pragma once
#include "CoreMinimal.h"
#include "IslandStamps.generated.h"

// Pictures the president took, with teeth around them and a price in the corner.
USTRUCT()
struct FTIStamp
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Photo=0;
    UPROPERTY() FString File;
    UPROPERTY() int32 Subject=0;          // Tide::ESubject
    UPROPERTY() int32 Info=0;
    UPROPERTY() int32 Mood=0;
    UPROPERTY() int32 Score=0;
    UPROPERTY() int32 Kind=0;             // Tide::EIssue
    UPROPERTY() int32 Worth=0;            // tens of dollars in all
    UPROPERTY() int32 Sold=0;             // of it so far
};
USTRUCT()
struct FTIStamps
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Next=1;
    UPROPERTY() int32 Ready=0;            // the day the press is free again
    UPROPERTY() int32 Upside=0;           // the day of the last mistake
    UPROPERTY() int32 Sets=0;             // a bit per theme that is complete
    UPROPERTY() int32 Earned=0;
    UPROPERTY() TArray<FTIStamp> Issued;  // newest first
};
namespace Tide
{
struct FSim;
enum EIssue : int { IssuePlain, IssueRare, IssueUpside, CountIssues };
enum ETheme : int { ThemeTown, ThemePeople, ThemeNature, ThemeDays, CountThemes };
constexpr int SetSize=4,PressDays=5,UpsideDays=56;
extern const TCHAR* IssueNames[CountIssues];
extern const TCHAR* ThemeNames[CountThemes];
int ThemeOf(int Subject);
int StampWorth(const FSim& G,int Photo,int Kind);            // tens of dollars, 0 = no such picture
FString StampIssue(const FSim& G,int Photo,int Kind);        // why not, empty = fine
FTIStamp* IssueStamp(FSim& G,int Photo,int Kind);
}
