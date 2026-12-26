#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
struct FActionTile;
struct FTISession;
enum class EPage : uint8;

namespace Tide
{
struct FSim;
namespace Clay {struct Batch;}

// Something that just happened in the simulation. Gameplay modules, effects and sound all listen here.
enum class EHappen : uint8
{
    None,
    // hands-on work. A = item, B = quantity, At = cell
    Planted, Watered, Harvested, Gathered, Discovered, Cleaned, Cooked, Ate,
    FishCast, FishCaught, FishLost,
    // money. A = item, B = quantity or amount
    Bought, Sold, Exported, OrderDone, Borrowed, Repaid, WentBroke,
    // town. A = building kind, Id = place id, At = cell
    BuildStarted, BuildDone, Upgraded, Demolished, RoadDone, ProductionDone, ProductionStuck, CargoArrived, ShipLeft, ShipArrived,
    // A = 0 water, 1 power, 2 rubbish, 3 food
    Shortage, StormDamage,
    // people. Id = person id, B = affinity or age
    Talked, Gifted, Befriended, MovedIn, MovedOut, Born, Died, Married, GrewUp, Retired, StoryDone,
    // progress
    LevelUp, Medal, Chapter, CommissionDone, CommunityDone, Travelled, NewDay, NightFall, FestivalStart, FestivalEnd,
    // trade. BoatIn B = people, ShopSale A = product, B = yuan, Id = place, Reviewed A = EMoment, B = stars, Id = review
    BoatIn, ShopSale, Reviewed,
    // Ranked A = new place on the weekly chart, B = the one before. ComboMade A = Tide::ECombo
    Ranked, ComboMade, Trending,
    // somebody is at the door. A = Tide::EDeal, B = the option taken
    DealOpened, Decided,
    // the boss stood in at a counter. A = stars, B = people served, Id = place
    StoodIn,
    // staff. Id = person. WantsOut A = Tide::EWhy. Stayed A = 0 for money, 1 for a talk. Trained B = stars. RestChanged A = policy, B = better than before
    WantsOut, Stayed, Trained, RestChanged,
    // the typhoon. StormNear A = days left, B = odds. StormEye A = 1 it gets quiet, 0 it is back. StormPassed A = Tide::EStormTurn, B = buildings damaged
    StormNear, StormEye, StormPassed,
    // the boss learned something. A = Tide::ELine, B = steps taken in it
    PerkLearned,
    // parcels brought to doors by hand: A = stars, B = parcels, Id = station. After the island run A = 10 + rank
    ErrandDone,
    // a photo went out to the world. A = Tide::ESubject, B = score, Id = photo
    PhotoPosted,
    // the boss did their bit on a festival. A = festival, B = stars
    PartyDone,
    // a regular guest came ashore. A = Tide::ERegular, B = which visit it is, Id = guest
    RegularIn,
    // money. TaxSet A = Tide::ETax, B = value. MoneyPrinted B = tens. Devalued B = course. LevelRaised A = Tide::EService, B = level
    TaxSet, MoneyPrinted, Devalued, LevelRaised,
    // the world outside. ExportSold A = item, B = tens of dollars. DealKept and DealLost A = item, B = country. RightsSold B = days
    ExportSold, DealKept, DealLost, RightsSold,
    // ShipPassed and PlanePassed B = tens of dollars. PlaneLanded and CruiseIn A = country, B = people. RouteOpened A = country
    ShipPassed, PlanePassed, PlaneLanded, CruiseIn, RouteOpened, CableCut, PoacherCaught,
    // politics. A = Tide::EFaction, Id = demand. LawPassed and LawEnded A = Tide::ELaw. Elected A = 1 won, 0 lost, B = percent
    DemandMade, DemandMet, DemandFailed, LawPassed, LawEnded, VoteDay, Elected,
    // EnvoyCame and EnvoyAnswered A = country, B = matter or option
    EnvoyCame, EnvoyAnswered, CouncilHeld,
    // the sea and trouble. Flooded B = cells. FireStarted, FireOut and CrimeDone Id = place. Outbreak B = people ill
    Flooded, ReefChanged, FireStarted, FireOut, CrimeDone, Outbreak, OutbreakOver, BlackOut, LightsBack,
    // little things a country lives off. StampIssued Id = stamp. GameWon A = country
    StampIssued, GameWon, GameLost, RocketUp,
    // business. A = building, FirmOpened B = loan, FirmClosed B = loss. OfferCame A = Tide::EOffer, Id = offer
    FirmOpened, FirmClosed, BankRun, BankFailed, OfferCame,
    Count
};
struct FTideEvent
{
    EHappen Kind=EHappen::None;
    int Island=0,A=-1,B=0,Id=0;
    FIntPoint At=FIntPoint(-99,-99);
    int Day=1,Minute=0,Serial=0;
};

// Numbers any feature may nudge. The simulation asks FSim::Bonus once at the point of use and sums every module.
enum class EBonus : uint8
{
    EnergySave,     // whole points taken off an action's effort. A = action index of FSim::EnergyCost
    WalkSpeed,      // fraction, .1 = 10 percent faster
    HarvestExtra,   // items per hand harvest. A = crop
    GrowthExtra,    // fraction of extra growth when watering. A = crop
    GatherExtra,    // items per gathering. A = item
    SellPrice,      // fraction on hand sales. A = item
    BuyDiscount,    // fraction off purchases. A = item
    BuildDiscount,  // fraction off construction. A = building kind
    CrewHands,      // extra building sites worked per hour
    ProductionExtra,// items per batch of a workplace. A = place id
    VisitorPull,    // visitors per day before cleanliness
    VisitorSpend,   // fraction on tourist income
    MoodGoal,       // points toward every villager's mood
    AffinityGain,   // points per chat or gift
    InterestCut,    // fraction off loan interest
    FishRoom,       // fraction, more forgiving line
    FishLuck,       // points toward rarer fish
    BagRoom,        // extra bag slots
    OnlinePull,     // fraction more parcels ordered
    Demand,         // fraction more people who want to come
    SupplyCost,     // fraction on wholesale prices
    Service,        // fraction on the speed at every counter
    GuestMoney,     // fraction more money in every guest's pocket
    LicenceCut,     // fraction off the quarterly fee
    CounterCalm,    // fraction, wider golden part when the boss stands in
    ReplyLuck,      // percent points when answering a bad review kindly
    TrainingCut,    // fraction off training
    Patience,       // minutes people wait longer in a queue
    MovingCut,      // fraction off moving a building
    UpkeepCut,      // fraction off maintenance
    Count
};

// How a feature shows up on the phone's home screen.
struct FLauncher
{
    int Icon=0;                 // Harbor::EIcon, used when Sheet is empty
    const TCHAR* Sheet=nullptr; // optional sprite sheet stem and cell
    int Cell=0;
    const TCHAR* Label=TEXT("");
    EPage Page=EPage(0);
    int Tab=0,Badge=0;
};

// A gameplay feature that plugs into the simulation, the world and the interface.
// Persistent state belongs in the feature's own USTRUCT inside FTISession. Modules stay stateless.
struct FModule
{
    virtual ~FModule()=default;
    virtual const TCHAR* Id()const=0;

    // Simulation
    virtual void Begin(FSim& G){(void)G;}                     // new game, and saves upgraded from before this feature
    virtual void Hour(FSim& G,int Hour){(void)G;(void)Hour;}
    virtual void Evening(FSim& G){(void)G;}                   // before the day's books close
    virtual void Morning(FSim& G){(void)G;}                   // after the new day has been set up
    virtual void React(FSim& G,const FTideEvent& E){(void)G;(void)E;}
    virtual bool Valid(const FTISession& S)const{(void)S;return true;}
    virtual double Bonus(const FSim& G,EBonus Kind,int A,int Island)const{(void)G;(void)Kind;(void)A;(void)Island;return 0.;}

    // Interaction. Offer world objects through Nearest and identify them with FActionTile::Module/Thing.
    virtual bool Command(AIslandCaptain& P,FName Command,int A,int B){(void)P;(void)Command;(void)A;(void)B;return false;}
    virtual void Nearest(const AIslandCaptain& P,FVector2D Where,FActionTile& Best,double& BestDistance)const{(void)P;(void)Where;(void)Best;(void)BestDistance;}
    virtual FString Prompt(const AIslandCaptain& P,const FActionTile& Target)const{(void)P;(void)Target;return FString();}
    virtual bool Execute(AIslandCaptain& P,const FActionTile& Target){(void)P;(void)Target;return false;}
    virtual void Tick(AIslandCaptain& P,float Dt){(void)P;(void)Dt;}

    // World. Decorate is baked again whenever the town changes, Animate runs at 30 Hz.
    virtual void Decorate(const FSim& G,Clay::Batch& Mesh){(void)G;(void)Mesh;}
    virtual void Animate(AIslandCaptain& P,Clay::Batch& Mesh,double Time){(void)P;(void)Mesh;(void)Time;}
    virtual void Cast(AIslandCaptain& P,double Time){(void)P;(void)Time;} // extra people, shown again every frame through ACoastalScene::Crowd

    // Interface
    virtual void Overlay(AHarborHUD& UI){(void)UI;}           // over every page, below messages and hints
    virtual void Signs(AHarborHUD& UI){(void)UI;}              // drawn over the world while walking or planning
    virtual bool Screen(AHarborHUD& UI,EPage Page){(void)UI;(void)Page;return false;}
    virtual bool Launcher(const FSim& G,FLauncher& Out)const{(void)G;(void)Out;return false;}

    // Item art rendered from real game geometry into Content/Island/<Id>.png, 8 columns of 192 px cells.
    virtual int Sprites()const{return 0;}
    virtual void Sprite(int Index,Clay::Batch& Mesh)const{(void)Index;(void)Mesh;}
};
const TArray<FModule*>& Modules();
FModule* ModuleById(const FString& Id);
int ModuleIndex(const FModule* Module);
// Offer a world object to the pointer or the player. Keeps the closest candidate.
void OfferThing(const FModule& Module,int Thing,FVector2D At,FVector2D Where,FActionTile& Best,double& BestDistance);
}
