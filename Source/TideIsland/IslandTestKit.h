#pragma once
#include "CoreMinimal.h"

// What the tests of the country share. Only the files that end in Tests.cpp include this.
#if WITH_DEV_AUTOMATION_TESTS
#include "IslandPolitics.h"
#include "IslandSim.h"
#include "IslandTreasury.h"
#include "Misc/AutomationTest.h"

namespace TideKit
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;
// A young country that may build everything and can pay for it.
inline void Rich(Tide::FSim& G,int Seed)
{
    G.StartGame(1,Seed,0);G.OpenAll=true;G.Change(Tide::Grants,400000);G.S.Treasury.Reserves=60000;
}
// The nearest lot where a building may stand. False = there is none.
inline bool Site(const Tide::FSim& G,int Kind,FIntPoint Near,FIntPoint& At,int& Turn)
{
    for(int R=0;R<40;++R)for(int X=-R;X<=R;++X)for(int Y=-R;Y<=R;++Y)if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))==R)
        for(int T=0;T<(Tide::Large(Kind)?4:1);++T)if(G.Quote(Kind,Near+FIntPoint(X,Y),false,T).Issue.IsEmpty()){At=Near+FIntPoint(X,Y);Turn=T;return true;}
    return false;
}
// Everything that is under construction is finished, and people go to work.
inline void Finish(Tide::FSim& G)
{
    auto& L=G.Here();for(auto& B:L.Places)if(B.Kind!=Tide::Landfill)B.Hours=0;
    G.Rebuild(L);G.Assign(L);G.Utilities(L);
}
// Builds something and has it running at once. The id, or 0 when there is no room for it.
inline int Put(Tide::FSim& G,int Kind,FIntPoint Near=FIntPoint(2,0))
{
    FIntPoint At;int Turn=0;if(!Site(G,Kind,Near,At,Turn)||!G.Build(Kind,At,0,Turn))return 0;
    const int Id=G.Here().Places.Last().Id;Finish(G);return Id;
}
// Lets time pass until that hour. False = the clock stands still.
inline bool Until(Tide::FSim& G,int Day,int Minute=Tide::DayStart)
{
    while(G.S.Day<Day||(G.S.Day==Day&&G.S.Minute<Minute))
    {
        const int Was=G.S.Day*1440+G.S.Minute;G.Progress(G.S.Day==Day?FMath::Min(60,Minute-G.S.Minute):60);
        if(G.S.Day*1440+G.S.Minute==Was)return false;
    }
    return true;
}
// Both purses against the books, and the state can be saved.
inline bool Sound(FAutomationTestBase& T,const Tide::FSim& G,const FString& Where)
{
    int64 Sum=G.S.Today.Open;for(int V:G.S.Today.Flow)Sum+=V;
    const bool Books=T.TestEqual(Where+TEXT(": the wallet matches the books"),int64(G.S.Wallet),Sum);
    return T.TestTrue(Where+TEXT(": the state can be saved"),Tide::FSim::Valid(G.S))&&Books;
}
}
#endif
