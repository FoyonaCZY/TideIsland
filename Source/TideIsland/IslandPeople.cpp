#include "IslandSim.h"
#include "IslandHomes.h"
#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandTreasury.h"
#include "IslandStaff.h"
#include "IslandEconomics.h"

namespace Tide
{
// One name is enough on a small island. Whoever shares it with somebody gets something in front.
const TCHAR* MenNames[NameCount]={TEXT("马努"),TEXT("塔内"),TEXT("凯"),TEXT("特瓦"),TEXT("西奥内"),TEXT("拉图"),TEXT("基里"),TEXT("埃托"),TEXT("诺阿"),TEXT("塔玛"),TEXT("约恩"),TEXT("帕里"),TEXT("伊奥"),TEXT("鲁卡"),TEXT("托马"),TEXT("维利"),TEXT("阿里"),TEXT("梅托"),TEXT("瓦卡"),TEXT("奥托"),
    TEXT("塞米"),TEXT("乔希"),TEXT("皮塔"),TEXT("科尼"),TEXT("法莱"),TEXT("努库"),TEXT("雅各布"),TEXT("莫塞"),TEXT("提奥"),TEXT("巴里"),TEXT("埃罗"),TEXT("哈卢"),TEXT("拉基"),TEXT("韦斯"),TEXT("卡洛"),TEXT("塔塔"),TEXT("本"),TEXT("里奇"),TEXT("萨姆"),TEXT("图伊")};
const TCHAR* WomenNames[NameCount]={TEXT("莫阿娜"),TEXT("希娜"),TEXT("蕾拉"),TEXT("安娜"),TEXT("梅蕾"),TEXT("韦拉"),TEXT("菲菲"),TEXT("洛塔"),TEXT("塔莱"),TEXT("玛蕾"),TEXT("奈奈"),TEXT("伊娃"),TEXT("瓦妮"),TEXT("萨拉"),TEXT("丽塔"),TEXT("苏苏"),TEXT("拉薇"),TEXT("米娅"),TEXT("艾拉"),TEXT("露露"),
    TEXT("特蕾"),TEXT("佩妮"),TEXT("莉塔"),TEXT("海伦"),TEXT("阿洛"),TEXT("娜娜"),TEXT("朵拉"),TEXT("琪琪"),TEXT("贝拉"),TEXT("塔希"),TEXT("莱莱"),TEXT("茉莉"),TEXT("埃玛"),TEXT("罗莎"),TEXT("瓦伊"),TEXT("妮可"),TEXT("卡拉"),TEXT("珍妮"),TEXT("薇薇"),TEXT("奥拉")};
static FString FullName(int Seq)
{
    static const TCHAR* Front[]={TEXT(""),TEXT("小"),TEXT("大"),TEXT("高个"),TEXT("卷毛"),TEXT("码头"),TEXT("胖"),TEXT("北岸")};
    const int Of=(Seq*11+Seq/2*7)%NameCount;return FString(Front[(Seq/(NameCount*2))%UE_ARRAY_COUNT(Front)])+(Seq&1?WomenNames[Of]:MenNames[Of]);
}
static FString ChildName(const FString&,int Seq){return FString(TEXT("小"))+(Seq&1?WomenNames[(Seq*13)%NameCount]:MenNames[(Seq*13)%NameCount]);}
void FSim::AddImmigrant(FTILand& L,int HouseId,int Age,int Parent)
{
    auto* H=L.ById(HouseId);
    if(!H||L.Occupants(HouseId)>=H->Capacity()||L.People.Num()>=MostPeople)return;
    auto& R=L.People.AddDefaulted_GetRef();
    R.Id=S.Next++;R.Name=FullName(S.NextName++);
    R.Home=HouseId;R.Parent=Parent;R.Age=Age<0?18+Roll(29):Age;
    R.Born=S.Day-R.Age*SeasonDays*4-(R.Age?Roll(SeasonDays*4):0);
    R.Skill=1+Roll(4);{const int Luck=Roll(100);R.Learning=R.Age<16?0:Luck<52?0:Luck<90?1:2;}R.Trait=Roll(6);R.Color=R.Id%12;
    static const int Wishes[]={Berry,Tomato,Fish,Coconuts,Carrot,Crab,Egg,Cheese,Milk,Melon,Pumpkin,Grain};
    R.Wish=Wishes[Roll(12)];R.Balance=130+Roll(270);
    R.Mood=69+Roll(22);R.Hunger=92;
    auto& G=Maps[L.Id];
    FIntPoint P=G.Approach(H->Cell,FIntPoint(0,0));
    R.Position=Pt(P)+FVector2D((R.Id%3-1)*.20,(R.Id/3%3-1)*.23);
    R.Destination=HouseId;R.Mode=Off;
}

static TArray<int> Household(const FTILand& Land,int PersonId)
{
    TArray<int> Members;
    const auto* Person=Land.Person(PersonId);
    if(!Person)return Members;
    const FTIPerson* Adult=Person;
    if(Person->Age<18&&Person->Parent)if(const auto* Parent=Land.Person(Person->Parent))Adult=Parent;
    Members.Add(Adult->Id);
    if(const auto* Partner=Land.Person(Adult->Partner);Partner&&Partner->Partner==Adult->Id)Members.AddUnique(Partner->Id);
    for(const auto& Child:Land.People)if(Child.Age<18&&Members.Contains(Child.Parent))Members.AddUnique(Child.Id);
    return Members;
}

static int HouseholdHome(const FTILand& Land,const TArray<int>& Members,bool Growing)
{
    int BestId=0,BestScore=MAX_int32;
    FIntPoint Centre=FIntPoint::ZeroValue;
    if(!Members.IsEmpty())if(const auto* Head=Land.Person(Members[0]))Centre=Cell(Head->Position);
    for(const auto& Home:Land.Places)
    {
        if(!IsHome(Home.Kind)||!Home.Ready()||(OwnHome(Land,Home)&&!Members.Contains(Home.Owner)))continue;
        int AlreadyHome=0;for(int Id:Members)if(const auto* Member=Land.Person(Id))AlreadyHome+=Member->Home==Home.Id;
        const int OtherResidents=Land.Occupants(Home.Id)-AlreadyHome;
        if(Home.Capacity()-OtherResidents<Members.Num()+int(Growing))continue;
        const int Score=(Members.Contains(Home.Owner)?-100000:0)+OtherResidents*1000+(Home.Capacity()-Members.Num())*30-Land.Value(Home.Cell)*2+Range(Centre,Home.Cell);
        if(Score<BestScore){BestScore=Score;BestId=Home.Id;}
    }
    return BestId;
}

bool FSim::MoveHousehold(FTILand& Land,int PersonId,int HouseId)
{
    const TArray<int> Members=Household(Land,PersonId);
    const auto* Home=Land.ById(HouseId);
    if(Members.IsEmpty()||!Home||!IsHome(Home->Kind)||!Home->Ready()||(OwnHome(Land,*Home)&&!Members.Contains(Home->Owner)))return false;
    int Incoming=0;
    for(int Id:Members)
    {
        const auto* Member=Land.Person(Id);if(!Member)return false;
        if(Member->Owner&&Member->Home!=HouseId)return false;
        Incoming+=Member->Home!=HouseId;
    }
    if(!Incoming||Land.Occupants(HouseId)+Incoming>Home->Capacity())return false;
    for(int Id:Members)if(auto* Member=Land.Person(Id))Member->Home=HouseId;
    ++Revision;return true;
}

bool FSim::SettleHouseholds(FTILand& Land)
{
    bool Changed=false;
    for(int Index=0;Index<Land.People.Num();++Index)
    {
        const auto& Person=Land.People[Index];
        const auto* Partner=Land.Person(Person.Partner);
        if(!Partner||Person.Id>=Partner->Id||Partner->Partner!=Person.Id)continue;
        const auto Members=Household(Land,Person.Id);
        bool Apart=false;for(int Id:Members)if(const auto* Member=Land.Person(Id))Apart|=Member->Home!=Person.Home;
        const auto* Current=Land.ById(Person.Home);
        const bool Young=Person.Age>=23&&Person.Age<=42&&Partner->Age>=23&&Partner->Age<=42;
        const bool NeedsRoom=Young&&Current&&Current->Capacity()<=Land.Occupants(Current->Id);
        if(!Apart&&!NeedsRoom)continue;
        int Destination=HouseholdHome(Land,Members,Young);
        if(!Destination&&Apart)Destination=HouseholdHome(Land,Members,false);
        if(Destination&&MoveHousehold(Land,Person.Id,Destination))
        {
            Log(Person.Name+TEXT("一家搬到了一起"),true);
            Changed=true;
        }
        else if(Apart||NeedsRoom)for(int Id:Members)if(auto* Member=Land.Person(Id);Member&&(Apart||Member->Adult()))
            Member->Thought=Apart?TEXT("一家人分两处住，吃个饭得喊半天。有大点的房子没？"):TEXT("想添个孩子，可屋里转个身都费劲。");
    }
    return Changed;
}

void FSim::Emigrate(FTILand& L,int Id,bool Died)
{
    auto* Person=L.Person(Id);
    if(!Person)return;
    FString Who=Person->Name;
    for(auto& R:L.People)
    {
        if(R.Partner==Id){R.Partner=0;R.Mood=FMath::Max(5,R.Mood-9);}
        if(R.FriendId==Id){R.FriendId=0;R.Relationship=0;}
    }
    for(auto& B:L.Places)if(B.Owner==Id){if(FirmAt(S,B.Id))B.Owner=-1;else Found(*this,L,B,-1,40,0);} // the neighbours take it over
    const FIntPoint Last=Cell(Person->Position);const int Age=Person->Age;
    L.People.RemoveAll([Id](const auto& R){return R.Id==Id;});
    Emit(Died?EHappen::Died:EHappen::MovedOut,-1,Age,Id,Last,L.Id);
    if(!Died)++S.Nation.Overseas;
    Log(Who+(Died?TEXT("去世了"):TEXT("出国打工了")),true);
}
void FSim::Assign(FTILand& L)
{
    L.PayLaw=LawOn(*this,LawWage)?112:100;
    // Half of the hands in a hospital or at a control tower must have learned something, the other half can be anybody.
    struct FPost {int Place;int Need;double Pay;};
    TArray<FPost> Posts;
    for(auto& B:L.Places)
    {
        B.Jobs=B.Experts=0;const int Slots=B.JobSlots(),Need=Plans[B.Kind].Learn;
        if(!B.Private()&&S.Economy.Strike>=S.Day&&B.Kind!=Clinic&&B.Kind!=Hospital)continue;
        const double Pay=B.Private()?(B.Pay?B.Pay:S.Economy.Wage)*.1:L.Salary*(B.Budget==0?.85:B.Budget==2?1.25:1.)+(B.Priority-1)*5;
        for(int J=0;J<Slots;++J)Posts.Add({B.Id,Need&&J<(Slots+1)/2?Need:0,Pay});
    }
    Posts.StableSort([](const FPost& A,const FPost& B){return A.Pay!=B.Pay?A.Pay>B.Pay:A.Need>B.Need;});
    const uint32 Way=Maps[L.Id].Drawn;
    TMap<int,int> Was;for(auto& R:L.People){if(R.Work)Was.Add(R.Id,R.Work);R.Wage=0;R.Work=0;if(R.Post&&!L.ById(R.Post))R.Post=0;}
    auto Take=[&](FTIPerson& R,FTIPlace& B)
    {
        R.Work=B.Id;R.Wage=B.Owner==R.Id?0:PayOf(L,R);++B.Jobs;
        const uint32 Key=HashCombine(HashCombine(uint32(B.Id)*2654435761u,uint32(R.Home)),Way*2+uint32(L.Built(Stop)>0));if(R.TravelKey==Key)return;
        auto* House=L.ById(R.Home);
        auto& G=Maps[L.Id];
        FIntPoint Origin=G.Approach(House?House->Cell:Cell(R.Position),B.Cell);
        int Cost=0;
        G.Path(Origin,B.Cell,&Cost);
        R.Travel=Cost<0?125:FMath::Min(125,Cost/(L.Built(Stop)?6:3));R.TravelKey=Key;
    };
    // Managers keep their shop and whoever was put somewhere stays there. Everybody else goes where hands are missing.
    TMap<int,int> Filled;
    auto Fix=[&](FTIPerson* R,FTIPlace* B)
    {
        if(!R||!B||R->Work||!R->Adult()||B->Jobs>=B->JobSlots()||(B->Owner>0&&B->Owner!=R->Id)||(R->Business&&R->Business!=B->Id&&L.ById(R->Business)))return;
        Take(*R,*B);++Filled.FindOrAdd(B->Id);
    };
    for(const auto& Shop:S.Market.Shops)if(Shop.Island==L.Id&&Shop.Manager)Fix(L.Person(Shop.Manager),L.ById(Shop.Place));
    for(auto& R:L.People)if(R.Post)Fix(&R,L.ById(R.Post));
    TArray<int> Free;TArray<FIntPoint> From;
    for(int I=0;I<L.People.Num();++I){const auto& R=L.People[I];if(R.Work||!R.Adult())continue;const auto* H=L.ById(R.Home);Free.Add(I);From.Add(H?H->Cell:Cell(R.Position));}
    for(const auto& Post:Posts)
    {
        auto* B=L.ById(Post.Place);
        if(int* Known=Filled.Find(Post.Place);Known&&*Known>0&&!Post.Need){--*Known;continue;}
        if(B->Jobs>=B->JobSlots())continue;
        int Best=-1,Score=INT_MAX;
        for(int F=0;F<Free.Num();++F)
        {
            const auto& R=L.People[Free[F]];
            if(R.Learning<Post.Need||(R.Business&&R.Business!=B->Id&&L.ById(R.Business)))continue;
            int V=Range(From[F],B->Cell)*7-R.Skill*2+(R.Learning-Post.Need)*45; // nobody sends an engineer to pick coconuts as long as somebody else is free
            if((Plans[B->Kind].Group==2&&R.Trait==1)||(Plans[B->Kind].Group==3&&R.Trait==0))V-=20;
            if(B->Owner==R.Id)V-=1000;
            if(Was.FindRef(R.Id)==B->Id)V-=60; // nobody changes for the sake of it
            if(V<Score){Score=V;Best=F;}
        }
        if(Best<0){if(Post.Need&&LawOn(*this,LawExperts)&&S.Treasury.Reserves>50){++B->Jobs;++B->Experts;}continue;}
        Take(L.People[Free[Best]],*B);Free.RemoveAtSwap(Best);From.RemoveAtSwap(Best);
    }
    RosterRest(*this,L);
}
void FSim::Schedule(FTILand& L)
{
    int H=S.Minute/60, ActiveJobs=0;
    TArray<int> Active;
    for(auto& B:L.Places) if(B.Hours>0)Active.Add(B.Id);
    int HallId=L.Nearest(Hall,{0,0});
    auto& G=Maps[L.Id];
    for(auto& R:L.People)
    {
        int Dest=R.Home,Routine=R.Age>=67?Retired:Off;
        FIntPoint Now=Cell(R.Position);
        const auto* Job=AtWork(R)&&R.Adult()?L.ById(R.Work):nullptr;
        const bool Shift=Job&&OnShift(S,*Job,H);
        if(Shift){Dest=R.Work;Routine=R.Work==R.Business?Merchant:Working;}
        else if(R.AwayFor==LeaveTraining&&OnLeave(R,S.Day)&&H>=8&&H<17&&L.Built(School)){Dest=L.Nearest(School,Now);Routine=Studying;}
        else if(H>=8&&H<17&&H!=12)
        {
            if(R.Age>=6&&R.Age<18&&L.Built(School)){Dest=L.Nearest(School,Now);Routine=Studying;}
            else if(R.Adult()&&ActiveJobs<Active.Num()&&ActiveJobs<4){Dest=Active[ActiveJobs++];Routine=Builder;}
            else if(R.Mood<40&&L.Built(Clinic)){Dest=L.Nearest(Clinic,Now);Routine=Recover;}
            else if(R.Id%3!=0){Dest=L.Nearest(Park,Now);Routine=Leisure;}
            else if(R.Adult()){Dest=HallId;Routine=Builder;}
        }
        if(!Shift&&(H==12||H==17))
        {
            Dest=L.Nearest((H==12&&L.Built(Cafe))?Cafe:Market,Now);
            Routine=Shopping;
        }
        if(!Shift&&(H==19||H==20))
        {
            auto* Friend=L.Person(R.FriendId);
            if(Friend&&(R.Id+S.Day)%3==0)Dest=Friend->Home;
            else Dest=L.Nearest((R.Id%3==0&&L.Built(Fountain))?Fountain:Park,Now);
            Routine=Leisure;
        }
        auto* B=L.ById(Dest);
        if(!B){Dest=R.Home;B=L.ById(R.Home);Routine=Off;}
        if(B&&B->Id==R.Home&&B->Repair&&B->Hours>0)if(auto* Hall=L.ById(HallId)){Dest=HallId;B=Hall;Routine=Off;}   // nobody waits in the ashes: the government takes them in
        if(!B)continue;
        if(!G.Stand(R.Position))R.Position=Pt(G.Approach(Now,{0,0}));
        R.Destination=Dest;
        FIntPoint Goal=G.Approach(B->Cell,Cell(R.Position));
        if(Routine==Leisure&&(B->Kind==Park||B->Kind==Fountain||B->Kind==Garden))
        {
            // The public tile remains traversable, while its central planting
            // or basin is not a place for residents to finish a visit.
            const FIntPoint Origin=Cell(R.Position);
            FIntPoint Stop=Origin;
            int Best=MAX_int32;
            for(int Index=0;Index<4;++Index)
            {
                const FIntPoint Candidate=B->Cell+Cardinal[(R.Id+S.Day+Index)%4];
                if(!G.Walk(Candidate))continue;
                if(G.Components.Num()==FMap::Size&&G.Walk(Origin)&&G.Components[FMap::Id(Candidate)]!=G.Components[FMap::Id(Origin)])continue;
                const int Score=Range(Origin,Candidate)*10+G.Cost[FMap::Id(Candidate)];
                if(Score<Best){Best=Score;Stop=Candidate;}
            }
            Goal=Stop;
        }
        if((Routine==Shopping||Routine==Leisure||Routine==Builder)&&R.Id%3!=0)
        {
            auto Alt=B->Cell+Cardinal[(R.Id+S.Day)%4];
            if(G.Walk(Alt)&&(G.Components.Num()!=FMap::Size||G.Components[FMap::Id(Alt)]==G.Components[FMap::Id(Goal)]))Goal=Alt;
        }
        R.Path=G.Path(Cell(R.Position),Goal);
        R.Mode=Routine;
    }
}
void FSim::MovePeople(FTILand& L,double Tiles)
{
    auto& G=Maps[L.Id];
    for(auto& R:L.People)
    {
        double Budget=Tiles*(R.Age>=70?.76:1.);
        while(Budget>1.e-5&&!R.Path.IsEmpty())
        {
            FIntPoint Next=R.Path[0];
            if(!G.Walk(Next)){R.Path.Reset();break;}
            FVector2D Goal=Pt(Next)+FVector2D((R.Id%5-2)*.087,((R.Id/5)%5-2)*.087);
            double Rate=G.Cost[FMap::Id(Next)]<10?1.45:.79;
            FVector2D V=Goal-R.Position;
            double Dist=V.Size();
            if(Dist<=Rate*Budget){R.Position=Goal;Budget-=Dist/Rate;R.Path.RemoveAt(0,1,EAllowShrinking::No);}
            else {R.Position+=V*(Rate*Budget/Dist);Budget=0;}
        }
    }
}
int FSim::PowerUse(const FTIPlace& B)
{
    const int K=B.Kind;int Use=0;
    if(K==Greenhouse)Use+=4*B.Level;
    else if(Plans[K].Jobs)Use+=B.Level*(Plans[K].Group==3?2:1);
    else if(K==Lamp||K==Beacon||K==Vending||K==EbikeDock)Use+=1;
    else if(K==Mast)Use+=2;
    if(K==Diesel)return 0;
    if(K==Ferris)Use+=8;
    else if(K==Desal)Use+=24*B.Level;
    else if(K==DataCentre)Use+=60*B.Level;
    else if(K==Airport||K==CargoPort||K==Stadium||K==LaunchPad)Use+=12*B.Level;
    else if(K==Hospital||K==Mall||K==Casino||K==TvStation||K==CableStation||K==Sewage)Use+=6*B.Level;
    else if(K==Hotel)Use+=5*B.Level;
    else if(K==Cinema)Use+=2;
    return Use;
}
void FSim::Utilities(FTILand& L)
{
    L.Capacity=14+24*L.Total(Well)+120*L.Total(Desal);L.Used=L.People.Num()+L.Visitors;
    if(L.Id==0&&HasCommunityProject(1))L.Capacity+=6;
    static const int SolarYield[5]={16,8,3,18,5};
    L.Power=14+(S.Treasury.Dry?0:L.Total(Diesel)*160)+L.Total(Wind)*24+L.Total(Solar)*SolarYield[FMath::Clamp(S.Weather,0,4)];L.Demand=0;
    for(auto& B:L.Places)if(B.Ready())
    {
        L.Used+=WaterUse(*this,B);
        L.Demand+=PowerUse(B);
    }
    if(S.Weather==Heat)L.Capacity=L.Capacity*3/4;
    if(S.Weather==Showers)L.Capacity+=9;
    if(L.Policy==Green)L.Capacity+=5;
    L.Capacity=FMath::RoundToInt32(L.Capacity*(.7+.3*BudgetOf(*this,BudgetWorks)*.01));
    L.Thirst=FMath::Max(0,L.Used-L.Capacity);
}
void FSim::UpdateOccupations(FTILand& L)
{
    for(int i=L.People.Num()-1;i>=0;--i)
    {
        auto& R=L.People[i];
        int Age=(S.Day-R.Born)/(SeasonDays*4);
        if(Age>R.Age)
        {
            R.Age=Age;
            if(Age==18||Age==67)Log(R.Name+(Age==18?TEXT("成年了"):TEXT("退休了")),true);
            if(Age==18||Age==67)Emit(Age==18?EHappen::GrewUp:EHappen::Retired,-1,Age,R.Id,Cell(R.Position),L.Id);
            if(Age>87+FMath::Min(4,L.Built(Clinic)*2)&&Roll(100)<34){Emigrate(L,R.Id,true);continue;}
        }
        R.Hunger=FMath::Max(0,R.Hunger-20);
        R.Streak=AtWork(R)?R.Streak+1:0;
        if(AtWork(R))
        {
            ++R.Shifts;
            if(R.Shifts%(L.Built(School)?4:8)==0)R.Skill=FMath::Min(10,R.Skill+1);
        }
    }
}
void FSim::Life(FTILand& L)
{
    int Children=0,Parents=0,HouseId=0;
    const int Schools=L.Built(School);
    for(int i=L.People.Num()-1;i>=0;--i)
    {
        auto& R=L.People[i];
        auto* H=L.ById(R.Home);
        int V=H?L.Value(H->Cell):65;
        const int Goal=MoodGoal(*this,L,R);
        R.Mood=FMath::Clamp((R.Mood*2+Goal+Roll(5)-2)/3,1,100);
        R.Thought=TEXT("");
        if(R.Sick>0)R.Thought=TEXT("头疼，浑身没劲。医生呢？");
        else if(R.Hunger<38)R.Thought=TEXT("货架又空了。船什么时候来？");
        else if(L.Thirst>0)R.Thought=TEXT("洗着头停水了。总统知道吗？");
        else if(R.Travel>40)R.Thought=TEXT("通勤一小时，在岛上。能不能修条近路？");
        else if(V<85)R.Thought=TEXT("隔壁又吵又臭，晚上窗户都不敢开。");
        else if(R.Balance<18)R.Thought=TEXT("信用卡都刷爆了，房租能不能缓缓？");
        else if(R.Partner&&L.Person(R.Partner)&&L.Person(R.Partner)->Home!=R.Home)R.Thought=TEXT("跟对象分两处住，跟异地恋似的。");
        else if(R.Parent&&R.Age<18&&L.Person(R.Parent)&&L.Person(R.Parent)->Home!=R.Home)R.Thought=TEXT("我想回我妈那儿住。");
        else if(R.Age<18&&!Schools)R.Thought=TEXT("岛上没学校，我天天在家上网课。");
        else if(R.Trait==5&&R.Balance>320)R.Thought=TEXT("我攒了点钱想开家店，总统给批块地呗？");
        // Three bad days and somebody says so. Three more without an answer and they are gone. Children stay with the family.
        if(R.Mood<40&&R.Age>=18)++R.Unhappy;else R.Unhappy=FMath::Max(0,R.Unhappy-1);
        if(R.Unhappy>=3&&!R.Notice&&L.People.Num()>3)
        {
            R.Notice=S.Day;const int Why=WhyUnhappy(*this,L,R);
            Emit(EHappen::WantsOut,Why,0,R.Id,Cell(R.Position),L.Id);
            Log(R.Name+TEXT("想出国打工"),true);
        }
        else if(R.Notice&&R.Mood>=54){R.Notice=0;R.Unhappy=0;Log(R.Name+TEXT("决定留下"));}
        else if(R.Notice&&S.Day>=R.Notice+NoticeDays&&L.People.Num()>3){Emigrate(L,R.Id,false);continue;}
        if(!R.FriendId&&L.People.Num()>1)
        {
            auto& F=L.People[(i+1+Roll(L.People.Num()-1))%L.People.Num()];
            R.FriendId=F.Id;R.Relationship=10;
        }
        else if(auto* F=L.Person(R.FriendId))
        {
            int Delta=R.Mood>45?2+Roll(4):-4;
            if(R.Trait==F->Trait||R.Work==F->Work)Delta++;
            R.Relationship=FMath::Clamp(R.Relationship+Delta,0,100);
            if(R.Relationship==0){R.FriendId=0;R.Thought=TEXT("刚跟人吵了一架，别理我。");}
            if(!R.Partner&&!F->Partner&&R.Relationship>=68&&R.Adult()&&F->Adult()&&F->Id!=R.Parent&&R.Id!=F->Parent&&(!R.Parent||R.Parent!=F->Parent))
            {
                R.Partner=F->Id;F->Partner=R.Id;
                Emit(EHappen::Married,F->Id,0,R.Id,Cell(R.Position),L.Id);
                Log(FString::Printf(TEXT("%s和%s结婚了"),*R.Name,*F->Name),true);
            }
        }
        const auto* Partner=L.Person(R.Partner);
        bool RecentChild=false;
        for(const auto& Child:L.People)if(Child.Age<18&&(Child.Parent==R.Id||(Partner&&Child.Parent==Partner->Id))&&S.Day-Child.Born<14){RecentChild=true;break;}
        if(!Children&&Partner&&R.Partner>R.Id&&Partner->Partner==R.Id&&Partner->Home==R.Home&&R.Age>=23&&R.Age<=42&&Partner->Age>=23&&Partner->Age<=42&&R.Mood>=65&&Partner->Mood>=65&&R.Hunger>=50&&Partner->Hunger>=50&&L.Thirst==0&&H&&H->Ready()&&L.Occupants(R.Home)<H->Capacity()&&!RecentChild&&Roll(100)<4)
        {
            Children=1;Parents=R.Id;HouseId=R.Home;
        }
        if(H&&H->Ready()&&!H->Owner&&S.Economy.Entry!=EntryNone&&R.Adult()&&R.Balance>L.AveragePrice(H->Cell)+180&&R.Trait==4)
        {
            int Pay=L.AveragePrice(H->Cell);
            R.Balance-=Pay;H->Owner=R.Id;R.Owner=true;Change(Construction,Pay);
            Log(R.Name+TEXT("买下了住房"),true);
        }
        if(R.Owner&&R.Balance<12&&H&&H->Owner==R.Id)
        {
            int Pay=L.AveragePrice(H->Cell)*3/4;
            if(S.Wallet>Pay+450)
            {
                R.Balance+=Pay;R.Owner=false;H->Owner=0;
                Change(Construction,-Pay);
                Log(R.Name+TEXT("卖掉了住房"),true);
            }
        }
        if(V<90&&S.Day%4==0&&!R.Owner)
        {
            const auto Members=Household(L,R.Id);
            if(Members.Num()==1)for(auto& B:L.Places)if(IsHome(B.Kind)&&!B.Owner&&B.Capacity()>L.Occupants(B.Id)+L.FamilyReservations(B.Id)&&L.Value(B.Cell)>V+25)
            {R.Home=B.Id;Log(R.Name+TEXT("因噪音搬家"));break;}
        }
    }
    if(Children&&L.People.Num()<MostPeople&&(LawOn(*this,LawChild)||Roll(2)))
    {
        auto* R=L.Person(Parents);
        if(R&&L.Person(R->Partner))
        {
            FString N=R->Name;
            AddImmigrant(L,HouseId,0,Parents);
            L.People.Last().Name=ChildName(N,S.NextName);
            Emit(EHappen::Born,Parents,0,L.People.Last().Id,Cell(L.People.Last().Position),L.Id);
            Log(N+TEXT("家添了孩子"),true);
        }
    }
}
}


