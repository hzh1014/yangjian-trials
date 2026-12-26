#include "YangJianHUD.h"
#include "FerryLanding.h"
#include "TrialFlow.h"
#include "YangJianCharacter.h"
#include "YangJianCombat.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void AYangJianHUD::DrawFerry(const AYangJianCharacter* Hero,float S,float W,float H)
{
	const auto* Dock=Hero->Combat->Ferry.Get();
	const FVector HeroPos=Hero->GetActorLocation();
	const int Next=Dock->NextSite(HeroPos);
	const int Target=Dock->Tracking==INDEX_NONE ? Next : Dock->Tracking;
	const int Total=Dock->Count();
	const bool Vision=Dock->Sight>0;
	const bool Hints=Hero->Trial->Record->Hints;
	const FLinearColor Ink(.003f,.011f,.021f,.84f),Cloud(.87f,.91f,.82f),Gold(1,.63f,.16f),Blue(.24f,.92f,1);
	auto Rect=[&](float X,float Y,float A,float B,FLinearColor Tint){DrawRect(Tint,X*S,Y*S,A*S,B*S);};
	auto Text=[&](FString Value,float X,float Y,float Size,FLinearColor Color){Inscription(Value,X*S,Y*S,Color,Size*S);};
	auto Line=[&](float X,float Y,float EndX,float EndY,FLinearColor Tint,float Width)
	{
		DrawLine(X*S,Y*S,EndX*S,EndY*S,Tint,Width*S);
	};
	if (Vision)
	{
		for (int I=0;I<23;++I)
		{
			const FLinearColor Edge(.013f,.62f,1,.23f*FMath::Square(1-I/23.f));
			Rect(5*I,0,5,H,Edge);
			Rect(W-5*(I+1),0,5,H,Edge);
		}
	}
	Rect(38,38,307,120,Ink);
	Rect(38,38,3,120,Gold);
	Text(TEXT("寻  迹     /     引 魂 渡"),59,49,18,Gold);
	Text(Total==2 ? TEXT("双灯已明，前往水门") : FString::Printf(TEXT("重燃引魂灯      %d / 2"),Total),59,91,16,Cloud);
	Rect(59,134,258,3,{.11f,.15f,.18f});
	Rect(59,134,129*Total,3,Gold);
	if (Hints)
	{
		Rect(W-400,38,362,114,Ink);
		Rect(W-41,38,3,114,Blue);
		Text(TEXT("C   哮天犬带路       Q   朝向目标"),W-380,53,14,Cloud);
		Text(Total<2 ? TEXT("E   开天眼              X   点灯") : TEXT("X   穿过水门，挑战灌江水魈"),W-380,89,14,Gold);
	}
	if (Vision)
	{
		Rect(42,161,303,31,Ink);
		Text(TEXT("天眼     /     辨真火"),60,165,12,Blue);
		Rect(42,193,303*Dock->Sight/AFerryLanding::SightDuration,3,Blue);
	}
	const bool Mark=Vision || Dock->Tracking!=INDEX_NONE || Total==2;
	if (Mark)
	{
		const FVector Way=Dock->Site(Target);
		const float Meters=FVector::Dist2D(Way,HeroPos)/100.;
		// Short-lived tracks stop before the player reaches the shrine.
		if (Dock->Tracking!=INDEX_NONE && Meters>2.35f)
		{
			const FVector Axis=(Way-HeroPos).GetSafeNormal2D();
			const FVector Wing(-Axis.Y,Axis.X,0);
			const int Count=FMath::Min(13,int((Meters*100-90)/100));
			const float Time=GetWorld()->GetTimeSeconds();
			for (int I=1;I<=Count;++I)
			{
				const float Pulse=.5f+.5f*FMath::Sin(3.8f*Time-I*.75f);
				const FVector Base=FVector(HeroPos.X,HeroPos.Y,Way.Z+4)+Axis*(I*100.)+Wing*(I%2==0 ? -13. : 13.);
				auto Dot=[&](FVector P,float R)
				{
					const FVector Screen=Project(P);
					if (Screen.Z<=0) return;
					const float X=Screen.X/S,Y=Screen.Y/S;
					const float Size=FMath::Clamp(1200.f/float(Screen.Z),.9f,2.5f)*R;
					Rect(X-Size,Y-Size,2*Size,2*Size,{.17f,.72f,1,.24f+.52f*Pulse});
				};
				Dot(Base,1.5f);
				for (int J=-1; J<=1; ++J) Dot(Base+Axis*(11-3*FMath::Abs(J))+Wing*(J*9),.74f);
			}
		}
		const FVector Pic=Project(Way+FVector(0,0,225));
		const FLinearColor Tint=Target==2 ? Gold : Blue;
		if (Pic.Z>0 && Pic.X/S>92 && Pic.X/S<W-92 && Meters>2.35f)
		{
			const float X=Pic.X/S,Y=FMath::Clamp(float(Pic.Y/S),233.f,H-195.f);
			for (float Side : {-1.f,1.f})
			{
				Line(X,Y-12,X+Side*10,Y,Tint,2);
				Line(X,Y+12,X+Side*10,Y,Tint,2);
			}
			Rect(X-67,Y-50,134,31,Ink);
			const TCHAR* Site=Target==2 ? TEXT("水门") : Target==0 ? TEXT("家书") : TEXT("船记");
			Text(FString::Printf(TEXT("%s   %.1f 米"),Site,Meters),X-56,Y-47,12,Tint);
		}
		else if (Meters>2.35f)
		{
			const bool Right=FMath::FindDeltaAngleDegrees(Hero->GetControlRotation().Yaw,(Way-HeroPos).Rotation().Yaw)>0;
			const float X=Right ? W-57 : 57;
			const float Sign=Right ? 1 : -1;
			Line(X,H*.49f,X-22*Sign,H*.49f-16,Tint,3);
			Line(X,H*.49f,X-22*Sign,H*.49f+16,Tint,3);
		}
	}
	const bool AtGate=Dock->Near(HeroPos,2);
	const bool AtLamp=Next!=2 && Dock->Near(HeroPos,Next);
	if (AtGate || AtLamp)
	{
		const TCHAR* Prompt=AtGate ? (Total==2 ? TEXT("X    入水门    /    获得一次回生") : TEXT("水门未开    /    还需引魂灯")) :
			Vision ? TEXT("X    点燃引魂灯") : TEXT("E    以天眼寻真火");
		Rect(W*.5f-175,H-222,350,54,Ink);
		Rect(W*.5f-175,H-169,350,2,Vision ? Blue : Gold);
		Text(Prompt,W*.5f-(AtGate ? 136 : 85),H-211,16,Cloud);
	}
	if (Dock->MessageTime>0)
	{
		const float Alpha=FMath::Clamp(Dock->MessageTime*3,0.f,1.f);
		Rect(W*.5f-354,H-126,708,63,{.003f,.01f,.016f,.77f*Alpha});
		Rect(W*.5f-354,H-126,2,63,{.86f,.51f,.16f,Alpha});
		Text(Dock->Message,W*.5f-318,H-111,16,{.92f,.88f,.70f,Alpha});
	}
	if (Hints) Text(TEXT("Shift   奔跑       R   重新寻灯       Esc   暂停"),42,H-45,12,Cloud);
}
