#pragma once

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

namespace OneShot
{
constexpr int Rate=24000;

// Each playback owns a queue. A timer on the same world stops the procedural voice
// once the last buffer drains, including when we pause or leave a challenge mid-cue.
inline bool Emit(USceneComponent* Parent,const TArray<int16>& PCM,float Volume)
{
	UWorld* World=Parent->GetWorld();
	if (!World || !World->AllowAudioPlayback() || PCM.IsEmpty()) return false;
	const float Seconds=PCM.Num()/float(Rate);
	auto* Wave=NewObject<USoundWaveProcedural>();
	Wave->NumChannels=1;
	Wave->SetSampleRate(Rate);
	Wave->Duration=Seconds;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
	auto* Player=UGameplayStatics::SpawnSoundAttached(Wave,Parent,NAME_None,FVector::ZeroVector,
		EAttachLocation::KeepRelativeOffset,true,Volume);
	if (!Player) return false;
	FTimerHandle Stop;
	World->GetTimerManager().SetTimer(Stop,FTimerDelegate::CreateWeakLambda(Player,[Player](){ Player->Stop(); }),
		Seconds+.06f,false);
	return true;
}
}
