#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "RiverRules.h"
#include "RiverScene.generated.h"

class ADuelGuard;
class UBoxComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

// Spawned only for the side story. The scenery and all lights die with this actor.
UCLASS()
class ARiverArena : public AActor
{
	GENERATED_BODY()
public:
	ARiverArena();
	virtual void BeginPlay() override;
private:
	UPROPERTY() TObjectPtr<UBoxComponent> Floor;
	UPROPERTY() TObjectPtr<UMaterialInterface> Masonry;
	UPROPERTY() TObjectPtr<UMaterialInterface> Paving;
	UPROPERTY() TObjectPtr<UMaterialInterface> Horizon;
	UPROPERTY() TObjectPtr<UMaterialInterface> Water;
};

UCLASS()
class URiverSpirit : public USceneComponent
{
	GENERATED_BODY()
public:
	URiverSpirit();
	void Assemble(UMaterialInterface* Finish);
	void Present(const ADuelGuard& OwnerGuard,float Delta);
	void Telegraph(ERiverStrike Move,const FVector& Point);
	void Impact(ERiverStrike Move);
private:
	UPROPERTY() TObjectPtr<UMaterialInterface> Seal;
	UPROPERTY() TObjectPtr<UMaterialInterface> Cascade;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Metal;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MarkInk;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Spray;
	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<USceneComponent> Head;
	UPROPERTY() TObjectPtr<USceneComponent> LeftClaw;
	UPROPERTY() TObjectPtr<USceneComponent> RightClaw;
	UPROPERTY() TObjectPtr<USceneComponent> Mark;
	UPROPERTY() TObjectPtr<USceneComponent> Mist;
	UPROPERTY() TObjectPtr<USceneComponent> Surge;
	UPROPERTY() TObjectPtr<USceneComponent> Rage;
	UPROPERTY() TObjectPtr<USceneComponent> Halo;
	UPROPERTY() TObjectPtr<USceneComponent> ActiveWave;
	float Clock=0;
	float Burst=0;
	float RageTime=0;
};
