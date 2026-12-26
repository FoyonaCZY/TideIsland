#include "IslandSim.h"
#include "IslandAims.h"
namespace Tide
{
int FSim::Objective()const
{
    const auto Aims=AimsOf(*this,S.Chapter);if(Aims.IsEmpty())return 100;
    double Sum=0;bool All=true;for(const auto& Aim:Aims){Sum+=Aim.Share();All&=Aim.Done();}
    return All?100:FMath::Min(99,FMath::FloorToInt32(Sum*100./Aims.Num()));
}
TArray<int> FSim::OpenedBy(int Chapter)const
{
    TArray<int> Out;for(int Kind=0;Kind<CountKinds;++Kind)if(OpensAfter(Kind)==Chapter)Out.Add(Kind);return Out;
}
bool FSim::ChapterReward()
{
    if(S.Chapter>=StoryCount)return Fail(TEXT("目标已全部完成"));
    if(Objective()<100)return Fail(TEXT("未完成"));
    auto& StoryData=Chapters[S.Chapter++];
    Change(Grants,StoryData.Reward);
    Award(48,4);
    Log(FString::Printf(TEXT("目标完成  %s  +%s"),StoryData.Name,*Tide::Yuan(StoryData.Reward)),true);
    Finale=S.Chapter==StoryCount;
    FString Fresh;for(int Kind:OpenedBy(S.Chapter))Fresh+=(Fresh.IsEmpty()?TEXT(""):TEXT("、"))+FString(Plans[Kind].Label);
    if(!Fresh.IsEmpty())Log(TEXT("解锁  ")+Fresh,true);
    const int Opened=OpenedBy(S.Chapter).Num();
    Emit(EHappen::Chapter,S.Chapter);
    if(S.Chapter==OpeningCount)RefreshCommissions();
    Report(FString::Printf(TEXT("目标 %d 完成  +%s"),S.Chapter,*Tide::Yuan(StoryData.Reward))+(Opened?FString::Printf(TEXT("  解锁 %d 种建筑"),Opened):FString()));
    CheckBadges();return true;
}
int FSim::MedalProgress(int Index)const
{
    auto F=[&](int Id){return S.Perks.Feats.IsValidIndex(Id)?S.Perks.Feats[Id]:0;};
    auto Built=[&](int Kind){int N=0;for(const auto& L:S.Lands)if(L.Owned)N+=L.Built(Kind);return N;};
    int People=0,Idle=0,Green=0,Filled=0;double Joy=0;
    for(const auto& L:S.Lands)if(L.Owned)
    {
        People+=L.People.Num();Joy+=L.Happy()*L.People.Num();Filled+=L.Filled.Num();for(const auto& R:L.People)Idle+=R.Adult()&&!R.Work&&!R.Sick;
        for(const auto& B:L.Places)Green+=B.Hours==0&&(B.Kind==Wind||B.Kind==Solar);
    }
    const int Happy=People>=20?int(Joy/People):0;int Lowest=5,Highest=0;for(int Level:S.Services.Level){Lowest=FMath::Min(Lowest,Level);Highest=FMath::Max(Highest,Level);}if(!Highest)Lowest=0;
    int Friend=0;for(int Bond:S.Abroad.Bond)Friend=FMath::Max(Friend,Bond);
    const int N[]={People, People, People, Idle?0:People, Happy, S.Services.Schooled, S.Trade.Earned, S.Trade.Earned,
        FMath::Max(0,S.Wallet), FMath::Max(0,S.Treasury.Reserves), S.Treasury.Printed, S.Treasury.Prices, F(FeatBroke), S.Trade.Fed, S.Trade.Kept, Lowest,
        Highest, Green, Filled, S.Owned(), S.Transit.Earned, S.Transit.Poachers, Built(LaunchPad), S.Aviation.Routes.Num(),
        S.Sea.Reef, S.TotalVisitors, S.Company.BusiestDay, F(FeatFives), F(FeatBadDay), F(FeatStormSafe), S.Politics.Terms, S.Politics.Terms,
        S.Politics.Support, S.Politics.Met, FMath::CountBits(uint32(S.Politics.Laws)), S.Affairs.Settled, Friend, S.Team.Cups, FMath::CountBits(uint32(S.Stamps.Sets)), int(S.Company.BestRank==1)};
    return Index>=0&&Index<UE_ARRAY_COUNT(N)?N[Index]:0;
}
void FSim::CheckBadges()
{
    for(int i=0;i<BadgeCount;i++)if(!S.Medals[i]&&MedalProgress(i)>=Badges[i].Goal)
    {
        S.Medals[i]=S.Day;
        Emit(EHappen::Medal,i);
        Award(20,1);
        Log(FString::Printf(TEXT("成就  %s"),Badges[i].Title),true);Report(FString::Printf(TEXT("成就  %s"),Badges[i].Title));
    }
}
}
