#pragma once

#include "CoreMinimal.h"

class USceneComponent;
enum class ESpearMove : uint8;

namespace SpearAudio
{
	void Swing(USceneComponent* Source,ESpearMove Move);
}
