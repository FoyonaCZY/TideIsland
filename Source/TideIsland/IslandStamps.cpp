#include "IslandStamps.h"
#include "HarborHUD.h"
#include "HarborStamps.h"
#include "IslandAbroad.h"
#include "IslandModules.h"
#include "IslandPhoto.h"
#include "IslandPress.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
const TCHAR* IssueNames[CountIssues]={TEXT("普通版"),TEXT("限量版"),TEXT("错版倒印")};
const TCHAR* ThemeNames[CountThemes]={TEXT("建筑"),TEXT("人文"),TEXT("自然"),TEXT("风物")};
int ThemeOf(int Subject)
{
    switch(Subject){case SubShop:case SubLandmark:return ThemeTown;case SubPerson:case SubCrowd:return ThemePeople;case SubSea:case SubFlowers:case SubCat:return ThemeNature;default:return ThemeDays;}
}
static const FTIPhoto* PhotoBy(const FSim& G,int Id){return G.S.Album.Photos.FindByPredicate([&](const auto& One){return One.Id==Id;});}
int StampWorth(const FSim& G,int Photo,int Kind)
{
    const auto* Q=PhotoBy(G,Photo);if(!Q)return 0;const auto& All=G.S.Stamps.Issued;
    double Out=4.+FMath::Pow(FMath::Clamp(double(Q->Score),0.,110.),1.6)*.026;bool Same=false,Kin=false;
    for(const auto& One:All){Kin|=One.Subject==Q->Subject;Same|=One.Subject==Q->Subject&&One.Mood==Q->Mood&&One.Info==Q->Info;}
    Out*=Same?.35:Kin?1.:1.5;Out*=1.+G.S.Fame/90.;if(Kind==IssueRare)Out*=Q->Score>=70?2.1:.35;if(Kind==IssueUpside)Out=Out*1.6+40;return FMath::RoundToInt(Out);
}
FString StampIssue(const FSim& G,int Photo,int Kind)
{
    const auto& Q=G.S.Stamps;if(!G.S.Lands[0].Built(PostOffice))return TEXT("需邮局");if(!PhotoBy(G,Photo))return TEXT("未选择照片");
    if(Q.Issued.ContainsByPredicate([&](const auto& One){return One.Photo==Photo;}))return TEXT("该照片已发行");
    if(G.S.Day<Q.Ready)return FString::Printf(TEXT("冷却剩余 %d 天"),Q.Ready-G.S.Day);
    if(Kind==IssueUpside&&Q.Upside&&G.S.Day-Q.Upside<UpsideDays)return TEXT("错版每年限印一次");return FString();
}
FTIStamp* IssueStamp(FSim& G,int Photo,int Kind)
{
    if(const auto Why=StampIssue(G,Photo,Kind);!Why.IsEmpty()){G.Fail(Why);return nullptr;}
    auto& S=G.S;auto& Q=S.Stamps;const auto& P=*PhotoBy(G,Photo);
    FTIStamp One;One.Id=Q.Next++;One.Day=S.Day;One.Photo=Photo;One.File=P.File;One.Subject=P.Subject;One.Info=P.Info;One.Mood=P.Mood;One.Score=P.Score;One.Kind=Kind;One.Worth=StampWorth(G,Photo,Kind);
    Q.Issued.Insert(One,0);if(Q.Issued.Num()>64)Q.Issued.SetNum(64);Q.Ready=S.Day+PressDays;
    if(Kind==IssueUpside){Q.Upside=S.Day;S.Abroad.Trust=FMath::Max(0,S.Abroad.Trust-4);}
    static const TCHAR* Lines[CountIssues]={TEXT("新邮票今日首发，图样由总统亲自拍摄。"),TEXT("限量版邮票开售，集邮爱好者清晨便在邮局外排起长队。"),TEXT("新邮票出现倒印错版，海外集邮商连夜乘船赶来收购。")};
    Print(G,Harbor::Stamp,Kind==IssueUpside?80:52,Lines[Kind],Kind!=IssueUpside);
    // Four of a kind make a sheet
    const int Theme=ThemeOf(One.Subject);int Many=0;for(const auto& Old:Q.Issued)Many+=ThemeOf(Old.Subject)==Theme;
    if(Many>=SetSize&&!(Q.Sets&1<<Theme)){Q.Sets|=1<<Theme;MoveDollars(G,DollarAid,150);S.Fame=FMath::Min(100,S.Fame+4);Print(G,Harbor::Stamp,72,FString::Printf(TEXT("“%s”套票四枚集齐，海外藏家出价 1,500 美元整套收藏。"),ThemeNames[Theme]));}
    G.Emit(EHappen::StampIssued,Theme,Kind,One.Id);++G.Revision;return &Q.Issued[0];
}
struct FStampModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Stamps");}
    void Begin(FSim& G)override{auto& Q=G.S.Stamps;if(!Q.Started){Q=FTIStamps();Q.Started=FMath::Max(1,G.S.Day);}}
    void Evening(FSim& G)override
    {
        // The first days are the best ones
        auto& Q=G.S.Stamps;static const int Share[]={34,24,16,12,8,6};int Sum=0;
        for(auto& One:Q.Issued){const int Age=G.S.Day-One.Day;if(Age<0||Age>=int(UE_ARRAY_COUNT(Share)))continue;const int Now=Age==int(UE_ARRAY_COUNT(Share))-1?One.Worth-One.Sold:One.Worth*Share[Age]/100;One.Sold+=Now;Sum+=Now;}
        if(Sum>0){MoveDollars(G,DollarExport,Sum);Q.Earned+=Sum;}
    }
    bool Valid(const FTISession& S)const override{for(const auto& One:S.Stamps.Issued)if(One.Kind<0||One.Kind>=CountIssues||One.Subject<0||One.Subject>=CountSubjects)return false;return S.Stamps.Issued.Num()<=64;}
    bool Command(AIslandCaptain& P,FName Id,int A,int B)override{return Harbor::StampCommand(P,Id,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::StampPages(UI,Page);}
};
FModule& StampModule(){static FStampModule Module;return Module;}
}
