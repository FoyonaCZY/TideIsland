#include "IslandNation.h"
#include "HarborNation.h"
#include "IslandModules.h"
#include "IslandSea.h"
#include "IslandServices.h"
#include "IslandSim.h"

namespace Tide
{
const uint32 FlagShades[FlagColours]={0x12b5a6,0x1f6fb5,0x0e3a66,0xe2453d,0xff7f50,0xffc53d,0xf6f3ea,0x2f9e5b,0x7a4fb0,0xf29ac0,0x26313a,0x7fd3e8};
const TCHAR* MarkNames[CountMarks]={TEXT("收入"),TEXT("健康"),TEXT("教育"),TEXT("治安"),TEXT("环境"),TEXT("心情")};
static const double Weights[CountMarks]={.32,.15,.15,.12,.13,.13};
static void Judge(FSim& G)
{
    auto& S=G.S;auto& N=S.Nation;N.Marks.SetNumZeroed(CountMarks);
    int People=0,Mood=0,Clean=0,Lands=0;for(const auto& L:S.Lands)if(L.Owned){People+=L.People.Num();for(const auto& R:L.People)Mood+=R.Mood;Clean+=L.Clean;++Lands;}
    double Made=0;const int Days=FMath::Min(7,S.History.Num());
    for(int I=0;I<Days;++I)Made+=S.History[I].Made+FMath::Max(0,S.History[I].Flow[Lease]);
    for(const auto& L:S.Lands)for(const auto& R:L.People)if(R.Work)Made+=double(R.Wage)*FMath::Max(1,Days);
    const double Head=Made/FMath::Max(1,Days)/FMath::Max(1,People);
    auto Care=[&](int Service){return FMath::RoundToInt32(20.*LevelOf(G,Service)*Covered(G,Service));};
    N.Marks[MarkWealth]=FMath::RoundToInt32(100.*(1.-FMath::Exp(-Head/85.)));N.Marks[MarkHealth]=Care(ServHealth);N.Marks[MarkLearning]=Care(ServSchool);N.Marks[MarkSafety]=FMath::Clamp(Care(ServSafety)+8-S.Alarms.Crime/2,0,100);
    N.Marks[MarkNature]=FMath::RoundToInt32(Clean/FMath::Max(1.,double(Lands))*.6+S.Sea.Reef*.4);N.Marks[MarkJoy]=People?FMath::Clamp(FMath::RoundToInt32((double(Mood)/People-40.)*1.7),0,100):0;
    double Sum=0;for(int I=0;I<CountMarks;++I)Sum+=Weights[I]*FMath::Clamp(N.Marks[I],0,100);N.Thrive=FMath::RoundToInt32(Sum*10.);
    N.Stage=N.Thrive<340?1:N.Thrive<460?2:N.Thrive<590?3:N.Thrive<730?4:5;
}
double Prosperity(const FSim& G){return G.S.Nation.Thrive*.1;}
struct FNationModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Nation");}
    void Begin(FSim& G)override
    {
        auto& N=G.S.Nation;const bool New=!N.Started;if(New)N.Started=FMath::Max(1,G.S.Day);
        if(const auto& F=G.Founded;New&&!F.Name.IsEmpty()&&F.Colours.Num()==3){N.Name=F.Name.Left(NameLong);N.Pattern=F.Pattern;N.Emblem=F.Emblem;N.Colours=F.Colours;}
        if(N.Name.IsEmpty())N.Name=TEXT("潮汐国");if(N.Coin.IsEmpty())N.Coin=TEXT("贝元");
        if(N.Colours.Num()!=3){N.Colours={0,6,5};N.Pattern=1;N.Emblem=1;}
        if(New||N.Marks.Num()!=CountMarks)Judge(G); // a loaded country is what it was when it was saved, the next morning judges it again
    }
    void Morning(FSim& G)override{Judge(G);}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::NationCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::NationPages(UI,Page);}
    bool Valid(const FTISession& S)const override
    {
        const auto& N=S.Nation;if(N.Pattern<0||N.Pattern>=FlagPatterns||N.Emblem<0||N.Emblem>=FlagEmblems||N.Name.Len()>12||N.Coin.Len()>6||N.Stage<1||N.Stage>5)return false;
        for(int V:N.Colours)if(V<0||V>=FlagColours)return false;
        return N.Colours.IsEmpty()||N.Colours.Num()==3;
    }
};
FModule& NationModule(){static FNationModule Module;return Module;}
}
