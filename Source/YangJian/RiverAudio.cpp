#include "RiverAudio.h"
#include "YangJian.h"
#include "OneShot.h"

namespace RiverAudio
{
namespace
{
using OneShot::Rate;
struct FVoice
{
	const TCHAR* Name;
	float Seconds;
};
constexpr FVoice Voices[]={
	{TEXT("rise"),1.15f}, {TEXT("spout"),.69f}, {TEXT("surge"),.85f}, {TEXT("claw"),.39f},
	{TEXT("splash"),.78f}, {TEXT("wrath"),.90f}, {TEXT("sink"),1.31f},
	{TEXT("oar"),2.75f}, {TEXT("sight"),.54f}, {TEXT("kindle"),.68f}, {TEXT("return"),.96f}
};
static_assert(UE_ARRAY_COUNT(Voices)==static_cast<int32>(ECue::Count));

// One-shot effects. A low-pass pair splits turbulent water into hiss, wash and undertow.
TArray<int16> Synthesize(ECue Cue,float Duration)
{
	const int32 Count=FMath::RoundToInt(Duration*Rate);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(Count);
	FRandomStream Air(317+static_cast<int32>(Cue)*911);
	float Wash=0,Deep=0,Motion=0;
	for (int32 I=0;I<Count;++I)
	{
		const float T=I/float(Rate);
		const float U=I/float(Count-1);
		const float N=Air.FRandRange(-1,1);
		Wash+=.28f*(N-Wash);
		Deep+=.037f*(Wash-Deep);
		Motion+=.002f*(Deep-Motion);
		const float Foam=N-Wash;
		const float Spray=Wash-Deep;
		const float Rumble=FMath::Clamp(Deep*3.8f,-1.f,1.f);
		const float Pulse=FMath::Sin(UE_PI*U);
		const float Swell=.54f+FMath::Clamp(Motion*7.f,-.46f,.46f);
		const float Tail=FMath::Exp(-5*U);
		float Sample=0;
		switch (Cue)
		{
		case ECue::Count: checkNoEntry(); break;
		case ECue::Rise:
			Sample=(.33f*Rumble+.64f*Spray+.15f*Foam)*Swell*Pulse;
			Sample+=.23f*Pulse*FMath::Sin(218*T+126*T*T+Swell);
			break;
		case ECue::Spout:
			// A small ascending bubble and a narrow stream announce a targeted column.
			Sample=.35f*FMath::Sin(1750*T+4700*T*T)*FMath::Exp(-14*T);
			Sample+=Pulse*(.34f*Spray+.18f*Foam)*Swell;
			break;
		case ECue::Surge:
			// Two broad pulses distinguish a ring from the much higher single spout.
			Sample=FMath::Abs(FMath::Sin(U*2*UE_PI))*
				(.31f*FMath::Sin(617*T-192*T*T)+.34f*Rumble+.26f*Spray);
			break;
		case ECue::Claw:
			Sample=(.29f*Foam+.48f*Spray+.28f*FMath::Sin(6780*T-5340*T*T))*Tail;
			Sample+=.14f*FMath::Sin(11742*T+Swell)*FMath::Exp(-11*T);
			break;
		case ECue::Splash:
			Sample=(.58f*Rumble+.41f*Foam+.32f*FMath::Sin(477*T+7*(1-Tail)))*Tail;
			Sample+=(.68f*Spray+.09f*Foam)*Swell*Pulse;
			break;
		case ECue::Wrath:
			Sample=Pulse*(.32f*Rumble+.28f*FMath::Sin(710*T-224*T*T+2*FMath::Sin(63*T))
				+.19f*FMath::Sin(1040*T-313*T*T+Swell));
			break;
		case ECue::Oar:
			// Soft slap on the timbers followed by a receding band of river foam.
			Sample=(.36f*Spray+.21f*Rumble)*Swell*Pulse*Pulse;
			Sample+=.08f*FMath::Sin(513*T+7*FMath::Sin(T*9))*FMath::Exp(-4*T);
			Sample+=.085f*Foam*FMath::Abs(FMath::Sin(7*U))*Pulse;
			break;
		case ECue::Sight:
			// An exhalation as the false surface peels away.
			Sample=(.34f*Spray+.062f*Foam)*Pulse*(.45f+.55f*Swell);
			Sample+=.09f*FMath::Sin(2200*T+6800*T*T+Swell)*Pulse*Pulse;
			break;
		case ECue::Kindle:
			// A flint catches a wick. Keep the crackle brief and dry.
			Sample=(.39f*Foam+.23f*Spray+.12f*Rumble)*FMath::Exp(-12*T);
			Sample+=.33f*(Rumble+.55f*Spray)*Pulse*Pulse*(.9f-U);
			if (N>.965f) Sample+=.14f*Foam*Pulse;
			break;
		case ECue::Return:
			Sample=.41f*Rumble*Tail+(.23f*Spray+.11f*Foam)*Pulse*Swell;
			Sample+=.25f*FMath::Sin(786*T+242*T*T+8*FMath::Sin(T*6))*Pulse*(1-U);
			break;
		case ECue::Sink:
			Sample=(.32f*Rumble+.56f*Spray)*Swell*(1-U);
			Sample+=.21f*Pulse*FMath::Sin(634*T-170*T*T+2*FMath::Sin(42*T));
			break;
		}
		const float Gate=FMath::Min(1.f,T*220)*FMath::Min(1.f,(1-U)*23);
		Samples[I]=static_cast<int16>(FMath::Clamp(Sample*Gate,-1.f,1.f)*22500);
	}
	return Samples;
}
}

void Play(USceneComponent* Parent,ECue Cue)
{
	UWorld* World=Parent->GetWorld();
	if (!World || !World->AllowAudioPlayback()) return;
	const int32 Index=static_cast<int32>(Cue);
	const FVoice& Voice=Voices[Index];
	// Game-thread only. Reuse PCM across retries; playback has its own stream and lifetime.
	static TArray<int16> SoundBank[UE_ARRAY_COUNT(Voices)];
	auto& PCM=SoundBank[Index];
	if (PCM.IsEmpty()) PCM=Synthesize(Cue,Voice.Seconds);
	if (!OneShot::Emit(Parent,PCM,.72f)) return;
	UE_LOG(LogYangJian,Log,TEXT("River sound %s"),Voice.Name);
}
}
