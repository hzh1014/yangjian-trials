#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FerryLanding.generated.h"

class UMaterialInterface;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;

// All journey progress belongs to this visit. Normal trial saves are deliberately independent.
UCLASS()
class AFerryLanding : public AActor
{
	GENERATED_BODY()
public:
	AFerryLanding();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;

	static constexpr double DeckZ=4800;
	static constexpr float SightDuration=6.5f;
	FVector Site(int32 Index) const;
	int32 NextSite(FVector From) const;
	bool Near(FVector From,int32 Index) const;
	void Reveal();
	void Guide(FVector From);
	bool Tend(FVector From);
	bool IsLit(int32 Index) const { return (Lights & (1<<Index))!=0; }
	int32 Count() const { return int32(IsLit(0))+int32(IsLit(1)); }
	int32 Tracking=INDEX_NONE;
	float Sight=0;
	float MessageTime=0;
	FString Message;

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Deck;
	UPROPERTY() TObjectPtr<UMaterialInterface> Timber;
	UPROPERTY() TObjectPtr<UMaterialInterface> Masonry;
	UPROPERTY() TObjectPtr<UMaterialInterface> Horizon;
	UPROPERTY() TObjectPtr<UMaterialInterface> Water;
	UPROPERTY() TObjectPtr<UMaterialInterface> Lotus;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Circles;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Wicks;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Vessels;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Seals;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Flames;
	uint8 Lights=0;
	float Age=0;
	float OarDelay=4.4f;
	void Say(const TCHAR* Text);
	void BuildDock();
	void BuildSites();
	void UpdateLights();
};
