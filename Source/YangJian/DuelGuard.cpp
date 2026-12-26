#include "DuelGuard.h"
#include "Regalia.h"
#include "SpearStance.h"
#include "RiverScene.h"
#include "RiverAudio.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "YangJian.h"
#include "YangJianCombat.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

ADuelGuard::ADuelGuard()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(36,96);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	// The animated physics asset can cross the camera probe during the death montage.
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	auto* Motion = GetCharacterMovement();
	Motion->bRunPhysicsWithNoController = true;
	Motion->MaxWalkSpeed = 320;
	Motion->BrakingDecelerationWalking = 2600;
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Graph(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	GetMesh()->SetSkeletalMeshAsset(Model.Object);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-96),FRotator(0,-90,0));
	GetMesh()->SetAnimInstanceClass(Graph.Class);
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Reaction(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Med_01.MM_HitReact_Front_Med_01"));
	Flinch = Reaction.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Armor(TEXT("/Game/YangJian/Regalia/M_Regalia.M_Regalia"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cloth(TEXT("/Game/YangJian/Regalia/M_Undercoat.M_Undercoat"));
	Coat = Cloth.Object;
	Finish = Armor.Object;
}

void ADuelGuard::InitializeGuard(UYangJianCombat* OwnerCombat,bool IsElite,bool IsRiver)
{
	Duel = OwnerCombat;
	Elite = IsElite;
	Glow = UMaterialInstanceDynamic::Create(Finish,this);
	Boss = IsRiver;
	if (Boss)
	{
		Health=MaxHealth=360;
		Rise=River::RiseTime;
		GetMesh()->SetVisibility(false);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SpiritBody=NewObject<URiverSpirit>(this);
		SpiritBody->SetupAttachment(GetRootComponent());
		SpiritBody->RegisterComponent();
		SpiritBody->Assemble(Finish);
		RiverAudio::Play(SpiritBody,RiverAudio::ECue::Rise);
		UE_LOG(LogYangJian,Log,TEXT("River boss rises hp=360"));
		return;
	}
	auto* Weapon=Regalia::Guard(GetMesh(),Coat,Glow,Elite);
	Stance=NewObject<USpearStance>(this);
	Stance->RegisterComponent();
	Stance->Equip(this,Weapon,Glow);
	if (Elite)
	{
		MaxHealth = Health = 240;
		UE_LOG(LogYangJian,Log,TEXT("Elite ready hp=%d guard=%d"),Health,Guard);
	}
}

int32 ADuelGuard::StrikeDamage() const
{
	if (Boss) return Tide==ETide::Claw ? 25 : 35;
	return Elite ? (Move == ESpearMove::Charge ? 35 : 20) : 25;
}

float ADuelGuard::SpearRange() const
{
	return !Elite ? 172.f : Move==ESpearMove::Charge ? 290.f : 222.f;
}

float ADuelGuard::SpearCos() const
{
	return Move==ESpearMove::Sweep ? -.12f : .55f;
}

void ADuelGuard::Telegraph(ESpearMove Attack)
{
	Move = Attack;
	Phase = EGuardPhase::Windup;
	const bool Charge = Move == ESpearMove::Charge;
	const bool Sweep = Move == ESpearMove::Sweep;
	WarningTime = !Elite ? Windup : Charge ? 1.25f : Sweep ? .55f : .95f;
	if (Enraged()) WarningTime *= .8f;
	Remaining = WarningTime;
	Stance->Prepare(Move);
	UE_LOG(LogYangJian,Log,TEXT("Enemy windup"));
	UE_LOG(LogYangJian,Log,TEXT("Spear %s"),Charge ? TEXT("charge") : Sweep ? TEXT("sweep") : TEXT("thrust"));
}

void ADuelGuard::PlayMove(UAnimSequence* Clip, float Duration)
{
	if (Boss) return;
	if (auto* Anim = GetMesh()->GetAnimInstance())
	{
		Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
		Anim->PlaySlotAnimationAsDynamicMontage(Clip,TEXT("DefaultSlot"),.07f,.1f,Clip->GetPlayLength()/Duration);
	}
}

bool ADuelGuard::InReach(float Range) const
{
	if (!Duel || !Health) return false;
	const FVector A = GetActorLocation(), B = Duel->GetOwner()->GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DuelSight),false,this);
	Params.AddIgnoredActor(Duel->GetOwner());
	return FVector::DistSquared(A,B) <= Range*Range && !GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Params);
}

bool ADuelGuard::DamageGuard(int32 Amount)
{
	Guard = FMath::Max(0,Guard-Amount);
	if (Guard) return false;
	Phase = EGuardPhase::Broken;
	Remaining = 2.1f;
	PlayMove(Flinch,Remaining);
	UE_LOG(LogYangJian,Log,TEXT("Guard broken hp=%d"),Health);
	return true;
}

void ADuelGuard::Parry(bool Eye)
{
	if (Stance) Stance->Parried();
	NextCharge = false;
	Flash = .26f;
	Recoil = -16;
	if (DamageGuard(Eye || !Elite ? 100 : 50)) return;
	Phase = EGuardPhase::Stagger;
	Remaining = .85f;
	PlayMove(Flinch,Remaining);
}

void ADuelGuard::Execute(int32 Damage)
{
	Hit(Damage,true);
	if (!Health) return;
	Guard = 100;
	Phase = EGuardPhase::Stagger;
	Remaining = .85f;
	PlayMove(Flinch,Remaining);
	UE_LOG(LogYangJian,Log,TEXT("Execution recovered hp=%d guard=%d"),Health,Guard);
}

void ADuelGuard::Hit(int32 Damage, bool Heavy, bool Insight, int32 Pressure)
{
	if (!Health || Rise>0) return;
	const bool WasEnraged = Enraged();
	Health = FMath::Max(0,Health-Damage);
	GetCharacterMovement()->StopMovementImmediately();
	PushTime = 0;
	Flash = .26f;
	Recoil = (Heavy ? 14.f : Insight ? 10.f : 6.f) * (Duel->GetAction()==EYJAction::Light2 ? -1.f : 1.f);
	if (!Health)
	{
		Phase = EGuardPhase::Dead;
		Remaining = .72f;
		Push = (GetActorLocation()-Duel->GetOwner()->GetActorLocation()).GetSafeNormal2D()*(Heavy ? 72 : 34);
		PushTime = .22f;
		if (Boss)
		{
			Remaining=River::SinkTime;
			RiverAudio::Play(SpiritBody,RiverAudio::ECue::Sink);
			UE_LOG(LogYangJian,Log,TEXT("River boss sinks"));
		}
		else Stance->Drop();
		PlayMove(Flinch,.44f);
		UE_LOG(LogYangJian,Log,TEXT("Victory"));
		return;
	}
	const int32 Posture = Pressure>0 ? Pressure : Insight ? 75 : Heavy ? 50 : Elite && Damage==20 ? 25 : Damage;
	if (Elite)
	{
		if (!WasEnraged && Enraged())
		{
			if (Boss)
			{
				Pattern=0;
				RiverAudio::Play(SpiritBody,RiverAudio::ECue::Wrath);
				UE_LOG(LogYangJian,Log,TEXT("River phase II"));
			}
			NextCharge = false;
			if (!Boss) UE_LOG(LogYangJian,Log,TEXT("Elite phase II"));
		}
		if (Phase == EGuardPhase::Broken) return;
		if (!DamageGuard(Boss && Vein() && Insight ? 100 : Posture))
		{
			if (Phase == EGuardPhase::Pinned)
			{
				Phase = EGuardPhase::Stagger;
				Remaining = .3f;
			}
			UE_LOG(LogYangJian,Log,TEXT("Guard hit hp=%d guard=%d"),Health,Guard);
		}
		return;
	}
	if (Phase == EGuardPhase::Broken || DamageGuard(Posture)) return;
	Phase = EGuardPhase::Stagger;
	Remaining = Heavy ? .8f : (Damage >= 28 ? .55f : .27f);
	if (Heavy)
	{
		Push = (GetActorLocation()-Duel->GetOwner()->GetActorLocation()).GetSafeNormal2D()*60;
		PushTime = .22f;
	}
	PlayMove(Flinch,Remaining);
	UE_LOG(LogYangJian,Log,TEXT("Enemy stagger hp=%d"),Health);
}

void ADuelGuard::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!Duel || Duel->Health <= 0) return;
	if (Boss)
	{
		const float Step=Duel->StopTime>0 ? 0 : Delta;
		if (Step>0) TickRiver(Step);
		SpiritBody->Present(*this,Step);
		return;
	}
	if (Duel->StopTime > 0) return;
	if (PushTime > 0)
	{
		const float Before = PushTime / .22f;
		PushTime = FMath::Max(0.f,PushTime-Delta);
		FHitResult Block;
		AddActorWorldOffset(Push*(Before*Before-FMath::Square(PushTime/.22f)),true,&Block);
		if (Block.bBlockingHit) PushTime = 0;
	}
	if (Flash>0)
	{
		Flash = FMath::Max(0.f,Flash-Delta);
		const float Pulse = FMath::Sin(UE_PI*FMath::Square(Flash/.26f));
		GetMesh()->SetRelativeLocationAndRotation(FVector(-FMath::Abs(Recoil)*Pulse*.55f,0,-96),
			FRotator(0,-90+Recoil*Pulse,0));
	}
	const bool Fixed = Phase == EGuardPhase::Pinned || Phase == EGuardPhase::Broken;
	Remaining -= Fixed ? Delta / FMath::Max(.01f,CustomTimeDilation) : Delta;
	if (Phase == EGuardPhase::Broken && Remaining <= 0)
	{
		Guard = 100;
		UE_LOG(LogYangJian,Log,TEXT("Guard restored"));
	}
	if (Phase == EGuardPhase::Pinned && Remaining <= 0)
		UE_LOG(LogYangJian,Log,TEXT("Hound released"));
	if (!Health)
	{
		// Hold the recoil silhouette and pivot back from the heels. Leave the capsule upright.
		const float Age = .72f-Remaining;
		if (Age < .12f || Settled) return;
		GetMesh()->bPauseAnims = true;
		const float T = FMath::Clamp((Age-.12f)/.36f,0.f,1.f);
		const float Bounce = FMath::Sin(UE_PI*FMath::Clamp((Age-.48f)/.08f,0.f,1.f));
		const double Angle = 87*T*T-4*Bounce;
		const FQuat Tilt = FRotator(Angle,0,0).Quaternion();
		GetMesh()->SetRelativeLocationAndRotation(FVector(24*T,0,-96+21*T*T+3*Bounce),
			Tilt*FRotator(0,-90,0).Quaternion());
		if (Age>=.56f)
		{
			Settled = true;
			const float Height = GetMesh()->GetSocketLocation(TEXT("head")).Z-GetActorLocation().Z+96;
			UE_LOG(LogYangJian,Log,TEXT("Guard down head=%.1f"),Height);
		}
		return;
	}
	const FVector Direction = (Duel->GetOwner()->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
	if (Phase == EGuardPhase::Windup)
	{
		if (Remaining > 0) return;
		Stance->Contact();
		const bool Inside=InReach(SpearRange()) && Direction.Dot(GetActorForwardVector())>SpearCos();
		UE_LOG(LogYangJian,Log,TEXT("Spear zone reach=%.0f distance=%.1f inside=%d"),SpearRange(),
			FVector::Dist(GetActorLocation(),Duel->GetOwner()->GetActorLocation()),int32(Inside));
		if (Inside) Duel->ReceiveCounter();
		else UE_LOG(LogYangJian,Log,TEXT("Enemy missed"));
		// A parry has already replaced Windup with Stagger or Broken.
		if (Phase != EGuardPhase::Windup) return;
		if (Elite && Duel->Health > 0 && InReach(290))
		{
			// Commit to one facing per strike. Re-aim only between telegraphs.
			SetActorRotation(Direction.Rotation());
			if (Move == ESpearMove::Thrust)
			{
				Telegraph(ESpearMove::Sweep);
				return;
			}
			if (Move == ESpearMove::Sweep && Enraged())
			{
				Telegraph(ESpearMove::Charge);
				return;
			}
		}
		Phase = EGuardPhase::Recover;
		Remaining = Elite ? (Enraged() ? .8f : 1.15f) : 1.f;
		NextCharge = Move == ESpearMove::Sweep && !Enraged();
		return;
	}
	if (Remaining > 0) return;
	if (!InReach(1250))
	{
		Phase = EGuardPhase::Watch;
		return;
	}
	SetActorRotation(Direction.Rotation());
	if (!InReach(Elite ? 163 : 126))
	{
		if (Phase != EGuardPhase::Pursuit) UE_LOG(LogYangJian,Log,TEXT("Enemy pursuit"));
		Phase = EGuardPhase::Pursuit;
		AddMovementInput(Direction,1,true);
		return;
	}
	GetCharacterMovement()->StopMovementImmediately();
	Telegraph(Elite && NextCharge ? ESpearMove::Charge : ESpearMove::Thrust);
}

void ADuelGuard::TickRiver(float Delta)
{
	const FVector Player = Duel->GetOwner()->GetActorLocation();
	const FVector To = (Player-GetActorLocation()).GetSafeNormal2D();
	Rise = FMath::Max(0.f,Rise-Delta);
	Flash = FMath::Max(0.f,Flash-Delta);
	const bool Humbled = Phase==EGuardPhase::Broken || Phase==EGuardPhase::Pinned;
	if (Rise>0) return;
	const bool Fixed = Humbled || !Health;
	Remaining -= Fixed ? Delta/FMath::Max(.01f,CustomTimeDilation) : Delta;
	if (!Health) return;
	if (Phase==EGuardPhase::Windup)
	{
		if (Remaining>0) return;
		const double D = FVector::Dist2D(Player,Pool);
		const bool Connect = WaterAttack() ? InFlood(Player) : InReach(250) && To.Dot(GetActorForwardVector())>.2;
		UE_LOG(LogYangJian,Log,TEXT("River impact move=%d distance=%.0f inside=%d"),int32(Tide),D,int32(Connect));
		SpiritBody->Impact(Tide);
		if (WaterAttack()) RiverAudio::Play(SpiritBody,RiverAudio::ECue::Splash);
		if (Connect) Duel->ReceiveCounter();
		if (Phase==EGuardPhase::Windup)
		{
			Phase=EGuardPhase::Recover;
			Remaining=Enraged()?.65f:1.1f;
		}
		return;
	}
	if (Remaining>0) return;
	if (Phase==EGuardPhase::Broken) Guard=100;
	SetActorRotation(To.Rotation());
	if (!InReach(190))
	{
		Phase=EGuardPhase::Pursuit;
		AddMovementInput(To,1,true);
		return;
	}
	GetCharacterMovement()->StopMovementImmediately();
	Tide = Enraged() ? (Pattern%3==0 ? ETide::Surge : Pattern%3==1 ? ETide::Spout : ETide::Claw)
		: (Pattern%2==0 ? ETide::Spout : ETide::Claw);
	++Pattern;
	Phase=EGuardPhase::Windup;
	WarningTime=(Tide==ETide::Claw ? .85f : 1.35f)*(Enraged()?.80f:1.f);
	Remaining=WarningTime;
	Pool=Tide==ETide::Spout ? Player : GetActorLocation();
	Pool.Z=River::FloorZ+2;
	SpiritBody->Telegraph(Tide,Pool);
	RiverAudio::Play(SpiritBody,Tide==ETide::Claw ? RiverAudio::ECue::Claw :
		Tide==ETide::Spout ? RiverAudio::ECue::Spout : RiverAudio::ECue::Surge);
	UE_LOG(LogYangJian,Log,TEXT("River windup move=%d warning=%.2f"),int32(Tide),WarningTime);
}
