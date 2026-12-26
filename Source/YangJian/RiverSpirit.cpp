#include "RiverScene.h"
#include "DuelGuard.h"
#include "ModelForm.h"
#include "YangJianCombat.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "YangJian.h"

namespace YBeast
{
using namespace YJForm;
const C Scale(4,53,58,0), Foam(46,154,172,0), Pearl(174,223,203,0), Patina(7,88,88,0);
const C OldGold(161,79,19,0);
const C Ember(255,49,8,246), Dusk(11,13,28,0);

void ScalePlate(FForm& M,V Root,V Out,V Side,double W,double H,C Tint)
{
	const V L=Root-Side*W,R=Root+Side*W,Tip=Root-Z*H-Out*4,Top=Root+Out*7-Z*H*.34;
	M.Tri(L,Tip,Top,Tint);
	M.Tri(Top,Tip,R,Tint);
	M.Tri(L,Top,R,Tint);
	M.Rod(OldGold,L,Tip,1.2,.6,5);
	M.Rod(OldGold,R,Tip,1.2,.6,5);
}

void WaterBody(FForm& M)
{
	M.Loft(Scale,X,Y,{{-Z*107,60,65},{-Z*75,51,55},{-X*15-Z*35,31,41},
		{-X*15,34,48},{Z*53,51,70},{Z*82,41,54},{Z*100,19,31}},24);
	// A vortex narrows into the waist, with staggered rows of overlapping scales.
	for (int I=0;I<14;++I)
	{
		const V A=Ray(I,14);
		const V B=Ray(I+2,14);
		const V D=Ray(I+5,14);
		M.Loft(I%3==0 ? Patina:Blue,X,Y,{{A*68-Z*102,17,13},{B*43-Z*64,14,13},
			{D*31-Z*24,7,7},{D*21-Z*8,2,2}},7);
		if (I%2==0) M.Rod(I%4==0?Foam:Jade,A*78-Z*94,B*54-Z*58,3,1.4,6);
	}
	for (int Row=0;Row<4;++Row)
		for (int I=0;I<14;++I)
		{
			const V A=Ray(2*I+(Row%2),28),B=Ray(2*I+(Row%2)+7,28);
			const V Root((42+Row*3)*A.X-9+Row*2,(52+Row*5)*A.Y,Row*18-8);
			ScalePlate(M,Root,A,B,12+Row,29,(I+Row)%2?Scale:Blue);
		}
	for (double S : {-1.,1.})
	{
		for (int I=0;I<7;++I)
		{
			V P(-14, S*(29+I*6),109-I*11);
			M.Rod(I%2 ? Foam : Patina,P,P+V(-68,33*S,40),17,0,5);
			M.Rod(Gold,P+X*9,P+V(-58,34*S,40),2.4,0,5);
		}
		for (int J=0;J<4;++J)
			M.Rod(Gold,{44,10*S,4.+J*15},{16,52*S,21.+J*15},3,2);
		for (int I=0;I<10;++I)
		{
			const double U=I/9.;
			M.Oval(I%3 ? Ink : Gold,{42.-30.*U*U,S*(6+58*U),59+30*U*U},{6,6,6});
		}
	}
	M.Oval(Dusk,{47,0,38},{13,28,26});
	M.Oval(Gold,{54,0,38},{10,23,21});
	M.Oval(Ink,{59,0,38},{9,21,18});
	M.Oval(Jade,{64,0,38},{8,15,15});
	M.Oval(Blue,{72,0,38},{3,3,13});
}

void DragonHead(FForm& M)
{
	// Pivot at the nape; the jaw and whiskers lead the cast.
	M.Oval(Ink,{10,0,22},{43,39,42});
	M.Oval(Scale,{35,0,12},{33,33,20});
	M.Oval(Black,{50,0,-3},{24,29,10});
	M.Oval(Gold,{45,0,-11},{24,27,6});
	M.Oval(Blue,{60,0,15},{15,25,10});
	M.Rod(Gold,{61,0,28},{20,0,70},5,1);
	M.Oval(Fire,{48,0,37},{4,4,8});
	for (double S : {-1.,1.})
	{
		M.Rod(Gold,{8,24*S,45},{-21,51*S,89},11,7);
		M.Rod(Pearl,{-21,51*S,89},{-51,59*S,123},7,0);
		M.Rod(Gold,{-15,44*S,78},{1,68*S,105},6,0);
		M.Rod(Pearl,{-30,54*S,101},{-55,69*S,99},4,0);
		M.Rod(Gold,{47,3*S,38},{13,49*S,58},6,11);
		M.Rod(Gold,{13,49*S,58},{-29,53*S,70},11,1);
		M.Oval(Fire,{45,21*S,31},{8,10,5});
		M.Oval(Black,{70,13*S,19},{4,6,3});
		M.Rod(Pearl,{63,19*S,12},{69,19*S,-11},5,0);
		M.Rod(Pearl,{54,24*S,-13},{58,26*S,-1},3,0);
		for (int J=0;J<3;++J)
			M.Rod(OldGold,{34,29*S,10.+J*9},{-29,58*S,4.+J*14},6,0);
		M.Rod(Jade,{61,25*S,12},{39,76*S,-15},1.9,1.3);
		M.Rod(Jade,{39,76*S,-15},{-33,97*S,9},1.4,1.);
		M.Rod(Foam,{-33,97*S,9},{-67,94*S,28},1.,0.);
		M.Rod(Dusk,{46,14*S,-16},{11,29*S,-53},7,0);
	}
}

void Claw(FForm& M)
{
	M.Oval(Scale,V::ZeroVector,{37,35,38});
	M.Rod(Blue,{0,0,0},{30,0,-60},24,18);
	M.Rod(Gold,{26,0,-53},{32,0,-65},27,27);
	M.Rod(Scale,{30,0,-62},{77,0,-95},24,19);
	M.Rod(Dusk,{51,0,-74},{65,0,-86},27,24);
	M.Rod(OldGold,{61,0,-81},{64,0,-85},27,27);
	for (int I=0;I<4;++I)
	{
		M.Rod(OldGold,{-21,0,16.-10*I},{-47.,0,53.-14*I},13,1);
		M.Rod(Foam,{52.,0,-65.-3*I},{42.,0,-35.+5*I},5,0);
	}
	for (int J=-1;J<=1;++J)
	{
		const V Knee(100+4*(J==0),17*J,-104);
		M.Rod(Pearl,{72,12.*J,-92},Knee,7,4.8);
		M.Rod(Pearl,Knee,{112,16.*J,-128},4.8,0);
	}
}

// A closed cylinder for the spout, concentric curling sheets for the surge.
// Alpha comes from the shader crest, so the silhouette breaks up as the water falls.
void WaterSheets(FForm& M,bool Ring)
{
	const int Layers=Ring ? 4 : 3;
	for (int J=0;J<Layers;++J)
	{
		const double R=Ring ? River::SurgeInner+22+J*94 : 44+J*47;
		const double H=Ring ? 170+J*17 : 295-J*56;
		auto At=[&](int I,int L)
		{
			const V A=Ray(I,64), B=Ray(I+16,64);
			const double T=L/4.;
			const double Height=H*(1+.16*FMath::Sin(I*UE_DOUBLE_PI/8.+J*1.63));
			return A*(R+T*T*(Ring?39.:23.))+B*38*T+Z*(Height*T-5.);
		};
		for (int I=0;I<64;++I)
			for (int K=0;K<4;++K)
				M.Sheet(At(I,K),At(I+1,K),At(I+1,K+1),At(I,K+1),
					I/9.+J*2,(I+1)/9.+J*2,K/4.,(K+1)/4.);
	}
}

void Crest(FForm& M)
{
	for (int I=0;I<22;++I)
	{
		const V A=Ray(I,22), B=Ray(I+1,22);
		M.Rod(Ember,A*94,B*94,1.5,1.5,5);
		M.Rod(Gold,A*100,A*(I%2?113:125),4,0,5);
	}
}

void Wake(FForm& M)
{
	for (int I=0;I<48;++I)
	{
		const V A=Ray(I,48), B=Ray(I+1,48);
		const double R=78+4*FMath::Sin(I*UE_DOUBLE_PI/6.);
		M.Rod(I%3?Foam:Jade,A*R,B*R,1.6,.8,5);
		if (I%2==0)
			M.Rod(Foam,A*97,A*97+B*7,2,0,5);
	}
}
}

URiverSpirit::URiverSpirit()
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glyph(TEXT("/Game/YangJian/River/M_River_Seal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FoamMaterial(TEXT("/Game/YangJian/River/M_River_Spindrift"));
	Seal=Glyph.Object;
	Cascade=FoamMaterial.Object;
}

void URiverSpirit::Assemble(UMaterialInterface* Finish)
{
	using namespace YJForm;
	using namespace YBeast;
	Metal=UMaterialInstanceDynamic::Create(Finish,this);
	MarkInk=UMaterialInstanceDynamic::Create(Seal,this);
	Spray=UMaterialInstanceDynamic::Create(Cascade,this);
	FForm M;
	WaterBody(M);
	Body=M.Mount(this,Metal);
	Body->SetRelativeLocation(-Z*321);
	DragonHead(M);
	Head=M.Mount(Body,Metal);
	Head->SetRelativeLocation({15,0,85});
	Claw(M);
	LeftClaw=M.Mount(Body,Metal);
	Claw(M);
	RightClaw=M.Mount(Body,Metal);
	LeftClaw->SetRelativeLocation({0,-70,64});
	RightClaw->SetRelativeLocation({0,70,64});
	Crest(M);
	Rage=M.Mount(Body,Metal);
	Rage->SetRelativeLocation({-40,0,70});
	Rage->SetVisibility(false);
	Wake(M);
	Halo=M.Mount(this,Metal);
	Halo->SetRelativeLocation(-Z*95);

	M.Sheet({-1,-1,0},{1,-1,0},{1,1,0},{-1,1,0},0,1);
	Mark=M.Mount(this,MarkInk);
	WaterSheets(M,false);
	Mist=M.Mount(this,Spray);
	WaterSheets(M,true);
	Surge=M.Mount(this,Spray);
	for (auto* Part : {Mark.Get(),Mist.Get(),Surge.Get()})
	{
		Part->SetAbsolute(true,true,true);
		Part->SetVisibility(false);
		CastChecked<UPrimitiveComponent>(Part)->SetCastShadow(false);
	}
	ActiveWave=Mist;
	ActiveWave->SetWorldLocation(GetComponentLocation()-Z*96);
	Burst=River::BurstTime;
}

void URiverSpirit::Telegraph(ERiverStrike Move,const FVector& Point)
{
	Burst=0;
	ActiveWave->SetVisibility(false);
	if (Move==ERiverStrike::Claw) return;
	const double Radius=River::OuterRadius(Move);
	Mark->SetWorldLocation(Point);
	Mark->SetWorldScale3D({Radius,Radius,1});
	MarkInk->SetScalarParameterValue(TEXT("Inner"),Move==ERiverStrike::Surge ? River::SurgeInner/Radius : 0.);
	MarkInk->SetScalarParameterValue(TEXT("Beat"),0);
	ActiveWave=Move==ERiverStrike::Surge ? Surge : Mist;
	ActiveWave->SetWorldLocation(Point);
}

void URiverSpirit::Impact(ERiverStrike Move)
{
	Burst=River::BurstTime;
	Mark->SetVisibility(false);
	if (Move!=ERiverStrike::Claw) ActiveWave->SetVisibility(true);
}

void URiverSpirit::Present(const ADuelGuard& Guard,float Delta)
{
	const bool Alive=Guard.Health>0;
	const bool Winding=Guard.Phase==EGuardPhase::Windup;
	const bool Casting=Guard.WaterAttack();
	const bool Pinned=Guard.Phase==EGuardPhase::Broken || Guard.Phase==EGuardPhase::Pinned;
	Clock+=Delta;
	Burst=FMath::Max(0.f,Burst-Delta);
	const float T=1-Burst/River::BurstTime;
	const float Beat=Winding ? FMath::Clamp(1-Guard.Remaining/Guard.WarningTime,0.f,1.f) : 0.f;
	const float Fall=Alive ? 0 : FMath::SmoothStep(0.f,River::SinkTime,River::SinkTime-Guard.Remaining);
	const float Rise=FMath::SmoothStep(0.f,1.f,1-Guard.Rise/River::RiseTime);
	const float Sway=FMath::Sin(Clock*3);
	const float Cast=FMath::SmoothStep(0.f,.8f,Beat);
	const float Slash=Guard.Tide==ERiverStrike::Claw && Guard.Rise<=0 ?
		(1-FMath::SmoothStep(.07f,.72f,T)) : 0;
	const float Draw=Winding && !Casting ? Cast*(1-FMath::SmoothStep(.76f,1.f,Beat)) : 0;
	const float Strike=FMath::Max(Slash,Winding && !Casting ? FMath::SmoothStep(.74f,1.f,Beat) : 0.f);
	const bool Wrath=Guard.Enraged() && Alive;
	RageTime=FMath::FInterpConstantTo(RageTime,Wrath?1.f:0.f,Delta,2.7f);
	const float Recoil=Guard.Flash/.26f;
	Body->SetRelativeLocationAndRotation({29*Strike,0,4*Sway-321*(1-Rise+Fall)-(Pinned?34:0)+10*Cast},
		FRotator(Pinned?-19:Recoil*12+Draw*12-Strike*13,38*(Strike-Draw)+Fall*95,0));
	Head->SetRelativeRotation(FRotator(4*Sway+(Casting?18*Cast:-6*Strike),-22*(Strike-Draw),4*Sway));
	LeftClaw->SetRelativeRotation(FRotator(7*Sway+Cast*62-Strike*18,22+12*Draw,0));
	RightClaw->SetRelativeRotation(FRotator(-7*Sway+Draw*118+(Casting?Cast*103:0)+Strike*41,
		-18+54*Draw-47*Strike,Strike*42));
	Rage->SetVisibility(RageTime>0);
	Rage->SetRelativeScale3D(FVector(.6+.4*RageTime));
	Rage->SetRelativeRotation(FRotator(88,0,Clock*38));
	Halo->SetRelativeRotation(FRotator(0,Clock*62,0));
	Halo->SetRelativeScale3D(FVector(1+.07*Sway+Fall*2));
	Halo->SetVisibility(Fall<.88f);
	Metal->SetScalarParameterValue(TEXT("Radiance"),
		Guard.Vein() && Guard.Duel->EyeTime>0 ? 9.f : .86f+Beat*2+RageTime*.42f+Fall*5);
	Mark->SetVisibility(Casting);
	if (Casting) MarkInk->SetScalarParameterValue(TEXT("Beat"),Beat);
	const bool Erupt=Alive && Burst>0 && (Guard.Tide!=ERiverStrike::Claw || Guard.Rise>0);
	ActiveWave->SetVisibility(Erupt);
	if (Erupt)
	{
		Spray->SetScalarParameterValue(TEXT("Life"),T);
		ActiveWave->SetWorldScale3D({1,1,FMath::Max(.03f,FMath::Sin(UE_PI*FMath::Pow(T,.67f)))});
	}
}
