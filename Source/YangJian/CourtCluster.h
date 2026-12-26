#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CourtCluster.generated.h"

// One editable group per material and architectural element in the trial map.
UCLASS()
class ACourtCluster : public AActor
{
	GENERATED_BODY()
public:
	ACourtCluster();
	UPROPERTY(VisibleAnywhere, Category="Court")
	TObjectPtr<class UInstancedStaticMeshComponent> Pieces;
};
