#include "YangJianCombat.h"
#include "DuelGuard.h"
#include "SkyHound.h"
#include "TrainingPost.h"
#include "YangJianCharacter.h"
#include "TrialFlow.h"
#include "RiverScene.h"
#include "FerryLanding.h"
#include "Engine/World.h"
#include "YangJian.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

void UYangJianCombat::ToggleDuel()
{
	if (Hero->Trial->Stage || Hero->Trial->Page != ETrialPage::Playing) return;
	// Multiple release events in a single tick represent one mode change.
	if (ModeFrame == GFrameCounter) return;
	ModeFrame = GFrameCounter;
	ResetArena(!Enemy);
}

void UYangJianCombat::ChallengeElite()
{
	if (Hero->Trial->Stage || Hero->Trial->Page != ETrialPage::Playing) return;
	if (ModeFrame == GFrameCounter || (Enemy && Enemy->Elite)) return;
	ModeFrame = GFrameCounter;
	ResetArena(true,true);
}

void UYangJianCombat::Retry()
{
	if (Hero->Trial->Stage)
	{
		if (Hero->Trial->Page == ETrialPage::Playing && ModeFrame != GFrameCounter)
		{
			ModeFrame = GFrameCounter;
			Hero->Trial->Restart();
		}
		return;
	}
	if (!Enemy || ModeFrame == GFrameCounter) return;
	ModeFrame = GFrameCounter;
	ResetArena(true,Enemy->Elite);
	UE_LOG(LogYangJian,Log,TEXT("Retry hp=%.0f"),Health);
}

void UYangJianCombat::ResetArena(bool DuelMode,bool Elite,EYJArena Arena)
{
	const bool IsRiver=Arena==EYJArena::River;
	CloseEye();
	LowerGuard();
	ParryCooldown = DefenseFlash = 0;
	PerfectTime = StopTime = SparkTime = 0;
	Spirit = 100;
	LowSpirit = InsightFlash = 0;
	if (Locked) ToggleLock();
	bQueued = false;
	Finish();
	ChainWindow = Hurt = Knockout = Exhausted = Shake = 0;
	RegenDelay = 0;
	NextLight = EYJAction::Light1;
	Health = Stamina = 100;
	Hero->GetMesh()->bPauseAnims = false;
	Hero->StopAnimMontage();
	Hero->StopJumping();
	Hero->GetCharacterMovement()->StopMovementImmediately();
	if (RiverArena || Ferry)
	{
		if (Ferry) Ferry->Destroy();
		Ferry=nullptr;
		if (RiverArena) RiverArena->Destroy();
		auto* Boom=Hero->GetCameraBoom();
		Boom->bUsePawnControlRotation=true;
		Boom->TargetArmLength=400;
		Boom->SocketOffset=FVector::ZeroVector;
		Boom->SetRelativeRotation(FRotator::ZeroRotator);
		Hero->GetFollowCamera()->SetRelativeLocation(FVector::ZeroVector);
	}
	RiverArena = nullptr;
	FTransform StartPoint = Spawn;
	if (Arena==EYJArena::Ferry)
	{
		const FVector Center(0,0,AFerryLanding::DeckZ);
		Ferry=GetWorld()->SpawnActor<AFerryLanding>(Center-FVector(0,0,25),FRotator::ZeroRotator);
		if (Ferry) StartPoint.SetLocation(Center+FVector(-2550,0,94));
		else UE_LOG(LogYangJian,Error,TEXT("Cannot open the ferry landing"));
	}
	else if (IsRiver)
	{
		const FVector Center(0,0,River::FloorZ);
		RiverArena = GetWorld()->SpawnActor<ARiverArena>(Center-FVector(0,0,25),FRotator::ZeroRotator);
		if (!RiverArena)
		{
			if (Target) Target->Destroy();
			if (Enemy) Enemy->Destroy();
			Target=nullptr;
			Enemy=nullptr;
			UE_LOG(LogYangJian,Error,TEXT("Unable to create river arena"));
			return;
		}
		StartPoint.SetLocation(Center+FVector(-220,0,94));
	}
	Hero->SetActorTransform(StartPoint,false,nullptr,ETeleportType::TeleportPhysics);
	Hero->GetController()->SetControlRotation(Ferry ? FRotator(-9,0,0) : Spawn.Rotator());
	if (Target) Target->Destroy();
	if (Enemy) Enemy->Destroy();
	Target = nullptr;
	Enemy = nullptr;
	if (Hound) Hound->Recall(this);
	if (Ferry) return;
	if (DuelMode)
	{
		Enemy = GetWorld()->SpawnActor<ADuelGuard>(StartPoint.GetLocation()+(IsRiver ? FVector(440,0,4) : FVector(290,-38,4)),FRotator(0,172,0));
		if (Enemy)
		{
			Enemy->InitializeGuard(this,Elite,IsRiver);
			UE_LOG(LogYangJian,Log,TEXT("Duel started"));
			return;
		}
		UE_LOG(LogYangJian,Warning,TEXT("Guard spawn blocked"));
	}
	SpawnPost();
	UE_LOG(LogYangJian,Log,TEXT("Practice restored"));
}

void UYangJianCombat::LockInput()
{
	if (LockFrame == GFrameCounter) return;
	LockFrame = GFrameCounter;
	if (Ferry)
	{
		const FVector P=Hero->GetActorLocation();
		const FVector Way=Ferry->Site(Ferry->NextSite(P))-P;
		if (Way.Size2D()>15) Hero->GetController()->SetControlRotation(FRotator(-11,Way.Rotation().Yaw,0));
		return;
	}
	ToggleLock();
}

void UYangJianCombat::ToggleLock()
{
	if (!Locked && (!Enemy || Health <= 0 || !Enemy->InReach(1100))) return;
	Locked = !Locked;
	UE_LOG(LogYangJian,Log,TEXT("Lock %s"),Locked ? TEXT("on") : TEXT("off"));
}

void UYangJianCombat::UpdateCamera(float Delta)
{
	if (Locked && (!Enemy || !Enemy->InReach(1250))) ToggleLock();
	if (Locked && Hero->GetController())
	{
		const FVector To = Enemy->GetActorLocation()-Hero->GetActorLocation();
		FRotator Aim = To.Rotation();
		Aim.Pitch = FMath::Clamp(Aim.Pitch*.45-13.,-32.,8.);
		Hero->GetController()->SetControlRotation(FMath::RInterpTo(Hero->GetControlRotation(),Aim,Delta,12));
		if (!IsBusy()) Hero->SetActorRotation(FRotator(0,Aim.Yaw,0));
	}
	auto* Arm = Hero->GetCameraBoom();
	// Orbit the boom independently so forward input still closes on the guard.
	// A side view at melee range keeps both silhouettes visible.
	// Release target selection immediately, but keep the side angle until the fall settles.
	const bool HoldFall = !Arm->bUsePawnControlRotation && Enemy && !Enemy->Health && Enemy->Remaining>0;
	const bool FrameDuel = Locked || HoldFall;
	if (FrameDuel || !Arm->bUsePawnControlRotation)
	{
		FRotator View = Hero->GetControlRotation();
		float Side = 0;
		if (FrameDuel)
		{
			const float Distance = FVector::Dist2D(Hero->GetActorLocation(),Enemy->GetActorLocation());
			const float Close = 1 - FMath::SmoothStep(140.f,550.f,Distance);
			View.Yaw -= 12 + 52*Close;
			View.Pitch -= 5*Close;
			Side = FMath::Min(96.f,Distance*.5f*float(FMath::Sin(FMath::DegreesToRadians(12.f+52*Close))));
		}
		Arm->bUsePawnControlRotation = false;
		const FRotator Orbit = FMath::RInterpTo(Arm->GetComponentRotation(),View,Delta,9);
		Arm->SetWorldRotation(Orbit);
		Arm->SocketOffset.Y = FMath::FInterpTo(Arm->SocketOffset.Y,double(Side),double(Delta),9.);
		if (!FrameDuel && Orbit.Equals(View,.1f) && Arm->SocketOffset.Y < .1)
		{
			Arm->SocketOffset.Y = 0;
			Arm->SetRelativeRotation(FRotator::ZeroRotator);
			Arm->bUsePawnControlRotation = true;
		}
	}
	const float Range = FrameDuel ? FVector::Dist2D(Hero->GetActorLocation(),Enemy->GetActorLocation()) : 0;
	const bool Boss = Enemy && Enemy->Boss;
	const float Framing = Ferry ? 468.f : Boss ? (FrameDuel ? 590.f : 505.f) : FrameDuel ? 420 + 155*FMath::SmoothStep(180.f,700.f,Range) : 400;
	const float Lift = Locked && IsHeavyStrike() ? FMath::Sin(UE_PI*Progress()) : 0;
	const float Dive = Action==EYJAction::Plunge ? 1-FMath::SmoothStep(.25f,.8f,Progress()) : 0.f;
	// Give the overhead wind-up headroom below the warning banner. The player
	// can still steer normally because only the boom length and elevation change.
	const bool Overhead=Locked && Enemy && !Boss && Enemy->Move==ESpearMove::Charge &&
		Enemy->Phase==EGuardPhase::Windup;
	const float Raise=Overhead ? FMath::SmoothStep(.02f,.32f,1-Enemy->Remaining/Enemy->WarningTime) : 0.f;
	const double Elevation = (Boss ? 42. : FrameDuel ? 10.+18*Lift : 0.)+42*Dive+79*Raise;
	Arm->SocketOffset.Z = FMath::FInterpTo(Arm->SocketOffset.Z,Elevation,double(Delta),Dive>0 ? 14. : 7.);
	const float DodgePull = FMath::Max(0.f,PerfectTime-.32f)*90;
	Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength,Framing+DodgePull+40*Lift+24*Charge()+104*Dive+151*Raise,Delta,Dive>0 ? 14.f : 8.f);
	Shake = FMath::Max(0.f,Shake-Delta);
	const float Punch = FMath::Max(SparkTime-.20f,0.f)*(HeavyContact ? 86 : 34);
	Hero->GetFollowCamera()->SetRelativeLocation(FVector(Punch,Shake*14*FMath::Sin(Shake*84),Shake*22*FMath::Cos(Shake*67)));
}

void UYangJianCombat::BladeImpact(FVector Center, bool Heavy)
{
	Contact = Center + FVector(0,0,24) - Hero->GetActorForwardVector()*25;
	HeavyContact = Heavy;
	SparkTime = .36f;
	HeldProgress = Progress();
	StopTime = Heavy ? .084f : .042f;
	Hero->GetMesh()->bPauseAnims = true;
	if (Enemy) Enemy->GetMesh()->bPauseAnims = true;
	Impact(Heavy);
	UE_LOG(LogYangJian,Log,TEXT("%s stop %.3f"),Heavy ? TEXT("Heavy") : TEXT("Light"),StopTime);
}

void UYangJianCombat::TickFeedback(float Delta)
{
	PerfectTime = FMath::Max(0.f,PerfectTime-Delta);
	SparkTime = FMath::Max(0.f,SparkTime-Delta);
	// Only hold the contact pose. Input buffers and resource timers stay responsive.
	if (StopTime <= 0) return;
	StopTime = FMath::Max(0.f,StopTime-Delta);
	if (StopTime == 0)
	{
		Hero->GetMesh()->bPauseAnims = false;
		if (Enemy) Enemy->GetMesh()->bPauseAnims = false;
		UE_LOG(LogYangJian,Log,TEXT("Contact resumed"));
	}
}

void UYangJianCombat::Impact(bool Strong)
{
	Shake = Strong ? .16f : .09f;
	if (!GetWorld()->AllowAudioPlayback()) return;
	// A short noise transient over a rapidly decaying low-frequency impact.
	auto* Wave = NewObject<USoundWaveProcedural>();
	Wave->SetSampleRate(24000);
	Wave->NumChannels = 1;
	Wave->Duration = .24f;
	TArray<int16> Samples;
	FRandomStream Noise(741);
	for (int I=0; I<5760; ++I)
	{
		const float T = I/24000.f;
		const float Bass = FMath::Sin((Strong ? 390.f : 1080.f)*T + 9*(1-FMath::Exp(-80*T)));
		const float Snap = Noise.FRandRange(-1,1)*FMath::Exp((Strong ? -58 : -115)*T);
		const float Steel = (.22f*FMath::Sin(T*8150)+.14f*FMath::Sin(T*12130))*FMath::Exp(-32*T);
		const float Body = Strong ? Bass*FMath::Exp(-21*T) : .55f*Bass*FMath::Exp(-42*T)+Steel;
		Samples.Add(int16((Strong ? 14300 : 11400)*(Body+Snap)));
	}
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
	if (auto* Player = UGameplayStatics::SpawnSound2D(this,Wave))
	{
		FTimerHandle StopHandle;
		GetWorld()->GetTimerManager().SetTimer(StopHandle,FTimerDelegate::CreateWeakLambda(Player,[Player](){Player->Stop();}),.28f,false);
		UE_LOG(LogYangJian,Log,TEXT("Impact audio started: %s"),Strong ? TEXT("heavy") : TEXT("light"));
	}
}
