#include "IslandGroup.h"
#include "IslandAbroad.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandTreasury.h"
#include "HarborChat.h"
#include "HarborHUD.h"
#include "IslandClimate.h"
#include "IslandCompany.h"
#include "IslandFestival.h"
#include "IslandModules.h"
#include "IslandSim.h"

namespace Tide
{
const FMember Cabinet[CountMembers]={
    {TEXT("毛毛"),TEXT("面包房"),4},{TEXT("托诺"),TEXT("渔业部长"),1},{TEXT("米娜"),TEXT("教育部长"),2},{TEXT("周师傅"),TEXT("工程部长"),3},{TEXT("孟行长"),TEXT("央行"),51},
    {TEXT("大鹏"),TEXT("旅游部长"),5},{TEXT("小贝"),TEXT("学生"),6},{TEXT("方姨"),TEXT("长老会"),118},{TEXT("萨米"),TEXT("外交部长"),40},{TEXT("老范"),TEXT("前总统"),101}};
struct FBeat {int Who;const TCHAR* Text;};
struct FThread {int Topic,Key;TArray<FBeat> Beats;};
static const TArray<FThread>& Threads()
{
    static const TArray<FThread> List={
#include "IslandCabinetTalk.inl"
    };
    return List;
}
const TCHAR* QuickReplies[4]={TEXT("收到"),TEXT("哈哈哈"),TEXT("今天都辛苦了"),TEXT("晚上吃什么")};

// The chat has dice of its own, so what people say never changes what happens on the island.
static int Pick(const FSim& G,int Max,int Salt=0)
{
    const auto& S=G.S;
    uint32 H=HashCombineFast(HashCombineFast(uint32(S.Day*1571+S.Minute),uint32(S.Group.Count*977+S.Group.Soon.Num())),uint32(Salt*7919+S.Group.Today*13));
    H^=H>>15;H*=0x2c1b3c6du;H^=H>>12;H*=0x297a2d39u;H^=H>>15;
    return Max>0?int(H%uint32(Max)):0;
}
static void Sign(FTIGroupLine& Line)
{
    if(Line.Speaker==VillageHead)Line.Name=TEXT("总统");
    else if(const int Who=FirstMember-Line.Speaker;Who>=0&&Who<CountMembers){Line.Name=FString(Cabinet[Who].Office)+TEXT("  ")+Cabinet[Who].Name;Line.Face=Cabinet[Who].Face;}
}
static void Post(FSim& G,FTIGroupLine Line)
{
    auto& Group=G.S.Group;
    if(Line.Speaker!=VillageHead&&Line.Speaker!=SystemLine)++Group.Unread;
    ++Group.Count;Group.Lines.Add(MoveTemp(Line));
    if(Group.Lines.Num()>140)Group.Lines.RemoveAt(0,Group.Lines.Num()-140);
}
void Say(FSim& G,int Speaker,const FString& Text)
{
    if(Text.IsEmpty()||Speaker==0)return;
    FTIGroupLine Line;Line.Speaker=Speaker;Line.Text=Text;Line.Day=G.S.Day;Line.Minute=G.S.Minute;Sign(Line);
    Post(G,MoveTemp(Line));
}
bool Talk(FSim& G,int Topic,int Key,const FString& N,const FString& M,const FString& R)
{
    const auto& All=Threads();auto& Group=G.S.Group;
    Group.Told.SetNumZeroed(All.Num());
    // The conversation used least often so far, a random one among equals.
    int Best=-1,Uses=MAX_int32,Equal=0;
    for(int I=0;I<All.Num();++I)
    {
        if(All[I].Topic!=Topic||All[I].Key!=Key)continue;
        if(Group.Told[I]<Uses){Uses=Group.Told[I];Best=I;Equal=1;}
        else if(Group.Told[I]==Uses&&Pick(G,++Equal,I)==0)Best=I;
    }
    if(Best<0)return false;
    ++Group.Told[Best];
    int Minute=G.S.Minute;
    if(Group.Soon.Num())Minute=FMath::Max(Minute,Group.Soon.Last().Day==G.S.Day?Group.Soon.Last().Minute+6:Minute);
    for(const auto& Beat:All[Best].Beats)
    {
        FTIGroupLine Line;Line.Speaker=FirstMember-Beat.Who;Line.Text=Beat.Text;
        Line.Text.ReplaceInline(TEXT("{N}"),*N);Line.Text.ReplaceInline(TEXT("{M}"),*M);Line.Text.ReplaceInline(TEXT("{R}"),*R);
        Line.Day=G.S.Day;Line.Minute=FMath::Min(Dusk-1,Minute);Sign(Line);
        Group.Soon.Add(MoveTemp(Line));
        Minute+=2+Pick(G,5,Minute);
    }
    ++Group.Today;
    return true;
}
bool HurryChat(FSim& G)
{
    auto& Group=G.S.Group;
    if(Group.Soon.IsEmpty())return false;
    FTIGroupLine Line=Group.Soon[0];Group.Soon.RemoveAt(0);
    Line.Day=G.S.Day;Line.Minute=FMath::Min(Line.Minute,G.S.Minute);
    Post(G,MoveTemp(Line));return true;
}
void FlushChat(FSim& G)
{
    auto& Soon=G.S.Group.Soon;
    int Count=0;
    while(Count<Soon.Num()&&(Soon[Count].Day<G.S.Day||Soon[Count].Minute<=G.S.Minute))Post(G,Soon[Count++]);
    if(Count)Soon.RemoveAt(0,Count);
}
bool QuickReply(FSim& G,int Which)
{
    if(Which<0||Which>=4)return false;
    Say(G,VillageHead,QuickReplies[Which]);
    if(G.S.Group.ReplyDay!=G.S.Day)
    {
        // Somebody answers, and people like a boss who reads the chat.
        G.S.Group.ReplyDay=G.S.Day;Talk(G,TopicReply,Which);
    }
    ++G.Revision;return true;
}
struct FGroupModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Group");}
    void Begin(FSim& G)override
    {
        auto& Group=G.S.Group;
        if(Group.Started)return;
        Group.Started=G.S.Day;
        if(G.S.Day>1)return;
        FTIGroupLine Line;Line.Speaker=SystemLine;Line.Day=G.S.Day;Line.Minute=G.S.Minute;Line.Text=TEXT("老范邀请你加入“内阁（10）”，并把群主转让给你");Post(G,Line);
        Say(G,FirstMember-OldPresident,TEXT("都出来欢迎一下，这是咱们新总统！钥匙在花盆底下。"));
        Say(G,FirstMember-Elder,TEXT("欢迎！吃早饭没有？"));Say(G,FirstMember-FishMinister,TEXT("欢迎。"));Say(G,FirstMember-WorksMinister,TEXT("总统办公室空调别开，漏电。"));
    }
    void Morning(FSim& G)override
    {
        auto& S=G.S;S.Group.Today=0;
        FlushChat(G);
        const int Weekday=(S.Day-1)%7;
        // The first good morning of the day fits the weather or the weekday when there is something to say about it.
        if(S.Weather>=Showers&&!(S.Weather==Showers&&Snowing(S))&&Pick(G,100,201)<70&&Talk(G,TopicDawn,S.Weather)){}
        else if((Weekday==0||Weekday==5)&&Pick(G,100,202)<60&&Talk(G,TopicDawn,10+Weekday)){}
        else Talk(G,TopicDawn);
        if(S.Politics.Offers.Num()&&S.Day==S.Politics.NextVote-CampaignDays)Talk(G,TopicVote);
        if(S.Treasury.Reserves<60&&S.Day%4==0)Talk(G,TopicPoor);
    }
    void Hour(FSim& G,int Hour)override
    {
        auto& S=G.S;
        if(Hour==17)
        {
            const int Tomorrow=G.Forecast(S.Day+1);
            if(Tomorrow==Gale)Talk(G,TopicGale);else if(Tomorrow==Showers&&Falls(S.Day+1,Tomorrow)==EFall::Rain&&Pick(G,100,203)<60)Talk(G,TopicRain);else if(Tomorrow==Heat)Talk(G,TopicHeat);
        }
        if(Hour==19&&S.Group.Today<3&&Pick(G,100,204)<70)Talk(G,TopicChat);
        FlushChat(G);
    }
    void React(FSim& G,const FTideEvent& E)override
    {
        auto& S=G.S;
        switch(E.Kind)
        {
        case EHappen::BuildDone:if(E.A>=0&&S.Lands[0].Built(E.A)<=1)Talk(G,TopicOpen,E.A);break;
        case EHappen::BoatIn:if(E.B>=40&&S.Group.Today<4&&Pick(G,100,205)<20)Talk(G,TopicCrowd,-1,FString::FromInt(E.B));break;
        case EHappen::Elected:if(E.A)Talk(G,TopicElected,1);break;
        case EHappen::TaxSet:
            if(E.A>=0&&E.A<CountTaxes&&E.A!=TaxCustoms)
            {
                auto& Was=S.Group.Taxes;if(Was.Num()!=CountTaxes)Was.Init(-1,CountTaxes);const int Old=Was[E.A];if(Old>=0&&Old!=E.B&&S.Group.Today<5)Talk(G,TopicTax,E.B>Old?1:0);Was[E.A]=E.B;
            }
            break;
        case EHappen::MoneyPrinted:if(S.Group.Today<6)Talk(G,TopicPrint);break;
        case EHappen::Devalued:Talk(G,TopicDevalue);break;
        case EHappen::GameWon:Talk(G,TopicMatch,1,CountryNames[FMath::Clamp(E.A,0,CountCountries-1)]);break;
        case EHappen::GameLost:Talk(G,TopicMatch,0,CountryNames[FMath::Clamp(E.A,0,CountCountries-1)]);break;
        case EHappen::StampIssued:Talk(G,TopicStamp,E.B==2?2:-1);break;
        case EHappen::EnvoyCame:Talk(G,TopicEnvoy,-1,CountryNames[FMath::Clamp(E.A,0,CountCountries-1)]);break;
        case EHappen::DealKept:Talk(G,TopicDeal,-1,CountryNames[FMath::Clamp(E.B,0,CountCountries-1)]);break;
        case EHappen::RightsSold:Talk(G,TopicRights,-1,FString::FromInt(E.B));break;
        case EHappen::PoacherCaught:if(S.Group.Today<5)Talk(G,TopicPoacher);break;
        case EHappen::CableCut:Talk(G,TopicCable);break;
        case EHappen::RocketUp:Talk(G,TopicRocket,E.A?1:0);break;
        case EHappen::RouteOpened:Talk(G,TopicRoute,-1,CountryNames[FMath::Clamp(E.A,0,CountCountries-1)]);break;
        case EHappen::FireOut:if(S.Group.Today<6)Talk(G,TopicFire,E.B?1:0,Plans[FMath::Clamp(E.A,0,CountKinds-1)].Label);break;
        case EHappen::Outbreak:Talk(G,TopicFever);break;
        case EHappen::Flooded:if(E.B>0&&S.Group.Today<6)Talk(G,TopicFlood);break;
        case EHappen::LevelRaised:if(S.Group.Today<6)Talk(G,TopicLevel,-1,ServiceNames[FMath::Clamp(E.A,0,CountServices-1)],FString::FromInt(E.B));break;
        case EHappen::Reviewed:
            if(S.Group.Today<5&&((E.B==1&&Pick(G,100,206)<18)||(E.B==5&&Pick(G,100,207)<7)))
                if(const auto* Post=S.VisitorBook.Posts.FindByPredicate([&](const auto& P){return P.Id==E.Id;}))
                {
                    FString Text=ReviewText(G,*Post);if(Text.Len()>34)Text=Text.Left(33)+TEXT("…");
                    Talk(G,E.B==1?TopicBad:TopicGood,-1,FString(),FString(),Text.Replace(TEXT("“"),TEXT("")).Replace(TEXT("”"),TEXT("")));
                }
            break;
        case EHappen::Shortage:if(E.Island==0&&S.Group.Today<6)Talk(G,E.A==0?TopicWater:E.A==1?TopicPower:E.A==2?TopicWaste:TopicFood);break;
        case EHappen::Ranked:
        {
            // Overtaking somebody with a big mouth is worth more than the number.
            int Beaten=-1;
            for(int I=0;I<MajorRivals&&Beaten<0;++I)if(S.Company.Rivals.IsValidIndex(I)&&E.A<E.B)
            {
                int Place=1;for(int Other:S.Company.Rivals)Place+=Other>S.Company.Rivals[I];
                if(Place>=E.A&&Place<E.B)Beaten=I;
            }
            if(Beaten>=0)Talk(G,TopicPassed,Beaten);
            else if(E.A<E.B)Talk(G,TopicUp,-1,FString::FromInt(E.A),FString::FromInt(E.B));
            else if(E.A>E.B)Talk(G,TopicDown,-1,FString::FromInt(E.A));
            break;
        }
        case EHappen::Trending:Talk(G,TopicTrend);break;
        case EHappen::FestivalStart:Talk(G,TopicFestival,E.A);break;
        case EHappen::Chapter:Talk(G,TopicChapter,E.A);break;
        default:break;
        }
    }
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::ChatTick(P,Dt);}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::ChatCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::ChatPages(UI,Page);}
    void Signs(AHarborHUD& UI)override{Harbor::ChatBanner(UI);}
    bool Launcher(const FSim& G,FLauncher& Out)const override
    {
        Out.Icon=Harbor::Bubbles;Out.Label=TEXT("内阁");Out.Page=EPage::GroupChat;Out.Badge=G.S.Group.Unread;return true;
    }
    bool Valid(const FTISession& S)const override{return S.Group.Lines.Num()<=140&&S.Group.Soon.Num()<=400;}
};
FModule& GroupModule()
{
    static FGroupModule Module;
    return Module;
}
}
