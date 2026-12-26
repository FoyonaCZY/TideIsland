#pragma once
#include "CoreMinimal.h"
#include "IslandSurf.h"

struct FTIPlace;
namespace Tide
{
struct FSim;
// What the boss does with their own hands on the big days. Pure rules, no drawing. Lives with the captain, never in a save.
enum EPartyGame : int { GameNone, GameLights, GamePack, GameDesk, GameFire, GameSurf };
struct FPartyNote {enum EKind {Good,Great,Bad,Say} Kind=Good;double Born=0;FVector2D At=FVector2D::ZeroVector;int Value=0;FString Text;};

// Double Twelve: every parcel gets a box of the right size, and paper around what breaks.
struct FPackThing {const TCHAR* Label;int Product;int Size;bool Breaks;}; // Size 0 small, 1 medium, 2 large
extern const FPackThing PackThings[11];
struct FPackJob {int Thing=0;bool Hurry=false;double Born=0;};
struct FPackGame
{
    static constexpr int Room=6;                     // waiting on the belt
    TArray<FPackJob> Belt;FPackJob Now;bool Busy=false,Wrapped=false;
    int Box=-1,Result=0;double Since=0,Closing=0,Stuck=0,Next=.4; // Closing: seconds left until the table is free. Result of the last box: 1 right, 2 too big, 3 broken
    int Packed=0,Big=0,Broken=0,Fallen=0,Fast=0;
};
// National Day: who sleeps where. Six rooms, three nights, one queue.
struct FDeskRoom {const TCHAR* Label;int Beds;int View;int Who[3];}; // View 0 plain, 1 sea, 2 quiet. Who: index of the booking, -1 free
struct FDeskGuest {int Look=0,Party=1,From=0,Nights=1,Wish=0;double Patience=16,Left=16,Born=0;int Room=-1;double Gone=-1;};
struct FDeskGame
{
    TArray<FDeskRoom> Rooms;TArray<FDeskGuest> Guests;TArray<int> Queue; // Queue: who has not reached the desk yet
    int Hand[3]={-1,-1,-1};int Chosen=0,Row=0;                             // at the desk, the one being served, the row the keys are on
    int Pleased=0,Wishes=0,Lost=0,Placed=0;
    bool Fits(const FDeskGuest& Guest,int Room)const;
    int Filled()const{int N=0;for(const auto& R:Rooms)for(int Who:R.Who)N+=Who>=0;return N;}
};
// New Year: a rocket reaches its ring, that is the moment.
struct FFireShot {double At=0;FVector2D P=FVector2D::ZeroVector;int Lane=0;bool Large=false;int State=0;double Done=0;}; // P: 0..1 across the sky. State 0 on its way, 1 perfect, 2 good, 3 missed
struct FFireGame {static constexpr double Midnight=40;TArray<FFireShot> Shots;int Perfect=0,Fine=0,Missed=0,Early=0;};
// Music festival: keep the light on whoever sings, change colour when the crowd shouts for one.
struct FLightGame
{
    static constexpr double Radius=.21;
    FVector2D Singer=FVector2D::ZeroVector,Lamp=FVector2D(0,0);        // stage, -1..1 and -.4...4
    int Paint=0,Ask=-1;double Asked=0,NextAsk=5,Cheer=.35,Lit=0,Gone=0;
    int Calls=0,Right=0;
};
struct FParty
{
    static constexpr double CountIn=3;
    int Game=GameNone,Stage=0,Festival=-1,Place=0;    // Stage 0 off, 1 counting in, 2 playing, 3 finished
    double Clock=0,Length=60,Shake=0;
    int Combo=0,Best=0,Score=0;
    TArray<FPartyNote> Notes;FRandomStream Dice;
    FPackGame Pack;FDeskGame Desk;FFireGame Fire;FLightGame Lights;FSurfGame Surf;
    bool Busy()const{return Stage==1||Stage==2;}
    double Left()const{return FMath::Max(0.,Length-Clock);}
    int Stars()const;
    void Tick(double Dt,FVector2D Aim);               // Aim: where the lamp should go, stage coordinates
    bool Wrap();bool Close(int Size);                 // parcels
    bool Assign(int Room);void Turn(int Hand);void Refuse(); // front desk
    bool Burst(int Lane);bool Burst(FVector2D At);    // fireworks, by number or by hand
    bool Colour(int Which);                           // lights
    void Setup(int Kind,int Seed);
private:
    void Note(FPartyNote::EKind Kind,const FString& Text,FVector2D At=FVector2D::ZeroVector,int Value=0){Notes.Add({Kind,Clock,At,Value,Text});}
    void Right(int Points);void Slip();
    int Settle(FFireShot& Shot);
    void SurfSetup();void SurfLay();void SurfTick(double Dt);void SurfStep(double Dt);void SurfSpill(ESpill Why);void SurfOver();double SurfWorth(int Kind,double Points); // IslandSurf.cpp
};
struct FPartyInfo {int Game;const TCHAR* Title;const TCHAR* Invite;const TCHAR* Verb;const TCHAR* How;};
const FPartyInfo& PartyOf(int Festival);              // the game that belongs to a festival. Game may be GameNone: a run, a contest or a delivery from elsewhere
FString PartyIssue(const FSim& G);                    // why it cannot start now, empty when it can
bool OpenParty(FSim& G,FParty& R);
struct FPartyPay {int Yuan=0,Fame=0;};
FPartyPay CloseParty(FSim& G,FParty& R);
FPartyPay PartyReward(FSim& G,int Festival,int Stars,int Yuan); // shared with the games that live elsewhere
bool PartyPlayed(const FSim& G);                      // the boss has done their bit today
}
