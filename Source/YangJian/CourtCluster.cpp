#include "CourtCluster.h"
#include "Components/InstancedStaticMeshComponent.h"

ACourtCluster::ACourtCluster()
{
	Pieces = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Pieces"));
	SetRootComponent(Pieces);
	Pieces->SetMobility(EComponentMobility::Static);
	Pieces->SetCanEverAffectNavigation(false);
	Pieces->SetCollisionProfileName(TEXT("NoCollision"));
}
