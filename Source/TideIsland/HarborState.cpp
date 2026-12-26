#include "HarborState.h"
#include "HarborTerms.h"

namespace Harbor
{
uint32 GoodBad(double V){return V>0?Pine:V<0?Brick:Muted;}
FString Dollars(int V){return (V<0?FString(TEXT("−$")):FString(TEXT("$")))+N(FMath::Abs(V)*10);}
FString DollarSwing(int V){return V>0?TEXT("+")+Dollars(V):Dollars(V);}
void Notches(AHarborHUD& UI,double X,double Y,double W,int First,int Last,int Step,int Value,FName Id,int A,uint32 Tint,bool Able)
{
    const int Count=FMath::Max(1,(Last-First)/FMath::Max(1,Step));const double Cell=W/(Count+1),L=X+Cell*.5,Span=Cell*Count,Mid=Y+13;
    double& At=UI.Motion.FindOrAdd(HashCombine(GetTypeHash(Id),uint32(A)*131u+7u),double(Value));At=UI.Captain->Subtle?double(Value):FMath::FInterpTo(At,double(Value),UI.Dt,16.);
    const double Share=FMath::Clamp((At-First)/FMath::Max(1,Last-First),0.,1.);
    UI.Round(L,Mid-3,Span,6,3,0xdbe3e8);UI.Round(L,Mid-3,FMath::Max(6.,Span*Share),6,3,Able?Tint:Ghost);
    double Near=-1;
    for(int I=0;I<=Count;++I)
    {
        const double Px=L+Span*I/Count;if(Count<=16)UI.Dot(Px,Mid,2.1,Px<=L+Span*Share+1?White:0xb7c3cb);
        if(Able&&UI.Hit(Px-Cell*.5,Y-3,Cell,32,Id,A,First+I*Step))Near=Px;
    }
    if(Near>=0)UI.Dot(Near,Mid,7,Tint,.28);
    UI.Shade(L+Span*Share-10,Mid-10,20,20,10,.22);UI.Dot(L+Span*Share,Mid,10,Fresh);UI.Dot(L+Span*Share,Mid,6,Able?Tint:Ghost);
}
void Trail(AHarborHUD& UI,double X,double Y,double W,double H,const TArray<int32>& Newest,uint32 Tint,double Scale,const TCHAR* Unit,int Decimals,const TArray<int32>* Second)
{
    const int Count=Newest.Num();for(int I=0;I<3;++I)UI.Rect(X,Y+H*I*.5,W,1,Rule);
    if(Count<2)return;
    double Low=1.e18,High=-1.e18;for(const auto* List:{&Newest,Second})if(List)for(int V:*List){Low=FMath::Min(Low,double(V));High=FMath::Max(High,double(V));}
    if(High-Low<1){High+=1;Low-=1;}const double Pad=(High-Low)*.12;High+=Pad;Low-=Pad;
    auto Px=[&](int I,int Many){return X+W*(1.-double(I)/FMath::Max(1,Many-1));};auto Py=[&](double V){return Y+H*(1.-(V-Low)/(High-Low));};
    if(Second)for(int I=1;I<Second->Num();++I)UI.Stroke(Px(I-1,Count),Py((*Second)[I-1]),Px(I,Count),Py((*Second)[I]),1.6,Ghost);
    for(int I=1;I<Count;++I)UI.Stroke(Px(I-1,Count),Py(Newest[I-1]),Px(I,Count),Py(Newest[I]),2.4,Tint);
    int At=0;if(UI.Mx>=X-4&&UI.Mx<=X+W+4&&UI.My>=Y-6&&UI.My<=Y+H+6)At=FMath::Clamp(FMath::RoundToInt32((1.-(UI.Mx-X)/W)*(Count-1)),0,Count-1);
    const double Dx=Px(At,Count),Dy=Py(Newest[At]);UI.Dot(Dx,Dy,5.5,Fresh);UI.Dot(Dx,Dy,4,Tint);
    if(At>0)
    {
        UI.Rect(Dx,Y,1,H,Ghost,.7);const FString Text=(Decimals?FString::Printf(TEXT("%.*f"),Decimals,Newest[At]*Scale):N(FMath::RoundToInt32(Newest[At]*Scale)))+Unit;
        const double Wide=UI.Len(Text,14,0,true)+18,Bx=FMath::Clamp(Dx-Wide*.5,X,X+W-Wide);UI.Round(Bx,Dy-34,Wide,24,9,Dark);UI.Txt(Text,Bx+Wide*.5,Dy-21.5,14,White,1,0,1,true);
    }
}
double Fact(AHarborHUD& UI,double X,double Y,double W,int Icon,const FString& Label,const FString& Value,uint32 Tint)
{
    if(Icon>=0)UI.Icon(Icon,X+13,Y+16,25);UI.Txt(Label,X+(Icon>=0?32:0),Y+16,16,Muted,0,W*.6);UI.Txt(Value,X+W,Y+16,17,Tint,2,W*.5,1,true);return 33;
}
void Pips(AHarborHUD& UI,double X,double Y,int Level,int Most){for(int I=0;I<Most;++I)UI.Round(X+I*17,Y,13,8,4,I<Level?Sea:0xd3dce2);}
void Pocket(AHarborHUD& UI,double X,double Y,double W,double H,int Icon,const FString& Label,const FString& Value,const FString& Change,double Way,uint32 Ground)
{
    UI.Card(X,Y,W,H,18);if(Ground!=Fresh)UI.Round(X,Y,W,H,18,Ground);
    UI.Icon(Icon,X+34,Y+H*.5,44);UI.Txt(Label,X+64,Y+H*.5-15,14.5,Muted);UI.Txt(Value,X+64,Y+H*.5+9,24,Ink,0,W-150,1,true);
    if(!Change.IsEmpty())UI.Txt(Change,X+W-18,Y+H*.5+10,17,GoodBad(Way),2,130,1,true);
    if(TermOf(Label))Explain(UI,*Label,X,Y,W,H);
}
}
