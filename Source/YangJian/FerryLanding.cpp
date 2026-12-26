#include "FerryLanding.h"
#include "YangJian.h"
#include "RiverAudio.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AFerryLanding::AFerryLanding()
{
	PrimaryActorTick.bCanEverTick=true;
	Deck=CreateDefaultSubobject<UBoxComponent>(TEXT("FerryDeck"));
	SetRootComponent(Deck);
	Deck->SetBoxExtent({3000,1450,25});
	Deck->SetCollisionProfileName(TEXT("BlockAll"));
	for (int I=0; I<4; ++I)
	{
		const bool End=I%2==0;
		const double Side=I<2 ? 1 : -1;
		auto* Edge=CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("PierRail%d"),I));
		Edge->SetupAttachment(Deck);
		Edge->SetBoxExtent(End ? FVector(16,1470,290) : FVector(3020,16,290));
		Edge->SetRelativeLocation(End ? FVector(Side*2980,0,265) : FVector(0,Side*1430,265));
		Edge->SetCollisionProfileName(TEXT("BlockAll"));
		Edge->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Wood(TEXT("/Game/YangJian/River/M_River_Pier"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stone(TEXT("/Game/YangJian/River/M_River_Masonry"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Sky(TEXT("/Game/YangJian/River/M_River_NightSky"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lake(TEXT("/Game/YangJian/River/M_River_Water"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Trace(TEXT("/Game/YangJian/River/M_River_Lotus"));
	Timber=Wood.Object;
	Masonry=Stone.Object;
	Horizon=Sky.Object;
	Water=Lake.Object;
	Lotus=Trace.Object;
}

void AFerryLanding::BeginPlay()
{
	Super::BeginPlay();
	BuildDock();
	BuildSites();
	RiverAudio::Play(Deck,RiverAudio::ECue::Oar);
	UpdateLights();
	Say(TEXT("渡船空载而归，船头却多了两只湿透的灯笼。"));
	UE_LOG(LogYangJian,Log,TEXT("Ferry landing ready"));
}

FVector AFerryLanding::Site(int32 Index) const
{
	static const FVector Sites[]={{-900,-900,25},{950,900,25},{2500,0,25}};
	return GetActorLocation()+Sites[Index];
}

int32 AFerryLanding::NextSite(FVector From) const
{
	if (Count()==2) return 2;
	if (IsLit(0)) return 1;
	if (IsLit(1)) return 0;
	return FVector::DistSquared2D(From,Site(0))<=FVector::DistSquared2D(From,Site(1)) ? 0 : 1;
}

bool AFerryLanding::Near(FVector From,int32 Index) const
{
	return FVector::DistSquared2D(From,Site(Index))<=FMath::Square(235.);
}

void AFerryLanding::Say(const TCHAR* Text)
{
	Message=Text;
	MessageTime=4.2f;
}

void AFerryLanding::Guide(FVector From)
{
	Tracking=NextSite(From);
	UE_LOG(LogYangJian,Log,TEXT("Ferry hound target=%d"),Tracking);
}

void AFerryLanding::Reveal()
{
	if (Sight>SightDuration-.35f) return;
	RiverAudio::Play(Deck,RiverAudio::ECue::Sight);
	Sight=SightDuration;
	UpdateLights();
	UE_LOG(LogYangJian,Log,TEXT("Ferry sight"));
}

bool AFerryLanding::Tend(FVector From)
{
	if (Near(From,2))
	{
		if (Count()==2)
		{
			UE_LOG(LogYangJian,Log,TEXT("Ferry crossing"));
			return true;
		}
		Say(TEXT("水门上的字迹被抹去了。还缺引路的灯火。"));
		UE_LOG(LogYangJian,Log,TEXT("Ferry gate sealed"));
		return false;
	}
	for (int32 I=0; I<2; ++I)
	{
		if (!Near(From,I)) continue;
		if (IsLit(I)) { if (MessageTime<=0) Say(TEXT("灯火已稳。水面浮起一叶纸舟。")); return false; }
		if (Sight<=0)
		{
			Say(TEXT("灯芯浸透了江水。试着用天眼找出真火。"));
			UE_LOG(LogYangJian,Log,TEXT("Ferry denied sight"));
			return false;
		}
		Lights|=1<<I;
		RiverAudio::Play(Deck,RiverAudio::ECue::Kindle);
		Tracking=INDEX_NONE;
		Sight=0;
		UpdateLights();
		Say(I==0 ? TEXT("灯底压着半封家书。「爹，入冬前还回得来么？」") :
			TEXT("船工的刻痕止在昨夜。「潮下有人，莫收渡钱。」"));
		UE_LOG(LogYangJian,Log,TEXT("Ferry lit index=%d count=%d"),I,Count());
		return false;
	}
	Say(TEXT("靠近灯台或水门，再按 X。"));
	return false;
}

void AFerryLanding::UpdateLights()
{
	for (int I=0; I<3; ++I)
	{
		const bool Active=I==2 ? Count()==2 : IsLit(I);
		const bool Visible=Active || (I!=2 && Sight>0);
		Circles[I]->SetVisibility(Visible);
		Seals[I]->SetScalarParameterValue(TEXT("Lit"),Active ? 1.f : 0.f);
		Wicks[I]->SetVisibility(Active);
		Flames[I]->SetVisibility(Visible);
		Flames[I]->SetLightColor(Active ? FLinearColor(1,.23f,.029f) : FLinearColor(.01f,.47f,1));
	}
}

void AFerryLanding::Tick(float Delta)
{
	Super::Tick(Delta);
	Age+=Delta;
	OarDelay-=Delta;
	if (OarDelay<=0)
	{
		OarDelay=5.2f+1.4f*FMath::Sin(Age*1.37f);
		RiverAudio::Play(Deck,RiverAudio::ECue::Oar);
	}
	MessageTime=FMath::Max(0.f,MessageTime-Delta);
	if (Sight>0)
	{
		Sight=FMath::Max(0.f,Sight-Delta);
		if (Sight<=0)
		{
			UpdateLights();
			UE_LOG(LogYangJian,Log,TEXT("Ferry sight faded"));
		}
	}
	for (int I=0; I<Wicks.Num(); ++I)
	{
		const float Beat=1+.074f*FMath::Sin(6*Age+I)+.043f*FMath::Sin(11*Age+2*I);
		Flames[I]->SetIntensity((I==2 ? 1850 : 870)*Beat);
		Wicks[I]->SetRelativeScale3D(FVector(1,1,Beat));
	}
	for (int I=0; I<Vessels.Num(); ++I)
	{
		auto* Boat=Vessels[I].Get();
		FVector P=Boat->GetRelativeLocation();
		P.Z=-43+6*FMath::Sin(1.31f*Age+I*2);
		Boat->SetRelativeLocationAndRotation(P,FRotator(2*FMath::Sin(Age+I),I*37,4*FMath::Sin(Age*1.7f+I)));
	}
}
