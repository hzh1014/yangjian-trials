#pragma once

#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"

namespace LimbIK
{
	// Two-link solve with a pole direction. Preserve measured bone lengths and the ankle orientation.
	inline void Reach(UPoseableMeshComponent* Mesh,FName Root,FName Joint,FName End,FVector Target,FVector Pole,bool Foot=false)
	{
		constexpr auto Space = EBoneSpaces::WorldSpace;
		FTransform A = Mesh->GetBoneTransformByName(Root,Space);
		FTransform B = Mesh->GetBoneTransformByName(Joint,Space);
		FTransform C = Mesh->GetBoneTransformByName(End,Space);
		const FVector Upper = B.GetLocation()-A.GetLocation(), Lower = C.GetLocation()-B.GetLocation();
		const double L = Upper.Size(), R = Lower.Size();
		const FVector Offset = Target-A.GetLocation();
		if (L<1 || R<1 || Offset.IsNearlyZero()) return;
		const FVector Axis = Offset.GetSafeNormal();
		const double D = FMath::Clamp(Offset.Size(),FMath::Abs(L-R)+.1,L+R-.1);
		const double Along = (L*L-R*R+D*D)/(2*D);
		const FVector Out = FVector::VectorPlaneProject(Pole,Axis).GetSafeNormal();
		const FVector Bend = Axis*Along + Out*FMath::Sqrt(FMath::Max(0.,L*L-Along*Along));
		const FQuat Turn = FQuat::FindBetweenNormals(Lower.GetSafeNormal(),(Axis*D-Bend).GetSafeNormal());
		A.SetRotation(FQuat::FindBetweenNormals(Upper.GetSafeNormal(),Bend.GetSafeNormal())*A.GetRotation());
		B.SetLocation(A.GetLocation()+Bend);
		B.SetRotation(Turn*B.GetRotation());
		C.SetLocation(A.GetLocation()+Axis*D);
		if (!Foot) C.SetRotation(Turn*C.GetRotation());
		Mesh->SetBoneTransformByName(Root,A,Space);
		Mesh->SetBoneTransformByName(Joint,B,Space);
		Mesh->SetBoneTransformByName(End,C,Space);
	}
}
