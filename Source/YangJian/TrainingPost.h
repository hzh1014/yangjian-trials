#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingVisuals.h"
#include "TrainingPost.generated.h"

class UYangJianCombat;

UCLASS()
class ATrainingPost : public AActor
{
	GENERATED_BODY()

public:
	ATrainingPost();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	void Hit(int32 Damage, UYangJianCombat* Attacker);
	bool CanReach(const AActor* Player, float Range) const;
	static constexpr float CounterDelay = 0.9f;
	static constexpr float CounterRange = 300;
	int32 Health = 120;
	int32 LastDamage = 0;
	float Flash = 0;
	float Warning = 0;
	float Burst = 0;
	float Respawn = 0;

private:
	UPROPERTY()
	FTrainingShapes Shapes;
	UPROPERTY()
	TObjectPtr<USceneComponent> Body;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Wood;
	TWeakObjectPtr<UYangJianCombat> Trainee;
	int32 Hits = 0;
};
