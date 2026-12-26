#include "HarborPeople.h"
#include "HarborState.h"
#include "IslandCitizenTalk.h"
#include "IslandPolitics.h"
#include "HarborGuide.h"
#include "HarborKit.h"
#include "HarborSpeech.h"
#include "HarborTalk.h"
#include "CoastalScene.h"
#include "IslandAvatar.h"
#include "IslandBuildKit.h"
#include "IslandOutlook.h"
#include "IslandShops.h"
#include "IslandStaff.h"
#include "IslandVisitors.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr double Pad=18;
enum ETopic:int {TopicHello,TopicHow,TopicWish,TopicNews,TopicStory,TopicWelcome};
struct FTalk : FSpeech
{
    int Who=0,Epoch=-1;                  // one conversation
    int Topic=TopicHello,Round=0;
    FComplaint Worst;
    FHeart Heart;
    int Gift=-1,GiftDay=-1;double Flew=-9; // a present on its way over
    bool Reward=false;double Page=-1;
    int Count=0,CountEpoch=-1;           // conversations before this one, to know whether it is the first today
} Chatting;
struct FListView {int Filter=0,Sort=0,Why=-1,Hover=0;double Left=-9;} List;
const TCHAR* WhyNames[]={TEXT("收入低"),TEXT("疲劳"),TEXT("居住"),TEXT("停水停电"),TEXT("通勤远"),TEXT("缺少餐厅"),TEXT("其他")};
const int WhyIcons[]={Coin,Sleepy,Cottage,Bolt,Harbor::Pin,Cutlery,Question};

struct {int Who=0;double Since=0;} Pointed;
const FTIPlace* HouseOf(const FTILand& L,const FTIPerson& R){const auto* In=L.ById(R.Mode==Tide::Working?R.Work:R.Home);return In?In:L.ById(R.Home);} // where somebody is who is not out in the street
bool Sad(const FTIPerson& R){return R.Notice||R.Mood<50||R.Hunger<38;}
const TCHAR* Closeness(int V){return V>=80?TEXT("好友"):V>=40?TEXT("熟人"):V>=16?TEXT("认识"):TEXT("陌生");}
bool Leads(const FSim& G,int Person){return G.S.Market.Shops.ContainsByPredicate([&](const auto& Shop){return Shop.Manager==Person;});}
FString Doing(const FSim& G,const FTILand& L,const FTIPerson& R)
{
    if(Tide::OnLeave(R,G.S.Day))return R.AwayFor==Tide::LeaveTraining?TEXT("培训中"):TEXT("放假");
    if(R.Resting)return TEXT("休息");
    const auto* Job=L.ById(R.Work);
    switch(R.Mode)
    {
    case Tide::Working:return TEXT("工作中");
    case Tide::Off:return TEXT("在家");
    default:return Tide::Jobs[FMath::Clamp(R.Mode,0,11)];
    }
}
// ---- hearts
void HeartRow(AHarborHUD& UI,double X,double Y,double Size,double Affinity)
{
    for(int I=0;I<5;++I)
    {
        const double Fill=FMath::Clamp(Affinity/20.-I,0.,1.),L=X+I*Size*1.06;
        UI.Icon(Heart,L+Size*.5,Y,Size,.16);if(Fill>.02)UI.Blit(UI.Icons,L,Y-Size*.5,Size*Fill,Size,Heart%8*192,Heart/8*192,192*Fill,192,White,1);
    }
}
// ---- where to get a thing
struct FSource {FString Label,Where;FFix Fix;};
FSource SourceOf(const FSim& G,const FTILand& L,int Item,int Need)
{
    const int Bag=G.S.Pack[Item],Short=Need-Bag;
    if(Short<=0)return {FString(),Ratio(Bag,Need)};
    if(Item<Tide::GrainSeed&&L.Stocks[Item]>=Short)return {TEXT("取出"),Ratio(Bag,Need),{TEXT("取出"),TEXT("Withdraw"),Item,Short}};
    return {TEXT("购买"),Ratio(Bag,Need),{TEXT("购买"),TEXT("Fetch"),Item,Short}};
}
// ---- the head, shared by both sides of the panel
double Head(AHarborHUD& UI,const FPanel& S,const FSim& G,const FTILand& L,const FTIPerson& R)
{
    const double X=S.X+Pad,Y=S.Y+Pad,A=X+118;
    UI.Round(X,Y,102,102,24,MoodPaper(R.Mood));UI.Face(Tide::PortraitIndex(R),X+51,Y+51,102);
    const double Name=UI.Txt(R.Name,A,Y+17,24,Ink,0,180,1,true);
    if(Leads(G,R.Id)){UI.Icon(Crown,A+Name+17,Y+15,24);UI.Hit(A+Name+4,Y+3,26,26,NAME_None,0,0,TEXT("店长"));}
    const auto& Talent=Tide::Talents[Tide::TalentOf(R)];
    if(R.Adult()){const double Wide=UI.Len(Talent.Label,14,0,true)+20;UI.Chip(A,Y+32,Wide,Talent.Label,Butter,Umber,23);UI.Hit(A,Y+32,Wide,23,NAME_None,0,0,FString(Talent.Info));}
    const FString State=R.Notice?FString(TEXT("准备离职")):Doing(G,L,R);
    UI.Chip(A,Y+59,FMath::Min(200.,UI.Len(State,14.5,0,true)+22),State,R.Notice?Blush:R.Mode==Tide::Working?Leaf:Soft,R.Notice?Brick:R.Mode==Tide::Working?Pine:Muted,25);
    UI.Txt(N(R.Age)+TEXT(" 岁")+(R.Learning>1?TEXT("   大学"):R.Learning>0?TEXT("   中学"):TEXT("")),A,Y+94,15,Muted,0,170);
    if(L.People.Num()>1)
    {
        const double Q=S.X+S.W-Pad;
        for(int Way:{-1,1}){const double C=Way<0?Q-44:Q-13,Cy=Y+89,Over=UI.Hover(C-14,Cy-14,28,28,TEXT("NextPerson"),Way,0,Way<0?TEXT("上一个"):TEXT("下一个"));UI.Dot(C,Cy,13,Soft,.6+.4*Over);Arrow(UI,C,Cy,4.6,2.3,Over>.3?Sea:Muted,Way);}
    }
    PanelClose(UI,S);
    return Y+114;
}
void PlaceTile(AHarborHUD& UI,double X,double Y,double W,const FTIPlace* B,int Picture,const FString& Title,const FString& Line,const FString& Third,FName Id,int A,int C,const FString& Help)
{
    const double Over=Id.IsNone()?0.:UI.Hover(X,Y,W,78,Id,A,C,Help);
    UI.Round(X,Y-Over*1.5,W,78,16,Soft,.7+.3*Over);
    if(B)UI.Drawing(B->Kind,X+36,Y+39-Over*2.5,66,1,B->Level);else UI.Icon(Picture,X+36,Y+39,42,.8);
    UI.Txt(Title,X+72,Y+(Line.IsEmpty()&&Third.IsEmpty()?39:26)-Over*1.5,16.5,Ink,0,W-80,1,true);UI.Txt(Line.IsEmpty()?Third:Line,X+72,Y+52-Over*1.5,14.5,Muted,0,W-78);
}
void PersonPanel(AHarborHUD& UI,const FPanel& S,const FSim& G,const FTILand& L,const FTIPerson& R)
{
    using namespace Tide;
    auto& P=*UI.Captain;const double X=S.X+Pad,W=S.W-Pad*2;
    
    double Y;{FArrive In(UI,0,S.Since,0,8);Y=Head(UI,S,G,L,R);}
    const double End=S.Y+S.Room-Pad-62-10; // above the row of buttons
    {
        // What is on their mind
        FArrive In(UI,1,S.Since);
        const FString Words=R.Notice?FString(TEXT("我想走了，票都看好了。")):CitizenSays(G,L,R);
        const auto Rows=UI.Wrapped(Words,16.5,W-34,3);const double Tall=20+Rows.Num()*24.;
        const uint32 Skin=R.Notice?Blush:Soft;
        for(int I=0;I<9;++I)UI.Rect(X+42+I,Y-9+I,18-I*2,1.4,Skin);
        UI.Round(X,Y,W,Tall,16,Skin);for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],X+17,Y+22+I*24,16.5,R.Notice?0x8f2420:Ink,0,W-30);
        Y+=Tall+10;
    }
    if(R.Notice)
    {
        FArrive In(UI,2,S.Since);const int Left=FMath::Max(0,R.Notice+NoticeDays-G.S.Day);
        Trouble(UI,X,Y,W,56,Warn,Left?FString::Printf(TEXT("%d 天后离开"),Left):FString(TEXT("明早离开")),FString(),{TEXT("挽留"),TEXT("Staff"),R.Id,0});Y+=66;
    }
    if(R.Adult())
    {
        // Whom they vote with, and what is in their pocket
        FArrive In(UI,2,S.Since);const int Side=FactionOf(G,R);const double Half=(W-10)*.5,Over=UI.Hover(X,Y,Half,56,TEXT("Page"),int(EPage::Politics));
        UI.Round(X,Y-Over*1.5,Half,56,16,Soft,.7+.3*Over);UI.Dot(X+31,Y+28-Over*1.5,21,MoodPaper(FaithOf(G,Side)));UI.Face(FactionFaces[Side],X+31,Y+26-Over*1.5,42);UI.Txt(FactionNames[Side],X+60,Y+28.5-Over*1.5,17,Ink,0,0,1,true);
        UI.Round(X+Half+10,Y,Half,56,16,Soft,.7);UI.Icon(Purse,X+Half+38,Y+28,36);UI.Txt(TEXT("存款"),X+Half+64,Y+18,13.5,Muted);UI.Txt(Tens(R.Balance),X+Half+64,Y+38,17,R.Balance<60?Brick:Ink,0,0,1,true);Y+=68;
    }
    {
        // Mood: where it stands, where it is going, and what pulls at it
        FArrive In(UI,3,S.Since);
        TArray<FMoodPart> Parts;const int Goal=FMath::Clamp(MoodGoal(G,L,R,&Parts),1,100);
        Parts.StableSort([](const FMoodPart& A,const FMoodPart& B){return FMath::Abs(A.Value)>FMath::Abs(B.Value);});
        const double Shown=Roll(UI,uint32(R.Id)*8+2,R.Mood);
        UI.Icon(MoodIcon(R.Mood),X+17,Y+15,34);UI.Txt(TEXT("心情 ")+N(FMath::RoundToInt(Shown)),X+42,Y+14,18,R.Mood<45?Red:Ink,0,110,1,true);
        const int Way=Goal-R.Mood;if(FMath::Abs(Way)>=4)UI.Txt(TEXT("→ ")+N(Goal),X+W-3,Y+15,16,Way<0?Brick:Pine,2,190,1,true);
        UI.Round(X,Y+34,W,9,4.5,Rule);UI.Round(X,Y+34,FMath::Max(9.,W*Shown*.01),9,4.5,R.Mood<45?Coral:R.Mood<58?Gold:Jade);
        if(FMath::Abs(Way)>=4){UI.Dot(X+W*Goal*.01,Y+38.5,7.5,Fresh);UI.Dot(X+W*Goal*.01,Y+38.5,5,Way>0?Pine:Brick);}
        Y+=54;
        double At=X;int Rows=1;
        for(const auto& Part:Parts)
        {
            const FString Text=Part.Label+TEXT(" ")+Sign(Part.Value);const double Wide=UI.Len(Text,24*.58,0,true)+20;
            if(At+Wide>X+W){if(++Rows>2)break;At=X;Y+=29;}
            UI.Chip(At,Y,Wide,Text,Part.Value<0?Blush:Leaf,Part.Value<0?Brick:Pine,24);At+=Wide+6;
        }
        Y+=36;
    }
    {
        FArrive In(UI,4,S.Since);
        const auto* Job=L.ById(R.Work);const auto* House=L.ById(R.Home);const double Half=(W-10)*.5;
        if(Job)
        {
            const bool Own=Job->Owner==R.Id;
            PlaceTile(UI,X,Y,Half,Job,-1,Plans[Job->Kind].Label,Own?FString(TEXT("店主")):FString(),FString(),TEXT("Inspect"),Job->Id,0,Own?FString():TEXT("日薪 ")+Tens(R.Wage));
            if(!Own)for(int I=0;I<5;++I)UI.Icon(Star,X+80+I*15,Y+54,14.5,I<StarsOf(R)?1.:.17);
        }
        else PlaceTile(UI,X,Y,Half,nullptr,R.Age<18?Book:R.Age>=67?Bench:Recruit,R.Age<18?TEXT("学生"):R.Age>=67?TEXT("退休"):TEXT("待业"),FString(),FString(),R.Adult()?FName(TEXT("Staff")):NAME_None,R.Id,0,FString());
        if(House)PlaceTile(UI,X+Half+10,Y,Half,House,-1,Plans[House->Kind].Label,RentOf(L,R)?TEXT("房租 ")+Tens(RentOf(L,R)):FString(),FString(),TEXT("Inspect"),House->Id,1,FString());
        else PlaceTile(UI,X+Half+10,Y,Half,nullptr,Bed,TEXT("暂无住处"),FString(),FString(),NAME_None,0,0,FString());
        Y+=88;
    }
    // Family and friends
    struct FTie {const FTIPerson* Who;const TCHAR* What;};TArray<FTie> Ties;
    auto Tie=[&](int Id,const TCHAR* What){if(const auto* Other=L.Person(Id);Other&&Other->Id!=R.Id&&!Ties.ContainsByPredicate([&](const FTie& T){return T.Who==Other;}))Ties.Add({Other,What});};
    // A child knows one parent by number. The other one is whoever that parent lives with.
    Tie(R.Partner,TEXT("伴侣"));Tie(R.Parent,TEXT("家长"));if(const auto* Elder=L.Person(R.Parent))Tie(Elder->Partner,TEXT("家长"));
    for(const auto& Other:L.People)if(Other.Parent&&(Other.Parent==R.Id||Other.Parent==R.Partner))Tie(Other.Id,TEXT("孩子"));
    for(const auto& Other:L.People)if(Other.Parent&&Other.Parent==R.Parent)Tie(Other.Id,TEXT("兄弟姐妹"));
    Tie(R.FriendId,TEXT("朋友"));
    if(Ties.Num()&&Y+62<=End)
    {
        FArrive In(UI,5,S.Since);const double Cell=W/FMath::Max(3,FMath::Min(4,Ties.Num()));
        for(int I=0;I<FMath::Min(4,Ties.Num());++I)
        {
            const auto& T=Ties[I];const double A=X+I*Cell;const bool Hot=UI.Hover(A,Y,Cell-6,50,TEXT("Resident"),T.Who->Id)>.3;
            UI.Dot(A+24,Y+25,23,MoodPaper(T.Who->Mood));UI.Face(PortraitIndex(*T.Who),A+24,Y+25,46);
            UI.Txt(T.Who->Name,A+53,Y+17,14.5,Hot?Sea:Ink,0,Cell-58,1,true);UI.Txt(T.What,A+53,Y+36,13,Muted,0,Cell-58);
        }
        Y+=60;
    }
    {
        FArrive In(UI,6,S.Since);
        const auto* Job=L.ById(R.Work);const bool Staffed=Job&&Job->Owner!=R.Id&&R.Adult();
        const double Main=Staffed?166.:W;
        UI.Button(X,Y,Main,62,TEXT("前往"),TEXT("GoTo"),R.Id,1,Primary,Harbor::Pin);
        if(Staffed)
        {
            const double Cell=(W-Main-24)/3;const bool Away=R.AwayFor!=0;
            Tool(UI,X+Main+8,Y,Cell,62,Coin,TEXT("加薪"),FString(),TEXT("StaffRaise"),R.Id,2,R.Raise<RaiseTop,false,TEXT("日薪 +20"));
            Tool(UI,X+Main+16+Cell,Y,Cell,62,Sleepy,TEXT("放假"),FString(),TEXT("StaffOff"),R.Id,0,!Away,false,TEXT("明天休息"));
            Tool(UI,X+Main+24+Cell*2,Y,Cell,62,Arrows,TEXT("调岗"),FString(),TEXT("Staff"),R.Id,0,true,false,FString());
        }
        Y+=62+Pad;
    }
    PanelEnds(UI,S,Y);
}
void PersonScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& L=G.Here();
    const auto* R=L.Person(P.Focus);if(!R)R=L.Person(P.Pick);
    if(!R){P.Show(EPage::Citizens);return;} // moved away in the meantime
    P.Focus=R->Id;
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    if(Pointed.Who!=R->Id||P.T<Pointed.Since){Pointed.Who=R->Id;Pointed.Since=P.T;}
    {
        // Who it is, out there in the street, or which house they are in
        const auto* Drawn=P.Scene?P.Scene->RenderPos.Find(R->Id):nullptr;FVector2D V;const double Age=P.T-Pointed.Since-.15;
        if(Drawn){if(ToScreen(UI,L.Id,*Drawn,R->Age<14?180:225,V)&&V.X<UI.W-PanelWide-40)NamePin(UI,V,R->Name,Age);}
        else if(const auto* In=HouseOf(L,*R)){LotFrame(UI,L.Id,In->Cell,Age);const auto* Life=Tide::Clay::Kit::LifeOf(*In);if(ToScreen(UI,L.Id,Tide::Pt(In->Cell),(Life&&Life->High>0?Life->High:300.)+60,V)&&V.X<UI.W-PanelWide-60)NamePin(UI,{V.X,FMath::Max(150.,V.Y)},R->Name,Age);}
    }
    UI.Mask(6,0,0,UI.W,118,0x0d2230,.16);
    const FPanel S=SidePanel(UI,R->Id*2);
    {const double Shift=UI.ShiftX;UI.ShiftX=0;TimePlate(UI);UI.ShiftX=Shift;}
    PersonPanel(UI,S,G,L,*R);
}
// ---- everybody
int WhyOf(const FSim& G,const FTILand& L,const FTIPerson& R){return FMath::Clamp(Tide::WhyUnhappy(G,L,R),0,int(Tide::CountWhy)-1);}
TArray<const FTIPerson*> Roster(const FSim& G,const FTILand& L)
{
    TArray<const FTIPerson*> Out;
    for(const auto& R:L.People)
    {
        const bool In=List.Filter==0||(List.Filter==1&&Sad(R))||(List.Filter==2&&R.Age<18)||(List.Filter==3&&R.Adult()&&!R.Work);
        if(In&&(List.Filter!=1||List.Why<0||WhyOf(G,L,R)==List.Why))Out.Add(&R);
    }
    // Whoever needs you stands at the front.
    if(List.Sort==0)Out.StableSort([](const FTIPerson& A,const FTIPerson& B){return (A.Notice?-100:A.Mood)<(B.Notice?-100:B.Mood);});
    else if(List.Sort==1)Out.StableSort([](const FTIPerson& A,const FTIPerson& B){return A.Balance>B.Balance;});
    else if(List.Sort==2)Out.StableSort([](const FTIPerson& A,const FTIPerson& B){return A.Skill>B.Skill;});
    return Out;
}
constexpr int PerRow=8,Rows_=4,PerPage=PerRow*Rows_;
void Island(AHarborHUD& UI,double X,double Y,double W,double H,const FSim& G,const FTILand& L)
{
    // How everybody is doing, and what most of them complain about
    using namespace Tide;
    int Glad=0,Fine=0,Bad=0,Sum[CountWhy]={};
    for(const auto& R:L.People){(Sad(R)?Bad:R.Mood>=70?Glad:Fine)+=1;if(R.Mood<58||Sad(R))++Sum[WhyOf(G,L,R)];}
    UI.Round(X,Y,W,H,20,Soft,.7);
    UI.Icon(MoodIcon(L.Happy()),X+50,Y+52,72);UI.Txt(TEXT("心情"),X+98,Y+30,15,Muted,0,0,1,true);UI.Txt(RollCount(UI,90001,L.Happy()),X+97,Y+61,36,Ink,0,0,1,true);
    const double Wide=W-36,All=FMath::Max(1,L.People.Num());double At=X+18;
    const int Counts[]={Glad,Fine,Bad};const uint32 Tints[]={Jade,Gold,Coral};const TCHAR* Names_[]={TEXT("开心"),TEXT("一般"),TEXT("不满")};
    for(int I=0;I<3;++I){const double Long=Wide*Counts[I]/All;if(Long>1){UI.Round(At,Y+100,FMath::Max(4.,Long-2),12,5,Tints[I]);At+=Long;}}
    for(int I=0;I<3;++I){const double A=X+18+I*Wide/3;UI.Dot(A+5,Y+129,4.5,Tints[I]);UI.Txt(FString(Names_[I])+TEXT(" ")+N(Counts[I]),A+14,Y+129.5,13.5,Muted,0,Wide/3-16);}
    TArray<TPair<int,int>> Top;for(int I=0;I<CountWhy-1;++I)if(Sum[I])Top.Emplace(Sum[I],I);Top.StableSort([](const auto& A,const auto& B){return A.Key>B.Key;});
    double U=Y+166;
    if(Top.Num()){UI.Txt(TEXT("问题"),X+18,U,17,Ink,0,0,1,true);U+=22;}
    for(int I=0;I<FMath::Min(3,Top.Num());++I)
    {
        const int Why=Top[I].Value;FFix Fix;
        switch(Why)
        {
        case WhyPay:Fix={TEXT("工资"),TEXT("Page"),int(EPage::Treasury),0};break;
        case WhyTired:Fix={TEXT("排班"),TEXT("Page"),int(EPage::Staff),0};break;
        case WhyHome:Fix={TEXT("建造"),TEXT("Page"),int(EPage::Build),0};break;
        case WhyUtilities:case WhyFar:Fix={TEXT("公共服务"),TEXT("Page"),int(EPage::Nation),0};break;
        case WhyFood:Fix={};break;
        default:break;
        }
        const double Q=U+I*80,Over=UI.Hover(X+10,Q,W-20,72,TEXT("WhoSad"),Why);
        UI.Round(X+10,Q,W-20,72,15,Fresh,.75+.25*Over);UI.Icon(WhyIcons[Why],X+36,Q+25,32);
        UI.Txt(WhyNames[Why],X+60,Q+17,16.5,Ink,0,W-130,1,true);UI.Icon(Friends,X+68,Q+48,20);UI.Txt(N(Top[I].Key),X+82,Q+48.5,15.5,Brick,0,0,1,true);
        if(!Fix.Id.IsNone()){const double B=UI.Len(Fix.Label,14.5,0,true)+22;UI.Button(X+W-18-B,Q+35,B,30,Fix.Label,Fix.Id,Fix.A,Fix.B,Primary);}
    }
    U+=FMath::Min(3,Top.Num())*80;
    // And what they like, as far as there is room
    TMap<FString,int> Praise_;for(const auto& R:L.People){TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);for(const auto& Part:Parts)if(Part.Value>0)++Praise_.FindOrAdd(Part.Label);}
    Praise_.ValueSort([](int A,int B){return A>B;});
    if(Praise_.Num()&&U+70<Y+H)
    {
        U+=14;UI.Txt(TEXT("好评"),X+18,U,17,Ink,0,0,1,true);U+=26;
        for(const auto& One:Praise_){if(U+14>Y+H)break;UI.Txt(One.Key,X+20,U,14.5,Muted,0,W-110);UI.Txt(N(One.Value),X+W-20,U,15,Pine,2,0,1,true);U+=26;}
    }
}
void Preview(AHarborHUD& UI,double X,double Y,double W,double H,const FSim& G,const FTILand& L,const FTIPerson& R)
{
    using namespace Tide;
    UI.Round(X,Y,W,H,20,Soft,.7);UI.Dot(X+W*.5,Y+82,66,MoodPaper(R.Mood));UI.Face(PortraitIndex(R),X+W*.5,Y+82,134);
    UI.Txt(R.Name,X+W*.5,Y+168,23,Ink,1,W-20,1,true);UI.Txt(R.Notice?FString(TEXT("准备离职")):Doing(G,L,R),X+W*.5,Y+194,15,R.Notice?Brick:Muted,1,W-20);
    UI.Txt(N(R.Age)+TEXT(" 岁"),X+W*.5,Y+219,15,Muted,1);
    double U=Y+248;const auto* Job=L.ById(R.Work);
    auto Row=[&](int Icon,const FString& Text,uint32 Tint=Ink){UI.Icon(Icon,X+30,U,26);UI.Txt(Text,X+50,U+.5,15,Tint,0,W-62,1,Tint!=Ink);U+=30;};
    Row(MoodIcon(R.Mood),TEXT("心情 ")+N(R.Mood),R.Mood<45?Brick:Ink);
    if(Job)Row(Shopfront,Plans[Job->Kind].Label);
    else if(R.Adult())Row(Recruit,TEXT("待业"),Brick);
    if(R.Adult()){Row(Harbor::Vote,FactionNames[FactionOf(G,R)]);Row(Purse,Tens(R.Balance),R.Balance<60?Brick:Ink);}else Row(SchoolCap,R.Learning?TEXT("已入学"):TEXT("未入学"));
    TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);Parts.StableSort([](const FMoodPart& A,const FMoodPart& B){return A.Value<B.Value;});
    U+=4;UI.Rect(X+18,U-10,W-36,1,Rule);
    for(int I=0;I<FMath::Min(3,Parts.Num());++I){const auto& Part=Parts[I];if(Part.Value>=0&&I>1)break;UI.Txt(Part.Label,X+20,U+8,14.5,Muted,0,W-80);UI.Txt(Sign(Part.Value),X+W-20,U+8,15,Part.Value<0?Red:Pine,2,0,1,true);U+=25;}
}
void CitizensScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& L=G.Here();
    if(P.Tab!=List.Filter){List.Filter=FMath::Clamp(P.Tab,0,3);if(List.Filter!=1)List.Why=-1;}
    int Unhappy=0,Friendly=0,Idle=0;for(const auto& R:L.People){Unhappy+=Sad(R);Friendly+=R.Age<18;Idle+=R.Adult()&&!R.Work;}
    double X,Y;UI.Frame(X,Y,1200,704,TEXT("国民"),Friends);{UI.Icon(Bed,X+192,Y+46,30);UI.Txt(Ratio(L.People.Num(),L.Housing()),X+212,Y+47,18,L.People.Num()>=L.Housing()?Red:Muted,0,0,1,true);UI.Hit(X+176,Y+28,120,38,NAME_None,0,0,TEXT("住房"));}
    UI.Tabs(X+26,Y+102,560,{TEXT("全部"),TEXT("不满 ")+N(Unhappy),TEXT("少年 ")+N(Friendly),TEXT("失业 ")+N(Idle)});
    UI.Segments(X+610,Y+102,256,40,{TEXT("心情"),TEXT("存款"),TEXT("手艺")},List.Sort,TEXT("SortBy"),0);
    const auto All=Roster(G,L);P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(All.Num()-1)/PerPage));
    if(List.Filter==1&&List.Why>=0)
    {
        const FString Text=FString(WhyNames[List.Why]);const double Wide=UI.Len(Text,14.5,0,true)+54;
        UI.Hover(X+26,Y+150,Wide,28,TEXT("WhoSad"),-1);UI.Round(X+26,Y+150,Wide,28,14,Butter);UI.Txt(Text,X+40,Y+164,14.5,Umber,0,0,1,true);Cross(UI,X+26+Wide-17,Y+164,4,2,Umber);
    }
    const double Top=Y+(List.Filter==1&&List.Why>=0?186:156),Cell=105.,Tall=(Y+640-Top)/Rows_;
    int Over=0;
    for(int K=0;K<PerPage&&P.Scroll*PerPage+K<All.Num();++K)
    {
        const auto& R=*All[P.Scroll*PerPage+K];const double A=X+26+(K%PerRow)*Cell,U=Top+(K/PerRow)*Tall,Wd=Cell-8,Ht=Tall-8;
        FArrive In(UI,1+K/PerRow+K%PerRow/3,UI.PageSince);
        const double H=UI.Hover(A,U,Wd,Ht,TEXT("Resident"),R.Id),Down=UI.Push(TEXT("Resident"),R.Id);
        if(H>.02)Over=R.Id;
        const double Q=U-H*3+Down*2,Size=FMath::Min(68.,Ht-40);
        if(H>.02)UI.Shade(A,Q+2,Wd,Ht,16,.10*H);
        UI.Round(A,Q,Wd,Ht,16,H>.02?Fresh:Soft,H>.02?1.:.62);
        UI.Dot(A+Wd*.5,Q+8+Size*.5,Size*.5,MoodPaper(R.Mood));UI.Face(Tide::PortraitIndex(R),A+Wd*.5,Q+8+Size*.5,Size*(1+.06*H));
        UI.Txt(R.Name,A+Wd*.5,Q+Ht-23,14.5,Ink,1,Wd-6,1,true);
        // The mood as a bar, the friendship when sorted by it, the hands when sorted by them
        if(List.Sort==2){const int Stars=Tide::StarsOf(R);for(int I=0;I<5;++I)UI.Icon(Star,A+Wd*.5+(I-2)*12,Q+Ht-9,11.5,I<Stars?1.:.17);}
        else {const int V=List.Sort==1?FMath::Clamp(R.Balance/8,2,100):R.Mood;UI.Round(A+18,Q+Ht-11,Wd-36,5,2.5,Rule);UI.Round(A+18,Q+Ht-11,FMath::Max(5.,(Wd-36)*V*.01),5,2.5,List.Sort==1?Gold:R.Mood<45?Coral:R.Mood<58?Gold:Jade);}
        // What is wrong, or what they want from you
        const int Badge=R.Notice?int(Warn):Sad(R)?WhyIcons[WhyOf(G,L,R)]:R.ActiveStoryId>0?int(Mail):-1;
        if(Badge>=0){const double C=A+Wd-17,Cy=Q+17;UI.Dot(C,Cy,13.5,Fresh);UI.Dot(C,Cy,12,Sad(R)||R.Notice?Blush:Butter);UI.Icon(Badge,C,Cy,19);}
        if(R.Resting){UI.Dot(A+17,Q+17,12,Fresh);UI.Icon(Sleepy,A+17,Q+17,20);}
    }
    if(All.IsEmpty())
    {
        UI.Icon(List.Filter==1?Like:List.Filter==2?SchoolCap:Coffee,X+446,Y+370,150,.4);
    }
    UI.Paging(X+26,Y+646,320,All.Num(),PerPage);
    if(Over){List.Hover=Over;List.Left=P.T;}
    const auto* Shown=P.T-List.Left<.12?L.Person(List.Hover):nullptr;
    if(Shown)Preview(UI,X+886,Y+102,288,534,G,L,*Shown);else Island(UI,X+886,Y+102,288,534,G,L);
    UI.PageButton(X+886,Y+646,288,44,TEXT("员工管理"),EPage::Staff,Recruit,Primary);
}
// ---- a conversation
void Say(const AIslandCaptain& P,const FString& Text,int Topic){Chatting.Say(P,Text);Chatting.Topic=Topic;}
void Read(const AIslandCaptain& P,const FString& Text,int Topic){Chatting.Read(P,Text);Chatting.Topic=Topic;}
TArray<FAnswer> Choices(const FSim& G,const FTILand& L,const FTIPerson& R)
{
    using namespace Tide;
    TArray<FAnswer> Out;
    const auto* Job=L.ById(R.Work);const bool Mine=Job&&Job->Owner!=R.Id&&R.Adult();
    const int Wish=FMath::Clamp(R.Wish,0,int(CountItems)-1);const bool CanGive=R.GiftDay!=G.S.Day&&G.Has(Wish,1);
    const auto* Story=PersonalStoryFor(R);const bool Asked=Story&&R.ActiveStoryId==Story->Id,Ready=Asked&&G.CanCompletePersonalStory(R.Id);
    const FAnswer Give{TEXT("给，拿着"),TEXT("Gift"),R.Id,0,-1,Wish,TEXT("好感 +18"),true},Bye{TEXT("再见"),TEXT("Back"),0,0,Harbor::Forward};
    if(Chatting.Topic==TopicWelcome){Out.Add({TEXT("好"),TEXT("Back"),0,0,Harbor::Tick,-1,FString(),true});return Out;}
    if(Chatting.Topic==TopicHow)
    {
        if(Chatting.Worst.Value<=-3)
        {
            if(Mine&&Chatting.Worst.Why==WhyPay&&R.Raise<RaiseTop)Out.Add({TEXT("给你涨 20"),TEXT("TalkRaise"),R.Id,0,Coin,-1,TEXT("日薪 +20")});
            if(Mine&&Chatting.Worst.Why==WhyTired&&!R.AwayFor)Out.Add({TEXT("明天歇一天"),TEXT("TalkRest"),R.Id,0,Sleepy});
            if(Chatting.Worst.Kind>=0)Out.Add({TalkPromise(Chatting.Worst.Kind),TEXT("PlanNear"),Chatting.Worst.Kind,R.Home,Hammer});
        }
        if(Mine&&!(R.Listened&&G.S.Day-R.Listened<5))Out.Add({TEXT("来，坐下说"),TEXT("TalkHear"),R.Id,0,Coffee,-1,TEXT("心情 +")});
        Out.Add({TEXT("知道了"),TEXT("Ask"),TopicHello});
        return Out;
    }
    if(Chatting.Topic==TopicWish)
    {
        if(CanGive)Out.Add(Give);
        else if(R.GiftDay!=G.S.Day){const auto From=SourceOf(G,L,Wish,1);if(!From.Fix.Id.IsNone())Out.Add({From.Fix.Id==TEXT("Withdraw")?TEXT("仓库里有，我拿一个"):TEXT("我去买一个"),From.Fix.Id,From.Fix.A,From.Fix.B,-1,Wish});}
        Out.Add({TEXT("记住了"),TEXT("Ask"),TopicHello});return Out;
    }
    if(Chatting.Topic==TopicNews){Out.Add({TEXT("还有呢？"),TEXT("Ask"),TopicNews,1,Bubbles});Out.Add({TEXT("知道了"),TEXT("Ask"),TopicHello});return Out;}
    if(Chatting.Topic==TopicStory&&Asked)
    {
        if(Ready)Out.Add({TEXT("给，都齐了"),TEXT("Story"),R.Id,0,-1,Story->Item,TEXT("×")+N(Story->Quantity),true});
        else
        {
            const auto From=SourceOf(G,L,Story->Item,Story->Quantity);
            if(!From.Fix.Id.IsNone())Out.Add({From.Fix.Id==TEXT("Withdraw")?TEXT("仓库里有，我去拿"):TEXT("我去买"),From.Fix.Id,From.Fix.A,From.Fix.B,-1,Story->Item,From.Where});
            if(!L.Built(Story->Facility)&&!G.Locked(Story->Facility))Out.Add({TEXT("我去建")+FString(Plans[Story->Facility].Label),TEXT("PlanNear"),Story->Facility,R.Home,Hammer});
        }
        Out.Add({TEXT("回头给你"),TEXT("Ask"),TopicHello});return Out;
    }
    if(Ready)Out.Add({TEXT("交付"),TEXT("Story"),R.Id,0,-1,Story->Item,StoryTitle(R),true});
    else if(Asked)Out.Add({TEXT("找我什么事？"),TEXT("Ask"),TopicStory,0,Mail});
    if(CanGive)Out.Add(Give);
    Out.Add({TEXT("最近怎么样？"),TEXT("Ask"),TopicHow,0,Bubbles});
    if(!CanGive)Out.Add({TEXT("缺什么不？"),TEXT("Ask"),TopicWish,0,Present});
    Out.Add({TEXT("有什么新鲜事？"),TEXT("Ask"),TopicNews,0,Megaphone});
    if(R.Notice&&Mine)Out.Add({TEXT("别走，坐下说"),TEXT("TalkHear"),R.Id,0,Coffee});
    Out.Add(Bye);
    return Out;
}
FVector2D MouthOf(AHarborHUD& UI,const FTIPerson& R)
{
    auto& P=*UI.Captain;const auto* Drawn=P.Scene?P.Scene->RenderPos.Find(R.Id):nullptr;
    return MouthAt(UI,P.Game.S.Local,Drawn?*Drawn:R.Position,R.Age<14?165:210);
}
void Speak(AHarborHUD& UI,FVector2D Mouth,const FTIPerson& R){Bubble(UI,Mouth,Chatting,R.Name,Tide::PortraitIndex(R));}
void FlyGift(AHarborHUD& UI,FVector2D Mouth)
{
    // The present flies over, hearts come back
    auto& P=*UI.Captain;if(P.Subtle)return;
    if(Chatting.Gift>=0)
    {
        const double Age=P.T-Chatting.Flew,T=Age/.55;
        if(T<1){const FVector2D A(UI.W*.5,UI.H-120),B=Mouth+FVector2D(0,70),At=FMath::Lerp(A,B,Ease(T))-FVector2D(0,FMath::Sin(T*PI)*90);UI.Good(Chatting.Gift,At.X,At.Y,78-22*T,1);}
        else if(Age>2)Chatting.Gift=-1;
    }
    HeartsUp(UI,Mouth,Chatting.Heart);
}
void ChatScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;auto& L=G.Here();
    const auto* R=L.Person(P.Focus);if(!R)R=L.Person(P.Pick);if(!R){P.Show(EPage::Play);return;}
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    if(Chatting.Who!=R->Id||Chatting.Epoch!=P.Epoch||Chatting.Reward||Chatting.Page!=UI.PageSince)
    {
        const bool Again=Chatting.Reward&&Chatting.Who==R->Id,First=Chatting.CountEpoch==P.Epoch&&G.S.TotalTalk>Chatting.Count;
        Chatting=FTalk();Chatting.Who=R->Id;Chatting.Epoch=P.Epoch;Chatting.Page=UI.PageSince;Chatting.Heart.Value=R->Affinity;Chatting.Heart.Shown=R->Affinity;Chatting.GiftDay=R->GiftDay;
        Say(P,Again?FString(TEXT("还有别的事吗？")):TalkHello(G,L,*R),TopicHello);
        // The first word of the day already counted when the page opened.
        if(First&&!Again){auto& H=Chatting.Heart;H.By=FMath::Min(R->Affinity,8+int(G.Bonus(EBonus::AffinityGain)));H.Shown-=H.By;H.Rose=P.T;}
    }
    if(P.Tab==1){P.Tab=0;if(R->ActiveStoryId>0)Read(P,StoryText(*R),TopicStory);}
    Chatting.Heart.Follow(P,R->Affinity);
    if(R->GiftDay!=Chatting.GiftDay){Chatting.GiftDay=R->GiftDay;Chatting.Gift=FMath::Clamp(R->Wish,0,int(CountItems)-1);Chatting.Flew=P.T;Say(P,TalkThanks(G,*R),TopicHello);}
    if(G.GoodNews)P.Hint=0; // the bubble says it already
    Dim(UI);
    UI.Hits.Add({0,0,UI.W,UI.H,TEXT("TalkOn"),0,0});
    const FVector2D Mouth=MouthOf(UI,*R);
    TimePlate(UI,false);HeartPlate(UI,Chatting.Heart,Closeness(R->Affinity));
    Speak(UI,Mouth,*R);
    if(Chatting.Left.IsEmpty())Answers(UI,Chatting,Choices(G,L,*R));
    FlyGift(UI,Mouth);
}
void RewardScreen(AHarborHUD& UI)
{
    // The last word of a favour, told in the same place, with what they give you in return.
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;auto& L=G.Here();
    const auto* R=L.Person(P.Focus);
    const auto* Story=R&&R->StoryStage>0?PersonalStoryDefinition((R->StoryArc+1)*100+R->StoryStage):nullptr;
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    if(R&&(!Chatting.Reward||Chatting.Who!=R->Id||Chatting.Epoch!=P.Epoch))
    {
        const double Shown=Chatting.Who==R->Id?Chatting.Heart.Shown:R->Affinity;
        Chatting=FTalk();Chatting.Reward=true;Chatting.Who=R->Id;Chatting.Epoch=P.Epoch;Chatting.Heart.Value=R->Affinity;Chatting.Heart.Shown=Shown;
        Read(P,Story?FString(Story->Thanks):FString(TEXT("“多谢总统，帮大忙了。”")),TopicStory);if(Story){Chatting.Gift=Story->Item;Chatting.Flew=P.T;}
    }
    UI.Mask(5,0,UI.H-300,UI.W,300,0x0d2230,.42);UI.Mask(6,0,0,UI.W,150,0x0d2230,.18);
    UI.Hits.Add({0,0,UI.W,UI.H,TEXT("TalkOn"),0,0});
    TimePlate(UI,false);
    if(R)
    {
        const FVector2D Mouth=MouthOf(UI,*R);HeartPlate(UI,Chatting.Heart,Closeness(R->Affinity));Speak(UI,Mouth,*R);FlyGift(UI,Mouth);
    }
    const double Wide=Story?680.:200.,X=(UI.W-Wide)*.5,Y=UI.H-126,In=P.Subtle?1.:Ease((P.T-UI.PageSince-.25)/.2);
    FArrive Hold(UI,0,-9,0,0);UI.Opacity*=FMath::Max(.02,In);const double Q=Y+(1-In)*26;
    UI.Shade(X,Q,Wide,88,26,.26);UI.Round(X,Q,Wide,88,26,Fresh,.98);UI.Hit(X,Y,Wide,88,NAME_None);
    if(Story)
    {
        const double Pop=P.Subtle?1.:Ease((P.T-UI.PageSince-.45)/.22);
        UI.Good(Story->RewardItem,X+52,Q+44,64*Pop);
        UI.Txt(FString(Goods[Story->RewardItem].Label)+TEXT(" ×")+N(Story->RewardQuantity),X+94,Q+44.5,20,Ink,0,210,1,true);
        UI.Icon(Coin,X+318,Q+44,34*Pop);UI.Txt(Tens(Story->Cash),X+340,Q+44.5,20,Amber,0,150,1,true);UI.Icon(Flame,X+430,Q+44,28*Pop);UI.Txt(TEXT("+1"),X+446,Q+44.5,17,Muted,0,0,1,true);
    }
    UI.Button(X+Wide-182,Q+18,164,52,TEXT("收下"),TEXT("Back"),0,0,Primary,Present);
}
}
namespace Harbor
{
bool PeoplePages(AHarborHUD& UI,EPage Page)
{
    switch(Page)
    {
    case EPage::Citizens:CitizensScreen(UI);return true;
    case EPage::Person:PersonScreen(UI);return true;
    case EPage::Chat:ChatScreen(UI);return true;
    case EPage::StoryReward:RewardScreen(UI);return true;
    default:return false;
    }
}
void PeopleTick(AIslandCaptain& P)
{
    if(P.Page!=EPage::Chat){Chatting.Count=P.Game.S.TotalTalk;Chatting.CountEpoch=P.Epoch;}
}
void BackToPeople(AIslandCaptain& P)
{
    const int Id=P.Focus;P.Show(EPage::Citizens,0,List.Filter);
    P.Scroll=FMath::Max(0,Roster(P.Game,P.Game.Here()).IndexOfByPredicate([Id](const FTIPerson* R){return R->Id==Id;})/PerPage);
}
void PeopleCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom)
{
    const auto& L=P.Game.Here();const auto* R=L.Person(P.Focus);if(!R)return;
    const auto* Drawn=P.Scene?P.Scene->RenderPos.Find(R->Id):nullptr;
    if(P.Page==EPage::Person)
    {
        if(!Drawn&&P.Scene&&P.Scene->Staged)
        {
            // Indoors: show the house they are in.
            if(const auto* In=HouseOf(L,*R)){Target=Tide::Pt(In->Cell);Zoom=2700;Pitch=-36;Yaw=ClearYaw(P,MakeArrayView(&Target,1),26.+In->Turn*90.,70,Pitch,In->Id);PanelView(P,Target,Yaw,Pitch,Zoom);return;}
        }
        Target=Drawn?*Drawn:R->Position;Zoom=1800;Pitch=-39;Yaw=ClearYaw(P,MakeArrayView(&Target,1),P.Game.S.Camera,180,Pitch);
        PanelView(P,Target,Yaw,Pitch,Zoom);return;
    }
    SideView(P,Drawn?*Drawn:R->Position,Target,Yaw,Pitch,Zoom);
}
bool PeopleCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    using namespace Tide;
    auto& G=P.Game;auto& L=G.Here();
    if(Id==TEXT("NextPerson"))
    {
        auto All=Roster(G,L);if(!All.ContainsByPredicate([&](const FTIPerson* R){return R->Id==P.Focus;})){All.Reset();for(const auto& R:L.People)All.Add(&R);}
        if(All.Num()){const int At=All.IndexOfByPredicate([&](const FTIPerson* R){return R->Id==P.Focus;});P.Focus=All[(FMath::Max(0,At)+A+All.Num())%All.Num()]->Id;P.Tab=0;}
        return true;
    }
    if(Id==TEXT("SortBy")){List.Sort=FMath::Clamp(B,0,2);P.Scroll=0;return true;}
    if(Id==TEXT("WhoSad")){P.Tab=List.Filter=1;List.Why=A;P.Scroll=0;return true;}
    if(Id==TEXT("Fetch")){P.Show(EPage::Shop,A,0);P.Pick=A;P.Qty=FMath::Clamp(B,1,99);return true;}
    if(Id==TEXT("TalkOn"))
    {
        Chatting.Turn(P);
        return true;
    }
    auto* R=L.Person(P.Focus);
    if(Id==TEXT("Ask"))
    {
        if(!R)return true;P.Sfx(9);
        switch(A)
        {
        case TopicHow:Say(P,TalkHow(G,L,*R,Chatting.Worst),TopicHow);break;
        case TopicWish:Say(P,TalkWish(G,*R),TopicWish);break;
        case TopicNews:Chatting.Round=B?Chatting.Round+1:0;Say(P,TalkNews(G,L,*R,Chatting.Round),TopicNews);break;
        case TopicStory:Read(P,StoryText(*R),TopicStory);break;
        default:Say(P,R->ActiveStoryId>0?FString(TEXT("那件事您可别忘了。")):FString(TEXT("还有别的事吗？")),TopicHello);break;
        }
        return true;
    }
    if(Id==TEXT("TalkRaise")){if(R&&GiveRaise(G,R->Id,2))Say(P,Harbor::TalkRaise(G,*R),TopicHello);return true;}
    if(Id==TEXT("TalkRest")){if(R&&GiveDayOff(G,R->Id))Say(P,Harbor::TalkRest(G,*R),TopicHello);return true;}
    if(Id==TEXT("TalkHear")){if(R){const bool Wanted=R->Notice>0;if(HearOut(G,R->Id))Say(P,TalkHeard(G,*R,Wanted,!R->Notice),TopicHello);}return true;}
    return false;
}
}
