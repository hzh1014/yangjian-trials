#pragma once

#include "ModelForm.h"

namespace YShrine
{
	void ShrineLamp(YJForm::FForm& M,FVector P,double Scale);
	void Canopy(YJForm::FForm& M,FVector P,FVector Forward,FVector Right,double Width,double Depth);
	void SkyGate(YJForm::FForm& M,FVector Center,FVector Forward,FVector Right);
	void RiverLandscape(YJForm::FForm& M,bool DistantOnly=false);
	void DistantLight(AActor* Owner,USceneComponent* Parent,FVector Position,FLinearColor Color);
}
