#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SpearStance.generated.h"

class ADuelGuard;
class UPoseableMeshComponent;
class UMaterialInstanceDynamic;
enum class ESpearMove : uint8;

// Uses the guard's existing movement and reaction animation as the foundation for the arms.
UCLASS()
class USpearStance : public UActorComponent
{
	GENERATED_BODY()
public:
	USpearStance();
	void Equip(ADuelGuard* Guard,USceneComponent* Weapon,UMaterialInstanceDynamic* Material);
	void Prepare(ESpearMove Attack);
	void Contact();
	void Parried();
	void Drop();
	virtual void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick) override;
	FVector Tip() const;
	float Momentum() const;
	float GroundBurst() const { return ShockTime/.24f; }
	FVector ShockOrigin=FVector::ZeroVector;
	float ShockYaw=0;
private:
	UPROPERTY() TObjectPtr<ADuelGuard> Fighter;
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Body;
	UPROPERTY() TObjectPtr<USceneComponent> Spear;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glow;

	struct FStance
	{
		FVector Grip;
		float Pitch, Yaw, Lean, Twist, Step;
	};
	static FStance Blend(const FStance& A,const FStance& B,float T);
	static FStance Rest();
	static FStance Draw(ESpearMove Attack);
	static FStance Strike(ESpearMove Attack);
	FStance Current=Rest();
	FStance Entry=Rest();
	FStance Wound=Rest();
	float GuardBeat=0;
	float ShockTime=0;
	float Rebound=0;
	float Stride=0;
	float Flare=0;
	bool OnFloor=false;
	bool DrawSound=false;
	uint8 Lowered=0;

	void Pose(const FStance& PoseData,bool Sample);
	FStance StepStance(float Delta);
};
