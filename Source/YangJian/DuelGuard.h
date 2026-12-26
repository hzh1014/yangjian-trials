#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RiverRules.h"
#include "DuelGuard.generated.h"

class UYangJianCombat;
class UAnimSequence;

enum class EGuardPhase : uint8 { Watch, Pursuit, Windup, Recover, Stagger, Pinned, Broken, Dead };
enum class ESpearMove : uint8 { Thrust, Sweep, Charge };

UCLASS()
class ADuelGuard : public ACharacter
{
	GENERATED_BODY()
public:
	ADuelGuard();
	virtual void Tick(float Delta) override;
	bool InReach(float Range) const;
	void InitializeGuard(UYangJianCombat* OwnerCombat,bool IsElite,bool IsRiver=false);
	void Hit(int32 Damage, bool Heavy = false, bool Insight = false, int32 Pressure = 0);
	void Parry(bool Eye);
	void Execute(int32 Damage);
	UPROPERTY() TObjectPtr<class USpearStance> Stance;
	bool Elite = false;
	bool Boss = false;
	using ETide = ERiverStrike;
	ETide Tide = ETide::Claw;
	float Rise = 0;
	bool WaterAttack() const { return Boss && Phase==EGuardPhase::Windup && Tide!=ETide::Claw; }
	bool Vein() const { return WaterAttack() && Remaining <= WarningTime*.72f; }
	bool InFlood(const FVector& Position) const
	{
		return WaterAttack() && River::Flooded(Tide,FVector::Dist2D(Position,Pool));
	}
	bool Enraged() const { return Elite && Health <= MaxHealth/2; }
	int32 MaxHealth = 120;
	int32 Guard = 100;
	ESpearMove Move = ESpearMove::Thrust;
	int32 StrikeDamage() const;
	float SpearRange() const;
	float SpearCos() const;
	float WarningTime = .83f;
	UPROPERTY()
	TObjectPtr<UYangJianCombat> Duel;
	EGuardPhase Phase = EGuardPhase::Watch;
	int32 Health = 120;
	float Remaining = 0;
	float Flash = 0;
	float Recoil = 0;
	static constexpr float Windup = .83f;
	static constexpr float PinTime = 1.2f;
private:
	bool DamageGuard(int32 Amount);
	bool NextCharge = false;
	void TickRiver(float Delta);
	UPROPERTY() TObjectPtr<class URiverSpirit> SpiritBody;
	int32 Pattern = 0;
	FVector Pool = FVector::ZeroVector;
	void Telegraph(ESpearMove Attack);
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Coat;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Finish;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Glow;
	FVector Push = FVector::ZeroVector;
	float PushTime = 0;
	UPROPERTY()
	TObjectPtr<UAnimSequence> Flinch;
	bool Settled = false;
	void PlayMove(UAnimSequence* Clip, float Duration);
};
