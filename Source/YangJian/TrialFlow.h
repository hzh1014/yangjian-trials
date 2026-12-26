#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/SaveGame.h"
#include "TrialFlow.generated.h"

UCLASS()
class UTrialRecord : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Checkpoint = 0;
	UPROPERTY() int32 Clears = 0;
	UPROPERTY() int32 Limit = 1;
	UPROPERTY() int32 Quality = 1;
	UPROPERTY() bool Hints = true;
};

enum class ETrialPage : uint8 { Title, Playing, Pause, Settings, Passed, Complete, Failed };

UCLASS()
class UTrialFlow : public UActorComponent
{
	GENERATED_BODY()
public:
	UTrialFlow();
	void BindMenu(UInputComponent* Input);
	virtual void BeginPlay() override;
	virtual void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick) override;
	ETrialPage Page = ETrialPage::Title;
	int32 Stage = 0;
	int32 Selection = 0;
	int32 Retries = 0;
	float Elapsed = 0;
	bool SaveFailed = false;
	bool Journey = false;
	bool Lantern = false;
	float LanternFlash = 0;
	void CrossRiver();
	bool SpendLantern();
	UPROPERTY() TObjectPtr<UTrialRecord> Record;
	TArray<FString> Options() const;
	const TCHAR* StageName() const;
	void Restart();
private:
	UPROPERTY() TObjectPtr<class UYangJianCombat> Combat;
	ETrialPage Previous = ETrialPage::Title;
	FString Slot;
	float EndDelay = 0;
	bool InitialPause = false;
	bool CanSave = true;
	uint64 LastKey = MAX_uint64;
	void Apply();
	void Save();
	void StartStage(int32 Index);
	void Show(ETrialPage Next);
	void HandleKey(FKey Key);
};
