#include "HarborRegulars.h"
#include "HarborSpeech.h"
#include "CoastalScene.h"
#include "IslandRegulars.h"
#include "IslandShops.h"
#include "IslandVisitors.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
enum ETopic:int {TopicHello,TopicMain,TopicWish};
struct FMeet : FSpeech
{
    int Who=-1,Epoch=-1,Topic=TopicHello,Wish=-1,Line=0;double Page=-1;
    FHeart Heart;FVector2D At=FVector2D::ZeroVector;    // where they stood, in case they are gone by the end of the talk
    int Gift=-1;double Flew=-9;
} Meeting;
const uint32 Papers[Tide::CountRegulars]={0xffe9b8,0xd9e8fb,0xffdbe6,0xd6f2ea,0xffe0c9,0xfbd9d6,0xcdefee,0xe6ddfa,0xdde4ea,0xfff0a8};
const FTIRegular* StateOf(const FSim& G,int Who){return G.S.Regulars.All.IsValidIndex(Who)?&G.S.Regulars.All[Who]:nullptr;}
int FaceOf(int Who){const auto& R=Tide::Regulars[Who];return Who==Tide::RegKid?R.Third:R.Face;}
void Portrait(AHarborHUD& UI,int Who,double X,double Y,double Size,double Alpha=1)
{
    // A couple shares the circle.
    UI.Dot(X,Y,Size*.5,Papers[Who],Alpha);const auto& R=Tide::Regulars[Who];
    if(Who==Tide::RegPair){UI.Face(R.Second,X+Size*.17,Y+Size*.02,Size*.78,Alpha);UI.Face(R.Face,X-Size*.17,Y+Size*.03,Size*.78,Alpha);return;}
    UI.Face(FaceOf(Who),X,Y,Size*.98,Alpha);
}
FVector2D WhereDrawn(const AIslandCaptain& P,const FTIGuest& Guest){const auto* Drawn=P.Scene?P.Scene->GuestPos.Find(Guest.Id):nullptr;return Drawn?*Drawn:Guest.Position;}
const FTIPlace* ShopWith(const FSim& G,int Kind,int Product)
{
    const auto& L=G.S.Lands[0];const FTIPlace* Any=nullptr;
    for(const auto& B:L.Places)if(!B.Owner&&B.Ready()&&(Kind<0?Tide::SellsThis(B.Kind,Product):B.Kind==Kind)){if(!Any)Any=&B;}
    return Any;
}
FString WishText(const Tide::FRegularWish& W)
{
    using namespace Tide;
    switch(W.Kind)
    {
    case WishSell:return FString(TEXT("上架"))+Products[W.Arg].Label;
    case WishCheap:return FString(Plans[W.Arg].Label)+TEXT("降价");
    case WishNoon:return FString(Plans[W.Arg].Label)+TEXT("中午营业");
    case WishLate:return FString(Plans[W.Arg].Label)+TEXT("晚上营业");
    default:return FString(TEXT("建造"))+Plans[W.Arg].Label;
    }
}
FFix WishFix(const FSim& G,const Tide::FRegularWish& W)
{
    using namespace Tide;
    if(W.Kind==WishBuild)return {TEXT("建造"),TEXT("Plan"),W.Arg,0};
    if(W.Kind==WishSell){if(const auto* B=ShopWith(G,-1,W.Arg))return {TEXT("菜单"),TEXT("Store"),B->Id,0};return {TEXT("建造"),TEXT("Plan"),Products[W.Arg].Kind,0};}
    if(const auto* B=ShopWith(G,W.Arg,-1))return W.Kind==WishCheap?FFix{TEXT("价格"),TEXT("Store"),B->Id,0}:FFix{TEXT("营业时间"),TEXT("Store"),B->Id,2};
    return {TEXT("建造"),TEXT("Plan"),W.Arg,0};
}
// ---- the talk
TArray<FAnswer> Choices(const FSim& G,int Who)
{
    using namespace Tide;
    TArray<FAnswer> Out;const auto& R=Regulars[Who];const auto& X=*StateOf(G,Who);const bool Here=RegularGuest(G,Who)!=nullptr;
    const FAnswer Bye{TEXT("再见"),TEXT("Back"),0,0,Harbor::Forward};
    if(!Here){Out.Add({X.Lives?TEXT("欢迎搬来"):TEXT("再见"),TEXT("Back"),0,0,X.Lives?int(Key):int(Harbor::Forward)});return Out;}
    if(Meeting.Topic==TopicHello&&StoryPending(G,Who))
    {
        const auto& V=R.Visits[X.Step];
        for(int I=0;I<2;++I)
        {
            const auto& C=I?V.B:V.A;FAnswer A{C.Say,TEXT("MeetAnswer"),Who,I};
            if(C.Yuan>0){A.Icon=Coin;A.Under=TEXT("−")+Tens(FMath::Max(1,FMath::RoundToInt(C.Yuan*.1)));A.Able=G.S.Wallet>=FMath::DivideAndRoundUp(C.Yuan,10);if(!A.Able)A.Under=TEXT("余额不足");}
            else if(C.Yuan<0){A.Icon=Coin;A.Under=TEXT("+")+Tens(FMath::RoundToInt(-C.Yuan*.1));}
            Out.Add(A);
        }
        return Out;
    }
    if(Meeting.Topic==TopicWish)
    {
        const auto& W=R.Wishes[FMath::Clamp(Meeting.Wish,0,3)];
        Out.Add({TEXT("行，下回来就有"),TEXT("MeetPromise"),Who,Meeting.Wish,Harbor::Tick,-1,TEXT("承诺")});
        if(W.Kind==WishBuild)Out.Add({FString(TEXT("我这就去建"))+Plans[W.Arg].Label,TEXT("MeetBuild"),Who,Meeting.Wish,Hammer,-1,Tens(FMath::RoundToInt(Plans[W.Arg].Cost*FMath::Clamp(1.-G.Bonus(EBonus::BuildDiscount,W.Arg),.2,1.)))});
        Out.Add({TEXT("这个我不敢打包票"),TEXT("MeetHonest"),Who,0});
        return Out;
    }
    const FString Why=TreatIssue(G,Who);const auto& Love=Products[R.Love];const auto* Guest=RegularGuest(G,Who);
    if(X.Treated!=G.S.Day)
    {
        FAnswer A{FString(TEXT("请你吃"))+Love.Label,TEXT("MeetTreat"),Who,0};if(Love.Need==NeedDrink&&R.Love!=12)A.Text=FString(TEXT("请你喝"))+Love.Label;
        A.Product=R.Love;A.Able=Why.IsEmpty();A.Hot=A.Able;A.Under=A.Able?TEXT("−")+Tide::Cash(Love.Price*FMath::Clamp(Guest?Guest->Size:1,1,2)):Why;Out.Add(A);
    }
    if(X.Wish>=0)Out.Add({TEXT("上回那件事"),TEXT("MeetWish"),Who,X.Wish,Clock,-1,WishText(R.Wishes[X.Wish])});
    else if(NextWish(G,Who)>=0)Out.Add({TEXT("还缺点什么？"),TEXT("MeetWish"),Who,-1,Question});
    Out.Add({TEXT("下回什么时候来？"),TEXT("MeetWhen"),Who,0,Calendar});
    Out.Add(Bye);
    return Out;
}
void TalkScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;const int Who=P.Focus;const auto* X=StateOf(G,Who);
    if(!X||!Tide::Regulars[FMath::Clamp(Who,0,int(Tide::CountRegulars)-1)].Name){P.Show(EPage::Play);return;}
    if(Meeting.Who!=Who||Meeting.Epoch!=P.Epoch){P.Show(EPage::Play);return;}
    const auto& R=Tide::Regulars[Who];if(const auto* Guest=Tide::RegularGuest(G,Who))Meeting.At=WhereDrawn(P,*Guest);
    else if(X->Lives)if(const auto* Drawn=P.Scene?P.Scene->RenderPos.Find(X->Lives):nullptr)Meeting.At=*Drawn;
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;if(G.GoodNews)P.Hint=0;
    Meeting.Heart.Follow(P,X->Bond);
    Dim(UI);UI.Hits.Add({0,0,UI.W,UI.H,TEXT("MeetOn"),0,0});
    const FVector2D Mouth=MouthAt(UI,0,Meeting.At,Who==Tide::RegKid?178:210);
    TimePlate(UI,false);HeartPlate(UI,Meeting.Heart,Tide::BondName(X->Bond));
    Bubble(UI,Mouth,Meeting,R.Name,FaceOf(Who));
    if(Meeting.Done())Answers(UI,Meeting,Choices(G,Who));
    if(Meeting.Gift>=0&&!P.Subtle)
    {
        const double Age=P.T-Meeting.Flew,T=Age/.55;
        if(T<1){const FVector2D A(UI.W*.5,UI.H-120),B=Mouth+FVector2D(0,70),At=FMath::Lerp(A,B,Ease(T))-FVector2D(0,FMath::Sin(T*PI)*90);UI.Product(Meeting.Gift,At.X,At.Y,78-22*T,1);}
        else if(Age>2)Meeting.Gift=-1;
    }
    HeartsUp(UI,Mouth,Meeting.Heart);
}
// ---- everybody you know
void Bar(AHarborHUD& UI,double X,double Y,double W,double H,int Bond)
{
    UI.Round(X,Y,W,H,H*.5,Rule);if(Bond>0)UI.Round(X,Y,FMath::Max(H,W*Bond*.01),H,H*.5,Bond>=Tide::BondFriend?0xf0466b:0xff8aa0);
    for(int At:{Tide::BondKnown,Tide::BondRegular,Tide::BondFriend})UI.Dot(X+W*At*.01,Y+H*.5,H*.34,Bond>=At?White:0xc4ced4);
}
void PersonCard(AHarborHUD& UI,const FSim& G,int Who,double X,double Y,double W,double H,bool On)
{
    const auto& R=Tide::Regulars[Who];const auto& S=*StateOf(G,Who);const bool Known=S.Visits>0,Here=S.Guest>0;
    const double A=UI.Hover(X,Y,W,H,TEXT("Select"),Who),Q=Y-A*3+UI.Push(TEXT("Select"),Who)*2;
    UI.Card(X,Q,W,H,20,On?0.:.5*A,On);const double C=X+W*.5;
    if(!Known)
    {
        Dashed(UI,C,Q+76,44,Ghost);UI.Txt(TEXT("?"),C,Q+77,42,Ghost,1,0,1,true);
        UI.Txt(TEXT("未到访"),C,Q+142,16,Muted,1,W-16,1,true);
        const FString Hint=R.Needs>=0&&!G.S.Lands[0].Built(R.Needs)?FString(TEXT("需要"))+Tide::Plans[R.Needs].Label:FString();
        UI.Txt(Hint,C,Q+166,14,Ghost,1,W-16);return;
    }
    Portrait(UI,Who,C,Q+68,102);
    if(Here){UI.Dot(C+38,Q+104,11,Fresh);UI.Dot(C+38,Q+104,8,Jade);}
    UI.Txt(R.Name,C,Q+140,18.5,Ink,1,W-14,1,true);
    Bar(UI,X+18,Q+H-72,W-36,9,S.Bond);UI.Txt(S.Lives?TEXT("国民"):Tide::BondName(S.Bond),C,Q+H-50,14.5,S.Bond>=Tide::BondFriend?0xd2305a:Ink,1,W-16,1,true);
    const FString When=S.Lives?FString(TEXT("已入住")):Here?FString(TEXT("在岛上")):Tide::RegularNext(G,Who);
    UI.Txt(When,C,Q+H-25,13.5,Here||S.Lives?Pine:Muted,1,W-12,1,Here);
    if(S.Wish>=0){UI.Dot(X+W-22,Q+22,13,Butter);UI.Icon(Clock,X+W-22,Q+22,19);}
}
void Details(AHarborHUD& UI,const FSim& G,int Who,double X,double Y,double W,double H)
{
    const auto& R=Tide::Regulars[Who];const auto& S=*StateOf(G,Who);UI.Card(X,Y,W,H,22);const double L=X+20,Wd=W-40;
    if(!S.Visits)
    {
        Dashed(UI,X+W*.5,Y+150,66,Ghost);UI.Txt(TEXT("?"),X+W*.5,Y+152,60,Ghost,1,0,1,true);
        UI.Txt(TEXT("未到访"),X+W*.5,Y+270,21,Ghost,1,Wd,1,true);
        return;
    }
    Portrait(UI,Who,L+38,Y+58,78);UI.Txt(R.Name,L+90,Y+40,23,Ink,0,Wd-92,1,true);UI.Txt(TEXT("到访 ")+N(S.Visits),L+90,Y+66,14.5,Muted,0,Wd-92);
    if(S.Stars)UI.Rating(L+89,Y+88,17,S.Stars);
    double U=Y+122;
    Heading(UI,L,U,TEXT("喜欢"),FString(),Wd);U+=18;
    UI.Round(L,U,Wd,56,15,Soft);UI.Product(R.Love,L+32,U+28,44);UI.Txt(Tide::Products[R.Love].Label,L+62,U+20,16,Ink,0,Wd-70,1,true);
    {const FString Why=S.Guest?Tide::TreatIssue(G,Who):FString();UI.Txt(Why.IsEmpty()?Tide::Cash(Tide::Products[R.Love].Price):Why,L+62,U+39,13.5,Muted,0,Wd-70);}U+=74;
    if(S.Wish>=0)
    {
        const auto& W_=R.Wishes[S.Wish];const bool Done=Tide::WishGranted(G,W_);Heading(UI,L,U,TEXT("承诺"),FString(),Wd);U+=18;
        UI.Round(L,U,Wd,62,15,Done?Leaf:Butter);UI.Txt(WishText(W_),L+16,U+22,16,Done?Pine:Umber,0,Wd-(Done?60:112),1,true);UI.Txt(Done?TEXT("已完成"):Tide::RegularNext(G,Who),L+16,U+43,13.5,Done?Pine:Umber,0,Wd-(Done?60:112));
        if(Done){UI.Dot(L+Wd-26,U+31,13,Jade);CheckMark(UI,L+Wd-26,U+31,5.5,3,White);}else {const auto Fix=WishFix(G,W_);UI.Button(L+Wd-92,U+14,80,34,Fix.Label,Fix.Id,Fix.A,Fix.B,Primary);}U+=80;
    }
    if(S.Step>0)
    {
        // What the boss said to them, like messages one has sent
        Heading(UI,L,U,TEXT("记录"),FString(),Wd);U+=17;
        for(int I=FMath::Max(0,S.Step-(S.Wish>=0?2:4));I<S.Step;++I)
        {
            const FString Said=(S.Choices&1<<I?R.Visits[I].B:R.Visits[I].A).Say;const double Wide=FMath::Min(Wd,UI.Len(Said,14.5)*1.03+26);
            UI.Round(L+Wd-Wide,U,Wide,31,13,0xbdf0cf);UI.Txt(Said,L+Wd-Wide*.5,U+16,14.5,0x14502f,1,Wide-16);U+=37;
        }
        U+=8;
    }
    // What a friend is good for
    const bool Friend=S.Bond>=Tide::BondFriend;const double Foot=Y+H-(S.Guest&&!S.Lives?152:92);
    UI.Round(L,Foot,Wd,72,16,Friend?0xffe3ea:Soft);if(Friend)HeartGlass(UI,L+34,Foot+36,46,1);else HeartGlass(UI,L+34,Foot+36,46,double(S.Bond)/Tide::BondFriend);
    UI.Txt(Friend?FString(TEXT("老朋友")):TEXT("老朋友  ")+Ratio(S.Bond,Tide::BondFriend),L+66,Foot+19,14.5,Friend?0xb02349:Muted,0,Wd-76,1,true);
    {const auto Rows=UI.Wrapped(R.Perk,13.5,Wd-80,2);for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],L+66,Foot+(Rows.Num()>1?39:43)+I*17.,13.5,Friend?0x8a2743:Muted,0,Wd-76);}
    if(S.Guest&&!S.Lives)UI.Button(L,Y+H-66,Wd,48,TEXT("前往"),TEXT("Meet"),Who,0,Primary,Bubbles);
}
void ListScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;int Known=0,Friends_=0,Here=0;
    for(const auto& X:G.S.Regulars.All){Known+=X.Visits>0;Friends_+=X.Bond>=Tide::BondFriend;Here+=X.Guest>0;}
    double X,Y;UI.Frame(X,Y,1200,704,TEXT("熟客"),Love,Ratio(Known,Tide::CountRegulars));(void)Friends_;(void)Here;
    if(G.S.Regulars.All.Num()!=Tide::CountRegulars)return;
    static double Opened=-1;
    if(Opened!=UI.PageSince||P.Pick<0||P.Pick>=Tide::CountRegulars)
    {
        Opened=UI.PageSince;
        // Open on whoever is here, or on the one with a promise
        P.Pick=0;for(int I=0;I<Tide::CountRegulars;++I)if(G.S.Regulars.All[I].Wish>=0)P.Pick=I;for(int I=0;I<Tide::CountRegulars;++I)if(G.S.Regulars.All[I].Guest)P.Pick=I;
    }
    constexpr double Gap=10,Side=330;const double Cw=(1148-Side-16-Gap*4)/5,Ch=(584-Gap)/2;
    for(int I=0;I<Tide::CountRegulars;++I){FArrive In(UI,I%5+I/5,UI.PageSince);PersonCard(UI,G,I,X+26+(I%5)*(Cw+Gap),Y+100+(I/5)*(Ch+Gap),Cw,Ch,P.Pick==I);}
    FArrive In(UI,3,UI.PageSince);Details(UI,G,P.Pick,X+26+1148-Side,Y+100,Side,584);
}
}
namespace Harbor
{
bool TalkingTo(const AIslandCaptain& P,int Who){return P.Page==EPage::Regular&&P.Focus==Who;}
bool MeetRegular(AIslandCaptain& P,int Who)
{
    auto& G=P.Game;const auto* Guest=Tide::RegularGuest(G,Who);if(!Guest)return G.Fail(TEXT("已离开"));
    if(FVector2D::Distance(Guest->Position,G.S.Player)>2.1)
    {
        // They have moved on since the click.
        FActionTile Goal;Goal.P=Tide::Cell(Guest->Position);Goal.Module=Tide::ModuleIndex(Tide::ModuleById(TEXT("Regulars")));Goal.Thing=Who;
        Tide::CallOver(G,Who);return P.WalkTo(Goal,true);
    }
    Tide::CallOver(G,Who);
    const bool Again=Tide::RegularMet(G.S,Who);const int Before=StateOf(G,Who)->Bond;
    Meeting=FMeet();Meeting.Who=Who;Meeting.Epoch=P.Epoch;Meeting.Heart.Value=Before;Meeting.Heart.Shown=Before;Meeting.At=WhereDrawn(P,*Guest);
    Tide::GreetRegular(G,Who);Meeting.Read(P,Tide::RegularHello(G,Who,Again));
    if(!Tide::StoryPending(G,Who))Meeting.Topic=TopicMain;
    P.Focus=Who;P.Show(EPage::Regular,Who);P.Hint=0;P.Seen=G.AlertId;P.Sfx(9);return true;
}
void RegularCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom){SideView(P,Meeting.At,Target,Yaw,Pitch,Zoom);if(Meeting.Who==Tide::RegAunt||Meeting.Who==Tide::RegKid)Zoom+=160;}
void RegularTick(AIslandCaptain& P,float Dt)
{
    // Whoever the boss is walking up to stops and waits.
    (void)Dt;static int Mine=-2;if(Mine==-2)Mine=Tide::ModuleIndex(Tide::ModuleById(TEXT("Regulars")));
    if(P.Page!=EPage::Play||!P.Pending||P.Intent.Module!=Mine)return;
    if(const auto* Guest=Tide::RegularGuest(P.Game,P.Intent.Thing);Guest&&Guest->State!=Tide::GuestQueue&&(Guest->State!=Tide::GuestIdle||Guest->Until<P.Game.S.Minute+8))Tide::CallOver(P.Game,P.Intent.Thing);
}
bool RegularLauncher(const FSim& G,Tide::FLauncher& Out)
{
    int New=0,Known=0;for(int I=0;I<G.S.Regulars.All.Num();++I){Known+=G.S.Regulars.All[I].Visits>0;New+=G.S.Regulars.All[I].Guest>0&&!Tide::RegularMet(G.S,I);}
    if(!Known)return false;
    Out.Icon=Love;Out.Label=TEXT("熟客");Out.Page=EPage::Regulars;Out.Badge=New;return true;
}
void RegularSigns(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;if(G.S.Local!=0||P.LiveZoom>12500.)return;
    for(int I=0;I<G.S.Regulars.All.Num();++I)
    {
        const auto* Guest=Tide::RegularGuest(G,I);if(!Guest)continue;
        // Over the head, or over the roof while they are indoors
        const auto* Drawn=P.Scene?P.Scene->GuestPos.Find(Guest->Id):nullptr;const auto* In=Drawn?nullptr:G.S.Lands[0].ById(Guest->Place);
        FVector2D V;if(!ToScreen(UI,0,Drawn?*Drawn:In?Tide::Pt(In->Cell):Guest->Position,Drawn?232:330,V))continue;
        if(V.X<20||V.X>UI.W-20||V.Y<60||V.Y>UI.H-90)continue;
        const bool New=!Tide::RegularMet(G.S,I);const double Beat=New&&!P.Subtle?FMath::Sin(P.T*3.1+I)*3.:0.,Size=New?46:34,Y=V.Y-Size*.5-8+Beat;
        const double A=UI.Hover(V.X-Size*.55,Y-Size*.55,Size*1.1,Size*1.2,TEXT("Meet"),I,0,FString(Tide::Regulars[I].Name)+TEXT("，")+Tide::GuestDoing(G,*Guest));
        UI.Shade(V.X-Size*.5,Y-Size*.5,Size,Size,Size*.5,.24);
        for(int K=0;K<9;++K)UI.Rect(V.X-(9-K),Y+Size*.5-2+K,(9-K)*2,1.4,New?Gold:Fresh);
        UI.Dot(V.X,Y,Size*.5+A*2,New?Gold:Fresh);Portrait(UI,I,V.X,Y,Size-6+A*4,1);
        if(New){UI.Dot(V.X+Size*.38,Y-Size*.38,9.5,Fresh);UI.Dot(V.X+Size*.38,Y-Size*.38,8,Coral);for(int K=0;K<3;++K)UI.Dot(V.X+Size*.38+(K-1)*4.2,Y-Size*.38,1.5,White);}
    }
}
bool RegularCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;
    if(Id==TEXT("Meet"))
    {
        const auto* Guest=Tide::RegularGuest(G,A);if(!Guest)return G.Fail(TEXT("已离开"));
        if(G.S.Local!=0)return G.Fail(FString(TEXT("在"))+Tide::Isle[0]);
        if(P.Page!=EPage::Play)P.Show(EPage::Play);
        MeetRegular(P,A);return true;
    }
    if(Id==TEXT("MeetOn")){Meeting.Turn(P);return true;}
    if(P.Page==EPage::Regular&&Meeting.Who==A)
    {
        FString Reply;
        if(Id==TEXT("MeetAnswer")){if(Tide::AnswerRegular(G,A,B,Reply)){Meeting.Topic=TopicMain;Meeting.Read(P,Reply);P.Sfx(9);}return true;}
        if(Id==TEXT("MeetTreat")){if(Tide::TreatRegular(G,A,Reply)){Meeting.Topic=TopicMain;Meeting.Gift=Tide::Regulars[A].Love;Meeting.Flew=P.T;Meeting.Read(P,Reply);P.Sfx(4);}return true;}
        if(Id==TEXT("MeetWish"))
        {
            const int Wish=B>=0?B:Tide::NextWish(G,A);if(Wish<0)return true;
            const bool Old=StateOf(G,A)->Wish==Wish;Meeting.Wish=Wish;Meeting.Topic=Old?TopicMain:TopicWish;Meeting.Read(P,Tide::Regulars[A].Wishes[Wish].Ask);P.Sfx(9);return true;
        }
        if(Id==TEXT("MeetPromise")){if(Tide::PromiseRegular(G,A,B)){Meeting.Topic=TopicMain;Meeting.Read(P,Tide::Regulars[A].Deal);P.Sfx(12);}return true;}
        if(Id==TEXT("MeetBuild")){Tide::PromiseRegular(G,A,B);P.Command(TEXT("Plan"),Tide::Regulars[A].Wishes[FMath::Clamp(B,0,3)].Arg,0);return true;}
        if(Id==TEXT("MeetHonest")){Meeting.Topic=TopicMain;Meeting.Read(P,Tide::Regulars[A].Honest);P.Sfx(9);return true;}
        if(Id==TEXT("MeetWhen")){Meeting.Topic=TopicMain;Meeting.Read(P,Tide::Regulars[A].When);P.Sfx(9);return true;}
    }
#if TIDE_TOOLS
    if(Id==TEXT("RegularShow"))
    {
        // Review: this one is here, B parts of the story are told already, and the boss stands in front of them.
        if(!G.S.Regulars.All.IsValidIndex(A))return true;
        auto& X=G.S.Regulars.All[A];X.Step=FMath::Clamp(B%10,0,4);X.Bond=FMath::Max(X.Bond,X.Step*16);if(B>=10)X.Wish=FMath::Clamp(B/10-1,0,3);
        if(!Tide::InviteRegular(G,A))return true;
        if(auto* Guest=G.S.VisitorBook.Guests.FindByPredicate([&](const FTIGuest& Q){return Q.Id==X.Guest;})){Guest->Position=G.S.Player+FVector2D(.62,.34);Guest->Spot=Guest->Position;Guest->Goal=Tide::Cell(Guest->Position);}
        MeetRegular(P,A);return true;
    }
    if(Id==TEXT("RegularIn")){Tide::InviteRegular(G,A);return true;}
#endif
    return false;
}
bool RegularPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Regular){TalkScreen(UI);return true;}
    if(Page==EPage::Regulars){ListScreen(UI);return true;}
    return false;
}
}
