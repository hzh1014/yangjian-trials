#include "FerryLanding.h"
#include "ShrineArt.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace YFerry
{
using namespace YJForm;
using namespace YShrine;
const C Cedar(58,22,9,0), Ash(20,14,12,0), Bronze(142,71,22,0);
const C Lacquer(93,9,4,0), Paper(236,132,53,163), Pine(6,29,23,0), PineLight(13,57,51,0);

// Squared beams with flat faces give the pier a different silhouette from the altar.
void Beam(FForm& M,C Paint,V P,V R)
{
	const V A=X*R.X,B=Y*R.Y,H=Z*R.Z;
	M.Quad(P-A-B+H,P+A-B+H,P+A+B+H,P-A+B+H,Paint);
	M.Quad(P-A+B-H,P+A+B-H,P+A-B-H,P-A-B-H,Paint);
	for (int I=0;I<2;++I)
	{
		const V D=I==0 ? A : B, E=I==0 ? B : -A;
		M.Quad(P+D-E-H,P+D+E-H,P+D+E+H,P+D-E+H,Paint);
		M.Quad(P-D+E-H,P-D-E-H,P-D-E+H,P-D+E+H,Paint);
	}
}

void Boat(FForm& M)
{
	// Rising gunwales, rope ties, a bent reed awning and a single bow light.
	auto Section=[](double U,double Side,double Height)
	{
		return V(U*250,Side*(1.04-U*U*.78)*(42+23*Height),-12+32*U*U*U*U+Height*52);
	};
	for (int I=0; I<16; ++I)
	{
		const double U=I/8.-1,T=U+.125;
		for (double S : {-1.,1.})
		{
			M.Quad(Section(U,S,0),Section(U,S,1),Section(T,S,1),Section(T,S,0),I%2 ? Cedar : Ash);
			M.Rod(Bronze,Section(U,S,1),Section(T,S,1),3,3,5);
		}
		M.Quad(Section(U,-1,1),Section(T,-1,1),Section(T,1,1),Section(U,1,1),Ash);
	}
	for (int I=0;I<12;++I)
	{
		auto Arch=[](int J,double D){return V(D,59*FMath::Cos(J*UE_DOUBLE_PI/12),47+79*FMath::Sin(J*UE_DOUBLE_PI/12));};
		M.Quad(Arch(I,-132),Arch(I+1,-132),Arch(I+1,51),Arch(I,51),I%2 ? Bronze : Cedar);
		for (double D : {-132.,-87.,-21.,51.})
			M.Rod(Ash,Arch(I,D),Arch(I+1,D),2.5,2.5,5);
	}
	M.Rod(Cedar,X*172+Z*41,X*172+Z*185,4,3);
	M.Rod(Cedar,X*153+Z*177,X*226+Z*177,3,3);
	ShrineLamp(M,X*211+Z*143,.81);
	M.Rod(Cedar,{-235,88,9},{155,23,78},4,2);
}

void PineTree(FForm& M,V P,double S,FRandomStream& Seed)
{
	V Stem=P;
	for (int I=0;I<7;++I)
	{
		const V Next=Stem+V(Seed.FRandRange(-37,37),Seed.FRandRange(-18,18),99)*S;
		M.Rod(Ash,Stem,Next,(39-4*I)*S,(34-4*I)*S,7);
		if (I>1)
		{
			for (int J=0;J<3;++J)
			{
				const V B=Ray(I*2+J*4,12), D=Next+B*(390-41*I)*S+Z*31*S;
				M.Rod(Ash,Stem,D,13*S,4*S,6);
				const double R=S*(189-14*I);
				for (int K=0;K<3;++K)
				{
					const V Cluster=D+Ray(I+K*3,9)*R*.59+Z*(K*21*S);
					M.Loft(K==2 ? PineLight : Pine,X,Y,{{Cluster,R,R*.76},{Cluster+Z*31*S,R*.69,R*.53},{Cluster+Z*58*S,0,0}},7);
				}
			}
		}
		Stem=Next;
	}
}

void Lodge(FForm& M,V P,double Sign)
{
	const V Front=-Y*Sign,Right=X*Sign;
	Beam(M,Ash,P-Z*18,{436,300,30});
	for (int I=-3; I<=3; ++I)
	{
		const V A=P+Right*(112*I);
		Beam(M,Lacquer,A+Z*188,{11,12,188});
		Beam(M,Cedar,A+Front*217+Z*188,{10,9,188});
		if (I==3) continue;
		Beam(M,Paper,A+Right*56+Z*186,{54,4,128});
		for (int K=1;K<=4;++K)
			Beam(M,Ash,A+Front*8+Right*(22*K)+Z*184,{2,3,129});
		for (int K=1;K<=4;++K)
			Beam(M,Ash,A+Front*9+Right*56+Z*(48+49*K),{56,3,3});
		if (I%2==0) ShrineLamp(M,A+Front*236+Right*52+Z*287,1.3);
	}
	Canopy(M,P+Z*370,Front,Right,506,324);
}

void Rail(FForm& M,V Start,V Axis,int N,double Span)
{
	for (int J=0; J<=N; ++J)
	{
		const V P=Start+Axis*(J*Span);
		M.Rod(Cedar,P-Z*150,P+Z*76,13,12,8);
		M.Rod(Bronze,P+Z*68,P+Z*79,14,16,8);
		M.Rod(Ash,P+Z*80,P+Z*87,20,11,8);
		if (J%3==0)
		{
			M.Rod(Paper,P+Z*89,P+Z*125,12,10,6);
			M.Rod(Ash,P+Z*125,P+Z*139,21,2,6);
		}
		if (J<N)
		{
			for (double H : {30.,65.}) M.Rod(Ash,P+Z*H,P+Axis*Span+Z*H,5,5,6);
			M.Rod(Cedar,P,P+Axis*Span,11,11,6);
		}
	}
}

void Mooring(FForm& M,V P,double S)
{
	const V Back=Y*S;
	M.Rod(Cedar,P,P+Z*103,22,18,9);
	M.Rod(Bronze,P+Z*89,P+Z*101,20,22,9);
	for (int K=0;K<5;++K)
		M.Rod(Bronze,P+Z*(46+6*K),P+Z*(51+6*K),25,25,12);
	// Tightly laid hemp on the wharf, loosening toward the bow.
	const V Reel=P+X*85-Back*24+Z*3;
	V Prev=P+Z*57;
	for (int K=0;K<83;++K)
	{
		const V A=Reel+Ray(K,19)*(38-.31*K);
		M.Rod(Bronze,Prev,A,2.64,2.64,5);
		Prev=A;
	}
	const V B=P-X*117-Back*5;
	M.Loft(Ash,X,Y,{{B,26,26},{B+Z*43,33,33},{B+Z*84,27,27}},10);
	for (int K=0;K<3;++K)
	{
		const double H=10+K*31;
		M.Rod(Bronze,B+Z*H,B+Z*(H+5),K==1 ? 35 : 31,K==1 ? 35 : 31,10);
	}
	M.Rod(Cedar,B+Z*83,B+Z*89,28,28,10);
	for (int I=-2;I<=2;++I)
		Beam(M,Cedar,B+X*(I*8)+Z*93,{3,22,4});
}

void GuidePost(FForm& M,V P,double S)
{
	V Inland=-Y*S;
	M.Rod(Slate,P,P+Z*46,34,22,8);
	M.Rod(Lacquer,P+Z*46,P+Z*392,13,9,8);
	M.Rod(Bronze,P+Z*378,P+Z*419,23,0,8);
	M.Rod(Ash,P+Z*361-Inland*28,P+Z*361+Inland*116,7,5);
	M.Rod(Cedar,P+Z*288,P+Z*361+Inland*74,5,4);
	ShrineLamp(M,P+Z*300+Inland*93,1.52);
	for (int K=0;K<3;++K)
	{
		const V A=P+Z*(227+K*13);
		M.Rod(Bronze,A,A+Z*6,17,17,8);
	}
}

void Beacon(FForm& M,V P)
{
	M.Rod(Slate,P,P+Z*21,67,59,8);
	M.Rod(Bronze,P+Z*21,P+Z*31,57,53,8);
	M.Rod(Ash,P+Z*31,P+Z*106,41,23,8);
	M.Rod(Bronze,P+Z*106,P+Z*122,26,49,12);
	M.Rod(Ink,P+Z*122,P+Z*129,43,49,12);
	for (int J=0;J<8;++J)
	{
		const V A=Ray(J,8),B=Ray(J+2,8);
		const V Tip=P+A*47+Z*143;
		M.Tri(P+Z*121+A*18,Tip+B*14,Tip+Z*16,Gold);
		M.Tri(P+Z*121+A*18,Tip+Z*16,Tip-B*14,Bronze);
		M.Rod(Gold,P+Z*36+A*40,P+Z*103+A*25,2,2,5);
	}
}
}

void AFerryLanding::BuildDock()
{
	using namespace YFerry;
	FForm M;
	M.Oval(Ink,V::ZeroVector,{15700,15700,11200});
	auto* Sky=M.Mount(Deck,Horizon);
	Sky->SetCastShadow(false);
	Sky->SetReceivesDecals(false);
	M.Quad({-10600,-10600,-45},{10600,-10600,-45},{10600,10600,-45},{-10600,10600,-45},Blue);
	M.Mount(Deck,Water)->SetCastShadow(false);
	M.Quad({-3000,-1450,25},{3000,-1450,25},{3000,1450,25},{-3000,1450,25},Blue);
	M.Mount(Deck,Timber)->SetCastShadow(false);
	RiverLandscape(M,true);
	M.Mount(Deck,Masonry)->SetRelativeScale3D({1.62,1.17,1.17});
	FRandomStream Seed(31567);
	for (double S : {-1.,1.})
	{
		Rail(M,{-2940,1420*S,25},X,28,210);
		for (double U : {-2400.,-1440.,-510.,510.,1440.,2400.})
		{
			// Landing equipment rests beyond the edge of the walkable strip.
			Beam(M,Ash,{U,1517*S,9},{172,94,16});
			Mooring(M,{U,1503*S,25},S);
		}
		for (double U : {-2000.,-30.,2070.})
			GuidePost(M,{U,S*1480,25},S);
		Rail(M,{2970*S,-1420,25},Y,14,2840./14.);
		for (double U : {-1920.,0.,1920.})
		{
			const V P(U,S*2500,-30);
			Lodge(M,P,S);
			PineTree(M,P+X*596,.91,Seed);
			for (int I=0;I<6;++I)
			{
				const V Foot=P+X*Seed.FRandRange(-900,900)+Y*S*Seed.FRandRange(430,700)-Z*42;
				M.Oval(Blue,Foot,{231,287,Seed.FRandRange(104,334)});
			}
		}
		for (double U : {-1680.,0.,1680.})
			DistantLight(this,Deck,{U,1367*S,180},{1,.27f,.063f});
	}
	for (int J=0;J<46;++J)
	{
		const double S=J%2==0 ? 1. : -1.;
		V P(Seed.FRandRange(-3150,3150),S*Seed.FRandRange(1510,2030),-52);
		for (int K=0;K<13;++K)
		{
			const V A=P+Ray(K,13)*Seed.FRandRange(8,84),B=A+Z*Seed.FRandRange(85,218)+X*Seed.FRandRange(9,34);
			M.Tri(A-Y*4,A+Y*4,B,K%2==0 ? PineLight : Bronze);
			if (K%4==0) M.Rod(Bronze,B-Z*23,B,2,3,4);
		}
	}
	// Leaves drift into narrow streaks in the lee of each rail and lamp.
	FRandomStream Leaves(131);
	for (int I=0;I<920;++I)
	{
		const double Side=I%2==0 ? -1. : 1.;
		const double U=Leaves.FRandRange(-2860,2860);
		const double Vary=FMath::Pow(Leaves.FRand(),2.f);
		const V Mid(U, Side*(1260-1100*Vary)+111*FMath::Sin(U*.004),26.3+Leaves.FRand()*1.3);
		const V Axis=Ray(Leaves.RandRange(0,20),21), Wing=V::CrossProduct(Z,Axis);
		const V Tip=Mid+Axis*Leaves.FRandRange(4,11),Root=Mid-Axis*4;
		const V A=Mid+Wing*3+Z*1.1,B=Mid-Wing*3+Z*1.4;
		M.Tri(Root,Tip,A,I%3 ? Bronze : Lacquer);
		M.Tri(Root,B,Tip,I%3 ? C(83,39,9,0) : Wine);
	}
	SkyGate(M,{2780,0,25},X,Y);
	SkyGate(M,{3120,0,25},X,Y);
	M.Mount(Deck,Masonry);
	for (int I=0;I<6;++I)
	{
		Boat(M);
		auto* B=M.Mount(Deck,Masonry);
		B->SetRelativeLocation({-2440.+(I/2)*2080+I*67,(I%2 ? -1. : 1.)*1850,-43});
		Vessels.Add(B);
	}
}

void AFerryLanding::BuildSites()
{
	using namespace YFerry;
	auto Obstacle=[&](V P,V Extent)
	{
		auto* Fix=NewObject<UBoxComponent>(this);
		Fix->SetupAttachment(Deck);
		Fix->SetRelativeLocation(P);
		Fix->SetBoxExtent(Extent);
		Fix->SetCollisionProfileName(TEXT("BlockAll"));
		Fix->SetCanEverAffectNavigation(false);
		Fix->RegisterComponent();
	};
	for (double S : {-1.,1.}) Obstacle({2780,S*212,300},{43,43,282});
	for (int I=0; I<3; ++I)
	{
		const V Center=Site(I)-GetActorLocation();
		FForm M;
		const V Base=Center+Y*(I==0 ? -184 : I==1 ? 184 : 0);
		if (I!=2)
		{
			Beacon(M,Base);
			M.Mount(Deck,Masonry);
			Obstacle(Base+Z*72,{42,42,74});
		}
		auto* Paint=UMaterialInstanceDynamic::Create(Lotus,this);
		Seals.Add(Paint);
		const double W=I==2 ? 224. : 181.;
		M.Sheet({-W,-W,0},{W,-W,0},{W,W,0},{-W,W,0},0.,1.);
		auto* Circle=M.Mount(Deck,Paint);
		Circle->SetCastShadow(false);
		Circle->SetRelativeLocation(Center+Z*3);
		Circles.Add(Circle);
		const V Wick=I==2 ? Center+X*255+Z*296 : Base+Z*126;
		M.Loft(Fire,X,Y,{{V::ZeroVector,14,14},{Z*21,21,18},{Z*44+X*4,9,12},{Z*79-X*8,0,0}},9);
		M.Oval(Paper,Z*22,{12,10,17});
		auto* Flame=M.Mount(Deck,Masonry);
		Flame->SetCastShadow(false);
		Flame->SetRelativeLocation(Wick);
		Wicks.Add(Flame);
		auto* Light=NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(Deck);
		Light->SetRelativeLocation(Wick+Z*52);
		Light->SetAttenuationRadius(660);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		Flames.Add(Light);
	}
}
