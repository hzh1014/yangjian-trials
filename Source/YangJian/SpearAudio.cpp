#include "SpearAudio.h"
#include "DuelGuard.h"
#include "OneShot.h"
#include "YangJian.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

namespace SpearAudio
{
namespace
{
TArray<int16> Wind(ESpearMove Move,float Seconds)
{
	const int32 Count=FMath::RoundToInt(Seconds*OneShot::Rate);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(Count);
	FRandomStream Air(3165+static_cast<int32>(Move)*7851);
	float Wash=0,Deep=0,Motion=0;
	for (int I=0;I<Count;++I)
	{
		const float T=I/float(OneShot::Rate),U=I/float(Count-1);
		const float N=Air.FRandRange(-1,1);
		Wash+=.31f*(N-Wash);
		Deep+=.056f*(Wash-Deep);
		Motion+=.006f*(Deep-Motion);
		const float Foam=N-Wash;
		const float Spray=Wash-Deep;
		const float Rumble=FMath::Clamp(Deep*3.5f,-1.f,1.f);
		const float Pulse=FMath::Sin(UE_PI*U);
		const float Swell=.54f+FMath::Clamp(Motion*7.f,-.46f,.46f);
		float Sample=0;
		switch (Move)
		{
		case ESpearMove::Thrust:
			Sample=(.23f*Foam+.34f*Spray+.26f*Rumble)*Pulse*Pulse*Pulse;
			Sample+=.083f*FMath::Sin(15300*T-22900*T*T)*Pulse;
			break;
		case ESpearMove::Sweep:
			Sample=Pulse*(.44f*Spray+.28f*Rumble+.11f*Foam)*(.62f+.67f*Swell);
			Sample+=.113f*FMath::Sin(850*T+6150*T*T)*Pulse;
			break;
		case ESpearMove::Charge:
			Sample=(.53f*Rumble+.47f*Spray+.14f*Foam)*U*Pulse;
			Sample+=.19f*FMath::Sin(2220*T-1750*T*T+2*FMath::Sin(65*T))*Pulse;
			break;
		}
		Samples[I]=int16(FMath::Clamp(Sample,-1.f,1.f)*24700);
	}
	return Samples;
}
}
void Swing(USceneComponent* Source,ESpearMove Move)
{
	if (!Source->GetWorld()->AllowAudioPlayback()) return;
	static constexpr float Lengths[]={.29f,.35f,.48f};
	static const TCHAR* Names[]={TEXT("thrust"),TEXT("sweep"),TEXT("charge")};
	static TArray<int16> Bank[UE_ARRAY_COUNT(Lengths)];
	const auto Index=static_cast<int32>(Move);
	auto& PCM=Bank[Index];
	if (PCM.IsEmpty()) PCM=Wind(Move,Lengths[Index]);
	if (OneShot::Emit(Source,PCM,.59f))
		UE_LOG(LogYangJian,Log,TEXT("Spear sound %s"),Names[Index]);
}
}
