#include "RiverScene.h"
#include "ShrineArt.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "YangJian.h"

namespace YShrine
{
using namespace YJForm;
const C Basalt(17,32,42,0), DarkTile(6,18,25,0), OldBronze(127,70,18,0);
const C Copper(138,30,12,0), Lantern(255,92,14,255), Porcelain(117,186,184,0);

void ShrineLamp(FForm& M,V P,double S)
{
	M.Rod(OldBronze,P-Z*31*S,P-Z*25*S,14*S,21*S,8);
	M.Loft(Lantern,X,Y,{{P-Z*25*S,16*S,16*S},{P-Z*14*S,22*S,22*S},
		{P+Z*14*S,22*S,22*S},{P+Z*25*S,16*S,16*S}},8);
	for (int K=0;K<8;++K)
	{
		const V A=Ray(K,8)*22*S;
		M.Rod(Wine,P+A-Z*18*S,P+A+Z*18*S,1.1*S,1.1*S,5);
	}
	M.Rod(OldBronze,P+Z*25*S,P+Z*32*S,22*S,13*S,8);
	M.Rod(Red,P-Z*31*S,P-Z*54*S,4*S,1*S,6);
}

// Curved eaves are strips with lifted corners rather than scaled boxes.
void Canopy(FForm& M,V P,V Forward,V Right,double Width,double Depth)
{
	for (double S : {-1.,1.})
	{
		auto Roof=[&](double U,double T)
		{
			return P+Right*(U*Width*(.79+.21*T))+Forward*(Depth*T*S)+
				Z*(Depth*(.58*(1.-T)*(1.-T)+.28*FMath::Pow(FMath::Abs(U),5.)*(.4+.6*T)));
		};
		for (int I=-12;I<12;++I)
		{
			const double A=I/12., B=(I+1)/12.;
			for (int J=0;J<3;++J)
			{
				const double T=J/3., U=(J+1)/3.;
				V R0=Roof(A,T),R1=Roof(B,T),R2=Roof(B,U),R3=Roof(A,U);
				M.Quad(R0,R1,R2,R3,DarkTile);
				M.Quad(R3,R2,R1,R0,DarkTile);
				M.Rod(Basalt,R0,R3,3.2,3.5,6);
			}
			M.Rod(OldBronze,Roof(A,1),Roof(B,1),5,5,6);
		}
		M.Rod(OldBronze,Roof(-1,0),Roof(1,0),9,9,8);
		for (double Sign : {-1.,1.})
		{
			V Corner=Roof(Sign,1);
			M.Rod(Gold,Corner,Corner+Right*Sign*23+Z*34,7,1,6);
			M.Rod(OldBronze,Corner,Corner-Z*37,1.5,1.5,5);
			ShrineLamp(M,Corner-Z*70,.78);
		}
	}
}

void SkyGate(FForm& M,V Center,V A,V B)
{
	for (double Sign : {-1.,1.})
	{
		V P=Center+B*(Sign*212);
		M.Rod(Basalt,P-Z*60,P+Z*75,71,50,8);
		M.Rod(Copper,P+Z*75,P+Z*545,31,26,14);
		for (double H : {62.,86.,111.,405.,457.,502.})
			M.Rod(OldBronze,P+Z*H,P+Z*(H+12),39,39,14);
		M.Rod(Wine,P+Z*434,P+Z*517+B*Sign*86,11,16,6);
		M.Rod(Wine,P+Z*434,P+Z*517-B*Sign*86,11,16,6);
		M.Rod(Wine,P+Z*477-A*10,P+Z*477-A*10-B*Sign*178,15,15,8);
	}
	M.Rod(Wine,Center+Z*528-B*320,Center+Z*528+B*320,30,30,8);
	M.Rod(OldBronze,Center+Z*502-B*330,Center+Z*502+B*330,5,5);
	for (int J=-2;J<=2;++J)
	{
		V P=Center+B*(J*74)+Z*495;
		M.Rod(OldBronze,P,P-Z*54,2,2);
		ShrineLamp(M,P-Z*92,1.1);
	}
	Canopy(M,Center+Z*545,A,B,383,150);
}

void RiverLandscape(FForm& M,bool DistantOnly)
{
	FRandomStream Seed(1784);
	for (int I=0;I<48;++I)
	{
		const V A=Ray(I,48), B=Ray(I+12,48);
		const double H=Seed.FRandRange(105,660);
		V P=A*Seed.FRandRange(3650,5900);
		const V Drift=B*Seed.FRandRange(-145,145);
		const double Radius=Seed.FRandRange(153,526);
		M.Loft(Basalt,X,Y,{{P-Z*105,Radius,Radius},{P+Drift*.4+Z*H*.62,Radius*.77,Radius*.79},
			{P+Drift+Z*H*.92,Radius*.46,Radius*.54},{P+Drift+Z*H,Radius*.27,Radius*.34}},9);
		for (int J=0;J<4;++J)
		{
			V Foot=P+B*Seed.FRandRange(-Radius,Radius)-A*(Radius*.65);
			M.Rod(DarkTile,Foot-Z*100,Foot+Z*Seed.FRandRange(15,H*.89),Radius*.47,Radius*.18,7);
		}
		if (I%4==0)
		{
			V Crown=P+Drift+Z*H;
			for (int J=0;J<4;++J)
			{
				const double W=112-16*J;
				M.Rod(Wine,Crown,Crown+Z*120,W*.56,W*.53,8);
				M.Rod(Lantern,Crown+Z*63,Crown+Z*71,W*.57,W*.57,8);
				M.Rod(DarkTile,Crown+Z*93,Crown+Z*143,W,W*.3,8);
				M.Rod(OldBronze,Crown+Z*90,Crown+Z*96,W,W,8);
				Crown+=Z*117;
			}
			M.Rod(OldBronze,Crown,Crown+Z*95,8,0,8);
		}
	}
	if (DistantOnly) return;
	// The whole playable square and the full camera arm fit inside the clear water.
	// The nearest tall silhouette is over 900 cm from any legal player position.
	for (int I=0;I<8;++I)
	{
		const V A=Ray(I,8),B=Ray(I+2,8);
		const V P=A*(I%2 ? 2680 : 2240);
		if (I%2==0) SkyGate(M,P,A,B);
		else
		{
			M.Rod(Basalt,P-Z*84,P+Z*489,88,59,8);
			for (double H : {34.,78.,395.,465.}) M.Rod(OldBronze,P+Z*H,P+Z*(H+11),89,89,8);
			M.Rod(Jade,P+Z*406,P+Z*460,68,68,8);
			M.Rod(Ink,P+Z*479,P+Z*566,144,5,8);
			M.Oval(Lantern,P+Z*580,{14,14,23});
		}
		for (int J=0;J<13;++J)
		{
			const V P1=A*Seed.FRandRange(1630,2780)+B*Seed.FRandRange(-863,863);
			M.Rod(Wine,P1-Z*37,P1-Z*24,27,33,8);
			M.Rod(Lantern,P1-Z*24,P1-Z*8,16,22,8);
			M.Oval(Fire,P1-Z*4,{5,5,15});
		}
	}
}

void AltarRim(FForm& M)
{
	for (int I=0;I<4;++I)
	{
		const V A=Ray(I,4),B=Ray(I+1,4);
		for (int J=-8;J<=8;++J)
		{
			V P=A*1020+B*(120*J);
			M.Rod(Basalt,P-Z*78,P+Z*19,84,73,8);
			M.Rod(OldBronze,P+Z*19,P+Z*22,73,74,8);
			M.Rod(DarkTile,P+Z*22,P+Z*28,71,67,8);
			if (J%4==0)
			{
				M.Rod(OldBronze,P+Z*28,P+Z*39,36,27,8);
				M.Rod(Jade,P+Z*39,P+Z*43,27,22,8);
			}
		}
		for (int J=-2;J<=2;++J)
		{
			const V P=A*961+B*(J*360);
			M.Rod(OldBronze,P-B*116,P+B*116,2,2);
			M.Rod(OldBronze,P-Z*3+A*6,P+Z*10+A*6,18,11,8);
			M.Oval(Porcelain,P+Z*10+A*6,{7,7,7});
		}
	}
}

void DistantLight(AActor* Owner,USceneComponent* Parent,V Position,FLinearColor Color)
{
	auto* Light=NewObject<UPointLightComponent>(Owner);
	Light->SetupAttachment(Parent);
	Light->SetRelativeLocation(Position);
	Light->SetCastShadows(false);
	Light->SetAttenuationRadius(870);
	Light->SetLightColor(Color);
	Light->SetIntensity(1300);
	Light->RegisterComponent();
}
}

ARiverArena::ARiverArena()
{
	Floor=CreateDefaultSubobject<UBoxComponent>(TEXT("AltarFloor"));
	SetRootComponent(Floor);
	Floor->SetBoxExtent({1020,1020,25});
	Floor->SetCollisionProfileName(TEXT("BlockAll"));
	for (int I=0;I<4;++I)
	{
		auto* Wall=CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("AltarWall%d"),I));
		Wall->SetupAttachment(Floor);
		Wall->SetBoxExtent({16,1040,290});
		Wall->SetRelativeLocationAndRotation(YJForm::Ray(I,4)*1020+FVector(0,0,260),FRotator(0,I*90,0));
		Wall->SetCollisionProfileName(TEXT("BlockAll"));
		Wall->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stone(TEXT("/Game/YangJian/River/M_River_Masonry"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ground(TEXT("/Game/YangJian/River/M_River_Paving"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Sky(TEXT("/Game/YangJian/River/M_River_NightSky"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lake(TEXT("/Game/YangJian/River/M_River_Water"));
	Masonry=Stone.Object;
	Paving=Ground.Object;
	Horizon=Sky.Object;
	Water=Lake.Object;
}

void ARiverArena::BeginPlay()
{
	Super::BeginPlay();
	using namespace YJForm;
	using namespace YShrine;
	FForm M;
	M.Oval(Ink,V::ZeroVector,{12800,12800,10000});
	auto* Sky=M.Mount(Floor,Horizon);
	Sky->SetCastShadow(false);
	Sky->SetReceivesDecals(false);
	M.Quad({-8400,-8400,-32},{8400,-8400,-32},{8400,8400,-32},{-8400,8400,-32},Blue);
	M.Mount(Floor,Water)->SetCastShadow(false);
	M.Quad({-1022,-1022,25},{1022,-1022,25},{1022,1022,25},{-1022,1022,25},Blue);
	M.Mount(Floor,Paving)->SetCastShadow(false);
	AltarRim(M);
	RiverLandscape(M);
	M.Mount(Floor,Masonry)->SetRelativeLocation(Z*25);
	for (int I=0;I<4;++I)
		DistantLight(this,Floor,Ray(I,4)*2190+Z*365,{1.f,.28f,.065f});
	UE_LOG(LogYangJian,Log,TEXT("River arena ready at z=%.0f"),GetActorLocation().Z+25);
}
