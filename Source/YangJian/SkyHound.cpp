#include "SkyHound.h"
#include "FerryLanding.h"
#include "Regalia.h"
#include "YangJianCombat.h"
#include "DuelGuard.h"
#include "YangJian.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"

ASkyHound::ASkyHound()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Shapes.Load();
}

void ASkyHound::BeginPlay()
{
	Super::BeginPlay();
	auto Joint = [&](FVector Offset)
	{
		auto* Node = NewObject<USceneComponent>(this);
		Node->SetupAttachment(Body);
		Node->SetRelativeLocation(Offset);
		Node->RegisterComponent();
		return Node;
	};
	Regalia::Hound(Body,Shapes.Regalia);
	for (double Side : {-1.,1.})
		for (double X : {-23.,21.})
		{
			auto* Leg = Joint({X,Side*9,0});
			Legs.Add(Leg);
			Regalia::Leg(Leg,Shapes.Regalia,X<0);
		}
	Tail = Joint({-29,0,4});
	Regalia::Tail(Tail,Shapes.Regalia);
	UE_LOG(LogYangJian,Log,TEXT("Hound ready"));
}

FVector ASkyHound::Ground(FVector Position) const
{
	FHitResult Floor;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HoundFloor),false,Combat->GetOwner());
	if (Combat->Enemy) Params.AddIgnoredActor(Combat->Enemy);
	if (GetWorld()->LineTraceSingleByChannel(Floor,Position+FVector(0,0,65),Position-FVector(0,0,450),ECC_WorldStatic,Params))
		Position.Z = Floor.ImpactPoint.Z;
	return Position;
}

FVector ASkyHound::Heel() const
{
	auto* Hero = Combat->GetOwner();
	const auto* Ferry=Combat->Ferry.Get();
	if (Ferry && Ferry->Tracking!=INDEX_NONE)
	{
		// Keep the dog visible even if the player stops to read an inscription.
		const FVector Goal=Ferry->Site(Ferry->Tracking);
		const FVector Origin=Hero->GetActorLocation();
		const FVector Along=(Goal-Origin).GetSafeNormal2D();
		const double Lead=FMath::Clamp(FVector::Dist2D(Origin,Goal)-97.,-92.,490.);
		return Ground(Origin+Along*Lead+FVector(-Along.Y,Along.X,0)*59);
	}
	return Ground(Hero->GetActorLocation()+FRotator(0,Hero->GetActorRotation().Yaw,0).RotateVector({-74,-107,0}));
}

bool ASkyHound::ClearPath(FVector End) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HoundPath),false,Combat->GetOwner());
	Params.AddIgnoredActor(Combat->Enemy);
	return !GetWorld()->LineTraceTestByChannel(GetActorLocation()+FVector(0,0,48),End,ECC_Visibility,Params);
}

void ASkyHound::Recall(UYangJianCombat* OwnerCombat)
{
	Combat = OwnerCombat;
	Leap = Cooldown = Denied = 0;
	SetActorLocationAndRotation(Heel(),Combat->GetOwner()->GetActorRotation());
}

void ASkyHound::Command()
{
	if (!Combat || LastInput == GFrameCounter) return;
	LastInput = GFrameCounter;
	if (Combat->Ferry)
	{
		Combat->Ferry->Guide(Combat->GetOwner()->GetActorLocation());
		return;
	}
	auto* Guard = Combat->Enemy.Get();
	if (!Guard || Guard->Rise>0 || !Guard->Health || Combat->Health <= 0) return;
	if (Cooldown > 0)
	{
		UE_LOG(LogYangJian,Log,TEXT("Hound cooldown"));
		return;
	}
	if (!Guard->InReach(750) || !ClearPath(Guard->GetActorLocation()))
	{
		Denied = .7f;
		return;
	}
	Takeoff = GetActorLocation();
	Leap = .38f;
	Cooldown = Recovery;
	UE_LOG(LogYangJian,Log,TEXT("Hound launched"));
}

void ASkyHound::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!Combat) return;
	Cooldown = FMath::Max(0.f,Cooldown-Delta);
	Denied = FMath::Max(0.f,Denied-Delta);
	auto* Guard = Combat->Enemy.Get();
	if (!Guard || !Guard->Health || Combat->Health <= 0) Leap = 0;
	const bool Pin = Guard && Guard->Phase == EGuardPhase::Pinned;
	const FVector Old = GetActorLocation();
	FVector Next;
	FRotator Facing;
	if (Leap > 0 || Pin)
	{
		const FVector Center = Guard->GetActorLocation();
		const FVector Side = Guard->GetActorRightVector();
		const FVector End = Ground(Center+Side*79);
		Facing = (-Side).Rotation();
		Next = End;
		if (Leap > 0)
		{
			Leap = FMath::Max(0.f,Leap-Delta);
			const float T = 1-Leap/.38f;
			Next = FMath::Lerp(Takeoff,End,T)+FVector(0,0,72*4*T*(1-T));
			if (Leap == 0 && Guard->InReach(850) && ClearPath(Center)) Combat->HoundHit();
		}
	}
	else
	{
		const FVector Goal = Heel();
		Next = FMath::VInterpConstantTo(Old,Goal,Delta,820);
		if (FVector::DistSquared(Old,Goal)>900*900) Next = Goal;
		Facing = FVector::Dist2D(Goal,Next)>18 ? (Goal-Next).GetSafeNormal2D().Rotation() : Combat->GetOwner()->GetActorRotation();
	}
	SetActorLocationAndRotation(Next,FMath::RInterpTo(GetActorRotation(),Facing,Delta,15));
	Pose(Delta,FVector::Dist2D(Next,Old)/FMath::Max(Delta,.001f),Pin);
}

void ASkyHound::Pose(float Delta,float Speed,bool Pin)
{
	Stride += Delta*(Speed > 5 ? 17 : 4);
	const float Run = FMath::Clamp(Speed/380.f,0.f,1.f);
	const float Bob = FMath::Sin(Stride*2)*Run*2;
	Body->SetRelativeLocationAndRotation(FVector(0,0,46+Bob),FRotator(Pin ? -12.f : Leap*55,0,0));
	Tail->SetRelativeRotation(FRotator(0,17*FMath::Sin(Stride),0));
	for (int I=0;I<Legs.Num();++I)
	{
		const float Swing = (I==0 || I==3) ? 1.f : -1.f;
		const float Pitch = Leap > 0 ? (I%2 ? 55.f : -45.f) : Swing*Run*34*FMath::Sin(Stride);
		Legs[I]->SetRelativeRotation(FRotator(Pitch,0,0));
	}
}
