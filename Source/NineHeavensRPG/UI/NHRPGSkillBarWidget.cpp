#include "UI/NHRPGSkillBarWidget.h"
#include "Skills/NHRPGSkillComponent.h"
#include "UI/NHRPGUIHelpers.h"

namespace
{
	// 槽位 0 = 普通攻击（CombatComponent，LMB）；槽位 1..4 = 技能组件槽位 0..3（数字键 1..4）。
	constexpr int32 NHRPGSkillBarSlotCount = 5;
	constexpr int32 NHRPGSkillBarFirstSkillIndex = 0;
}

void UNHRPGSkillBarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UNHRPGSkillBarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshSkillData();
	RefreshCooldownDisplay();
}

void UNHRPGSkillBarWidget::NativeDestruct()
{
	BoundSkillComponent = nullptr;
	Super::NativeDestruct();
}

void UNHRPGSkillBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (BoundSkillComponent && !bSkillDataApplied)
	{
		// 绑定可能早于技能组件 BeginPlay（数据资产尚未加载），此时延迟重试一次读取。
		RefreshSkillData();
	}
	RefreshCooldownDisplay();
}

void UNHRPGSkillBarWidget::BindToSkillComponent(UNHRPGSkillComponent* InSkillComponent)
{
	BoundSkillComponent = InSkillComponent;
	bSkillDataApplied = false;
	RefreshSkillData();
	RefreshCooldownDisplay();
}

void UNHRPGSkillBarWidget::RefreshSkillData()
{
	if (!BoundSkillComponent || BoundSkillComponent->GetSlotCount() <= 0)
	{
		return;
	}
	for (int32 CompSlot = 0; CompSlot < 4; ++CompSlot)
	{
		const int32 BarIndex = CompSlot + 1;
		if (CompSlot >= BoundSkillComponent->GetSlotCount())
		{
			continue;
		}
		if (SkillNameTexts.IsValidIndex(BarIndex) && SkillNameTexts[BarIndex])
		{
			SkillNameTexts[BarIndex]->SetText(FText::FromString(BoundSkillComponent->GetSkillDisplayName(CompSlot)));
		}
		if (KeyHintTexts.IsValidIndex(BarIndex) && KeyHintTexts[BarIndex])
		{
			KeyHintTexts[BarIndex]->SetText(FText::FromString(BoundSkillComponent->GetSkillKeyHint(CompSlot)));
		}
		if (IconGlyphTexts.IsValidIndex(BarIndex) && IconGlyphTexts[BarIndex])
		{
			IconGlyphTexts[BarIndex]->SetText(FText::FromString(BoundSkillComponent->GetSkillIconGlyph(CompSlot)));
		}
	}
	bSkillDataApplied = true;
}

void UNHRPGSkillBarWidget::RefreshCooldownDisplay()
{
	for (int32 BarIndex = 0; BarIndex < NHRPGSkillBarSlotCount; ++BarIndex)
	{
		float Remaining = 0.f;
		if (BarIndex >= 1 && BoundSkillComponent)
		{
			Remaining = BoundSkillComponent->GetRemainingCooldown(BarIndex - 1);
		}
		const bool bCooling = Remaining > 0.05f;
		if (CooldownMasks.IsValidIndex(BarIndex) && CooldownMasks[BarIndex])
		{
			CooldownMasks[BarIndex]->SetVisibility(bCooling ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		}
		if (CooldownTexts.IsValidIndex(BarIndex) && CooldownTexts[BarIndex])
		{
			CooldownTexts[BarIndex]->SetVisibility(bCooling ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
			if (bCooling)
			{
				CooldownTexts[BarIndex]->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), Remaining)));
			}
		}
	}
}

void UNHRPGSkillBarWidget::BuildLayout()
{
	if (!WidgetTree || bLayoutBuilt)
	{
		return;
	}
	bLayoutBuilt = true;

	struct FSlotSpec
	{
		const TCHAR* Key;
		const TCHAR* Name;
		const TCHAR* Glyph;
	};

	// 兜底显示值；绑定技能组件后槽位 1..4 的名称/键位/字形会被技能组数据覆盖。
	static const FSlotSpec Slots[NHRPGSkillBarSlotCount] = {
		{ TEXT("LMB"), TEXT("普通攻击"), TEXT("攻") },
		{ TEXT("1"), TEXT("技能 1"), TEXT("壹") },
		{ TEXT("2"), TEXT("技能 2"), TEXT("贰") },
		{ TEXT("3"), TEXT("技能 3"), TEXT("叁") },
		{ TEXT("4"), TEXT("技能 4"), TEXT("肆") }
	};

	UBorder* RootPanel = NHRPGUI::MakeBorder(WidgetTree, TEXT("SkillBarRoot"), NHRPGUI::PanelSoft(), FMargin(14.f, 12.f, 14.f, 10.f));
	RootPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = RootPanel;

	UVerticalBox* RootContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SkillBarContent"));
	RootPanel->AddChild(RootContent);

	UHorizontalBox* SlotRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SkillSlotRow"));
	NHRPGUI::AddVertical(RootContent, SlotRow, FMargin(0.f, 0.f, 0.f, 0.f));

	for (int32 Index = 0; Index < NHRPGSkillBarSlotCount; ++Index)
	{
		const FSlotSpec& Spec = Slots[Index];
		const FString Prefix = FString::Printf(TEXT("SkillSlot%d"), Index);

		USizeBox* SlotSize = NHRPGUI::MakeSizeBox(WidgetTree, FName(*(Prefix + TEXT("Size"))), 122.f, 106.f);
		UOverlay* CardOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName(*(Prefix + TEXT("Overlay"))));
		SlotSize->AddChild(CardOverlay);

		// 基础卡片（底层）。
		UBorder* Card = NHRPGUI::MakeBorder(WidgetTree, FName(*(Prefix + TEXT("Card"))), NHRPGUI::SlotDark(), FMargin(9.f, 6.f, 9.f, 7.f));
		Card->SetVisibility(ESlateVisibility::HitTestInvisible);
		NHRPGUI::AddOverlay(CardOverlay, Card, HAlign_Fill, VAlign_Fill);

		UVerticalBox* CardContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName(*(Prefix + TEXT("Content"))));
		Card->AddChild(CardContent);

		// 顶部：键位提示（左） + “已接入”标记（右）。
		UHorizontalBox* TopRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(*(Prefix + TEXT("TopRow"))));
		NHRPGUI::AddVertical(CardContent, TopRow, FMargin(0.f, 0.f, 0.f, 1.f));
		UTextBlock* KeyText = NHRPGUI::MakeText(WidgetTree, FName(*(Prefix + TEXT("KeyHint"))), Spec.Key, 14.f, NHRPGUI::Gold(), true);
		KeyHintTexts.Add(KeyText);
		NHRPGUI::AddHorizontal(TopRow, KeyText);
		NHRPGUI::AddHorizontal(TopRow, NHRPGUI::MakeSpacer(WidgetTree, FName(*(Prefix + TEXT("TagSpacer")))), true);
		UTextBlock* ImplementedTag = NHRPGUI::MakeText(WidgetTree, FName(*(Prefix + TEXT("PlaceholderTag"))), TEXT("已接入"), 11.5f, NHRPGUI::Gold(), false);
		NHRPGUI::AddHorizontal(TopRow, ImplementedTag);

		// 中部：独立图标占位（统一文字图标风格）。
		UHorizontalBox* IconRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(*(Prefix + TEXT("IconRow"))));
		NHRPGUI::AddVertical(CardContent, IconRow, FMargin(0.f, 1.f, 0.f, 2.f), HAlign_Fill);
		USizeBox* IconSize = NHRPGUI::MakeSizeBox(WidgetTree, FName(*(Prefix + TEXT("IconSize"))), 42.f, 42.f);
		UBorder* IconTile = NHRPGUI::MakeBorder(WidgetTree, FName(*(Prefix + TEXT("IconTile"))), NHRPGUI::IconDark(), FMargin(0.f));
		IconTile->SetVisibility(ESlateVisibility::HitTestInvisible);
		IconTile->SetHorizontalAlignment(HAlign_Center);
		IconTile->SetVerticalAlignment(VAlign_Center);
		UTextBlock* GlyphText = NHRPGUI::MakeText(WidgetTree, FName(*(Prefix + TEXT("IconGlyph"))), Spec.Glyph, 27.f, NHRPGUI::Gold(), true);
		IconGlyphTexts.Add(GlyphText);
		IconTile->AddChild(GlyphText);
		IconSize->AddChild(IconTile);
		NHRPGUI::AddHorizontal(IconRow, IconSize, false, FMargin(0.f), HAlign_Center);

		// 底部：技能名称显示区（居中）。
		UHorizontalBox* NameRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(*(Prefix + TEXT("NameRow"))));
		NHRPGUI::AddVertical(CardContent, NameRow, FMargin(0.f, 0.f, 0.f, 0.f), HAlign_Fill);
		UTextBlock* NameText = NHRPGUI::MakeText(WidgetTree, FName(*(Prefix + TEXT("Name"))), Spec.Name, 16.f, NHRPGUI::TextPrimary(), true);
		SkillNameTexts.Add(NameText);
		NHRPGUI::AddHorizontal(NameRow, NameText, false, FMargin(0.f), HAlign_Center);

		// 冷却遮罩：位于卡片之上、读秒文字之下，初始隐藏。
		UBorder* Mask = NHRPGUI::MakeBorder(WidgetTree, FName(*(Prefix + TEXT("CooldownMask"))), FLinearColor(0.008f, 0.016f, 0.024f, 0.78f), FMargin(0.f));
		Mask->SetVisibility(ESlateVisibility::Hidden);
		NHRPGUI::AddOverlay(CardOverlay, Mask, HAlign_Fill, VAlign_Fill);
		CooldownMasks.Add(Mask);

		// 冷却读秒文字（例如 "2.8"），初始隐藏。
		UTextBlock* CooldownText = NHRPGUI::MakeText(WidgetTree, FName(*(Prefix + TEXT("CooldownText"))), TEXT("0.0"), 24.f, NHRPGUI::TextPrimary(), true);
		CooldownText->SetVisibility(ESlateVisibility::Hidden);
		NHRPGUI::AddOverlay(CardOverlay, CooldownText, HAlign_Center, VAlign_Center);
		CooldownTexts.Add(CooldownText);

		// 槽位间距通过右侧 Padding 留白，保持 5 个槽位等宽并水平排列。
		NHRPGUI::AddHorizontal(SlotRow, SlotSize, false, FMargin(0.f, 0.f, 10.f, 0.f));
	}

	UHorizontalBox* NoteRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SkillBarNoteRow"));
	NHRPGUI::AddVertical(RootContent, NoteRow, FMargin(0.f, 8.f, 0.f, 0.f), HAlign_Fill);
	UTextBlock* NoteText = NHRPGUI::MakeText(WidgetTree, TEXT("SkillBarNoteText"), TEXT("普通攻击：鼠标左键 · 技能：1 / 2 / 3 / 4（冷却中显示剩余秒数）"), 13.f, NHRPGUI::TextMuted(), false);
	NHRPGUI::AddHorizontal(NoteRow, NoteText, false, FMargin(0.f), HAlign_Center);
}
