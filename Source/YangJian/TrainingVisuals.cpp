#include "TrainingVisuals.h"
#include "Regalia.h"
#include "LimbIK.h"
#include "Components/PoseableMeshComponent.h"
#include "YangJianCharacter.h"
#include "YangJianCombat.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

void FTrainingShapes::Load()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Round(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Point(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Cylinder = Round.Object;
	Cube = Box.Object;
	Cone = Point.Object;
	Paint = Material.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Finish(TEXT("/Game/YangJian/Regalia/M_Regalia.M_Regalia"));
	Regalia = Finish.Object;
}

UMaterialInstanceDynamic* FTrainingShapes::Part(USceneComponent* Parent, UStaticMesh* Shape, FVector Size,
	FVector Center, FLinearColor Color, FRotator Rotation) const
{
	auto* Piece = NewObject<UStaticMeshComponent>(Parent->GetOwner());
	Piece->SetupAttachment(Parent);
	Piece->SetStaticMesh(Shape);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetGenerateOverlapEvents(false);
	Piece->SetCanEverAffectNavigation(false);
	Piece->SetRelativeTransform(FTransform(Rotation, Center, Size / 100));
	auto* Material = Piece->CreateDynamicMaterialInstance(0, Paint);
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Piece->RegisterComponent();
	return Material;
}

UPracticeBlade::UPracticeBlade()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	Shapes.Load();
	// The engine's basic shape material has no cooked skeletal mesh permutation.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Coat(TEXT("/Game/YangJian/Regalia/M_Undercoat.M_Undercoat"));
	Shapes.Paint = Coat.Object;
}

void UPracticeBlade::BeginPlay()
{
	Super::BeginPlay();
	auto* Hero = CastChecked<AYangJianCharacter>(GetOwner());
	Glow = UMaterialInstanceDynamic::Create(Shapes.Regalia,this);
	Mantle = Regalia::Dress(Hero->GetMesh(),Shapes.Paint,Glow,Armor);
	Regalia::Blade(this,Glow);
	auto* Source = Hero->GetMesh();
	Body = NewObject<UPoseableMeshComponent>(Hero);
	Body->SetupAttachment(Hero->GetRootComponent());
	Body->SetSkinnedAssetAndUpdate(Source->GetSkeletalMeshAsset());
	Body->SetRelativeTransform(Source->GetRelativeTransform());
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 I=0; I<Source->GetNumMaterials(); ++I)
		Body->SetMaterial(I,Source->GetMaterial(I));
	Body->RegisterComponent();
	for (auto& Part : Armor)
		Part->AttachToComponent(Body,FAttachmentTransformRules::KeepRelativeTransform,Part->GetAttachSocketName());
	// The animation graph still supplies locomotion and death under the weapon pose.
	Source->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Source->SetVisibility(false);
	LastYaw = Hero->GetActorRotation().Yaw;
}

namespace
{
	struct FBladePose
	{
		FVector Center;
		float Yaw, Pitch, Twist, Lean;
	};

	FBladePose Blend(const FBladePose& A,const FBladePose& B,float T)
	{
		return {FMath::Lerp(A.Center,B.Center,T),FMath::Lerp(A.Yaw,B.Yaw,T),
			FMath::Lerp(A.Pitch,B.Pitch,T),FMath::Lerp(A.Twist,B.Twist,T),FMath::Lerp(A.Lean,B.Lean,T)};
	}

	const FBladePose Coil={{4,20,6},24,1,43,-22};

	FBladePose BladeForm(EYJAction Action,float T,float Hit,float Breath,float Speed,float Stride,bool Chained,bool Queue)
	{
		const float Swing = Speed*FMath::Sin(Stride);
		const FBladePose Ready = {{26-5*Speed,4+3*Swing,17+Breath+2*Speed*FMath::Cos(2*Stride)},
			-39-12*Speed+4*Swing,30-Speed*13,9+6*Swing,-4-7*Speed};
		const FBladePose LeftTurn = {{19,-17,24},-79,14,-36,-6};
		const FBladePose RightTurn = {{19,21,11},64,-22,36,-14};
		const auto& Entry = Action==EYJAction::Thrust ? Coil : Chained ? (Action==EYJAction::Light2 ? LeftTurn : RightTurn) : Ready;
		const auto& Exit = Queue ? (Action==EYJAction::Light1 ? LeftTurn : RightTurn) : Ready;
		FBladePose Draw, Cut, Follow;
		switch (Action)
		{
		case EYJAction::Light1:
			Draw = {{19,24,25},65,10,38,-5};
			Cut = {{42,3,22},0,0,-8,-12};
			Follow = {{22,-19,19},-79,-4,-39,-9};
			break;
		case EYJAction::Light2:
			Draw = {{18,-17,33},-78,35,-34,-4};
			Cut = {{42,0,24},0,-2,8,-13};
			Follow = {{21,21,10},72,-19,40,-10};
			break;
		case EYJAction::Light3:
			Draw = {{19,21,9},52,-24,33,-18};
			Cut = {{44,1,21},0,0,-6,-15};
			Follow = {{19,-14,46},-51,59,-32,5};
			break;
		case EYJAction::Thrust:
			Draw = {{4,20,7},20,2,51,-20};
			Cut = {{49,-2,22},0,0,-22,-27};
			Follow = {{38,-6,19},-6,3,-32,-20};
			break;
		case EYJAction::Plunge:
			Draw = {{12,0,65},-7,122,18,12};
			Cut = {{42,2,19},0,-11,-12,-26};
			Follow = {{32,-5,-5},-12,-34,-18,-32};
			break;
		case EYJAction::Heavy:
			Draw = {{17,6,60},14,86,21,9};
			Cut = {{46,1,26},0,-3,-9,-17};
			Follow = {{32,-5,4},-10,-25,-16,-23};
			break;
		default: return Ready;
		}
		const float Apex = Hit*(Action==EYJAction::Heavy ? .66f : .45f);
		const float End = Hit+.21f;
		if (T<Apex) return Blend(Entry,Draw,FMath::SmoothStep(0.f,Apex,T));
		if (T<Hit) return Blend(Draw,Cut,FMath::SmoothStep(Apex,Hit,T));
		if (T<End) return Blend(Cut,Follow,FMath::SmoothStep(Hit,End,T));
		return Blend(Follow,Exit,FMath::SmoothStep(Queue ? .68f : End,1.f,T));
	}


}

void UPracticeBlade::RememberGrip()
{
	GripPose = Body->GetBoneSpaceTransforms();
}

void UPracticeBlade::BlendGrip(float Weight)
{
	if (Weight>=1 || GripPose.Num()!=Body->BoneSpaceTransforms.Num()) return;
	// Blend local transforms so the skeleton keeps its proportions as the arms tuck in.
	for (int32 I=0; I<GripPose.Num(); ++I)
	{
		const FTransform Target = Body->BoneSpaceTransforms[I];
		Body->BoneSpaceTransforms[I].Blend(GripPose[I],Target,Weight);
	}
}

void UPracticeBlade::TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	Super::TickComponent(Delta,TickType,ThisTick);
	auto* Hero = CastChecked<AYangJianCharacter>(GetOwner());
	const auto* Combat = Hero->Combat.Get();
	const bool Show = !Combat->IsRolling() && Combat->Health>0;
	if (IsVisible()!=Show) SetVisibility(Show,true);
	if (Mantle->IsVisible()!=Show) Mantle->SetVisibility(Show);
	Glow->SetScalarParameterValue(TEXT("Radiance"),Combat->EyeTime>0 || Combat->Executing || Combat->IsPowerStrike() ? 11.f : Combat->ParryTime>0 ? 6.f : .72f+Combat->Charge()*12.f);
	if (!Combat->IsRolling())
	{
		Body->SetRelativeTransform(Hero->GetMesh()->GetRelativeTransform());
		Body->CopyPoseFromSkeletalComponent(Hero->GetMesh());
	}
	if (!Show)
	{
		Recover = Combat->IsRolling() ? .12f : 0;
		LastYaw = Hero->GetActorRotation().Yaw;
		Body->RefreshBoneTransforms();
		return;
	}

	if (Recover>0) RememberGrip();
	Recover = FMath::Max(0.f,Recover-Delta);
	const float Rise = 1-FMath::SmoothStep(0.f,.12f,Recover);
	SetRelativeScale3D(FVector(.25f+.75f*Rise));
	WindPhase += Delta*4;
	const float Speed = FMath::Min(1.f,float(Hero->GetVelocity().Size2D()/650));
	const float T = Combat->Progress(), Hit = Combat->ImpactPhase();
	CarrySpeed = FMath::FInterpTo(CarrySpeed,Speed,Delta,10.f);
	Stride = FMath::Fmod(Stride+Delta*Speed*15.f,2.f*UE_PI);
	auto Pose = BladeForm(Combat->GetAction(),T,Hit,FMath::Sin(WindPhase*.57f),CarrySpeed,Stride,
		Combat->Chained,Combat->HasFollowUp());
	WindupWeight = FMath::FInterpConstantTo(WindupWeight,Combat->Charge()>0 ? 1.f : 0.f,Delta,6.f);
	if (WindupWeight>0 && Combat->GetAction()==EYJAction::Heavy) Pose=Blend(Pose,Coil,WindupWeight);
	GuardWeight = FMath::FInterpConstantTo(GuardWeight,Combat->Blocking ? 1.f : 0.f,Delta,12.f);
	if (GuardWeight>0)
	{
		const float Brace = FMath::Max(0.f,(Combat->DefenseFlash-.45f)*5);
		Pose = Blend(Pose,{{34-7*Brace,1,32+6*Brace},-83,13+12*Brace,4,-10+7*Brace},GuardWeight);
	}
	if (Combat->Executing)
	{
		const float Windup = FMath::SmoothStep(0.f,.28f,T)*(1-FMath::SmoothStep(.33f,Hit,T));
		Pose = Blend(Pose,{{20,14,54},54,61,42,5},Windup);
	}
	// Brief recoil without displacing the capsule or suppressing attack input.
	const float Hurt = Combat->Hurt/.35f;
	const float Flinch = FMath::Sin(UE_PI*Hurt*Hurt)*(Hit>0 ? .35f : 1.f);
	Pose.Lean += 17*Flinch;
	Pose.Twist -= 13*Flinch;
	Pose.Center += FVector(-7,4,8)*Flinch;
	Pose.Pitch += 16*Flinch;
	Pose.Lean -= 19*(1-Rise);
	const FQuat Basis = Hero->GetActorQuat();
	constexpr auto Space = EBoneSpaces::WorldSpace;
	FTransform Spine = Body->GetBoneTransformByName(TEXT("spine_01"),Space);
	const FQuat Twist = Basis*FRotator(Pose.Lean,Pose.Twist,0).Quaternion()*Basis.Inverse();
	Spine.SetRotation(Twist*Spine.GetRotation());
	Body->SetBoneTransformByName(TEXT("spine_01"),Spine,Space);

	const FVector Center = Hero->GetActorLocation()+Basis.RotateVector(Pose.Center);
	FQuat Aim = Basis*FRotator(Pose.Pitch,Pose.Yaw,0).Quaternion();
	FVector Point;
	const float Focus = Combat->StrikeFocus(Point);
	if (Focus>0) Aim = FQuat::Slerp(Aim,(Point-Center).Rotation().Quaternion(),Focus);
	const FVector Grip = Aim.GetForwardVector()*18;
	SetWorldLocationAndRotation(Center-Grip,Aim);
	LimbIK::Reach(Body,TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),Center-Grip,Basis.RotateVector({-.65,.75,-1}));
	LimbIK::Reach(Body,TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),Center+Grip,Basis.RotateVector({-.65,-.75,-1}));
	if (Hit>0)
	{
		const float Step = FMath::SmoothStep(.18f*Hit,Hit,T);
		const float Weight = Step*(1-FMath::SmoothStep(Hit+.11f,1.f,T));
		const FVector Foot = Body->GetBoneTransformByName(TEXT("foot_l"),Space).GetLocation();
		LimbIK::Reach(Body,TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),
			Foot+Basis.RotateVector({(Combat->IsPowerStrike()?24:14)*Weight,-4*Weight,6*FMath::Sin(UE_PI*Step)}),Basis.GetForwardVector(),true);
	}
	if (Recover>0) BlendGrip(Rise);
	Body->RefreshBoneTransforms();

	const float Yaw = Hero->GetActorRotation().Yaw;
	const float Turn = FMath::FindDeltaAngleDegrees(LastYaw,Yaw)/FMath::Max(Delta,.001f);
	LastYaw = Yaw;
	CapeLift = FMath::FInterpTo(CapeLift,Speed*34+26*(1-Rise)+FMath::Abs(Pose.Twist)*.45f,Delta,7.f);
	CapeSway = FMath::FInterpTo(CapeSway,FMath::Clamp(-Turn*.048f-Pose.Twist*.45f,-24.f,24.f),Delta,6.f);
	Mantle->SetRelativeRotation(FRotator(-9-CapeLift+FMath::Sin(WindPhase)*2,0,CapeSway+FMath::Sin(WindPhase*.7f)*3));
}
