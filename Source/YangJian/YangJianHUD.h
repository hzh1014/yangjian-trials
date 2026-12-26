#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "YangJianHUD.generated.h"

UCLASS()
class AYangJianHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
private:
	void Inscription(const FString& Value,float X,float Y,FLinearColor Tint,float Size);
	void DrawFerry(const class AYangJianCharacter* Hero,float Scale,float W,float H);
	void DrawTrial(const class UTrialFlow* Trial,float S,float W,float H);
	struct FTrailPoint
	{
		FVector Root;
		FVector Tip;
		double Time;
	};
	TArray<FTrailPoint> Trail;
	TArray<FTrailPoint> SpearTrail;
	TWeakObjectPtr<class USpearStance> LastStance;
	void DrawCombatEffects(const class AYangJianCharacter* Hero, float Scale);
};
