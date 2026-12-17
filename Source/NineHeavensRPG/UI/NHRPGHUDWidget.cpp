#include "UI/NHRPGHUDWidget.h"
#include "UI/NHRPGAttributeBarsWidget.h"
#include "UI/NHRPGSkillBarWidget.h"
#include "UI/NHRPGUIHelpers.h"

UNHRPGHUDWidget::UNHRPGHUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AttributeBarsWidgetClass = UNHRPGAttributeBarsWidget::StaticClass();
	SkillBarWidgetClass = UNHRPGSkillBarWidget::StaticClass();
}

void UNHRPGHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
	EnsureSubwidgets();
}

void UNHRPGHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// 保险：若 NativeOnInitialized 时尚无 OwningPlayer，则在加入视口后的 Construct 中补建一次；不会重复创建。
	EnsureSubwidgets();
}

void UNHRPGHUDWidget::BuildLayout()
{
	if (!WidgetTree || bLayoutBuilt)
	{
		return;
	}
	bLayoutBuilt = true;

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRootCanvas"));
	if (!RootCanvas)
	{
		return;
	}
	WidgetTree->RootWidget = RootCanvas;

	RootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("HUDRootOverlay"));
	if (!RootOverlay)
	{
		return;
	}
	RootOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	RootCanvas->AddChild(RootOverlay);

	// 全屏拉伸锚点：Overlay 占满视口，子面板再通过 OverlaySlot 对齐到左上 / 下方居中。
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(RootOverlay->Slot))
	{
		CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		CanvasSlot->SetOffsets(FMargin(0.f, 0.f, 0.f, 0.f));
		CanvasSlot->SetAlignment(FVector2D(0.f, 0.f));
		CanvasSlot->SetAutoSize(false);
	}
}

void UNHRPGHUDWidget::EnsureSubwidgets()
{
	if (!RootOverlay || !GetOwningPlayer())
	{
		return;
	}

	if (!AttributeBars)
	{
		UClass* AttrClass = AttributeBarsWidgetClass ? AttributeBarsWidgetClass.Get() : UNHRPGAttributeBarsWidget::StaticClass();
		AttributeBars = CreateWidget<UNHRPGAttributeBarsWidget>(GetOwningPlayer(), AttrClass);
		if (AttributeBars)
		{
			AttributeBars->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (UOverlaySlot* OverlaySlot = RootOverlay->AddChildToOverlay(AttributeBars))
			{
				// 左上角：深色半透明面板与金色装饰，避开角色与主要视野。
				OverlaySlot->SetHorizontalAlignment(HAlign_Left);
				OverlaySlot->SetVerticalAlignment(VAlign_Top);
				OverlaySlot->SetPadding(FMargin(32.f, 26.f, 0.f, 0.f));
			}
			if (PendingAttributes)
			{
				AttributeBars->BindToAttributeComponent(PendingAttributes);
			}
		}
	}

	if (!SkillBar)
	{
		UClass* BarClass = SkillBarWidgetClass ? SkillBarWidgetClass.Get() : UNHRPGSkillBarWidget::StaticClass();
		SkillBar = CreateWidget<UNHRPGSkillBarWidget>(GetOwningPlayer(), BarClass);
		if (SkillBar)
		{
			SkillBar->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (UOverlaySlot* OverlaySlot = RootOverlay->AddChildToOverlay(SkillBar))
			{
				// 屏幕下方居中：与任何固定分辨率解耦，随视口宽度自适应居中。
				OverlaySlot->SetHorizontalAlignment(HAlign_Center);
				OverlaySlot->SetVerticalAlignment(VAlign_Bottom);
				OverlaySlot->SetPadding(FMargin(0.f, 0.f, 0.f, 24.f));
			}
			if (PendingSkills)
			{
				SkillBar->BindToSkillComponent(PendingSkills);
			}
		}
	}
}

void UNHRPGHUDWidget::BindToAttributeComponent(UNHRPGAttributeComponent* InAttributes)
{
	PendingAttributes = InAttributes;
	if (AttributeBars)
	{
		AttributeBars->BindToAttributeComponent(InAttributes);
	}
}

void UNHRPGHUDWidget::BindToSkillComponent(UNHRPGSkillComponent* InSkills)
{
	PendingSkills = InSkills;
	if (SkillBar)
	{
		SkillBar->BindToSkillComponent(InSkills);
	}
}
