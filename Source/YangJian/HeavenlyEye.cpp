#include "YangJianCombat.h"
#include "DuelGuard.h"
#include "FerryLanding.h"
#include "YangJian.h"

void UYangJianCombat::OpenEye()
{
	if (Ferry) { Ferry->Reveal(); return; }
	if (EyeTime > 0 || Health <= 0 || !Enemy || !Enemy->Health) return;
	if (Spirit < EyeCost)
	{
		LowSpirit = .55f;
		UE_LOG(LogYangJian,Log,TEXT("Spirit low"));
		return;
	}
	LowSpirit = 0;
	Spirit -= EyeCost;
	EyeTime = EyeDuration;
	// Only the guard's clock changes. Player actions, immunity and HUD use world time.
	Enemy->CustomTimeDilation = .4f;
	UE_LOG(LogYangJian,Log,TEXT("Eye opened spirit=%.0f"),Spirit);
}

void UYangJianCombat::CloseEye()
{
	if (EyeTime <= 0) return;
	if (Enemy) Enemy->CustomTimeDilation = 1;
	EyeTime = 0;
	UE_LOG(LogYangJian,Log,TEXT("Eye closed"));
}

void UYangJianCombat::TickEye(float Delta)
{
	InsightFlash = FMath::Max(0.f,InsightFlash-Delta);
	LowSpirit = FMath::Max(0.f,LowSpirit-Delta);
	if (EyeTime > 0)
	{
		if (EyeTime <= Delta || !Enemy || !Enemy->Health || Health <= 0) CloseEye();
		else EyeTime -= Delta;
	}
	else if (Enemy && Health > 0 && Enemy->Health)
		Spirit = FMath::Min(100.f,Spirit+10*Delta);
}

bool UYangJianCombat::WeakPoint() const
{
	if (EyeTime <= 0 || !Enemy || Enemy->Remaining <= 0) return false;
	if (Enemy->WaterAttack()) return Enemy->Vein() && Enemy->InReach(1250);
	const bool Opening = Enemy->Phase == EGuardPhase::Pinned || Enemy->Phase == EGuardPhase::Broken ||
		(Enemy->Phase == EGuardPhase::Windup && Enemy->Remaining <= .5f);
	return Opening && Enemy->InReach(1250);
}
