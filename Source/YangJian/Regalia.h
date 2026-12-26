#pragma once
#include "CoreMinimal.h"

namespace Regalia
{
	USceneComponent* Guard(USkeletalMeshComponent* Mesh, UMaterialInterface* Cloth, UMaterialInterface* Finish, bool Elite);
	USceneComponent* Dress(USkeletalMeshComponent* Mesh, UMaterialInterface* Cloth, UMaterialInstanceDynamic* Finish,
		TArray<TObjectPtr<USceneComponent>>& Armor);
	void Blade(USceneComponent* Parent, UMaterialInterface* Finish);
	void Hound(USceneComponent* Parent, UMaterialInterface* Finish);
	void Leg(USceneComponent* Parent, UMaterialInterface* Finish, bool Hind);
	void Tail(USceneComponent* Parent, UMaterialInterface* Finish);
}
