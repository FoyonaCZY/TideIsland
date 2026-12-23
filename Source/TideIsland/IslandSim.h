#pragma once
#include "IslandData.h"

namespace Tide
{
struct FMap
{
    static constexpr int Side=64, Size=Side*Side;
    TArray<uint8> Links, Solid, Cost, Land;
    TArray<int32> Distance;
    TArray<int32> Components;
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
struct FQuote
{
    int Price=0, Wood=0, Stone=0, Hours=0, Link=0, Zone=0, Expected=0;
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
    static bool Valid(const FTISession& Session);
    static FString Summary(const FString& Slot);
    void Progress(int Minutes);
    void Hour();
    void Sunset();
    void NextMorning();
    int Forecast(int Day) const;
    bool Low()const;
    FString TimeText()const;
    int Roll(int Max);
    void Report(const FString& Message,bool Success=true);
    bool Fail(const FString& Message){Report(Message,false);return false;}
    void Log(const FString& Text,bool Important=false);
    void Award(int Delta,int Fame=0);
    void Change(int Category,int Amount);
    bool CanPay(int Amount);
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
    bool Cast(FIntPoint P);
    bool Catch(FIntPoint P,int Rating);
    bool Cook(int Index);
    bool Chat(FTIPerson& R,bool Gift=false);
    void RefreshPersonalStories();
    FString StoryRequirement(const FTIPerson& Person)const;
    bool CanCompletePersonalStory(int PersonId)const;
    bool CompletePersonalStory(int PersonId);
    FString Tips()const;
    int Objective()const;
    int MedalProgress(int Index)const;
    bool ChapterReward();
    void CheckBadges();
    bool Respond(int Choice);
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
    void StartWork(FTILand& L);
    int FreightFee(int Q)const;
    int Permit(int Island)const;
    bool Travel(int Target);
    bool Dispatch(int Source,int Target,int Item,int N);
    bool Route(int Target,int Item,int Count);
    FQuote Quote(int Kind,FIntPoint P)const;
    FTIPlace& Add(FTILand& L,int Kind,FIntPoint P,int Style=0,int Turn=0,bool BuiltIn=false);
    bool Build(int K,FIntPoint P,int Style,int Turn);
    bool Paint(FIntPoint P,int Zone,int Style);
    int Refund(const FTIPlace& B)const;
    bool SellBuilding(int Id);
    bool Improve(int Id);
    bool Toggle(int Id);
    bool SetJobs(int Id,int Delta);
    int BatchesFor(const FTIPlace& B) const;
    void PriceEffects(FTILand& L);
};
}


