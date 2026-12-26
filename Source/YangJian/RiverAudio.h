#pragma once

class USceneComponent;

namespace RiverAudio
{
	enum class ECue { Rise, Spout, Surge, Claw, Splash, Wrath, Sink, Oar, Sight, Kindle, Return, Count };
	void Play(USceneComponent* Parent,ECue Cue);
}
