#include "Regalia.h"
#include "ModelForm.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "YangJian.h"

namespace Regalia
{
using namespace YJForm;

void Blade(USceneComponent* Parent,UMaterialInterface* Finish)
{
	FForm M;
	M.Rod(Ink,-X*64,X*138,1.8,2.1);
	M.Rod(Gold,-X*69,-X*60,.1,3.2);
	M.Rod(Red,-X*20,X*20,2.1,2.1);
	for (int I=-5;I<=5;++I)
		M.Rod(Wine,X*(I*3.45),X*(I*3.45+1.05),2.22,2.22);
	for (double P : {-60.,-56.,-21.,20.,92.,111.,116.,127.})
		M.Rod(Gold,X*P,X*(P+1.8),2.65,2.65);
	M.Loft(Gold,Y,Z,{{X*120,2.4,2.4},{X*129,4,5},{X*135,3,8},{X*140,3,5}},8);
	// Four-sided sections give the three cutting edges distinct bevels.
	M.Loft(Silver,Y,Z,{{X*136,2,4},{X*153,3,9},{X*175,1.9,6},{X*201,0,0}},4);
	for (double S : {-1.,1.})
	{
		V K=Z*S;
		M.Loft(Blue,Y,Z,{{X*130,2,3},{X*141+K*9,3,6},{X*151+K*15,2,4},{X*163+K*16,1,2}},4);
		M.Loft(Silver,Y,Z,{{X*143+K*12,1,3},{X*155+K*16,2,4},{X*179+K*13,0,0}},4);
		M.Rod(Gold,X*129,X*151+K*16,1.8,1.1);
		M.Rod(Rim,X*151+K*16,X*169+K*15,1.1,.05);
		M.Rod(Gold,X*136+Y*(S*3),X*181+Y*(S*1.6),1.55,.05);
		M.Oval(Jade,X*141+Y*(S*3),{4,1.3,2});
		M.Loft(S==1?Red:Wine,Y,Z,{{X*(91+5*S)+K*8,0,0},{X*109+K*7,1,2.5},{X*123,1,1.3}},6);
	}
	M.Mount(Parent,Finish,NAME_None,FQuat(X,FMath::DegreesToRadians(49.)));
}

static FTransform ReferencePose(USkeletalMeshComponent* Mesh,FName Bone)
{
	const auto& Ref=Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
	int32 I=Ref.FindBoneIndex(Bone);
	ensureMsgf(I!=INDEX_NONE,TEXT("Missing armor socket %s"),*Bone.ToString());
	FTransform T=FTransform::Identity;
	while (I!=INDEX_NONE)
	{
		T=T*Ref.GetRefBonePose()[I];
		I=Ref.GetParentIndex(I);
	}
	return T*FTransform(Mesh->GetRelativeRotation());
}

USceneComponent* Guard(USkeletalMeshComponent* Mesh,UMaterialInterface* Cloth,UMaterialInterface* Finish,bool Elite)
{
	for (int I=0;I<Mesh->GetNumMaterials();++I) Mesh->SetMaterial(I,Cloth);
	FForm M;
	auto Fit=[&](FName Bone)
	{
		M.Mount(Mesh,Finish,Bone,ReferencePose(Mesh,Bone).GetRotation().Inverse());
	};
	const C Bronze(117,61,27,0), Verdigris(9,55,54,0), Ivory(153,162,138,0);
	const C Plate=Elite ? Bronze : Verdigris;
	const C Trim=Elite ? Gold : Ivory;
	const C Light=Elite ? Fire : Jade;
	// Flared temple helm with a slotted mask and twin crescent horns.
	M.Oval(Ink,{1,0,6},{12,12,15});
	M.Loft(Plate,X,Y,{{Z*6,16,17},{Z*10,14,14},{Z*17,10,10},{Z*21,4,4}});
	M.Loft(Trim,X,Y,{{Z*6,16.5,17.5},{Z*7,16,17}});
	M.Loft(Plate,X,Y,{{{4,0,-7},10,8},{{4,0,2},11,12},{{4,0,5},10,11}});
	for (double S : {-1.,1.})
	{
		M.Rod(Light,{15,0,4},{12,9*S,5.5},1.25,.65);
		M.Rod(Trim,{12,S*9,1},{15,S*6,-8},1.6,0);
		M.Rod(Trim,{0,S*11,11},{-4,S*21,16},4,2.6);
		M.Rod(Trim,{-4,S*21,16},{1,S*23,Elite?34.:23.},2.6,0);
	}
	for (int I=-2;I<=2;++I)
		M.Rod(Black,{15,2.*I,1},{14,2.*I,-5},.65,.45);
	if (Elite)
	{
		M.Rod(Gold,Z*18,Z*26,5,3);
		M.Loft(Red,X,Y,{{Z*24,4,3},{{-10,0,33},14,5},{{-21,0,39},15,3},{{-27,0,43},6,1}});
	}
	Fit(TEXT("head"));
	M.Loft(Ink,X,Y,{{Z*(-27),15,19},{Z*(-4),18,25},{Z*8,14,18}});
	M.Rod(Elite?Wine:Verdigris,Z*3,Z*12,17,12);
	for (double H : {-23.,-16.,-9.,-2.})
	{
		const double W=24+H*.2;
		M.Loft(Plate,X,Y,{{Z*H,20,W+3},{Z*(H+8),17,W}});
		M.Loft(Trim,X,Y,{{Z*H,20.4,W+3.4},{Z*(H+1),20.3,W+3.2}});
	}
	M.Rod(Trim,{17,0,-7},{22,0,-7},12,10,8);
	M.Rod(Ink,{22,0,-7},{23,0,-7},9,9,8);
	M.Rod(Light,{23,0,-7},{24,0,-7},6,5,4);
	Fit(TEXT("spine_05"));
	M.Loft(Ink,X,Y,{{Z*(-24),19,29},{Z*3,16,20},{Z*21,15,18}});
	for (double H : {-24.,-17.,-10.,-3.})
	{
		M.Loft(Plate,X,Y,{{Z*H,17-H*.16,22-H*.38},{Z*(H+6),16-H*.16,21-H*.38}});
		M.Loft(Trim,X,Y,{{Z*H,17.3-H*.16,22.3-H*.38},{Z*(H+1),17-H*.16,22-H*.38}});
	}
	M.Rod(Elite?Wine:Verdigris,Z*4,Z*13,21,19);
	M.Oval(Trim,{20,0,9},{3,7,6});
	Fit(TEXT("pelvis"));
	for (double S : {-1.,1.})
	{
		for (int I=0;I<3;++I)
		{
			V P(0,S*(6-I),-11+I*7);
			M.Loft(Plate,X,Y,{{P,16,17},{P+Z*9,13,13},{P+Z*13,6,6}},10);
			M.Loft(Trim,X,Y,{{P,16.2,17.2},{P+Z*1.5,16,17}},10);
		}
		if (Elite)
			for (double D : {-8.,0.,8.})
				M.Rod(Trim,{D,S*11,8},{D-5,S*26,22-FMath::Abs(D)},3.5,0,6);
		Fit(S<0?TEXT("upperarm_l"):TEXT("upperarm_r"));
		auto Cuff=[&](FName Bone,FName End,double R)
		{
			V Axis=ReferencePose(Mesh,End).GetLocation()-ReferencePose(Mesh,Bone).GetLocation();
			V A=Axis*.1,B=Axis*.93;
			M.Rod(Plate,A,B,R,R*.69);
			M.Rod(Trim,A,A+Axis*.055,R*1.06,R*1.06);
			M.Rod(Trim,B-Axis*.07,B,R*.78,R*.78);
			M.Oval(Ink,A,{R,R,R});
			Fit(Bone);
		};
		Cuff(S<0?TEXT("lowerarm_l"):TEXT("lowerarm_r"),S<0?TEXT("hand_l"):TEXT("hand_r"),8.5);
		Cuff(S<0?TEXT("calf_l"):TEXT("calf_r"),S<0?TEXT("foot_l"):TEXT("foot_r"),10);
	}
	M.Rod(Ink,-X*82,X*138,2.4,2.6);
	for (double D : {-81.,-17.,17.,108.,123.}) M.Rod(Trim,X*D,X*(D+5),3.4,3.4);
	M.Loft(Trim,Y,Z,{{X*124,3,4},{X*135,5,10},{X*141,4,6}},6);
	M.Loft(Silver,Y,Z,{{X*135,4,6},{X*150,4,12},{X*190,0,0}},4);
	for (double S : {-1.,1.})
	{
		M.Rod(Light,{134,S*5,0},{177,S*1.4,0},1.8,.1);
		M.Rod(Elite?Red:Verdigris,{124,0,0},{88,S*6,-12},3.6,.1);
	}
	return M.Mount(Mesh,Finish,TEXT("hand_r"));
}


// Build in character space, then convert each piece into its own reference bone frame.
USceneComponent* Dress(USkeletalMeshComponent* Mesh,UMaterialInterface* Cloth,UMaterialInstanceDynamic* Finish,
	TArray<TObjectPtr<USceneComponent>>& Armor)
{
	for (int32 I=0;I<Mesh->GetNumMaterials();++I) Mesh->SetMaterial(I,Cloth);
	auto Pose=[&](FName Bone){ return ReferencePose(Mesh,Bone); };
	FForm M;
	auto Fit=[&](FName Bone,FQuat Rotation=FQuat::Identity)
	{
		auto* Part=M.Mount(Mesh,Finish,Bone,Pose(Bone).GetRotation().Inverse()*Rotation);
		Armor.Add(Part);
		return Part;
	};
	// Black lacquered war mask, raised diadem and twin swept crown fins.
	M.Oval(Ink,{1,0,6},{12,10.5,14});
	M.Oval(Black,{-6,0,15},{7,7,7});
	M.Rod(Gold,{-6,0,16},{-6,0,20},6.6,6);
	M.Oval(Black,{-7,0,23},{6,6,5});
	M.Loft(Blue,X,Y,{{{4,0,-5},9,6},{{3,0,4},11,10},{{2,0,8},11,10}});
	M.Loft(Gold,X,Y,{{{1,0,9},12.7,11},{{1,0,11},12.2,11},{{1,0,13},11.5,10}});
	for (double S : {-1.,1.})
	{
		M.Rod(Black,{14,0,5},{11,8*S,7},2.1,1);
		M.Rod(Fire,{14.9,2*S,5.7},{12.3,7*S,7},.57,.2);
		M.Rod(Gold,{13,0,8},{9,9*S,11},1.35,.8);
		M.Rod(Rim,{14,0,-3},{12,8*S,4},.55,.4);
		M.Loft(Gold,X,Y,{{{2,S*9,8},4,2},{{-3,S*11,16},3,1.7},{{-16,S*14,27},0,0}},6);
		M.Rod(Gold,{-2,S*10,11},{-19,S*17,19},2,.08);
		M.Rod(Red,{-9,S*2,20},{-17,S*4,-2},2.1,1.5);
	}
	M.Oval(Gold,{12.6,0,12},{2,3.1,6});
	M.Oval(Black,{14.2,0,12},{1.25,2.5,4.4});
	M.Oval(Fire,{15.1,0,12},{1,1.28,3.7});
	M.Oval(Rim,{15.95,0,12},{.4,.65,1.5});
	Fit(TEXT("head"));

	M.Loft(Blue,X,Y,{{{1,0,-24},13,15},{{2,0,-10},17,22},{{1,0,0},15,23},{{0,0,6},11,14}});
	for (double H : {-21.,-16.,-11.})
	{
		double D=20+H*.24;
		M.Loft(Ink,X,Y,{{{1,0,H-4},D-.6,D+2},{{1,0,H},D,D+3}});
		M.Loft(Gold,X,Y,{{{1,0,H-4},D,D+2.4},{{1,0,H-3.35},D,D+2.6}});
	}
	M.Loft(Wine,X,Y,{{Z*2,15,19},{Z*10,11,11},{Z*15,9,9}});
	M.Oval(Wine,{0,0,4},{15,19,6});
	M.Oval(Red,{0,0,6},{14,16,4});
	for (double S : {-1.,1.})
	{
		M.Loft(Slate,X,Y,{{{12,S*8,-12},5,8},{{13,S*10,-3},6,11},{{9,S*9,3},6,10}},8);
		M.Rod(Gold,{18,0,-10},{17,S*15,0},1.3,.9);
		M.Rod(Rim,{18,0,-7},{18,S*11,0},.55,.5);
	}
	M.Oval(Gold,{19,0,-8},{2,5.5,6});
	M.Oval(Jade,{21,0,-8},{1,2,3.6});
	auto* Chest=Fit(TEXT("spine_05"));

	// Pleated double-sided mantle with a stepped hem and gilded central eye.
	auto ClothPoint=[](double U,double T)
	{
		return V(-15-17*T+2.2*FMath::Cos(U*16)+5*U*U,U*(18+14*T),3-T*(91-18*U*U-3*FMath::Abs(FMath::Sin(U*8))));
	};
	for (int I=0;I<40;++I)
	{
		double U=I/20.-1;
		double Top=0;
		for (double T : {.12,.48,.87,.89,.94,.965,1.})
		{
			V A=ClothPoint(U,Top),B=ClothPoint(U+.05,Top),D=ClothPoint(U+.05,T),E=ClothPoint(U,T);
			C Color=(I==0 || I==39 || T==.89 || T==.965) ? Gold : (FMath::Abs(U)<.27 ? Wine : Red);
			M.Quad(A,B,D,E,Color);
			M.Quad(E,D,B,A,Color);
			Top=T;
		}
	}
	for (double S : {-1.,1.})
	{
		M.Rod(Gold,{-20,0,-9},{-24,11*S,-21},.8,.75);
		M.Rod(Gold,{-24,11*S,-21},{-29,0,-39},.75,.35);
		M.Rod(Rim,{-25,0,-16},{-25,8*S,-21},.6,.45);
		M.Rod(Rim,{-25,8*S,-21},{-26,0,-26},.45,.6);
	}
	M.Oval(Fire,{-26,0,-21},{1,1.5,4});
	auto* Mantle=M.Mount(Chest,Finish);

	M.Loft(Ink,X,Y,{{{0,0,-17},17,23},{{0,0,4},14,18},{{0,0,20},14,16}});
	for (double H : {-16.,-10.,-4.,5.,13.})
		M.Loft(Gold,X,Y,{{Z*H,15-H*.15,20-H*.21},{Z*(H+1.4),15-H*.15,20-H*.21}});
	M.Loft(Red,X,Y,{{Z*6,15,19},{Z*12,15,19}});
	M.Oval(Gold,{15,0,9},{3,7,5});
	Fit(TEXT("pelvis"));
	for (double S : {-1.,1.})
	{
		FName Arm=S<0?TEXT("upperarm_l"):TEXT("upperarm_r");
		for (int I=0;I<3;++I)
		{
			V P=V(0,S*(6-I*2),-10+I*6);
			M.Loft(I==2?Slate:Blue,X,Y,{{P,14,13},{P+Z*6,11,10},{P+Z*10,6,6}});
			M.Loft(Gold,X,Y,{{P,14.4,13.5},{P+Z*1.4,14,13}});
		}
		M.Rod(Gold,{0,S*8,7},{-8,S*21,14},3,.05);
		Fit(Arm);
		auto Sleeve=[&](FName Bone,FName End,double Radius)
		{
			V Axis=Pose(End).GetLocation()-Pose(Bone).GetLocation();
			double L=Axis.Size();
			M.Loft(Blue,X,Y,{{Z*2,Radius,Radius},{Z*(L*.67),Radius*.85,Radius*.85},{Z*(L-2),Radius*.77,Radius*.77}});
			for (double P : {.1,.23,.79,.88})
			{
				double R=Radius*(1.1-.27*P);
				M.Loft(Gold,X,Y,{{Z*(L*P),R,R},{Z*(L*P+1.25),R,R}});
			}
			Fit(Bone,FQuat::FindBetweenNormals(Z,Axis.GetSafeNormal()));
		};
		Sleeve(S<0?TEXT("lowerarm_l"):TEXT("lowerarm_r"),S<0?TEXT("hand_l"):TEXT("hand_r"),7.1);
		Sleeve(S<0?TEXT("calf_l"):TEXT("calf_r"),S<0?TEXT("foot_l"):TEXT("foot_r"),8.7);
		FName Thigh=S<0?TEXT("thigh_l"):TEXT("thigh_r");
		V Leg=Pose(S<0?TEXT("calf_l"):TEXT("calf_r")).GetLocation()-Pose(Thigh).GetLocation();
		for (double H : {10.,17.,24.})
		{
			M.Loft(Ink,X,Y,{{Z*H,11,10}, {Z*(H+8),12,11}});
			M.Loft(Gold,X,Y,{{Z*(H+7),12,11},{Z*(H+8),12.3,11.3}});
		}
		M.Oval(Blue,Z*Leg.Size(),{8.8,8.8,8.8});
		Fit(Thigh,FQuat::FindBetweenNormals(Z,Leg.GetSafeNormal()));
		FName Foot=S<0?TEXT("foot_l"):TEXT("foot_r");
		const double Floor=1-Pose(Foot).GetLocation().Z;
		M.Loft(Ink,X,Y,{{{6,0,Floor},14,6},{{6,0,Floor+5},14.5,6.4},{{0,0,2},7,6.7}});
		M.Loft(Gold,X,Y,{{{6,0,Floor+1},14.6,6.5},{{6,0,Floor+2},14.6,6.5}});
		Fit(Foot);
	}
	UE_LOG(LogYangJian,Log,TEXT("Regalia fitted: %d armor mounts"),Armor.Num());
	return Mantle;
}
void Hound(USceneComponent* Parent,UMaterialInterface* Finish)
{
	FForm M;
	M.Loft(Ink,Y,Z,{{{-34,0,2},3,6},{{-24,0,0},13,15},{{-6,0,4},10,11},{{15,0,0},15,20},{{28,0,3},10,14}});
	M.Loft(Black,X,Y,{{{18,0,-9},11,12},{{24,0,7},16,16},{{31,0,23},12,12},{{39,0,33},9,9}});
	M.Rod(Red,{29,0,16},{33,0,23},15,13);
	M.Rod(Gold,{32,0,21},{33,0,23},14,14);
	M.Oval(Ink,{43,0,34},{14,12,12});
	M.Loft(Blue,Y,Z,{{{45,0,33},10,9},{{57,0,32},7,6},{{67,0,33},5,4}});
	M.Oval(Black,{67,0,34},{3,5,3});
	M.Oval(Ink,{56,0,26},{10,6,3});
	for (double S : {-1.,1.})
	{
		M.Loft(Black,X,Y,{{{40,7*S,39},8,6},{{37,9*S,48},5,4},{{33,13*S,58},0,0}},8);
		M.Rod(Gold,{44,10*S,41},{34,13*S,55},1.2,.1);
		M.Rod(Fire,{55,7*S,36},{50,11*S,39},1.35,.5);
		M.Rod(Gold,{56,6*S,38},{46,12*S,43},1,.3);
		M.Rod(Rim,{58,5*S,29},{60,5*S,24},1.2,0);
		M.Oval(Blue,{16,13*S,6},{12,5,13});
		M.Rod(Gold,{22,16*S,-3},{6,16*S,11},1.3,1);
		M.Rod(Gold,{23,16*S,4},{10,16*S,15},1.1,.5);
		M.Rod(Red,{30,10*S,21},{-7,12*S,17},3,0);
	}
	M.Rod(Gold,{0,0,3},{4,0,3},14,14);
	M.Mount(Parent,Finish);
}

void Leg(USceneComponent* Parent,UMaterialInterface* Finish,bool Hind)
{
	FForm M;
	V Knee(Hind?6:-3,0,-19),Ankle(Hind?-5:0,0,-31);
	M.Rod(Ink,Z*3,Knee,Hind?10:8,5.4);
	M.Oval(Blue,Knee,{5.5,5.5,6});
	M.Rod(Ink,Knee,Ankle,5,3.6);
	M.Rod(Gold,Ankle+Z*1.5,Ankle-Z*2,4.6,4.4);
	M.Rod(Black,Ankle,Ankle+V(3,0,-10),3.6,3);
	M.Oval(Black,Ankle+V(6,0,-11),{8,5,4});
	M.Mount(Parent,Finish);
}

void Tail(USceneComponent* Parent,UMaterialInterface* Finish)
{
	FForm M;
	M.Loft(Ink,X,Y,{{{0,0,0},6,5},{{-13,0,6},10,8},{{-23,0,18},8,6},{{-26,0,30},5,4},{{-20,0,41},0,0}});
	M.Rod(Gold,{-24,0,22},{-25,0,25},7.5,6.7);
	M.Mount(Parent,Finish);
}
}
