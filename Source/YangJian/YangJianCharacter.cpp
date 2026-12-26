// Copyright Epic Games, Inc. All Rights Reserved.

#include "YangJianCharacter.h"
#include "YangJianCombat.h"
#include "TrainingVisuals.h"
#include "TrialFlow.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "YangJian.h"

AYangJianCharacter::AYangJianCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
	Combat = CreateDefaultSubobject<UYangJianCombat>(TEXT("Combat"));
	Trial = CreateDefaultSubobject<UTrialFlow>(TEXT("Trial"));
	Blade = CreateDefaultSubobject<UPracticeBlade>(TEXT("PracticeBlade"));
	Blade->SetupAttachment(RootComponent);

	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character)
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AYangJianCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	Trial->BindMenu(PlayerInputComponent);
	StopSprint();
	PlayerInputComponent->BindKey(EKeys::F, IE_Released, Combat.Get(), &UYangJianCombat::ToggleDuel);
	PlayerInputComponent->BindKey(EKeys::G, IE_Released, Combat.Get(), &UYangJianCombat::ChallengeElite);
	PlayerInputComponent->BindKey(EKeys::Q, IE_Released, Combat.Get(), &UYangJianCombat::LockInput);
	PlayerInputComponent->BindKey(EKeys::E, IE_Released, Combat.Get(), &UYangJianCombat::OpenEye);
	PlayerInputComponent->BindKey(EKeys::C, IE_Released, Combat.Get(), &UYangJianCombat::CallHound);
	PlayerInputComponent->BindKey(EKeys::R, IE_Released, Combat.Get(), &UYangJianCombat::Retry);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, Combat.Get(), &UYangJianCombat::Light);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, Combat.Get(), &UYangJianCombat::Heavy);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, Combat.Get(), &UYangJianCombat::ReleaseHeavy).bExecuteWhenPaused = true;
	PlayerInputComponent->BindKey(EKeys::Z, IE_Pressed, Combat.Get(), &UYangJianCombat::RaiseGuard);
	PlayerInputComponent->BindKey(EKeys::Z, IE_Released, Combat.Get(), &UYangJianCombat::LowerGuard);
	PlayerInputComponent->BindKey(EKeys::X, IE_Pressed, Combat.Get(), &UYangJianCombat::Execute);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, Combat.Get(), &UYangJianCombat::Dodge);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AYangJianCharacter::StartSprint);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AYangJianCharacter::StopSprint);

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {

		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AYangJianCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AYangJianCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AYangJianCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AYangJianCharacter::Look);
	}
	else
	{
		UE_LOG(LogYangJian, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AYangJianCharacter::StartSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AYangJianCharacter::StopSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AYangJianCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AYangJianCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AYangJianCharacter::DoMove(float Right, float Forward)
{
	if (!Combat->IsBusy() && !Combat->Blocking && GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AYangJianCharacter::DoLook(float Yaw, float Pitch)
{
	if (!Combat->Locked && GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AYangJianCharacter::DoJumpStart()
{
	// signal the character to jump
	if (!Combat->IsBusy() && !Combat->Blocking) Jump();
}

void AYangJianCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}
