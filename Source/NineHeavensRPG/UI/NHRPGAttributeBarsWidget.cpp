#include "UI/NHRPGAttributeBarsWidget.h"
#include "UI/NHRPGUIHelpers.h"

void UNHRPGAttributeBarsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
	RefreshAll();
}

void UNHRPGAttributeBarsWidget::NativeDestruct()
{
	UnbindFromAttributeComponent();
	Super::NativeDestruct();
}

void UNHRPGAttributeBarsWidget::BuildLayout()
{
	if (!WidgetTree || bLayoutBuilt)
	{
		return;
	}
	bLayoutBuilt = true;

	// 根节点只约束逻辑宽度，高度由内容自然撑开；在 HUD Overlay 中锚定到左上角。
	USizeBox* RootSize = NHRPGUI::MakeSizeBox(WidgetTree, TEXT("AttributePanelSize"), 500.f, 0.f);
	RootSize->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = RootSize;

	UBorder* Panel = NHRPGUI::MakeBorder(WidgetTree, TEXT("AttributePanel"), NHRPGUI::PanelDark(), FMargin(22.f, 16.f, 22.f, 18.f));
	Panel->SetVisibility(ESlateVisibility::HitTestInvisible);
	RootSize->AddChild(Panel);

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("AttributePanelContent"));
	Panel->AddChild(Content);

	// 标题行：游戏名 + 当前等级。
	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HeaderRow"));
	NHRPGUI::AddVertical(Content, HeaderRow, FMargin(0.f, 0.f, 0.f, 4.f));
	NHRPGUI::AddHorizontal(HeaderRow, NHRPGUI::MakeText(WidgetTree, TEXT("TitleText"), TEXT("九霄传奇 · 角色状态"), 18.f, NHRPGUI::Gold(), true));
	NHRPGUI::AddHorizontal(HeaderRow, NHRPGUI::MakeSpacer(WidgetTree, TEXT("HeaderSpacer")), true);
	LevelText = NHRPGUI::MakeText(WidgetTree, TEXT("LevelText"), TEXT("等级 --"), 24.f, NHRPGUI::TextPrimary(), true);
	NHRPGUI::AddHorizontal(HeaderRow, LevelText);

	// 第二行：境界 + 当前经验 / 升级所需经验。
	UHorizontalBox* ProgressRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("RealmExperienceRow"));
	RealmText = NHRPGUI::MakeText(WidgetTree, TEXT("RealmText"), TEXT("境界  --"), 17.f, NHRPGUI::GoldSoft(), false);
	ExperienceText = NHRPGUI::MakeText(WidgetTree, TEXT("ExperienceText"), TEXT("经验  -- / --"), 17.f, NHRPGUI::TextMuted(), false);
	NHRPGUI::AddHorizontal(ProgressRow, RealmText);
	NHRPGUI::AddHorizontal(ProgressRow, NHRPGUI::MakeSpacer(WidgetTree, TEXT("RealmExperienceSpacer")), true);
	NHRPGUI::AddHorizontal(ProgressRow, ExperienceText);
	NHRPGUI::AddVertical(Content, ProgressRow, FMargin(0.f, 0.f, 0.f, 0.f));

	// 暖金色细分隔线。
	NHRPGUI::AddVertical(Content, NHRPGUI::MakeHairline(WidgetTree, TEXT("HeaderDivider"), NHRPGUI::Hairline(), 1.f), FMargin(0.f, 10.f, 0.f, 10.f));

	auto AddStatRow = [this, Content](FName Prefix, const FString& Label, const FLinearColor& LabelColor, const FLinearColor& BarColor, TObjectPtr<UTextBlock>& OutValue, TObjectPtr<UProgressBar>& OutBar)
	{
		const FString P = Prefix.ToString();

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(*(P + TEXT("Row"))));
		NHRPGUI::AddVertical(Content, Row, FMargin(0.f, 2.f, 0.f, 0.f));
		NHRPGUI::AddHorizontal(Row, NHRPGUI::MakeText(WidgetTree, FName(*(P + TEXT("Label"))), Label, 17.f, LabelColor, true));
		NHRPGUI::AddHorizontal(Row, NHRPGUI::MakeSpacer(WidgetTree, FName(*(P + TEXT("Spacer")))), true);
		OutValue = NHRPGUI::MakeText(WidgetTree, FName(*(P + TEXT("ValueText"))), TEXT("-- / --"), 17.f, NHRPGUI::TextPrimary(), true);
		NHRPGUI::AddHorizontal(Row, OutValue);

		USizeBox* BarBox = NHRPGUI::MakeSizeBox(WidgetTree, FName(*(P + TEXT("BarBox"))), 0.f, 14.f);
		OutBar = NHRPGUI::MakeProgressBar(WidgetTree, FName(*(P + TEXT("Bar"))), BarColor);
		BarBox->AddChild(OutBar);
		NHRPGUI::AddVertical(Content, BarBox, FMargin(0.f, 5.f, 0.f, 7.f));
	};

	AddStatRow(TEXT("Health"), TEXT("生命"), FLinearColor(0.94f, 0.76f, 0.75f, 1.f), NHRPGUI::HealthRed(), HealthText, HealthBar);
	AddStatRow(TEXT("Mana"), TEXT("法力"), FLinearColor(0.72f, 0.82f, 0.96f, 1.f), NHRPGUI::ManaBlue(), ManaText, ManaBar);
	AddStatRow(TEXT("Stamina"), TEXT("体力"), FLinearColor(0.73f, 0.90f, 0.80f, 1.f), NHRPGUI::StaminaGreen(), StaminaText, StaminaBar);
}

void UNHRPGAttributeBarsWidget::BindToAttributeComponent(UNHRPGAttributeComponent* InAttributes)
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
		// 只注册动态委托，不创建每帧 Tick；事件触发时直接写入对应文本/进度条。
		BoundAttributes->OnHealthChanged.AddUniqueDynamic(this, &UNHRPGAttributeBarsWidget::HandleHealthChanged);
		BoundAttributes->OnManaChanged.AddUniqueDynamic(this, &UNHRPGAttributeBarsWidget::HandleManaChanged);
		BoundAttributes->OnStaminaChanged.AddUniqueDynamic(this, &UNHRPGAttributeBarsWidget::HandleStaminaChanged);
		BoundAttributes->OnExperienceChanged.AddUniqueDynamic(this, &UNHRPGAttributeBarsWidget::HandleExperienceChanged);
		BoundAttributes->OnLevelUp.AddUniqueDynamic(this, &UNHRPGAttributeBarsWidget::HandleLevelUp);
		BoundAttributes->OnCultivationRealmChanged.AddUniqueDynamic(this, &UNHRPGAttributeBarsWidget::HandleCultivationRealmChanged);
	}

	// 绑定后先读取一次完整快照（初始值），之后的每次变化都由委托驱动。
	RefreshAll();
}

void UNHRPGAttributeBarsWidget::UnbindFromAttributeComponent()
{
	if (BoundAttributes)
	{
		BoundAttributes->OnHealthChanged.RemoveDynamic(this, &UNHRPGAttributeBarsWidget::HandleHealthChanged);
		BoundAttributes->OnManaChanged.RemoveDynamic(this, &UNHRPGAttributeBarsWidget::HandleManaChanged);
		BoundAttributes->OnStaminaChanged.RemoveDynamic(this, &UNHRPGAttributeBarsWidget::HandleStaminaChanged);
		BoundAttributes->OnExperienceChanged.RemoveDynamic(this, &UNHRPGAttributeBarsWidget::HandleExperienceChanged);
		BoundAttributes->OnLevelUp.RemoveDynamic(this, &UNHRPGAttributeBarsWidget::HandleLevelUp);
		BoundAttributes->OnCultivationRealmChanged.RemoveDynamic(this, &UNHRPGAttributeBarsWidget::HandleCultivationRealmChanged);
	}
	BoundAttributes = nullptr;
}

void UNHRPGAttributeBarsWidget::RefreshAll()
{
	if (!LevelText || !RealmText || !ExperienceText || !HealthText || !ManaText || !StaminaText || !HealthBar || !ManaBar || !StaminaBar)
	{
		return;
	}

	if (!BoundAttributes)
	{
		LevelText->SetText(FText::FromString(TEXT("等级 --")));
		RealmText->SetText(FText::FromString(TEXT("境界  --")));
		ExperienceText->SetText(FText::FromString(TEXT("经验  -- / --")));
		HealthText->SetText(FText::FromString(TEXT("-- / --")));
		ManaText->SetText(FText::FromString(TEXT("-- / --")));
		StaminaText->SetText(FText::FromString(TEXT("-- / --")));
		HealthBar->SetPercent(0.f);
		ManaBar->SetPercent(0.f);
		StaminaBar->SetPercent(0.f);
		return;
	}

	LevelText->SetText(FText::FromString(FString::Printf(TEXT("等级 %d"), BoundAttributes->Level)));
	RealmText->SetText(FText::FromString(FString::Printf(TEXT("境界  %s"), *GetRealmDisplayName(BoundAttributes->CultivationRealm))));
	ExperienceText->SetText(FText::FromString(FString::Printf(TEXT("经验  %d / %d"), BoundAttributes->Experience, BoundAttributes->GetExperienceToNextLevel())));
	HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"), *FormatValue(BoundAttributes->Health), *FormatValue(BoundAttributes->MaxHealth))));
	ManaText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"), *FormatValue(BoundAttributes->Mana), *FormatValue(BoundAttributes->MaxMana))));
	StaminaText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"), *FormatValue(BoundAttributes->Stamina), *FormatValue(BoundAttributes->MaxStamina))));
	HealthBar->SetPercent(ClampPercent(BoundAttributes->GetHealthPercent()));
	ManaBar->SetPercent(ClampPercent(BoundAttributes->GetManaPercent()));
	StaminaBar->SetPercent(ClampPercent(BoundAttributes->GetStaminaPercent()));
}

void UNHRPGAttributeBarsWidget::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (HealthText)
	{
		HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"), *FormatValue(CurrentHealth), *FormatValue(MaxHealth))));
	}
	if (HealthBar)
	{
		HealthBar->SetPercent(ClampPercent(MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f));
	}
}

void UNHRPGAttributeBarsWidget::HandleManaChanged(float CurrentMana, float MaxMana)
{
	if (ManaText)
	{
		ManaText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"), *FormatValue(CurrentMana), *FormatValue(MaxMana))));
	}
	if (ManaBar)
	{
		ManaBar->SetPercent(ClampPercent(MaxMana > 0.f ? CurrentMana / MaxMana : 0.f));
	}
}

void UNHRPGAttributeBarsWidget::HandleStaminaChanged(float CurrentStamina, float MaxStamina)
{
	if (StaminaText)
	{
		StaminaText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"), *FormatValue(CurrentStamina), *FormatValue(MaxStamina))));
	}
	if (StaminaBar)
	{
		StaminaBar->SetPercent(ClampPercent(MaxStamina > 0.f ? CurrentStamina / MaxStamina : 0.f));
	}
}

void UNHRPGAttributeBarsWidget::HandleExperienceChanged(int32 CurrentExperience, int32 RequiredExperience)
{
	if (ExperienceText)
	{
		ExperienceText->SetText(FText::FromString(FString::Printf(TEXT("经验  %d / %d"), CurrentExperience, FMath::Max(1, RequiredExperience))));
	}
}

void UNHRPGAttributeBarsWidget::HandleLevelUp(int32 NewLevel)
{
	if (LevelText)
	{
		LevelText->SetText(FText::FromString(FString::Printf(TEXT("等级 %d"), NewLevel)));
	}
}

void UNHRPGAttributeBarsWidget::HandleCultivationRealmChanged(ENHRPGCultivationRealm NewRealm)
{
	if (RealmText)
	{
		RealmText->SetText(FText::FromString(FString::Printf(TEXT("境界  %s"), *GetRealmDisplayName(NewRealm))));
	}
}

FString UNHRPGAttributeBarsWidget::FormatValue(float Value)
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

FString UNHRPGAttributeBarsWidget::GetRealmDisplayName(ENHRPGCultivationRealm Realm)
{
	switch (Realm)
	{
	case ENHRPGCultivationRealm::QiRefining: return TEXT("炼气境");
	case ENHRPGCultivationRealm::FoundationEstablishment: return TEXT("筑基境");
	case ENHRPGCultivationRealm::GoldenCore: return TEXT("金丹境");
	case ENHRPGCultivationRealm::NascentSoul: return TEXT("元婴境");
	case ENHRPGCultivationRealm::SpiritTransformation: return TEXT("化神境");
	default: return TEXT("未知境界");
	}
}

float UNHRPGAttributeBarsWidget::ClampPercent(float Percent)
{
	return FMath::IsFinite(Percent) ? FMath::Clamp(Percent, 0.f, 1.f) : 0.f;
}
