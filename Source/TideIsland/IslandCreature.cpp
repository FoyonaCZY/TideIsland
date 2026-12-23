#include "IslandClay.h"
namespace Tide::Clay
{
void Batch::Person(V P0,double Yaw,double Walk,double Power,int Skin,int Coat,int Hair,int Hat,int Age,bool Hero,double Activity)
{
    const auto Save=Frame;
    const double Stride=FMath::Clamp(Power,0.,1.);
    const double Swing=FMath::Sin(Walk*1.72),Other=-Swing;
    const double Bob=FMath::Abs(FMath::Sin(Walk*1.72))*2.1*Stride+FMath::Sin(Activity*.85)*.35;
    const double Scale=Age<18?.74:Age>67?.94:1.;
    Local(P0,FRotator(0,Yaw,0),Scale);
    Local({0,0,Bob});
    const C Skins[]={0xe7b386,0xc98e66,0x996744,0xf1c8a2,0xbf8758,0xdda67e};
    C SkinTone=Skins[FMath::Abs(Skin)%UE_ARRAY_COUNT(Skins)];
    C Shirt=Coats[FMath::Abs(Coat)%UE_ARRAY_COUNT(Coats)];
    C HairColors[]={0x40372e,0x6f462e,0xb77540,0x282e34};
    C HairColor=Age>65?0xbcc0b0:HairColors[FMath::Abs(Hair)%4];
    C Pants=Coat%3==0?0x4c5660:Coat%3==1?0x755a45:0x344f59;
    C Shoe=0x514236;
    // Small, jointed legs keep the planted foot low while the other leg clears the ground.
    for(int S:{-1,1})
    {
        const double Phase=S<0?Swing:Other,Push=Phase*22.*Stride;
        const double Lift=FMath::Max(0.,Phase)*11.*Stride;
        const V Hip(-1,S*13.,57),Knee(Push*.56,S*13.,33+Lift*.4),Ankle(Push,S*13.,10+Lift);
        Tube(Hip,Knee,10,8,Pants,8);Oval(Knee,{8,8,9},Pants,8,4);
        Tube(Knee,Ankle,8,7,Pants,8);
        Oval(Ankle+V(7,0,-3),{17,10,7},Shoe,9,4,.035);
        Oval(Ankle+V(7,0,-7),{17,10,2.4},0xb49a73,8,3);
    }
    Oval({-2,0,83},{28,25,37},Shirt,12,7,.035);
    Oval({-2,0,111},{27,26,15},Shirt,12,5,.025);
    Tube({-2,0,52},{-2,0,57},25,25,Shade(Shirt,.83),12);
    // Lapels, stitched pockets and wooden buttons read clearly at portrait distance.
    for(int S:{-1,1})
    {
        Tube({20,S*5.,115},{25,S*13.,100},3,1.5,Shade(Shirt,1.25),5);
        Box({25,S*15.,76},{3,12,11},Shade(Shirt,.85));
        Box({27,S*15.,82},{3,14,3},Shade(Shirt,1.18));
    }
    for(int Z:{74,87,100})Oval({27,-1,double(Z)},{2.5,2.2,2.2},0xd6b570,6,3);
    // Arm swing is opposite the leg on the same side.
    for(int S:{-1,1})
    {
        double Phase=S<0?Other:Swing;
        V Shoulder(-1,S*27.,106),Elbow(Phase*13.*Stride,S*31.,84),Hand(Phase*24.*Stride+3,S*29.,64);
        if(Activity>1.5&&Activity<5.)
        {
            const double Reach=FMath::Sin(FMath::Clamp(Activity-2.,0.,1.)*PI);
            Elbow+=V(18,0,Reach*17.);Hand+=V(38,0,Reach*37.);
        }
        Tube(Shoulder,Elbow,10,8,Shirt,8);Oval(Shoulder,{11,10,11},Shirt,8,4);
        Oval(Elbow,{8,8,8},Shirt,10,6);
        Tube(Elbow,Hand+V(0,0,7),8,6,Shirt,10);
        Tube(Hand+V(0,0,7),Hand+V(0,0,3),7,7,Shade(Shirt,.75),8);
        Oval(Hand,{7.5,6.5,8.5},SkinTone,9,5);
    }
    Tube({1,0,115},{1,0,132},10,11,SkinTone,10);
    Oval({3,0,149},{27,26,30},SkinTone,14,9,.015);
    for(int S:{-1,1})
    {
        Oval({3,S*25.,148},{6,5,8},Shade(SkinTone,.96),9,5);
        Oval({27,S*14.,142},{2.6,5.2,3.2},Mix(SkinTone,0xde7e69,.34),8,4);
        Oval({29,S*9.8,153},{2.3,2.5,3.5},0x273c3c,8,5);
        Oval({30.8,S*10.3,154},{.7,.8,1.0},Sail,6,3);
        Tube({27,S*7.,160},{27,S*13.,161},1.1,1.1,HairColor,5);
    }
    Oval({31,0,147},{4.3,4.,4.9},Shade(SkinTone,1.06),10,5);
    Tube({28,-4.,137.5},{29,0,136.6},.85,.85,0x955d4c,5);
    Tube({29,0,136.6},{28,4.,137.5},.85,.85,0x955d4c,5);
    // Crown, nape and individual locks make four recognizable hairstyles.
    Oval({-1,0,163},{28,27,20},HairColor,13,7,.035);
    Oval({-17,0,151},{13,25,20},HairColor,10,6,.04);
    for(int I=-2;I<=2;I++)
    {
        double Y=I*9.;
        Oval({18+FMath::Abs(I)*.4,Y,166-FMath::Abs(I)*2.3},{9,7,Hair%4==1?13.:9.},Shade(HairColor,.94+.028*(I+2)),8,5,.04);
    }
    if(Hair%4==1)for(int S:{-1,1})Oval({-5,S*23.,140},{14,8,25},HairColor,10,6,.07);
    if(Hair%4==2){Oval({-23,0,160},{17,18,16},HairColor,10,6,.07);Tube({-31,0,158},{-35,0,145},9,5,HairColor,8);}
    if(Hair%4==3)for(int I=0;I<5;I++)Oval({-3+I*5.,-13+I*7.,177},{9,10,7},Shade(HairColor,1.08),8,4,.08);
    if(Age>65)
    {
        for(int S:{-1,1})Ring({30.,S*11.,153},8,1.7,0x645744,14);
        Tube({31,-3,153},{31,3,153},1.1,1.1,0x645744,5);
    }
    if(Hat%4==1)
    {
        Drum({1,0,171},38,39,6,0xc99b53,18);
        Drum({1,0,176},25,24,17,0xe4bf76,16);
        Drum({1,0,178},25.6,25.6,5,0x86614a,16);
        Oval({-1,0,191},{24,24,7},0xe4bf76,14,5,.03);
    }
    else if(Hat%4==2)
    {
        Drum({0,0,169},28,29,11,0x2f6070,14);
        Oval({-2,0,180},{31,29,13},Sail,14,7,.035);
        Oval({25,0,172},{17,23,3},0x385b61,11,4);
        Oval({26,-1,175},{2,3.5,3.5},Saffron,7,4);
    }
    else if(Hat%4==3)
    {
        Oval({-1,0,174},{30,29,21},Mix(Shirt,0x315c64,.45),14,8,.04);
        Drum({-1,0,164},30,30,10,Shade(Shirt,.76),14);
        Oval({-5,0,196},V(8),0xe6ca9d,8,5,.1);
    }
    if(Hero)
    {
        Oval({-27,0,88},{9,21,25},0xbb874f,10,6,.025);
        Box({-35,0,85},{3,27,19},0xe4b97a);
        for(int S:{-1,1})Tube({-17,S*21.,110},{14,S*21.,75},3,3,0x88633e,6);
        Box({-38,0,85},{3,8,8},0xf9e8ba,FRotator(0,0,45));
    }
    Frame=Save;
}

void Batch::Animal(V P0,double Yaw,int Type,double Walk)
{
    auto Saved=Frame;Local(P0,FRotator(0,Yaw,0));
    if(Type==3)
    {
        Oval({0,0,24},{25,20,25},0xf3ebd1,10,6,.035);
        Oval({15,0,49},{14,13,17},0xf9f0d7,10,6);
        for(int S:{-1,1}){Tube({-1,S*8.,10},{5,S*8.,2},2,2,Saffron,5);Tube({5,S*8.,2},{13,S*10.,2},1.5,1,Saffron,5);Oval({27,S*6.,53},V(2.1),Dark,6,4);}
        Tube({27,0,48},{38,0,46},5,0,Saffron,6);
        for(int I=0;I<3;I++)Oval({10+I*5.,0,65},{4,4,6},TileRed,7,4);
        for(int S:{-1,1})Oval({-5,S*17.,27},{18,5,13},0xe1d5b6,9,5);
        for(int I=-1;I<=1;I++)Tube({-20,0,33},{-39,I*6.,48+I*2.},5,1,0xe8b985,7);
        Frame=Saved;return;
    }
    C Coat=Type==0?0xf3ead3:Type==1?0xc38c5f:Type==2?0xffe0ba:0xb7bfc0;
    Oval({0,0,47},{58,31,37},Coat,12,8,.045);
    Oval({48,0,65},{28,24,28},Shade(Coat,1.06),12,7);
    for(int I=0;I<4;I++)
    {
        double X=I<2?-34:33,Y=(I%2?-1:1)*19,Step=FMath::Sin(Walk*3.2+I%2*PI)*9;
        Tube({X,Y,33},{X+Step*.4,Y,7+FMath::Max(0.,Step)},7,5,Shade(Coat,.84),7);
        Oval({X+Step*.4+3,Y,5+FMath::Max(0.,Step)},{8,6,4},Type==2?0x6c5a4e:0x5e554d,8,4);
    }
    Oval({70,0,55},{15,20,13},Mix(Coat,0xe7aa99,.52),10,6);
    for(int S:{-1,1})
    {
        Oval({67,S*14.,72},{3,3,3.5},Dark,7,4);
        Oval({77,S*7.,57},{2,2.6,2.},0x785d51,7,4);
        Oval({42,S*25.,84},{13,10,6},Shade(Coat,.92),9,5,.06);
    }
    Tube({-52,0,55},{-70,0,66+FMath::Sin(Walk*2.)*7},3,2,Coat,7);
    if(Type==1)
    {
        for(int S:{-1,1}){Tube({41,S*15.,84},{35,S*20.,112},5,1,Chalk,7);Oval({-12,S*20.,66},{20,9,13},0xf5e8cb,9,5);}
        Oval({59,0,37},{9,10,12},Chalk,9,5,.1);
    }
    if(Type==0)for(int I=0;I<13;I++){double A=I*2.4;Oval({FMath::Cos(A)*41,FMath::Sin(A)*23,64+I%3*4.},{15,14,14},Shade(Coat,1.03),8,5,.08);}
    Frame=Saved;
}
}
