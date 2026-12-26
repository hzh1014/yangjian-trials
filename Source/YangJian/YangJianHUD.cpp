#include "YangJianHUD.h"
#include "TrialFlow.h"
#include "YangJianCharacter.h"
#include "YangJianCombat.h"
#include "FerryLanding.h"
#include "TrainingPost.h"
#include "DuelGuard.h"
#include "SkyHound.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

void AYangJianHUD::DrawHUD()
{
	Super::DrawHUD();
	const auto* Hero = Cast<AYangJianCharacter>(GetOwningPawn());
	if (!Hero || !Canvas) return;
	const auto* Combat = Hero->Combat.Get();
	const float S = FMath::Min(Canvas->SizeX / 1600.f,Canvas->SizeY / 900.f);
	const float W = Canvas->SizeX / S, H = Canvas->SizeY / S;
	const FLinearColor Ink(.008f,.014f,.023f,.86f), Gold(1,.68f,.22f), Ivory(1,.94f,.79f);
	const FLinearColor Jade(.11f,.78f,.53f), Red(.95f,.08f,.055f);
	const auto* Trial=Hero->Trial.Get();
	if (!Trial || !Trial->Record) return;
	if (Trial->Page!=ETrialPage::Playing)
	{
		DrawTrial(Trial,S,W,H);
		return;
	}
	DrawCombatEffects(Hero,S);
	if (Combat->Ferry) { DrawFerry(Hero,S,W,H); return; }
	DrawTrial(Trial,S,W,H);
	auto Box = [&](float X,float Y,float Width,float Height,FLinearColor Tint)
	{
		DrawRect(Tint,X*S,Y*S,Width*S,Height*S);
	};
	auto Label = [&](FString Value,float X,float Y,FLinearColor Tint,float Scale=1.f)
	{
		Inscription(Value,X*S,Y*S,Tint,12.5f*Scale*S);
	};
	const bool Eye = Combat->EyeTime > 0;
	const bool Weak = Combat->WeakPoint();
	if (Eye || Combat->InsightFlash > .54f)
	{
		const float Glow = Eye ? 1.f : (Combat->InsightFlash-.54f)/.26f;
		Box(0,0,W,H,FLinearColor(.85f,.41f,.055f,.08f*Glow));
		for (int I=0; I<32; ++I)
		{
			const FLinearColor Edge(.98f,.48f,.045f,.24f*Glow*FMath::Square(1-I/32.f));
			Box(I*4,0,4,H,Edge);
			Box(W-4-I*4,0,4,H,Edge);
			Box(0,I*3,W,3,Edge);
			Box(0,H-3-I*3,W,3,Edge);
		}
	}
	if (Combat->Hurt > 0) Box(0,0,W,H,FLinearColor(1,0,0,.5f*Combat->Hurt));
	Box(38,38,338,91,Ink);
	Box(38,38,3,91,Gold);
	Label(TEXT("杨  戬      /      灌江口"),57,46,Gold);
	auto Meter = [&](const TCHAR* Name,float Y,float Value,FLinearColor Tint)
	{
		Label(Name,57,Y-5,Ivory);
		Box(98,Y,215,10,FLinearColor(.105f,.11f,.12f));
		Box(98,Y,2.15f*Value,10,Tint);
		Label(FString::FromInt(FMath::RoundToInt(Value)),326,Y-5,Ivory);
	};
	Meter(TEXT("生命"),80,Combat->Health,Red);
	Meter(TEXT("体力"),105,Combat->Stamina,Combat->Exhausted>0 ? Red : Jade);
	if (Combat->Charge()>0 || Combat->IsPowerStrike())
	{
		const bool Drawing=Combat->Charge()>0;
		const float Amount=Drawing ? Combat->Charge() : 1.f;
		const bool Plunge=Combat->GetAction()==EYJAction::Plunge;
		const FLinearColor Tint=Plunge ? Jade : Gold;
		const float Left=W*.5f-141, Top=H-146;
		Box(Left,Top,282,51,Ink);
		Box(Left,Top+48,282*Amount,3,Tint);
		const TCHAR* Name=Drawing ? TEXT("蓄力     /     松开重击    Ctrl 取消") :
			Plunge ? TEXT("坠    岳     /     空中下劈") : TEXT("破    阵     /     蓄力突刺");
		Label(Name,Left+(Drawing ? 16 : 43),Top+12,Tint,1.08f);
	}
	Box(38,H-76,429,38,Ink);
	Label(TEXT("左键 轻击   右键 重击   Ctrl 翻滚   Z 格挡   Esc 暂停"),55,H-68,Ivory);
	if (Combat->Blocking || Combat->DefenseFlash>0)
	{
		using Result = UYangJianCombat::EDefense;
		const TCHAR* Message = Combat->ParryTime>0 ? TEXT("架刀   /   弹反窗口") : TEXT("架刀   /   正面格挡");
		if (Combat->DefenseFlash>0)
		{
			switch (Combat->Defense)
			{
			case Result::Block: Message = TEXT("格挡成功"); break;
			case Result::Parry: Message = TEXT("精准弹反"); break;
			case Result::Eye: Message = TEXT("天眼弹反   /   破防"); break;
			case Result::Exhausted: Message = TEXT("体力耗尽   /   防御崩溃"); break;
			case Result::Execute: Message = TEXT("断岳   /   处决 135"); break;
			}
		}
		Box(38,230,255,38,Ink);
		Label(Message,56,237,Combat->DefenseFlash>0 && Combat->Defense==Result::Exhausted ? Red : Gold,1.1f);
	}
	if (Combat->Exhausted > 0) Label(TEXT("体力不足"),57,Combat->Enemy ? 199 : 139,Red,1.2f);
	Box(38,H-116,429,38,Ink);
	if (auto* Guard = Combat->Enemy.Get())
	{
		Label(Trial->Stage ? TEXT("Q   锁定 / 解锁      R   重试") : TEXT("F   返回木桩      Q   锁定 / 解锁      R   重试"),55,H-108,Gold);
		if (const auto* Dog = Combat->Hound.Get())
		{
			Box(38,H-156,429,38,Ink);
			Label(TEXT("C    哮天犬"),55,H-149,Gold);
			const FString Status = Dog->Denied > 0 ? TEXT("距离过远") : Dog->Leap > 0 ? TEXT("扑击") :
				Dog->Cooldown > 0 ? FString::Printf(TEXT("%.1f s"),Dog->Cooldown) : TEXT("就绪");
			Label(Status,310,H-149,Ivory);
			Box(38,H-121,429*(1-Dog->Cooldown/Dog->Recovery),3,Jade);
		}
		const float X = W*.5f;
		Box(38,129,338,60,Ink);
		Box(38,129,3,60,Gold);
		Meter(TEXT("神力"),132,FMath::FloorToFloat(Combat->Spirit),Combat->LowSpirit>0 ? Red : Gold);
		Box(98+2.15f*Combat->EyeCost,129,2,16,Ivory);
		Label(Combat->LowSpirit>0 ? TEXT("神力不足") : Eye ? TEXT("天眼已开") :
			TEXT("E    天眼    /    消耗 60 神力"),57,157,Gold);
		if (Eye) Box(38,185,338*Combat->EyeTime/Combat->EyeDuration,4,Gold);
		if (Combat->InsightFlash > 0)
		{
			Box(X-141,165,282,40,Ink);
			Label(FString::Printf(TEXT("识破    /    %d 伤害"),Combat->InsightDamage),X-118,171,Gold,1.2f);
		}
		if (Guard->Boss)
		{
			if (Trial->Journey)
			{
				Box(38,272,264,42,Ink);
				Box(38,272,3,42,Trial->Lantern ? Gold : Jade);
				Label(Trial->Lantern ? TEXT("引魂灯     /     濒死回生一次") :
					Trial->LanternFlash>0 ? TEXT("灯火回生     /     生命 50") : TEXT("引魂灯     /     已熄灭"),54,281,Trial->Lantern ? Gold : Ivory);
			}
			const float Ratio=float(Guard->Health)/Guard->MaxHealth;
			Box(X-340,26,680,78,Ink);
			Box(X-327,75,654,10,FLinearColor(.14f,.03f,.02f));
			Box(X-327,75,654*Ratio,10,Guard->Flash>0 ? Ivory : Guard->Enraged() ? Red : Jade);
			Box(X-327,91,6.54f*Guard->Guard,4,Gold);
			Box(X-1,72,2,16,Ivory);
			Label(TEXT("灌 江 水 魈"),X-310,38,Gold,1.35f);
			Label(!Guard->Health ? TEXT("潮息") : Guard->Rise>0 ? TEXT("破水而出") :
				Guard->Enraged() ? TEXT("贰   /   覆江") : TEXT("壹   /   伏流"),X-65,42,Ivory);
			Label(FString::Printf(TEXT("%d / 360"),Guard->Health),X+206,42,Ivory);
		}
		else
		{
		Box(X-224,38,448,70,Ink);
		FString Title = Guard->Elite ? (Guard->Enraged() ? TEXT("镇关枪将   /   二阶段") : TEXT("镇关枪将   /   一阶段")) : TEXT("守关天兵");
		if (Combat->Locked) Title += TEXT("    已锁定");
		Label(Title,X-205,47,Gold);
		Label(FString::Printf(TEXT("%d / %d"),Guard->Health,Guard->MaxHealth),X+115,47,Ivory);
		Box(X-205,78,410,8,FLinearColor(.12f,.05f,.04f));
		Box(X-205,78,410.f*Guard->Health/Guard->MaxHealth,8,Guard->Flash>0 ? Ivory : Red);
		if (Guard->Health)
		{
			Box(X-1,76,2,12,Ivory);
			Box(X-205,93,410,5,FLinearColor(.14f,.11f,.05f));
			Box(X-205,93,4.1f*Guard->Guard,5,Gold);
		}
		}
		if ((!Guard->Health || Combat->Health <= 0) && Trial->Stage) return;
		if (!Guard->Health || Combat->Health <= 0)
		{
			Box(X-205,H*.36f,410,98,Ink);
			Label(Guard->Health ? TEXT("战败") : TEXT("胜利"),X-70,H*.36f+8,Gold,2.f);
			Label(TEXT("R   重试          F   返回木桩"),X-121,H*.36f+62,Ivory,1.2f);
		}
		else if (Guard->Phase == EGuardPhase::Broken)
		{
			Box(X-142,109,284,40,Ink);
			const TCHAR* Prompt = Combat->Executing ? TEXT("断岳   /   处决中") :
				Combat->CanExecute() ? (Combat->Stamina>=30 ? TEXT("破防   /   X 处决   30 体力") : TEXT("破防   /   体力不足")) :
				TEXT("破防   /   追击");
			Label(Prompt,X-120,115,Jade,1.15f);
			Box(X-142,145,284*Guard->Remaining/2.1f,4,Jade);
		}
		else if (Guard->Phase == EGuardPhase::Pinned)
		{
			Box(X-142,109,284,40,Ink);
			Label(Weak ? TEXT("牵制    /    识破 x1.5") : TEXT("牵制    /    E 开眼"),X-120,115,Gold,1.15f);
			Box(X-142,145,284*Guard->Remaining/Guard->PinTime,4,Jade);
		}
		else if (Guard->Phase == EGuardPhase::Windup)
		{
			Box(X-120,109,240,40,Ink);
			const TCHAR* Warning = Guard->Boss ? (Guard->WaterAttack() ?
				(Guard->Tide==ADuelGuard::ETide::Spout ? TEXT("水柱   /   离圈") : TEXT("环浪   /   贴身")) :
				TEXT("裂爪   /   Z 架刀")) : !Guard->Elite ? TEXT("来袭  /  Z 架刀") :
				Guard->Move == ESpearMove::Charge ? TEXT("蓄力  /  Z 架刀") :
				Guard->Move == ESpearMove::Sweep ? TEXT("横扫  /  Z 架刀") : TEXT("突刺  /  Z 架刀");
			const bool Flooded=Guard->InFlood(Hero->GetActorLocation());
			const TCHAR* Alert=Guard->WaterAttack() && !Flooded ? TEXT("避开水域   /   安全") :
				Guard->Tide==ADuelGuard::ETide::Surge ? TEXT("环浪   /   靠近或远离") : Warning;
			const TCHAR* Signal=Weak && Guard->Vein() ? TEXT("水脉   /   双倍") : Weak ? TEXT("识破 x1.5   /   Z 弹反") :
				Guard->WaterAttack() ? Alert : Warning;
			Label(Signal,X-105,115,Weak ? Gold : Flooded ? FLinearColor(1,.49f,.22f) : Guard->WaterAttack() ? Jade : Gold,1.1f);
			Box(X-120,145,240*Guard->Remaining/Guard->WarningTime,4,Weak ? Gold : Red);
		}
		if (Weak)
		{
			const FVector P = Project(Guard->GetActorLocation()+FVector(0,0,43));
			if (P.Z > 0)
			{
				const float R = S*(33+3*FMath::Sin(Combat->EyeTime*11));
				auto Arc = [&](float U,float Sign)
				{
					return FVector2D(P.X+R*U,P.Y+Sign*R*.52f*(1-U*U));
				};
				for (int I=0; I<24; ++I)
				{
					for (float Sign : {-1.f,1.f})
					{
						const auto A = Arc(I/12.f-1,Sign), B = Arc((I+1)/12.f-1,Sign);
						DrawLine(A.X,A.Y,B.X,B.Y,Ink,6*S);
						DrawLine(A.X,A.Y,B.X,B.Y,Gold,3*S);
					}
				}
				DrawLine(P.X,P.Y-10*S,P.X,P.Y+10*S,Gold,7*S);
				DrawLine(P.X,P.Y-6*S,P.X,P.Y+6*S,Ivory,2*S);
			}
		}
		else if (Combat->Locked)
		{
			const FVector P = Project(Guard->GetActorLocation()+FVector(0,0,48));
			if (P.Z > 0) for (int I=0; I<4; ++I)
			{
				const float A = I*UE_HALF_PI;
				DrawLine(P.X+12*S*FMath::Cos(A),P.Y+12*S*FMath::Sin(A),
					P.X-12*S*FMath::Sin(A),P.Y+12*S*FMath::Cos(A),Gold,2*S);
			}
		}
		return;
	}
	Label(Trial->Stage ? TEXT("WASD   移动      空格   跳跃      R   重试") : TEXT("F   守关天兵      G   精英枪将"),55,H-108,Gold);
	if (Combat->Knockout > 0) Label(TEXT("恢复中"),W*.5f-80,H*.4f,Red,1.5f);

	const auto* Post = Combat->Target.Get();
	if (!Post || FVector::DistSquared(Hero->GetActorLocation(),Post->GetActorLocation()) > 1800*1800) return;
	const FVector Origin = Post->GetActorLocation();
	if (Post->Warning > 0 || Post->Burst > 0)
	{
		const FVector Ground = Origin-FVector(0,0,90);
		const float Time = 1-FMath::Clamp(Post->Warning/Post->CounterDelay,0.f,1.f);
		for (int I=0;I<64;++I)
		{
			auto Point = [&](int N)
			{
				const double A = N*UE_TWO_PI/64;
				return Project(Ground+FVector(FMath::Cos(A),FMath::Sin(A),0)*Post->CounterRange);
			};
			const FVector A = Point(I), B = Point(I+1);
			if (A.Z>0 && B.Z>0) DrawLine(A.X,A.Y,B.X,B.Y,I<Time*64 ? Red : Gold,4*S);
		}
	}
	const FVector Screen = Project(Origin+FVector(0,0,160));
	if (Screen.Z<=0) return;
	const float X = Screen.X/S, Y = Screen.Y/S;
	Box(X-115,Y-50,230,48,Ink);
	Label(Post->Health ? TEXT("训练木桩") : TEXT("复位中"),X-102,Y-46,Gold);
	Label(FString::Printf(TEXT("%d / 120"),Post->Health),X+29,Y-46,Ivory);
	Box(X-102,Y-18,204,7,FLinearColor(.15f,.08f,.07f));
	Box(X-102,Y-18,1.7f*Post->Health,7,Post->Flash>.35f ? Ivory : Red);
	if (Post->Warning>0)
	{
		Box(X-115,Y-90,230,36,Ink);
		Label(TEXT("反击  /  Z 架刀"),X-96,Y-86,Gold,1.2f);
		Box(X-115,Y-57,230*Post->Warning/Post->CounterDelay,4,Red);
	}
	if (Post->Flash>0)
	{
		Label(FString::Printf(TEXT("-%d"),Post->LastDamage),X+83,Y+100*Post->Flash,Gold,2.1f);
	}
}
