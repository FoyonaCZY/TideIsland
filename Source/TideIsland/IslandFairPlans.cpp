#include "IslandFairPlot.h"
#include "IslandFestival.h"

// Where everything goes, festival by festival. Beach layouts use the frame of the shore: X inland from the waterline, Y to the right
// for whoever comes from the sea, both in cm. Lawn layouts are drawn around the middle of the lawn, the front is -X.
namespace Tide::Fest
{
using namespace Clay::Fair;
using Clay::Kit::EUse;

// Whoever puts it up or takes it down: a van, boxes, two who carry between them, one who works, one with the list.
void Crew(FPlot& Q,double X,double Y,V Work,double WorkYaw,bool Hammers,std::initializer_list<V> Via)
{
    if(!Q.Room(X,Y,150))return;
    const V Car=Q.At(X,Y),Pile=Q.At(X-40,Y+230);const double Turn=Q.Yaw(68);
    Q.Add(Car,[=](Batch& M){Clay::Kit::Van(M,Car,Turn,0xf7f8f6,0x12b5a6,21);});
    if(Q.Room(X-40,Y+230,90))Q.Add(Pile,[=,Seed=Q.Now.Festival](Batch& M){Crates(M,Pile,Turn+30,Seed);});
    for(int I=0;I<2;++I){auto& A=Q.Someone(EDuty::Carry,Q.At(X-90+I*30,Y+150+I*40),0);A.Way.Add(A.At);for(const V& P0:Via)A.Way.Add(P0+V(I*24-12,I*18-9,0));A.Way.Add(Work+FRotator(0,WorkYaw,0).RotateVector(V(-90,I*120-60,0)));A.Kind=-2;A.Group=I;A.From=Q.Now.Phase==Over?6*60+30:15*60;A.Until=Q.Now.Phase==Over?OverUntil:21*60;}
    auto& B=Q.Someone(Hammers?EDuty::Hammer:EDuty::Drill,Work,WorkYaw);B.Kind=-2;B.From=Q.Now.Phase==Over?6*60+30:15*60;B.Until=Q.Now.Phase==Over?OverUntil:21*60;
    auto& D=Q.Someone(EDuty::Foreman,Q.At(X-170,Y+60),Q.Yaw(180));D.Kind=-2;D.From=B.From;D.Until=B.Until;
}
void Sweepers(FPlot& Q,double X,double Y,double Wide,int Count)
{
    for(int I=0;I<Count;++I){auto& A=Q.Someone(EDuty::Sweep,Q.At(X+I*150,Y-Wide*.5+I*60),0);A.Way={A.At,Q.At(X+I*150+60,Y+Wide*.5-I*40)};A.Kind=int(Recycle);A.Group=I;A.From=6*60;A.Until=OverUntil;}
}

// A mown path with small lamps leads here from the next street. The gate stands on it and looks at the town.
void Entrance(FPlot& Q,const TCHAR* Text,C K0,C K2,C Shine,C Ground)
{
    const bool Own=Q.Now.Festival!=MusicFest;                      // the music festival has flags in every colour
    const int Lies=Q.Used.Num();const bool Sand=Q.Now.Festival==CanoeRace||Q.Now.Festival==NewYear;const auto Path=Trail(Q.G,Q.Now.Festival);for(const P& T:Path)if(P::Distance(T,Path[0])<6)Q.Used.Add({T,.20});
    for(int I=2;I+1<Path.Num()&&I<9;++I)
    {
        // It turns a little towards the usual camera, so that the name can be read.
        P Out=(Path[I+1]-Path[I-1]).GetSafeNormal();{const double A=FMath::DegreesToRadians(206.+FMath::Clamp(FMath::FindDeltaAngleDegrees(206.,FMath::RadiansToDegrees(FMath::Atan2(Out.Y,Out.X))),-34.,34.));Out=P(FMath::Cos(A),FMath::Sin(A));}const P Side(-Out.Y,Out.X);if(!Clear(Q.G,Path[I]+Side*.43,.06,false)||!Clear(Q.G,Path[I]-Side*.43,.06,false))continue;
        if(Sand){bool Hits=false;for(int J=0;J<Lies;++J)for(double E:{-.43,0.,.43})Hits|=P::Distance(Q.Used[J].Key,Path[I]+Side*E)<Q.Used[J].Value+.12;if(Hits)continue;}   // canoes, a stage: not over them
        const V S(Path[I].X*Unit,Path[I].Y*Unit,Clay::Roads::Relief(0).At(Path[I])),Ahead(Out.X,Out.Y,0);const double Face0=FMath::RadiansToDegrees(FMath::Atan2(-Out.Y,-Out.X));for(double E:{-1.,1.})Q.Used.Add({Path[I]+Side*E*.43,.1});
        Q.Add(S,[=](Batch& M){Gate(M,S,Face0,430,330,Text,K0,K2);});Q.Lamp(S+Ahead*110+V(0,0,250),Shine,1.f,700,0);Q.Pool(S+Ahead*60,340,Ground,.62);
        TArray<V> Row0;for(double E:{-1.,1.})for(int K=0;K<2;++K){const P T=Path[I]+Side*E*(.62+K*.24)+Out*(K*.12);if(Clear(Q.G,T,.05,false)){Q.Used.Add({T,.05});Row0.Add(V(T.X*Unit,T.Y*Unit,Clay::Roads::Relief(0).At(T)));}}
        if(Row0.Num())Q.Add(Row0[0],[=](Batch& M){for(int K=0;K<Row0.Num();++K)Feather(M,Row0[K],Face0+(K%2?-6:7),400,Own?K%2?C(Clay::Kit::White):K0:Party[(K*2+5)%6],Own?K2:Party[(K*2+1)%6],K%2&&!Own?TEXT("潮汐岛"):K%2?nullptr:Text);});break;
    }
    TArray<V> Row1;for(int I=1;I<Path.Num();I+=2){const P Side=(Path[I]-Path[I-1]).GetSafeNormal();const P T=Path[I]+P(-Side.Y,Side.X)*(I%4==1?.19:-.19);const V S(T.X*Unit,T.Y*Unit,Clay::Roads::Relief(0).At(T));Row1.Add(S);Q.Fair.Sparks.Add({S+V(0,0,43),0xffc46a});Q.Pool(S,150,0xffcf8a,.55);}
    if(Row1.Num())Q.Add(Row1[Row1.Num()/2],[=](Batch& M){for(const V& T:Row1)Stake(M,T);},0,false);
}

// ---------------------------------------------------------------- the music festival: a stage on the water, the audience on the sand

void PlanMusic(FPlot& Q,const FSea& Sea)
{
    const bool Full=Q.Now.Phase==Open;const double Share=Full?1.:Q.Now.Phase==SetUp?.62:.8,Turn=Sea.Shore.Yaw;constexpr double W=StageWide+90,D=StageDeep+70,High=520;Q.Frame=Sea.Shore.Frame();
    const V Deck=Sea.Stage(P(0,.18),-StageUp);auto On=[=](Batch& M){M.Set(V::ZeroVector,Turn);};
    Q.Add(Deck,[=](Batch& M){On(M);StageFloor(M,W,D,StageUp);});
    Q.Add(Deck,[=](Batch& M){On(M);StageFrame(M,W,D,StageUp,High,Share);});
    if(Full)
    {
        Q.Add(Deck,[=](Batch& M){On(M);StageGear(M,W,D,StageUp);});
        Q.Add(Deck,[=](Batch& M)
        {
            // Screen and the name on top. The picture on the screen is drawn afresh all the time.
            On(M);{const Clay::Kit::FSkin Shell(M,Clay::ESurf::Plastic);Clay::Kit::Soft(M,V(-D+44,0,StageUp+186),{14,W*1.56,292},0x141c24,FRotator::ZeroRotator,3);for(double S:{-1.,1.})Clay::Kit::Soft(M,V(-D+44,S*(W-62),StageUp+186),{14,84,292},0x141c24,FRotator::ZeroRotator,3);}
            const Clay::Kit::FSpot Up(M,V(D-46,0,High+17),180);Letters(M,V::ZeroVector,TEXT("潮汐音乐节"),124,24,0xfff6e0,0xff6b5b);
        });
    }
    const V A0=Deck+FRotator(0,Turn,0).RotateVector(V(D-4,W-86,StageUp-8)),B0=Q.At(34,W-86,14);Q.Add(A0,[=](Batch& M){Gangway(M,A0,B0,120);});
    if(!Full)
    {
        Crew(Q,560,-420,Deck+FRotator(0,Turn,0).RotateVector(V(90,W-300,StageUp)),Turn+180,Q.Now.Phase==SetUp,{B0+V(0,0,6),A0+V(0,0,6)});
        if(Q.Room(330,260,110)){const V S=Q.At(330,260);Q.Add(S,[=](Batch& M){for(int I=0;I<4;++I)Truss(M,S+V(0,I*36-54,16),S+V(300,I*36-54+I*4,16),30);});}
        if(Q.Now.Phase==Over){Sweepers(Q,230,0,900,3);const V S=Q.At(420,90);Q.Add(S,[=](Batch& M){Bags(M,S,5,3);});}
        return;
    }
    // Between the water and the first row.
    {const V S=Q.At(78,0);TArray<V> Line;for(int I=-3;I<=3;++I)if(FMath::Abs(I*212+20-(W-86))>150)Line.Add(Q.At(78,I*212-10));Q.Add(S,[=](Batch& M){for(const V& X:Line)Barrier(M,X,Turn);});}
    if(Q.Room(505,0,150)){const V S=Q.At(505,0);Q.Add(S,[=](Batch& M){DeskTent(M,S,Turn);});Q.Shy();auto& A=Q.Someone(EDuty::Mixer,S,Turn,V(-14,-30,0),180);A.Kind=-3;auto& B=Q.Someone(EDuty::Mixer,S,Turn,V(-10,52,0),180);B.Kind=-3;B.Group=1;Q.Lamp(S+V(0,0,190),0x9fd8ff,.5f,420,0);}
    Entrance(Q,TEXT("音乐节"),0x8b6fe0,0xff8fb8,0xffd2f0,0xffc6ec);
    // Lamp towers left and right of the audience.
    TArray<V> Tower;for(double S:{-1.,1.})for(double X:{360.,470.,250.})if(Q.Room(X,S*735,70)){const V T=Q.At(X,S*735);const C K=S<0?0xff6b5b:0x3d8bff;Q.Add(T,[=](Batch& M){LampTower(M,T,Turn,440,TEXT("音乐节"),K);});Tower.Add(T+V(0,0,432));break;}
    // Trade on both sides and along the grass. The barbecue opens for the night if there is one on the island, with a queue in front of it.
    TArray<int> Wares={SellTea,SellMerch,SellIce};if(Q.Ready[0]){Wares.Insert(int(SellSkewers),0);Wares.Insert(int(SellSquid),2);}int Next=0;
    static constexpr double Lots[][3]={{985,480,0},{985,-480,0},{520,905,90},{520,-905,-90},{985,810,0},{985,-810,0},{190,905,90},{190,-905,-90},{1340,480,0},{1340,-480,0}};
    TArray<V> Shops;for(const auto& L:Lots)if(Next<Wares.Num()&&Q.Room(L[0],L[1],150)){const V S=Q.At(L[0],L[1]);Q.Trade(S,Turn+L[2],Wares[Next],Wares[Next]==SellSkewers?4:Wares[Next]==SellMerch?1:2,Next*3+2);Shops.Add(S+V(0,0,262));++Next;}
    // Street lamps on the island: then there is light enough for garlands between the towers, the gate and the stalls.
    if(Q.Ready[1])
    {
        TArray<V> Posts;
        for(double S:{-1.,1.})for(double X:{790.,1240.})if(Q.Room(X,S*330,24)){const V T=Q.At(X,S*330);Posts.Add(T+V(0,0,336));Q.Add(T,[=](Batch& M){Pole(M,T,340);});}
        TArray<TPair<V,V>> Lines;for(const V& T:Tower){V Best=V::ZeroVector;double Least=1e9;for(const V& X:Posts)if(const double L=V::Dist2D(X,T);L<Least){Least=L;Best=X;}if(Least<900)Lines.Add({T,Best});}
        for(int I=0;I<Posts.Num();++I)for(int J=I+1;J<Posts.Num();++J)if(V::Dist2D(Posts[I],Posts[J])<720)Lines.Add({Posts[I],Posts[J]});
        for(const auto& L:Lines)Q.String(L.Key,L.Value,38);
    }
    // Flags along the edge of the sand, and at the way in.
    {
        TArray<V> Row0;for(int I=0;I<5;++I)for(double S:{-1.,1.})if(Q.Room(120+I*14,S*(620+I*125),26,true))Row0.Add(Q.At(120+I*14,S*(620+I*125)));
        if(Row0.Num())Q.Add(Row0[0],[=](Batch& M){for(int I=0;I<Row0.Num();++I)Feather(M,Row0[I],Turn+(I%2?-6:7),390,Party[(I*2+5)%6],Party[(I*2+1)%6],I%2?TEXT("音乐节"):TEXT("潮汐岛"));});
    }
    // Public toilets on the island: then somebody thought of the sign as well.
    if(Q.Ready[2])for(double S:{1.,-1.})if(Q.Room(1255,S*745,110)){const V L=Q.At(1255,S*700),R=Q.At(1255,S*815);Q.Add(L,[=](Batch& M){Loo(M,L,Turn,0x2f8fd8);Loo(M,R,Turn+2,0x12b5a6);});if(Q.Room(800,S*395,20)){const V T=Q.At(800,S*395);Q.Add(T,[=](Batch& M){LooSign(M,T,Turn+180);LooSign(M,T,Turn);});}auto& A=Q.Visitor(EDuty::Queue,Q.At(1150,S*705),Turn,21,17*60,23*60);A.Group=90;break;}
    // Whoever stays overnight.
    {
        static constexpr double Beds[][2]={{1420,-160},{1560,130},{1440,360},{1640,-330},{1720,420},{1820,20},{1500,-620},{1500,650}};int N=0;for(const auto& B:Beds)if(N<6&&Q.Room(B[0],B[1],115)){const V T=Q.At(B[0],B[1]);const double A=Turn+Q.Dice.FRandRange(-50.f,50.f);const C K=Party[(N*2+1)%6];Q.Add(T,[=](Batch& M){Tent(M,T,A,K,0xfffdf6);});if(N%2==0){auto& X=Q.Visitor(EDuty::Ground,T+FRotator(0,A,0).RotateVector(V(-205,20,0)),A+180,9+N*3,10*60);X.Until=N==0?24*60:17*60+30;}++N;}
    }
    // Blankets on the sand, used all day.
    static constexpr double Mats[][2]={{430,-330},{430,330},{560,-560},{560,560},{300,560}};int N=0;
    for(const auto& B:Mats)if(Q.Room(B[0],B[1],95)){const V T=Q.At(B[0],B[1],1);const double A=Turn+Q.Dice.FRandRange(-24.f,24.f);const C K=Party[(N+3)%6];const int Seed=N;Q.Add(T,[=](Batch& M){Mat(M,T,A,K,0xfffdf6,Seed);},0);for(int I=0;I<2;++I)Q.Visitor(EDuty::Ground,T+FRotator(0,A,0).RotateVector(V(8+I*4,-46+I*62,3)),Turn+180+(I?-14:14),3+N*5+I,10*60,23*60).Group=N;++N;}
    // The crowd, from the front and the middle outwards.
    struct FSeat {P At;double Far;};TArray<FSeat> Seats;for(int R=0;R<4;++R)for(int I=-6;I<=6;++I){const P A(158+R*88+FMath::Sin(I*2.3+R)*16,I*98+(R%2)*46+FMath::Sin(I*3.7+R*2)*14);if(FMath::Abs(A.Y)>620||(A.X>330&&FMath::Abs(A.Y)<210))continue;Seats.Add({A,A.X*1.1+FMath::Abs(A.Y)*.62+Q.Dice.FRandRange(0.f,150.f)});}
    Seats.Sort([](const FSeat& A,const FSeat& B){return A.Far<B.Far;});int Rank=0;for(const auto& S:Seats)if(Q.Room(S.At.X,S.At.Y,12,true)){auto& A=Q.Visitor(EDuty::Fan,Q.At(S.At.X,S.At.Y),Turn+180+Q.Dice.FRandRange(-10.f,10.f),Rank++,17*60+20+Rank*2,21*60+34+Rank%9);A.Group=Rank;}
    for(int I=0;I<3;++I){auto& A=Q.Visitor(EDuty::Tour,Q.At(790,-900+I*140),0,4+I*7,10*60,23*60);A.Way={A.At,Q.At(790+I*20,860-I*160)};A.Group=I;}
    // Light on the stage and on the people in front of it.
    for(double S:{-1.,1.}){Q.Lamp(Deck+FRotator(0,Turn,0).RotateVector(V(-60,S*250,StageUp+300)),0xfff0dc,1.5f,700,0);Q.Lamp(Q.At(250,S*300,210),0xff5b6e,1.1f,860,420,S<0?1:2);}Q.Lamp(Q.At(330,0,240),0xb06bff,.9f,820,430,3);
    for(const V& T:Tower)Q.Lamp(T-V(0,0,60),0xfff0d2,.7f,760,300);
}

// ---------------------------------------------------------------- the seafood and beer festival: long tables under light bulbs

void PlanBeer(FPlot& Q,const FLawn& Green)
{
    if(!Green.Wide)return;
    Q.Frame=Green.Frame();const double X=Green.Deep*250.,Y=Green.Wide*250.,Turn=Green.Yaw();const bool Full=Q.Now.Phase==Open,Small=Green.Wide<2,Deep=Green.Deep>2;
    // Back row: the truck in the middle, the grills beside it, the big glass at the end.
    const double Back=X-120,TruckY=Small?0:Green.Wide<3?210:60;const V Car=Q.At(Back,TruckY);auto Near=[&](const V& O,double A,double B){return O+FRotator(0,Turn,0).RotateVector(V(A,B,0));};
    Q.Room(Back,TruckY,185);Q.Add(Car,[=,Kegs=Q.Ready[1]](Batch& M){BeerTruck(M,Car,Turn,Kegs);});
    if(!Full)
    {
        const V Pile=Q.At(-X*.2,Y*.3);Q.Room(-X*.2,Y*.3,130);Q.Add(Pile,[=](Batch& M){Folded(M,Pile,Turn+12,9);});Crew(Q,-X*.45,-Y*.55,Q.At(X*.1,-Y*.1),Turn+90,Q.Now.Phase==SetUp);
        TArray<V> Posts;for(double A:{-1.,1.})for(double B:{-1.,1.})Posts.Add(Q.At(A*(X-110)-60,B*(Y-70)));Q.Add(Posts[0],[=](Batch& M){for(const V& T:Posts)Pole(M,T,340);});
        const V T0=Q.At(X*.12,-Y*.25);Q.Add(T0,[=](Batch& M){LongTable(M,T0,Turn,1,0);LongTable(M,T0+FRotator(0,Turn,0).RotateVector(V(-230,40,0)),Turn+4,2,0);});
        if(Q.Now.Phase==Over){Sweepers(Q,-X*.3,0,Y*1.5,3);const V S=Q.At(X*.35,Y*.62);Q.Add(S,[=](Batch& M){Bags(M,S,6,5);});}
        return;
    }
    for(int I=0;I<2;++I){auto& A=Q.Someone(EDuty::Till,Car,Turn,V(-24,I?-86:16,34),180);A.Kind=int(Kitchen);A.Group=I;A.From=10*60;A.Until=23*60;}Q.Lamp(Near(Car,-150,-30)+V(0,0,190),0xffd9a0,1.f,560,280);
    if(Q.Ready[0]&&!Small){const double B=TruckY-(Green.Wide<3?395:400);if(Q.Room(Back-20,B,138))Q.Trade(Q.At(Back-20,B),Turn,SellSkewers,4,3);if(Green.Wide>2&&Q.Room(Back-20,B-320,130))Q.Trade(Q.At(Back-20,B-320),Turn,SellSquid,2,6);}
    for(int I=0;I<3;++I)Q.Visitor(EDuty::Queue,Q.At(Back-190-I*64,TruckY-26+Q.Dice.FRandRange(-8.f,8.f)),Turn,2+I*4,10*60+30,22*60).Group=50;
    // Beer in the shops of the island: then there is a brewery behind it, with a glass one can see from the street. Everybody takes a picture.
    if(Q.Ready[1])for(double B:{TruckY+385,Y-150.,-Y+150.})if(Q.Room(Back-10,B,125))
    {
        const V S=Q.At(Back-10,B);Q.Add(S,[=](Batch& M){HighMug(M,S,Turn,1.12);});Q.Lamp(Near(S,-190,0)+V(0,0,150),0xffc861,1.f,620,300);
        for(int I=0;I<2;++I){auto& A=Q.Visitor(I?EDuty::Pose:EDuty::Watch,Near(S,I?-165:-330,I?10:-20),I?Turn+180:Turn,9+I,11*60,22*60);A.At.Z=Clay::Roads::Relief(0).At(P(A.At.X,A.At.Y)/Unit);A.Group=60;}break;
    }
    // Long tables in rows with a wide aisle from the gate to the truck. The larger the town, the more of them.
    const double Front=Small?-X+110:-X+180,First=Back-(Deep?545:Small?260:400);TArray<double> Columns=Green.Wide>2?TArray<double>{-190,190,-530,530}:Small?TArray<double>{0}:TArray<double>{-160,160};
    TArray<TPair<V,double>> Boards;const int Want=FMath::Clamp(4+Q.G.S.Lands[0].Places.Num()/24,4,10);
    for(double A=First;A>=Front;A-=238)for(double B:Columns)if(Boards.Num()<Want&&FMath::Abs(B)<Y-120&&Q.Room(A,B-70,60)&&Q.Room(A,B+72,58))Boards.Add({Q.At(A,B),Turn+Q.Dice.FRandRange(-3.f,3.f)});
    for(int I=0;I<Boards.Num();++I)
    {
        const V T=Boards[I].Key;const double A=Boards[I].Value;const int Laid=Q.Ready[0]?2:Q.Ready[1]?1:I%2;Q.Add(T,[=](Batch& M){LongTable(M,T,A,I,Laid);});if(I%2==0)Q.Lamp(T+V(0,0,200),0xffc987,.9f,560,0);Q.Pool(T,270,0xffc987,.62);
        // Four friends at each table first, whoever comes later fills the gaps.
        TArray<int> Order={0,1,2,3,4,5,6,7};for(int S=7;S>0;--S)Order.Swap(S,Q.Dice.RandRange(0,S));
        for(int S=0;S<8;++S){const double Side0=Order[S]%2?1:-1;auto& Who=Q.Visitor(EDuty::Bench,T+FRotator(0,A,0).RotateVector(V(Side0*64,-90+(Order[S]/2)*60,0)),A+(Side0>0?180:0),S<4?1+I*4+S+I/2:44+I*4+S,11*60+I*14+S*6,22*60+30-I*9);Who.High=45;Who.Group=I;}
    }
    if(Deep)for(double B:{-130.,250.,-470.})if(Q.Room(Back-330,B,58)){const V T=Q.At(Back-330,B);const int Seed=int(B)+500;Q.Add(T,[=](Batch& M){BarrelTable(M,T,Seed);});for(int I=0;I<3;++I){const double A=I*2.1+B;Q.Visitor(EDuty::Toast,Near(T,FMath::Cos(A)*74,FMath::Sin(A)*74),Turn+FMath::RadiansToDegrees(A)+180,12+I+int(B>0)*9,12*60,22*60+20).Group=70+Seed%7;}}
    // Bulbs over all of it.
    {
        TArray<V> Left,Right;const double X0=Front-90,X1=Back-190;const int N=X1-X0>620?3:2;for(int I=0;I<N;++I)for(double S:{-1.,1.}){const double A=FMath::Lerp(X0,X1,double(I)/(N-1)),B=S*(Y-46);Q.Room(A,B,14,true);const V T=Q.At(A,B);Q.Add(T,[=](Batch& M){Pole(M,T,356);});(S<0?Left:Right).Add(T+V(0,0,352));}
        for(int I=0;I<N;++I){Q.String(Left[I],Right[I],Y*.11,50);if(I){Q.String(Left[I-1],Right[I],Y*.11,50);const V A=Left[I-1],B=Left[I],C0=Right[I-1],D=Right[I];Q.Add((A+B)*.5,[=](Batch& M){Pennants(M,A,B,40,int(V::Dist(A,B)/42),I);},0,false);Q.Add((C0+D)*.5,[=](Batch& M){Pennants(M,C0,D,40,int(V::Dist(C0,D)/42),I+3);},0,false);}}
    }
    // The way in, towards the street.
    if(Q.Room(-X+45,-200,24)&&Q.Room(-X+45,200,24)){const V S=Q.At(-X+45,0);Q.Add(S,[=](Batch& M){Gate(M,S,Turn,Small?300:420,310,TEXT("海鲜节"),0xf4a51f,0xfffdf6);});Q.Lamp(Q.At(-X-40,0,230),0xffdf9f,1.f,680,320);}
    {TArray<V> Row0;for(double S:{-1.,1.})for(int I=0;I<2;++I)if(330+I*150<Y&&Q.Room(-X+30,S*(330+I*150),22,true))Row0.Add(Q.At(-X+30,S*(330+I*150)));if(Row0.Num())Q.Add(Row0[0],[=](Batch& M){for(int I=0;I<Row0.Num();++I)Feather(M,Row0[I],Turn+(I%2?-7:5),330,I%2?0xfff6e2:0xf4a51f,I%2?0xf4a51f:0xe8443a);});}
    if(!Small){auto& A=Q.Someone(EDuty::Waiter,Q.At(Back-170,TruckY+120),0);A.Way={A.At,Q.At(First+120,0),Q.At(Front+60,0)};A.Kind=int(Barbecue);A.From=11*60;A.Until=22*60+30;}
    // A recycling yard on the island: bins stand ready. Without one the rubbish piles up beside the tables.
    if(Q.Ready[2]){for(double S:{-1.,1.})if(Q.Room(First-120,S*(Y+20),30,true)){const V T=Q.At(First-120,S*(Y+20));Q.Add(T,[=](Batch& M){Clay::Kit::SortBins(M,T,Turn+S*90,3);});}}
    else {const V T=Q.At(X*.05,Y-60),T1=Q.At(-X*.5,-Y+70);Q.Add(T,[=](Batch& M){Bags(M,T,5,2);});Q.Add(T1,[=](Batch& M){Bags(M,T1,4,6);});}
}
}
