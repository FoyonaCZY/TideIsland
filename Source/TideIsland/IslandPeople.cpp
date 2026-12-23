#include "IslandSim.h"

namespace Tide
{
static FString FullName(int Seq)
{
    if(Seq<32)return Names[Seq];
    const TCHAR* Family[]={TEXT("吴"),TEXT("李"),TEXT("陶"),TEXT("陆"),TEXT("苏"),TEXT("徐"),TEXT("阮"),TEXT("姚"),TEXT("廖"),TEXT("石"),TEXT("钟"),TEXT("应"),TEXT("葛"),TEXT("章"),TEXT("池"),TEXT("于"),TEXT("高"),TEXT("龚"),TEXT("游"),TEXT("郑"),TEXT("汤"),TEXT("柳"),TEXT("蔡"),TEXT("林"),TEXT("卢"),TEXT("刘"),TEXT("邱"),TEXT("王"),TEXT("万"),TEXT("胡"),TEXT("俞"),TEXT("段")};
    const TCHAR* Given[]={TEXT("南风"),TEXT("云舟"),TEXT("阿夏"),TEXT("欢"),TEXT("珺"),TEXT("七海"),TEXT("小棠"),TEXT("思远"),TEXT("雾"),TEXT("朝晖"),TEXT("小羽"),TEXT("竹音"),TEXT("絮"),TEXT("牧"),TEXT("小桥"),TEXT("静宜"),TEXT("明朗"),TEXT("楚"),TEXT("平安"),TEXT("声"),TEXT("柚子"),TEXT("洛"),TEXT("树"),TEXT("九月"),TEXT("新阳"),TEXT("小豆"),TEXT("宁"),TEXT("远川"),TEXT("青青"),TEXT("泽"),TEXT("少游"),TEXT("好")};
    return FString(Family[(Seq*17)%32])+Given[(Seq/32+Seq*7)%32];
}
void FSim::AddImmigrant(FTILand& L,int HouseId,int Age,int Parent)
{
    auto* H=L.ById(HouseId);
    if(!H||L.Occupants(HouseId)>=H->Capacity()||L.People.Num()>=240)return;
    auto& R=L.People.AddDefaulted_GetRef();
    R.Id=S.Next++;R.Name=FullName(S.NextName++);
    R.Home=HouseId;R.Parent=Parent;R.Age=Age<0?18+Roll(29):Age;
    R.Born=S.Day-R.Age*SeasonDays*4-(R.Age?Roll(SeasonDays*4):0);
    R.Skill=1+Roll(4);R.Trait=Roll(6);R.Color=R.Id%12;
    static const int Wishes[]={Berry,Tomato,Fish,Juice,Carrot,Shell,Bread,Cheese,Honey,Melon,Stew,Pie};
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
        if(!IsHome(Home.Kind)||!Home.Ready()||(Home.Owner&&!Members.Contains(Home.Owner)))continue;
        int AlreadyHome=0;for(int Id:Members)if(const auto* Member=Land.Person(Id))AlreadyHome+=Member->Home==Home.Id;
        const int OtherResidents=Land.Occupants(Home.Id)-AlreadyHome;
        if(Home.Capacity()-OtherResidents<Members.Num()+int(Growing))continue;
        const int Score=(Home.Owner?-100000:0)+OtherResidents*1000+(Home.Capacity()-Members.Num())*30-Land.Value(Home.Cell)*2+Range(Centre,Home.Cell);
        if(Score<BestScore){BestScore=Score;BestId=Home.Id;}
    }
    return BestId;
}

bool FSim::MoveHousehold(FTILand& Land,int PersonId,int HouseId)
{
    const TArray<int> Members=Household(Land,PersonId);
    const auto* Home=Land.ById(HouseId);
    if(Members.IsEmpty()||!Home||!IsHome(Home->Kind)||!Home->Ready()||(Home->Owner&&!Members.Contains(Home->Owner)))return false;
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
            Log(Person.Name+TEXT("一家搬进了新的住所，家人终于可以住在一起。"),true);
            Changed=true;
        }
        else if(Apart||NeedsRoom)for(int Id:Members)if(auto* Member=Land.Person(Id))
            Member->Thought=Apart?TEXT("想和家人住在一起，能留一处够全家住的房子吗？"):TEXT("家里越来越热闹了。要是能再多一间房就好了。");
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
    for(auto& B:L.Places)if(B.Owner==Id)B.Owner=0;
    L.People.RemoveAll([Id](const auto& R){return R.Id==Id;});
    Log(Who+(Died?TEXT("安详地离开了。邻居们在海边放了一束花。"):TEXT("决定搬离海岛，希望能找到更适合的工作和住处。")),true);
}
void FSim::Assign(FTILand& L)
{
    TArray<int> Positions;
    for(auto& B:L.Places)
    {
        B.Jobs=0;
        if(B.JobSlots()==0)continue;
        for(int j=0;j<B.JobSlots();j++)Positions.Add(B.Id);
    }
    Positions.StableSort([&](int A,int B){return L.ById(A)->Priority>L.ById(B)->Priority;});
    for(auto& R:L.People){R.Wage=0;R.Work=0;R.Travel=0;}
    for(int Id:Positions)
    {
        auto* B=L.ById(Id);
        int Best=-1,Score=INT_MAX;
        for(int i=0;i<L.People.Num();i++)
        {
            const auto& R=L.People[i];
            if(R.Work||!R.Adult()||(R.Business&&R.Business!=Id&&L.ById(R.Business)))continue;
            const auto* H=L.ById(R.Home);
            int V=Range(H?H->Cell:Cell(R.Position),B->Cell)*7-R.Skill*2;
            if((Plans[B->Kind].Group==2&&R.Trait==1)||(Plans[B->Kind].Group==3&&R.Trait==0))V-=20;
            if(B->Owner==R.Id)V-=1000;
            if(V<Score){Score=V;Best=i;}
        }
        if(Best<0)continue;
        auto& R=L.People[Best];
        R.Work=Id;R.Wage=B->Owner==R.Id?0:L.Salary+R.Skill;
        auto* House=L.ById(R.Home);
        auto& G=Maps[L.Id];
        FIntPoint Origin=G.Approach(House?House->Cell:Cell(R.Position),B->Cell);
        int Cost=0;
        G.Path(Origin,B->Cell,&Cost);
        R.Travel=Cost<0?125:FMath::Min(125,Cost/(L.Built(Stop)?6:3));
        ++B->Jobs;
    }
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
        if(H>=8&&H<17&&H!=12)
        {
            if(R.Work&&R.Adult()){Dest=R.Work;Routine=R.Work==R.Business?Merchant:Working;}
            else if(R.Age>=6&&R.Age<18&&L.Built(School)){Dest=L.Nearest(School,Now);Routine=Studying;}
            else if(R.Adult()&&ActiveJobs<Active.Num()&&ActiveJobs<4){Dest=Active[ActiveJobs++];Routine=Builder;}
            else if(R.Mood<40&&L.Built(Clinic)){Dest=L.Nearest(Clinic,Now);Routine=Recover;}
            else if(R.Id%3!=0){Dest=L.Nearest(Park,Now);Routine=Leisure;}
            else if(R.Adult()){Dest=HallId;Routine=Builder;}
        }
        if(H==12||H==17)
        {
            Dest=L.Nearest((H==12&&L.Built(Cafe))?Cafe:Market,Now);
            Routine=Shopping;
        }
        if(H==19||H==20)
        {
            auto* Friend=L.Person(R.FriendId);
            if(Friend&&(R.Id+S.Day)%3==0)Dest=Friend->Home;
            else Dest=L.Nearest((R.Id%3==0&&L.Built(Fountain))?Fountain:Park,Now);
            Routine=Leisure;
        }
        auto* B=L.ById(Dest);
        if(!B){Dest=R.Home;B=L.ById(R.Home);Routine=Off;}
        if(!B)continue;
        if(!G.Stand(R.Position))R.Position=Pt(G.Approach(Now,{0,0}));
        R.Destination=Dest;
        FIntPoint Goal=G.Approach(B->Cell,Cell(R.Position));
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
void FSim::Utilities(FTILand& L)
{
    L.Capacity=14+24*L.Total(Well);L.Used=L.People.Num()+L.Visitors;
    L.Power=14+L.Total(Wind)*24;L.Demand=0;
    for(auto& B:L.Places)if(B.Ready())
    {
        int K=B.Kind;
        if(K==Farm||K==Greenhouse||K==Ranch||K==Inn||K==Fountain)L.Used+=B.Level*2;
        if(K==Greenhouse&&S.Season()==1)L.Used+=B.Level*2;
        if(K==Greenhouse)L.Demand+=4*B.Level;
        else if(Plans[K].Jobs)L.Demand+=B.Level*(Plans[K].Group==3?2:1);
        else if(K==Lamp||K==Beacon)L.Demand+=1;
    }
    if(S.Weather==Heat)L.Capacity=L.Capacity*3/4;
    if(S.Weather==Showers)L.Capacity+=9;
    if(L.Policy==Green)L.Capacity+=5;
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
            if(Age==18||Age==67)Log(R.Name+(Age==18?TEXT("成年了，开始找工作。"):TEXT("光荣退休，在海边过起慢日子。")),true);
            if(Age>87+FMath::Min(4,L.Built(Clinic)*2)&&Roll(100)<34){Emigrate(L,R.Id,true);continue;}
        }
        R.Hunger=FMath::Max(0,R.Hunger-20);
        if(R.Work)
        {
            ++R.Shifts;
            if(R.Shifts%(L.Built(School)?4:8)==0)R.Skill=FMath::Min(10,R.Skill+1);
        }
    }
}
void FSim::Life(FTILand& L)
{
    int Children=0,Parents=0,HouseId=0;
    int ClinicCount=L.Built(Clinic),Parks=L.Built(Park),Schools=L.Built(School);
    bool FullHouse=L.Housing()<=L.People.Num();
    for(int i=L.People.Num()-1;i>=0;--i)
    {
        auto& R=L.People[i];
        auto* H=L.ById(R.Home);
        int V=H?L.Value(H->Cell):65;
        bool Homeless=!H||!H->Ready();
        int Goal=69+(V-110)/6+(L.Clean-75)/5+FMath::Min(7,ClinicCount*3+Parks*2+Schools)+FMath::Min(4,R.Affinity/15);
        Goal-=L.Thirst>0?FMath::Min(22,L.Thirst*2):0;
        Goal-=L.Demand>L.Power?6:0;
        Goal-=R.Hunger<38?25:0;Goal-=R.Balance<18?14:0;Goal-=R.Travel>40?10:0;
        if(R.Adult()&&!R.Work)Goal-=L.Jobs()<L.People.Num()/3?8:2;
        if(Homeless)Goal-=25;
        if(FullHouse&&R.Trait==4)Goal-=4;
        if(L.LandTax>10)Goal-=(L.LandTax-10)*2;
        if(R.Partner)Goal+=3;
        R.Mood=FMath::Clamp((R.Mood*2+Goal+Roll(5)-2)/3,1,100);
        R.Thought=TEXT("");
        if(R.Hunger<38)R.Thought=TEXT("好久没吃饱了，仓库里还有面包或蔬菜吗？");
        else if(L.Thirst>0)R.Thought=TEXT("取水总要排好久。能再修一口公共水井吗？");
        else if(R.Travel>40)R.Thought=TEXT("上下班绕了好远。修条近路或者开条班车吧。");
        else if(V<85)R.Thought=TEXT("夜里总听到工坊的声音，想搬到安静些的地方。");
        else if(R.Balance<18)R.Thought=TEXT("最近手头有点紧，房租能少收一些吗？");
        else if(R.Partner&&L.Person(R.Partner)&&L.Person(R.Partner)->Home!=R.Home)R.Thought=TEXT("想和家人住在一起，能留一处够全家住的房子吗？");
        else if(R.Parent&&R.Age<18&&L.Person(R.Parent)&&L.Person(R.Parent)->Home!=R.Home)R.Thought=TEXT("我想搬回家人身边，一起吃晚饭。");
        else if(R.Age<18&&!Schools)R.Thought=TEXT("好想在岛上也能和同学一起上学。");
        else if(R.Trait==5&&R.Balance>320)R.Thought=TEXT("如果有人划一块商业用地，我也想自己开店。");
        if(R.Mood<34)++R.Unhappy;else R.Unhappy=FMath::Max(0,R.Unhappy-1);
        if(R.Unhappy>=4&&L.People.Num()>3){Emigrate(L,R.Id,false); continue;}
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
            if(R.Relationship==0){R.FriendId=0;R.Thought=TEXT("我们拌了几句嘴，今天我只想一个人散步。");}
            if(!R.Partner&&!F->Partner&&R.Relationship>=68&&R.Adult()&&F->Adult()&&F->Id!=R.Parent&&R.Id!=F->Parent&&(!R.Parent||R.Parent!=F->Parent))
            {
                R.Partner=F->Id;F->Partner=R.Id;
                Log(FString::Printf(TEXT("%s和%s在海边办了一场婚礼。"),*R.Name,*F->Name),true);
            }
        }
        const auto* Partner=L.Person(R.Partner);
        bool RecentChild=false;
        for(const auto& Child:L.People)if(Child.Age<18&&(Child.Parent==R.Id||(Partner&&Child.Parent==Partner->Id))&&S.Day-Child.Born<14){RecentChild=true;break;}
        if(!Children&&Partner&&R.Partner>R.Id&&Partner->Partner==R.Id&&Partner->Home==R.Home&&R.Age>=23&&R.Age<=42&&Partner->Age>=23&&Partner->Age<=42&&R.Mood>=65&&Partner->Mood>=65&&R.Hunger>=50&&Partner->Hunger>=50&&L.Thirst==0&&H&&H->Ready()&&L.Occupants(R.Home)<H->Capacity()&&!RecentChild&&Roll(100)<4)
        {
            Children=1;Parents=R.Id;HouseId=R.Home;
        }
        if(H&&H->Ready()&&!H->Owner&&R.Adult()&&R.Balance>L.AveragePrice(H->Cell)+180&&R.Trait==4)
        {
            int Pay=L.AveragePrice(H->Cell);
            R.Balance-=Pay;H->Owner=R.Id;R.Owner=true;Change(Construction,Pay);
            Log(R.Name+TEXT("买下现在住的小屋，以后只交房产税。"),true);
        }
        if(R.Owner&&R.Balance<12&&H&&H->Owner==R.Id)
        {
            int Pay=L.AveragePrice(H->Cell)*3/4;
            if(S.Wallet>Pay+450)
            {
                R.Balance+=Pay;R.Owner=false;H->Owner=0;
                Change(Construction,-Pay);
                Log(R.Name+TEXT("把小屋卖回村社，继续租住。"),true);
            }
        }
        if(V<90&&S.Day%4==0&&!R.Owner)
        {
            const auto Members=Household(L,R.Id);
            if(Members.Num()==1)for(auto& B:L.Places)if(IsHome(B.Kind)&&!B.Owner&&B.Capacity()>L.Occupants(B.Id)+L.FamilyReservations(B.Id)&&L.Value(B.Cell)>V+25)
            {R.Home=B.Id;Log(R.Name+TEXT("搬到了更安静的街区。"));break;}
        }
    }
    if(Children&&L.People.Num()<240)
    {
        auto* R=L.Person(Parents);
        if(R&&L.Person(R->Partner))
        {
            FString N=R->Name;
            AddImmigrant(L,HouseId,0,Parents);
            Log(N+TEXT("家迎来了新成员，邻居们带来了鲜花和牛奶。"),true);
        }
    }
}
}


