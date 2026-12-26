#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingVisuals.h"
#include "SkyHound.generated.h"

class UYangJianCombat;

UCLASS()
class ASkyHound : public AActor
{
	GENERATED_BODY()
public:
	ASkyHound();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	void Recall(UYangJianCombat* OwnerCombat);
	void Command();
	static constexpr float Recovery = 5.f;
	float Cooldown = 0;
	float Leap = 0;
	float Denied = 0;

private:
	UPROPERTY()
	FTrainingShapes Shapes;
	UPROPERTY()
	TObjectPtr<UYangJianCombat> Combat;
	UPROPERTY()
	TObjectPtr<USceneComponent> Body;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Legs;
	UPROPERTY()
	TObjectPtr<USceneComponent> Tail;
	FVector Takeoff;
	float Stride = 0;
	uint64 LastInput = MAX_uint64;
	FVector Heel() const;
	FVector Ground(FVector Position) const;
	bool ClearPath(FVector End) const;
	void Pose(float Delta, float Speed, bool Pin);
};
