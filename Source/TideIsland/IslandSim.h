#pragma once
#include "IslandData.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandVisitors.h"

namespace Tide
{
struct FMap
{
    static constexpr int Side=64, Size=Side*Side;
    uint32 Drawn=0;                                // another number after every Rebuild
    TArray<uint8> Links, Solid, Cost, Land, Shore; // Shore: the land without the decks people built over the water
    uint32 Shaped=0;                               // LandStamp when Shore was last read
    TArray<int32> Distance;
    TArray<int32> Components;
    mutable TMap<int32,TSharedPtr<TArray<uint16>>> Flows; // walking cost to a goal from everywhere, filled when first asked for
    const TArray<uint16>& Flow(FIntPoint Goal)const;
    static int Id(FIntPoint P){return (P.X+32)*Side+P.Y+32;}
    static bool Inside(FIntPoint P){return P.X>=-31&&P.X<31&&P.Y>=-31&&P.Y<31;}
    static FIntPoint Coords(int N){return {N/Side-32,N%Side-32};}
    bool Walk(FIntPoint P)const{return Inside(P)&&Land[Id(P)]&&!Solid[Id(P)];}
    bool Linked(FIntPoint P)const{return Inside(P)&&Links[Id(P)]!=0;}
    void Rebuild(const FTILand& L,int Day,bool Fresh=false);
    FIntPoint Approach(FIntPoint Target,FIntPoint Origin) const;
    TArray<FIntPoint> Path(FIntPoint A,FIntPoint B, int* OutCost=nullptr) const;
    bool Stand(FVector2D P)const;
};
struct FYield {int Item=-1,Qty=0;};
FYield YieldOf(int Kind); // of places that need no ingredients
constexpr int MostPeople=600; // on one island
int OpensAfter(int Kind); // chapters done before a building can be put up
struct FQuote
{
    int Price=0, Dollars=0, Hours=0, Link=0, Zone=0, Expected=0, Wet=0, Trees=0; // Wet: cells of sea that have to be filled
    FString Issue;
    bool Valid()const{return Issue.IsEmpty();}
};
struct FMedal
{
    const TCHAR* Title;
    const TCHAR* Desc;
    int Goal;
};
extern const FMedal Badges[];
extern const int BadgeCount;
enum class ECommissionState : uint8 {Active,Ready,Claimed,Expired};
ECommissionState CommissionState(const FTICommission& Commission,int Day);
FString CommissionTitle(const FTICommission& Commission);
FString CommissionDetail(const FTICommission& Commission);
FString CommissionStatusText(const FTICommission& Commission,int Day);
struct FPersonalStoryDefinition
{
    int Id,Arc,Stage,Affinity;
    int Item,Quantity,Facility;
    int RewardItem,RewardQuantity,Cash;
    const TCHAR* Title;
    const TCHAR* Request;
    const TCHAR* Thanks;
};
const FPersonalStoryDefinition* PersonalStoryFor(const FTIPerson& Person);
const FPersonalStoryDefinition* PersonalStoryDefinition(int Id);
FString StoryTitle(const FTIPerson& Person);
FString StoryText(const FTIPerson& Person);
enum class ECommunityUse : uint8 {GuestNights,SharedMeals,FactoryDelivery,Ecology,SeaArrival,CoastalCare};
enum class ECommunityProjectState : uint8 {Locked,Supplies,Building,InUse,Complete};
struct FCommunityPhaseDefinition
{
    const TCHAR* Title;
    const TCHAR* Text;
    int Cash,ItemA,QuantityA,ItemB,QuantityB,Hours,Days;
    int Facility,MinimumUse,UseItem;
};
struct FCommunityProjectDefinition
{
    int Id,Island,VistaVariant;
    const TCHAR* Title;
    const TCHAR* Description;
    const TCHAR* Effect;
    int Maintenance;
    ECommunityUse Use;
    FCommunityPhaseDefinition Phases[3];
};
const FCommunityProjectDefinition* CommunityProjectDefinition(int Id);
const FCommunityPhaseDefinition* CommunityProjectPhase(const FTICommunityProject& Project);
struct FSim
{
    FTISession S;
    FMap Maps[Islands];
    int Revision=0;
    int SceneRevision=0;
    int Updates=0;
    int AlertId=0;
    FString Notice;
    bool GoodNews=false;
    bool NewDay=false, Finale=false, NewEvent=false;
    bool FishingPending=false;
    int FishingIsland=-1;
    TArray<FTideEvent> Recent; // latest events, newest last. Presentation reads them by Serial.
    int EventSerial=0,EmitDepth=0;
    FIntPoint FishingCell=FIntPoint::ZeroValue;
    FTILand& Here(){return S.Lands[S.Local];}
    const FTILand& Here()const{return S.Lands[S.Local];}
    FMap& Map(){return Maps[S.Local];}
    const FMap& Map()const{return Maps[S.Local];}
    void StartGame(int Difficulty=1,int Seed=173,int Background=0);
    void Setup(int Island);
    void Rebuild(FTILand& L,bool Terrain=false);
    bool Restore(const FTISession& Session);
    bool Save(const FString& Slot);
    bool Load(const FString& Slot);
    bool Showcase();
    static bool Valid(const FTISession& Session);
    static FString Summary(const FString& Slot);
    static bool Peek(const FString& Slot,FTISession& State,FString& Stamp,bool& Backup); // reads a save without touching the game
    void Progress(int Minutes);
    void Hour();
    void Sunset();
    void NextMorning();
    int Forecast(int Day) const;
    bool Low()const;
    bool Low(int Island)const;
    FString TimeText()const;
    int Roll(int Max);
    void Report(const FString& Message,bool Success=true);
    bool Fail(const FString& Message){Report(Message,false);return false;}
    void Log(const FString& Text,bool Important=false);
    void Award(int Delta,int Fame=0);
    void Change(int Category,int Amount);
    // Broadcast to every module. Listeners must not add or remove people, places or nodes while reacting.
    double Bonus(EBonus Kind,int A=-1,int Island=-1)const;
    int BagRoom()const; // S.StockMax() plus bonuses
    void Emit(EHappen Kind,int A=-1,int B=0,int Id=0,FIntPoint At=FIntPoint(-99,-99),int Island=-1);
    bool CanPay(int Amount,int Dollars=0);
    void Book(int Category,int Amount);              // the treasury alone. Change also asks how much of it is dollars
    int InterestDue()const;
    int Limit()const;
    bool Bank(int Action);
    bool PurchaseTool(int Which);
    bool Buy(int Resource,int Count);
    bool Sell(int Resource,int Count,bool Warehouse=false);
    bool Transfer(int Item,int Quantity,bool Deposit);
    int Price(int Resource)const;
    int Ask(int Resource)const;
    void RefreshPrices(FTILand& L);
    bool CanHold(int Item,int N)const;
    bool Give(int Item,int N);
    void Pickup(int I,int N,FTILand& L);
    bool Has(int I,int N)const;
    bool Use(int I,int N);
    bool Food(int I);
    void RefreshOrders();
    bool Deliver(int Index);
    int EnergyCost(int Action)const;
    int SkillNext()const;
    bool Harvest(FTIPlace& B,bool WaterOnly=false);
    bool Gather(FTINode& N);
    bool CanCast(FIntPoint P);                       // says why not
    bool Cast(FIntPoint P);
    bool Catch(FIntPoint P,int Rating);
    bool Cook(int Index);
    bool Chat(FTIPerson& R,bool Gift=false);
    void RefreshPersonalStories();
    FString StoryRequirement(const FTIPerson& Person)const;
    bool CanCompletePersonalStory(int PersonId)const;
    bool CompletePersonalStory(int PersonId);
    bool CommunityProjectSite(int Id,FIntPoint& OutCell)const;
    ECommunityProjectState CommunityProjectState(int Id)const;
    FString CommunityProjectRequirement(int Id)const;
    FString CommunityProjectProgressText(int Id)const;
    bool CanFundCommunityProject(int Id)const;
    bool FundCommunityProject(int Id);
    int AdvanceCommunityWorks(FTILand& Land,int CrewBudget);
    void RecordCommunityUse(ECommunityUse Use,int Island,int Quantity,int Item=-1);
    void SettleCommunityProjects();
    bool HasCommunityProject(int Id)const;
    int CommunityStorage(int Island)const;
    void RefreshCommunityEffects();
    int PassengerTripMinutes(int Source)const;
    int Objective()const;
    int MedalProgress(int Index)const;
    bool ChapterReward();
    void CheckBadges();
    void RefreshCommissions();
    bool ClaimCommission(int Id);
    void CommissionProgress(ETICommissionKind Kind,int Island,int Quantity,int Item=-1);
    void SettleCommissions();
    void AddImmigrant(FTILand& L,int Home,int Age=-1,int Parent=0);
    bool MoveHousehold(FTILand& Land,int PersonId,int HouseId);
    bool SettleHouseholds(FTILand& Land);
    void Emigrate(FTILand& L,int Id,bool Died);
    void Assign(FTILand& L);
    void Utilities(FTILand& L);
    static int PowerUse(const FTIPlace& B);
    void UpdateOccupations(FTILand& L);
    void Schedule(FTILand& L);
    void MovePeople(FTILand& L,double Tiles);
    void Produce(FTILand& L,int HourOfDay);
    void ProcessCargo();
    void Retail(FTILand& L);
    void Tours(FTILand& L);
    void Life(FTILand& L);
    void CostsToday(FTILand& L);
    void Development(FTILand& L);
    int PrivatePrice(const FTIPlace& B)const;        // what a company pays for it, or wants for it
    bool Privatise(int Id);                          // sells a running business. From then on it only pays taxes
    bool Nationalise(int Id);
    bool SetBudgetOf(int Id,int Step);               // 0 low, 1 middle, 2 high
    void StartWork(FTILand& L);
    int FreightFee(int Q)const;
    int FreightFee(int Q,int Source)const;
    int Permit(int Island)const;
    bool Travel(int Target);
    bool Dispatch(int Source,int Target,int Item,int N);
    bool Route(int Target,int Item,int Count);
    FQuote Quote(int Kind,FIntPoint P,bool Move=false,int Turn=0,int Self=0)const; // Move: the same rules without the price. Self: a building that is in its own way
    TArray<int> OpenedBy(int Chapter)const;          // buildings that become available when so many chapters are done
    int Locked(int Kind)const;                       // the chapter that opens this building, counted from 1, or 0 when it is open
    bool OpenAll=false;                              // tests and review towns may build anything
    bool Guided=false;                               // the next new game is for somebody who has never played
    FTINation Founded;                               // name and flag for the next new game, empty = as it comes out of the box
    FTIPlace& Add(FTILand& L,int Kind,FIntPoint P,int Style=0,int Turn=0,bool BuiltIn=false);
    static void SetDown(const FTILand& L,FTIPlace& B); // notes which of its cells were sea and how high the lot lies
    bool Build(int K,FIntPoint P,int Style,int Turn);
    bool Paint(FIntPoint P,int Zone,int Style);
    bool LetLot(int K,FIntPoint P,int Style,int Turn);                    // sets a lot aside for whoever wants to open just this
    FTIPlace* Raise(FTILand& L,int K,FIntPoint P,int Style,int Turn);     // starts building, whoever pays
    int Refund(const FTIPlace& B)const;
    bool Relocate(int Id,FIntPoint To,int Turn);   // the whole building, staff and stock included, to another lot
    int MovingFee(const FTIPlace& B)const;
    struct FCost UpgradeCost(const FTIPlace& B)const;
    bool Undo();                                   // takes back the last thing built or moved while the clock stood still
    int Undoable()const;                           // how many steps can still be taken back
    struct FBuilt {int Id=0,Price=0,Dollars=0,Day=0,Minute=0,Turn=0;FIntPoint From=FIntPoint(-99,-99);}; // From is set for a move
    TArray<FBuilt> History;                        // not saved
    bool SellBuilding(int Id);
    bool Improve(int Id);
    bool Toggle(int Id);
    bool SetJobs(int Id,int Delta);
    int BatchesFor(const FTIPlace& B) const;
    void PriceEffects(FTILand& L);
};
bool Business(const FTIPlace& B);                          // something a company could run
int Settle(FSim& G,FTILand& L,int Count);                  // people come off a boat to stay
}


