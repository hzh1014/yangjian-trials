#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace YJForm
{
using V = FVector;
using C = FColor;
// RGB is linear vertex paint. Alpha controls emissive in M_Regalia.
const C Ink(4,7,13,0), Blue(12,26,42,0), Slate(27,48,64,0), Black(2,3,5,0);
const C Gold(218,115,22,0), Rim(255,196,77,0), Jade(33,222,233,196), Fire(255,126,16,255);
const C Red(132,5,6,0), Wine(57,2,4,0), Silver(167,209,237,0);
const V X(1,0,0), Y(0,1,0), Z(0,0,1);
struct FBand { V Center; double Width, Depth; };

// Bake one batched, collision-free mesh per independently moving part.
struct FForm
{
	TArray<V> Points, Normals;
	TArray<FVector2D> TexCoords;
	TArray<int32> Faces;
	TArray<C> Colors;

	void Tri(V A,V B,V D,C Tint)
	{
		V N = V::CrossProduct(B-A,D-A).GetSafeNormal();
		if (N.IsNearlyZero()) return;
		int32 Base = Points.Num();
		Points.Append({A,B,D});
		Normals.Append({N,N,N});
		Colors.Append({Tint,Tint,Tint});
		Faces.Append({Base,Base+2,Base+1});
	}
	void Quad(V A,V B,V D,V E,C Tint)
	{
		Tri(A,B,D,Tint);
		Tri(A,D,E,Tint);
	}
	// Each triangle owns its vertices. A twisted sheet need not be coplanar.
	void Sheet(V A,V B,V D,V E,double U0,double U1,double V0=0.,double V1=1.)
	{
		const V Up=V::CrossProduct(B-A,D-A).GetSafeNormal();
		int32 Base=Points.Num();
		Points.Append({A,B,D,E});
		Normals.Append({Up,Up,Up,Up});
		Colors.Append({FColor::White,FColor::White,FColor::White,FColor::White});
		TexCoords.Append({FVector2D(U0,V0),FVector2D(U1,V0),FVector2D(U1,V1),FVector2D(U0,V1)});
		Faces.Append({Base,Base+2,Base+1,Base,Base+3,Base+2});
	}

	void Loft(C Tint,V U,V W,std::initializer_list<FBand> Bands,int Sides=16)
	{
		const FBand* Prev = nullptr;
		for (const FBand& B : Bands)
		{
			auto P = [&](const FBand& Ring,int I)
			{
				double A = UE_DOUBLE_TWO_PI*I/Sides;
				return Ring.Center+U*(Ring.Width*FMath::Cos(A))+W*(Ring.Depth*FMath::Sin(A));
			};
			for (int I=0;I<Sides;++I)
			{
				if (Prev) Quad(P(*Prev,I),P(*Prev,I+1),P(B,I+1),P(B,I),Tint);
				else Tri(B.Center,P(B,I+1),P(B,I),Tint);
				if (&B==Bands.end()-1) Tri(B.Center,P(B,I),P(B,I+1),Tint);
			}
			Prev = &B;
		}
	}
	void Rod(C Tint,V A,V B,double R,double End,int Sides=10)
	{
		V U,W;
		V Axis=(B-A).GetSafeNormal();
		Axis.FindBestAxisVectors(U,W);
		Loft(Tint,U,V::CrossProduct(Axis,U),{{A,R,R},{B,End,End}},Sides);
	}
	void Oval(C Tint,V P,V Radius)
	{
		auto Ring = [&](double H,double R){return FBand{P+Z*(Radius.Z*H),Radius.X*R,Radius.Y*R};};
		Loft(Tint,X,Y,{Ring(-1,0),Ring(-.76,.65),Ring(-.38,.925),Ring(0,1),
			Ring(.38,.925),Ring(.76,.65),Ring(1,0)});
	}
	UProceduralMeshComponent* Mount(USceneComponent* Parent,UMaterialInterface* Finish,FName Socket=NAME_None,FQuat Basis=FQuat::Identity)
	{
		auto* Part=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
		Part->SetupAttachment(Parent,Socket);
		Part->SetRelativeRotation(Basis);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		check(TexCoords.IsEmpty() || TexCoords.Num()==Points.Num());
		Part->CreateMeshSection(0,Points,Faces,Normals,TexCoords,Colors,{},false);
		Part->SetMaterial(0,Finish);
		Part->RegisterComponent();
		Points.Reset(); Faces.Reset(); Normals.Reset(); Colors.Reset(); TexCoords.Reset();
		return Part;
	}
};

inline V Ray(int I,int Count)
{
	const double A=UE_DOUBLE_TWO_PI*I/Count;
	return V(FMath::Cos(A),FMath::Sin(A),0);
}
}
