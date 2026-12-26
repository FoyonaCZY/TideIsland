#pragma once
#include "CoreMinimal.h"
#include "HarborHUD.h"

// What the words and figures on the screen mean. Every label that has an entry here explains itself under the pointer, and the
// first time a page is opened its labels are gone through one by one.
namespace Harbor
{
struct FTerm {const TCHAR* Name;const TCHAR* Text;int Group;EPage Page;int Tab;};
constexpr int TermGroups=5;
extern const TCHAR* TermGroupNames[TermGroups];
const TArray<FTerm>& AllTerms();
const FTerm* TermOf(const FString& Name);
FString TermValue(const Tide::FSim& G,const FString& Name);      // how it stands right now, empty when it is no figure

// One stop on the way round a page. At: the label to stand beside when it is not the name itself. The rest: how far the frame
// reaches beyond that label, so that the figure or the control next to it is inside.
struct FSpot {const TCHAR* Term;const TCHAR* At=nullptr;double Left=10,Top=9,Right=10,Bottom=9;TArray<TPair<const TCHAR*,const TCHAR*>> Rows;}; // Rows: several things at once, a name and a few words for each
struct FTour
{
    EPage Page;int Tab;const TCHAR* Name;int Icon;
    int Day,Minute;                                            // when the card proposes it, day 0 = never, it only runs when the page is opened
    TArray<FSpot> Spots;
};
const TArray<FTour>& Tours();
int TourAt(EPage Page,int Tab);                                // -1 = this page explains itself
bool TourReady(const Tide::FSim& G,int Tour);                  // is there anything to see on it yet

void NoteLabel(AHarborHUD& UI,const FString& Text,double X,double CY,double Wide,double Size,uint32 Tint,int Align); // from Txt, for every line of text
void Explain(AHarborHUD& UI,const TCHAR* Name,double X,double Y,double W,double H);                                 // a whole area stands for the word
void TermCard(AHarborHUD& UI);                                 // under the pointer, over everything
void TermScreen(AHarborHUD& UI,double X,double Y,double W,double H); // all of them, for the help page
}
