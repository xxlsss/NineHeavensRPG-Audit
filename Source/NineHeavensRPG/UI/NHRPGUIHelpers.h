#pragma once

#include "CoreMinimal.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

/**
 * 《九霄传奇》HUD 的共享视觉语言与 UMG 控件工厂。
 *
 * 所有控件都由 C++ 在 WidgetTree 中真实创建（Widget Blueprint 子类在运行时继承使用），
 * 不依赖蓝图商店素材、外部贴图或字体文件。字体使用 Slate 引擎内置 Roboto + DroidSansFallback 中文回退。
 */
namespace NHRPGUI
{
	// ---------- 配色：深色半透明底、暖金装饰、红/蓝/绿资源条 ----------
	inline FLinearColor Gold() { return FLinearColor(0.890f, 0.690f, 0.390f, 1.f); }
	inline FLinearColor GoldSoft() { return FLinearColor(0.680f, 0.540f, 0.330f, 1.f); }
	inline FLinearColor TextPrimary() { return FLinearColor(0.925f, 0.945f, 0.935f, 1.f); }
	inline FLinearColor TextMuted() { return FLinearColor(0.590f, 0.675f, 0.700f, 1.f); }
	inline FLinearColor PanelDark() { return FLinearColor(0.018f, 0.032f, 0.045f, 0.88f); }
	inline FLinearColor PanelSoft() { return FLinearColor(0.032f, 0.050f, 0.064f, 0.86f); }
	inline FLinearColor SlotDark() { return FLinearColor(0.030f, 0.048f, 0.060f, 0.92f); }
	inline FLinearColor IconDark() { return FLinearColor(0.095f, 0.078f, 0.050f, 0.95f); }
	inline FLinearColor Hairline() { return FLinearColor(0.380f, 0.305f, 0.185f, 0.62f); }
	inline FLinearColor HealthRed() { return FLinearColor(0.800f, 0.165f, 0.180f, 1.f); }
	inline FLinearColor ManaBlue() { return FLinearColor(0.145f, 0.420f, 0.860f, 1.f); }
	inline FLinearColor StaminaGreen() { return FLinearColor(0.220f, 0.665f, 0.405f, 1.f); }
	inline FLinearColor BarTrack() { return FLinearColor(0.035f, 0.052f, 0.064f, 0.96f); }
	inline FLinearColor DimColor() { return FLinearColor(0.004f, 0.010f, 0.016f, 0.68f); }
	inline FLinearColor ButtonIdle() { return FLinearColor(0.120f, 0.095f, 0.060f, 0.96f); }
	inline FLinearColor ButtonQuitIdle() { return FLinearColor(0.150f, 0.065f, 0.055f, 0.96f); }

	// ---------- 字体 ----------
	inline FSlateFontInfo Font(float Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")), Size);
	}

	// ---------- 基础控件工厂 ----------
	inline UTextBlock* MakeText(UWidgetTree* Tree, FName Name, const FString& Text, float Size, const FLinearColor& Color, bool bBold = false)
	{
		UTextBlock* TextBlock = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		if (TextBlock)
		{
			TextBlock->SetText(FText::FromString(Text));
			TextBlock->SetFont(Font(Size, bBold));
			TextBlock->SetColorAndOpacity(FSlateColor(Color));
			TextBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		return TextBlock;
	}

	inline UBorder* MakeBorder(UWidgetTree* Tree, FName Name, const FLinearColor& Color, const FMargin& Padding = FMargin(0.f))
	{
		UBorder* Border = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		if (Border)
		{
			Border->SetBrush(FSlateColorBrush(FLinearColor::White));
			Border->SetBrushColor(Color);
			Border->SetPadding(Padding);
			Border->SetHorizontalAlignment(HAlign_Fill);
			Border->SetVerticalAlignment(VAlign_Fill);
		}
		return Border;
	}

	inline USpacer* MakeSpacer(UWidgetTree* Tree, FName Name)
	{
		return Tree->ConstructWidget<USpacer>(USpacer::StaticClass(), Name);
	}

	inline USizeBox* MakeSizeBox(UWidgetTree* Tree, FName Name, float Width, float Height)
	{
		USizeBox* SizeBox = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), Name);
		if (SizeBox)
		{
			if (Width > 0.f)
			{
				SizeBox->SetWidthOverride(Width);
			}
			if (Height > 0.f)
			{
				SizeBox->SetHeightOverride(Height);
			}
		}
		return SizeBox;
	}

	inline UProgressBar* MakeProgressBar(UWidgetTree* Tree, FName Name, const FLinearColor& FillColor)
	{
		UProgressBar* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
		if (Bar)
		{
			FProgressBarStyle Style;
			Style.BackgroundImage = FSlateColorBrush(BarTrack());
			Style.FillImage = FSlateColorBrush(FLinearColor::White);
			Style.MarqueeImage = FSlateColorBrush(FLinearColor::Transparent);
			Style.EnableFillAnimation = false;
			Bar->SetWidgetStyle(Style);
			Bar->SetBarFillType(EProgressBarFillType::LeftToRight);
			Bar->SetFillColorAndOpacity(FillColor);
			Bar->SetPercent(0.f);
			Bar->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		return Bar;
	}

	// ---------- 布局便捷函数 ----------
	inline UOverlaySlot* AddOverlay(UOverlay* Overlay, UWidget* Child, EHorizontalAlignment HAlign, EVerticalAlignment VAlign, const FMargin& Padding = FMargin(0.f))
	{
		UOverlaySlot* Slot = Overlay->AddChildToOverlay(Child);
		if (Slot)
		{
			Slot->SetHorizontalAlignment(HAlign);
			Slot->SetVerticalAlignment(VAlign);
			Slot->SetPadding(Padding);
		}
		return Slot;
	}

	inline UVerticalBoxSlot* AddVertical(UVerticalBox* Box, UWidget* Child, const FMargin& Padding = FMargin(0.f), EHorizontalAlignment HAlign = HAlign_Fill)
	{
		UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Child);
		if (Slot)
		{
			Slot->SetPadding(Padding);
			Slot->SetHorizontalAlignment(HAlign);
			Slot->SetVerticalAlignment(VAlign_Center);
		}
		return Slot;
	}

	inline UHorizontalBoxSlot* AddHorizontal(UHorizontalBox* Box, UWidget* Child, bool bFill = false, const FMargin& Padding = FMargin(0.f), EHorizontalAlignment HAlign = HAlign_Left)
	{
		UHorizontalBoxSlot* Slot = Box->AddChildToHorizontalBox(Child);
		if (Slot)
		{
			Slot->SetPadding(Padding);
			Slot->SetHorizontalAlignment(HAlign);
			Slot->SetVerticalAlignment(VAlign_Center);
			Slot->SetSize(FSlateChildSize(bFill ? ESlateSizeRule::Fill : ESlateSizeRule::Automatic));
		}
		return Slot;
	}

	/** 空心金色分隔线（真实 UBorder + 固定高度，不使用贴图）；返回带高度约束的外层 SizeBox。 */
	inline USizeBox* MakeHairline(UWidgetTree* Tree, FName Name, const FLinearColor& Color, float Thickness = 1.f)
	{
		USizeBox* Wrapper = MakeSizeBox(Tree, Name, 0.f, Thickness);
		UBorder* Line = MakeBorder(Tree, FName(*(Name.ToString() + TEXT("_Line"))), Color, FMargin(0.f));
		if (Wrapper && Line)
		{
			Line->SetVisibility(ESlateVisibility::HitTestInvisible);
			Wrapper->AddChild(Line);
			Wrapper->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		return Wrapper;
	}
}
