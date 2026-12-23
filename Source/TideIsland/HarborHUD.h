#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HarborHUD.generated.h"
class AIslandCaptain;
struct FTideHit
{
    double X=0,Y=0,W=0,H=0;
    FName Id=NAME_None;
    int A=0,B=0;
    bool Inside(double PX,double PY)const{return PX>=X&&PX<=X+W&&PY>=Y&&PY<=Y+H;}
};
UCLASS()
class TIDEISLAND_API AHarborHUD:public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay()override;
    virtual void DrawHUD()override;
    bool Click();
    bool Over()const;
private:
    UPROPERTY() TObjectPtr<AIslandCaptain> OwnerPawn;
    TArray<FTideHit> Hits;
    float W=1600,H=900,Scale=1;
    FLinearColor Ink=FLinearColor(0.11,.16,.17,1),Muted=FLinearColor(.44,.48,.47,1);
    FLinearColor Paper=FLinearColor(.98,.94,.83,1),Cream=FLinearColor(.90,.84,.69,1);
    FLinearColor Teal=FLinearColor(.14,.42,.44,1),Orange=FLinearColor(.87,.34,.20,1);
    FLinearColor Green=FLinearColor(.24,.45,.30,1),Gold=FLinearColor(.88,.59,.18,1);
    void Panel(float X,float Y,float WW,float HH,FLinearColor Color,float Border=0);
    void Text(FString S,float X,float Y,float Size,FLinearColor C=FLinearColor::White,bool Bold=false);
    void Line(float X,float Y,float X2,float Y2,FLinearColor C,float Thickness=1);
    void Button(float X,float Y,float WW,float HH,FString Label,FName Action,int A=0,int B=0,bool Primary=false,bool Enabled=true);
    void Card(float X,float Y,float WW,float HH,FString Title,FString Body,FLinearColor Accent=FLinearColor::Transparent);
    void GameScreen();void ModalScreen();void TitleScreen();void NewGameScreen();void MenuScreen();void BuildScreen();void ProjectScreen();void CitizenScreen();void MapScreen();void OrderScreen();void FinanceScreen();void StockScreen();void JournalScreen();void EventScreen();
};

