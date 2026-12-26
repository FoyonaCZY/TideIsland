#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
namespace Tide {struct FMood;}

// The film at the start of a new game: who you are, where this is, who the rival is and what you are here for. Four shots in
// the real world of the game, one short line each, any key skips it. The simulation stands still meanwhile and nothing of the
// film is saved. The last shot ends in the walk from the boat (Harbor::Arrive) without a cut.
//   Review: the page Film of the picture harness, "FilmAt" seconds hundredths to jump, "FilmHold" 1 to stop the clock there.
namespace Harbor
{
void StartFilm(AIslandCaptain& P);            // new game, before the walk from the boat
void EndFilm(AIslandCaptain& P);              // over or skipped: on with Harbor::Arrive
bool FilmOn(const AIslandCaptain& P);
bool FilmView(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov); // the camera while it runs
double FilmHour();                            // the hour the light shows, -1 while there is no film
void FilmGrade(Tide::FMood& Mood);            // clearer air and deeper colours than the hour has. Nothing is left of it at the hand-over
double FilmShade();                           // how far shadows reach, in cm, -1 as always
double FilmParty();                           // how loud the beach of the resort is, 0..1
}
