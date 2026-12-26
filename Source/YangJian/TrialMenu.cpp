#include "YangJianHUD.h"
#include "TrialFlow.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"

void AYangJianHUD::Inscription(const FString& Value,float X,float Y,FLinearColor Tint,float Size)
{
	// Both faces ship in Engine/Content/Slate/Fonts. Cache the composite, not per-frame text.
	static const TSharedPtr<const FCompositeFont> Face = []()
	{
		const FString Dir = FPaths::EngineContentDir()/TEXT("Slate/Fonts");
		auto Font=MakeShared<FCompositeFont>(NAME_None,Dir/TEXT("Roboto-Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
		Font->FallbackTypeface.Typeface=FTypeface(NAME_None,Dir/TEXT("DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
		return Font;
	}();
	// Canvas needs a runtime UFont for cache selection even with explicit Slate font info.
	FCanvasTextItem Text(FVector2D(X,Y),FText::FromString(Value),GEngine->GetMediumFont(),Tint);
	Text.SlateFontInfo=FSlateFontInfo(Face,Size);
	Text.EnableShadow(FLinearColor(0,0,0,.65f));
	Canvas->DrawItem(Text);
}

void AYangJianHUD::DrawTrial(const UTrialFlow* Trial,float S,float W,float H)
{
	const FLinearColor Paper(1,.88f,.64f), Brass(.97f,.53f,.13f), Fog(.55f,.65f,.63f);
	auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor Color)
	{
		DrawRect(Color,X*S,Y*S,Width*S,Height*S);
	};
	auto Line=[&](float X,float Y,float A,float B,float Thickness,FLinearColor Color)
	{
		DrawLine(X*S,Y*S,A*S,B*S,Color,S*Thickness);
	};
	auto Write=[&](const FString& T,float X,float Y,float Size,FLinearColor Color)
	{
		Inscription(T,X*S,Y*S,Color,Size*S);
	};
	const float Top=(H-900)*.5f;
	const auto Page=Trial->Page;
	if (Page==ETrialPage::Playing)
	{
		if (!Trial->Stage || Trial->Stage==5) return;
		Rect(W-388,38,350,Trial->Record->Hints ? 130 : 48,{.008f,.014f,.023f,.86f});
		Rect(W-41,38,3,48,Brass);
		Write(Trial->Stage==4 ? FString(TEXT("别传    /    沉江祭坛")) : FString::Printf(TEXT("第 %d 关    %s"),Trial->Stage,Trial->StageName()),W-369,47,17,Paper);
		if (Trial->Record->Hints)
		{
			static const TCHAR* Guide[] = {TEXT(""),TEXT("WASD 移动，鼠标转动视角"),TEXT("Q 锁定，红条耗尽前按 Ctrl 翻滚"),TEXT("C 牵制，E 开眼，右键破防"),TEXT("Q 锁定，E 开眼重击破水脉")};
			static const TCHAR* Goal[] = {TEXT(""),TEXT("右键蓄力突刺，空中右键下劈"),TEXT("敌人起手时按 E，识破后右键重击"),TEXT("金条耗尽后追击，半血后小心三连"),TEXT("避开水纹，环浪时贴身或远离")};
			Write(Guide[Trial->Stage],W-369,91,12.6f,Fog);
			Write(Goal[Trial->Stage],W-369,124,12.6f,Fog);
		}
		return;
	}
	Rect(0,0,W,H,{.001f,.005f,.009f,.27f});
	// Darken only the menu side, leaving the live court visible beyond the title.
	for (int I=0;I<144;++I)
		Rect(I*5,0,5.05f,H,{.004f,.011f,.017f,.96f*(1-FMath::SmoothStep(65.f,144.f,float(I)))});
	Rect(0,0,W,4,{.63f,.31f,.08f,.75f});
	Rect(65,Top+100,1,688,{.67f,.39f,.14f,.46f});
	for (float Side : {-1.f,1.f})
		for (int I=0;I<36;++I)
		{
			const float A=I/18.f-1,B=(I+1)/18.f-1;
			Line(164+A*59,Top+138+Side*17*(1-A*A),164+B*59,Top+138+Side*17*(1-B*B),1.6f,Brass);
		}
	Line(164,Top+113,164,Top+163,4,Paper);
	Write(TEXT("Y A N G   J I A N     /     0 . 1 . 8"),248,Top+126,12,Brass);
	FString Title, Sub;
	switch (Page)
	{
	case ETrialPage::Title:
		Title=TEXT("杨  戬");
		Sub=FString::Printf(TEXT("灌 江 口 试 炼     /     通关 %d 次"),Trial->Record->Clears);
		break;
	case ETrialPage::Pause: Title=TEXT("暂  停"); Sub=Trial->StageName(); break;
	case ETrialPage::Settings: Title=TEXT("游戏设置"); Sub=TEXT("左右调整    退出时保存"); break;
	case ETrialPage::Passed: Title=TEXT("试炼通过"); break;
	case ETrialPage::Complete:
		if (Trial->Journey)
		{
			Title=TEXT("引灯归舟");
			Sub=FString::Printf(TEXT("灯下两行湿足印，终于踏上了岸。   %02d:%02d"),int(Trial->Elapsed)/60,int(Trial->Elapsed)%60);
			break;
		}
		Title=Trial->Stage==4 ? TEXT("江潮已平") : TEXT("三关尽破"); break;
	case ETrialPage::Failed: Title=TEXT("挑战未成"); break;
	default: return;
	}
	if (Sub.IsEmpty())
		Sub=FString::Printf(TEXT("%s    本次 %02d:%02d    重试 %d 次"),Trial->StageName(),int(Trial->Elapsed)/60,int(Trial->Elapsed)%60,Trial->Retries);
	Write(Title,102,Top+176,68,Paper);
	Write(Sub,107,Top+302,15,Brass);
	Rect(108,Top+354,360,1,{.81f,.48f,.12f,.6f});
	const auto Rows=Trial->Options();
	for (int I=0;I<Rows.Num();++I)
	{
		const bool Focus=I==Trial->Selection;
		const float Y=Top+(Rows.Num()>6 ? 362 : 386)+I*(Rows.Num()>6 ? 49 : Rows.Num()>5 ? 54 : 64);
		if (Focus)
		{
			Rect(103,Y,369,Rows.Num()>6 ? 48 : 54,{.52f,.145f,.026f,.64f});
			Rect(103,Y,4,Rows.Num()>6 ? 48 : 54,Brass);
			Line(119,Y+20,126,Y+27,2,Paper);
			Line(126,Y+27,119,Y+34,2,Paper);
		}
		const bool Disabled=Page==ETrialPage::Title && I==1 && !Trial->Record->Checkpoint;
		Write(Rows[I],146,Y+9,19,Disabled ? FLinearColor(.21f,.22f,.22f) : Focus ? Paper : Fog);
	}
	if (Trial->SaveFailed) Write(TEXT("存档读写失败，本次进度可能无法保留"),105,Top+713,13,{1,.24f,.13f});
	Write(TEXT("方向键  选择      Enter  确认"),106,Top+754,14,Paper);
	if (Page==ETrialPage::Pause || Page==ETrialPage::Settings)
		Write(TEXT("Esc  返回"),106,Top+793,13,Fog);
}
