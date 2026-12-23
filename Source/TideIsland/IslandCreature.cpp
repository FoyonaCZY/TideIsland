#include "IslandClay.h"
namespace Tide::Clay
{
void Batch::Person(V P,double Yaw,double Walk,double Power,int Skin,int Coat,int Hair,int Hat,int Age,bool Hero,double Activity)
{
    auto Save=Frame;Local(P,FRotator(0,Yaw,0),1.);
    C Shirt=Coats[Coat%UE_ARRAY_COUNT(Coats)],SkinTone=0xe3ac78;
    Oval({0,0,71},{34,29,53},Shirt,8,4,.12);Oval({21,0,139},{29,27,30},SkinTone,8,4,.1);
    double Leg=FMath::Sin(Walk*8.)*11.*Power;
    for(int i=0;i<2;i++){double X=(i?1.:-1.)*13.;Tube({X,0,35},{X,0,Leg},8,6,Dark,5);}
    for(int i=0;i<2;i++){double X=(i?1.:-1.)*25.;Tube({X,0,83},{X+(i?1.:-1.)*8,0,109},7,5,Shirt,5);}
    if(Age<18)Oval({21,0,139},{29,27,30},0xffd19a,8,4);
    C HairColor=Hair%2?0x3e2d2a:0x6a4030;
    if(Hat==1){Drum({23,0,163},39,39,15,0xd07c3a,8);Drum({23,0,178},26,26,15,Sail,8);}
    else if(Hat==2){Drum({23,0,164},34,34,10,Chalk,8);Tube({23,0,174},{23,0,198},5,3,TileRed,5);}
    else Oval({21,0,151},{31,28,22},HairColor,8,3,.18);
    Oval({47,-11,140},{5,4,4},Dark,5,2);Oval({47,11,140},{5,4,4},Dark,5,2);
    Frame=Save;
}
}

namespace Tide::Clay
{
void Batch::Animal(V P,double Yaw,int Type,double Walk)
{
    auto F=Frame;Local(P,FRotator(0,Yaw,0),1.);C Coat=Type==0?0xffeed8:Type==1?0xc8793f:Type==2?0xf4ddaa:0xd8d4c4;
    double Step=FMath::Sin(Walk*8)*12;
    Oval({0,0,42},{75,39,43},Coat,8,5,.08);Oval({60,0,62},{34,30,36},Shade(Coat,1.08),8,4);
    for(int i=0;i<4;i++){double X=i<2?-42:37;double Y=(i%2?-1:1)*22;Tube({X,Y,26},{X,Y,4+Step},9,6,Shade(Coat,.78),5);}
    Oval({89,-10,70},{4,4,4},Dark,5,2);Oval({89,10,70},{4,4,4},Dark,5,2);Tube({-72,0,53},{-103,0,74+Step},5,2,Coat,5);
    if(Type==1){Tube({36,-17,87},{31,-24,127},7,1,Chalk,5);Tube({36,17,87},{31,24,127},7,1,Chalk,5);}
    Frame=F;
}
}
