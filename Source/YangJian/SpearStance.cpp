#include "SpearStance.h"
#include "DuelGuard.h"
#include "LimbIK.h"
#include "YangJian.h"
#include "YangJianCombat.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SpearAudio.h"

namespace
{
	const TCHAR* MoveName(ESpearMove Move)
	{
		switch (Move)
		{
		case ESpearMove::Charge: return TEXT("charge");
		case ESpearMove::Sweep: return TEXT("sweep");
		default: return TEXT("thrust");
		}
	}
}

USpearStance::USpearStance()
{
	PrimaryComponentTick.bCanEverTick=true;
	PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void USpearStance::Equip(ADuelGuard* Guard,USceneComponent* Weapon,UMaterialInstanceDynamic* Material)
{
	Fighter=Guard;
	Glow=Material;
	Spear=Weapon;
	auto* Source=Guard->GetMesh();
	Body=NewObject<UPoseableMeshComponent>(Guard);
	Body->SetupAttachment(Guard->GetRootComponent());
	Body->SetSkinnedAssetAndUpdate(Source->GetSkeletalMeshAsset());
	Body->SetRelativeTransform(Source->GetRelativeTransform());
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCanEverAffectNavigation(false);
	for (int I=0;I<Source->GetNumMaterials();++I) Body->SetMaterial(I,Source->GetMaterial(I));
	Body->RegisterComponent();
	TArray<USceneComponent*> Plates;
	Source->GetChildrenComponents(false,Plates);
	for (auto* Plate:Plates)
	{
		if (Plate==Weapon)
			Plate->AttachToComponent(Guard->GetRootComponent(),FAttachmentTransformRules::KeepRelativeTransform);
		else if (Plate->GetAttachSocketName()!=NAME_None)
			Plate->AttachToComponent(Body,FAttachmentTransformRules::KeepRelativeTransform,Plate->GetAttachSocketName());
	}
	Source->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Source->SetVisibility(false);
	AddTickPrerequisiteComponent(Source);
	AddTickPrerequisiteActor(Guard);
	Pose(Current,false);
	UE_LOG(LogYangJian,Log,TEXT("Spear stance ready"));
}

USpearStance::FStance USpearStance::Blend(const FStance& A,const FStance& B,float T)
{
	T=FMath::Clamp(T,0.f,1.f);
	return {FMath::Lerp(A.Grip,B.Grip,T),FMath::Lerp(A.Pitch,B.Pitch,T),FMath::Lerp(A.Yaw,B.Yaw,T),
		FMath::Lerp(A.Lean,B.Lean,T),FMath::Lerp(A.Twist,B.Twist,T),FMath::Lerp(A.Step,B.Step,T)};
}

USpearStance::FStance USpearStance::Rest()
{
	return {{27,5,14},36,-38,-4,9,0};
}

USpearStance::FStance USpearStance::Draw(ESpearMove Attack)
{
	switch (Attack)
	{
	case ESpearMove::Charge: return {{12,11,57},94,17,13,24,.08f};
	case ESpearMove::Sweep: return {{15,23,19},-9,93,-14,51,-.22f};
	default: return {{9,21,10},3,16,-16,34,-.2f};
	}
}

USpearStance::FStance USpearStance::Strike(ESpearMove Attack)
{
	switch (Attack)
	{
	case ESpearMove::Charge: return {{44,1,21},-4,0,-24,-11,1.1f};
	case ESpearMove::Sweep: return {{37,3,19},0,1,-16,-11,.62f};
	default: return {{39,2,18},-2,0,-20,-15,.83f};
	}
}

void USpearStance::Prepare(ESpearMove Attack)
{
	Entry=Current;
	Wound=Draw(Attack);
	DrawSound=false;
}

void USpearStance::Contact()
{
	Current=Strike(Fighter->Move);
	GuardBeat=.092f;
	Flare=.17f;
	if (Fighter->Move==ESpearMove::Charge)
	{
		ShockOrigin=Fighter->GetActorLocation()-FVector(0,0,93);
		ShockYaw=Fighter->GetActorRotation().Yaw;
		ShockTime=.24f;
	}
	// The AI can move straight on to a sweep in this same tick. Present the contact
	// pose first so the end of the preceding strike is visible at every frame rate.
	Pose(Current,true);
}

void USpearStance::Parried()
{
	Rebound=.33f;
	ShockTime=0;
	UE_LOG(LogYangJian,Log,TEXT("Spear recoil"));
}

void USpearStance::Drop()
{
	OnFloor=true;
	ShockTime=0;
	Spear->SetVisibility(false);
}

FVector USpearStance::Tip() const
{
	return Spear->GetComponentTransform().TransformPosition({190,0,0});
}

float USpearStance::Momentum() const
{
	if (OnFloor || Rebound>0) return 0;
	if (GuardBeat>0) return 1;
	if (Fighter->Phase!=EGuardPhase::Windup) return FMath::Clamp(Flare/.17f,0.f,1.f);
	return 1-FMath::SmoothStep(.08f,.32f,Fighter->Remaining/Fighter->WarningTime);
}

USpearStance::FStance USpearStance::StepStance(float Delta)
{
	const auto Phase=Fighter->Phase;
	const uint8 Lower=Phase==EGuardPhase::Broken ? 2 : Phase==EGuardPhase::Pinned ? 1 : 0;
	if (Lower!=Lowered && Lower)
	{
		UE_LOG(LogYangJian,Log,TEXT("Spear lowered reason=%s"),Lower==2 ? TEXT("break") : TEXT("pin"));
	}
	Lowered=Lower;
	if (Rebound>0)
	{
		const float F=FMath::Sin(UE_PI*FMath::Clamp(Rebound/.33f,0.f,1.f));
		return Blend(Current,{{20,19,42},59,53,9,39,-.18f},F*Delta*26);
	}
	if (Lower)
	{
		const FStance Down=Lower==2 ? FStance{{28,16,2},-24,29,-37,14,.8f} :
			FStance{{21,-11,14},-15,-68,-17,-34,.24f};
		return Blend(Current,Down,Delta*15);
	}
	if (GuardBeat>0) return Current;
	if (Phase==EGuardPhase::Windup)
	{
		const float T=FMath::Clamp(1-Fighter->Remaining/Fighter->WarningTime,0.f,1.f);
		const float Apex=Fighter->Move==ESpearMove::Charge ? .73f : Fighter->Move==ESpearMove::Sweep ? .59f : .69f;
		if (T<Apex) return Blend(Entry,Wound,FMath::SmoothStep(.05f,Apex*.83f,T));
		if (!DrawSound)
		{
			DrawSound=true;
			SpearAudio::Swing(Spear,Fighter->Move);
		}
		return Blend(Wound,Strike(Fighter->Move),FMath::SmoothStep(Apex,1.f,T));
	}
	if (Phase==EGuardPhase::Recover)
	{
		const float Hold=Fighter->Move==ESpearMove::Sweep ? .43f : .37f;
		if (Fighter->Remaining>Hold)
		{
			const FStance After=Fighter->Move==ESpearMove::Sweep ? FStance{{21,-17,12},-7,-73,-10,-39,.48f} :
				Fighter->Move==ESpearMove::Charge ? FStance{{32,-5,3},-27,-9,-34,-20,.95f} : Rest();
			return Blend(Current,After,Delta*14);
		}
	}
	FStance Idle=Rest();
	const float Run=FMath::Clamp(float(Fighter->GetVelocity().Size2D()/315.),0.f,1.f);
	Stride+=Delta*(3+Run*11);
	Idle.Grip+=FVector(0,4*Run*FMath::Sin(Stride),2*FMath::Cos(Stride));
	Idle.Pitch+=Run*(6*FMath::Sin(Stride)-19);
	Idle.Lean-=8*Run;
	if (Phase==EGuardPhase::Stagger)
	{
		Idle.Yaw-=24;
		Idle.Lean+=14;
	}
	return Blend(Current,Idle,Delta*9);
}

void USpearStance::Pose(const FStance& PoseData,bool Sample)
{
	auto* Source=Fighter->GetMesh();
	Body->SetRelativeTransform(Source->GetRelativeTransform());
	Body->CopyPoseFromSkeletalComponent(Source);
	if (OnFloor) { Body->RefreshBoneTransforms(); return; }
	const FQuat Basis=Fighter->GetActorQuat();
	constexpr auto Space=EBoneSpaces::WorldSpace;
	FTransform Spine=Body->GetBoneTransformByName(TEXT("spine_01"),Space);
	const FQuat Turn=Basis*FRotator(PoseData.Lean,PoseData.Twist,0).Quaternion()*Basis.Inverse();
	Spine.SetRotation(Turn*Spine.GetRotation());
	Body->SetBoneTransformByName(TEXT("spine_01"),Spine,Space);

	const FVector Center=Fighter->GetActorLocation()+Basis.RotateVector(PoseData.Grip);
	const FQuat Aim=Basis*FRotator(PoseData.Pitch,PoseData.Yaw,0).Quaternion();
	const FVector Grip=Aim.GetForwardVector()*18;
	const FVector Rear=Center-Grip, Front=Center+Grip;
	Spear->SetWorldLocationAndRotation(Rear,Aim);
	LimbIK::Reach(Body,TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),Rear,Basis.RotateVector({-.65,.75,-1}));
	LimbIK::Reach(Body,TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),Front,Basis.RotateVector({-.65,-.75,-1}));
	if (FMath::Abs(PoseData.Step)>.01f)
	{
		const FVector Foot=Body->GetBoneTransformByName(TEXT("foot_l"),Space).GetLocation();
		LimbIK::Reach(Body,TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),Foot+
			Basis.RotateVector({21*PoseData.Step,-9*PoseData.Step,0}),Basis.GetForwardVector(),true);
	}
	Body->RefreshBoneTransforms();
	if (Sample)
	{
		const double Left=FVector::Distance(Body->GetBoneTransformByName(TEXT("hand_l"),Space).GetLocation(),Front);
		const double Right=FVector::Distance(Body->GetBoneTransformByName(TEXT("hand_r"),Space).GetLocation(),Rear);
		const FVector TipLocal=Fighter->GetActorTransform().InverseTransformPosition(Tip());
		const FRotator Measured=Basis.UnrotateVector(Spear->GetForwardVector()).Rotation();
		UE_LOG(LogYangJian,Log,TEXT("Spear contact move=%s grip=%.2f tilt=%.2f sweep=%.2f reach=%.1f"),
			MoveName(Fighter->Move),FMath::Max(Left,Right),Measured.Pitch,Measured.Yaw,TipLocal.X);
	}
}

void USpearStance::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Delta,Type,Tick);
	if (!Fighter || !Fighter->Duel || Fighter->Duel->StopTime>0) return;
	if (OnFloor) { Pose(Current,false); return; }
	GuardBeat=FMath::Max(0.f,GuardBeat-Delta);
	Rebound=FMath::Max(0.f,Rebound-Delta);
	Flare=FMath::Max(0.f,Flare-Delta);
	ShockTime=FMath::Max(0.f,ShockTime-Delta);
	Current=StepStance(Delta);
	Pose(Current,false);
	const float Wind=Fighter->Phase==EGuardPhase::Windup ? 1-Fighter->Remaining/Fighter->WarningTime : 0;
	Glow->SetScalarParameterValue(TEXT("Radiance"),Fighter->Enraged() ? 2.8f+Wind*7 : .85f+Wind*9);
}
