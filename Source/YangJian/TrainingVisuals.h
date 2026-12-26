#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "TrainingVisuals.generated.h"

// Shared prototype primitives, hard-referenced by both class defaults for cooking.
USTRUCT()
struct FTrainingShapes
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cylinder;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cone;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Paint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Regalia;

	void Load();
	UMaterialInstanceDynamic* Part(USceneComponent* Parent, UStaticMesh* Shape, FVector Size,
		FVector Center, FLinearColor Color, FRotator Rotation = FRotator::ZeroRotator) const;
};

UCLASS()
class UPracticeBlade : public USceneComponent
{
	GENERATED_BODY()

public:
	UPracticeBlade();
	virtual void BeginPlay() override;
	virtual void TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;

	UPROPERTY()
	TObjectPtr<class UPoseableMeshComponent> Body;

	void RememberGrip();
	void BlendGrip(float Weight);

private:
	TArray<FTransform> GripPose;
	float Recover = 0;
	float CarrySpeed = 0;
	float Stride = 0;
	float GuardWeight = 0;
	float WindupWeight = 0;
	UPROPERTY()
	FTrainingShapes Shapes;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Armor;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Glow;
	UPROPERTY()
	TObjectPtr<USceneComponent> Mantle;
	float WindPhase = 0;
	float LastYaw = 0;
	float CapeSway = 0;
	float CapeLift = 0;
};
