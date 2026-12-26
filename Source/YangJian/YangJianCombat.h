#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "YangJianCombat.generated.h"

class AYangJianCharacter;
class ATrainingPost;
class UAnimSequence;

enum class EYJArena : uint8 { Court, River, Ferry };
enum class EYJAction : uint8 { Idle, Light1, Light2, Light3, Heavy, Roll, Thrust, Plunge };

UCLASS()
class UYangJianCombat : public UActorComponent
{
	GENERATED_BODY()

public:
	UYangJianCombat();
	virtual void BeginPlay() override;
	virtual void TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;

	void Light();
	void Heavy();
	void ReleaseHeavy();
	float Charge() const;
	bool IsPowerStrike() const { return Action==EYJAction::Thrust || Action==EYJAction::Plunge; }
	bool IsHeavyStrike() const { return Action==EYJAction::Heavy || IsPowerStrike(); }
	void Dodge();
	void ReceiveCounter();
	void RaiseGuard();
	void LowerGuard();
	void Execute();
	bool CanExecute() const;
	bool Blocking = false;
	bool Executing = false;
	float ParryTime = 0;
	float DefenseFlash = 0;
	enum class EDefense { Block, Parry, Eye, Exhausted, Execute };
	EDefense Defense = EDefense::Block;
	void ToggleDuel();
	void ChallengeElite();
	void ToggleLock();
	void LockInput();
	void Retry();
	void OpenEye();
	void CallHound();
	void HoundHit();
	UPROPERTY()
	TObjectPtr<class ASkyHound> Hound;
	bool WeakPoint() const;
	static constexpr float EyeCost = 60;
	static constexpr float EyeDuration = 2;
	float Spirit = 100;
	float EyeTime = 0;
	float LowSpirit = 0;
	float InsightFlash = 0;
	int32 InsightDamage = 0;
	bool Locked = false;
	UPROPERTY()
	TObjectPtr<class ADuelGuard> Enemy;
	bool IsBusy() const { return Action != EYJAction::Idle || Knockout > 0; }
	float ImpactPhase() const;
	bool IsRolling() const { return Action == EYJAction::Roll; }
	EYJAction GetAction() const { return Action; }
	float Progress() const;
	bool HasFollowUp() const;
	bool Chained = false;
	float StrikeFocus(FVector& Point) const;
	float Health = 100;
	float Stamina = 100;
	float Hurt = 0;
	float Exhausted = 0;
	float Knockout = 0;
	float PerfectTime = 0;
	float StopTime = 0;
	float SparkTime = 0;
	FVector Contact = FVector::ZeroVector;
	bool HeavyContact = false;
	UPROPERTY()
	TObjectPtr<ATrainingPost> Target;
	UPROPERTY() TObjectPtr<class AFerryLanding> Ferry;

private:
	friend class UTrialFlow;
	bool Defend();
	float ParryCooldown = 0;
	void BladeImpact(FVector Center, bool Heavy);
	void TickFeedback(float Delta);
	float HeldProgress = 0;
	void CloseEye();
	void TickEye(float Delta);
	uint64 ModeFrame = MAX_uint64;
	uint64 LockFrame = MAX_uint64;
	FTransform Spawn;
	UPROPERTY() TObjectPtr<AActor> RiverArena;
	float Shake = 0;
	void ResetArena(bool DuelMode, bool Elite = false,EYJArena Arena = EYJArena::Court);
	void SpawnPost();
	void Impact(bool Strong);
	void UpdateCamera(float Delta);
	UPROPERTY()
	TObjectPtr<UAnimSequence> FallClip;
	UPROPERTY()
	TObjectPtr<AYangJianCharacter> Hero;
	void Advance(float Previous);
	void AimStrike(float Range);
	bool ChargeHeavy(float& Delta);
	bool HeavyHeld = false;
	float ChargeTime = 0;
	float AirTime = 0;

	EYJAction Action = EYJAction::Idle;
	EYJAction NextLight = EYJAction::Light1;
	bool bQueued = false;
	bool bLinkPose = false;
	bool bCancelRequested = false;
	FVector CancelDirection = FVector::ZeroVector;
	bool bStruck = false;
	bool bAssisted = false;
	float Elapsed = 0;
	float ChainWindow = 0;
	float RegenDelay = 0;
	FVector RollDirection = FVector::ZeroVector;

	void Start(EYJAction Move);
	void Finish();
	void Strike();
	void UpdateRoll(float Previous);
	void PoseRoll(float Phase);
};
