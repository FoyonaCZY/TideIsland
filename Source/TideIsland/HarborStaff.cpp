#include "HarborStaff.h"
#include "HarborHUD.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandStaff.h"

using namespace Harbor;

namespace
{
struct FStaffView {bool Moving=false;int Who=0;} StaffView;

int StaffFace(int Mood){return Mood>=80?Love:Mood>=58?Happy:Mood>=40?Flat:Angry;}
void SkillStars(AHarborHUD& UI,double X,double Y,double Size,int Stars)
{
    for(int I=0;I<5;++I)UI.Icon(Star,X+Size*.5+I*Size*1.02,Y,Size,I<Stars?1.:.17);
}
struct FTag {FString Text;uint32 Back=Soft,Fore=Muted;};
FTag StateTag(const Tide::FSim& G,const FTIPerson& R)
{
    if(R.Notice)return {TEXT("准备离职"),Blush,0xb3322f};
    if(Tide::OnLeave(R,G.S.Day))return R.AwayFor==Tide::LeaveTraining?FTag{TEXT("培训中"),Sky,0x2463ad}:FTag{TEXT("放假"),Butter,0x8a5a00};
    if(R.AwayFor)return R.AwayFor==Tide::LeaveTraining?FTag{TEXT("明天培训"),Sky,0x2463ad}:FTag{TEXT("明天放假"),Butter,0x8a5a00};
    if(R.Resting)return {TEXT("休息"),Butter,0x8a5a00};
    if(!R.Work)return {TEXT("空闲"),Soft,Muted};
    if(R.Mood<45)return {TEXT("不满"),Blush,0xb3322f};
    if(R.Streak>6)return {FString::Printf(TEXT("连续 %d 天"),R.Streak),Blush,0xb3322f};
    return {TEXT("在岗"),Leaf,0x0b7d73};
}
bool Leads(const Tide::FSim& G,int Person){return G.S.Market.Shops.ContainsByPredicate([&](const auto& Shop){return Shop.Manager==Person;});}
int Concern(const Tide::FSim& G,const FTIPerson& R){return (R.Notice?1000:0)+(R.Mood<45?400:0)+(R.Streak>6?200+R.Streak:0)+(Tide::OnLeave(R,G.S.Day)?20:0)+(100-R.Mood);}

void StaffList(AHarborHUD& UI,double X,double Y,const Tide::FSim& G,const FTILand& L)
{
    auto& P=*UI.Captain;
    UI.Tabs(X,Y,470,{TEXT("全部"),TEXT("问题"),TEXT("空闲")});
    TArray<const FTIPerson*> Rows;
    for(const auto& R:L.People)
    {
        if(!R.Adult())continue;
        const auto* Job=L.ById(R.Work);if(Job&&Job->Owner==R.Id)continue; // runs their own shop
        const bool Trouble=R.Notice||R.Mood<45||R.Streak>6;
        if(P.Tab==0?R.Work!=0:P.Tab==1?Trouble&&R.Work:!R.Work)Rows.Add(&R);
    }
    Rows.StableSort([&](const FTIPerson& A,const FTIPerson& B){return Concern(G,A)>Concern(G,B);});
    if(P.Focus&&!Rows.ContainsByPredicate([&](const FTIPerson* R){return R->Id==P.Focus;})&&!L.Person(P.Focus))P.Focus=0;
    if(!P.Focus&&Rows.Num())P.Focus=Rows[0]->Id;
    constexpr int Per=8;P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Rows.Num()-1)/Per));
    for(int K=0;K<Per&&P.Scroll*Per+K<Rows.Num();++K)
    {
        const auto& R=*Rows[P.Scroll*Per+K];const auto* Job=L.ById(R.Work);
        const double U=Y+56+K*59.,A=UI.Hover(X,U,470,53,TEXT("Staff"),R.Id);
        UI.Card(X,U,470,53,14,A,R.Id==P.Focus);
        UI.Dot(X+32,U+26.5-A*2,21,R.Mood<45?Blush:Leaf);UI.Face(Tide::PortraitIndex(R),X+32,U+26.5-A*2,42);
        const double Name=UI.Len(R.Name,17,0,true);
        UI.Txt(R.Name,X+64,U+18-A*2,17,Ink,0,120,1,true);
        if(Leads(G,R.Id))UI.Icon(Crown,X+76+Name,U+17-A*2,19);
        UI.Txt(Job?Tide::Plans[Job->Kind].Label:TEXT("–"),X+64,U+38-A*2,14,Muted,0,170);
        SkillStars(UI,X+240,U+18-A*2,14,Tide::StarsOf(R));
        UI.Meter(X+241,U+36-A*2,70,5,R.Mood*.01,R.Mood<45?Coral:R.Mood<60?Gold:Jade,Rule);
        const auto Tag=StateTag(G,R);const double Wide=UI.Len(Tag.Text,13.5,0,true)+22;
        UI.Chip(X+458-Wide,U+14-A*2,Wide,Tag.Text,Tag.Back,Tag.Fore,25);
    }
    if(Rows.IsEmpty())
    {
        UI.Icon(P.Tab==1?Like:Recruit,X+235,Y+270,150,.35);
    }
    UI.Paging(X,Y+536,470,Rows.Num(),Per);
}
void Moving(AHarborHUD& UI,double X,double Y,const Tide::FSim& G,const FTILand& L,const FTIPerson& R)
{
    UI.Card(X,Y,680,238,18);
    UI.Txt(TEXT("调岗"),X+20,Y+27,18.5,Ink,0,360,1,true);
    UI.Button(X+572,Y+10,92,34,TEXT("取消"),TEXT("StaffMove"),0,0,OnLight);
    TArray<const FTIPlace*> Places;
    for(const auto& B:L.Places)if(!B.Owner&&Tide::Plans[B.Kind].Jobs&&B.JobSlots()&&B.Id!=R.Work)Places.Add(&B);
    // Where hands are missing comes first.
    Places.StableSort([](const FTIPlace& A,const FTIPlace& B){return A.JobSlots()-A.Jobs>B.JobSlots()-B.Jobs;});
    for(int I=0;I<FMath::Min(8,Places.Num());++I)
    {
        const auto& B=*Places[I];const double A=X+14+(I%4)*164.,U=Y+52+(I/4)*90.,Over=UI.Hover(A,U,158,84,TEXT("StaffPost"),R.Id,B.Id);
        UI.Round(A,U,158,84,14,Over>0?Leaf:Soft,Over>0?1.:.75);
        UI.Drawing(B.Kind,A+40,U+42-Over*2,70,1,B.Level);
        UI.Txt(Tide::Plans[B.Kind].Label,A+78,U+30,15,Ink,0,76,1,true);
        const int Short=B.JobSlots()-B.Jobs;
        UI.Txt(Ratio(B.Jobs,B.JobSlots()),A+78,U+53,14,Short>0?Red:Muted,0,76,1,Short>0);
    }
    if(R.Post){UI.Hit(X+400,Y+10,160,34,TEXT("StaffPost"),R.Id,0);UI.Txt(TEXT("取消固定"),X+556,Y+27,14.5,0x0b7d73,2,0,1,true);}
    (void)G;
}
void StaffCard(AHarborHUD& UI,double X,double Y,const Tide::FSim& G,const FTILand& L,const FTIPerson& R)
{
    const auto* Job=L.ById(R.Work);const bool Boss=Leads(G,R.Id);
    UI.Card(X,Y,680,140,20);
    UI.Round(X+14,Y+14,112,112,24,R.Mood<45?Blush:0xdff2ef);UI.Face(Tide::PortraitIndex(R),X+70,Y+70,112);
    UI.Txt(R.Name,X+146,Y+34,26,Ink,0,190,1,true);
    double Next=X+158+UI.Len(R.Name,26,0,true);
    const auto& Talent=Tide::Talents[Tide::TalentOf(R)];
    const double Tw=UI.Len(Talent.Label,14.5,0,true)+24;UI.Chip(Next,Y+21,Tw,Talent.Label,Butter,0x8a5a00,26);
    UI.Hit(Next,Y+21,Tw,26,NAME_None,0,0,FString(Talent.Info));Next+=Tw+8;
    if(Boss)UI.Chip(Next,Y+21,58,TEXT("店长"),Sea,White,26);
    UI.Txt(Job?Tide::Plans[Job->Kind].Label:TEXT("待业"),X+146,Y+64,16,Muted,0,380,1,true);
    {
        const auto Lines=UI.Wrapped(StaffQuote(G,L,R),17,500,2);
        for(int I=0;I<Lines.Num();++I)UI.Txt(Lines[I],X+146,Y+94+I*23,17,Ink,0,512);
    }
    UI.Button(X+562,Y+16,100,36,TEXT("前往"),TEXT("Resident"),R.Id,0,OnLight);
    double Top=Y+150;
    if(R.Notice)
    {
        const int Left=FMath::Max(0,R.Notice+Tide::NoticeDays-G.S.Day);
        UI.Round(X,Top,680,84,18,Blush);UI.Icon(Warn,X+34,Top+42,40);
        UI.Txt(Left>0?FString::Printf(TEXT("%d 天后离开"),Left):FString(TEXT("明早离开")),X+66,Top+42,21,0x8f2420,0,220,1,true);
        const bool Talked=R.Listened&&G.S.Day-R.Listened<5;
        UI.Button(X+290,Top+20,142,44,TEXT("加薪 +60"),TEXT("StaffRaise"),R.Id,6,Primary,-1,R.Raise+6<=Tide::RaiseTop);
        UI.Button(X+440,Top+20,120,44,TEXT("谈话"),TEXT("StaffTalk"),R.Id,0,Neutral,-1,!Talked,Talked?TEXT("5 天一次"):TEXT(""));
        UI.Button(X+568,Top+20,98,44,TEXT("批准"),TEXT("StaffGo"),R.Id,0,Danger);
        Top+=94;
    }
    // Facts
    const double Cell=164,Tall=R.Notice?46:78;const bool Flat_=R.Notice>0; // one line when the warning takes the room
    const TCHAR* Names[]={TEXT("心情"),TEXT("手艺"),TEXT("日薪"),TEXT("连续工作")};
    for(int I=0;I<4;++I){UI.Card(X+I*172,Top,Cell,Tall,16);UI.Txt(Names[I],X+I*172+16,Top+(Flat_?23:20),14,Muted);}
    const FString Values[]={N(R.Mood),FString(),N((R.Work?R.Wage:Tide::PayOf(L,R))*10),N(R.Streak)+TEXT(" 天")};
    for(int I=0;I<4;++I)
    {
        const uint32 Tint=(I==0&&R.Mood<45)||(I==3&&R.Streak>6)?Red:Ink;
        if(I==1){SkillStars(UI,Flat_?X+172+Cell-14-17*5.08:X+172+14,Top+Tall-(Flat_?23:25),Flat_?17:25,Tide::StarsOf(R));continue;}
        if(Flat_)UI.Txt(Values[I],X+I*172+Cell-14,Top+23,18,Tint,2,0,1,true);else UI.Txt(Values[I],X+I*172+16,Top+Tall-24,I?22:25,Tint,0,120,1,true);
    }
    if(!Flat_)UI.Icon(StaffFace(R.Mood),X+132,Top+Tall*.5,40);
    if(R.Raise&&!Flat_)UI.Txt(TEXT("+")+N(R.Raise*10),X+344+Cell-14,Top+20,13.5,0x0b7d73,2,0,1,true);
    Top+=Tall+10;
    if(StaffView.Moving&&StaffView.Who==R.Id){Moving(UI,X,Top,G,L,R);return;}
    const double Room=Y+466-Top;
    // Why the mood is what it is
    UI.Card(X,Top,334,Room,18);
    UI.Txt(TEXT("心情"),X+18,Top+25,17.5,Ink,0,300,1,true);
    TArray<Tide::FMoodPart> Parts;const int Goal=Tide::MoodGoal(G,L,R,&Parts);
    Parts.StableSort([](const Tide::FMoodPart& A,const Tide::FMoodPart& B){return FMath::Abs(A.Value)>FMath::Abs(B.Value);});
    const int Fit=FMath::Max(1,int((Room-74)/25));
    for(int I=0;I<FMath::Min(Fit,Parts.Num());++I)
    {
        const auto& Part=Parts[I];const double U=Top+56+I*25;
        UI.Txt(Part.Label,X+18,U,15.5,Muted,0,210);UI.Txt(Sign(Part.Value),X+316,U,16.5,Part.Value<0?Red:0x0b7d73,2,0,1,true);
    }
    if(FMath::Abs(Goal-R.Mood)>=4)UI.Txt(TEXT("→ ")+N(FMath::Clamp(Goal,1,100)),X+316,Top+25,17,Goal<R.Mood?Red:0x0b7d73,2,0,1,true);
    // What can be done
    const double Ax=X+346,Aw=334,Bw=161,Bh=FMath::Min(52.,(Room-16)/4.-6),Step=(Room+4)/4.;(void)Aw;
    const bool Away=R.AwayFor!=0;
    UI.Button(Ax,Top,Bw,Bh,TEXT("加薪 +20"),TEXT("StaffRaise"),R.Id,2,Neutral,Coin,R.Raise<Tide::RaiseTop);
    UI.Button(Ax+Bw+12,Top,Bw,Bh,TEXT("减薪 −20"),TEXT("StaffRaise"),R.Id,-2,Neutral,-1,R.Raise>0);
    UI.Button(Ax,Top+Step,Bw,Bh,TEXT("明天放假"),TEXT("StaffOff"),R.Id,0,Neutral,Sleepy,R.Work&&!Away);
    UI.Button(Ax+Bw+12,Top+Step,Bw,Bh,TEXT("谈话"),TEXT("StaffTalk"),R.Id,0,Neutral,Bubbles,!(R.Listened&&G.S.Day-R.Listened<5),TEXT("5 天一次"));
    UI.Button(Ax,Top+Step*2,Bw*2+12,Bh,R.Skill>=10?FString(TEXT("已满级")):FString::Printf(TEXT("培训  %s  %d 天"),*Tens(Tide::TrainingFee(G)),Tide::TrainingDays(L)),TEXT("StaffTrain"),R.Id,0,Neutral,Book,R.Skill<10&&!Away&&G.S.Wallet>=Tide::TrainingFee(G),TEXT("手艺 +1 星"));
    UI.Button(Ax,Top+Step*3,Bw,Bh,TEXT("调岗"),TEXT("StaffMove"),R.Id,0,Neutral,Arrows);
    const bool CanLead=Job&&!Boss&&Tide::Sells(Job->Kind)&&!Job->Owner;
    if(Boss)UI.Button(Ax+Bw+12,Top+Step*3,Bw,Bh,TEXT("卸任店长"),TEXT("ShopManager"),R.Work,0,Neutral);
    else UI.Button(Ax+Bw+12,Top+Step*3,Bw,Bh,TEXT("任命店长"),TEXT("ShopManager"),R.Work,R.Id,Neutral,Crown,CanLead,CanLead?FString(Talent.Info):FString(TEXT("需要在店铺工作")));
}
void StaffScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& L=G.Here();
    int Here=0,Off=0,Pay=0,Short=0;
    for(const auto& R:L.People)if(R.Work){(R.Resting?Off:Here)+=1;Pay+=R.Wage;}
    for(const auto& B:L.Places)if(!B.Owner)Short+=FMath::Max(0,B.JobSlots()-B.Jobs);
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("员工"),Recruit);{UI.Icon(Friends,X+196,Y+46,30);double Q=X+216;Q+=UI.Txt(N(Here),Q,Y+47,18,Muted,0,0,1,true)+18;UI.Icon(Sleepy,Q+12,Y+46,28);Q+=30;Q+=UI.Txt(N(Off),Q,Y+47,18,Muted,0,0,1,true)+18;UI.Icon(Coin,Q+12,Y+46,28);UI.Txt(Swing(-Pay),Q+30,Y+47,18,Muted,0,0,1,true);}
    if(P.Pick>0){P.Focus=P.Pick;P.Pick=0;StaffView.Moving=false;}
    StaffList(UI,X+24,Y+108,G,L);
    const auto* R=L.Person(P.Focus);
    const double A=X+512;
    if(R&&R->Adult())StaffCard(UI,A,Y+108,G,L,*R);
    else
    {
        UI.Card(A,Y+108,680,466,20);UI.Icon(Recruit,A+340,Y+340,150,.35);
    }
    // Rules for everybody
    UI.Round(A,Y+586,680,98,20,Dark);
    UI.Txt(TEXT("休息"),A+20,Y+611,15.5,0xa9bcc7);
    UI.Segments(A+16,Y+630,246,38,{Tide::RestNames[0],Tide::RestNames[1],Tide::RestNames[2]},L.RestDays,TEXT("StaffRest"),0,{TEXT("心情 −3"),FString(),TEXT("心情 +5")});
    UI.Txt(TEXT("日薪"),A+286,Y+611,15.5,0xa9bcc7);
    UI.Stepper(A+282,Y+631,184,Tens(L.Salary),TEXT("Wage"),0,1);
    UI.Txt(Short?TEXT("缺 ")+N(Short)+TEXT(" 人"):FString(),A+572,Y+611,15.5,Short?Wheat:Mint,1,190,1,true);
    UI.Button(A+486,Y+628,176,42,TEXT("自动任命"),TEXT("StaffFill"),0,0,Special,Crown);
}
}
namespace Harbor
{
FString StaffQuote(const Tide::FSim& G,const FTILand& L,const FTIPerson& R)
{
    const int K=R.Id+G.S.Day/3;
    auto One=[&](std::initializer_list<const TCHAR*> List){return FString(*(List.begin()+K%int(List.size())));};
    if(R.Notice||R.Mood<45)switch(Tide::WhyUnhappy(G,L,R))
    {
    case Tide::WhyPay:return One({TEXT("“隔壁岛给得多，我也想多攒点。”"),TEXT("“房租一交，手机一充，就剩个零头了。”")});
    case Tide::WhyTired:return One({TEXT("“我昨晚做梦都在收银。”"),TEXT("“上回休息是哪天来着？我真想不起来了。”")});
    case Tide::WhyHome:return One({TEXT("“住的那地方，晚上窗户都不敢开。”"),TEXT("“总统，我那屋您去住一晚试试？”")});
    case Tide::WhyUtilities:return One({TEXT("“洗头洗一半停水，第三回了。”"),TEXT("“空调开着开着就跳闸，这夏天怎么过。”")});
    case Tide::WhyFar:return One({TEXT("“上班走四十分钟，下班走四十分钟，在一个岛上。”"),TEXT("“每天走这么多步，邻居都以为我是送快递的。”")});
    case Tide::WhyFood:return One({TEXT("“下班连口热的都吃不上。”"),TEXT("“我泡面都吃出感情来了。”")});
    default:return One({TEXT("“也没什么大事，就是待着没劲。”"),TEXT("“我想回老家待一阵。”")});
    }
    if(Tide::OnLeave(R,G.S.Day)&&R.AwayFor==Tide::LeaveTraining)return One({TEXT("“在听课呢，老师讲得挺好，就是困。”"),TEXT("“今天学拉花，我拉了个土豆。”")});
    if(R.Resting)return One({TEXT("“今天我休息，有事明天说。”"),TEXT("“在家躺着呢，别找我。”"),TEXT("“我在海边，手机没信号。”")});
    if(!R.Work)return One({TEXT("“我在家歇着呢，有活叫我。”"),TEXT("“简历我交到总统府了，您看了没有？”")});
    if(R.Streak>6)return One({TEXT("“没事，我还能干。就是眼皮有点跳。”"),TEXT("“周末……算了，没事。”")});
    if(R.Mood>=80)return One({TEXT("“挺好的，总统您忙您的。”"),TEXT("“这活我能干到退休。”"),TEXT("“昨天有客人夸我了，夸了两遍。”"),TEXT("“我妈问我在哪儿上班，我发了张海边照片给她。”")});
    return One({TEXT("“还行，凑合过。”"),TEXT("“月底能不能涨点？我就随口一问。”"),TEXT("“今天客人还可以，就是脚疼。”"),TEXT("“总统，店里那个风扇是不是该换了。”")});
}
bool StaffPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Staff)return false;
    StaffScreen(UI);return true;
}
bool StaffLauncher(const Tide::FSim& G,Tide::FLauncher& Out)
{
    Out.Icon=Recruit;Out.Label=TEXT("员工");Out.Page=EPage::Staff;Out.Tab=0;Out.Badge=0;
    for(const auto& R:G.Here().People)Out.Badge+=R.Notice>0;
    return true;
}
bool StaffCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;
    if(A<0)A=P.Focus;
#if TIDE_TOOLS
    if(Id==TEXT("StaffNotice")){if(auto* R=G.Here().Person(P.Focus)){R->Notice=G.S.Day-1;R->Unhappy=3;R->Mood=31;R->Streak=9;}return true;} // for screenshots
#endif
    if(Id==TEXT("Staff")){StaffView.Moving=false;if(P.Page==EPage::Staff){P.Focus=A;P.Sfx(1);return true;}P.Show(EPage::Staff,A,0);P.Focus=A;return true;}
    if(Id==TEXT("StaffMove")){StaffView.Moving=A!=0&&!(StaffView.Moving&&StaffView.Who==A);StaffView.Who=A;P.Sfx(1);return true;}
    if(Id==TEXT("StaffRaise")){Tide::GiveRaise(G,A,B);return true;}
    if(Id==TEXT("StaffOff")){Tide::GiveDayOff(G,A);return true;}
    if(Id==TEXT("StaffTrain")){Tide::SendToTraining(G,A);return true;}
    if(Id==TEXT("StaffTalk")){Tide::HearOut(G,A);return true;}
    if(Id==TEXT("StaffGo")){if(Tide::LetGo(G,A))P.Focus=0;return true;}
    if(Id==TEXT("StaffPost")){if(Tide::PutAt(G,A,B))StaffView.Moving=false;return true;}
    if(Id==TEXT("StaffRest")){Tide::SetRest(G,B);return true;}
    if(Id==TEXT("StaffFill")){Tide::FillManagers(G);return true;}
    return false;
}
}
