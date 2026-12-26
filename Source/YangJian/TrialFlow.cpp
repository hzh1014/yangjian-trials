#include "TrialFlow.h"
#include "YangJian.h"
#include "RiverAudio.h"
#include "YangJianCombat.h"
#include "DuelGuard.h"
#include "TrainingPost.h"
#include "Components/InputComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	constexpr int Limits[] = {30,60,90};
}

UTrialFlow::UTrialFlow()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UTrialFlow::BindMenu(UInputComponent* Input)
{
	for (FKey Key : {EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::Enter,EKeys::Escape,EKeys::B,EKeys::T})
	{
		Input->BindKey(Key,IE_Released,this,&UTrialFlow::HandleKey).bExecuteWhenPaused = true;
	}
}

void UTrialFlow::BeginPlay()
{
	Super::BeginPlay();
	Combat = GetOwner()->FindComponentByClass<UYangJianCombat>();
	Slot = TEXT("Guanjiangkou_01");
	int32 TestId = 0;
	if (FParse::Value(FCommandLine::Get(),TEXT("YJTestSlot="),TestId) && TestId>0)
		Slot = FString::Printf(TEXT("Test_Trial_%d"),TestId);
	if (UGameplayStatics::DoesSaveGameExist(Slot,0))
	{
		Record = Cast<UTrialRecord>(UGameplayStatics::LoadGameFromSlot(Slot,0));
		CanSave = Record && Record->Checkpoint>=0 && Record->Checkpoint<=3 &&
			Record->Limit>=0 && Record->Limit<=2 && Record->Quality>=0 && Record->Quality<=2;
		if (!CanSave)
		{
			Record = nullptr;
			SaveFailed = true;
			UE_LOG(LogYangJian,Warning,TEXT("Unreadable record preserved"));
		}
	}
	if (!Record) Record = NewObject<UTrialRecord>(this);
	UE_LOG(LogYangJian,Log,TEXT("Record checkpoint=%d clears=%d hints=%d"),Record->Checkpoint,Record->Clears,Record->Hints);
	if (FParse::Param(FCommandLine::Get(),TEXT("YJPractice")))
	{
		Page = ETrialPage::Playing;
		SetComponentTickEnabled(false);
		return;
	}
	Apply();
	// Let the spring arm and floor contacts settle before freezing the title scene.
	InitialPause = true;
	Selection = Record->Checkpoint ? 1 : 0;
}

void UTrialFlow::Apply()
{
	if (auto* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetOverallScalabilityLevel(Record->Quality);
		Settings->SetFrameRateLimit(Limits[Record->Limit]);
		Settings->ApplyNonResolutionSettings();
	}
	UE_LOG(LogYangJian,Log,TEXT("Options quality=%d fps=%d hints=%d"),Record->Quality,Limits[Record->Limit],Record->Hints);
}

void UTrialFlow::Save()
{
	SaveFailed = !CanSave || !UGameplayStatics::SaveGameToSlot(Record,Slot,0);
	if (SaveFailed) { UE_LOG(LogYangJian,Warning,TEXT("Trial save failed")); }
	else { UE_LOG(LogYangJian,Log,TEXT("Saved checkpoint=%d clears=%d"),Record->Checkpoint,Record->Clears); }
}

const TCHAR* UTrialFlow::StageName() const
{
	static const TCHAR* Names[] = {TEXT("自由演武"),TEXT("初识刀法"),TEXT("天兵拦路"),TEXT("镇关枪将"),TEXT("灌江水魈"),TEXT("引魂渡")};
	return Names[Stage];
}

TArray<FString> UTrialFlow::Options() const
{
	switch (Page)
	{
	case ETrialPage::Title:
		return {TEXT("开始试炼"),Record->Checkpoint ? FString::Printf(TEXT("继续试炼    第 %d 关"),Record->Checkpoint) : FString(TEXT("继续试炼    暂无进度")),
			TEXT("自由演武"),TEXT("游戏设置"),TEXT("B    别传 · 灌江水魈"),TEXT("T    寻迹 · 引魂渡"),TEXT("退出游戏")};
	case ETrialPage::Pause: return {TEXT("继续游戏"),TEXT("重新挑战"),TEXT("游戏设置"),TEXT("返回主菜单")};
	case ETrialPage::Settings:
		return {FString::Printf(TEXT("画面质量       %s"),Record->Quality==2 ? TEXT("高") : Record->Quality ? TEXT("中") : TEXT("低")),
			FString::Printf(TEXT("帧率上限       %d"),Limits[Record->Limit]),
			FString::Printf(TEXT("教学提示       %s"),Record->Hints ? TEXT("开启") : TEXT("关闭")),TEXT("保存并返回")};
	case ETrialPage::Failed: return {TEXT("重新挑战"),TEXT("返回主菜单")};
	case ETrialPage::Passed: return {TEXT("进入下一关"),TEXT("返回主菜单")};
	case ETrialPage::Complete: return {TEXT("返回主菜单"),TEXT("再战一轮")};
	default: return {};
	}
}

void UTrialFlow::Show(ETrialPage Next)
{
	InitialPause = false;
	if (Next!=ETrialPage::Playing && Combat)
	{
		Combat->LowerGuard();
		Combat->ReleaseHeavy();
	}
	Page = Next;
	// Menus are input driven. Only live trials need a clock and a victory check.
	SetComponentTickEnabled(Page==ETrialPage::Playing && Stage>0);
	Selection = Page==ETrialPage::Title && Record->Checkpoint ? 1 : 0;
	UGameplayStatics::SetGamePaused(this,Page!=ETrialPage::Playing);
	UE_LOG(LogYangJian,Log,TEXT("Trial page=%d paused=%d"),int32(Page),UGameplayStatics::IsGamePaused(this));
}

void UTrialFlow::StartStage(int32 Index)
{
	Stage = Index;
	EndDelay = 0;
	if (Index!=4) Journey=Index==5;
	Lantern=Journey && Index==4;
	LanternFlash=0;
	const EYJArena Place=Index==5 ? EYJArena::Ferry : Index==4 ? EYJArena::River : EYJArena::Court;
	const bool HasDuel=Index>=2 && Index<=4;
	Combat->ResetArena(HasDuel,Index==3 || Index==4,Place);
	if ((HasDuel && !Combat->Enemy) || (Index==5 && !Combat->Ferry))
	{
		Show(ETrialPage::Failed);
		return;
	}
	Show(ETrialPage::Playing);
	UE_LOG(LogYangJian,Log,TEXT("Trial start stage=%d retries=%d"),Stage,Retries);
	if (Lantern) UE_LOG(LogYangJian,Log,TEXT("Lantern ready"));
}

void UTrialFlow::CrossRiver()
{
	if (Page==ETrialPage::Playing && Stage==5 && Journey) StartStage(4);
}

bool UTrialFlow::SpendLantern()
{
	if (!Lantern || Stage!=4 || Page!=ETrialPage::Playing) return false;
	Lantern=false;
	LanternFlash=2.f;
	RiverAudio::Play(GetOwner()->GetRootComponent(),RiverAudio::ECue::Return);
	return true;
}

void UTrialFlow::Restart()
{
	if (Page==ETrialPage::Playing && EndDelay>0) return;
	if (Stage)
	{
		++Retries;
		StartStage(Stage);
	}
	else
	{
		Combat->ResetArena(Combat->Enemy!=nullptr,Combat->Enemy && Combat->Enemy->Elite);
		Show(ETrialPage::Playing);
	}
}

void UTrialFlow::HandleKey(FKey Key)
{
	if (!Record || LastKey==GFrameCounter) return;
	LastKey = GFrameCounter;
	if (Key==EKeys::B || Key==EKeys::T)
	{
		if (Page==ETrialPage::Title)
		{
			Retries=0;
			Elapsed=0;
			Journey=Key==EKeys::T;
			StartStage(Journey ? 5 : 4);
		}
		return;
	}
	if (Page==ETrialPage::Playing)
	{
		if (Key==EKeys::Escape && EndDelay==0) Show(ETrialPage::Pause);
		return;
	}
	if (Key==EKeys::Up || Key==EKeys::Down)
	{
		const int Count=Options().Num();
		do { Selection=(Selection+Count+(Key==EKeys::Down?1:-1))%Count; }
		while (Page==ETrialPage::Title && Selection==1 && !Record->Checkpoint);
		return;
	}
	if (Page==ETrialPage::Settings)
	{
		if (Key==EKeys::Escape || (Key==EKeys::Enter && Selection==3))
		{
			Apply();
			Save();
			Show(Previous);
		}
		else
		{
			const int Step=Key==EKeys::Left ? 2 : 1;
			if (Selection==0) Record->Quality=(Record->Quality+Step)%3;
			if (Selection==1) Record->Limit=(Record->Limit+Step)%3;
			if (Selection==2) Record->Hints=!Record->Hints;
		}
		return;
	}
	if (Key==EKeys::Escape && Page==ETrialPage::Pause) { Show(ETrialPage::Playing); return; }
	if (Key!=EKeys::Enter) return;
	if ((Page==ETrialPage::Title && Selection==3) || (Page==ETrialPage::Pause && Selection==2))
	{
		Previous=Page;
		Show(ETrialPage::Settings);
		return;
	}
	if (Page==ETrialPage::Title)
	{
		if (Selection==6)
		{
			UKismetSystemLibrary::QuitGame(this,UGameplayStatics::GetPlayerController(this,0),EQuitPreference::Quit,false);
			return;
		}
		Retries=0;
		Elapsed=0;
		Journey=Selection==5;
		StartStage(Selection>=4 ? Selection : Selection==0 ? 1 : Selection==1 ? Record->Checkpoint : 0);
		return;
	}
	if (Page==ETrialPage::Pause && Selection==0) { Show(ETrialPage::Playing); return; }
	if ((Page==ETrialPage::Failed && Selection==0) || (Page==ETrialPage::Pause && Selection==1)) { Restart(); return; }
	if (Page==ETrialPage::Passed && Selection==0) { StartStage(Stage+1); return; }
	if (Page==ETrialPage::Complete && Selection==1)
	{
		Retries=0;
		Elapsed=0;
		StartStage(Journey ? 5 : Stage==4 ? 4 : 1);
		return;
	}
	const bool ReturningFromRiver=Stage==4 || Stage==5;
	Journey=Lantern=false;
	LanternFlash=0;
	Stage=0;
	Combat->ResetArena(false);
	if (ReturningFromRiver)
	{
		// Refresh the camera cache at the court before freezing the title background.
		Page=ETrialPage::Title;
		InitialPause=true;
		Selection=Record->Checkpoint ? 1 : 0;
		SetComponentTickEnabled(true);
		UGameplayStatics::SetGamePaused(this,false);
		return;
	}
	Show(ETrialPage::Title);
}

void UTrialFlow::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Delta,Type,Tick);
	if (InitialPause) { Show(ETrialPage::Title); return; }
	if (Page!=ETrialPage::Playing || !Stage) return;
	Elapsed+=Delta;
	LanternFlash=FMath::Max(0.f,LanternFlash-Delta);
	if (Stage==5) return;
	const bool Lost=Combat->Health<=0;
	const bool Won=Stage==1 ? Combat->Target && !Combat->Target->Health : Combat->Enemy && !Combat->Enemy->Health;
	if (!Lost && !Won) return;
	EndDelay+=Delta;
	if (EndDelay<(Stage==4 && Won ? 1.65f : .65f)) return;
	if (Lost) { Show(ETrialPage::Failed); return; }
	if (Stage==4)
	{
		UE_LOG(LogYangJian,Log,TEXT("River trial cleared"));
		if (Journey) UE_LOG(LogYangJian,Log,TEXT("Ferry story complete"));
		Show(ETrialPage::Complete);
		return;
	}
	Record->Checkpoint=Stage<3 ? Stage+1 : 0;
	if (Stage==3) ++Record->Clears;
	Save();
	UE_LOG(LogYangJian,Log,TEXT("Trial cleared stage=%d"),Stage);
	Show(Stage==3 ? ETrialPage::Complete : ETrialPage::Passed);
}
