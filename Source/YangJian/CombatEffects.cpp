#include "YangJianHUD.h"
#include "YangJianCharacter.h"
#include "YangJianCombat.h"
#include "TrainingVisuals.h"
#include "DuelGuard.h"
#include "SpearStance.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void AYangJianHUD::DrawCombatEffects(const AYangJianCharacter* Hero,float Scale)
{
	const auto* Combat = Hero->Combat.Get();
	const double Now = GetWorld()->GetTimeSeconds();
	const bool Heavy = Combat->IsHeavyStrike();
	const float T = Combat->Progress();
	// Store world positions so camera motion alone never generates a slash.
	if (Combat->IsRolling() || Combat->GetAction()==EYJAction::Idle) Trail.Reset();
	else if (T < Combat->ImpactPhase()*.42f) Trail.Reset();
	else if (T < Combat->ImpactPhase()+.23f && Combat->StopTime<=0)
	{
		const FTransform Blade = Hero->Blade->GetComponentTransform();
		const FVector Tip = Blade.TransformPosition({200,0,0});
		if (Trail.IsEmpty() || FVector::DistSquared(Trail.Last().Tip,Tip)>1)
			Trail.Add({Blade.TransformPosition({132,0,0}),Tip,Now});
	}
	const float Lifetime = Heavy ? .18f : .12f;
	Trail.RemoveAll([&](const FTrailPoint& Point){return Now-Point.Time > Lifetime;});
	auto Stroke = [&](FVector A,FVector B,FLinearColor Color,float Thickness)
	{
		const FVector Start = Project(A), End = Project(B);
		const FVector2D Axis(End.X-Start.X,End.Y-Start.Y);
		const double Length = Axis.Size();
		if (Start.Z<=0 || End.Z<=0 || Length<.5 || Length>Canvas->SizeX*.55) return;
		// Canvas lines ignore alpha. Translucent tiles let the arc fade behind the blade.
		const double Width = Thickness*Scale;
		FCanvasTileItem Strip(FVector2D(Start.X,Start.Y-Width*.5),FVector2D(Length+.5,Width),Color);
		Strip.BlendMode = SE_BLEND_Translucent;
		Strip.PivotPoint = FVector2D(0,.5);
		Strip.Rotation = FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Axis.Y,Axis.X)),0);
		Canvas->DrawItem(Strip);
	};
	for (int I=1; I<Trail.Num(); ++I)
	{
		const auto& A = Trail[I-1];
		const auto& B = Trail[I];
		const float Fade = 1-(Now-B.Time)/Lifetime;
		for (int J=0; J<=8; ++J)
		{
			const float U = .38f+.62f*J/8.f;
			const float Alpha = U*U*Fade*Fade;
			const FLinearColor Tint = (Heavy || Combat->GetAction()==EYJAction::Light3) ? FLinearColor(1,.49f,.08f,Alpha*.45f) : FLinearColor(.25f,.94f,1,Alpha*.39f);
			Stroke(FMath::Lerp(A.Root,A.Tip,U),FMath::Lerp(B.Root,B.Tip,U),Tint,6*Fade+1);
		}
		Stroke(A.Tip,B.Tip,FLinearColor(1,.98f,.78f,Fade),3*Fade);
	}

	const auto* Opponent=Combat->Enemy.Get();
	const auto* Stance=Opponent ? Opponent->Stance.Get() : nullptr;
	// The edge uses exactly the same cone angle and world-space range as the impact.
	// Keep the player's side of the sector open so the feet stay legible.
	if (Stance && (Opponent->Phase==EGuardPhase::Windup || Stance->GroundBurst()>0))
	{
		const float Burst=Stance->GroundBurst();
		const bool Releasing=Burst>0;
		const FVector O=Releasing ? Stance->ShockOrigin : Opponent->GetActorLocation()-FVector(0,0,93);
		const float Facing=Releasing ? Stance->ShockYaw : Opponent->GetActorRotation().Yaw;
		const float Spread=FMath::RadiansToDegrees(FMath::Acos(Opponent->SpearCos()));
		const float Radius=Opponent->SpearRange();
		const float Time=Releasing ? 1-Burst : FMath::Clamp(1-Opponent->Remaining/Opponent->WarningTime,0.f,1.f);
		const bool Charged=Opponent->Move==ESpearMove::Charge;
		const FLinearColor Edge=Releasing ? FLinearColor(1,.68f,.19f,Burst) :
			Charged ? FLinearColor(1,.34f,.06f,.58f+.33f*Time) : FLinearColor(1,.65f,.15f,.42f+.45f*Time);
		auto Radial=[&](float Fraction)
		{
			return FRotator(0,Facing+(2*Fraction-1)*Spread,0).Vector();
		};
		constexpr int Pieces=44;
		const float Front=Releasing ? Radius*(1-.33f*Burst*Burst) : Radius*(.28f+.72f*Time);
		for (int I=0; I<Pieces; ++I)
		{
			const FVector A=Radial(I/float(Pieces)),B=Radial((I+1)/float(Pieces));
			Stroke(O+A*Radius,O+B*Radius,Edge,Charged ? 2.8f : 1.6f);
			if (I%4==0 || I==Pieces-1)
				Stroke(O+A*(Radius-10),O+A*Radius,Edge,1.5f);
			if (Releasing || Charged)
			{
				Stroke(O+A*Front,O+B*Front,FLinearColor(1,.29f,.03f,Releasing ? Burst : .44f),
					Releasing ? 2+13*Burst : 2);
			}
			if (Releasing && I%2==0)
			{
				const FVector Tail=O+A*Front;
				const FVector Tip=Tail+FVector(0,0,48+18*(I%7))*Burst;
				Stroke(Tail-A*26,Tip,FLinearColor(1,.46f,.09f,.76f*Burst),3*Burst);
			}
		}
		for (float Side : {0.f,1.f})
		{
			const FVector D=Radial(Side);
			Stroke(O+D*33,O+D*Radius,Edge,2);
		}
	}
	// Retain a short trace of the spear in world space. It only appears during the
	// committed stroke. Waiting or rotating the view cannot produce an attack trail.
	if (LastStance.Get()!=Stance || !Stance || Stance->Momentum()<=0)
	{
		LastStance=Opponent ? Opponent->Stance.Get() : nullptr;
		SpearTrail.Reset();
	}
	if (Stance && Stance->Momentum()>0)
	{
		const float Strength=Stance->Momentum();
		const FVector P=Stance->Tip();
		const FVector Dir=(P-Opponent->GetActorLocation()).GetSafeNormal();
		const FLinearColor Hue=Opponent->Enraged() ? FLinearColor(1,.13f,.035f) : FLinearColor(1,.56f,.075f);
		if (SpearTrail.IsEmpty() || FVector::DistSquared(SpearTrail.Last().Tip,P)>4)
			SpearTrail.Add({P-Dir*48,P,Now});
		SpearTrail.RemoveAll([&](const FTrailPoint& Pt){return Now-Pt.Time>.129;});
		for (int J=1;J<SpearTrail.Num();++J)
		{
			const auto& A=SpearTrail[J-1];
			const auto& B=SpearTrail[J];
			const float Weight=Strength*(1-(Now-B.Time)/.13f);
			for (float U:{0.f,.3f,.6f,.92f})
				Stroke(FMath::Lerp(A.Root,A.Tip,U),FMath::Lerp(B.Root,B.Tip,U),
					FLinearColor(Hue.R,Hue.G,Hue.B,.43f*Weight*(U+.2f)),1+6*Weight);
		}
		if (Opponent->Phase==EGuardPhase::Windup)
		{
			const FVector Axis=FVector::CrossProduct(FVector::UpVector,Dir).GetSafeNormal();
			for (auto Spin:{Axis,FVector::UpVector})
			{
				const FVector Cross=Spin*(7+10*Strength);
				Stroke(P-Cross,P+Cross,FLinearColor(1,.72f,.21f,.93f*Strength),2.2f);
			}
		}
	}
	auto Ring = [&](FVector Center,float Radius,FLinearColor Tint,float Thickness)
	{
		FVector Last = Center+FVector(Radius,0,0);
		for (int I=1; I<=56; ++I)
		{
			const double Angle = I*UE_TWO_PI/56;
			const FVector Point = Center+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Radius;
			Stroke(Last,Point,Tint,Thickness);
			Last = Point;
		}
	};
	if (const float Load=Combat->Charge(); Load>0)
	{
		// Draw bright filings gathering along the actual blade as the grips slide back.
		const FTransform Blade=Hero->Blade->GetComponentTransform();
		const FLinearColor Gold(1,.72f,.18f,.25f+.72f*Load);
		for (int I=0; I<14; ++I)
		{
			const float U=FMath::Frac(Load*1.8f+I*.137f);
			const double A=I*2.4+Load*4.2;
			const FVector Offset(0,FMath::Cos(A),FMath::Sin(A));
			const FVector Tail=FVector(42+125*U,0,0)+Offset*(34-27*U);
			const FVector Head=Tail+FVector(7+16*Load,0,0)-Offset*4;
			Stroke(Blade.TransformPosition(Tail),Blade.TransformPosition(Head),Gold,1.8f);
		}
		Ring(Hero->GetActorLocation()-FVector(0,0,85),88-43*Load,Gold,1+Load);
	}
	if (Combat->IsPowerStrike() && T>=Combat->ImpactPhase())
	{
		const float Fade=1-FMath::SmoothStep(Combat->ImpactPhase(),Combat->ImpactPhase()+.4f,T);
		const FVector Base=Hero->GetActorLocation()-FVector(0,0,86);
		if (Combat->GetAction()==EYJAction::Plunge)
		{
			Ring(Base+Hero->GetActorForwardVector()*95,112*(1-Fade*Fade),FLinearColor(.35f,.9f,1,Fade),4*Fade);
		}
		else
		{
			for (int I=0;I<6;++I)
			{
				const FVector Offset=Hero->GetActorRightVector()*FMath::Cos(I*UE_PI/3)*33+
					FVector(0,0,15+FMath::Sin(I*UE_PI/3)*33);
				const FVector A=Hero->GetActorLocation()+Offset;
				Stroke(A+Hero->GetActorForwardVector()*(155-210*Fade),A+Hero->GetActorForwardVector()*174,
					FLinearColor(1,.83f,.25f,.68f*Fade),2.6f*Fade);
			}
		}
	}
	if (Combat->SparkTime > 0)
	{
		const float Fade = Combat->SparkTime/.36f;
		const float Age = 1-Fade;
		const bool Strong = Combat->HeavyContact;
		const FVector Center = Combat->Contact;
		if (Strong)
		{
			Ring(Center-FVector(0,0,96),150*(1-Fade*Fade),FLinearColor(1,.55f,.1f,Fade),4*Fade);
			Ring(Center-FVector(0,0,92),122*(1-Fade*Fade),FLinearColor(1,.9f,.56f,Fade*.6f),2*Fade);
		}
		FRandomStream Random(97);
		for (int I=0; I<(Strong ? 32 : 17); ++I)
		{
			FVector Ray = Random.VRand();
			Ray.Z += .32;
			Ray *= Random.FRandRange(45,Strong ? 165 : 100);
			const FVector Head = Center+Ray*(.12f+Age)-FVector(0,0,64*Age*Age);
			const FVector Tail = Head-Ray*(.18f*Fade);
			Stroke(Tail,Head,FLinearColor(1,.27f,.025f,.38f*Fade),6*Fade);
			Stroke(Tail,Head,FLinearColor(1,.85f,.36f,Fade),2*Fade);
		}
	}
	if (Combat->PerfectTime > 0)
	{
		const float Fade = Combat->PerfectTime/.72f;
		const FLinearColor Jade(.32f,1,.85f,Fade);
		Ring(Hero->GetActorLocation()-FVector(0,0,83),45+100*(1-Fade),Jade,4*Fade);
		const float X = Canvas->SizeX*.5f, Y = Canvas->SizeY*.71f;
		DrawRect(FLinearColor(.01f,.04f,.05f,.87f*Fade),X-160*Scale,Y,320*Scale,42*Scale);
		Inscription(TEXT("完美闪避    体力 +15"),X-104*Scale,Y+7*Scale,Jade,15*Scale);
	}
}
