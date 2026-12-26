#include "YangJianCombat.h"
#include "YangJian.h"
#include "YangJianCharacter.h"
#include "TrainingPost.h"
#include "FerryLanding.h"
#include "TrialFlow.h"
#include "TrainingVisuals.h"
#include "DuelGuard.h"
#include "SkyHound.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float ChargeStart = .15f;
	constexpr float ChargeHold = .65f;
	constexpr float ThrustExtra = 12.f;

	struct FPracticeMove
	{
		const TCHAR* Name;
		float Duration;
		float Impact;
		int32 Damage;
		float Cost;
		float Reach;
		float Step;
	};

	const FPracticeMove& MoveData(EYJAction Move)
	{
		static constexpr FPracticeMove Moves[] = {
			{TEXT("Idle"),   1.f, 0,    0, 0,  0,0},
			{TEXT("Light1"), .46f,.19f,14,10,225,12},
			{TEXT("Light2"), .50f,.22f,18,12,225,15},
			{TEXT("Light3"), .66f,.30f,28,16,235,22},
			{TEXT("Heavy"),  .94f,.54f,60,30,230,34},
			{TEXT("Roll"),   .56f,0,    0,22,  0,0},
			// Thrust upgrades a paid heavy. Only the extra stamina is due at release.
			{TEXT("Thrust"), .78f,.29f,84,ThrustExtra,230,108},
			{TEXT("Plunge"), .73f,.27f,48,26,212,64}
		};
		return Moves[static_cast<uint8>(Move)];
	}
}

UYangJianCombat::UYangJianCombat()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Fall(TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01.MM_Death_Back_01"));
	FallClip = Fall.Object;
}

void UYangJianCombat::BeginPlay()
{
	Super::BeginPlay();
	Hero = CastChecked<AYangJianCharacter>(GetOwner());
	if (UAnimInstance* Anim = Hero->GetMesh()->GetAnimInstance())
	{
		// The capsule owns movement. Consume mannequin root motion without applying it.
		Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
	}

	Spawn = Hero->GetActorTransform();
	FActorSpawnParameters Params;
	Params.Owner = Hero;
	Hound = GetWorld()->SpawnActor<ASkyHound>(Spawn.GetLocation(),Spawn.Rotator(),Params);
	if (Hound) Hound->Recall(this);
	SpawnPost();
}

void UYangJianCombat::CallHound()
{
	if (Hound) Hound->Command();
}

void UYangJianCombat::HoundHit()
{
	if (!Enemy || !Enemy->Health || Health <= 0) return;
	Enemy->Hit(20);
	Impact(false);
	if (!Enemy->Health)
	{
		CloseEye();
		if (Locked) ToggleLock();
		return;
	}
	if (Enemy->Phase == EGuardPhase::Broken) return;
	Enemy->Phase = EGuardPhase::Pinned;
	Enemy->Remaining = ADuelGuard::PinTime;
	UE_LOG(LogYangJian,Log,TEXT("Hound pinned hp=%d"),Enemy->Health);
}

void UYangJianCombat::SpawnPost()
{
	const FVector Spot = Hero->GetActorLocation() + FVector(166,116,0);
	FHitResult Floor;
	if (GetWorld()->LineTraceSingleByChannel(Floor,Spot,Spot-FVector(0,0,350),ECC_Visibility,
		FCollisionQueryParams(SCENE_QUERY_STAT(TrainingFloor),false,Hero)))
	{
		Target = GetWorld()->SpawnActor<ATrainingPost>(Floor.ImpactPoint+FVector(0,0,96), FRotator(0,215,0));
	}
	if (!Target) UE_LOG(LogYangJian, Warning, TEXT("No room for training post"));
}

void UYangJianCombat::RaiseGuard()
{
	auto* Movement = Hero->GetCharacterMovement();
	if (Blocking || IsBusy() || Health<=0 || (Enemy && !Enemy->Health) ||
		!Movement->IsMovingOnGround() || Hero->bPressedJump) return;
	Blocking = true;
	Movement->StopMovementImmediately();
	Hero->ConsumeMovementInputVector();
	if (ParryCooldown<=0)
	{
		ParryTime = EyeTime>0 ? .30f : .16f;
		ParryCooldown = .48f;
	}
}

void UYangJianCombat::LowerGuard()
{
	Blocking = false;
	ParryTime = 0;
}

bool UYangJianCombat::Defend()
{
	if (!Blocking || (Enemy && Enemy->WaterAttack())) return false;
	const AActor* Source = Enemy ? static_cast<AActor*>(Enemy.Get()) : Target.Get();
	if (!Source || (Source->GetActorLocation()-Hero->GetActorLocation()).GetSafeNormal2D().Dot(Hero->GetActorForwardVector())<.5)
		return false;
	const bool Perfect = ParryTime>0;
	const bool Eye = Perfect && EyeTime>0;
	const float Cost = Enemy && Enemy->Move==ESpearMove::Charge ? 45.f : 30.f;
	DefenseFlash = .65f;
	RegenDelay = .45f;
	if (!Perfect && Stamina<Cost)
	{
		Stamina = 0;
		LowerGuard();
		Defense = EDefense::Exhausted;
		UE_LOG(LogYangJian,Log,TEXT("Guard exhausted"));
		return false;
	}
	if (Perfect)
	{
		Defense = Eye ? EDefense::Eye : EDefense::Parry;
		ParryTime = 0;
		if (Eye) CloseEye();
		if (Enemy) Enemy->Parry(Eye);
		UE_LOG(LogYangJian,Log,TEXT("Parried eye=%d guard=%d"),int32(Eye),Enemy ? Enemy->Guard : 0);
	}
	else
	{
		Defense = EDefense::Block;
		Stamina -= Cost;
		UE_LOG(LogYangJian,Log,TEXT("Blocked stamina=%.0f"),Stamina);
	}
	Contact = Hero->GetActorLocation()+Hero->GetActorForwardVector()*48+FVector(0,0,28);
	HeavyContact = Perfect;
	SparkTime = .32f;
	Impact(Perfect);
	return true;
}

bool UYangJianCombat::CanExecute() const
{
	return !IsBusy() && Health>0 && Enemy && Enemy->Phase==EGuardPhase::Broken &&
		Enemy->Remaining>MoveData(EYJAction::Heavy).Impact+.06f && Enemy->InReach(200) &&
		Hero->GetCharacterMovement()->IsMovingOnGround() && !Hero->bPressedJump;
}

void UYangJianCombat::Execute()
{
	if (Ferry)
	{
		if (!IsBusy() && Hero->GetCharacterMovement()->IsMovingOnGround() && Ferry->Tend(Hero->GetActorLocation()))
			Hero->Trial->CrossRiver();
		return;
	}
	if (!CanExecute()) return;
	Start(EYJAction::Heavy);
	if (Action!=EYJAction::Heavy) return;
	Executing = bAssisted = true;
	Hero->SetActorRotation((Enemy->GetActorLocation()-Hero->GetActorLocation()).GetSafeNormal2D().Rotation());
}

void UYangJianCombat::Light()
{
	if ((Action == EYJAction::Light1 || Action == EYJAction::Light2) && Progress() >= .2f)
	{
		bQueued = true;
		if (Progress() <= .68f) bLinkPose = true;
	}
	else if (Action == EYJAction::Idle)
		Start(ChainWindow > 0 ? NextLight : EYJAction::Light1);
}

void UYangJianCombat::Heavy()
{
	// Repeated press events while a button is down must never queue a second strike.
	if (HeavyHeld) return;
	HeavyHeld=true;
	Start(Hero->GetCharacterMovement()->IsFalling() ? EYJAction::Plunge : EYJAction::Heavy);
}

void UYangJianCombat::ReleaseHeavy()
{
	HeavyHeld=false;
	if (ChargeTime>0)
	{
		ChargeTime=0;
		UE_LOG(LogYangJian,Log,TEXT("Charge released"));
	}
}

float UYangJianCombat::Charge() const
{
	return ChargeTime/ChargeHold;
}

bool UYangJianCombat::ChargeHeavy(float& Delta)
{
	if (Action!=EYJAction::Heavy || Executing || !HeavyHeld || Stamina<ThrustExtra ||
		Elapsed>ChargeStart || Elapsed+Delta<=ChargeStart) return false;

	// Freeze just before the leading foot steps, including when the frame straddles this point.
	Delta-=ChargeStart-Elapsed;
	Elapsed=ChargeStart;
	ChargeTime+=Delta;
	if (ChargeTime<ChargeHold) return true;
	Delta=ChargeTime-ChargeHold;
	ChargeTime=Elapsed=0;
	Action=EYJAction::Thrust;
	const auto& Thrust=MoveData(Action);
	Stamina-=Thrust.Cost;
	AimStrike(Thrust.Reach+Thrust.Step);
	UE_LOG(LogYangJian,Log,TEXT("Thrust stamina=%.0f"),Stamina);
	return false;
}

bool UYangJianCombat::HasFollowUp() const
{
	if (!bQueued || !bLinkPose || (Action != EYJAction::Light1 && Action != EYJAction::Light2)) return false;
	return Stamina >= MoveData(Action == EYJAction::Light1 ? EYJAction::Light2 : EYJAction::Light3).Cost;
}

void UYangJianCombat::Dodge()
{
	if (Action == EYJAction::Idle) { Start(EYJAction::Roll); return; }
	if ((!bStruck && ChargeTime<=0) || IsRolling() || Health<=0 || (Enemy && !Enemy->Health)) return;
	if (Stamina < MoveData(EYJAction::Roll).Cost)
	{
		Exhausted = .45f;
		return;
	}
	// Movement is suppressed while striking. Sample the keys at the press, even during hit stop.
	const FRotator View(0,Hero->GetControlRotation().Yaw,0);
	CancelDirection = View.Vector();
	if (const auto* PC = Cast<APlayerController>(Hero->GetController()))
	{
		const FVector Keys(PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S),
			PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A),0);
		if (!Keys.IsNearlyZero()) CancelDirection = View.RotateVector(Keys.GetSafeNormal());
	}
	bCancelRequested = true;
	if (ChargeTime>0)
	{
		// The charge has no contact recovery. Consume the same sampled direction immediately.
		Start(EYJAction::Roll);
		if (IsRolling()) UE_LOG(LogYangJian,Log,TEXT("Charge cancelled into roll"));
	}
}

float UYangJianCombat::Progress() const
{
	if (StopTime > 0) return HeldProgress;
	return FMath::Clamp(Elapsed / MoveData(Action).Duration, 0.f, 1.f);
}

float UYangJianCombat::StrikeFocus(FVector& Point) const
{
	if (!bAssisted || (!Target && !Enemy) || IsRolling() || Action == EYJAction::Idle) return 0;
	// Hold the blade on the chest through the damage tick even at 30 Hz.
	Point = (Enemy ? Enemy->GetActorLocation() : Target->GetActorLocation()) + FVector(0,0,22);
	const float FromHit = FMath::Abs(Progress()*MoveData(Action).Duration - MoveData(Action).Impact);
	return 1 - FMath::SmoothStep(.055f,.16f,FromHit);
}

void UYangJianCombat::Start(EYJAction Move)
{
	auto* Movement = Hero->GetCharacterMovement();
	const bool Cancel = Move == EYJAction::Roll && bCancelRequested && (bStruck || ChargeTime>0) && Health>0;
	if ((IsBusy() && !Cancel) || (Enemy && !Enemy->Health)) return;
	if (Move==EYJAction::Plunge)
	{
		if (!Movement->IsFalling()) return;
	}
	else if (!Movement->IsMovingOnGround() || Hero->bPressedJump) return;
	const auto& Data = MoveData(Move);
	if (Stamina < Data.Cost)
	{
		Exhausted = .45f;
		UE_LOG(LogYangJian, Log, TEXT("Stamina insufficient"));
		return;
	}
	LowerGuard();
	Executing = false;
	Chained = false;
	bCancelRequested = false;
	Action = Move;
	Elapsed = ChainWindow = ChargeTime = AirTime = 0;
	bAssisted = bStruck = bQueued = bLinkPose = false;
	Stamina -= Data.Cost;
	RegenDelay = .45f;
	UE_LOG(LogYangJian, Log, TEXT("%s stamina=%.0f"), Data.Name, Stamina);

	const FVector Input = Hero->GetPendingMovementInputVector().GetSafeNormal2D();
	const FVector Last = Hero->GetLastMovementInputVector().GetSafeNormal2D();
	const FVector Forward = Hero->GetControlRotation().Vector().GetSafeNormal2D();
	Movement->StopMovementImmediately();
	Hero->ConsumeMovementInputVector();

	if (IsRolling())
	{
		RollDirection = Cancel ? CancelDirection : !Input.IsNearlyZero() ? Input : (!Last.IsNearlyZero() ? Last : Forward);
		Hero->SetActorRotation(RollDirection.Rotation());
		PoseRoll(0);
		return;
	}

	if (Move==EYJAction::Plunge)
	{
		Hero->StopJumping();
		Movement->Velocity.Z=-550;
	}
	AimStrike(Data.Reach + (Move==EYJAction::Plunge ? Data.Step+55 : 0));
}

void UYangJianCombat::AimStrike(float Range)
{
	// Extended acquisition during a lunge never extends the actual damage test.
	const FVector Forward = Hero->GetControlRotation().Vector().GetSafeNormal2D();
	bAssisted=false;
	FVector Aim = Forward;
	if (Enemy && Enemy->Rise<=0 && Enemy->InReach(Range))
	{
		const FVector To = (Enemy->GetActorLocation()-Hero->GetActorLocation()).GetSafeNormal2D();
		bAssisted = Locked || To.Dot(Forward) >= .70;
		if (bAssisted) Aim = To;
	}
	if (Target && Target->Health && Target->CanReach(Hero,Range))
	{
		const FVector To = (Target->GetActorLocation()-Hero->GetActorLocation()).GetSafeNormal2D();
		bAssisted = To.Dot(Forward) >= .70;
		if (bAssisted) Aim = To;
	}
	Hero->SetActorRotation(Aim.Rotation());
}

void UYangJianCombat::Strike()
{
	bStruck = true;
	const auto& Data = MoveData(Action);
	if (Enemy && Enemy->Rise<=0 && Enemy->InReach(Data.Reach))
	{
		const FVector To = (Enemy->GetActorLocation()-Hero->GetActorLocation()).GetSafeNormal2D();
		if (To.Dot(Hero->GetActorForwardVector()) >= .70)
		{
			if (Executing && Enemy->Phase==EGuardPhase::Broken)
			{
				constexpr int32 Damage = 135;
				CloseEye();
				Defense = EDefense::Execute;
				DefenseFlash = .8f;
				UE_LOG(LogYangJian,Log,TEXT("Execution damage=%d"),Damage);
				Enemy->Execute(Damage);
				BladeImpact(Enemy->GetActorLocation(),true);
				if (!Enemy->Health && Locked) ToggleLock();
				return;
			}
			const bool Counter = WeakPoint();
			const bool Vein = Counter && Enemy->Vein();
			if (Vein) UE_LOG(LogYangJian,Log,TEXT("River vein pierced"));
			const int32 Damage = Vein ? Data.Damage*2 : Counter ? Data.Damage*3/2 : Data.Damage;
			if (Counter)
			{
				InsightDamage = Damage;
				InsightFlash = .8f;
				UE_LOG(LogYangJian,Log,TEXT("Insight damage=%d"),Damage);
			}
			if (Counter || Damage >= Enemy->Health) CloseEye();
			const bool Heavy = IsHeavyStrike();
			const int32 Pressure=Action==EYJAction::Thrust ? (Counter ? 100 : 80) : 0;
			Enemy->Hit(Damage,Heavy,Counter,Pressure);
			BladeImpact(Enemy->GetActorLocation(),Heavy);
			if (!Enemy->Health && Locked) ToggleLock();
			return;
		}
	}
	if (Target && Target->Health && Target->CanReach(Hero,Data.Reach))
	{
		const FVector To = (Target->GetActorLocation()-Hero->GetActorLocation()).GetSafeNormal2D();
		if (To.Dot(Hero->GetActorForwardVector()) >= .70)
		{
			Target->Hit(Data.Damage,this);
			BladeImpact(Target->GetActorLocation(),IsHeavyStrike());
			return;
		}
	}
	UE_LOG(LogYangJian, Log, TEXT("%s miss"), Data.Name);
}

void UYangJianCombat::Finish()
{
	if (Action == EYJAction::Light1 || Action == EYJAction::Light2)
	{
		NextLight = Action == EYJAction::Light1 ? EYJAction::Light2 : EYJAction::Light3;
		ChainWindow = .34f;
	}
	const bool Link = HasFollowUp();
	Action = EYJAction::Idle;
	Executing = bCancelRequested = Chained = false;
	Elapsed = ChargeTime = AirTime = 0;
	if (bQueued)
	{
		bQueued = false;
		Start(NextLight);
		Chained = Link && Action == NextLight;
	}
}

void UYangJianCombat::ReceiveCounter()
{
	if (IsRolling() && Elapsed >= .06f && Elapsed <= .43f)
	{
		if (Elapsed <= .20f && PerfectTime <= 0)
		{
			PerfectTime = .72f;
			Stamina = FMath::Min(100.f,Stamina+15);
			UE_LOG(LogYangJian,Log,TEXT("Perfect dodge stamina=%.0f"),Stamina);
		}
		UE_LOG(LogYangJian, Log, TEXT("Counter evaded"));
		return;
	}
	if (Health <= 0) return;
	if (Defend()) return;
	if (ChargeTime>0)
	{
		Finish();
		UE_LOG(LogYangJian,Log,TEXT("Charge interrupted"));
	}
	LowerGuard();
	Health = FMath::Max(0.f,Health-(Enemy ? Enemy->StrikeDamage() : 20));
	Impact(true);
	Hurt = .35f;
	UE_LOG(LogYangJian, Log, TEXT("Player hit hp=%.0f"),Health);
	if (Health==0 && Hero->Trial->SpendLantern())
	{
		Health=50;
		Stamina=FMath::Max(50.f,Stamina);
		bQueued=false;
		Finish();
		UE_LOG(LogYangJian,Log,TEXT("Lantern revived hp=50"));
		return;
	}
	if (Health == 0)
	{
		CloseEye();
		Knockout = 1.8f;
		if (Enemy)
		{
			if (Locked) ToggleLock();
			Hero->GetCharacterMovement()->StopMovementImmediately();
			if (auto* Anim = Hero->GetMesh()->GetAnimInstance())
				Anim->PlaySlotAnimationAsDynamicMontage(FallClip,TEXT("DefaultSlot"),.05f,.1f,FallClip->GetPlayLength()/1.45f);
			UE_LOG(LogYangJian,Log,TEXT("Defeat"));
		}
		bQueued = false;
		Finish();
		ChainWindow = 0;
	}
}

void UYangJianCombat::TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	Super::TickComponent(Delta, TickType, ThisTick);
	TickFeedback(Delta);
	DefenseFlash = FMath::Max(0.f,DefenseFlash-Delta);
	ParryTime = FMath::Max(0.f,ParryTime-Delta);
	ParryCooldown = FMath::Max(0.f,ParryCooldown-Delta);
	if (Blocking && ((Enemy && !Enemy->Health) || !Hero->GetCharacterMovement()->IsMovingOnGround())) LowerGuard();
	UpdateCamera(Delta);
	TickEye(Delta);
	Hurt = FMath::Max(0.f,Hurt-Delta);
	Exhausted = FMath::Max(0.f,Exhausted-Delta);
	ChainWindow = FMath::Max(0.f,ChainWindow-Delta);
	if (Knockout > 0)
	{
		if (Enemy)
		{
			Knockout = FMath::Max(.5f,Knockout-Delta);
			if (Knockout <= .65f) Hero->GetMesh()->bPauseAnims = true;
			return;
		}
		Knockout -= Delta;
		if (Knockout <= 0) Health = Stamina = 100;
		return;
	}
	if (Action == EYJAction::Idle)
	{
		RegenDelay -= Delta;
		if (!Blocking && RegenDelay <= 0 && Stamina < 100)
		{
			Stamina = FMath::Min(100.f, Stamina + Delta*34);
			if (Stamina == 100) UE_LOG(LogYangJian, Log, TEXT("Stamina full"));
		}
		return;
	}

	if (ChargeHeavy(Delta)) return;
	const float Previous = Progress();
	Elapsed += Delta;
	if (Action==EYJAction::Plunge && !bStruck && !Hero->GetCharacterMovement()->IsMovingOnGround())
	{
		// Gravity and the swept capsule choose the landing. A long fall cannot hit in midair.
		AirTime+=Delta;
		if (AirTime>1.6f) { Finish(); return; }
		Elapsed=FMath::Min(Elapsed,MoveData(Action).Impact-.045f);
	}
	if (IsRolling()) UpdateRoll(Previous);
	else if (!bStruck)
	{
		Advance(Previous);
		if (Elapsed >= MoveData(Action).Impact)
		{
			if (Action==EYJAction::Plunge)
			{
				UE_LOG(LogYangJian,Log,TEXT("Plunge landed"));
			}
			Strike();
		}
	}
	if (bCancelRequested && StopTime<=0 &&
		Elapsed >= MoveData(Action).Impact + (IsHeavyStrike() ? .13f : .06f))
	{
		Start(EYJAction::Roll);
	}
	if (Progress() >= 1.f) Finish();
}

float UYangJianCombat::ImpactPhase() const
{
	const auto& Move = MoveData(Action);
	return Move.Impact / Move.Duration;
}

void UYangJianCombat::Advance(float Previous)
{
	const float End = ImpactPhase();
	const float StartPhase = .29f*End;
	const float Travel = FMath::SmoothStep(StartPhase,End,Progress()) - FMath::SmoothStep(StartPhase,End,Previous);
	float Step = MoveData(Action).Step*Travel;
	const AActor* Aim = Enemy ? static_cast<AActor*>(Enemy.Get()) : Target.Get();
	if (Aim)
		Step = FMath::Min(Step,float(FVector::Dist2D(Aim->GetActorLocation(),Hero->GetActorLocation()))-136.f);
	if (Step > 0) Hero->AddActorWorldOffset(Hero->GetActorForwardVector()*Step,true);
}

void UYangJianCombat::UpdateRoll(float Previous)
{
	const float Phase = Progress();
	const float Travel = FMath::SmoothStep(0.f,1.f,Phase) - FMath::SmoothStep(0.f,1.f,Previous);
	Hero->AddActorWorldOffset(RollDirection * (250*Travel),true);
	PoseRoll(Phase);
}

void UYangJianCombat::PoseRoll(float Phase)
{
	// Fold limbs around the hips, then rotate the visual pose around the tuck.
	// Keep the collision capsule and spring arm upright throughout.
	const float Curl = FMath::SmoothStep(0.f,.25f,Phase)*(1-FMath::SmoothStep(.72f,1.f,Phase));
	auto* Tuck = Hero->Blade->Body.Get();
	if (Phase == 0) Hero->Blade->RememberGrip();
	Tuck->CopyPoseFromSkeletalComponent(Hero->GetMesh());
	auto Bend = [Tuck,Curl](FName Bone, float Angle)
	{
		FTransform Pose = Tuck->GetBoneTransformByName(Bone,EBoneSpaces::ComponentSpace);
		Pose.SetRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Angle*Curl))*Pose.GetRotation());
		Tuck->SetBoneTransformByName(Bone,Pose,EBoneSpaces::ComponentSpace);
	};
	Bend(TEXT("spine_01"),-32);
	Bend(TEXT("spine_03"),-25);
	Bend(TEXT("neck_01"),-32);
	Bend(TEXT("thigh_l"),111);
	Bend(TEXT("thigh_r"),119);
	Bend(TEXT("calf_l"),-124);
	Bend(TEXT("calf_r"),-128);
	Bend(TEXT("upperarm_l"),50);
	Bend(TEXT("upperarm_r"),50);
	Bend(TEXT("lowerarm_l"),42);
	Bend(TEXT("lowerarm_r"),42);

	Hero->Blade->BlendGrip(FMath::SmoothStep(0.f,.20f,Phase));
	const FQuat Spin = FRotator(-360*FMath::SmoothStep(0.f,1.f,Phase),0,0).Quaternion();
	const FTransform Base = Hero->GetMesh()->GetRelativeTransform();
	const FVector Pivot(24*Curl,0,-37*Curl);
	const FVector Offset = Spin.RotateVector(Base.GetLocation()-FVector(24*Curl,0,0));
	Tuck->SetRelativeLocationAndRotation(Pivot+Offset,Spin*Base.GetRotation());
}
