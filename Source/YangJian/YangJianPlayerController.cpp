// Copyright Epic Games, Inc. All Rights Reserved.


#include "YangJianPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "YangJian.h"
#include "Widgets/Input/SVirtualJoystick.h"

void AYangJianPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogYangJian, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void AYangJianPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

bool AYangJianPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

#if UE_BUILD_DEVELOPMENT
// Input.-key flushes *every* held key. For tests of overlapping holds, deliver a single
// edge to the local controller without changing the state of the other controls.
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

static FAutoConsoleCommandWithWorldAndArgs ReplayKey(
	TEXT("YJ.Key"), TEXT("Test slots only. YJ.Key Down|Up <digital key>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
	{
		int32 Slot=0;
		if (!World || World->GetNetMode()!=NM_Standalone ||
			!FParse::Value(FCommandLine::Get(),TEXT("YJTestSlot="),Slot) || Slot<=0) return;
		auto* PC=World->GetFirstPlayerController();
		if (!PC || Args.Num()!=2) return;
		const FKey Key{FName(*Args[1])};
		const bool Down=Args[0]==TEXT("Down");
		if (!Key.IsValid() || Key.IsAnalog() || (!Down && Args[0]!=TEXT("Up")))
		{
			UE_LOG(LogYangJian,Error,TEXT("Invalid digital test event"));
			return;
		}
		auto Event=FInputKeyEventArgs::CreateSimulated(Key,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,0);
		Event.DeltaTime=World->GetDeltaSeconds();
		PC->InputKey(Event);
		UE_LOG(LogYangJian,Log,TEXT("Replay key %s %s"),*Args[0],*Args[1]);
	}));
#endif
