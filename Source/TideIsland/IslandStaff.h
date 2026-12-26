#pragma once
#include "CoreMinimal.h"

struct FTIPerson;
struct FTILand;
struct FTIPlace;
struct FTIShop;
namespace Tide
{
struct FSim;
// People at work: who is where, how they are doing, what keeps them here. The fields live in FTIPerson, FTILand::RestDays is the policy.
enum ELeave : int { LeaveNone, LeaveDayOff, LeaveTraining };
enum ERest : int { RestNever, RestOne, RestTwo, CountRest };
enum EWhy : int { WhyPay, WhyTired, WhyHome, WhyUtilities, WhyFar, WhyFood, WhyNothing, CountWhy };
// What moves a mood, by name. Shown as they are, and what people say about it goes by the same names.
namespace Reason
{
inline constexpr const TCHAR* Homeless=TEXT("无房可住");
inline constexpr const TCHAR* PoorHome=TEXT("住房差");
inline constexpr const TCHAR* GoodHome=TEXT("住房好");
inline constexpr const TCHAR* Dirty=TEXT("环境差");
inline constexpr const TCHAR* Tidy=TEXT("环境好");
inline constexpr const TCHAR* Services=TEXT("公共设施");
inline constexpr const TCHAR* Handy=TEXT("生活便利");
inline constexpr const TCHAR* Fond=TEXT("好感");
inline constexpr const TCHAR* News=TEXT("近期事件");
inline constexpr const TCHAR* NoWater=TEXT("停水");
inline constexpr const TCHAR* NoPower=TEXT("停电");
inline constexpr const TCHAR* NoFood=TEXT("缺少餐厅");
inline constexpr const TCHAR* Broke=TEXT("缺钱");
inline constexpr const TCHAR* HighRent=TEXT("房租高");
inline constexpr const TCHAR* Couple=TEXT("伴侣");
inline constexpr const TCHAR* NoHouse=TEXT("房源不足");
inline constexpr const TCHAR* Jobless=TEXT("失业");
inline constexpr const TCHAR* FarWork=TEXT("通勤过远");
inline constexpr const TCHAR* LowPay=TEXT("工资低");
inline constexpr const TCHAR* GoodPay=TEXT("工资高");
inline constexpr const TCHAR* Raised=TEXT("加薪");
inline constexpr const TCHAR* AllDay=TEXT("全天班");
inline constexpr const TCHAR* TwoOff=TEXT("双休");
inline constexpr const TCHAR* NoOff=TEXT("全年无休");
inline constexpr const TCHAR* NoDoctor=TEXT("看病难");
inline constexpr const TCHAR* NoSchool=TEXT("学位不足");
inline constexpr const TCHAR* Unsafe=TEXT("治安差");
inline constexpr const TCHAR* Bored=TEXT("缺少娱乐");
inline constexpr const TCHAR* Fun=TEXT("文娱丰富");
inline constexpr const TCHAR* Dear=TEXT("物价高");
inline constexpr const TCHAR* Ill=TEXT("患病");
inline constexpr const TCHAR* Streak=TEXT("连续工作");   // with the number of days behind it
}
struct FMoodPart {int Value=0;FString Label;int Why=WhyNothing;};
constexpr int RaiseTop=20;                                      // tens of yuan a day
constexpr int NoticeDays=3;                                     // how long somebody waits for an answer before leaving

bool OnLeave(const FTIPerson& R,int Day);
bool AtWork(const FTIPerson& R);                                // has a job and is not off today
int StarsOf(const FTIPerson& R);                                // skill as one to five
int PayOf(const FTILand& L,const FTIPerson& R);                 // tens of yuan a day
int MoodGoal(const FSim& G,const FTILand& L,const FTIPerson& R,TArray<FMoodPart>* Parts=nullptr); // where the mood is heading, and why
int WhyUnhappy(const FSim& G,const FTILand& L,const FTIPerson& R);
int TrainingFee(const FSim& G);
int TrainingDays(const FTILand& L);
int FitAsManager(const FTIPerson& R,const FTIPlace& Place,const FTIShop& Shop); // how much a shop gains from them
void RosterRest(FSim& G,FTILand& L);                            // after Assign: who is off today

bool GiveRaise(FSim& G,int Person,int By);                      // steps of ten yuan
bool GiveDayOff(FSim& G,int Person);
bool SendToTraining(FSim& G,int Person);
bool PutAt(FSim& G,int Person,int Place);                       // 0 = wherever hands are missing
bool HearOut(FSim& G,int Person);
bool LetGo(FSim& G,int Person);
bool SetRest(FSim& G,int Policy);
int FillManagers(FSim& G);                                      // the best person for every shop without a manager
extern const TCHAR* RestNames[CountRest];
}
