#include "HarborWorks.h"
#include "HarborKit.h"
#include "IslandModules.h"

using namespace Harbor;
using Tide::FSim;
using EState=Tide::ECommunityProjectState;

namespace
{
constexpr double Wide=1200,Tall=704,ListW=356,Body=584;
struct FNow {FString Text;uint32 Back=Soft,Fore=Muted;};
FNow StateOf(const FSim& G,int Id)
{
    const auto& D=*Tide::CommunityProjectDefinition(Id);const auto& Job=G.S.CommunityProjects[Id];
    switch(G.CommunityProjectState(Id))
    {
    case EState::Complete:return {TEXT("已完成"),Leaf,Pine};
    case EState::InUse:return {TEXT("试运行"),Leaf,Pine};
    case EState::Building:return {TEXT("施工中 ")+N(Job.HoursRemaining)+TEXT(" 小时"),Butter,Umber};
    case EState::Supplies:return G.CanFundCommunityProject(Id)?FNow{TEXT("可开工"),Gold,0x4a3200}:FNow{TEXT("筹备中"),Butter,Umber};
    default:return G.S.Lands[D.Island].Owned?G.S.Chapter<Tide::OpeningCount?FNow{TEXT("未解锁")}:FNow{TEXT("待勘察"),Butter,Umber}:FNow{TEXT("未开发")};
    }
}
void Dots(AHarborHUD& UI,double X,double Y,const FTICommunityProject& Job,double Size)
{
    for(int I=0;I<3;++I){const bool Done=Job.Stage>I,On=Job.Stage==I&&Job.Funded;UI.Round(X+I*(Size*3.4+5),Y-Size*.5,Size*3.4,Size,Size*.5,Done?Jade:On?Gold:Rule);}
}
void Listing(AHarborHUD& UI,double X,double Y,const FSim& G,const TArray<int>& Shown)
{
    auto& P=*UI.Captain;const double Row=FMath::Min(148.,(Body+12.)/FMath::Max(1,Shown.Num()));
    for(int K=0;K<Shown.Num();++K)
    {
        const int Id=Shown[K];const auto& D=*Tide::CommunityProjectDefinition(Id);const auto& Job=G.S.CommunityProjects[Id];const auto Now=StateOf(G,Id);const bool On=P.Pick==Id;const double U=Y+K*Row,H=Row-12;
        FArrive In(UI,K,UI.PageSince);const double Over=UI.Hover(X,U,ListW,H,TEXT("Select"),Id),Q=U-Over*2+UI.Push(TEXT("Select"),Id)*2;
        UI.Card(X,Q,ListW,H,18,On?0.:.5*Over,On);const double Pic=H-8;UI.Round(X+7,Q+7,Pic+2,H-14,13,Ice);UI.LandmarkDrawing(Id,3,X+8+Pic*.5,Q+H*.5,Pic);
        const double L=X+Pic+22;UI.Txt(D.Title,L,Q+H*.5-22,18,Ink,0,ListW-Pic-34,1,true);UI.Txt(Tide::Isle[D.Island],L,Q+H*.5+1,14,Muted);
        const double Cw=FMath::Min(ListW-Pic-32,UI.Len(Now.Text,13,0,true)*1.03+18);UI.Round(L-1,Q+H*.5+13,Cw,22,11,Now.Back);UI.Txt(Now.Text,L-1+Cw*.5,Q+H*.5+24.5,13,Now.Fore,1,Cw-8,1,true);
        Dots(UI,X+ListW-84,Q+H*.5+2,Job,6);
    }
}
void Need(AHarborHUD& UI,double X,double Y,double W,int Good,const FString& Name,const FString& Have,bool Enough,double Share,const FFix& Fix)
{
    UI.Round(X,Y,W,76,16,Enough?Leaf:Soft,Enough?1.:.85);if(Good>=0)UI.Good(Good,X+34,Y+38,50);else UI.Icon(Coin,X+34,Y+38,46);
    UI.Txt(Name,X+66,Y+24,16,Ink,0,W-(Fix.Id.IsNone()?76:140),1,true);UI.Txt(Have,X+66,Y+47,14,Enough?Pine:Umber,0,W-76,1,true);
    const double Long=W-82;UI.Round(X+66,Y+60,Long,5,2.5,Enough?0xa8e6d8:Rule);UI.Round(X+66,Y+60,FMath::Max(5.,Long*FMath::Clamp(Share,0.,1.)),5,2.5,Enough?Jade:Gold);
    if(Enough){UI.Dot(X+W-20,Y+22,10,Jade);CheckMark(UI,X+W-20,Y+22,4.5,2.4,White);}else if(!Fix.Id.IsNone())UI.Button(X+W-72,Y+9,62,30,Fix.Label,Fix.Id,Fix.A,Fix.B,Neutral);
}
void Poster(AHarborHUD& UI,double X,double Y,double W,const FSim& G,int Id)
{
    using namespace Tide;
    const auto& S=G.S;const auto& D=*CommunityProjectDefinition(Id);const auto& Job=S.CommunityProjects[Id];const auto State=G.CommunityProjectState(Id);const auto Now=StateOf(G,Id);const auto& L=S.Lands[D.Island];const bool Here=S.Local==D.Island;
    UI.Card(X,Y,W,Body,22);const double Px=X+22,Pw=W-44;
    // The three steps in pictures: what stands already, what comes next, what it is going to be
    const double Cell=(Pw-2*34)/3;
    for(int I=0;I<3;++I)
    {
        const double A=Px+I*(Cell+34);const bool Done=Job.Stage>I,Next=Job.Stage==I;FArrive In(UI,1+I,UI.PageSince);
        const double Over=UI.Hover(A,Y+18,Cell,150,NAME_None,I+1,0,Tens(D.Phases[I].Cash)+TEXT("  ")+N(D.Phases[I].Hours)+TEXT(" 小时"));
        if(Next)UI.Round(A-2.5,Y+15.5,Cell+5,155,20.5,Gold);UI.Round(A,Y+18,Cell,150,18,Done?Leaf:Next?0xfff6df:Soft);
        UI.LandmarkDrawing(Id,Next&&Job.Funded&&Job.HoursRemaining>0?0:I+1,A+Cell*.5,Y+84-Over*2,138+Over*4);if(!Done&&!Next)UI.Round(A,Y+18,Cell,150,18,Soft,.42);
        UI.Txt(D.Phases[I].Title,A+Cell*.5,Y+152,15,Done?Pine:Next?Umber:Muted,1,Cell-16,1,true);
        if(Done){UI.Dot(A+Cell-20,Y+38,13,Jade);CheckMark(UI,A+Cell-20,Y+38,5.5,3,White);}else {UI.Dot(A+20,Y+38,12,Next?Gold:Rule);UI.Txt(N(I+1),A+20,Y+38.5,14,Next?0x4a3200:Muted,1,0,1,true);}
        if(I<2)Arrow(UI,A+Cell+17,Y+92,7,3.4,Done?Jade:Rule,1);
    }
    double U=Y+200;UI.Txt(D.Title,Px,U,26,Ink,0,0,1,true);UI.Txt(Isle[D.Island],Px+UI.Len(D.Title,26,0,true)*1.03+14,U+2,16,Muted);
    {const double Cw=UI.Len(Now.Text,15,0,true)*1.03+26;UI.Round(Px+Pw-Cw,U-15,Cw,30,15,Now.Back);UI.Txt(Now.Text,Px+Pw-Cw*.5,U+.5,15,Now.Fore,1,0,1,true);}
    U+=34;
    // What it is good for, in the end
    U+=4;UI.Round(Px,U,Pw,40,14,Leaf);UI.Icon(Star,Px+24,U+20,26);UI.Txt(D.Effect,Px+44,U+20.5,15.5,Pine,0,Pw-54,1,true);U+=56;
    const double Foot=Y+Body-74;FIntPoint Site;const bool Known=G.CommunityProjectSite(Id,Site);
    const bool Seek=State==EState::Locked&&Known&&S.Chapter>=OpeningCount;UI.Button(Px,Foot,190,56,TEXT("前往"),TEXT("CommunityVisit"),Id,0,Seek?Primary:Neutral,Harbor::Pin,Known,Known?Here?FString():FString(Isle[D.Island]):FString(TEXT("未开发")));
    const auto* Step=CommunityProjectPhase(Job);
    if(!Step)
    {
        UI.Icon(Trophy,Px+Pw*.5,U+66,120);UI.Txt(TEXT("维护费 ")+Tens(D.Maintenance),Px+Pw*.5,U+146,16,Muted,1,0,1,true);return;
    }
    UI.Txt(N(Job.Stage+1)+TEXT(". ")+Step->Title,Px,U+12,20,Ink,0,0,1,true);U+=40;
    if(State==EState::Building)
    {
        const double Share=1.-double(Job.HoursRemaining)/FMath::Max(1,Step->Hours);UI.Round(Px,U,Pw,84,18,Butter);Ring(UI,Px+46,U+42,27,9,Share*Roll(UI,uint32(8600+Id),1.,7.),Gold,0xf3e2b4);UI.Icon(Hammer,Px+46,U+42,32);
        UI.Txt(TEXT("剩余 ")+N(Job.HoursRemaining)+TEXT(" 小时"),Px+94,U+42,21,Ink,0,0,1,true);return;
    }
    if(State==EState::InUse)
    {
        UI.Round(Px,U,Pw,84,18,Leaf);UI.Txt(TEXT("试运行"),Px+20,U+28,18,Ink,0,0,1,true);
        for(int I=0;I<Step->Days;++I){const double A=Px+Pw-26-(Step->Days-1-I)*34;UI.Dot(A,U+28,13,I<Job.QualifiedDays?Jade:0xffffff);if(I<Job.QualifiedDays)CheckMark(UI,A,U+28,5.5,3,White);else UI.Txt(N(I+1),A,U+28.5,13,Muted,1,0,1,true);}
        {TArray<FString> Rows;G.CommunityProjectRequirement(Id).ParseIntoArrayLines(Rows);const double Said=D.Use!=ECommunityUse::Ecology?UI.Txt(TEXT("今天 ")+Ratio(Job.UseToday,Step->MinimumUse),Px+20,U+59,16,Pine,0,0,1,true)+22:0.;if(Rows.Num())UI.Txt(Rows.Last(),Px+20+Said,U+59,15,Pine,0,Pw-40-Said);}
        return;
    }
    if(State==EState::Locked)
    {
        const bool Told=S.Chapter<OpeningCount;UI.Round(Px,U,Pw,84,18,Soft,.85);UI.Icon(Told?int(Phone):L.Owned?int(Harbor::Pin):int(Boat),Px+46,U+42,50);
        UI.Txt(Told?TEXT("目标 ")+Ratio(S.Chapter,OpeningCount):!L.Owned?TEXT("需要")+FString(Isle[D.Island]):FString(TEXT("前往勘察")),Px+88,U+42,20,Ink,0,Pw-240,1,true);
        if(Told)UI.PageButton(Px+Pw-134,U+21,118,42,TEXT("目标"),EPage::Journal,-1,Neutral,0);else if(!L.Owned)UI.PageButton(Px+Pw-134,U+21,118,42,TEXT("物流"),EPage::Customs,-1,Neutral,0);
        return;
    }
    // What the next step takes, and what is there
    const double Third=(Pw-24)/3;const bool Rich=S.Wallet>=Step->Cash;Need(UI,Px,U,Third,-1,Tens(Step->Cash),Rich?FString():TEXT("还差 ")+Tens(Step->Cash-S.Wallet),Rich,double(S.Wallet)/FMath::Max(1,Step->Cash),{});
    const int Items[]={Step->ItemA,Step->ItemB},Many[]={Step->QuantityA,Step->QuantityB};
    for(int I=0;I<2;++I)
    {
        const int Have=FMath::Max(0,L.Stocks[Items[I]]-L.Reserve[Items[I]]);const bool Enough=Have>=Many[I];
        Need(UI,Px+(I+1)*(Third+12),U,Third,Items[I],FString(Goods[Items[I]].Label),Ratio(Have,Many[I]),Enough,double(Have)/FMath::Max(1,Many[I]),Here?FFix{TEXT("进货"),TEXT("Restock"),Items[I],0}:FFix{});
    }
    const bool Go=G.CanFundCommunityProject(Id);UI.Button(Px+206,Foot,Pw-206,56,TEXT("开工"),TEXT("CommunityFund"),Id,0,Go?Special:OnLight,Hammer,Go,TEXT("材料不足"));
}
void Board(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S;double X,Y;UI.Frame(X,Y,Wide,Tall,TEXT("公共工程"),Lighthouse,FString());P.Tab=FMath::Clamp(P.Tab,0,3);
    TArray<int> Shown;for(int Id=0;Id<Tide::CommunityProjectCount;++Id)if(const auto* D=Tide::CommunityProjectDefinition(Id);D&&S.CommunityProjects.IsValidIndex(Id)&&(!P.Tab||D->Island==P.Tab-1))Shown.Add(Id);
    double At=X+214;const TCHAR* Labels[]={TEXT("全部"),Tide::Isle[0],Tide::Isle[1],Tide::Isle[2]};
    for(int I=0;I<4;++I)
    {
        const bool On=P.Tab==I;const double W=UI.Len(Labels[I],16.5,0,true)*1.03+34,Over=UI.Hover(At,Y+26,W,42,TEXT("Tab"),I);
        UI.Round(At,Y+26,W,42,21,On?Ink:Soft,On?1.:.6+.4*Over);UI.Txt(Labels[I],At+W*.5,Y+47.5,16.5,On?White:Ink,1,0,1,true);At+=W+8;
    }
    UI.Icon(Coin,X+Wide-236,Y+47,30);UI.Txt(Tens(S.Wallet),X+Wide-216,Y+47.5,18,Ink,0,130,1,true);
    if(Shown.IsEmpty()){UI.Icon(Lighthouse,X+Wide*.5,Y+330,110);return;}
    if(!Shown.Contains(P.Pick))
    {
        // Open on the one that can go on
        int Best=Shown[0];for(int Id:Shown)if(G.CanFundCommunityProject(Id)){Best=Id;break;}P.Pick=Best;
    }
    Listing(UI,X+26,Y+98,G,Shown);Poster(UI,X+26+ListW+16,Y+98,Wide-52-ListW-16,G,P.Pick);
}
}
namespace Harbor
{
bool WorkPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Community)return false;
    Board(UI);return true;
}
}
