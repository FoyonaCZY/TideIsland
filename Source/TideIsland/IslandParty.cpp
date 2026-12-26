#include "IslandParty.h"
#include "HarborParty.h"
#include "IslandErrand.h"
#include "IslandFestival.h"
#include "IslandGroup.h"
#include "IslandModules.h"
#include "IslandShift.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandStorm.h"

namespace Tide
{
const FPackThing PackThings[11]={
    {TEXT("明信片"),30,0,false},{TEXT("珍珠项链"),27,0,false},{TEXT("贝壳风铃"),26,0,true},{TEXT("防晒霜"),4,0,false},
    {TEXT("T 恤"),24,1,false},{TEXT("蜂蜜"),28,1,true},{TEXT("海鲜酱"),29,1,true},{TEXT("薯片"),1,1,false},
    {TEXT("露营椅"),25,2,false},{TEXT("冲浪板"),31,2,false},{TEXT("帐篷"),34,2,false}
};
static const FPartyInfo Games[CountFestivals]={
    {GameLights,TEXT("舞台灯光"),TEXT("舞台灯光"),TEXT("参加"),TEXT("灯光跟随歌手，按数字键切换颜色")},
    {GameNone,TEXT("送冰块"),TEXT("送冰块"),TEXT("参加"),TEXT("把冰块送到各家店铺")},
    {GameSurf,TEXT("冲浪赛"),TEXT("冲浪赛"),TEXT("参加"),TEXT("鼠标上下控制方向，冲过浪尖起飞，按住空格旋转")},
    {GameNone,TEXT("烧烤大赛"),TEXT("烧烤大赛"),TEXT("参加"),TEXT("接待顾客最多者获胜")},
    {GameNone,TEXT("环岛跑"),TEXT("环岛跑"),TEXT("参加"),TEXT("沿黄线跑一圈")},
    {GameDesk,TEXT("酒店排房"),TEXT("酒店排房"),TEXT("参加"),TEXT("为客人安排床位足够的房间，减少空房")},
    {GameNone,TEXT("独木舟赛"),TEXT(""),TEXT(""),TEXT("1 2 3 选择箱子，易碎品先按空格包装")},   // six crews paddle, the president watches
    {GameFire,TEXT("跨年烟花"),TEXT("跨年烟花"),TEXT("参加"),TEXT("火苗进入圆圈时按数字键")}
};
const FPartyInfo& PartyOf(int Festival){return Games[FMath::Clamp(Festival,0,CountFestivals-1)];}
bool PartyPlayed(const FSim& G){return G.S.Festivals.PlayedDay==G.S.Day;}

void FParty::Right(int Points){++Combo;Best=FMath::Max(Best,Combo);Score+=Points+FMath::Min(Combo,15);}
void FParty::Slip(){Combo=0;}
int FParty::Stars()const
{
    switch(Game)
    {
    case GamePack:{const int All=Pack.Packed+Pack.Big+Pack.Broken+Pack.Fallen;const double Share=All?double(Pack.Packed)/All:0;return Share>=.88&&Pack.Packed>=28?3:Share>=.7&&Pack.Packed>=18?2:Pack.Packed>=8?1:0;}
    case GameDesk:{const double Full=Desk.Filled()/18.;const double Kept=Desk.Wishes?double(Desk.Pleased)/Desk.Wishes:1;return Full>=.93&&Kept>=.6?3:Full>=.77?2:Full>=.5?1:0;}
    case GameFire:{const double All=FMath::Max(1,Fire.Shots.Num()),Share=(Fire.Perfect+Fire.Fine*.6)/All;return Share>=.82?3:Share>=.6?2:Share>=.3?1:0;}
    case GameLights:{const double Share=Lights.Lit/FMath::Max(1.,Clock);const double Kept=Lights.Calls?double(Lights.Right)/Lights.Calls:0;return Share>=.75&&Kept>=.75?3:Share>=.55&&Kept>=.4?2:Share>=.3?1:0;}
    case GameSurf:return Surf.Stars();
    default:return 0;
    }
}
void FParty::Setup(int Kind,int Seed)
{
    const int F=Festival,Where=Place;*this=FParty();Festival=F;Place=Where;Game=Kind;Stage=1;Dice.Initialize(Seed);
    if(Game==GamePack)
    {
        Length=60;for(int I=0;I<2;++I)Pack.Belt.Add({Dice.RandRange(0,I?7:4),false,0});
    }
    else if(Game==GameDesk)
    {
        Length=80;
        Desk.Rooms={{TEXT("201"),2,0,{-1,-1,-1}},{TEXT("202"),2,2,{-1,-1,-1}},{TEXT("301"),3,1,{-1,-1,-1}},{TEXT("302"),2,1,{-1,-1,-1}},{TEXT("401"),4,0,{-1,-1,-1}},{TEXT("402"),4,1,{-1,-1,-1}}};
        // Every room gets three nights of guests that would fill it exactly. Then they all come in the wrong order.
        for(const auto& Room:Desk.Rooms)
        {
            const int Cut=Dice.RandRange(0,99);TArray<int> Parts;if(Cut<26)Parts={3};else if(Cut<56)Parts={1,2};else if(Cut<86)Parts={2,1};else Parts={1,1,1};
            int From=0;for(int Nights:Parts)
            {
                FDeskGuest Guest;Guest.Look=Dice.RandRange(1,9999);Guest.From=From;Guest.Nights=Nights;Guest.Party=FMath::Max(1,Room.Beds-(Dice.RandRange(0,99)<30));
                Guest.Wish=Room.View&&Dice.RandRange(0,99)<62?Room.View:0;Desk.Guests.Add(Guest);From+=Nights;
            }
        }
        for(int I=0;I<3;++I)
        {
            FDeskGuest Guest;Guest.Look=Dice.RandRange(1,9999);Guest.From=Dice.RandRange(0,2);Guest.Nights=Dice.RandRange(1,3-Guest.From);Guest.Party=Dice.RandRange(1,4);Guest.Wish=Dice.RandRange(0,99)<30?1:0;Desk.Guests.Add(Guest);
        }
        for(int I=0;I<Desk.Guests.Num();++I)Desk.Queue.Add(I);
        for(int I=Desk.Queue.Num()-1;I>0;--I)Desk.Queue.Swap(I,Dice.RandRange(0,I));
        // Long stays rather early, or nobody could ever place them.
        Desk.Queue.StableSort([&](int A,int B){return Desk.Guests[A].Nights>=3&&Desk.Guests[B].Nights<3&&(Desk.Guests[A].Look%3)>0;});
    }
    else if(Game==GameFire)
    {
        Length=FFireGame::Midnight+6;
        static const double Lanes[]={.2,.4,.6,.8};int Last=-1;
        auto Add=[&](double At,int Lane,bool Large,double Y){Fire.Shots.Add({At,FVector2D(Lanes[Lane]+Dice.FRandRange(-.035f,.035f),Y),Lane,Large,0,0});};
        for(double T=2.4;T<FFireGame::Midnight-10.4;)
        {
            int Lane=Dice.RandRange(0,3);if(Lane==Last)Lane=(Lane+1+Dice.RandRange(0,1))%4;Last=Lane;
            Add(T,Lane,false,Dice.FRandRange(.24f,.52f));T+=T<12?1.25:T<21?.95:.74;
            if(T>14&&Dice.RandRange(0,99)<16&&T<FFireGame::Midnight-11){Add(T,(Lane+2)%4,false,Dice.FRandRange(.24f,.45f));T+=.9;}
        }
        // The last ten seconds: one on every number, small ones in between towards the end.
        for(int Left_=10;Left_>=1;--Left_){Add(FFireGame::Midnight-Left_,Left_%4,false,.34);if(Left_<=4)Add(FFireGame::Midnight-Left_+.5,(Left_+2)%4,false,.48);}
        Add(FFireGame::Midnight,1,true,.36);
        Fire.Shots.StableSort([](const auto& A,const auto& B){return A.At<B.At;});
    }
    else if(Game==GameLights){Length=48;}
    else if(Game==GameSurf)SurfSetup();
}
// ------------------------------------------------------------------ parcels
bool FParty::Wrap()
{
    if(Game!=GamePack||Stage!=2||!Pack.Busy||Pack.Closing>0||Pack.Wrapped)return false;
    Pack.Wrapped=true;if(!PackThings[Pack.Now.Thing].Breaks)Pack.Stuck=.35;return true; // paper around a T-shirt only costs time
}
bool FParty::Close(int Size)
{
    if(Game!=GamePack||Stage!=2||!Pack.Busy||Pack.Closing>0||Pack.Stuck>0)return false;
    const auto& Thing=PackThings[Pack.Now.Thing];
    if(Size<Thing.Size){Pack.Stuck=.45;Slip();Shake=.6;Note(FPartyNote::Bad,TEXT("太小"));return false;}
    Pack.Box=Size;Pack.Closing=.34;
    if(Thing.Breaks&&!Pack.Wrapped){++Pack.Broken;Pack.Result=3;Slip();Shake=1;Note(FPartyNote::Bad,TEXT("破损"));}
    else if(Size>Thing.Size){++Pack.Big;Pack.Result=2;Slip();Score+=4;Note(FPartyNote::Say,TEXT("过大"));}
    else
    {
        ++Pack.Packed;Pack.Result=1;Right(10);
        if(Pack.Now.Hurry&&Clock-Pack.Now.Born<6){++Pack.Fast;Score+=8;Note(FPartyNote::Great,TEXT("加急完成"));}
        else if(Combo%10==0)Note(FPartyNote::Great,FString::Printf(TEXT("连击 %d"),Combo));
    }
    return true;
}
// ------------------------------------------------------------------ front desk
bool FDeskGame::Fits(const FDeskGuest& Guest,int Room)const
{
    if(!Rooms.IsValidIndex(Room)||Rooms[Room].Beds<Guest.Party)return false;
    for(int D=Guest.From;D<Guest.From+Guest.Nights;++D)if(Rooms[Room].Who[D]>=0)return false;
    return true;
}
void FParty::Turn(int Hand){if(Game==GameDesk&&Hand>=0&&Hand<3&&Desk.Hand[Hand]>=0)Desk.Chosen=Hand;}
bool FParty::Assign(int Room)
{
    if(Game!=GameDesk||Stage!=2||Desk.Hand[Desk.Chosen]<0)return false;
    const int Who=Desk.Hand[Desk.Chosen];auto& Guest=Desk.Guests[Who];
    if(!Desk.Fits(Guest,Room))
    {
        const bool Small=Desk.Rooms.IsValidIndex(Room)&&Desk.Rooms[Room].Beds<Guest.Party;
        Slip();Shake=.5;Note(FPartyNote::Bad,Small?TEXT("床不够"):TEXT("已占用"),FVector2D(0,Room));return false;
    }
    for(int D=Guest.From;D<Guest.From+Guest.Nights;++D)Desk.Rooms[Room].Who[D]=Who;
    Guest.Room=Room;Guest.Gone=Clock;++Desk.Placed;
    const bool Wish=Guest.Wish&&Desk.Rooms[Room].View==Guest.Wish;Desk.Wishes+=Guest.Wish>0;Desk.Pleased+=Wish;
    Right(10*Guest.Nights+(Wish?12:0));Note(Wish?FPartyNote::Great:FPartyNote::Good,Wish?(Guest.Wish==1?TEXT("海景！"):TEXT("安静！")):Guest.Nights==3?TEXT("住满！"):TEXT("入住"),FVector2D(Guest.From+Guest.Nights*.5,Room));
    Desk.Hand[Desk.Chosen]=-1;return true;
}
void FParty::Refuse()
{
    if(Game!=GameDesk||Stage!=2||Desk.Hand[Desk.Chosen]<0)return;
    auto& Guest=Desk.Guests[Desk.Hand[Desk.Chosen]];Guest.Gone=Clock;++Desk.Lost;Desk.Hand[Desk.Chosen]=-1;
}
// ------------------------------------------------------------------ fireworks
int FParty::Settle(FFireShot& Shot)
{
    const double Off=FMath::Abs(Clock-Shot.At);Shot.State=Off<=(Shot.Large?.2:.13)?1:2;Shot.Done=Clock;
    if(Shot.State==1){++Fire.Perfect;Right(Shot.Large?120:20);}else{++Fire.Fine;Right(Shot.Large?60:11);}
    if(Shot.Large)Note(FPartyNote::Great,TEXT("新年快乐！"),Shot.P);else if(Shot.State==1)Note(FPartyNote::Good,Combo>=8?TEXT("漂亮！"):TEXT("正好"),Shot.P);
    return Shot.State;
}
bool FParty::Burst(int Lane)
{
    if(Game!=GameFire||Stage!=2)return false;
    for(auto& Shot:Fire.Shots)
    {
        if(Shot.State||(!Shot.Large&&Shot.Lane!=Lane))continue;
        if(Shot.At-Clock>.32)break;
        Settle(Shot);return true;
    }
    ++Fire.Early;Slip();Note(FPartyNote::Bad,TEXT("过早"));return false;
}
bool FParty::Burst(FVector2D At)
{
    if(Game!=GameFire||Stage!=2)return false;
    for(auto& Shot:Fire.Shots)
    {
        if(Shot.State)continue;if(Shot.At-Clock>.32)break;
        if(FMath::Square((Shot.P.X-At.X)*16./9)+FMath::Square(Shot.P.Y-At.Y)<FMath::Square(Shot.Large?.24:.12)){Settle(Shot);return true;}
    }
    return false;
}
// ------------------------------------------------------------------ lights
bool FParty::Colour(int Which)
{
    if(Game!=GameLights||Stage!=2||Which<0||Which>3)return false;
    Lights.Paint=Which;if(Lights.Ask<0)return true;
    const bool Hit=Which==Lights.Ask;
    if(Hit){++Lights.Right;Lights.Cheer=FMath::Min(1.,Lights.Cheer+.16);Right(25);Note(FPartyNote::Great,TEXT("正确！"),Lights.Singer);}
    else{Slip();Lights.Cheer=FMath::Max(0.,Lights.Cheer-.10);Note(FPartyNote::Bad,TEXT("错误"),Lights.Singer);}
    Lights.Ask=-1;Lights.NextAsk=Clock+Dice.FRandRange(2.4f,4.2f);return Hit;
}
void FParty::Tick(double Dt,FVector2D Aim)
{
    Shake=FMath::Max(0.,Shake-Dt*3.);
    if(Stage==1){Clock+=Dt;if(Clock>=CountIn){Clock=0;Stage=2;}return;}
    if(Stage!=2)return;
    Clock+=Dt;Notes.RemoveAll([&](const FPartyNote& One){return Clock-One.Born>1.8;});
    if(Game==GamePack)
    {
        Pack.Stuck=FMath::Max(0.,Pack.Stuck-Dt);
        if(Pack.Busy)Pack.Since+=Dt;
        if(Pack.Closing>0&&(Pack.Closing-=Dt)<=0){Pack.Busy=false;Pack.Box=-1;Pack.Closing=0;}
        if(!Pack.Busy&&Pack.Belt.Num()){Pack.Now=Pack.Belt[0];Pack.Belt.RemoveAt(0);Pack.Busy=true;Pack.Wrapped=false;Pack.Since=0;Pack.Stuck=0;}
        Pack.Next-=Dt;
        if(Pack.Next<=0&&Clock<Length-2.5)
        {
            if(Pack.Belt.Num()>=FPackGame::Room){Pack.Belt.RemoveAt(0);++Pack.Fallen;Slip();Shake=.7;Note(FPartyNote::Bad,TEXT("掉落"),FVector2D(1,0));}
            Pack.Belt.Add({Clock<9?Dice.RandRange(0,7):Dice.RandRange(0,10),Clock>14&&Dice.RandRange(0,99)<16,Clock});
            Pack.Next=FMath::Lerp(1.95,1.02,FMath::Clamp(Clock/48.,0.,1.))*(.85+Dice.FRand()*.3);
        }
    }
    else if(Game==GameDesk)
    {
        for(int I=0;I<3;++I)
        {
            int& Who=Desk.Hand[I];
            if(Who>=0){auto& Guest=Desk.Guests[Who];if((Guest.Left-=Dt)<=0){Guest.Gone=Clock;++Desk.Lost;Slip();Note(FPartyNote::Bad,TEXT("离开"),FVector2D(-1,I));Who=-1;}}
            if(Who<0&&Desk.Queue.Num()&&Clock>.25*I){Who=Desk.Queue[0];Desk.Queue.RemoveAt(0);auto& Guest=Desk.Guests[Who];Guest.Born=Clock;Guest.Patience=Guest.Left=17.-FMath::Min(4.,Clock*.06)+I*1.5;}
        }
        if(Desk.Hand[Desk.Chosen]<0)for(int I=0;I<3;++I)if(Desk.Hand[I]>=0){Desk.Chosen=I;break;}
        const bool Empty=Desk.Hand[0]<0&&Desk.Hand[1]<0&&Desk.Hand[2]<0&&Desk.Queue.IsEmpty();
        if(Desk.Filled()>=18||Empty)Length=FMath::Min(Length,Clock+1.4);
    }
    else if(Game==GameFire)
    {
        for(auto& Shot:Fire.Shots)if(!Shot.State&&Clock-Shot.At>(Shot.Large?.7:.3)){Shot.State=3;Shot.Done=Clock;++Fire.Missed;Slip();}
    }
    else if(Game==GameLights)
    {
        // Wanders, runs from time to time, never quite where you expect.
        const double T=Clock,Wild=1.+.6*FMath::SmoothStep(8.,30.,T);
        FVector2D To(.62*FMath::Sin(T*.55*Wild+.4)+.33*FMath::Sin(T*1.27+2.),.24*FMath::Sin(T*.83*Wild+1.)+.1*FMath::Sin(T*2.1));
        const double Run=FMath::SmoothStep(0.,1.,FMath::Clamp(FMath::Sin(T*.37+1.1)*3.-2.,0.,1.));To.X=FMath::Lerp(To.X,-FMath::Sign(To.X+.01)*.72,Run);
        Lights.Singer+=(To-Lights.Singer)*FMath::Min(1.,Dt*3.6);
        Aim.X=FMath::Clamp(Aim.X,-1.05,1.05);Aim.Y=FMath::Clamp(Aim.Y,-.45,.45);Lights.Lamp+=(Aim-Lights.Lamp)*FMath::Min(1.,Dt*13.);
        const bool On=FVector2D::Distance(Lights.Lamp,Lights.Singer)<FLightGame::Radius;
        if(On){Lights.Lit+=Dt;Lights.Gone=0;Lights.Cheer=FMath::Min(1.,Lights.Cheer+Dt*.085);}else{Lights.Gone+=Dt;Lights.Cheer=FMath::Max(0.,Lights.Cheer-Dt*.12);if(Lights.Gone>1.2){Slip();}}
        if(Lights.Ask>=0&&Clock-Lights.Asked>3.4){Lights.Ask=-1;Lights.NextAsk=Clock+Dice.FRandRange(2.f,3.6f);Slip();Note(FPartyNote::Bad,TEXT("错过"),Lights.Singer);}
        if(Lights.Ask<0&&Clock>=Lights.NextAsk&&Clock<Length-4){int To_=Dice.RandRange(0,3);if(To_==Lights.Paint)To_=(To_+1)%4;Lights.Ask=To_;Lights.Asked=Clock;++Lights.Calls;}
    }
    else if(Game==GameSurf)SurfTick(Dt);
    if(Clock>=Length)Stage=3;
}
// ------------------------------------------------------------------ the island's side
static const FTIPlace* Grill(const FSim& G)
{
    for(int Kind:{Barbecue,Kitchen})for(const auto& B:G.S.Lands[0].Places)if(B.Kind==Kind&&B.Ready()&&!B.Owner)return &B;
    return nullptr;
}
FString PartyIssue(const FSim& G)
{
    const auto& S=G.S;const int Festival=FestivalOn(S.Day);
    if(Festival==NoFestival)return TEXT("今日无活动");
    if(Festival==IslandRun)return RaceIssue(G);
    if(Games[Festival].Invite[0]==0)return TEXT("今日不可参加");
    if(S.Local!=0)return TEXT("仅限潮汐岛");
    if(PartyPlayed(G))return TEXT("今日已参加");
    if(StormIndoors(S)||S.Weather==Gale)return TEXT("大风延期");
    if(S.Energy<15)return TEXT("体力不足");
    const auto& L=S.Lands[0];
    switch(Festival)
    {
    case MusicFest:if(S.Minute<18*60)return TEXT("18:00 开始");break;
    case MayDay:return RestockIssue(G);
    case SurfCup:if(const FString Sea=SurfIssue(G);!Sea.IsEmpty())return Sea;break;
    case BeerFest:if(!Grill(G))return TEXT("需烧烤摊或大排档");if(S.Minute<14*60)return TEXT("14:00 开始");break;
    case NationalDay:{bool Beds=false;for(const auto& B:L.Places)Beds|=Lodging(B.Kind)&&B.Ready();if(!Beds)return TEXT("需住宿设施");break;}
    case NewYear:if(S.Day%(SeasonDays*4)!=0)return TEXT("明晚开始");if(S.Minute<20*60)return TEXT("20:00 开始");break;
    default:break;
    }
    if(S.Minute>=21*60+20)return TEXT("今日已结束");
    return FString();
}
bool OpenParty(FSim& G,FParty& R)
{
    if(const FString Issue=PartyIssue(G);!Issue.IsEmpty())return G.Fail(Issue);
    const int Festival=FestivalOn(G.S.Day);if(Games[Festival].Game==GameNone)return false;
    R=FParty();R.Festival=Festival;
    for(const auto& B:G.S.Lands[0].Places)if(Festival==NationalDay&&Lodging(B.Kind)&&B.Ready())R.Place=B.Id;
    R.Setup(Games[Festival].Game,G.S.Day*7919+G.S.WeatherSeed);return true;
}
static const TCHAR* Gossip[CountFestivals][3][2]={
    {{TEXT("昨晚那个灯，全程照着音箱。"),TEXT("唱歌的人一直在黑的地方唱，我还以为是设计。")},{TEXT("灯打得还行，就是主唱跑得比灯快。"),TEXT("总统打灯，手抖，还挺有气氛。")},{TEXT("昨晚的灯是总统打的？比我花两千块请的那个强。"),TEXT("主唱说下次还来，点名要总统打灯。")}},
    {{TEXT("冰块送到的时候已经是水了。"),TEXT("等了一上午冰块，可乐都卖热的。")},{TEXT("冰块收到，救命了。"),TEXT("总统骑车送冰块，后面跟了三个小孩。")},{TEXT("冰块到得正是时候，刚倒完最后一杯。"),TEXT("五家店都有冰了，总统您头盔戴反了。")}},
    {{TEXT("总统今天喝了多少海水？"),TEXT("我录了一段总统冲浪，全程没看见总统。")},{TEXT("总统冲浪还行啊，就是落水那下像下饺子。"),TEXT("周师傅给总统打分，手都快举不起来了。")},{TEXT("总统那个转圈我录下来了，手抖，只录到一半。"),TEXT("评委里最抠的是周师傅，他说已经给高了。")}},
    {{TEXT("总统烤的那串我咬了一口，挺有嚼劲。"),TEXT("评委问那盘黑的是什么。")},{TEXT("总统拿了名次，请客吧？"),TEXT("总统那锅鱿鱼，有一半是我帮着吃的。")},{TEXT("第一名是总统？那我这锅往哪放。"),TEXT("赛后游客问总统哪天出摊，我说他天天上班，就是不烤串。")}},
    {{TEXT("跑完就行，明年再来。"),TEXT("最后一名也有奖牌，我去年就是。")},{TEXT("总统跑进前三了，鞋带都没系。"),TEXT("跟在总统后面跑，风都让他挡了。")},{TEXT("第一是总统？他抄近道了没有？"),TEXT("我查了监控，没抄近道，是真跑的第一。")}},
    {{TEXT("有两家人排到一间房，现在快成亲家了。"),TEXT("昨晚大厅沙发上睡了四个。")},{TEXT("房排得差不多，就空了两间。"),TEXT("总统排房比我快，就是字我认不出来。")},{TEXT("三天全满，连储物间都有人问价。"),TEXT("一间没空。前台说总统以后要是卸任了，来他们这儿管前台。")}},
    {{TEXT(""),TEXT("")},{TEXT(""),TEXT("")},{TEXT(""),TEXT("")}},
    {{TEXT("最后那个怎么是哑的？"),TEXT("烟花放得断断续续，跟我家网一样。")},{TEXT("新年好！烟花挺好看，就是中间冷了几秒。"),TEXT("新年好！我录下来了，手机里全是人头。")},{TEXT("我在橘子岛都看见了！新年好！"),TEXT("新年快乐！我妈说比电视里的好看。")}}
};
FPartyPay PartyReward(FSim& G,int Festival,int Stars,int Yuan)
{
    FPartyPay Pay;auto& S=G.S;if(Festival<0||Festival>=CountFestivals)return Pay;
    Stars=FMath::Clamp(Stars,0,3);Pay.Yuan=Yuan/10*10;Pay.Fame=Stars;
    S.Festivals.PlayedDay=S.Day;S.Festivals.BestStars.SetNumZeroed(CountFestivals);S.Festivals.BestStars[Festival]=FMath::Max(S.Festivals.BestStars[Festival],Stars);
    if(Pay.Yuan)G.Change(Events,Pay.Yuan/10);
    S.Energy=FMath::Max(0,S.Energy-15);G.Award(10+Stars*8,Pay.Fame);
    G.Emit(EHappen::PartyDone,Festival,Stars);
    if(const TCHAR* Line=Gossip[Festival][Stars<=1?0:Stars-1][(S.Day/2+Stars)%2];Line[0])
        if(const int Who=MainVillager(G,(Festival*2+Stars+S.Day)%6))Say(G,Who,Line);
    return Pay;
}
FPartyPay CloseParty(FSim& G,FParty& R)
{
    FPartyPay Pay;if(R.Stage!=3){R.Stage=0;return Pay;}
    const int Stars=R.Stars();int Yuan=0;auto& L=G.S.Lands[0];
    if(R.Game==GamePack)
    {
        Yuan=R.Pack.Packed*12+R.Pack.Big*6+R.Pack.Fast*10;
        // The station is ahead of its orders for the rest of the day.
        for(auto& B:L.Places)if(B.Kind==ParcelStation){auto& Shop=OpenShop(G,0,B);Shop.Cover=FMath::Max(Shop.Cover,G.S.Minute+120+Stars*60);Shop.Help=10+Stars*6;for(int I=0;I<R.Pack.Broken+R.Pack.Fallen&&I<4;++I)RateShop(Shop,2.);for(int I=0;I<Stars;++I)RateShop(Shop,5.);break;}
    }
    else if(R.Game==GameDesk)
    {
        Yuan=R.Desk.Filled()*30+R.Desk.Pleased*25;
        for(auto& B:L.Places)if(Lodging(B.Kind)&&B.Ready()){auto& Shop=OpenShop(G,0,B);for(int I=0;I<2;++I)RateShop(Shop,2.6+Stars*.8);}
    }
    else if(R.Game==GameLights)Yuan=int(R.Lights.Cheer*300)+R.Lights.Right*30;
    else if(R.Game==GameFire)Yuan=R.Score/6;
    else if(R.Game==GameSurf)Yuan=Stars?SurfPrize(R.Surf.Rank()):0;
    Pay=PartyReward(G,R.Festival,Stars,Yuan);R.Stage=0;++G.Revision;return Pay;
}
struct FPartyModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Party");}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::PartyCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::PartyPages(UI,Page);}
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::PartyTick(P,Dt);}
    void Cast(AIslandCaptain& P,double Time)override{Harbor::PartyCast(P,Time);}
};
FModule& PartyModule()
{
    static FPartyModule Module;
    return Module;
}
}
