#include "IslandBuildProps.h"
#include "IslandFlora.h"
#include "IslandCoach.h"
#include "IslandTraffic.h"

// Chunky toy vehicles, about 200 long, so a car fits next to a house on one lot. The bodies come from IslandCoach.cpp.
namespace Tide::Clay::Kit
{
static void Hatch(Batch& M,C K,bool Rack)
{
    // Bonnet with its own shut line, two doors a side, a tailgate.
    FCoach B;B.Axles={-63,60};B.Side=K;B.Skirt=Shade(K,.95);B.Lid=Shade(K,1.04);B.Droop=6;B.Bonnet=-52;
    B.Body(M);B.Wheels(M,18.5,13.5);const FSkin Shell(M,ESurf::Plastic);
    FCabin Up;Up.Paint=Shade(K,1.01);Up.Roof=Shade(K,1.05);Up.Draw(M,{.47});
    // Bonnet: a panel with the gap around it, two pressed lines, washer jets, the black apron the wipers rest on.
    Seam(M,{B.Above(-55,-33,.3),B.Above(-80,-32,.3),B.Above(-96,-28,.3),B.Above(-99,-22,.3),B.Above(-99,22,.3),B.Above(-96,28,.3),B.Above(-80,32,.3),B.Above(-55,33,.3)},V(-.12,0,1),1.2,Shade(K,.45));
    for(double E:{-1.,1.}){Seam(M,{B.Above(-57,E*15,.3),B.Above(-76,E*17,.3),B.Above(-93,E*14,.3)},V(-.12,0,1),1.5,Shade(K,1.16));Soft(M,B.Above(-59,E*13,.6),{2.6,2,1.4},Rubber0,FRotator::ZeroRotator,.4);}
    Soft(M,B.Above(-52,0,1),{7,66,3},Rubber0,FRotator(-10,0,0),1);for(double E:{0.,1.}){const V A=B.Above(-52,-20+E*30,2.6),D=Up.Fore(-.80+E*.80,.60,1.6),Mid=FMath::Lerp(A,D,.35)+V(-1.2,0,1);Rod(M,A,Mid,1.1,Rubber0,5);Rod(M,Mid,D,.8,Rubber0,4);Seam(M,{Up.Fore(-.86+E*.86,.12,1.5),Up.Fore(-.74+E*.80,.80,1.5)},V(-1,0,.8),1.2,Rubber0);}
    // Flanks.
    for(double E:{-1.,1.})
    {
        B.Cut(M,E,{{-37,17},{-39,42},{-35,51.5}});B.Cut(M,E,{{16,17},{16.5,51.5}});B.Cut(M,E,{{34,40.5},{44,45},{51,51.5}});B.Cut(M,E,{{-37,17.4},{34,17.4}},1);B.Handle(M,E,8,47,Shade(K,.8));B.Handle(M,E,43,48.6,Shade(K,.8));
        B.Panel(M,E,-34,13,22.5,27,2,1.2,Rubber0);B.Panel(M,E,19,33,22.5,27,2,1.2,Rubber0);                       // rubbing strips
        {const FSkin Shine(M,ESurf::Glow);B.Panel(M,E,-93.5,-88,38,41,1,.8,Amber);}
        if(E<0){B.Cut(M,E,{{70,46.4},{78,46.4},{79,47.4},{79,51},{78,52},{70,52},{69,51},{69,47.4},{70,46.4}},.9);}   // fuel flap
        WingMirror(M,Up.Flank(.115,.12,E),E,K);
    }
    // Face: lamps on the corners, grille, badge, bumper with an air intake.
    for(double E:{-1.,1.}){HeadLamp(M,B.Ahead(E*31.5,40.5),V(-1,E*.42,.16),15,9.6);const FSkin Shine(M,ESurf::Glow);Soft(M,V(-104.6,E*31,21.4),{3,9,4},Amber,FRotator(0,E*-14,0),1.4);}
    Grille(M,B.Ahead(0,40),V(-1,0,.12),40,8,2);Lathe(M,B.Ahead(0,41,1.6)-V(0,0,3),{{3.2,0,Chrome},{3.6,1,Chrome},{3.6,5,Chrome},{0,6,Chrome}},8,V(.5,1,1));
    Stack(M,{{B.X0-3.6,B.X0+13,-42,42,11,10,Shade(Rubber0,.9)},{B.X0-4.2,B.X0+13,-42.6,42.6,11,12,Rubber0},{B.X0-4.2,B.X0+13,-42.6,42.6,11,25,Rubber0},{B.X0-2.6,B.X0+13,-41,41,10,27.6,Shade(Rubber0,1.15)}});
    Stack(M,{{B.X0-2,B.X0+10,-40.5,40.5,10,27,Shade(K,.9)},{B.X0-3.4,B.X0+10,-42,42,11,28.4,K},{B.X0-3.4,B.X0+10,-42,42,11,32.6,K},{B.X0-1.6,B.X0+10,-40,40,10,34.6,Shade(K,1.05)}});
    Plaque(M,V(B.X0-4.2,-20,13.6),V(B.X0-4.2,20,13.6),V(B.X0-4.2,18,17.6),V(B.X0-4.2,-18,17.6),1.6,0,-.4,.5,.3,0x0f1417,nullptr,V(-1,0,0));NumberPlate(M,V(B.X0-4,0,22.4),V(-1,0,0));
    // Back: tailgate, lamps that wrap around, plate in its recess, exhaust.
    for(double E:{-1.,1.})TailLamp(M,B.Behind(E*34.5,43),V(1,E*.34,.08),10,17);
    Seam(M,{B.Behind(-27.5,51,.4),B.Behind(-28,33,.4),B.Behind(-24,29.6,.4),B.Behind(24,29.6,.4),B.Behind(28,33,.4),B.Behind(27.5,51,.4)},V(1,0,0),1.2,Shadow0);
    Plaque(M,B.Behind(-17,34),B.Behind(17,34),B.Behind(15,45),B.Behind(-15,45),2.4,0,-.5,.5,.4,Shade(K,.86),nullptr,V(1,0,0));NumberPlate(M,B.Behind(0,38.4,.8),V(1,0,0));Soft(M,B.Behind(0,46.4,1),{2.4,22,2.4},Chrome,FRotator::ZeroRotator,.8);
    Stack(M,{{B.X1-12,B.X1+3.4,-42,42,9,10,Shade(Rubber0,.9)},{B.X1-12,B.X1+4,-42.6,42.6,9,12,Rubber0},{B.X1-12,B.X1+4,-42.6,42.6,9,24,Rubber0},{B.X1-12,B.X1+2.4,-41,41,8,26.4,Shade(Rubber0,1.15)}});
    {const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.})Soft(M,V(B.X1+3.8,E*30,20),{2,9,3},LampRed,FRotator::ZeroRotator,.7);Soft(M,V(Up.B1+3,0,Up.Z1+1.4),{1.6,18,1.8},LampRed,FRotator::ZeroRotator,.5);}
    {const FSkin Steel0(M,ESurf::Metal);Pipe(M,{V(82,-25,13.4),V(B.X1+5.4,-25,12.6)},2.4,Chrome,8);const FSpot Hole(M,V(B.X1+5.5,-25,12.6),FRotator(-90,0,0));Lathe(M,V::ZeroVector,{{2,0,Shadow0},{0,.1,Shadow0}},8);}
    Soft(M,V(Up.B1+2,0,Up.Z1+5),{9,56,2.2},Up.Roof,FRotator(8,0,0),1);   // spoiler lip
    // Roof: rails, aerial, sometimes the bars of a carrier.
    for(double E:{-1.,1.}){const double Y0=E*(Up.W1-5.5),Z0=Up.Z1+6;Pipe(M,{V(Up.F1+10,Y0,Z0-1),V(Up.F1+15,Y0,Z0+3.4),V(Up.B1-15,Y0,Z0+3.4),V(Up.B1-9,Y0,Z0-1)},1.25,Rack?C(Rubber0):C(Chrome),6);Soft(M,V((Up.F1+Up.B1)*.5,Y0,Z0+1),{4,2,4},Rubber0,FRotator::ZeroRotator,.6);}
    if(Rack)for(double X:{4.,44.})Soft(M,V(X,0,Up.Z1+11),{4,Up.W1*2-6,2},Rubber0,FRotator::ZeroRotator,.8);
    Stack(M,{{54,66,-1.6,1.6,1.5,Up.Z1+6,Rubber0},{57,65,-1.2,1.2,1.1,Up.Z1+9,Rubber0},{61,64.6,-.6,.6,.5,Up.Z1+12.4,Rubber0}});
}
static void Buggy(Batch& M,C K)
{
    // Beach buggy: no roof, roll bar, cream seats, a board on the bar.
    FCoach B;B.Axles={-63,60};B.Top=51;B.Waist=41;B.Side=K;B.Skirt=Shade(K,.94);B.Lid=Shade(K,1.04);B.Droop=5;B.Bonnet=-46;B.Hub=19;B.Arch=24;constexpr C Cream=0xf4ead6;
    B.Body(M);B.Wheels(M,20,15,White);const FSkin Shell(M,ESurf::Plastic);
    // Tub with a padded rim.
    Stack(M,{{-40,76,-36,36,12,51,Rubber0},{-40,76,-36,36,12,54.6,Rubber0},{-37.6,73.6,-33.6,33.6,10,55.4,Shade(Rubber0,1.2)}});Plaque(M,V(-36,-32,55.4),V(72,-32,55.4),V(72,32,55.4),V(-36,32,55.4),9,0,0,.3,.2,0x20272d,nullptr,V::UpVector);
    for(double E:{-17.5,17.5})
    {
        Stack(M,{{-20,14,E-13,E+13,6,55,Shade(Cream,.9)},{-21,15,E-14,E+14,7,58,Cream},{-21,15,E-14,E+14,7,62,Cream},{-17,11,E-10.5,E+10.5,5,64.4,Shade(Cream,1.03)}});
        {const FSpot Lean(M,V(15,E,57),FRotator(-12,0,0));Stack(M,{{-4,5,-13,13,4,0,Shade(Cream,.92)},{-5,6,-14,14,5,3,Cream},{-5,6,-14,14,5,24,Cream},{-3,4.6,-11,11,4,29,Cream},{-3,4,-7,7,3,30,Rubber0},{-3,4,-7,7,3,32,Cream},{-4,5,-8,8,4,34,Cream},{-3,4,-7,7,3,41,Cream}});Seam(M,{V(-5.4,-9,5),V(-5.4,-9,25)},-V::ForwardVector,.9,Shade(Cream,.72));Seam(M,{V(-5.4,9,5),V(-5.4,9,25)},-V::ForwardVector,.9,Shade(Cream,.72));}
        Seam(M,{V(-16,E-5,64.8),V(10,E-5,64.8)},V::UpVector,.9,Shade(Cream,.72));Seam(M,{V(-16,E+5,64.8),V(10,E+5,64.8)},V::UpVector,.9,Shade(Cream,.72));
    }
    Stack(M,{{-44,-34,-34,34,3,51,Rubber0},{-45,-33,-34,34,4,58,Rubber0},{-42,-35,-33,33,3,61,Shade(Rubber0,1.2)}});for(double E:{-1.,1.}){const FSpot Dial(M,V(-34.4,17.5+E*4.6,56.4),FRotator(-78,0,0));Lathe(M,V::ZeroVector,{{4,0,Chrome},{4,1.2,Chrome},{3.3,1.2,White},{0,1,White}},10);}
    {const FSpot Col(M,V(-31,17.5,62),FRotator(-52,0,0));Rod(M,V(0,0,-8),V::ZeroVector,1.4,Rubber0,6);Lathe(M,V::ZeroVector,{{10,-1.1,Rubber0},{11.2,0,Rubber0},{10,1.1,Rubber0},{8.8,0,Rubber0},{10,-1.1,Rubber0}},16);for(int I=0;I<3;++I)Rod(M,V::ZeroVector,Rad(I*2.094+.5,9.6),1,Chrome,4);Lathe(M,V::ZeroVector,{{2.8,-1,K},{2.8,1.4,K},{0,2,K}},8);}
    // Windscreen in its frame, roll bar with braces, board.
    {const V A(-46,-37,55),D(-36,-34,80);Windscreen(M,A,V(A.X,-A.Y,A.Z),V(D.X,-D.Y,D.Z),D,V(-1,0,.4),2,true,5);Pipe(M,{A,D,V(D.X,-D.Y,D.Z),V(A.X,-A.Y,A.Z)},1.9,White,7);const V S0(-43.6,-35,56),S1(-34.2,-32,79);const FSkin Clear(M,ESurf::Glass);const V Shine(.5,0,.86);Plaque(M,S0,V(S0.X,-S0.Y,S0.Z),V(S1.X,-S1.Y,S1.Z),S1,4,1,0,.2,.1,Smoked,&Shine,V(1,0,0));}
    Pipe(M,{V(34,-38,52),V(36,-37,84),V(38,-32,94),V(38,32,94),V(36,37,84),V(34,38,52)},3.2,White,8);for(double E:{-1.,1.}){Rod(M,V(37,E*30,92),V(72,E*32,54),2.3,White,6);Lathe(M,V(34,E*38,51),{{5.4,0,Steel},{5.4,1.6,Steel},{3.4,2,Steel}},8);Lathe(M,V(72,E*32,53),{{4.4,0,Steel},{4.4,1.6,Steel},{2.4,2,Steel}},8);}Rod(M,V(37,-30,90),V(37,30,66),1.8,White,5);
    SurfBoard(M,V(-60,-14,82),152,FRotator(-79,0,0),Coral,White);for(double X:{-35.,38.})Pipe(M,{V(X,-33,82+(X+35)*.19),V(X,-24,88.6+(X+35)*.19),V(X,-4,88.6+(X+35)*.19),V(X,5,82+(X+35)*.19)},.8,Rubber0,5);
    for(double E:{-1.,1.}){B.Cut(M,E,{{-33,18},{-34,41},{-30,46}});B.Cut(M,E,{{32,43.8},{34,46}});B.Cut(M,E,{{14,18},{14,46}});B.Cut(M,E,{{-33,18.2},{32,18.2}},1);B.Handle(M,E,6,44.5);HeadLamp(M,B.Ahead(E*29,38),V(-1,E*.3,.1),15,15);TailLamp(M,B.Behind(E*33,39),V(1,E*.3,0),8,13);WingMirror(M,V(-44,E*36,60),E,White,.9);
        Pipe(M,{V(-106,E*18,20),V(-110,E*18,32),V(-108,E*18,44)},1.9,White,6);}
    Grille(M,B.Ahead(0,37),V(-1,0,.1),30,9,3);Rod(M,V(-109,-32,24),V(-109,32,24),3,White,8);Rod(M,V(-109,-24,36),V(-109,24,36),2.2,White,8);NumberPlate(M,V(-112.4,0,24),V(-1,0,0),20);
    {const FSpot Spare(M,V(B.X1+6,0,40),FRotator(0,90,0));Wheel(M,V(0,0,0),15,9,White);}Rod(M,V(104,-34,20),V(104,34,20),3,White,8);NumberPlate(M,V(107,24,20),V(1,0,0),18);
}
// A car park needs the same five cars again and again: each livery is modelled once, after that it is only copied into place.
static void Stock(Batch& M,uint64 Key,TFunctionRef<void(Batch&)> Draw)
{
    if(M.Deform||!IsInGameThread()){Draw(M);return;}static TMap<uint64,Batch> Yard;if(Yard.Num()>48&&!Yard.Contains(Key))Yard.Empty();
    auto& Model=Yard.FindOrAdd(Key^uint64(M.Detail)<<62);if(!Model.Pos.Num()){const TGuardValue<FNotes*> Quiet(Notes,nullptr);Model.Detail=M.Detail;Draw(Model);}
    M.Append(Model,FTransform::Identity);
}
static uint64 Livery(int Kind,C A,C B=0,int Icon=0){return (uint64(A&0xffffff)<<32|uint64(B&0xffffff)<<8|uint64(Icon&255))^uint64(Kind)<<57;}
void Car(Batch& M,V At,double Yaw,C K,int Type)
{
    const FSpot Spot(M,At,Yaw);Stock(M,Livery(1+Type,K),[&](Batch& B){if(Type==1)Buggy(B,K);else Hatch(B,K,K%3==0);});
}
static void VanBody(Batch& M,C K,C Stripe,int Icon,bool Camper)
{
    // One box with a short nose: raked screen, a sliding door on its rail, two doors at the back.
    FCoach B;B.X0=-108;B.X1=106;B.Half=48.6;B.Sill=17;B.Waist=50;B.Top=Camper?121:115;B.Nose=26;B.Tail=9;B.Corner=9;B.Lean=4;B.Edge=9;B.Crown=2.4;B.Rake=21;B.Back=3;B.Hub=19.5;B.Arch=24.5;B.Axles={-67,64};B.Side=K;B.Skirt=Shade(K,.95);B.Lid=Shade(K,1.03);
    B.Body(M);B.Wheels(M,20,14.5,Steel);const double Roof=B.Top+B.Crown;B.Stripe(M,45,55,Stripe);const FSkin Shell(M,ESurf::Plastic);
    // Screen with its wipers over a black panel.
    Plaque(M,B.Ahead(-37,57,.2),B.Ahead(37,57,.2),B.Ahead(34,65,.2),B.Ahead(-34,65,.2),2,0,-.4,.5,.4,Rubber0,nullptr,V(-1,0,.3));Windscreen(M,B.Ahead(-37.5,64,.2),B.Ahead(37.5,64,.2),B.Ahead(34.5,B.Top-9,.2),B.Ahead(-34.5,B.Top-9,.2),V(-1,0,.3),2,true,6);
    for(double E:{0.,1.}){const V A=B.Ahead(-24+E*30,60,1.6),D=B.Ahead(-10+E*30,86,1.8);Rod(M,A,FMath::Lerp(A,D,.6),1.1,Rubber0,5);Seam(M,{B.Ahead(-22+E*30,66,1.8),B.Ahead(-6+E*30,92,1.8)},V(-1,0,.4),1.3,Rubber0);}
    for(double E:{-1.,1.})
    {
        // Cab door.
        B.Glass(M,E,-84,-43,64,96,13,0);B.Cut(M,E,{{-41,18},{-41,100}});B.Cut(M,E,{{-41,100},{-72,100},{-87,62},{-86,48}});B.Handle(M,E,-48,58);WingMirror(M,B.On(-86,64,E),E,Rubber0,1.2);
        {const FSkin Shine(M,ESurf::Glow);B.Panel(M,E,-99,-93,40,43.4,1,.8,Amber);for(double X:{0.,40.,96.})B.Panel(M,E,X-2.4,X+2.4,20,22.6,.8,.8,Amber);}
        if(Camper){B.Glass(M,E,-28,20,66,98);B.Glass(M,E,32,84,66,98);for(double X:{-4.,58.}){const FSkin Cloth0(M,ESurf::Cloth);for(double Q:{-1.,1.})B.Panel(M,E,X+Q*17-5,X+Q*17+5,68,96,1,1.4,0xf6e6c8);}}
        else
        {
            // Load bay: a pressed field, the sliding door, its rail, trims.
            B.Panel(M,E,-30,30,62,102,5,.9,Shade(K,1.02));B.Panel(M,E,40,96,62,102,5,.9,Shade(K,1.02));B.Cut(M,E,{{-35,18},{-35,106},{34,106},{34,46}});if(E<0){Rod(M,B.On(34,58.6,E,.6),B.On(97,58.6,E,.6),1.2,Steel,5);B.Handle(M,E,-26,58);}else B.Handle(M,E,26,58);
        }
        B.Cut(M,E,{{-40,24},{37,24}},1);HeadLamp(M,B.Ahead(E*34,36),V(-1,E*.42,.06),15,11);const FSkin Shine(M,ESurf::Glow);Soft(M,V(-108.4,E*33,22.6),{3,9,4},Amber,FRotator(0,E*-14,0),1.4);
    }
    if(Icon)for(int D:{Left,Right})SignIcon(M,SideOf(V(-106,-B.Half+2.2,18),V(106,B.Half-2.2,116),D),D==Left?(Camper?104:174):(Camper?108:38),64,1.4,Camper?22:34,Icon,Stripe==White?Shade(K,.62):Stripe);
    Grille(M,B.Ahead(0,35.4),V(-1,0,.05),42,9.6,2);Lathe(M,B.Ahead(0,45.6,1)-V(0,0,3.4),{{3.4,0,Chrome},{3.8,1,Chrome},{3.8,5.6,Chrome},{0,6.6,Chrome}},8,V(.5,1,1));
    Stack(M,{{B.X0-3.8,B.X0+14,-44,44,11,11,Shade(Rubber0,.9)},{B.X0-4.6,B.X0+14,-45,45,11,13,Rubber0},{B.X0-4.6,B.X0+14,-45,45,11,25.6,Rubber0},{B.X0-3,B.X0+14,-43.4,43.4,10,28,Shade(Rubber0,1.15)}});NumberPlate(M,V(B.X0-4.4,0,19.6),V(-1,0,0));
    // Back doors: the gap between them, windows, hinges, a long handle, lamps up the corners, a step.
    Seam(M,{B.Behind(0,29,.4),B.Behind(0,48.9,.4),B.Behind(0,51.1,.4),B.Behind(0,107,.4)},V(1,0,0),1.4,Shadow0);for(double E:{-1.,1.})
    {
        Windscreen(M,B.Behind(E*5,66,.2),B.Behind(E*33,66,.2),B.Behind(E*32,97,.2),B.Behind(E*5,97,.2),V(1,0,.1),1,false,4);Seam(M,{B.Behind(E*37.4,29,.4),B.Behind(E*37.4,48.9,.4),B.Behind(E*37.4,51.1,.4),B.Behind(E*36,107,.4)},V(1,0,0),1.2,Shadow0);for(double Z:{34.,60.,101.})Soft(M,B.Behind(E*37,Z,1),{2.6,5,4},Shade(K,.8),FRotator::ZeroRotator,.8);
        TailLamp(M,B.Behind(E*40.6,40),V(1,E*.62,0),8,22);
    }
    Soft(M,B.Behind(-5,56,1.4),{2.4,2.2,15},Rubber0,FRotator::ZeroRotator,.7);NumberPlate(M,B.Behind(20,38,.6),V(1,0,0),22);
    Stack(M,{{B.X1-10,B.X1+5,-44,44,5,11,Shade(Rubber0,.9)},{B.X1-10,B.X1+6,-45,45,6,13,Rubber0},{B.X1-10,B.X1+6,-45,45,6,24,Rubber0},{B.X1-10,B.X1+4,-43,43,5,26,Shade(Rubber0,1.2)}});for(double E:{-1.,1.}){const FSkin Shine(M,ESurf::Glow);Soft(M,V(B.X1+6,E*34,19),{2,9,3},LampRed,FRotator::ZeroRotator,.7);}MudFlap(M,V(92,-40,19),11,13);MudFlap(M,V(92,40,19),11,13);
    if(Camper)
    {
        // Pop-up top with its bellows, awning in its case, two boards.
        {const FSkin Cloth0(M,ESurf::Cloth);Stack(M,{{-42,86,-34,34,10,Roof-3,0xe9dcc0},{-41,85,-33,33,9,Roof+4,Shade(0xe9dcc0,.85)},{-42,86,-34,34,10,Roof+8,0xe9dcc0}});}Stack(M,{{-45,89,-37,37,12,Roof+7,Shade(White,.8)},{-46,90,-38,38,13,Roof+9,White},{-46,90,-38,38,13,Roof+12,White},{-42,86,-34,34,11,Roof+14.6,White}});
        Rod(M,V(-30,-B.Half+1,B.Top-3),V(88,-B.Half+1,B.Top-3),3.8,0xf7f8f6,8);SurfBoard(M,V(-54,-14,Roof+19),146,FRotator(-90,0,0),Coral,Yellow);SurfBoard(M,V(-44,14,Roof+19),130,FRotator(-90,0,0),Teal,White);for(double X:{-20.,54.}){Soft(M,V(X,0,Roof+16),{4,66,3},Rubber0,FRotator::ZeroRotator,1);}
    }
    else {for(double Y0:{-24.,0.,24.})Plaque(M,B.Above(-40,Y0-7),B.Above(96,Y0-7),B.Above(96,Y0+7),B.Above(-40,Y0+7),4,0,-1,.9,.8,Shade(K,1.06),nullptr,V::UpVector);for(double X:{-58.}){Lathe(M,B.Above(X,0),{{6,-1,Rubber0},{6,1.4,Rubber0},{4,2.4,Rubber0},{0,2.8,Rubber0}},10);}}
}

// ---------------------------------------------------------------- lorries

static FCoach LorryCab(C Cab,double Tall,double X0=-118,double X1=-52,double Axle=-85)
{
    FCoach B;B.X0=X0;B.X1=X1;B.Half=48;B.Sill=21;B.Waist=52;B.Top=Tall;B.Nose=16;B.Tail=5;B.Corner=9;B.Lean=3;B.Edge=8;B.Rake=9;B.Hub=21;B.Arch=26;B.Axles={Axle};B.Side=Cab;B.Skirt=Shade(Cab,.95);B.Lid=Shade(Cab,1.04);return B;
}
static void CabFace(Batch& M,const FCoach& B,C Cab,bool Visor)
{
    const FSkin Shell(M,ESurf::Plastic);const double Z0=60,Z1=B.Top-8;
    Windscreen(M,B.Ahead(-37,Z0,.2),B.Ahead(37,Z0,.2),B.Ahead(35,Z1,.2),B.Ahead(-35,Z1,.2),V(-1,0,.2),2,true,5);for(double E:{0.,1.})Seam(M,{B.Ahead(-24+E*30,Z0+2,1.8),B.Ahead(-8+E*30,Z0+20,1.8)},V(-1,0,.2),1.3,Rubber0);
    for(double E:{-1.,1.})
    {
        const double A=B.X0+17,D=B.X1-9;B.Glass(M,E,A,D,Z0+2,Z1-2,6,0);B.Cut(M,E,{{D+4,50},{D+4,Z1+3},{A+3,Z1+3},{A-4,58},{A-4,50}});B.Handle(M,E,D-4,55);
        // Mirror on its bracket, a grab rail, steps under the door.
        Pipe(M,{B.On(A-3,Z1-3,E),B.On(A-9,Z1-2,E,9),B.On(A-9,Z0+4,E,9),B.On(A-4,Z0+1,E)},.9,Rubber0,5);Soft(M,B.On(A-9,(Z0+Z1)*.5,E,9.6),{3,8,19},Rubber0,FRotator(0,E*12,0),1.6);
        Rod(M,B.On(D+7,58,E,1.6),B.On(D+7,Z1-6,E,1.6),.9,Chrome,5);HeadLamp(M,B.Ahead(E*34,34),V(-1,E*.3,0),16,10);{const FSkin Shine(M,ESurf::Glow);Soft(M,B.Ahead(E*41,34),{3,4,8},Amber,FRotator(0,E*-40,0),1);}
    }
    Plaque(M,B.Ahead(-25,47,.2),B.Ahead(25,47,.2),B.Ahead(25,55,.2),B.Ahead(-25,55,.2),2,0,-.4,.8,.6,Shade(Cab,.82),nullptr,V(-1,0,0));Grille(M,B.Ahead(0,37),V(-1,0,0),44,13,3);
    Stack(M,{{B.X0-5,B.X0+13,-46,46,8,13,Shade(Rubber0,.9)},{B.X0-6,B.X0+13,-47,47,9,15,Rubber0},{B.X0-6,B.X0+13,-47,47,9,25,Rubber0},{B.X0-4,B.X0+13,-45,45,8,27.4,Shade(Rubber0,1.15)}});NumberPlate(M,V(B.X0-5.8,0,20),V(-1,0,0));for(double E:{-1.,1.})Soft(M,V(B.X0-5.6,E*30,20),{2,12,5},0xfff2c8,FRotator::ZeroRotator,1.4);
    if(Visor)Soft(M,B.Ahead(0,Z1+4,5),{11,76,3},Shade(Cab,.7),FRotator(-14,0,0),1.2);{const FSkin Shine(M,ESurf::Glow);for(double Y0:{-30.,30.})Soft(M,B.Above(B.X0+20,Y0,1.6),{4,7,3},Amber,FRotator::ZeroRotator,1.2);}
}
// Frame, tank, battery box, guards and the double wheels at the back.
static void Chassis(Batch& M,double X0,double X1,std::initializer_list<double> Axles0,double Half,bool Covered=true)
{
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V((X0+X1)*.5,E*15,30),{X1-X0,7,11},Rubber0,FRotator::ZeroRotator,1.4);double First=1.e9,Last=-1.e9;
    for(double A:Axles0)
    {
        First=FMath::Min(First,A);Last=FMath::Max(Last,A);Rod(M,V(A,-Half+10,21),V(A,Half-10,21),4,Steel,8);
        for(double E:{-1.,1.}){Wheel(M,V(A,E*(Half-8),21),21,15,Steel);{const TGuardValue<int> Hidden(M.Detail,0);Wheel(M,V(A,E*(Half-25),21),20.6,12,Steel);}TArray<V,TInlineAllocator<10>> Guard;for(int I=0;I<=6;++I){const double T=PI*(.08+.84*I/6.);Guard.Add(V(A-FMath::Cos(T)*24.5,E*(Half-14),20+FMath::Sin(T)*24));}if(Covered){for(int I=0;I<6;++I)Soft(M,(Guard[I]+Guard[I+1])*.5,{(Guard[I+1]-Guard[I]).Size()+1.6,27,2.2},Rubber0,(Guard[I+1]-Guard[I]).Rotation(),.6);}}
    }
    for(double E:{-1.,1.})MudFlap(M,V(Last+26,E*(Half-14),32),26,20);
    const double Room0=First-28-(X0+6);if(Room0>44)
    {
        {const FSkin Steel0(M,ESurf::Metal);const V A(X0+10,-Half+13,28),B(X0+10+Room0*.7,-Half+13,28);Rod(M,A,B,10.4,Alu,14);for(double T:{0.,1.}){const V Q=FMath::Lerp(A,B,T);const FSpot End0(M,Q,FRotator(T>0?-90:90,0,0));Lathe(M,V::ZeroVector,{{10.4,0,Alu},{8,1.8,Chrome},{0,2.4,Chrome}},14);}for(double T:{.22,.78}){const V Q=FMath::Lerp(A,B,T);Rod(M,Q-V(1.4,0,0),Q+V(1.4,0,0),10.9,Steel,14);}Lathe(M,FMath::Lerp(A,B,.5)+V(0,-6,8),{{3,0,Rubber0},{3,3,Rubber0},{0,3.6,Rubber0}},8);}
        Soft(M,V(X0+22,Half-13,28),{26,20,18},Rubber0,FRotator::ZeroRotator,2);Plaque(M,V(X0+11,Half-3,22),V(X0+33,Half-3,22),V(X0+33,Half-3,34),V(X0+11,Half-3,34),1.6,0,-.4,.8,.6,Shade(Rubber0,1.3),nullptr,V(0,1,0));
    }
}
static void LoadBox(Batch& M,V Lo,V Hi,C Skin0,C Band,bool Chiller)
{
    // Panels between aluminium rails, two doors with locking bars, marker lamps along the edges.
    const FSkin Shell(M,ESurf::Plastic);Stack(M,{{Lo.X,Hi.X,Lo.Y,Hi.Y,3,Lo.Z,Shade(Skin0,.9)},{Lo.X,Hi.X,Lo.Y,Hi.Y,3,Hi.Z-2,Skin0},{Lo.X+2,Hi.X-2,Lo.Y+2,Hi.Y-2,2,Hi.Z,Shade(Skin0,1.03)}},true);const FFace L0=SideOf(Lo,Hi,Left),R0=SideOf(Lo,Hi,Right);const double Long=Hi.X-Lo.X,Tall=Hi.Z-Lo.Z,Wide=Hi.Y-Lo.Y;
    Loop(M,V(Lo.X,Lo.Y,Lo.Z-2),V(Hi.X,Hi.Y,Lo.Z+5),3,1.4,1,Alu,Chrome);for(double X:{Lo.X,Hi.X})for(double Y0:{Lo.Y,Hi.Y})Soft(M,V(X,Y0,(Lo.Z+Hi.Z)*.5),{6.4,6.4,Tall-2},Alu,FRotator::ZeroRotator,2);
    for(double E:{-1.,1.})Soft(M,V((Lo.X+Hi.X)*.5,E*(Wide*.5-.4),Hi.Z-1.4),{Long+2,6,6},Alu,FRotator::ZeroRotator,1.8);for(double X:{Lo.X,Hi.X})Soft(M,V(X,0,Hi.Z-1.4),{6,Wide,6},Alu,FRotator::ZeroRotator,1.8);
    const int Bays=FMath::Max(2,FMath::RoundToInt(Long/40));for(const auto& F:{L0,R0}){PlateOn(M,F,3,Long-3,Tall*.17,Tall*.28,.5,Band);PlateOn(M,F,3,Long-3,Tall*.30,Tall*.325,.5,Mix(Band,White,.35));for(int I=1;I<Bays;++I)Seam(M,{F.At(I*Long/Bays,6,.75),F.At(I*Long/Bays,Tall-5,.75)},F.N,1.2,Shade(Skin0,.74));const FSkin Shine(M,ESurf::Glow);for(int I=0;I<Bays;++I)Plaque(M,F,(I+.5)*Long/Bays-2.4,(I+.5)*Long/Bays+2.4,0,3,1,1.2,2.2,.4,Amber);}
    // Roof: ribs across and two light panels.
    for(int I=1;I<Bays*2;++I)Soft(M,V(Lo.X+I*Long/(Bays*2),0,Hi.Z+.2),{2.6,Wide-8,1.6},Shade(Skin0,.93),FRotator::ZeroRotator,.6);for(int I=0;I<Bays;I+=2)Plaque(M,V(Lo.X+(I+.25)*Long/Bays,-Wide*.22,Hi.Z),V(Lo.X+(I+.75)*Long/Bays-3,-Wide*.22,Hi.Z),V(Lo.X+(I+.75)*Long/Bays-3,Wide*.22,Hi.Z),V(Lo.X+(I+.25)*Long/Bays,Wide*.22,Hi.Z),2,0,0,.8,.5,0xe4f1f4,nullptr,V::UpVector);
    // Doors.
    const FFace D=SideOf(Lo,Hi,Back);for(int I=0;I<2;++I){const double A=5+I*(Wide*.5-4.4),B=A+Wide*.5-5.6;Plaque(M,D,A,B,6,Tall-6,1.6,0,1,.8,Shade(Skin0,1.02));for(int J=0;J<2;++J){const double Q=FMath::Lerp(A,B,I?.18+J*.42:.40+J*.42);Rod(M,D.At(Q,6,2.6),D.At(Q,Tall-7,2.6),1,Chrome,6);for(double Z:{.12,.4,.88})Soft(M,D.At(Q,Tall*Z,2),{2.6,4,2.6},Steel,FRotator::ZeroRotator,.6);Soft(M,D.At(Q+(I?3.4:-3.4),Tall*.33,3),{1.4,8,1.8},Rubber0,FRotator::ZeroRotator,.4);}for(double Z:{.14,.5,.86})Soft(M,D.At(I?B+.5:A-.5,Tall*Z,1),{2.4,5,5},Steel,FRotator::ZeroRotator,.8);}
    {const FSkin Shine(M,ESurf::Glow);for(double A:{12.,Wide-12})Plaque(M,D,A-4,A+4,Tall-4.4,Tall-1.4,1,0,1.6,.5,LampRed);}
    if(Chiller)
    {
        // Cooling unit over the cab.
        const V A(Lo.X-19,-30,Hi.Z-34),B(Lo.X-2,30,Hi.Z-2);Stack(M,{{A.X+3,B.X,A.Y+3,B.Y-3,4,A.Z,Pale},{A.X,B.X,A.Y,B.Y,6,A.Z+4,White},{A.X,B.X,A.Y,B.Y,6,B.Z-4,White},{A.X+4,B.X,A.Y+3,B.Y-3,5,B.Z,White}},true);Louvres(M,SideOf(A,B,Front),6,54,6,20,4,Steel);const FFace F=SideOf(A,B,Front);for(double Q:{18.,42.}){const FSpot Fan0(M,F.At(Q,25,.4),FRotator(90,0,0));(void)Fan0;}Seam(M,{F.At(8,25,.4),F.At(52,25,.4)},F.N,1.4,Azure);
    }
}
static void RearBar(Batch& M,double X,double Half)
{
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){Soft(M,V(X-2,E*24,27),{5,5,12},Rubber0,FRotator::ZeroRotator,1);TailLamp(M,V(X+.6,E*(Half-9),30),V(1,0,0),15,7.6);}Soft(M,V(X-1,0,20),{6,Half*2-6,7},Rubber0,FRotator::ZeroRotator,1.8);for(int I=0;I<6;++I)Plaque(M,V(X+2,-Half+6+I*(Half*2-12)/6.,18),V(X+2,-Half+6+(I+1)*(Half*2-12)/6.,18),V(X+2,-Half+6+(I+1)*(Half*2-12)/6.,22),V(X+2,-Half+6+I*(Half*2-12)/6.,22),0,0,0,.3,.1,I%2?C(White):C(LampRed),nullptr,V(1,0,0));NumberPlate(M,V(X+1,0,30),V(1,0,0),20);
}
static void TruckBody(Batch& M,C Cab,C Load,int Type,int Icon);
void Van(Batch& M,V At,double Yaw,C K,C Stripe,int Icon,bool Camper){const FSpot Spot(M,At,Yaw);Stock(M,Livery(3+Camper,K,Stripe,Icon),[&](Batch& B){VanBody(B,K,Stripe,Icon,Camper);});}
void Truck(Batch& M,V At,double Yaw,C Cab,C Load,int Type,int Icon){const FSpot Spot(M,At,Yaw);Stock(M,Livery(5+Type,Cab,Load,Icon),[&](Batch& B){TruckBody(B,Cab,Load,Type,Icon);});}
void LorryFront(Batch& M,C Cab,double Tall,bool Visor){const auto B=LorryCab(Cab,Tall);B.Body(M);B.Wheels(M,21.5,15,Steel);CabFace(M,B,Cab,Visor);}
void LorryFrame(Batch& M,double X0,double X1,std::initializer_list<double> Axles,double Half,bool Covered){Chassis(M,X0,X1,Axles,Half,Covered);}
void LorryTail(Batch& M,double X,double Half){RearBar(M,X,Half);}
static void TruckBody(Batch& M,C Cab,C Load,int Type,int Icon)
{
    const auto B=LorryCab(Cab,Type==1?98:100);B.Body(M);B.Wheels(M,21.5,15,Steel);CabFace(M,B,Cab,Type!=1);Chassis(M,-56,110,{66},50);const FSkin Shell(M,ESurf::Plastic);
    const V Lo(-45,-50,38),Hi(113,50,Type==1?112.:126.);
    if(Type==1)
    {
        // Refuse body: ribs, a hopper with its rams at the back, bin lift, a step to stand on.
        Stack(M,{{Lo.X,Hi.X-16,-49,49,6,Lo.Z,Shade(Load,.86)},{Lo.X,Hi.X-16,-50,50,7,Lo.Z+4,Load},{Lo.X,Hi.X-16,-50,50,7,Hi.Z-20,Load},{Lo.X+3,Hi.X-18,-44,44,12,Hi.Z-6,Load},{Lo.X+8,Hi.X-22,-34,34,12,Hi.Z,Shade(Load,1.05)}},true);
        for(int I=0;I<5;++I){const double X=Lo.X+8+I*27.;for(double E:{-1.,1.}){Soft(M,V(X,E*50.6,Lo.Z+27),{5.4,5,50},Shade(Load,.86),FRotator::ZeroRotator,1.6);Rod(M,V(X,E*50,Hi.Z-20),V(X,E*35,Hi.Z),2.7,Shade(Load,.86),6);}Rod(M,V(X,-35,Hi.Z),V(X,35,Hi.Z),2.7,Shade(Load,.86),6);}
        Loop(M,V(Lo.X,-50,Lo.Z),V(Hi.X-16,50,Lo.Z+6),6,1.6,1,Shade(Load,.7),Shade(Load,.8));for(double E:{-1.,1.})Soft(M,V(Lo.X+62,E*47.5,Hi.Z-16),{130,3,3},Shade(Load,.8),FRotator(0,0,E*44),1);
        {const V A(92,-46,34),D(122,46,34);const C Deep=Shade(Load,.74);Stack(M,{{A.X,D.X-5,-46,46,6,30,Deep},{A.X,D.X+2,-47,47,8,46,Deep},{A.X,D.X+2,-47,47,8,70,Deep},{A.X,D.X-6,-46,46,8,94,Shade(Load,.82)},{A.X,D.X-16,-42,42,8,106,Shade(Load,.86)}},true);Plaque(M,V(D.X+2,-38,50),V(D.X+2,38,50),V(D.X-3,38,82),V(D.X-3,-38,82),5,0,-.5,.7,.5,Shadow0,nullptr,V(1,0,.2));
         for(double E:{-1.,1.}){Rod(M,V(94,E*50,100),V(116,E*50,60),2.7,Steel,8);Rod(M,V(108,E*50,74.6),V(120,E*50,52.6),1.6,Chrome,6);Lathe(M,V(94,E*50,97),{{4,0,Rubber0},{4,6,Rubber0},{0,6.6,Rubber0}},8);Soft(M,V(125,E*34,30),{16,20,3},Steel,FRotator::ZeroRotator,.8);Pipe(M,{V(119,E*44,56),V(125,E*46,58),V(124,E*46,84),V(115,E*44,88)},1.2,Yellow,6);}
         for(int I=0;I<4;++I)Plaque(M,V(D.X+2,-36+I*18.,40),V(D.X+2,-36+(I+1)*18.,40),V(D.X+2,-36+(I+1)*18.,46),V(D.X+2,-36+I*18.,46),0,0,.1,.5,.1,I%2?C(White):C(LampRed),nullptr,V(1,0,0));Rod(M,V(125,-30,46),V(125,30,46),2,Yellow,7);}
        SpinLight(M,B.Above(-86,0,1),Amber,8);SpinLight(M,V(96,0,107),Amber,6);for(double E:{-1.,1.})TailLamp(M,V(122.4,E*39,26),V(1,0,0),13,7);NumberPlate(M,V(122.4,0,26),V(1,0,0),20);
    }
    else
    {
        LoadBox(M,Lo,Hi,Load,Cab,Type==2);RearBar(M,Hi.X,49);
        // Deflector on the roof of the cab, the pipe behind it.
        if(Type==0){Stack(M,{{-100,-58,-36,36,8,98,Shade(Cab,.96)},{-92,-56,-36,36,8,108,Cab},{-78,-54,-34,34,8,117,Cab},{-66,-54,-30,30,7,120,Shade(Cab,1.05)}});}
        {const FSkin Steel0(M,ESurf::Metal);Pipe(M,{V(-49,34,36),V(-49,34,104),V(-46.6,34,112)},2.6,Chrome,8);Rod(M,V(-49,34,56),V(-49,34,86),4,Steel,10);}
    }
    if(Icon){for(int D:{Left,Right})SignIcon(M,SideOf(Lo,Hi,D),79,Type==1?34:58,Type==1?1.6:1.2,Type==1?42:46,Icon,Type==1?White:Cab);}
}
static void BlueLights(Batch& M,double X,double Z,double Wide)
{
    // Light bar: feet, a black tray, two blue ends with a white middle, a clear cover line.
    {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V(X,E*Wide*.36,Z-1),{9,5,5},Steel,FRotator::ZeroRotator,1);Stack(M,{{X-8,X+8,-Wide*.5,Wide*.5,5,Z,Rubber0},{X-9,X+9,-Wide*.5-1,Wide*.5+1,6,Z+1.4,Rubber0},{X-9,X+9,-Wide*.5-1,Wide*.5+1,6,Z+3.4,Rubber0}},true);}
    const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.}){const double A=E*Wide*.17,B=E*Wide*.48,Y0=FMath::Min(A,B),Y1=FMath::Max(A,B);Stack(M,{{X-7,X+7,Y0,Y1,3,Z+3.2,BeaconBlue},{X-7,X+7,Y0,Y1,3,Z+9,BeaconBlue},{X-5,X+5,Y0+2,Y1-2,2.4,Z+11.4,0x66a8ff}});for(double T:{.33,.66})Soft(M,V(X,FMath::Lerp(Y0,Y1,T),Z+7),{14.6,1,8.6},0x1c56b4,FRotator::ZeroRotator,.3);}Stack(M,{{X-6,X+6,-Wide*.14,Wide*.14,2,Z+3.2,0xe8f4ff},{X-6,X+6,-Wide*.14,Wide*.14,2,Z+7.4,0xe8f4ff},{X-5,X+5,-Wide*.12,Wide*.12,2,Z+8.4,0xffffff}});
}
void PoliceCar(Batch& M,V At,double Yaw)
{
    // The hatchback in white with a navy waist, a chequered band and a star on each door.
    const FSpot Spot(M,At,Yaw);constexpr C Deep=0x24476f;Car(M,V::ZeroVector,0,White);
    FCoach B;B.Axles={-63,60};const FSkin Paint0(M,ESurf::Plastic);for(double E:{-1.,1.}){for(int I=0;I<11;++I)for(int J=0;J<2;++J)B.Panel(M,E,-37+I*6.4,-37+(I+1)*6.4,29+J*4.,33+J*4.,0,.6,(I+J)%2?C(BeaconBlue):C(Yellow));B.Panel(M,E,-36,15,37.6,41.4,1,.6,Deep);B.Panel(M,E,17.6,33,37.6,41.4,1,.6,Deep);}
    Plaque(M,V(-94,-20,B.Above(-94,0).Z-3.6),V(-70,-24,B.Above(-70,0).Z-1),V(-70,24,B.Above(-70,0).Z-1),V(-94,20,B.Above(-94,0).Z-3.6),5,0,-.5,.8,.4,Deep,nullptr,V::UpVector);
    for(int D:{Left,Right})SignIcon(M,SideOf(V(-60,-44.4,28),V(76,44.4,60),D),D==Left?49:87,18.6,.6,11,20,Deep);BlueLights(M,16,90.6,60);
    {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Rod(M,V(-110,E*17,14),V(-112,E*17,34),1.8,Rubber0,6);Rod(M,V(-112,-22,30),V(-112,22,30),1.8,Rubber0,6);}
}
void Ambulance(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);Van(M,V::ZeroVector,0,White,0xff5b4a,7);BlueLights(M,-52,117,64);const FSkin Shell(M,ESurf::Plastic);Stack(M,{{84,102,-34,34,4,115,White},{84,102,-34,34,4,122,White},{87,100,-32,32,3,124,Pale}});
    {const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.}){Soft(M,V(102.6,E*26,119),{3,14,5},BeaconBlue,FRotator::ZeroRotator,1.4);for(double X:{-20.,24.,72.})Soft(M,V(X,E*45.4,107),{12,2,4},BeaconBlue,FRotator::ZeroRotator,.8);}Soft(M,V(102.6,0,119),{3,22,4},0xf4f8ff,FRotator::ZeroRotator,1.2);}
    for(int I=0;I<8;++I)for(double E:{-1.,1.}){FCoach B;B.X0=-108;B.X1=106;B.Half=48.6;B.Sill=17;B.Waist=50;B.Top=115;B.Lean=4;B.Edge=9;B.Rake=21;B.Nose=26;B.Tail=9;B.Corner=9;B.Panel(M,E,-34+I*8.2,-34+(I+1)*8.2,34,41,0,.6,I%2?C(0xffe24a):C(0xff5b4a));}
}
void FireEngine(Batch& M,V At,double Yaw,double Up)
{
    // Short cab for a crew of four, lockers with roller fronts, a ladder on a turntable.
    const FSpot Spot(M,At,Yaw);constexpr C Red=0xe0402f;auto B=LorryCab(Red,106,-126,-34,-88);B.Nose=14;B.Tail=4;B.Body(M);B.Wheels(M,22,16,White);
    const FSkin Paint0(M,ESurf::Plastic);
    Windscreen(M,B.Ahead(-37,63,.2),B.Ahead(37,63,.2),B.Ahead(35,97,.2),B.Ahead(-35,97,.2),V(-1,0,.2),2,true,5);for(double E:{0.,1.})Seam(M,{B.Ahead(-24+E*30,65,1.8),B.Ahead(-8+E*30,84,1.8)},V(-1,0,.2),1.3,Rubber0);B.Stripe(M,50,56,White);
    for(double E:{-1.,1.})
    {
        B.Glass(M,E,-110,-82,64,95,5,0);B.Glass(M,E,-75,-44,64,95);B.Cut(M,E,{{-78.6,50},{-78.6,100},{-108,100},{-114,62},{-114,50}});B.Cut(M,E,{{-40,24},{-40,100},{-78.6,100}});B.Handle(M,E,-84,59);B.Handle(M,E,-46,59);Rod(M,B.On(-42,60,E,1.6),B.On(-42,92,E,1.6),1,Chrome,6);
        Pipe(M,{B.On(-113,95,E),B.On(-120,96,E,9),B.On(-120,68,E,9),B.On(-114,64,E)},.9,Rubber0,5);Soft(M,B.On(-120,82,E,9.6),{3,8,20},Rubber0,FRotator(0,E*12,0),1.6);HeadLamp(M,B.Ahead(E*34,37),V(-1,E*.26,0),16,11);{const FSkin Shine(M,ESurf::Glow);Soft(M,B.Ahead(E*32,46.4),{3,12,4},BeaconBlue,FRotator(0,E*-10,0),1.4);}
    }
    Grille(M,B.Ahead(0,38),V(-1,0,0),42,15,4);Stack(M,{{-133,-114,-47,47,9,14,Pale},{-134,-114,-48,48,10,16,White},{-134,-114,-48,48,10,29,White},{-132,-114,-46,46,9,31.6,White}});for(int I=0;I<5;++I)Soft(M,V(-134.2,-36+I*18.,22),{1,8,11},I%2?C(White):C(Red),FRotator(0,0,28),.3);NumberPlate(M,V(-134.4,0,20),V(-1,0,0),20);for(double E:{-1.,1.})Lathe(M,V(-130,E*30,31),{{3,0,Chrome},{4,3,Chrome},{4,7,Chrome},{0,9,Chrome}},8);
    // Body: rolled fronts in frames, tread plate below, a rail around the deck.
    Chassis(M,-40,116,{76},50);const V Lo(-30,-50,36),Hi(120,50,96);Stack(M,{{Lo.X,Hi.X,-50,50,5,Lo.Z,Shade(Red,.9)},{Lo.X,Hi.X,-50,50,5,Hi.Z-2,Red},{Lo.X+2,Hi.X-2,-48,48,4,Hi.Z,0xb9c2c6}},true);
    for(int D:{Left,Right})
    {
        const FFace F=SideOf(Lo,Hi,D);for(int I=0;I<3;++I){const double A=7+I*47.,Z0=I==(D==Left?2:0)?26.:9.;Plaque(M,F,A,A+42,Z0,54,2,0,1.8,1,Chrome);Plaque(M,F,A+2.6,A+39.4,Z0+2.4,51.6,1,1.8,1.9,.1,Shade(Alu,.8));const int Slats=int((49-Z0)/4.2);for(int J=0;J<Slats;++J)Plaque(M,F,A+3,A+39,Z0+3+J*4.2,Z0+6.6+J*4.2,.8,1.8,2.8,.7,Alu);Soft(M,F.At(A+21,Z0+4,3.4),{D==Left?14.:14.,1.6,2},Rubber0,FRotator::ZeroRotator,.6);}
        PlateOn(M,F,2,148,56,58.4,.5,Yellow);const FSkin Shine(M,ESurf::Glow);for(double A:{30.,76.,122.})Plaque(M,F,A-3,A+3,2,5,1,0,1.4,.4,Amber);
    }
    {const FFace F=SideOf(Lo,Hi,Back);Plaque(M,F,18,82,8,52,2,0,1.8,1,Chrome);for(int J=0;J<9;++J)Plaque(M,F,21,79,11+J*4.3,14.6+J*4.3,.8,1.8,2.8,.7,Alu);for(double E:{-1.,1.})for(int J=0;J<4;++J)Rod(M,F.At(50+E*41,10+J*12.,1),F.At(50+E*41,10+J*12.,5),1,Yellow,4);for(double E:{-1.,1.})Pipe(M,{F.At(50+E*46,8,1),F.At(50+E*46,8,5),F.At(50+E*46,52,5),F.At(50+E*46,52,1)},1,Chrome,5);}RearBar(M,Hi.X+1,49);
    for(double E:{-1.,1.}){Pipe(M,{V(-24,E*46,96),V(-24,E*46,104),V(114,E*46,104),V(114,E*46,96)},1.5,Chrome,6);for(double X:{10.,46.,82.})Rod(M,V(X,E*46,96),V(X,E*46,104),1.1,Chrome,5);}
    // Hose coil and a pair of cones on the deck.
    for(int I=0;I<2;++I)Lathe(M,V(2,-18+I*36.,96),{{12,0,I?C(Yellow):C(0xb23a2c)},{13.4,3,I?C(Yellow):C(0xb23a2c)},{12,6,I?C(Yellow):C(0xb23a2c)},{5,6,I?C(Yellow):C(0xb23a2c)},{4,2,Shadow0},{0,2,Shadow0}},16);
    Lathe(M,V(74,0,96),{{24,0,Rubber0},{25,2,Rubber0},{25,7,Rubber0},{20,10,Steel},{20,12,Steel},{0,12,Steel}},18);for(double E:{-1.,1.})Soft(M,V(80,E*19,112),{26,4,16},Red,FRotator::ZeroRotator,1.4);
    {
        // Ladder: two rails, rungs, a second length inside the first.
        const FSpot Lean(M,V(82,0,112),FRotator(-Up,0,0));for(int Part=0;Part<2;++Part){const double W=Part?11:16,X0=Part?-60:0,X1=Part?-196:-176,Z=Part?7:0;const C K=Part?C(White):C(Alu);for(double E:{-1.,1.}){Soft(M,V((X0+X1)*.5,E*W,Z),{X0-X1,3,4.6},K,FRotator::ZeroRotator,1);Rod(M,V(X0,E*W,Z+9),V(X1,E*W,Z+7),1.5,K,6);for(int I=0;I<8;++I){const double A=FMath::Lerp(X0,X1,I/8.),D=FMath::Lerp(X0,X1,(I+.5)/8.),F=FMath::Lerp(X0,X1,(I+1)/8.);Rod(M,V(A,E*W,Z+1),V(D,E*W,Z+8),.9,K,4);Rod(M,V(D,E*W,Z+8),V(F,E*W,Z+1),.9,K,4);}}for(int I=0;I<13;++I){const double X=FMath::Lerp(X0,X1,(I+.5)/13);Rod(M,V(X,-W,Z+1),V(X,W,Z+1),1.2,K,5);}}
        Stack(M,{{-212,-192,-15,15,4,0,Yellow},{-212,-192,-15,15,4,3,Yellow}},true);for(double X:{-211.,-193.})for(double E:{-14.,14.})Rod(M,V(X,E,2),V(X,E,25),1.1,Yellow,5);for(double Z:{14.,25.})Pipe(M,{V(-211,-14,Z),V(-193,-14,Z),V(-193,14,Z),V(-211,14,Z),V(-211,-14,Z)},1.1,Yellow,5);for(double E:{-1.,1.})Rod(M,V(-40,E*18,-2),V(-14,E*18,-9),2.4,Steel,7);
    }
    BlueLights(M,-100,109,78);
}
void Forklift(Batch& M,V At,double Yaw,C K,bool Loaded)
{
    // Counterweight, seat under a guard, a mast with chains and rams.
    const FSpot Spot(M,At,Yaw);const FSkin Paint0(M,ESurf::Plastic);Stack(M,{{-34,30,-22,22,5,9,Rubber0},{-36,32,-24,24,6,13,K},{-36,32,-24,24,6,33,K},{-34,30,-22,22,5,36,Shade(K,1.04)}});Stack(M,{{16,48,-24,24,8,10,Shade(Rubber0,1.1)},{16,51,-26,26,10,16,Rubber0},{16,51,-26,26,10,46,Rubber0},{18,47,-23,23,9,54,Shade(Rubber0,1.25)},{20,42,-20,20,8,57,Shade(Rubber0,1.3)}});
    for(double E:{-1.,1.}){Wheel(M,V(-21,E*27,14),14,12,K);Wheel(M,V(29,E*25,12),12,10,K);TArray<V,TInlineAllocator<8>> Guard;for(int I=0;I<=5;++I){const double T=PI*(.06+.8*I/5.);Guard.Add(V(-21-FMath::Cos(T)*17.5,E*27,14+FMath::Sin(T)*17));}for(int I=0;I<5;++I)Soft(M,(Guard[I]+Guard[I+1])*.5,{(Guard[I+1]-Guard[I]).Size()+1.4,14,2},Shade(K,.92),(Guard[I+1]-Guard[I]).Rotation(),.6);}
    for(int I=0;I<4;++I)Seam(M,{V(51.4,-14,24+I*5.),V(51.4,14,24+I*5.)},V(1,0,0),1.8,0x12171b);Soft(M,V(50.6,0,49),{2,30,4},C(Yellow),FRotator::ZeroRotator,.8);
    // Seat, wheel, levers, pedals.
    Stack(M,{{-8,16,-12,12,4,38,Shade(Rubber0,1.3)},{-9,17,-13,13,5,42,Shade(Rubber0,1.5)},{-6,14,-10,10,4,45,Shade(Rubber0,1.6)}});{const FSpot Lean(M,V(16,0,42),FRotator(-10,0,0));Stack(M,{{-3,4,-11,11,3,0,Shade(Rubber0,1.4)},{-4,5,-12,12,4,4,Shade(Rubber0,1.5)},{-3,4,-9,9,3,24,Shade(Rubber0,1.6)}});}Rod(M,V(-26,0,36),V(-18,0,56),1.8,Rubber0,6);{const FSpot Col(M,V(-18,0,56),FRotator(-34,0,0));Lathe(M,V::ZeroVector,{{8,-1,Rubber0},{9.2,0,Rubber0},{8,1,Rubber0},{6.8,0,Rubber0},{8,-1,Rubber0}},14);for(int I=0;I<3;++I)Rod(M,V::ZeroVector,Rad(I*2.094,7.6),.8,Rubber0,4);}for(int I=0;I<3;++I){Rod(M,V(-22,-10-I*3.4,36),V(-19,-10-I*3.4,48),.6,Steel,4);Spark(M,V(-19,-10-I*3.4,49),1.6,I%2?C(LampRed):C(Rubber0));}
    // Guard: four posts, a roof of bars.
    for(double E:{-1.,1.}){Pipe(M,{V(-31,E*21,34),V(-26,E*21,70),V(-20,E*21,105)},2.1,Rubber0,7);Pipe(M,{V(40,E*21,52),V(38,E*21,84),V(32,E*21,105)},2.1,Rubber0,7);Rod(M,V(-22,E*21,105),V(34,E*21,105),2.4,K,7);}for(int I=0;I<7;++I)Rod(M,V(-20+I*8.6,-21,105.6),V(-20+I*8.6,21,105.6),1.3,K,5);
    // Mast.
    for(double E:{-1.,1.}){Soft(M,V(-43,E*13,63),{7,5,112},Steel,FRotator::ZeroRotator,1);Soft(M,V(-42,E*7.6,60),{4.6,4,104},Shade(Steel,1.15),FRotator::ZeroRotator,.8);Rod(M,V(-40,E*3.4,12),V(-40,E*3.4,92),1.5,Chrome,6);Seam(M,{V(-46.6,E*5,20),V(-46.6,E*5,112)},V(-1,0,0),1.6,Shadow0);Rod(M,V(-30,E*15,24),V(-41,E*13,52),1.6,Chrome,6);}for(double Z:{12.,66.,117.})Soft(M,V(-43,0,Z),{6,30,5},Shade(Steel,.9),FRotator::ZeroRotator,1);
    for(double Z:{14.,30.})Soft(M,V(-48.6,0,Z),{4,42,5},Rubber0,FRotator::ZeroRotator,1);for(double E:{-1.,1.}){Soft(M,V(-51,E*12,18),{3,7,24},Shade(Steel,.8),FRotator::ZeroRotator,.8);Soft(M,V(-72,E*12,8),{42,7,2.6},Shade(Steel,.85),FRotator(1,0,0),.7);Rod(M,V(-48.6,E*18,30),V(-48.6,E*18,58),1.1,Rubber0,5);}Rod(M,V(-48.6,-18,58),V(-48.6,18,58),1.1,Rubber0,5);
    for(double E:{-1.,1.}){HeadLamp(M,V(-32,E*21,88),V(-1,0,0),8,8);TailLamp(M,V(50,E*18,40),V(1,0,0),7,5);}SpinLight(M,V(26,0,107),Amber,5);
    if(Loaded){Pallet(M,V(-72,0,8),0);Carton(M,V(-72,-20,24),{40,38,34},4);Carton(M,V(-72,20,24),{40,36,42},-3,0xdcae74);}
}
void Tractor(Batch& M,V At,double Yaw,C K)
{
    // Long bonnet, glazed cab, tall wheels with lugs under wide guards.
    const FSpot Spot(M,At,Yaw);auto Lugged=[&](V O,double R,double W){Wheel(M,O,R,W,Yellow);const FSkin Tyre(M,ESurf::Plastic);for(int I=0;I<int(R*.72);++I){const double A=I*2*PI/int(R*.72);const V D(FMath::Cos(A),0,FMath::Sin(A));for(double E:{-1.,1.})Soft(M,O+D*(R+.4)+V(0,E*W*.24,0),{4.2,W*.5,2.4},Shade(Rubber0,.9),(FRotationMatrix::MakeFromXZ(V(-D.Z,E*.55,D.X).GetSafeNormal(),D)).Rotator(),.6);}};
    for(double E:{-1.,1.}){Lugged(V(36,E*37,33),32,20);Lugged(V(-50,E*29,19),18.6,13);}const FSkin Paint0(M,ESurf::Plastic);
    Soft(M,V(-10,0,33),{122,20,14},Rubber0,FRotator::ZeroRotator,3);Rod(M,V(-50,-26,19),V(-50,26,19),3.4,Steel,8);
    Stack(M,{{-78,-2,-18,18,6,34,Shade(K,.88)},{-80,-1,-19.6,19.6,7,40,K},{-80,-1,-19.6,19.6,7,55,K},{-78,-1,-17,17,8,61,Shade(K,1.04)},{-72,-1,-11,11,6,63.4,Shade(K,1.06)}},true);const FFace N0=SideOf(V(-80,-19.6,34),V(-1,19.6,63),Front);Plaque(M,N0,6,33.2,3,22,3,-.6,.9,.7,Rubber0);for(int I=0;I<4;++I)Rod(M,N0.At(8,5.6+I*4.4,1.4),N0.At(31,5.6+I*4.4,1.4),.8,Shade(Rubber0,1.5),4);Seam(M,{V(-76,0,63.8),V(-4,0,63.8)},V::UpVector,3.4,White);
    for(int D:{Left,Right}){const FFace F=SideOf(V(-80,-19.6,34),V(-1,19.6,63),D);const double A=D==Left?12:27;Louvres(M,F,A,A+38,6,19,4,Shade(K,.86));PlateOn(M,F,D==Left?6:4,D==Left?75:73,21.4,23.4,.5,White);}
    for(double E:{-1.,1.}){HeadLamp(M,N0.At(19.6+E*12.4,24.8),V(-1,E*.1,.1),9,6);Soft(M,V(-66,E*15,30),{22,10,9},K,FRotator::ZeroRotator,2);}Soft(M,V(-86,0,27),{12,28,13},Shade(K,.7),FRotator::ZeroRotator,2.4);for(int I=0;I<3;++I)Soft(M,V(-92.6,-9+I*9.,27),{2,7,11},Shade(Steel,.9),FRotator::ZeroRotator,.7);
    {const FSkin Steel0(M,ESurf::Metal);Pipe(M,{V(-46,13,60),V(-46,13,84),V(-44,13,94),V(-41,13,97)},2.1,Chrome,8);Rod(M,V(-46,13,66),V(-46,13,82),3.4,Steel,10);Rod(M,V(-28,13,60),V(-28,13,74),2.2,Rubber0,8);Lathe(M,V(-28,13,74),{{4.6,0,Rubber0},{4.6,5,Rubber0},{0,7,Rubber0}},8);}
    // Cab.
    FCabin Up;Up.F0=-6;Up.B0=54;Up.W0=26.6;Up.Z0=58;Up.F1=-3;Up.B1=50;Up.W1=25.4;Up.Z1=106;Up.Round=7;Up.Paint=Rubber0;Up.Roof=K;Stack(M,{{-6,54,-26,26,7,38,Shade(K,.9)},{-6,54,-26.6,26.6,7,57,K}});Up.Draw(M,{.5});Soft(M,V(-12,0,109),{16,50,4},K,FRotator(-4,0,0),1.6);for(double E:{-1.,1.}){HeadLamp(M,V(-17,E*18,113),V(-1,0,.1),9,6);HeadLamp(M,V(54,E*18,111),V(1,0,.1),9,6);WingMirror(M,V(-4,E*27,84),E,Rubber0,1.1);Rod(M,V(-6,E*28.4,58),V(-6,E*28.4,90),1,Yellow,5);for(int I=0;I<2;++I)Soft(M,V(-10,E*(30-I*2),20+I*15.),{16,12,2.4},Rubber0,FRotator::ZeroRotator,.8);}SpinLight(M,V(40,-14,113),Amber,6);
    // Guards over the big wheels, lamps on them, hitch and arms at the back.
    for(double E:{-1.,1.}){TArray<V,TInlineAllocator<10>> G;for(int I=0;I<=7;++I){const double T=PI*(.10+.78*I/7.);G.Add(V(36-FMath::Cos(T)*37.6,E*37,33+FMath::Sin(T)*37));}for(int I=0;I<7;++I)Soft(M,(G[I]+G[I+1])*.5,{(G[I+1]-G[I]).Size()+1.8,24,3},K,(G[I+1]-G[I]).Rotation(),1);TailLamp(M,V(70,E*42,54),V(1,0,.1),7,10);Rod(M,V(56,E*10,26),V(80,E*14,18),2.2,Steel,7);Rod(M,V(56,E*10,46),V(72,E*13,22),1.4,Chrome,6);}Soft(M,V(60,0,24),{12,12,10},Rubber0,FRotator::ZeroRotator,2);Lathe(M,V(68,0,22),{{3,-4,Steel},{4.6,-2,Steel},{4.6,2,Steel},{0,4,Steel}},8);NumberPlate(M,V(56.6,0,48),V(1,0,0),18);
}
void SpeedBoat(Batch& M,V At,double Yaw,double Size,C K,C Trim)
{
    // Bow towards -X. A closed foredeck, a cockpit with two seats and a bench, a swim step, one big engine.
    const FSpot Spot(M,At,Yaw,Size);static const Fleet::FRib Ribs[]={{-128,2.4,1,53,30},{-118,12,5,51,14},{-104,24,12,48.6,4},{-58,40,27,44.6,-6},{10,45,35,42,-10},{74,43,35,41,-10},{112,38,32,41,-8}};
    Fleet::Hull(M,MakeArrayView(Ribs),White,K,K,16,0xe9ddc6,19);const FSkin Shell(M,ESurf::Plastic);
    auto Rim=[&](double X,double S){int I=0;while(I<5&&Ribs[I+1].X<X)++I;const double T=FMath::Clamp((X-Ribs[I].X)/(Ribs[I+1].X-Ribs[I].X),0.,1.);return V(X,S*(FMath::Lerp(Ribs[I].Deck,Ribs[I+1].Deck,T)-1.5),FMath::Lerp(Ribs[I].Rim,Ribs[I+1].Rim,T)+(1-S*S)*5+.4);};
    {
        // Foredeck, arched, with a hatch, a cleat, its rail, and a line of colour.
        constexpr int N=9,W=8;const int Base=M.Pos.Num();for(int I=0;I<=N;++I)for(int J=0;J<=W;++J){const double X=FMath::Lerp(-125.,-24.,I/double(N)),S=J*2./W-1;const V Q=Rim(X,S);M.Vertex(Q,V(-.08,S*.22,1).GetSafeNormal(),FMath::Abs(S)>.7?Mix(White,Trim,.0):C(White));}for(int I=0;I<N;++I)for(int J=0;J<W;++J){const int A=Base+I*(W+1)+J;Sew(M,A,A+1,A+W+2,A+W+1);}
        const V E0=Rim(-24,-1),E1=Rim(-24,1),Mid=Rim(-24,0);Face(M,E1,E0,E0-V(0,0,20),E1-V(0,0,20),0xdfe4e4);M.Tri(E0,E1,Mid,0xdfe4e4);
        for(double E:{-1.,1.})Seam(M,{Rim(-112,E*.55)+V(0,0,.5),Rim(-84,E*.66)+V(0,0,.5),Rim(-28,E*.74)+V(0,0,.5)},V::UpVector,3.4,Trim);const V H=Rim(-62,0);Plaque(M,H+V(-13,-14,-1),H+V(13,-14,-.4),H+V(13,14,-.4),H+V(-13,14,-1),4,0,0,2,1,Rubber0,nullptr,V::UpVector);{const FSkin Clear(M,ESurf::Glass);Plaque(M,H+V(-13,-14,1),H+V(13,-14,1.4),H+V(13,14,1.4),H+V(-13,14,1),3,2.4,0,.7,.3,Smoked,nullptr,V::UpVector);}
        const FSkin Steel0(M,ESurf::Metal);{const V Q=Rim(-108,0);Rod(M,Q+V(0,-5,3),Q+V(0,5,3),1,Chrome,6);for(double E:{-2.,2.})Rod(M,Q+V(0,E,-1),Q+V(0,E,3),1,Chrome,5);}
        TArray<V,TInlineAllocator<12>> Bow;for(double X:{-40.,-72.,-100.,-117.})Bow.Add(Rim(X,-.88)+V(0,0,X>-60?9.:13.));Bow.Add(Rim(-125,0)+V(-2,0,9));for(double X:{-117.,-100.,-72.,-40.})Bow.Add(Rim(X,.88)+V(0,0,X>-60?9.:13.));Pipe(M,Bow,1.2,Chrome,7);for(double E:{-1.,1.})for(double X:{-40.,-72.,-100.})Rod(M,Rim(X,E*.88)-V(0,0,1),Rim(X,E*.88)+V(0,0,X>-60?9.:13.),1,Chrome,5);
    }
    {
        // Raked screen in its frame around the front of the cockpit.
        const double Zb=44;const V P0[4]={V(-6,-37,Zb),V(-34,-24,Zb+4),V(-34,24,Zb+4),V(-6,37,Zb)},P1[4]={V(8,-35,Zb+20),V(-14,-22,Zb+24),V(-14,22,Zb+24),V(8,35,Zb+20)};for(int I=0;I<3;++I){const V Out=I==0?V(-.5,-1,.4):I==1?V(-1,0,.5):V(-.5,1,.4);Windscreen(M,P0[I],P0[I+1],P1[I+1],P1[I],Out,1,false,3);}
        const FSkin Steel0(M,ESurf::Metal);Pipe(M,{P0[0],P1[0],P1[1],P1[2],P1[3],P0[3]},1.2,Chrome,7);for(int I:{1,2})Rod(M,P0[I],P1[I],1,Chrome,6);
    }
    // Dashboard with dials and wheel, seats on their posts, the bench, a non-slip floor.
    Stack(M,{{-26,-6,-36,36,4,24,Pale},{-26,-6,-36,36,5,45,White},{-24,-9,-34,34,4,48,White}});for(int I=0;I<3;++I){const FSpot Dial(M,V(-7.6,8+I*7.,45),FRotator(-66,0,0));Lathe(M,V::ZeroVector,{{3,0,Chrome},{3,1,Chrome},{2.4,1,Ink},{0,.8,Ink}},9);}{const FSpot Col(M,V(-1,17,49),FRotator(-50,0,0));Rod(M,V(0,0,-8),V::ZeroVector,1.2,Rubber0,6);Lathe(M,V::ZeroVector,{{6.6,-1,Rubber0},{7.8,0,Rubber0},{6.6,1,Rubber0},{5.4,0,Rubber0},{6.6,-1,Rubber0}},14);for(int I=0;I<3;++I)Rod(M,V::ZeroVector,Rad(I*2.094+.5,6.4),.8,Chrome,4);}
    constexpr C Cream=0xf4ead6;for(int I=0;I<7;++I)Seam(M,{V(-2,-30+I*10.,23.4),V(104,-28+I*9.4,22.4)},V::UpVector,1.2,0xc9b996);
    for(double E:{-17.,17.})
    {
        Rod(M,V(36,E,22),V(36,E,48),4,Steel,8);Stack(M,{{23,49,E-12,E+12,5,48,Shade(Cream,.85)},{22,50,E-13,E+13,6,51,Cream},{22,50,E-13,E+13,6,56,Cream},{26,46,E-9,E+9,4,58,Shade(Cream,1.03)}},true);
        {const FSpot Lean(M,V(48,E,53),FRotator(-9,0,0));Stack(M,{{-3,4,-12,12,3,0,Shade(Cream,.9)},{-4,5,-13,13,4,3,Cream},{-4,5,-13,13,4,20,Cream},{-3,4,-11,11,3.6,25,Cream}});for(double Q:{-5.,5.})Seam(M,{V(-4.3,Q,4),V(-4.3,Q,21)},-V::ForwardVector,.9,Shade(Trim,.9));}
    }
    Stack(M,{{76,100,-33,33,5,23,White},{76,100,-33,33,5,42,White}});for(int I=0;I<3;++I)Stack(M,{{75,97,-32+I*21.5,-11.4+I*21.5,4,43,Shade(Cream,.9)},{74,98,-32.4+I*21.5,-11+I*21.5,5,45.6,Cream},{74,98,-32.4+I*21.5,-11+I*21.5,5,49,Cream},{78,94,-28+I*21.5,-15+I*21.5,4,51,Shade(Cream,1.03)}});Stack(M,{{98,106,-33,33,3,44,Cream},{97,107,-34,34,4,48,Cream},{97,107,-34,34,4,59,Cream},{99,105,-32,32,3,62,Cream}});
    // Swim step, engine with its cowling, bracket, leg, fin and screw.
    for(double E:{-1.,1.})Stack(M,{{112,127,E>0?11.:-31.,E>0?31.:-11.,4,16,White},{112,127,E>0?11.:-31.,E>0?31.:-11.,4,20,0xe9ddc6}},true);Soft(M,V(114,0,36),{8,20,20},Rubber0,FRotator::ZeroRotator,2);
    Stack(M,{{112,131,-8.6,8.6,6,32,Shade(Ink,.9)},{110,134,-10.4,10.4,7,37,Ink},{109,135,-10.6,10.6,7,52,Ink},{109,135,-10.6,10.6,7,52,Trim},{109,135,-10.6,10.6,7,55,Trim},{109,135,-10.6,10.6,7,55,Shade(Ink,1.15)},{111,133,-9,9,6,60,Shade(Ink,1.2)},{116,129,-5,5,4,62.4,Shade(Ink,1.3)}},true);
    Stack(M,{{118,128,-3.4,3.4,3,2,Steel},{118,128,-3.4,3.4,3,33,Steel}});Stack(M,{{108,134,-5,5,4,8,Steel},{108,134,-5,5,4,9.6,Steel}},true);{const FSkin Steel0(M,ESurf::Metal);Worm(M,{{V(110,0,-3),.4,Steel},{V(114,0,-3),3.4,Steel},{V(128,0,-3),3.8,Steel},{V(134,0,-3),1.4,Steel}},8);for(int I=0;I<3;++I){const FSpot Blade(M,V(132,0,-3),FRotator(0,0,I*120.));Soft(M,V(0,0,6),{1.2,5,9},Chrome,FRotator(0,24,0),.5);}}
    for(double E:{-1.,1.}){Rod(M,V(60,E*46,27),V(60,E*46,37),0.8,White,4);Worm(M,{{V(60,E*48,8),.6,White},{V(60,E*48,11),3.6,White},{V(60,E*48,22),3.6,White},{V(60,E*48,26),1.2,Trim}},8);const FSkin Shine(M,ESurf::Glow);Soft(M,Rim(-119,E*.7)+V(0,0,1),{4,2.4,2},E>0?C(0x4dff8a):C(LampRed),FRotator::ZeroRotator,.8);}
}

// ---------------------------------------------------------------- lived in

void Garment(Batch& M,V Top,int Kind,C K,double Yaw,double Size)
{
    // Hangs in the YZ plane from a line at Top, held by pegs, in soft folds.
    const FSpot Spot(M,Top,Yaw,Size);const int Salt=int(FMath::Abs(Top.X*3+Top.Y*7+K%97))%1000;
    {
        const FSkin Cloth0(M,ESurf::Cloth);auto Fold=[&](double S,double Y){return FMath::Sin(Y*.42+Salt)*(.4+1.5*S)+FMath::Sin(Y*.19+Salt*.7)*1.3*S;};
        auto Plain=[&](double S,double U){return Shade(K,1.03-S*.08);};
        if(Kind==0)
        {
            const C Print=Mix(K,White,.62);Sheet(M,6,8,[&](double S,double U){const double E=U*2-1,Y=E*(12.6-FMath::Sin(S*PI)*.9),Neck=FMath::Max(0.,1-FMath::Square(E*2.5));return V(Fold(S,Y)-1.2*(1-E*E)*FMath::Sin(S*PI),Y,-S*34-(S<.01?Neck*4.6+FMath::Abs(E)*1.6:0));},[&](double S,double U){return S>2./6&&S<3./6?Print:Plain(S,U);},-V::ForwardVector,1.1,.05,.5);
            for(double E:{-1.,1.})Sheet(M,2,3,[&](double S,double U){const V A(0,E*12.2,-.8-U*11.6),B(Fold(.3,E*22)*.6,E*(23.6-U*2),-5.4-U*9.6);return FMath::Lerp(A,B,S);},[&](double S,double U){return S>.5?Print:Plain(.4,U);},-V::ForwardVector,1.1,.05,.2);
        }
        else if(Kind==1)
        {
            Sheet(M,4,6,[&](double S,double U){const double Y=(U*2-1)*(10.6+S*.8);return V(Fold(S*.3,Y),Y,-S*14);},[&](double S,double U){return S<.25?Shade(K,.82):Plain(S*.3,U);},-V::ForwardVector,1.1,.05,.2);
            for(double E:{-1.,1.}){Sheet(M,5,4,[&](double S,double U){const double Y=E*(.4+U*(11-S*2.4)+S*1.4);return V(Fold(.3+S*.7,Y),Y,-13.6-S*31);},[&](double S,double U){return S>.8?Shade(K,.8):Plain(.3+S*.7,U);},-V::ForwardVector,1.1,.2,.6);if(M.Detail)Seam(M,{V(-1.4,E*10.4,-3),V(-1.6,E*7,-8.6)},-V::ForwardVector,.6,Shade(K,.7));}
        }
        else if(Kind==2)
        {
            // Folded over the line, two bands woven in, a fringe.
            Sheet(M,8,8,[&](double S,double U){const double Y=(U*2-1)*15;return V(Fold(S,Y),Y,1-S*41);},[&](double S,double U){return S>6./8&&S<7./8?C(White):Plain(S,U);},-V::ForwardVector,1.2,.04,.6);Sheet(M,2,6,[&](double S,double U){const double Y=(U*2-1)*15;return V(2.6+Fold(S*.3,Y),Y,1-S*15);},Plain,V::ForwardVector,1.,.04,.2);
            if(M.Detail)for(int I=0;I<11;++I){const double Y=-14+I*2.8;Seam(M,{V(Fold(1,Y),Y,-39.6),V(Fold(1,Y),Y,-43.4)},-V::ForwardVector,.9,Mix(K,White,.4));}
        }
        else Sheet(M,7,6,[&](double S,double U){const double E=U*2-1,W=S<.2?FMath::Lerp(5.,9.,S*5):S<.55?9.-1.6*FMath::Sin((S-.2)/.35*PI):FMath::Lerp(9.4,2.2,FMath::Square((S-.55)/.45)),Neck=S<.01?FMath::Max(0.,1-E*E)*5:0;return V(Fold(S,E*W)*.7,E*W,-S*27-Neck);},[&](double S,double U){return FMath::Abs(U-.5)>.36?Shade(White,.96):Plain(S,U);},-V::ForwardVector,1.,.05,.4);
    }
    if(!M.Detail)return;const FSkin Peg(M,ESurf::Wood);const double W=Kind==0?10:Kind==1?8.6:Kind==2?12.:4.6;for(double E:{-1.,1.}){Soft(M,V(-.9,E*W,-.4),{1.1,1.7,6},0xe6c48f,FRotator(6,0,0),.4);Soft(M,V(1.1,E*W,-.4),{1.1,1.7,6},0xd9b27a,FRotator(-6,0,0),.4);}
}
void Laundry(Batch& M,V A,V B,double High,int Seed)
{
    // Two posts with a cross arm, two lines, a peg bag on one end.
    const V Up(0,0,High),D=(B-A).GetSafeNormal(),Arm=V(-D.Y,D.X,0)*11;
    {const FSkin Metal0(M,ESurf::Metal);for(const V& Q:{A,B}){Lathe(M,Q,{{7,-8,Concrete},{7,.8,Concrete},{5.6,1.8,Concrete},{2.6,2,Steel},{2.2,4,Alu},{2.1,High*.55,Alu},{2.7,High*.55+.4,Alu},{2.7,High*.55+4,Alu},{1.8,High*.55+4.6,Alu},{1.8,High+3,Alu},{0,High+4,Alu}},9);Rod(M,Q+Up-Arm*1.2,Q+Up+Arm*1.2,1.5,Alu,7);for(double E:{-1.,1.}){Rod(M,Q+Up+Arm*E*.9,Q+Up-V(0,0,11),.9,Alu,5);Spark(M,Q+Up+Arm*E*1.24,2,Coral);}}}
    {const FSkin Line0(M,ESurf::Plastic);for(double E:{-1.,1.})Cord(M,A+Up+Arm*E+V(0,0,.6),B+Up+Arm*E+V(0,0,.6),3.4,.55,White,6);}
    constexpr C Dye[]={Coral,Azure,White,Yellow,Teal,0xa98be6,0xffb6a6};const double Len=(B-A).Size(),Yaw=FMath::RadiansToDegrees(FMath::Atan2(B.Y-A.Y,B.X-A.X))-90;const int N=FMath::Max(2,int(Len/40));
    for(int I=0;I<N;++I){const double T=(I+.5)/N;Garment(M,FMath::Lerp(A,B,T)+Arm*(I%2?1.:-1.)+V(0,0,High-3.4*4*T*(1-T)+.4),int(Noise(I,2,Seed)*3.99),Dye[int(Noise(I,3,Seed)*6.99)],Yaw,.95);}
}
void Mailbox(Batch& M,V At,double Yaw,C K)
{
    // Box with a round back to its lid, a slot under a flap, a door with a lock, a flag at the side.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{9,-6,Concrete},{9,1.4,Concrete},{7.4,2.4,Concrete},{4,2.6,Ink},{3.2,5,Ink},{2.9,44,Ink},{4.6,46,Ink},{8,49,Ink}},10);
    Stack(M,{{-13,13,-17,17,3,49,Shade(K,.7)},{-15,15,-19,19,4,50.6,Shade(K,.9)},{-15,15,-19,19,4,70,K}},true);
    {
        // Barrel lid along Y, a little larger than the box.
        constexpr int N=10;const int Base=M.Pos.Num();for(double E:{-1.,1.})for(int I=0;I<=N;++I){const double A=PI*I/N;const V Dir(-FMath::Cos(A),0,FMath::Sin(A));M.Vertex(V(Dir.X*16.4,E*20.4,69+Dir.Z*13),V(Dir.X,0,Dir.Z*1.2).GetSafeNormal(),Shade(K,.98+.06*Dir.Z));}for(int I=0;I<N;++I)Sew(M,Base+I,Base+I+1,Base+N+2+I,Base+N+1+I);
        for(double E:{-1.,1.}){const int Mid=M.Vertex(V(0,E*20.4,69),V(0,E,0),Shade(K,.92));for(int I=0;I<=N;++I)M.Vertex(M.Pos.IsValidIndex(Base)?V(-FMath::Cos(PI*I/N)*16.4,E*20.4,69+FMath::Sin(PI*I/N)*13):V::ZeroVector,V(0,E,0),Shade(K,.92));for(int I=0;I<N;++I)if(E<0)M.TriangleIndex(Mid,Mid+2+I,Mid+1+I);else M.TriangleIndex(Mid,Mid+1+I,Mid+2+I);}
        Seam(M,{V(-16.6,-20.4,69),V(-16.6,20.4,69)},-V::ForwardVector,1.4,Shade(K,.7));
    }
    const FFace F=SideOf(V(-15,-19,50),V(15,19,78),Front);Plaque(M,F,4,34,2.4,17,2,-.1,.8,.5,Shade(K,1.05));Plaque(M,F,8,30,11.4,15.2,1.2,.7,.9,.1,Ink);{const FSpot Lift(M,F.At(19,16.2,1),FRotator(14,0,0));Soft(M,V(-.4,0,-1.8),{1.2,23,4.4},Shade(K,.86),FRotator::ZeroRotator,.5);}Spark(M,F.At(19,6.4,.9),1.4,Steel);for(double Z:{4.6,8.4})Hinge(M,F.At(4,Z,.7),2.4,Shade(K,.7));
    Lathe(M,V(2,-19.6,66),{{1.8,-1.8,Steel},{1.8,1.8,Steel}},7);Soft(M,V(2,-20.6,73),{2.6,1.2,15},White,FRotator::ZeroRotator,.5);Soft(M,V(-2.4,-20.6,78.4),{8,1.2,6},Yellow,FRotator::ZeroRotator,.5);
}
void SurfBoard(Batch& M,V Foot,double Long,FRotator Lean,C K,C Stripe)
{
    // Stands along Z from its foot, flat side towards -X. Rails, a stringer, painted bands, three fins and the plug for the leash.
    const FSpot Spot(M,Foot,Lean);const FSkin Shell(M,ESurf::Plastic);const double W=Long*.125;const int Cuts=M.Detail?10:6;
    // Heights of the ribs; one that is there twice is where a painted band starts or ends.
    struct FRib{double T;C K;};const FRib Fine0[]={{0,K},{.03,K},{.08,K},{.13,K},{.13,Stripe},{.19,Stripe},{.19,K},{.30,K},{.42,K},{.54,K},{.66,K},{.76,K},{.8,K},{.8,Stripe},{.84,Stripe},{.84,K},{.9,K},{.95,K},{.985,K},{1,K}},Plain0[]={{0,K},{.08,K},{.3,K},{.54,K},{.8,K},{.95,K},{1,K}};const FRib* Ribs=M.Detail?Fine0:Plain0;const int Rows=(M.Detail?UE_ARRAY_COUNT(Fine0):UE_ARRAY_COUNT(Plain0))-1;
    auto Half=[&](double T){return W*(1.12*FMath::Pow(FMath::Sin(PI*FMath::Clamp(.02+T*.972,0.,1.)),.62)+.03);};auto Rock=[&](double T){return -FMath::Square(FMath::Max(0.,T-.62))*Long*.17-FMath::Square(FMath::Max(0.,.2-T))*Long*.12;};
    const int Base=M.Pos.Num();for(int R=0;R<=Rows;++R)for(int J=0;J<Cuts*2;++J)
    {
        const double T=Ribs[R].T,A=J*PI/Cuts,H=Half(T),Deep=W*.17*FMath::Min(1.,H/W+.15);const V N0(FMath::Cos(A)*3.4,FMath::Sin(A),R==0?-1.4:R==Rows?1.4:0);
        const C Tint=Ribs[R].K;M.Vertex(V(FMath::Sign(FMath::Cos(A))*FMath::Pow(FMath::Abs(FMath::Cos(A)),.7)*Deep+Rock(T),FMath::Sin(A)*H,T*Long),N0.GetSafeNormal(),Tint);
    }
    for(int R=0;R<Rows;++R)for(int J=0;J<Cuts*2;++J){const int A=Base+R*Cuts*2+J,B=Base+R*Cuts*2+(J+1)%(Cuts*2);M.TriangleIndex(A,B,B+Cuts*2);M.TriangleIndex(A,B+Cuts*2,A+Cuts*2);}
    for(int E:{0,Rows}){const double T=double(E)/Rows;const int Mid=M.Vertex(V(Rock(T),0,T*Long),V(0,0,E?1:-1),K);for(int J=0;J<Cuts*2;++J){const int A=Base+E*Cuts*2+J,B=Base+E*Cuts*2+(J+1)%(Cuts*2);if(E)M.TriangleIndex(Mid,A,B);else M.TriangleIndex(Mid,B,A);}}
    {TArray<V,TInlineAllocator<16>> Mid,Pin;for(int R=1;R<12;++R){const double T=R/12.;Mid.Add(V(-W*.17*FMath::Min(1.,Half(T)/W+.15)-.5+Rock(T),0,T*Long));}Seam(M,Mid,-V::ForwardVector,W*.34,Stripe);if(M.Detail)for(V& Q:Mid)Q.X-=.2;if(M.Detail)Seam(M,Mid,-V::ForwardVector,.8,Shade(K,.7));}
    for(double E:{-1.,0.,1.}){if(!M.Detail&&E!=0)continue;const V Q(W*.14+Rock(.09),E*W*.42,Long*(E==0?.06:.1));const int I=M.Pos.Num();for(double Side:{-1.,1.}){const V N0(0,Side,0);M.Vertex(Q+V(0,Side*.7,0),N0,Ink);M.Vertex(Q+V(0,Side*.7,W*.55),N0,Ink);M.Vertex(Q+V(W*.62,Side*.2,-W*.1),N0,Ink);M.Vertex(Q+V(W*.6,Side*.2,W*.02),N0,Ink);}Sew(M,I,I+1,I+3,I+2);Sew(M,I+4,I+5,I+7,I+6);}
}
void Hedge(Batch& M,V A,V B,double High,double Thick,int Seed)
{
    // Short clipped pieces, 46 x 24 x 34, turned and stretched so that no two look alike. See Hedge in IslandPlants.cpp.
    const double Len=(B-A).Size();const int N=FMath::Max(1,FMath::RoundToInt(Len/44));const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(B.Y-A.Y,B.X-A.X));
    for(int I=0;I<N;++I)Flora::Stamp(M,Flora::Key(Flora::EPlant::Hedge,2+int(Noise(I,3,Seed)*3.99),M.SeasonId),FTransform(FRotator(0,Yaw+(Noise(I,4,Seed)<.5?180:0),0),FMath::Lerp(A,B,(I+.5)/N),V((Len/N+2)/46.,Thick/24.*(.95+.10*Noise(I,1,Seed)),High/34.*(.95+.10*Noise(I,2,Seed)))),High>27&&M.Detail?0:1);
}
void Charger(Batch& M,V At,double Yaw,C K)
{
    // Post on a concrete foot, sloping screen, plug in its holster, the cable in a loop.
    const FSpot Spot(M,At,Yaw);{const FSkin Stone0(M,ESurf::Concrete);Stack(M,{{-16,16,-22,22,3,-8,Concrete},{-16,16,-22,22,3,3.4,Concrete},{-14.6,14.6,-20.6,20.6,3,4.6,Shade(Concrete,1.05)}});}
    const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-10,10,-15.6,15.6,5,4.4,Rubber0},{-10,10,-15.6,15.6,5,8,Rubber0},{-9,9,-15,15,5,8,White},{-9,9,-15,15,5,46,White},{-9,9,-15,15,5,46,Shade(K,.95)},{-9,9,-15,15,5,49,Shade(K,.95)},{-9,9,-15,15,5,49,White},{-9,9,-15,15,5,79,White},{-7,8,-13.4,13.4,4,82.4,White}});
    const FFace F=SideOf(V(-9,-15,0),V(9,15,82),Front);Plaque(M,F,4,26,52,75,2.4,-.1,1.2,.8,Ink);SignIcon(M,F,15,33,.4,17,9,K);Plaque(M,F,9,21,12,20,1.4,0,.5,.3,Shade(White,.86));Screws(M,F,6,24,10,44,.1,.8);
    for(double E:{-1.,1.})Louvres(M,SideOf(V(-9,-15,0),V(9,15,82),E<0?Left:Right),4,14,14,30,4,Shade(White,.92));
    // Holster and plug on the right, the cable hangs in a bight.
    Lathe(M,V(-4,16,52),{{3,-5,Rubber0},{4.4,-4,Rubber0},{4.8,3,Rubber0},{3.6,3.4,Shadow0}},10);Pipe(M,{V(-4,16,54),V(-4,17,59),V(-6,18.6,62),V(-9.6,19.4,62.4)},1.9,Shade(Rubber0,1.35),7);Soft(M,V(-11,19.4,62.4),{4,4.6,4.6},K,FRotator::ZeroRotator,1.4);
    Pipe(M,{V(-4,16.4,47),V(-3,20,38),V(-2,23,22),V(-1,24,14),V(1,24,11.6),V(3,24,15),V(3,21,30),V(3,16,40)},1.2,Rubber0,6);
    const FSkin Shine(M,ESurf::Glow);Plaque(M,F,6.4,23.6,58,72.6,1.2,1.2,1.5,.1,Shade(K,.8));for(int I=0;I<4;++I)PlateOn(M,F,8.4+I*3.6,11+I*3.6,60.4,63+I*2.2,1.7,White);
}
void BalconyLife(FSite& S,double W,double D,int Seed)
{
    Batch& M=S.M;const TGuardValue<int> Simple(M.Detail,0);const double H=W*.5;auto R=[&](int I){return Noise(I,Seed%997,41);};constexpr C Bright[]={Coral,Yellow,Teal,Azure,0xa98be6,0xff9ebb};const C K=Bright[int(R(1)*5.99)];
    switch(int(R(0)*8.99))
    {
    case 0:{const V A(8,-H+8,72),B(8,H-8,72);{const FSkin Wire(M,ESurf::Metal);Rod(M,A,B,1.3,Alu,3);}for(int I=0;I<3;++I)Garment(M,FMath::Lerp(A,B,(I+.5)/3.),I,I==1?Azure:I?White:K,0,.86);break;}
    case 1:for(int I=0;I<3;++I)PotPlant(M,V(D*.42,-H+14+I*(W-28)*.5,0),.78,I%2?White:0xc9785a,I%2?Bloom:Blades,Seed+I);break;
    case 2:SurfBoard(M,V(D-9,H-16,0),88,FRotator(-6,0,6),K,White);Garment(M,V(10,-H+22,70),3,Ink,0,1.2);{const FSkin Wire(M,ESurf::Metal);Rod(M,V(10,-H+4,71),V(10,-H+40,71),1.3,Alu,3);}break;
    case 3:{const FSpot Small(M,V(D*.5,0,0),0,.74);CafeTable(M,V(0,-6,0),White,1);CafeChair(M,V(2,42,0),80,K);break;}
    case 4:{const FSpot Small(M,V(D*.55,0,0),90,.66);EBike(M,V::ZeroVector,0,K);break;}
    case 5:StringLights(S,V(4,-H+3,70),V(4,H-3,70),7,6);{const FSpot Small(M,V(D*.52,-H*.2,0),72,.62);Lounger(M,V::ZeroVector,0,K);}break;
    case 6:Cat(M,V(D*.4,H*.3,0),R(3)*300,R(4)<.5?0xe6a04c:0x565c62,R(5)<.5);PotPlant(M,V(D*.5,-H+16,0),.95,White,Palm,Seed);break;
    case 7:for(int I=0;I<3;++I)Carton(M,V(D*.6,-H+20+I*15%30,I*20.),{26,26,19},I*13.);Bucket(M,V(D*.4,H-20,0),K,.8);break;
    default:{const FSkin Cloth0(M,ESurf::Cloth);Flap(M,V(-2.6,-H*.7,50),V(-2.6,H*.3,50),V(-2.6,H*.3,14),V(-2.6,-H*.7,14),K,.02,.3);}PotPlant(M,V(D*.45,H-16,0),.7,White,Shrub,Seed);break;
    }
}

// ---------------------------------------------------------------- holiday things

void Pool(Batch& M,V Lo,V Hi,double Round,C Rim)
{
    // Coping stones with their joints, a dark waterline of tiles, a gutter slit, a ladder in the big ones.
    const double Wide=Hi.X-Lo.X,Deep=Hi.Y-Lo.Y;
    {
        const FSkin Edge(M,ESurf::Tile);Loop(M,Lo,V(Hi.X,Hi.Y,Hi.Z-3),Round,-1,9,Shade(Rim,.86),Shade(Rim,.8));Loop(M,V(Lo.X,Lo.Y,Hi.Z-3),V(Hi.X,Hi.Y,Hi.Z),Round,.8,10.6,Shade(Rim,.95),Rim);Loop(M,V(Lo.X+9.4,Lo.Y+9.4,Hi.Z-9),V(Hi.X-9.4,Hi.Y-9.4,Hi.Z-3),FMath::Max(2.,Round-9.4),0,.6,0x2f8fb0,0x2f8fb0);
        const C Joint=Shade(Rim,.74);for(double E:{0.,1.}){const int N=FMath::Max(1,int((Wide-Round*2)/26)),K=FMath::Max(1,int((Deep-Round*2)/26));for(int I=0;I<=N;++I){const double X=Lo.X+Round+(Wide-Round*2)*I/N,Y=E?Hi.Y:Lo.Y,S=E?-1:1;Seam(M,{V(X,Y,Hi.Z+.15),V(X,Y+S*10.4,Hi.Z+.15)},V::UpVector,.8,Joint);}for(int I=0;I<=K;++I){const double Y=Lo.Y+Round+(Deep-Round*2)*I/K,X=E?Hi.X:Lo.X,S=E?-1:1;Seam(M,{V(X,Y,Hi.Z+.15),V(X+S*10.4,Y,Hi.Z+.15)},V::UpVector,.8,Joint);}}
    }
    {
        // Light shallows round the edge, deeper blue in the middle, soft rings of light on top.
        const FSkin Water(M,ESurf::Glow);const double X0=Lo.X+9,X1=Hi.X-9,Y0=Lo.Y+9,Y1=Hi.Y-9,R=FMath::Max(2.,Round-9),Z=Hi.Z-5,In=FMath::Min(Wide,Deep)*.2;Stack(M,{{X0,X1,Y0,Y1,R,Z-1,0x74dfe9},{X0,X1,Y0,Y1,R,Z,0x74dfe9},{X0+In*.4,X1-In*.4,Y0+In*.4,Y1-In*.4,R,Z+.05,0x4fcfe2},{X0+In,X1-In,Y0+In,Y1-In,R,Z+.1,0x3abfdb}});
        const int N=FMath::Clamp(int(Wide*Deep/2600),3,14);for(int I=0;I<N;++I){const V Q(FMath::Lerp(X0+12,X1-12,Noise(I,2,7)),FMath::Lerp(Y0+12,Y1-12,(I+.5)/N),Z+.4);TArray<V,TInlineAllocator<8>> Arc;const double A0=Noise(I,4,7)*6.28,Rw=5+Noise(I,5,7)*6;for(int J=0;J<=5;++J)Arc.Add(Q+Rad(A0+J*.38,Rw));Seam(M,Arc,V::UpVector,.9,0xc4f3f8);}
    }
    if(FMath::Max(Wide,Deep)>110&&M.Detail){const FSkin Rail0(M,ESurf::Metal);const bool Long=Deep>Wide;for(double E:{-7.,7.}){const V O=Long?V((Lo.X+Hi.X)*.5+E,Hi.Y,Hi.Z):V(Hi.X,(Lo.Y+Hi.Y)*.5+E,Hi.Z),D=Long?V(0,1,0):V(1,0,0);Lathe(M,O+D*2.6,{{2.4,0,Chrome},{2.4,.8,Chrome},{1.4,1,Chrome}},8);Pipe(M,{O+D*2.6,O+D*2.4+V(0,0,16),O-D*2+V(0,0,21),O-D*9+V(0,0,20),O-D*13+V(0,0,14),O-D*13-V(0,0,7)},1.2,Chrome,7);}}
}
void RubberRing(Batch& M,V At,double R,double Tube,C K,C K2,FRotator Turn)
{
    const FSpot Spot(M,At,Turn);const FSkin Shell(M,ESurf::Plastic);const int N=M.Detail?32:16,Q=M.Detail?10:6;const int Base=M.Pos.Num();
    for(int I=0;I<N;++I)for(int Copy=0;Copy<2;++Copy)for(int J=0;J<Q;++J)
    {
        const double A=(I+Copy)*2*PI/N,B=J*2*PI/Q;const V Out=Rad(A);M.Vertex(Out*(R+FMath::Cos(B)*Tube)+V(0,0,FMath::Sin(B)*Tube),Out*FMath::Cos(B)+V(0,0,FMath::Sin(B)),I*8/N%2?K2:K);
    }
    for(int I=0;I<N;++I)for(int J=0;J<Q;++J){const int A=Base+I*2*Q+J,B=Base+I*2*Q+(J+1)%Q;M.TriangleIndex(A,A+Q,B+Q);M.TriangleIndex(A,B+Q,B);}
    if(M.Detail){for(int I=0;I<4;++I){TArray<V,TInlineAllocator<8>> Rope;const double A0=(I*2+.5)*PI/4;for(int J=0;J<=5;++J)Rope.Add(Rad(A0+J*PI*.5/5,R+Tube*(1.02+.42*FMath::Sin(J*PI/5))));Pipe(M,Rope,Tube*.11,White,4);}Lathe(M,Rad(.2,R,Tube*.96),{{1.2,-.4,K},{1.2,1,K},{.6,1.2,White},{0,1.4,White}},7);}
}
void DomeTent(Batch& M,V At,double Yaw,double R,C K,C K2)
{
    // Panels between four bowed poles, sewn seams, a mud skirt, a rain hood on top, a door that is rolled aside, guy lines with pegs.
    const FSpot Spot(M,At,Yaw);const bool Fine=M.Detail>0&&R>30;const int N=Fine?36:12,Rows=Fine?9:5;
    auto Q=[&](double I,double J){const double A=I*2*PI/N+PI/12,B=J*PI*.5/Rows,Rib=1-.022*FMath::Abs(FMath::Sin(A*6-PI*.5))*FMath::Sin(B*2);return V(FMath::Cos(A)*FMath::Cos(B)*R*1.08*Rib,FMath::Sin(A)*FMath::Cos(B)*R*Rib,FMath::Pow(FMath::Sin(B),.92)*R*.82*Rib);};
    {
        const FSkin Cloth0(M,ESurf::Cloth);
        for(int I=0;I<N;++I)
        {
            const C T=I*12/N%3==1?K2:K;const int Base=M.Pos.Num();for(int J=0;J<=Rows;++J)for(int E=0;E<2;++E){const V P0=Q(I+E,J);M.Vertex(P0,(P0/V(1.17,1,.67)).GetSafeNormal(),Shade(T,.90+.13*P0.Z/R));}for(int J=0;J<Rows;++J)Sew(M,Base+J*2,Base+J*2+1,Base+J*2+3,Base+J*2+2);
        }
        if(Fine)
        {
            for(int I=0;I<12;++I){TArray<V,TInlineAllocator<12>> Rib;for(int J=0;J<Rows;++J)Rib.Add(Q(I*3,J)*1.006);if(I%3==0)Pipe(M,Rib,1.5,Shade(K,.72),6);else Seam(M,Rib,Q(I*3,Rows*.4),1.4,Shade(I%3==1?K:K2,.8));}
            Lathe(M,V::ZeroVector,{{R*1.12,.2,Shade(K,.5)},{R*1.09,1,Shade(K,.6)},{R*1.02,9,Shade(K,.62)},{R*1.0,9.4,Shade(K,.8)}},36,V(1.06,1,1));Lathe(M,V(0,0,R*.748),{{R*.42,0,Shade(K2,.8)},{R*.43,1.2,K2},{R*.3,R*.07,K2},{R*.1,R*.108,Shade(K2,1.05)},{0,R*.112,Shade(K2,1.05)}},18,V(1.08,1,1));
            for(double E:{-1.,1.}){const V O=Q(18+E*6.5,4)*1.01;Plaque(M,O+V(0,-7,-5),O+V(0,7,-5),O+V(0,5,6)*V(1,1,1)+V(0,0,0)-V(O.X*.06,0,0),O+V(0,-5,6)-V(O.X*.06,0,0),2,0,0,1,.5,Shade(K,.45),nullptr,O);}
        }
    }
    // Door: lit inside, the flap rolled to one side and tied, a zip around the opening.
    const int Arc=Fine?16:8;auto Door=[&](double A,double Out){return V(-R*(1.13-.26*FMath::Sin(A))-Out,-FMath::Cos(A)*R*.34,R*.03+FMath::Sin(A)*R*.56);};
    {const FSkin Shine(M,ESurf::Glow);const int I=M.Vertex(V(-R*1.12,0,R*.05),V(-1,0,.2).GetSafeNormal(),0xffd98f);for(int J=0;J<=Arc;++J)M.Vertex(Door(PI*J/Arc,0),V(-1,0,.4).GetSafeNormal(),0xf2b45c);for(int J=0;J<Arc;++J)M.TriangleIndex(I,I+1+J,I+2+J);}
    {const FSkin Cloth0(M,ESurf::Cloth);TArray<V,TInlineAllocator<20>> Hem;for(int J=0;J<=Arc;++J)Hem.Add(Door(PI*J/Arc,.8));Pipe(M,Hem,Fine?1.4:.8,K2,6);for(double E:{-1.,1.}){Worm(M,{{V(-R*1.13,E*R*.36,1),R*.05,K2},{V(-R*1.10,E*R*.34,R*.16),R*.052,Shade(K2,1.03)},{V(-R*1.03,E*R*.28,R*.34),R*.046,K2},{V(-R*.93,E*R*.1,R*.6),R*.024,K2}},Fine?10:6);if(Fine)Lathe(M,V(-R*1.085,E*R*.325,R*.2),{{R*.058,-1.2,White},{R*.058,1.2,White}},10);}}
    const FSkin Pole(M,ESurf::Plastic);for(int I:{1,4,7,10}){const V A=Q(I*N/12.,Rows*.4),B=V(A.X*1.55,A.Y*1.55,1);Rod(M,A,B,.6,0xf6e4b0,4);if(Fine){Rod(M,B+V(0,0,-5),B+(B-A).GetSafeNormal2D()*2+V(0,0,4),.9,Yellow,5);Soft(M,FMath::Lerp(A,B,.62),{3,2,3.4},Coral,FRotator::ZeroRotator,.6);}else Spark(M,B,3,Coral);}
}
void CampChair(Batch& M,V At,double Yaw,C K)
{
    // Crossed tubes with rubber feet, cloth that sags between them, a cup in the arm rest.
    const FSpot Spot(M,At,Yaw);Use(M,V(0,0,0),180,37,EUse::Chair);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Rod(M,V(-17,E*17,0),V(17,-E*17,40),1.5,Ink,6);Rod(M,V(17,E*17,0),V(-17,-E*17,40),1.5,Ink,6);Rod(M,V(-17,E*17,0),V(17,E*17,38),1.4,Ink,6);Rod(M,V(17,E*17,0),V(-17,E*17,38),1.4,Ink,6);Rod(M,V(15,E*17,0),V(25,E*17.4,80),1.5,Ink,6);Rod(M,V(-17,E*17,38),V(-18,E*19,51),1.5,Ink,6);for(double X:{-17.,17.})Lathe(M,V(X,E*17,0),{{3,0,Rubber0},{3,2.4,Rubber0},{2,3,Rubber0}},8);}}
    const FSkin Cloth0(M,ESurf::Cloth);const C Edge=Shade(K,.72);
    Sheet(M,5,6,[&](double S,double U){const double E=U*2-1;return V(-17+S*34,E*17,39.4-5.4*(1-E*E)*FMath::Sin(PI*(.15+S*.7))-S*2);},[&](double S,double U){return U<.01||U>.99?Edge:Shade(K,.97);},V::UpVector,1.4);
    Sheet(M,6,6,[&](double S,double U){const double E=U*2-1;return V(24.6-S*7.4+4*(1-E*E)*FMath::Sin(PI*(.2+S*.6)),E*17.4,80-S*42);},[&](double S,double U){return U<.01||U>.99?Edge:S>2./6&&S<3./6?Mix(K,White,.6):Shade(K,1.02);},-V::ForwardVector,1.4);
    for(double E:{-1.,1.})Sheet(M,3,3,[&](double S,double U){return V(-19+S*40,E*(16+U*7),51.6-2*FMath::Sin(PI*S));},[&](double S,double U){return Shade(K,.85);},V::UpVector,1.4);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(-10,20,44),{{3.4,0,Coral},{4,1,Coral},{4,10,Coral},{4,10,White},{3.2,10,White},{0,9,0x7a4a35}},9);}
}
void FireBowl(FSite& S,V At)
{
    // Steel bowl on three feet, split logs with pale ends, embers, flames that lean on each other.
    Batch& M=S.M;{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<3;++I)Pipe(M,{At+Rad(I*2.094,23,0),At+Rad(I*2.094,20,6),At+Rad(I*2.094,16,18)},2.2,Ink,7);Lathe(M,At,{{4,10,Ink},{12,11,Ink},{24,17,0x49545b},{33,26,0x4d575d},{35.4,29,0x59646b},{36.4,30.6,0x6d7980},{35,31.6,0x59646b},{32,30,Ink},{20,24,0x2a2f33},{0,22,0x2a2f33}},18);}
    {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<5;++I){const double A=I*PI*.4+.4;const V P0=At+Rad(A,23,29),P1=At+Rad(A+.3,3,47),D=(P1-P0).GetSafeNormal();Rod(M,P0,P1,4.4+Noise(I,1,5),Vary(0x7a5236,I,1,5,.1),9);const V Cap=P0-D*.2;Rod(M,Cap-D*.3,Cap+D*.4,3.7,0xe3bd86,9);}}
    const FSkin Fire(M,ESurf::Glow);for(int I=0;I<12;++I)M.Oval(At+Rad(I*2.4,3+Noise(I,1,9)*17,27),V(3.6,3.2,2.2),I%3?0xff7a2b:0xc2401d,5,3);for(int I=0;I<6;++I){const double A=I*2.4,Off=I?1:0;Worm(M,{{At+Rad(A,8*Off,27),I?4.:6.,0xff5a24},{At+Rad(A,10*Off,34),I?6.4:9.4,0xff6f2b},{At+Rad(A+.3,9*Off,44+I%2*6),I?4.6:8.,0xff9a2f},{At+Rad(A+.8,6*Off,I?54.+I*2:68.),I?2.:3.6,0xffc24a},{At+Rad(A+1.2,3*Off,I?64.+I*3:84.),.2,0xffe08a}},9);}
    S.Lamp(At+V(0,0,60),0xffa050,1.2);S.Vent(At+V(0,0,84),Smoke,.8);
}
void LifeguardTower(FSite& S,V At,double Yaw)
{
    Batch& M=S.M;const FSpot Spot(M,At,Yaw);constexpr double Z=104;
    {
        // Four raking legs with steel shoes, bolted crosses, a boarded deck on two beams.
        const FSkin Paint0(M,ESurf::Plastic);for(double X:{-1.,1.})for(double Y:{-1.,1.}){Rod(M,V(X*46,Y*46,-10),V(X*34,Y*34,Z),5,White,10);Lathe(M,V(X*45,Y*45,-6),{{9,-4,Concrete},{9,7,Concrete},{7.6,8.4,Concrete},{6.4,8.6,Steel},{6.2,13,Steel},{5.2,13.4,Steel}},10);}
        for(double E:{-1.,1.}){Rod(M,V(-44,E*44,14),V(34,E*35,Z-10),2.8,White,7);Rod(M,V(44,E*44,14),V(-34,E*35,Z-10),2.8,White,7);Rod(M,V(40,-E*40,40),V(40,E*40,40),2.8,White,7);Lathe(M,V(0,E*40,54),{{4,-3.4,Steel},{4,3.4,Steel},{0,4,Steel}},8);Soft(M,V(-6,E*34,Z-3),{108,6,7},Shade(White,.88),FRotator::ZeroRotator,1.4);}
        const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<9;++I)Soft(M,V(-55.6+I*12.4,0,Z+4.4),{11.4,100,7.4},Vary(Decking,I,2,9,.05),FRotator::ZeroRotator,1.2);
    }
    const FSkin Paint0(M,ESurf::Plastic);
    FMass Q(V(-22,-38,Z+8),V(40,38,Z+92),EWall::Render,Coral,White);Q.Round=5;Q.Holes[Front].Add({0,30,60,38,EHole::Open});Q.Holes[Left].Add({10,32,32,32,EHole::Window});Q.Holes[Right].Add({10,32,32,32,EHole::Window});const FBox Keep=S.Bulk;Raise(S,Q);S.Bulk=Keep;
    Face(M,V(26,38,Z+36),V(26,-38,Z+36),V(26,-38,Z+80),V(26,38,Z+80),Shade(Coral,.6));Stack(M,{{-50,46,-46,46,8,Z+91,Shade(White,.8)},{-53,49,-49,49,9,Z+92.6,Shade(White,.95)},{-53,49,-49,49,9,Z+98,White},{-49,45,-45,45,7,Z+100.4,White},{-49,45,-45,45,7,Z+100.4,Shade(Coral,1.05)},{-30,26,-26,26,6,Z+104,Coral}},true);{const FSkin Shine(M,ESurf::Glow);Loop(M,V(-52,-48,Z+89.6),V(48,48,Z+92),8,-4,8,LampWarm,LampWarm);}
    SignIcon(M,SideOf(V(-22,-38,Z+8),V(40,38,Z+92),Front),38,15,1.2,22,7,White);Railing(M,V(-58,-46,Z+8),V(-58,46,Z+8),34,White,3);for(double E:{-1.,1.})Railing(M,V(-58,E*46,Z+8),V(-24,E*46,Z+8),34,White,1);
    Stairs(M,V(-14,96,-4),V(-14,40,Z+4),34,Decking,White);RubberRing(M,V(-61,-22,Z+26),13,4.6,Coral,White,FRotator(90,0,0));Pipe(M,{V(-60,-22,Z+44),V(-63,-22,Z+44),V(-63.6,-22,Z+40)},1,Steel,5);
    Lathe(M,V(40,-38,Z+96),{{5,0,Steel},{5,3,Steel},{2.6,4,White},{2.2,70,White},{0,72,White}},9);Ball(M,V(40,-38,Z+169),V(3.4),Yellow,9,6);{const FSkin Cloth0(M,ESurf::Cloth);Sheet(M,6,8,[&](double A,double U){return V(40+FMath::Sin(U*7)*3*U,-36+U*48,Z+165-A*26-U*4);},[&](double A,double U){return A<.5?C(Yellow):C(Coral);},-V::ForwardVector,1,.1,.5);}
}
void BeanBag(Batch& M,V At,double Yaw,C K)
{
    // Six panels sewn together, a dent to sit in, piping, a loop to carry it by.
    Use(M,At,Yaw+180,24,EUse::Bean);const FSpot Spot(M,At,FRotator(-14,Yaw,0));const FSkin Cloth0(M,ESurf::Cloth);
    constexpr double R[]={17,27,31.4,31.4,28,22.6,16,8.4,2},H[]={-2,1.6,9,18,27.4,35.6,43,48.4,50.4};const int Cuts=M.Detail?30:12,Rows=8;const int Base=M.Pos.Num();
    auto On=[&](int J,double A){const double Belly=1-.055*FMath::Pow(FMath::Abs(FMath::Cos(A*3)),6.);double Rw=R[J]*Belly;V Q=V(FMath::Cos(A)*Rw*1.08,FMath::Sin(A)*Rw,H[J]);const double Dent=FMath::Max(0.,-FMath::Cos(A))*FMath::Exp(-FMath::Square((H[J]-29)/13));Q.X+=Dent*14;Q.Z-=Dent*7;return Q;};
    for(int J=0;J<=Rows;++J)for(int I=0;I<Cuts;++I){const double A=I*2*PI/Cuts,D=.12;const V Du=On(J,A+D)-On(J,A-D),Dv=On(FMath::Min(Rows,J+1),A)-On(FMath::Max(0,J-1),A);M.Vertex(On(J,A),V::CrossProduct(Du,Dv).GetSafeNormal(),Shade(K,.8+.03*J+(int(A*3/PI+.5)%2?.03:0)));}
    for(int J=0;J<Rows;++J)for(int I=0;I<Cuts;++I){const int A=Base+J*Cuts+I,B=Base+J*Cuts+(I+1)%Cuts;M.TriangleIndex(A,B,B+Cuts);M.TriangleIndex(A,B+Cuts,A+Cuts);}
    if(M.Detail)for(int I=0;I<6;++I){TArray<V,TInlineAllocator<10>> Rib;for(int J=1;J<=Rows;++J)Rib.Add(On(J,I*PI/3)*1.01);Pipe(M,Rib,.7,Shade(K,.7),4);}Lathe(M,V(0,0,50),{{2.6,-1,Shade(K,.7)},{2.8,1,Shade(K,.7)},{0,2.4,Shade(K,.8)}},8);Pipe(M,{V(6,-4,47),V(8,-2,52),V(8,2,52),V(6,4,47)},.9,Shade(K,.7),5);
}
// ---------------------------------------------------------------- workshop things

void Mannequin(Batch& M,V At,double Yaw,C Top,C Low)
{
    // Tailor's dummy: turned foot, waist and bust, collar, sleeves, a button line, a neck cap with its knob.
    const FSpot Spot(M,At,Yaw);{const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{15.4,0,Rubber0},{15.6,1,Ink},{14.6,2.4,Ink},{5,4.4,Ink},{2.6,6,Steel},{2.3,30,Steel},{3.4,30.4,Ink},{3.4,34,Ink},{2.3,34.4,Steel},{2.3,60,Steel}},14);}
    {const FSkin Cloth0(M,ESurf::Cloth);const V Flat(.7,1,1);Lathe(M,V(0,0,46),{{12,0,Shade(Low,.6)},{16,-.6,Shade(Low,.85)},{16.6,.4,Low},{17.4,12,Low},{16.6,24,Low},{12.6,33,Low},{12.4,33,Shade(Low,.7)},{12.6,35.4,Shade(Low,.7)},{13.4,34.4,Top},{13.2,38,Top},{14,46,Top},{16.8,58,Top},{16.6,66,Top},{14,73,Top},{8,78,Top},{6,79,Top},{6,79,Shade(Top,.8)},{6.4,81.4,Shade(Top,.8)},{5.4,81.6,Shade(Top,.8)}},16,Flat);Lathe(M,V(0,0,46),{{5.2,80,0xf0dcc4},{4.6,86,0xf0dcc4},{4.4,91,0xf0dcc4},{4.6,91,Panel},{4.2,93,Panel},{1.2,94,Panel},{1.8,97,Panel},{0,98.4,Panel}},12,Flat);
     for(double E:{-1.,1.}){Worm(M,{{V(0,E*10,118.6),5,Top},{V(0,E*15.6,115.6),6,Top},{V(-.6,E*20.6,109),6,Top},{V(-2,E*23.4,99),5.6,Top},{V(-2,E*23.4,99),5.8,Shade(Top,.82)},{V(-2.3,E*23.9,96.6),5.8,Shade(Top,.82)},{V(-2.3,E*23.8,97),.3,Shade(Top,.5)}},10);}}
    if(M.Detail){const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I){const double Z=84+I*9.6,R=(I==0?13.2:I==1?14.2:I==2?16.2:16.2)*.7;Spark(M,V(-R-.4,0,Z),1.1,White);}Seam(M,{V(-9.6,0,81),V(-10,0,92),V(-12,0,104),V(-11.8,0,112),V(-9,0,120)},-V::ForwardVector,.6,Shade(Top,.72));}
}
void SewingTable(Batch& M,V At,double Yaw,C Cloth)
{
    // Bench with a drawer and a treadle bar, the machine with its wheel, thread, needle plate and lamp, cloth running through.
    const FSpot Spot(M,At,Yaw);Use(M,V(40,0,0),180,61,EUse::Desk);{const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);Soft(M,V(0,0,58),{44,84,5},Panel,FRotator::ZeroRotator,1.2);Soft(M,V(6,26,51),{28,22,9},Shade(Panel,.9),FRotator::ZeroRotator,1);}
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-36.,36.}){Pipe(M,{V(-17,E,1.4),V(-15,E,54),V(-13,E,56)},1.7,White,6);Pipe(M,{V(17,E,1.4),V(15,E,54),V(13,E,56)},1.7,White,6);Rod(M,V(-16,E,10),V(16,E,10),1.2,White,5);for(double X:{-17.,17.})Lathe(M,V(X,E,0),{{2.6,0,Rubber0},{2.6,2,Rubber0}},7);}Rod(M,V(0,-36,10),V(0,36,10),1.2,White,5);Soft(M,V(6,-6,5),{20,26,2},Steel,FRotator(8,0,0),.6);Spark(M,V(20.6,26,51),1.4,Steel);}
    {
        const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-8,12,-33,13,3,60.6,Shade(White,.8)},{-8,12,-33,13,3,65.6,White},{-7,11,-32,12,2.4,67,White}});Stack(M,{{-4,8,2,14,3,66,White},{-4,8,2,14,3,84,White}});
        {const FSpot Arm(M,V(2,0,89),FRotator(0,0,-90));Stack(M,{{-7,6,-6,6,4,-14,Shade(White,.92)},{-7,6.6,-6.6,6.6,4.4,-12.6,White},{-6.6,6,-5.4,5.4,4,14,White},{-6.6,6,-5.8,5.8,4,28,White},{-7,6.4,-6.2,6.2,4,33,White},{-6,5.4,-5.2,5.2,3,34.6,White}},true);}
        Soft(M,V(2,-29,80),{8,7.4,12},Pale,FRotator::ZeroRotator,1.6);Rod(M,V(1,-29,66.8),V(1,-29,75),.7,Chrome,5);Soft(M,V(1,-29,67.6),{4,3,.9},Chrome,FRotator::ZeroRotator,.3);{const FSpot Hand(M,V(2,15.4,88),FRotator(0,0,-90));Lathe(M,V::ZeroVector,{{0,-1,Steel},{8.4,-1,Coral},{9,.2,Coral},{9,2.4,Coral},{8,3.4,Coral},{4,2.4,Shade(Coral,.85)},{2,4,Chrome},{0,4.2,Chrome}},16);}
        Lathe(M,V(2,-2,94.6),{{3.6,0,White},{3.6,.8,White},{2.8,1,Yellow},{2.8,8,Yellow},{3.6,8.2,White},{3.6,9,White},{.8,9,Steel},{.6,12,Steel},{0,12.4,Steel}},10);Pipe(M,{V(2,-2,103),V(1,-14,99.6),V(-4,-27,97),V(-3,-29,86)},.25,Yellow,3);Plaque(M,V(-4.6,4,68),V(-4.6,12,68),V(-4.6,12,82),V(-4.6,4,82),2,0,0,.5,.3,Shade(Coral,1.05),nullptr,-V::ForwardVector);
    }
    const FSkin Cloth0(M,ESurf::Cloth);Sheet(M,8,6,[&](double S,double U){const double X=16-S*42;const double Z=S<.93?67.6+FMath::Sin(S*9+U*4)*.7-(S<.25||S>.72?4.6:0):60;return V(X,-44+U*30+S*3,Z);},[&](double S,double U){return Shade(Cloth,1-.04*FMath::Sin(S*9));},V::UpVector,.7);Sheet(M,6,8,[&](double S,double U){return V(-25-FMath::Sin(U*14)*1.6*S-S*1.5,-41+U*30,62-S*36);},[&](double S,double U){return S>5./6?C(Mix(Cloth,White,.6)):Shade(Cloth,1.-S*.06);},-V::ForwardVector,.8,.02,.25);
    for(int I=0;I<3;++I)Stack(M,{{-7,19,23.6+I*.6,44.6-I*.5,2.4,60.8+I*3.4,Shade(I==1?C(White):Cloth,.8)},{-8,20,22.6+I*.6,45.6-I*.5,3,62.4+I*3.4,I==1?C(White):Shade(Cloth,.92)},{-7,19,23.6+I*.6,44.6-I*.5,2.4,64.1+I*3.4,I==1?C(White):Shade(Cloth,.96)}});
}
void ClothRail(Batch& M,V At,double Yaw,double Long,int Seed)
{
    // Rail on castors, hangers with their hooks, shirts of different sizes, a shelf for shoes below.
    const FSpot Spot(M,At,Yaw);const double H=Long*.5;
    {
        const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Rod(M,V(0,E*H,8),V(0,E*H,111),1.9,Ink,8);Rod(M,V(-20,E*H,7),V(20,E*H,7),1.9,Ink,8);for(double X:{-20.,20.}){Ball(M,V(X,E*H,7),V(2.4),Rubber0,7,5);Rod(M,V(X,E*H-1.2,2.6),V(X,E*H+1.2,2.6),2.6,Rubber0,9);}Ball(M,V(0,E*H,111),V(2.8),Chrome,9,6);Rod(M,V(0,E*H,28),V(E*0.,E*(H-14),9),1.2,Ink,5);}Rod(M,V(0,-H,111),V(0,H,111),1.7,Chrome,8);for(double X:{-9.,0.,9.})Rod(M,V(X,-H,9),V(X,H,9),1,Ink,5);
    }
    constexpr C Dye[]={Coral,White,Teal,Yellow,Azure,0xff9ebb,0xa98be6,Ink};const int N=FMath::Max(3,int(Long/(M.Detail?19:27)));
    for(int I=0;I<N;++I)
    {
        const double Y=-H+Long*(I+.5)/N,Turn=62+(Noise(I,4,Seed)-.5)*24;const FSpot Own(M,V(0,Y,105),Turn);{const FSkin Metal0(M,ESurf::Metal);Pipe(M,{V(0,0,0),V(0,0,4),V(0,2,7),V(0,0,8.6),V(0,-1.6,7)},.5,Chrome,4);const FSkin Wood0(M,ESurf::Wood);for(double E:{-1.,1.})Rod(M,V(0,0,0),V(0,E*15,-4),1,0xd9b27a,5);}
        const TGuardValue<int> Bare(M.Detail,0);Garment(M,V(0,0,-1),0,Dye[int(Noise(I,3,Seed)*7.99)],0,1.3+Noise(I,5,Seed)*.2);
    }
    if(M.Detail){const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<int(Long/34);++I)for(double E:{-3.6,3.6}){const V Q(-2,-H+20+I*30+E,10);Worm(M,{{Q+V(9,0,3.4),2.6,Dye[(I*3+Seed)%7]},{Q+V(2,0,2.8),2.4,Dye[(I*3+Seed)%7]},{Q+V(-7,0,2.4),2.7,Dye[(I*3+Seed)%7]},{Q+V(-9.6,0,2),.3,White}},7);}}
}
void FabricRolls(Batch& M,V At,double Yaw,int Count,int Seed)
{
    // Rolls standing in a slatted bin: card core, the loose end of each cloth.
    const FSpot Spot(M,At,Yaw);const double W=Count*17.+8;{const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(double E:{-1.,1.}){for(int I=0;I<3;++I)Soft(M,V(E*18,0,6+I*11),{2.4,W,9.4},Vary(Panel,I,int(E)+2,Seed,.05),FRotator::ZeroRotator,.8);for(double X:{-1.,1.})Soft(M,V(X*16,E*(W*.5-2),17),{4,4,35},Shade(Panel,.86),FRotator::ZeroRotator,1);for(int I=0;I<3;++I)Soft(M,V(0,E*(W*.5-.6),6+I*11),{34,2,9.4},Vary(Panel,I,int(E)+5,Seed,.05),FRotator::ZeroRotator,.8);}Soft(M,V(0,0,2),{34,W-3,3},Shade(Panel,.7));}
    const FSkin Cloth0(M,ESurf::Cloth);constexpr C Dye[]={Coral,Teal,Yellow,Azure,0xa98be6,0xff9ebb,White};
    for(int I=0;I<Count;++I)
    {
        const C K=Dye[int(Noise(I,5,Seed)*6.99)];const V A(3,-W*.5+12+I*17.,4),B=A+V(8+Noise(I,6,Seed)*8,(Noise(I,7,Seed)-.5)*8,90+Noise(I,8,Seed)*26),D=(B-A).GetSafeNormal();const double R=6.4+Noise(I,9,Seed)*1.8;
        Worm(M,{{A,R-.6,K},{B-D*.8,R,K},{B,R-.6,Shade(K,1.05)},{B,R-.6,Shade(K,.9)},{B,3,Shade(K,.8)}},12);Rod(M,B-D*2,B+D*2.6,2.8,0xe0c9a4,8);Seam(M,{A+V(-R-.2,2,12),B+V(-R-.3,2,-1)},-V::ForwardVector,1.3,Shade(K,.74));if(I%2)for(double T:{.62,.72})Lathe(M,FMath::Lerp(A,B,T),{{R+.4,-1.2,Mix(K,White,.6)},{R+.4,1.2,Mix(K,White,.6)}},12);
    }
}
void Vat(Batch& M,V At,double R,double High)
{
    // Steel tank with dished ends, weld seams, a cooling jacket, a manhole with its wheel, gauge, tap and vent pipe.
    const double Z0=At.Z+18,Dome=FMath::Min(R*.34,10.);const FSkin Steel0(M,ESurf::Metal);const V O(At.X,At.Y,Z0);
    for(int I=0;I<4;++I){const double A=I*PI*.5+.5;Pipe(M,{At+Rad(A,R*.86,0),At+Rad(A,R*.86,16),At+Rad(A,R*.9,24)},2.2,Steel,7);Lathe(M,At+Rad(A,R*.86),{{4.4,0,Steel},{4.4,1.2,Alu},{2.6,2.2,Alu}},9);}
    const C Skin0=0xdfe6e8,Lit=0xeef2f3;Lathe(M,O,{{0,-2,Steel},{R*.5,0,Steel},{R*.86,4,Alu},{R,11,Alu},{R,12,Skin0},{R+.5,12.2,Shade(Alu,.8)},{R+.5,13.4,Shade(Alu,.8)},{R,13.6,Skin0},{R,High*.3,Skin0},{R+1.4,High*.3+1,Skin0},{R+1.4,High*.72-1,Skin0},{R,High*.72,Skin0},{R,High-12,Skin0},{R+.5,High-11.8,Shade(Alu,.8)},{R+.5,High-10.6,Shade(Alu,.8)},{R,High-10.4,Lit},{R*.94,High-6,Lit},{R*.72,High-6+Dome*.7,Lit},{R*.34,High-6+Dome,Lit},{0,High-6+Dome*1.05,Lit}},20);
    if(M.Detail){const int N=Rounded(M,R,18)/2;for(int J=0;J<2;++J)for(int I=0;I<N;++I){const double A=(I+J*.5)*2*PI/N;const V D=Rad(A);Lathe(M,O+D*(R+1.3)+V(0,0,High*(.42+.17*J)),{{1.3,-.1,Shade(Alu,.86)},{0,.4,Shade(Alu,.7)}},6);}}
    // Lid with four clamps and a hand wheel.
    const V Top=O+V(0,0,High-6+Dome*.86);Lathe(M,Top+V(R*.3,0,-1),{{R*.36,-3,Alu},{R*.38,2,Alu},{R*.34,3.4,Lit},{0,4.6,Lit}},14);Rod(M,Top+V(R*.3,0,3),Top+V(R*.3,0,7),1.1,Steel,6);{const FSpot Turn(M,Top+V(R*.3,0,7.6));const int K0=12;TArray<V,TInlineAllocator<16>> Rim;for(int I=0;I<=K0;++I)Rim.Add(Rad(I*2*PI/K0,R*.2));Pipe(M,Rim,.9,Azure,5);for(int I=0;I<3;++I)Rod(M,V::ZeroVector,Rad(I*2.094,R*.2),.7,Azure,4);}
    Pipe(M,{Top+V(-R*.5,0,-3),Top+V(-R*.5,0,13),Top+V(-R*.62,0,17.4),Top+V(-R*1.12,0,17),Top+V(-R*1.22,0,12),Top+V(-R*1.22,0,-High*.5)},2,Alu,8);for(double Q:{-1.,9.})Lathe(M,Top+V(-R*.5,0,Q),{{3.6,-.9,Steel},{3.6,.9,Steel}},9);
    // Tap at the foot, gauge at eye level.
    const V Side=O+V(-R,R*.3,8);Rod(M,Side+V(3,0,0),Side+V(-6,0,0),1.8,Alu,8);Rod(M,Side+V(-6,0,1),Side+V(-6,0,-6),1.6,Alu,8);Rod(M,Side+V(-4,0,1),Side+V(-4,0,4),.8,Steel,5);Soft(M,Side+V(-4,0,4.6),{1.6,7,1.4},Coral,FRotator::ZeroRotator,.5);
    {const FSkin Shell(M,ESurf::Plastic);const V G0=O+V(-R-1.6,-R*.16,High*.6);Plaque(M,G0+V(0,-4,-4),G0+V(0,4,-4),G0+V(0,4,4),G0+V(0,-4,4),4,0,-1,1,.5,White,nullptr,-V::ForwardVector);}const FSkin Dial(M,ESurf::Glow);Spark(M,O+V(-R-2.8,-R*.16,High*.6),1.9,0x7fe08a);
}
void CheeseWheel(Batch& M,V At,double R,double High,C K)
{
    const FSkin Skin0(M,ESurf::Paint);Lathe(M,At,{{R*.86,0,Shade(K,.74)},{R*.96,High*.08,Shade(K,.9)},{R,High*.24,K},{R*1.01,High*.5,K},{R,High*.76,K},{R*.96,High*.92,Shade(K,1.04)},{R*.86,High,Shade(K,1.08)},{R*.6,High,Shade(K,1.1)},{R*.58,High-.2,Shade(K,.94)},{R*.55,High,Shade(K,1.1)},{0,High,Shade(K,1.12)}},20);
}
void MilkCan(Batch& M,V At,double Size)
{
    // Foot ring, shoulder with a weld, grips, a mushroom lid on its chain.
    const FSpot Spot(M,At,0,Size);const FSkin Steel0(M,ESurf::Metal);constexpr C Body=0xd8e0e3;Lathe(M,V::ZeroVector,{{16,0,Steel},{18,0,Steel},{18.2,3.4,Shade(Alu,.86)},{17.4,4,Shade(Alu,.7)},{18,5,Alu},{18,17,Body},{18.7,17.6,Alu},{18.7,19,Alu},{18,19.6,Body},{18,36,Body},{18.6,36.6,Alu},{18.6,38,Alu},{17.4,39.4,Body},{14.6,45,Body},{11.4,49.4,Body},{10.4,51,Alu},{10.4,58,Alu},{11.6,58.6,Alu},{11.6,60,Shade(Steel,.8)},{12.8,60.4,Alu},{13.6,61.6,Alu},{13.6,64.4,Alu},{11.6,66.6,Body},{5,68,Body},{4,68,Steel},{4,70.4,Steel},{0,71,Alu}},18);
    for(double E:{-1.,1.}){Pipe(M,{V(0,E*11,55),V(0,E*16,56),V(0,E*20,52),V(0,E*20,45),V(0,E*17,41)},1.4,Steel,6);Lathe(M,V(0,E*17,41),{{2.4,-1.6,Steel},{2.4,1.6,Steel}},7);}if(M.Detail)Cord(M,V(-13,3,62),V(-8,14,53),3,.45,Steel,4);
}
void Sack(Batch& M,V At,double Yaw,double Size,C Band)
{
    // Filled bag: flat below, round shoulders, creases near the sewn ends, a printed band and a badge.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Cloth0(M,ESurf::Cloth);struct FRow{double T;bool Belt;};constexpr FRow Rows0[]={{0,false},{.05,false},{.13,false},{.24,false},{.34,false},{.40,false},{.40,true},{.5,true},{.60,true},{.60,false},{.66,false},{.76,false},{.87,false},{.95,false},{1,false}};constexpr int Nx=UE_ARRAY_COUNT(Rows0)-1;const int Ny=M.Detail?12:8;const int Base=M.Pos.Num();constexpr C Cream=0xfff3dc;
    auto On=[&](double T,double A){const double E=T*2-1,End=FMath::Pow(1-FMath::Pow(FMath::Abs(E),5.),.5),H=(3.4+15*End)*.5*(1+.05*FMath::Sin(E*11+A*2)),W=15.6-1.4*(1-End)+.5*FMath::Sin(E*7);const double Cs=FMath::Cos(A),Sn=FMath::Sin(A);return V(E*23.4,FMath::Sign(Cs)*FMath::Pow(FMath::Abs(Cs),.62)*W,H+FMath::Sign(Sn)*FMath::Pow(FMath::Abs(Sn),.72)*H);};
    for(int I=0;I<=Nx;++I)for(int J=0;J<Ny;++J){const double T=Rows0[I].T,A=J*2*PI/Ny,E=.05;const V Du=On(FMath::Min(1.,T+E),A)-On(FMath::Max(0.,T-E),A),Dv=On(T,A+.2)-On(T,A-.2);const bool Belt=Rows0[I].Belt;M.Vertex(On(T,A),V::CrossProduct(Dv,Du).GetSafeNormal(),Belt?Band:Shade(Cream,.94+.06*FMath::Sin(A)));}
    for(int I=0;I<Nx;++I)for(int J=0;J<Ny;++J){const int A=Base+I*Ny+J,B=Base+I*Ny+(J+1)%Ny;M.TriangleIndex(A,B,B+Ny);M.TriangleIndex(A,B+Ny,A+Ny);}
    for(double E:{-1.,1.}){Soft(M,V(E*25,0,2.2),{5.4,29,1.7},0xf0dfbd,FRotator(E*8,0,0),.6);if(M.Detail)Seam(M,{V(E*24.6,-13.6,3.5),V(E*24.6,13.6,3.5)},V::UpVector,.7,0xc9774f);}
    if(M.Detail){const V Q(0,0,18.5);Plaque(M,Q+V(-3.4,-6,0),Q+V(3.4,-6,0),Q+V(3.4,6,0),Q+V(-3.4,6,0),2.4,0,-.4,.35,.1,White,nullptr,V::UpVector);}
}
void PalletStack(Batch& M,V At,double Yaw,int Layers,int What,int Seed)
{
    const FSpot Spot(M,At,Yaw);Pallet(M,V::ZeroVector,0);constexpr double Z=13.8;
    if(What==1){for(int L=0;L<Layers;++L)for(int I=0;I<4;++I){const bool Cross=L%2==1;const V Q=Cross?V((I/2-.5)*36,(I%2-.5)*50,0):V((I%2-.5)*50,(I/2-.5)*36,0);Sack(M,Q+V((Noise(I,L,Seed)-.5)*4,(Noise(L,I,Seed)-.5)*4,Z+L*16.),(Cross?90:0)+(Noise(I,L,Seed+7)-.5)*7+(Noise(I,L,Seed+8)<.5?180:0),1,Azure);}return;}
    if(What==2)
    {
        // Tins with rolled rims, a label with a picture, lids only where they show.
        const FSkin Shell(M,ESurf::Plastic);for(int L=0;L<Layers;++L)for(int I=0;I<9;++I){const C K=(I+L/3)%2?Coral:Yellow;const V Q((I%3-1)*30.4,(I/3-1)*30.4,Z+L*30.);if(M.Detail)Lathe(M,Q,{{13.8,0,Shade(Alu,.7)},{14.6,.6,Alu},{14.6,1.6,Alu},{14,2.4,Alu},{14,4,K},{14,4.4,K},{14,10,K},{14,10,White},{14,19,White},{14,19,K},{14,25.6,K},{14,25.6,Alu},{14.6,27.6,Alu},{14.6,28.8,Chrome},{13.6,29,Chrome},{13.2,28,Shade(Alu,.9)},{0,28,0xe4eaec}},12);else Lathe(M,Q,{{14,0,K},{14,29,K},{0,29,0xe4eaec}},8);if(M.Detail&&I%3==0)Plaque(M,Q+V(-14.1,-3.4,11),Q+V(-14.1,3.4,11),Q+V(-14.1,3.4,18),Q+V(-14.1,-3.4,18),3.4,0,-.4,.5,.1,K,nullptr,-V::ForwardVector);}
        return;
    }
    for(int L=0;L<Layers;++L)for(int I=0;I<4;++I)if(L<Layers-1||Noise(I,L,Seed)>.3)Carton(M,V((I%2-.5)*46,(I/2-.5)*46,Z+L*33.4),{44,44,33},(Noise(I,L,Seed+2)-.5)*5+(Noise(I,L,Seed+5)>.6?180:0),Noise(I,L,Seed+3)>.7?0xe6bf8a:0xcf9f66);
}
void PlankStack(Batch& M,V At,double Yaw,double Long,int Rows,int Seed)
{
    // Boards of uneven length on bearers, thin sticks between the layers, two straps, coloured ends.
    const FSpot Spot(M,At,Yaw);constexpr C Tones[]={0xe0b478,0xd49a5b,0xecc894,0xc58a4c};const double Top=8.4+Rows*9.;
    {const FSkin Wood0(M,ESurf::Wood,0,V::ForwardVector);for(double E:{-.32,.32}){Soft(M,V(0,E*Long,4),{74,10,9},0x8a6238,FRotator::ZeroRotator,1);if(M.Detail)for(int R=1;R<Rows;++R)Soft(M,V(0,E*Long*.86,8.5+R*9.-.5),{71,4,1.4},0xb58a55,FRotator::ZeroRotator,.3);}}
    const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int R=0;R<Rows;++R)for(int I=0;I<4;++I){const double L=Long*(1-.09*Noise(I,R,Seed+9)),Y=(Noise(I,R,Seed)-.5)*14;const C K=Tones[int(Noise(I,R,Seed+4)*3.99)];Soft(M,V((I-1.5)*18.,Y,12.6+R*9.),{16.4,L,7.2},K,FRotator(0,(Noise(I,R,Seed+6)-.5)*.8,0),.7);if(M.Detail)for(double E:{-1.,1.}){const V Q((I-1.5)*18.,Y+E*(L*.5+.12),12.6+R*9.);Plaque(M,Q+V(-7.4,0,-2.8),Q+V(7.4,0,-2.8),Q+V(7.4,0,2.8),Q+V(-7.4,0,2.8),.6,0,0,.1,.05,Mix(K,0xf6dfb4,.5),nullptr,V(0,E,0));}}
    if(M.Detail&&Rows>1){const FSkin Shell(M,ESurf::Plastic);for(double E:{-.2,.2}){const double Y=E*Long;for(double X:{-1.,1.})Seam(M,{V(X*36.4,Y,9),V(X*36.4,Y,Top+.6)},V(X,0,0),3,Azure);Seam(M,{V(-36.4,Y,Top+.8),V(36.4,Y,Top+.8)},V::UpVector,3,Azure);Soft(M,V(-12,Y,Top+1.4),{7,5,2},Steel,FRotator::ZeroRotator,.6);}}
}
void Workbench(Batch& M,V At,double Yaw,int Seed)
{
    // Thick top of glued boards, dovetailed apron, a vice with its screw, plane, drill, saw on a peg, shavings.
    const FSpot Spot(M,At,Yaw);Use(M,V(42,0,0),180,62,EUse::Desk);
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<4;++I)Soft(M,V(-17.2+I*11.5,0,58),{11.3,104,8},Vary(0xe0b478,I,1,Seed,.06),FRotator::ZeroRotator,.8);for(double X:{-17.,17.})Soft(M,V(X,0,49),{4,84,9},0xd49a5b,FRotator::ZeroRotator,1);for(int I=0;I<3;++I)Soft(M,V(-12+I*12,0,16),{11.4,88,3.6},Vary(0xd49a5b,I,2,Seed,.06),FRotator::ZeroRotator,.8);Soft(M,V(-6,-14,64.4),{12,70,3.6},0xecc894,FRotator(0,8,0),.7);Soft(M,V(-1,-20,21),{22,34,7},0xecc894,FRotator(0,5,0),1);}
    {const FSkin Wood0(M,ESurf::Wood);for(double X:{-17.,17.})for(double E:{-44.,44.})Soft(M,V(X,E,27),{7.6,7.6,54},0xc58a4c,FRotator::ZeroRotator,1.2);for(double E:{-44.,44.})Soft(M,V(0,E,14),{34,4,7},0xc58a4c,FRotator::ZeroRotator,1);}
    {
        const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-24.4,36,58),{4,20,11},Azure,FRotator::ZeroRotator,1.6);Soft(M,V(-30,36,58.4),{4,20,10},Azure,FRotator::ZeroRotator,1.6);{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(-22,36,56),V(-38,36,56),1.6,Steel,8);Rod(M,V(-37.4,30,56),V(-37.4,42,56),.9,Chrome,6);for(double E:{29.,43.})Rod(M,V(-22,E,55),V(-31,E,55),.9,Chrome,5);}
        // Cordless drill lying on its side.
        const FSpot Tool(M,V(8,24,66),FRotator(0,24,0));Worm(M,{{V(0,-2,0),4.6,Yellow},{V(0,8,0),4.8,Yellow},{V(0,11,0),4,Rubber0}},10);Worm(M,{{V(0,-2,0),4.4,Rubber0},{V(0,-6,0),3,Rubber0},{V(0,-9,0),1.8,Steel},{V(0,-10,0),.8,Chrome},{V(0,-17,0),.7,Chrome}},8);Soft(M,V(9,6,-1),{14,6.4,5.4},Shade(Yellow,.92),FRotator(0,-8,0),1.8);Soft(M,V(17,5,-1),{7,10,6.4},Rubber0,FRotator(0,-8,0),1.4);
    }
    {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<9;++I){const V Q(2+Noise(I,1,Seed)*18,-44+Noise(I,2,Seed)*58,62.4);Pipe(M,{Q,Q+V(2,1,1.2),Q+V(3,3,.4),Q+V(2,4.4,1.4)},.7,0xf4dcae,4);}Soft(M,V(14,-36,64.4),{7,22,5},0xb9793f,FRotator(0,-6,0),1.6);Soft(M,V(14,-30,68.4),{3,7,5},0x8a5a30,FRotator(-14,0,0),1.2);}
}

// ---------------------------------------------------------------- farm things

void BeeHive(Batch& M,V At,double Yaw,int Boxes,C K,C Lid)
{
    // Boxes with finger joints and hand holds, a landing board, a tin roof with folded edges, a brick on top.
    const FSpot Spot(M,At,Yaw);{const FSkin Metal0(M,ESurf::Metal);for(double X:{-17.,17.})for(double E:{-15.,15.}){Rod(M,V(X,E,-4),V(X,E,18),1.8,Steel,7);Lathe(M,V(X,E,0),{{3.6,-2,Concrete},{3.6,1.6,Concrete},{2,2,Concrete}},8);}for(double E:{-15.,15.})Rod(M,V(-17,E,17),V(17,E,17),1.4,Steel,5);}
    {
        const FSkin Paint0(M,ESurf::Paint);Soft(M,V(0,0,20.4),{45,41,4},0xe0c49a,FRotator::ZeroRotator,.9);Soft(M,V(-27,0,19.4),{16,30,2},0xe0c49a,FRotator(-10,0,0),.6);for(double E:{-9.,9.})Rod(M,V(-21,E,17),V(-32,E,16.4),1,0xb58a55,5);
        for(int I=0;I<Boxes;++I)
        {
            const double Z=22.6+I*25.;const C T=I%2?C(White):K;Soft(M,V(0,0,Z+12),{42,38,23.6},T,FRotator::ZeroRotator,1);const FFace F=SideOf(V(-21,-19,Z),V(21,19,Z+24),Front);
            if(M.Detail)for(int J=0;J<4;++J)for(double A:{0.,38.})PlateOn(M,F,FMath::Clamp(A-2.2,.8,40.),FMath::Clamp(A+2.2,-2.,37.2),2.4+J*5.6,5.2+J*5.6,.15,Shade(T,.8));Plaque(M,F,12,26,12.6,16.6,1.9,0,.2,.1,Shade(T,.5));Soft(M,F.At(19,17.4,.8),{2,16,1.6},Shade(T,.92),FRotator::ZeroRotator,.5);for(int D:{Left,Right})Plaque(M,SideOf(V(-21,-19,Z),V(21,19,Z+24),D),14,28,12.6,16.6,1.9,0,.2,.1,Shade(T,.5));
        }
        Plaque(M,SideOf(V(-21,-19,22.6),V(21,19,46),Front),7,31,.6,3.8,.6,0,.3,.1,Ink);
    }
    const FSkin Metal0(M,ESurf::Metal);const double Z=22.6+Boxes*25.;Stack(M,{{-23.4,23.4,-21.4,21.4,1.6,Z-3.4,Shade(Lid,.7)},{-23.6,23.6,-21.6,21.6,1.8,Z-3,Shade(Lid,.9)},{-23.6,23.6,-21.6,21.6,1.8,Z+3,Lid},{-22.6,22.6,-20.6,20.6,1.6,Z+3.8,Shade(Lid,1.05)}},true);if(M.Detail)for(double X:{-8.,8.})Seam(M,{V(X,-21,Z+4),V(X,21,Z+4)},V::UpVector,1,Shade(Lid,.8));{const FSkin Stone0(M,ESurf::Concrete);Soft(M,V(5,3,Z+6.4),{15,8,5.4},0xc26a4c,FRotator(0,24,0),.8);}
    if(M.Detail){const FSkin Fuzz(M,ESurf::Fur);for(int I=0;I<4;++I){const V Q(-24-Noise(I,1,Boxes)*9,(Noise(I,2,Boxes)-.5)*22,21.4+(I==3?14:0));M.Oval(Q,V(1.5,1,1),0xf0b429,5,3);M.Oval(Q+V(1.2,0,.1),V(.9,.8,.8),Ink,4,3);}}
}
void HayBale(Batch& M,V At,double Yaw,double Size)
{
    // Round bale lying on its side: a flat where it rests, the spiral at both ends, twine cutting in, loose straws.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Straw(M,ESurf::Cloth);constexpr C Hay=0xe6c878,Pale0=0xf2dc9c,Deep=0xc9a44e;const FSpot Lie(M,V(0,0,27),FRotator(0,0,90));constexpr int N=24;const int Seg=M.Detail?N:12;
    struct FRing{double R,Z;C K;};const FRing T[]={{25,-24,Shade(Hay,.9)},{27.6,-22,Hay},{28,-11.6,Hay},{27,-10.4,Shade(Hay,.8)},{27,-9.6,Shade(Hay,.8)},{28.2,-8.4,Hay},{28.4,0,Mix(Hay,Pale0,.4)},{28.2,8.4,Hay},{27,9.6,Shade(Hay,.8)},{27,10.4,Shade(Hay,.8)},{28,11.6,Hay},{27.6,22,Hay},{25,24,Shade(Hay,.9)}};constexpr int Rows=UE_ARRAY_COUNT(T);const int Base=M.Pos.Num();
    for(int J=0;J<Rows;++J)for(int I=0;I<Seg;++I){const double A=I*2*PI/Seg,R=T[J].R*(1+.018*(Noise(I,J/2,31)-.5));V Q=Rad(A,R,T[J].Z);const double Down=-FMath::Cos(A)*0-FMath::Sin(A);if(Down>.88)Q.Y=-.88*T[J].R;M.Vertex(Q,(Rad(A)+V(0,0,J<1?-1.:J==Rows-1?1.:0.)).GetSafeNormal(),Vary(T[J].K,I,J,31,.09));}
    for(int J=0;J+1<Rows;++J)for(int I=0;I<Seg;++I){const int A=Base+J*Seg+I,B=Base+J*Seg+(I+1)%Seg;M.TriangleIndex(A,B,B+Seg);M.TriangleIndex(A,B+Seg,A+Seg);}
    for(double E:{-1.,1.})
    {
        const FSpot End0(M,V(0,0,E*24),FRotator(0,0,E>0?0:180));Lathe(M,V::ZeroVector,{{25,0,Shade(Hay,.92)},{21,1,Pale0},{16,.6,Hay},{11,1.2,Pale0},{6,.7,Hay},{0,1.3,Deep}},N);
        if(M.Detail){TArray<V,TInlineAllocator<48>> Coil;for(int I=0;I<=44;++I)Coil.Add(Rad(I*.55,2+I*.51,1.5));Seam(M,Coil,V::UpVector,1.1,Deep);}
    }
    {const FSkin Twine(M,ESurf::Plastic);for(double E:{-10.,10.})Lathe(M,V(0,0,E),{{27.2,-.7,White},{27.9,0,White},{27.2,.7,White}},N);}
    if(M.Detail)for(int I=0;I<14;++I){const double A=Noise(I,1,7)*PI*1.1-.1,Z=(Noise(I,2,7)-.5)*44;Rod(M,Rad(A,27.4,Z),Rad(A+.12*(Noise(I,3,7)-.5),30.4+Noise(I,4,7)*2,Z+(Noise(I,5,7)-.5)*6),.4,Pale0,3);}
}
void EggTrays(Batch& M,V At,double Yaw,int Layers)
{
    // Moulded trays with cups, eggs of two colours sitting in the top one.
    const FSpot Spot(M,At,Yaw);const TGuardValue<int> Simple(M.Detail,0);{const FSkin Card(M,ESurf::Paint);for(int L=0;L<Layers;++L){const C K=L%2?0xb7c4c9:0xc9b79a;const FSpot Tray(M,V(0,0,L*9),L%2*3-1.5);Stack(M,{{-20,20,-25,25,3,1,Shade(K,.7)},{-22,22,-27,27,3,5.6,Shade(K,.95)},{-22.6,22.6,-27.6,27.6,3,5.8,K},{-22.6,22.6,-27.6,27.6,3,7,Shade(K,1.04)}});for(int I=0;I<5;++I)for(double E:{-1.,1.})Soft(M,V(E*21.4,(I-2)*10.4,3.4),{3,4.6,4.6},Shade(K,.82),FRotator::ZeroRotator,1);}}
    const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<20;++I)M.Oval(V((I/5-1.5)*10.4,(I%5-2)*10.4,2+Layers*9),V(4.5,4.5,6),I*7%5==1?0xf0cfa8:I*3%7==2?0xfae3c6:0xfff4e4,8,5);
}
void FeedBin(Batch& M,V At,double R,double High,C Band)
{
    // Hopper on a braced frame: ribbed rings bolted together, a cone, a roof with a lid, a ladder with hoops, the auger that carries feed away.
    const FSkin Steel0(M,ESurf::Metal);constexpr C Skin0=0xd8e0e3;
    for(int I=0;I<4;++I){const double A=I*PI*.5+.78,B=A+PI*.5;const V Foot=At+Rad(A,R+3),Next=At+Rad(B,R+3);Lathe(M,Foot,{{6,-8,Concrete},{6,1,Concrete},{5,2,Concrete},{3.6,2.2,Steel},{3.4,4,Steel}},8);Rod(M,Foot-V(0,0,4),Foot+V(0,0,High*.52),2.3,Steel,8);Rod(M,Foot+V(0,0,8),Next+V(0,0,High*.34),1.1,Steel,5);Rod(M,Next+V(0,0,8),Foot+V(0,0,High*.34),1.1,Steel,5);Rod(M,Foot+V(0,0,High*.36),Next+V(0,0,High*.36),1.4,Steel,5);}
    TArray<FTurn,TInlineAllocator<40>> T;T.Add({5,High*.15,Steel});T.Add({6,High*.15,Steel});T.Add({6,High*.2,Steel});T.Add({7,High*.2,Alu});T.Add({R*.96,High*.43,Alu});T.Add({R+1,High*.44,Steel});T.Add({R+1,High*.455,Steel});
    const int Rings=FMath::Clamp(int(High*.4/7),5,11);for(int I=0;I<Rings;++I){const double Z=High*(.46+.39*I/Rings),Dz=High*.39/Rings;const C K=I>=Rings*.36&&I<Rings*.68?Band:Skin0;if(!I||T.Last().K!=K)T.Add({R,Z,K});T.Add({R+.9,Z+Dz*.5,K});T.Add({R,Z+Dz,K});}
    T.Add({R+2.6,High*.855,Steel});T.Add({R+2.6,High*.87,Alu});T.Add({R*.9,High*.888,0xe4eaec});T.Add({R*.36,High*.975,0xe4eaec});T.Add({R*.36,High*.975,Alu});T.Add({R*.38,High,Alu});T.Add({R*.3,High+2.4,0xe4eaec});T.Add({0,High+3.4,0xe4eaec});Lathe(M,At,T,20);
    if(M.Detail)
    {
        for(int I=0;I<8;++I){const double A=I*PI*.25+.2;Seam(M,{At+Rad(A,R*.92,High*.891),At+Rad(A,R*.38,High*.974)},Rad(A,.7,1),1,Shade(Alu,.8));}
        const double A=PI;const V D=Rad(A),Sd=Rad(A+PI*.5);for(double E:{-4.6,4.6})Rod(M,At+D*(R+6)+Sd*E+V(0,0,High*.2),At+D*(R+5)+Sd*E+V(0,0,High*.92),.9,Yellow,5);for(int I=0;I<int(High*.72/9);++I)Rod(M,At+D*(R+5.8)-Sd*4.6+V(0,0,High*.2+5+I*9),At+D*(R+5.8)+Sd*4.6+V(0,0,High*.2+5+I*9),.6,Yellow,4);
        for(int I=0;I<4;++I){TArray<V,TInlineAllocator<8>> Hoop;for(int J=0;J<=6;++J){const double B=PI*J/6;Hoop.Add(At+D*(R+5.8+FMath::Sin(B)*11)+Sd*(-FMath::Cos(B)*6.4)+V(0,0,High*(.48+I*.14)));}Pipe(M,Hoop,.6,Yellow,4);}
    }
    Pipe(M,{At+V(0,0,High*.17),At+V(R*.5,0,High*.16),At+V(R+14,0,High*.2),At+V(R+44,0,High*.36)},3.8,Alu,9);for(double Q:{.3,.72})Lathe(M,At+FMath::Lerp(V(R+14,0,High*.2),V(R+44,0,High*.36),Q),{{5,-1,Steel},{5,1,Steel}},9);Soft(M,At+V(R*.2,0,High*.155),{12,11,8},Band,FRotator::ZeroRotator,1.6);Rod(M,At+V(R*.2-14,0,High*.155),At+V(R*.2-5,0,High*.155),4,Steel,9);
}
void Drone(Batch& M,V At,double Yaw,double Time,C K)
{
    const FSpot Spot(M,At,FRotator(FMath::Sin(Time*1.7)*3,Yaw,FMath::Cos(Time*1.3)*3));const TGuardValue<int> Simple(M.Detail,0);
    {
        // Shell with a dark belt, camera on its yoke, arms with motor pods, skids.
        const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-13,14,-9,9,5,-6.4,Rubber0},{-16,16,-12,12,7,-3,Ink},{-17,17,-13,13,8,-1,K},{-16,16,-12,12,7,3.4,K},{-10,11,-8,8,5,6.8,Shade(K,1.05)}},true,3);Soft(M,V(3,0,-10),{18,13,8},White,FRotator::ZeroRotator,2);Ball(M,V(-14,0,-9),V(4.4),Ink,8,5);Soft(M,V(-18,0,-9),{1.4,4,4},0x5f9fc0,FRotator::ZeroRotator,.6);Soft(M,V(4,0,7.4),{12,5,1.4},Coral,FRotator::ZeroRotator,.5);
        for(double X:{-1.,1.})for(double E:{-1.,1.}){Rod(M,V(X*9,E*8,0),V(X*36,E*32,5),1.9,Ink,5);Lathe(M,V(X*36,E*32,1),{{2.6,0,Ink},{3.8,2,K},{3.8,6.6,K},{2,8,Steel},{1.4,12,Steel},{0,13,Steel}},7);}for(double E:{-1.,1.}){Rod(M,V(-14,E*17,-21),V(16,E*17,-21),1.1,Ink,4);for(double X:{-8.,9.})Rod(M,V(X,E*11,-4),V(X,E*17,-21),1,Ink,4);}
    }
    // Rotors: two thin blades each, quick enough to blur.
    {const FSkin Blade0(M,ESurf::Plastic);for(double X:{-1.,1.})for(double E:{-1.,1.}){const double A=Time*21*X*E+X;for(int I=0;I<2;++I){const V O(X*36,E*32,13),D=Rad(A+I*PI*.5,20),W=Rad(A+I*PI*.5+PI*.5,2);Face(M,O-D-W*.5,O+D-W*.5,O+D+W*.5,O-D+W*.5,0xdfe7ea);Face(M,O-D+W,O+D+W,O+D-W,O-D-W,0xaab4b9);}}}
    const FSkin Shine(M,ESurf::Glow);Spark(M,V(-18,0,0),2.2,0x9ff0ff);Spark(M,V(17,0,1),2.,0xff5b4a);
}
void Excavator(Batch& M,V At,double Yaw,double Swing,double Dip,double Size,C K)
{
    // Tracks with pads, rollers and sprockets; the house on its ring with cab, engine cover and counterweight; box arms, rams, hoses, a bucket with teeth.
    const FSpot Spot(M,At,Yaw,Size);const bool Fine=M.Detail>0&&!M.Deform;
    {
        const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})
        {
            const FSpot Track(M,V(0,E*38,0));constexpr int N=26;constexpr double Hx=44,R=14;const double Run=Hx*4+2*PI*R;auto On=[&](double S,V& Out){S=FMath::Fmod(S,Run);if(S<Hx*2){Out=V(0,0,1);return V(-Hx+S,0,R*2);}S-=Hx*2;if(S<PI*R){const double A=PI*.5-S/R;Out=V(FMath::Cos(A),0,FMath::Sin(A));return V(Hx,0,R)+Out*R;}S-=PI*R;if(S<Hx*2){Out=V(0,0,-1);return V(Hx-S,0,0);}S-=Hx*2;const double A=-PI*.5-S/R;Out=V(FMath::Cos(A),0,FMath::Sin(A));return V(-Hx,0,R)+Out*R;};
            Stack(M,{{-Hx-R+4,Hx+R-4,-8,8,3,4,Shadow0},{-Hx-R+4,Hx+R-4,-8,8,3,R*2-4,Shadow0}},true);for(int I=0;I<N;++I){V Out;const V Q=On(Run*(I+.5)/N,Out);Soft(M,Q,{Run/N-1.2,25,3.4},I%2?Rubber0:Shade(Rubber0,1.15),FRotationMatrix::MakeFromZY(Out,V::RightVector).Rotator(),.6);if(Fine)Soft(M,Q+Out*2,{2,24,2},Shade(Rubber0,1.25),FRotationMatrix::MakeFromZY(Out,V::RightVector).Rotator(),.5);}
            for(int I=0;I<6;++I){const bool Big=I==0||I==5;const V Q(-44+I*17.6,E*8,Big?14:9);Rod(M,Q,Q+V(0,E*3.4,0),Big?10:5.6,Steel,Big?14:10);Rod(M,Q,Q+V(0,E*4.6,0),Big?4:2.4,Shade(Steel,.7),8);}Soft(M,V(0,E*9,17),{52,3,5},K,FRotator::ZeroRotator,1);
        }
        Soft(M,V(0,0,20),{58,56,13},Steel,FRotator::ZeroRotator,2);Lathe(M,V(0,0,25),{{25,0,Steel},{25,4,Steel},{23,5,Shade(Steel,.6)},{23,9,Shade(Steel,.6)}},24);
    }
    const FSpot House0(M,V(0,0,34),Swing);
    {
        const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-30,66,-39,39,6,0,Shade(K,.7)},{-32,68,-41,41,8,3,Shade(K,.9)},{-32,68,-41,41,8,10,Shade(Ink,1.2)},{-32,68,-41,41,8,10,K},{-32,68,-41,41,8,13,K}},true);
        Stack(M,{{-4,60,-38,4,6,12,Shade(K,.95)},{-4,60,-38,4,6,38,K},{0,57,-35,1,6,43,Shade(K,1.05)}});Stack(M,{{18,60,4,38,6,12,Shade(K,.95)},{18,60,4,38,6,38,K},{21,57,7,35,6,43,Shade(K,1.05)}});for(int D:{Left,Right})Louvres(M,SideOf(V(-4,-38,12),V(60,38,42),D),30,58,6,22,5,Shade(K,.9));
        Stack(M,{{54,76,-38,38,12,4,Shade(Ink,.9)},{52,80,-40,40,14,8,Ink},{52,80,-40,40,14,40,Ink},{54,76,-37,37,12,45,Shade(Ink,1.25)}},true);for(int I=0;I<8;++I)Plaque(M,V(80.2,-28+I*7,34),V(80.2,-24.6+I*7,34),V(80.2,-20.6+I*7,42),V(80.2,-24+I*7,42),0,0,-1,.2,.1,I%2?C(Ink):C(Yellow),nullptr,V::ForwardVector);
        Lathe(M,V(44,-24,42),{{3.4,0,Steel},{3.4,12,Steel},{2.6,12.4,Ink},{2.6,20,Ink},{0,18,Shadow0}},9);for(double Y0:{-30.,-10.})Pipe(M,{V(8,Y0,43),V(8,Y0,55),V(34,Y0,55),V(34,Y0,43)},1.2,Yellow,6);
        // Cab: posts, sky in the panes, wipers, a roof with lamps.
        Stack(M,{{-38,8,8,40,5,12,Shade(K,.95)},{-39,8,8,41,6,16,K},{-39,8,8,41,6,30,K},{-37,7,9,40,6,32,Shade(K,.8)}},true);Stack(M,{{-38,8,7,41,6,82,Shade(K,.8)},{-40,10,5,43,7,84,K},{-40,10,5,43,7,88,K},{-34,5,10,38,6,91,Shade(K,1.06)}},true);for(double X:{-35.,5.})for(double Y0:{11.,37.})Soft(M,V(X,Y0,57),{4,4,52},K,FRotator::ZeroRotator,1.2);Soft(M,V(-12,24,44),{14,18,24},Shade(Ink,1.3),FRotator(-6,0,0),3);
        const FSkin Clear(M,ESurf::Glass);auto Pane0=[&](V A,V B,V Dn,V E,V Out){const V N=(Out*.5+V(0,0,.86)).GetSafeNormal();Plaque(M,A,B,Dn,E,3,0,0,.6,.3,Smoked,&N,Out);};Pane0(V(-38.6,12,34),V(-38.6,37,34),V(-37,37,81),V(-37,12,81),-V::ForwardVector);Pane0(V(-34,40,34),V(4,40,34),V(4,39,81),V(-34,39,81),V::RightVector);Pane0(V(-34,8.6,34),V(4,8.6,34),V(4,9.4,81),V(-34,9.4,81),-V::RightVector);Pane0(V(7.6,12,44),V(7.6,37,44),V(7,37,81),V(7,12,81),V::ForwardVector);
    }
    {const FSkin Shell(M,ESurf::Plastic);for(double Y0:{14.,34.})Soft(M,V(-41,Y0,88),{3,7,5},White,FRotator::ZeroRotator,1.4);Seam(M,{V(-39.6,16,38),V(-38.4,28,66)},-V::ForwardVector,1,Rubber0);SpinLight(M,V(-2,24,91),Amber,5);}
    const V J0(-30,-14,24),J1(-92,-14,94+Dip*26),J2(-150,-14,34+Dip*34);auto Arm=[&](V A,V B,double W,double H0,double H1)
    {
        // A box that is deep in the middle, with plates over both pins.
        const FSkin Shell(M,ESurf::Plastic);const V Dr=(B-A).GetSafeNormal(),Up0=V::CrossProduct(V::RightVector,Dr).GetSafeNormal()*(Dr.X<0?1:-1);const double L=(B-A).Size();const FSpot Along(M,A,FRotationMatrix::MakeFromXZ(Dr,Up0.Z<0?-Up0:Up0).Rotator());const int Base=M.Pos.Num();constexpr int Rows=5;const double Xs[Rows]={-3,L*.12,L*.5,L*.88,L+3},Hs[Rows]={H0*.7,H0,FMath::Max(H0,H1)*1.18,H1,H1*.7};
        for(int F=0;F<4;++F)for(int R=0;R<Rows;++R)for(int Q=0;Q<2;++Q){const double Y0=F==0?(Q?W:-W):F==2?(Q?-W:W):F==1?W:-W,Zt=F==0?1:F==2?-1:F==1?(Q?-1:1):(Q?1:-1);M.Vertex(V(Xs[R],Y0,Zt*Hs[R]*.5+(R==2?H0*.10:0)),F==0?V(0,0,1):F==2?V(0,0,-1):V(0,F==1?1:-1,0),Shade(K,F==2?.8:F==0?1.05:1));}
        for(int F=0;F<4;++F)for(int R=0;R+1<Rows;++R){const int A0=Base+F*Rows*2+R*2;Sew(M,A0,A0+1,A0+3,A0+2);}for(double X:{0.,L}){Rod(M,V(X,-W-2,0),V(X,W+2,0),(X>0?H1:H0)*.36,Steel,12);Rod(M,V(X,-W-3,0),V(X,W+3,0),(X>0?H1:H0)*.18,Shade(Steel,.7),8);}
    };
    Arm(J0,J1,6.4,17,14);Arm(J1+V(6,0,6),J2,5,14,11);auto Ram=[&](V A,V B,double R){const FSkin Steel0(M,ESurf::Metal);Rod(M,A,FMath::Lerp(A,B,.58),R,Ink,9);Rod(M,A,B,R*.55,Chrome,7);for(const V& Q:{A,B})Rod(M,Q-V(0,R,0),Q+V(0,R,0),R*.9,Steel,8);};
    for(double Y0:{-23.,-5.})Ram(V(-36,Y0,12),FMath::Lerp(J0,J1,.52)+V(0,Y0+14,-4),3);Ram(FMath::Lerp(J0,J1,.55)+V(4,0,13),J1+V(12,0,15),3.2);Ram(J1+V(0,0,12),FMath::Lerp(J1,J2,.78)+V(-8,0,8),2.8);if(Fine){const FSkin Shell(M,ESurf::Plastic);for(double Y0:{-19.6,-8.4})Pipe(M,{J0+V(4,Y0+14,16),FMath::Lerp(J0,J1,.4)+V(0,Y0+14,14),J1+V(8,Y0+14,17),FMath::Lerp(J1,J2,.4)+V(-2,Y0+14,12)},.9,Rubber0,5);}
    {
        const FSpot Pail(M,J2,FRotator(-20+Dip*50,0,0));const FSkin Shell(M,ESurf::Plastic);constexpr int N=8;const int Base=M.Pos.Num();for(int Face0=0;Face0<2;++Face0)for(int I=0;I<=N;++I){const double A=-.35+I*3.5/N;const V Dn(FMath::Cos(A),0,-FMath::Sin(A));const double R=(I<2?17+I:19)-Face0*2;for(double Y0:{-22.,22.})M.Vertex(V(8,Y0-0*Face0,-17)+Dn*R,Face0?-Dn:Dn,Shade(Steel,Face0?.6:.95));}for(int Face0=0;Face0<2;++Face0)for(int I=0;I<N;++I){const int A=Base+Face0*(N+1)*2+I*2;Sew(M,A,A+1,A+3,A+2);}
        for(double Y0:{-22.,22.})for(int Side0=0;Side0<2;++Side0){const V Nn(0,(Y0>0?1:-1)*(Side0?-1:1),0);const int Mid=M.Vertex(V(8,Y0-(Side0?Nn.Y*-1.6:0),-17),Nn,Shade(Steel,Side0?.6:.9));for(int I=0;I<=N;++I){const double A=-.35+I*3.5/N;M.Vertex(V(8+FMath::Cos(A)*19,Y0-(Side0?Nn.Y*-1.6:0),-17-FMath::Sin(A)*19),Nn,Shade(Steel,Side0?.6:.9));}for(int I=0;I<N;++I)Sew(M,Mid,Mid+1+I,Mid+2+I,Mid);}
        for(int I=0;I<5;++I)Soft(M,V(-13.4,-18+I*9,-21),{4.4,5,10},Alu,FRotator(-12,0,0),1);for(double Y0:{-7.,7.})Soft(M,V(4,Y0,-1),{15,3,14},K,FRotator::ZeroRotator,1);if(Dip>.4){const FSkin Loose(M,ESurf::Soil);M.Oval(V(8,0,-10),V(15,19,8),0xe9ddc2,10,5,.1);}
    }
}
}
