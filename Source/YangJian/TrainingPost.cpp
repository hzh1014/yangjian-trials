#include "TrainingPost.h"
#include "YangJian.h"
#include "YangJianCombat.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

ATrainingPost::ATrainingPost()
{
	PrimaryActorTick.bCanEverTick = true;
	auto* Collider = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Collider"));
	Collider->InitCapsuleSize(34,96);
	Collider->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Collider);
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Post"));
	Body->SetupAttachment(Collider);
	Body->SetRelativeLocation({0,0,-96});
	Shapes.Load();
}

void ATrainingPost::BeginPlay()
{
	Super::BeginPlay();
	const FLinearColor Bark(.27f,.085f,.025f), Iron(.035f,.045f,.068f), Brass(.9f,.49f,.12f), Red(.55f,.02f,.012f);
	Shapes.Part(Body, Shapes.Cylinder, {78,78,13}, {0,0,6}, Iron);
	Shapes.Part(Body, Shapes.Cylinder, {61,61,9}, {0,0,17}, Brass);
	Wood = Shapes.Part(Body, Shapes.Cylinder, {44,44,148}, {0,0,91}, Bark);
	Shapes.Part(Body, Shapes.Cylinder, {34,34,34}, {0,0,181}, Bark);
	Shapes.Part(Body, Shapes.Cylinder, {36,36,9}, {0,0,184}, Red);
	Shapes.Part(Body, Shapes.Cylinder, {14,14,121}, {0,0,126}, Bark, FRotator(0,0,90));
	for (double Z : {34.,82.,153.})
	{
		Shapes.Part(Body, Shapes.Cylinder, {46,46,12}, {0,0,Z}, Iron);
		Shapes.Part(Body, Shapes.Cylinder, {47,47,3}, {0,0,Z+4}, Brass);
	}
	for (double Y : {-51.,51.})
		Shapes.Part(Body, Shapes.Cylinder, {16,16,12}, {0,Y,126}, Red, FRotator(0,0,90));
	const FRotator Face(-90,0,0);
	Shapes.Part(Body, Shapes.Cylinder, {49,49,8}, {22,0,118}, Brass, Face);
	Shapes.Part(Body, Shapes.Cylinder, {42,42,4}, {27,0,118}, Red, Face);
	Shapes.Part(Body, Shapes.Cylinder, {19,19,4}, {30,0,118}, Brass, Face);
	UE_LOG(LogYangJian, Log, TEXT("Training ready"));
}

bool ATrainingPost::CanReach(const AActor* Player, float Range) const
{
	const FVector From = Player->GetActorLocation();
	const FVector To = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PracticeLine),false,Player);
	Params.AddIgnoredActor(this);
	return FVector::DistSquared(From,To) <= Range*Range &&
		!GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,Params);
}

void ATrainingPost::Hit(int32 Damage, UYangJianCombat* Attacker)
{
	if (!Health) return;
	Trainee = Attacker;
	LastDamage = FMath::Min(Damage, Health);
	Health -= LastDamage;
	Flash = .5f;
	UE_LOG(LogYangJian, Log, TEXT("Impact damage=%d hp=%d"), LastDamage, Health);
	if (!Health)
	{
		Warning = 0;
		Respawn = 2.f;
		Hits = 0;
	}
	else if (++Hits == 3)
	{
		Hits = 0;
		Warning = CounterDelay;
		UE_LOG(LogYangJian, Log, TEXT("Counter armed"));
	}
}

void ATrainingPost::Tick(float Delta)
{
	Super::Tick(Delta);
	Flash = FMath::Max(0.f,Flash-Delta);
	Burst = FMath::Max(0.f,Burst-Delta);
	if (Respawn > 0 && (Respawn -= Delta) <= 0)
	{
		Health = 120;
		UE_LOG(LogYangJian, Log, TEXT("Dummy reset hp=120"));
	}
	if (Warning > 0 && (Warning -= Delta) <= 0)
	{
		Burst = .22f;
		if (Trainee.IsValid() && CanReach(Trainee->GetOwner(), CounterRange))
			Trainee->ReceiveCounter();
	}
	const float Recoil = FMath::Max(Flash-.24f,0.f)/.26f;
	const float Lean = Health ? Recoil*Recoil*12 : 50*FMath::SmoothStep(0.f,.25f,2.f-Respawn);
	Body->SetRelativeRotation(FRotator(Lean,0,0));
	const FLinearColor Tint = Warning > 0 ? FLinearColor(.95f,.01f,.005f) : FLinearColor(.27f,.085f,.025f);
	Wood->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(Tint,FLinearColor(3,2,1),Recoil*Recoil));
}
