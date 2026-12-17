#include "UI/NHRPGDummyHealthBarWidget.h"
#include "UI/NHRPGUIHelpers.h"

void UNHRPGDummyHealthBarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
	RefreshAll();
}

void UNHRPGDummyHealthBarWidget::NativeDestruct()
{
	UnbindFromAttributeComponent();
	Super::NativeDestruct();
}

void UNHRPGDummyHealthBarWidget::BuildLayout()
{
	if (!WidgetTree || bLayoutBuilt)
	{
		return;
	}
	bLayoutBuilt = true;

	USizeBox* RootSize = NHRPGUI::MakeSizeBox(WidgetTree, TEXT("DummyHealthBarSize"), 330.f, 0.f);
	RootSize->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = RootSize;

	UBorder* Panel = NHRPGUI::MakeBorder(WidgetTree, TEXT("DummyHealthPanel"), FLinearColor(0.016f, 0.028f, 0.040f, 0.90f), FMargin(12.f, 7.f, 12.f, 8.f));
	Panel->SetVisibility(ESlateVisibility::HitTestInvisible);
	RootSize->AddChild(Panel);

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DummyHealthContent"));
	Panel->AddChild(Content);

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("DummyTitleRow"));
	NHRPGUI::AddVertical(Content, TitleRow, FMargin(0.f, 0.f, 0.f, 5.f));
	TitleText = NHRPGUI::MakeText(WidgetTree, TEXT("DummyTitleText"), TEXT("训练木桩"), 16.f, NHRPGUI::Gold(), true);
	NHRPGUI::AddHorizontal(TitleRow, TitleText);
	NHRPGUI::AddHorizontal(TitleRow, NHRPGUI::MakeSpacer(WidgetTree, TEXT("DummyTitleSpacer")), true);
	HealthText = NHRPGUI::MakeText(WidgetTree, TEXT("DummyHealthValueText"), TEXT("-- / --"), 16.f, NHRPGUI::TextPrimary(), true);
	NHRPGUI::AddHorizontal(TitleRow, HealthText);

	USizeBox* BarBox = NHRPGUI::MakeSizeBox(WidgetTree, TEXT("DummyHealthBarBox"), 0.f, 11.f);
	HealthBar = NHRPGUI::MakeProgressBar(WidgetTree, TEXT("DummyHealthBar"), NHRPGUI::HealthRed());
	BarBox->AddChild(HealthBar);
	NHRPGUI::AddVertical(Content, BarBox, FMargin(0.f, 0.f, 0.f, 0.f));

	DeadText = NHRPGUI::MakeText(WidgetTree, TEXT("DummyDeadText"), TEXT("已击败 · 等待重置"), 12.5f, NHRPGUI::GoldSoft(), false);
	DeadText->SetVisibility(ESlateVisibility::Collapsed);
	NHRPGUI::AddVertical(Content, DeadText, FMargin(0.f, 5.f, 0.f, 0.f));
}

void UNHRPGDummyHealthBarWidget::BindToAttributeComponent(UNHRPGAttributeComponent* InAttributes)
{
	if (BoundAttributes == InAttributes)
	{
		RefreshAll();
		return;
	}

	UnbindFromAttributeComponent();
	BoundAttributes = InAttributes;
	if (BoundAttributes)
	{
		BoundAttributes->OnHealthChanged.AddUniqueDynamic(this, &UNHRPGDummyHealthBarWidget::HandleHealthChanged);
		BoundAttributes->OnDied.AddUniqueDynamic(this, &UNHRPGDummyHealthBarWidget::HandleDied);
	}
	RefreshAll();
}

void UNHRPGDummyHealthBarWidget::UnbindFromAttributeComponent()
{
	if (BoundAttributes)
	{
		BoundAttributes->OnHealthChanged.RemoveDynamic(this, &UNHRPGDummyHealthBarWidget::HandleHealthChanged);
		BoundAttributes->OnDied.RemoveDynamic(this, &UNHRPGDummyHealthBarWidget::HandleDied);
	}
	BoundAttributes = nullptr;
}

void UNHRPGDummyHealthBarWidget::RefreshAll()
{
	if (!BoundAttributes)
	{
		UpdateDisplay(0.f, 0.f, false);
		return;
	}
	UpdateDisplay(BoundAttributes->Health, BoundAttributes->MaxHealth, BoundAttributes->IsDead());
}

void UNHRPGDummyHealthBarWidget::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
	UpdateDisplay(CurrentHealth, MaxHealth, CurrentHealth <= 0.f);
}

void UNHRPGDummyHealthBarWidget::HandleDied(UNHRPGAttributeComponent* DeadComponent)
{
	if (DeadComponent != BoundAttributes)
	{
		return;
	}
	UpdateDisplay(0.f, BoundAttributes ? BoundAttributes->MaxHealth : 0.f, true);
}

void UNHRPGDummyHealthBarWidget::UpdateDisplay(float CurrentHealth, float MaxHealth, bool bDead)
{
	if (HealthText)
	{
		HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"), *FormatValue(CurrentHealth), *FormatValue(MaxHealth))));
	}
	if (HealthBar)
	{
		HealthBar->SetPercent(ClampPercent(MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f));
	}
	if (DeadText)
	{
		DeadText->SetVisibility(bDead ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

FString UNHRPGDummyHealthBarWidget::FormatValue(float Value)
{
	if (!FMath::IsFinite(Value))
	{
		return TEXT("0");
	}
	if (FMath::IsNearlyEqual(Value, FMath::RoundToFloat(Value), 0.05f))
	{
		return FString::FromInt(FMath::RoundToInt(Value));
	}
	return FString::Printf(TEXT("%.1f"), Value);
}

float UNHRPGDummyHealthBarWidget::ClampPercent(float Percent)
{
	return FMath::IsFinite(Percent) ? FMath::Clamp(Percent, 0.f, 1.f) : 0.f;
}
