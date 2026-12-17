#include "UI/NHRPGPauseMenuWidget.h"
#include "UI/NHRPGUIHelpers.h"

void UNHRPGPauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();

	if (ContinueButton)
	{
		ContinueButton->OnClicked.AddUniqueDynamic(this, &UNHRPGPauseMenuWidget::HandleContinueClicked);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &UNHRPGPauseMenuWidget::HandleQuitClicked);
	}
}

void UNHRPGPauseMenuWidget::BuildLayout()
{
	if (!WidgetTree || bLayoutBuilt)
	{
		return;
	}
	bLayoutBuilt = true;

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PauseMenuRootCanvas"));
	if (!RootCanvas)
	{
		return;
	}
	WidgetTree->RootWidget = RootCanvas;

	UOverlay* RootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PauseMenuRootOverlay"));
	if (!RootOverlay)
	{
		return;
	}
	RootOverlay->SetVisibility(ESlateVisibility::Visible);
	RootCanvas->AddChild(RootOverlay);
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(RootOverlay->Slot))
	{
		CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		CanvasSlot->SetOffsets(FMargin(0.f, 0.f, 0.f, 0.f));
		CanvasSlot->SetAlignment(FVector2D(0.f, 0.f));
		CanvasSlot->SetAutoSize(false);
	}

	// 全屏半透明暗化遮罩：可命中鼠标，阻止点击穿透到暂停中的游戏世界。
	UBorder* Dimmer = NHRPGUI::MakeBorder(WidgetTree, TEXT("PauseDimmer"), NHRPGUI::DimColor(), FMargin(0.f));
	Dimmer->SetVisibility(ESlateVisibility::Visible);
	NHRPGUI::AddOverlay(RootOverlay, Dimmer, HAlign_Fill, VAlign_Fill);

	// 居中菜单面板：逻辑宽度固定 440，高度随内容自适应；在大分辨率下由 DPI Scaling 等比缩放。
	USizeBox* PanelSize = NHRPGUI::MakeSizeBox(WidgetTree, TEXT("PausePanelSize"), 520.f, 0.f);
	UBorder* Panel = NHRPGUI::MakeBorder(WidgetTree, TEXT("PausePanel"), NHRPGUI::PanelDark(), FMargin(34.f, 28.f, 34.f, 24.f));
	Panel->SetVisibility(ESlateVisibility::Visible);
	PanelSize->AddChild(Panel);
	NHRPGUI::AddOverlay(RootOverlay, PanelSize, HAlign_Center, VAlign_Center);

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseContent"));
	Panel->AddChild(Content);

	// 顶部暖金装饰线（2 逻辑像素）。
	NHRPGUI::AddVertical(Content, NHRPGUI::MakeHairline(WidgetTree, TEXT("PauseTopAccent"), NHRPGUI::Gold(), 2.f), FMargin(0.f, 0.f, 0.f, 16.f));

	// 标题与副标题居中。
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PauseTitleRow"));
	UTextBlock* TitleText = NHRPGUI::MakeText(WidgetTree, TEXT("PauseTitleText"), TEXT("暂停"), 34.f, NHRPGUI::TextPrimary(), true);
	NHRPGUI::AddHorizontal(TitleRow, TitleText, false, FMargin(0.f), HAlign_Center);
	NHRPGUI::AddVertical(Content, TitleRow, FMargin(0.f, 0.f, 0.f, 2.f));

	UHorizontalBox* SubtitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PauseSubtitleRow"));
	UTextBlock* SubtitleText = NHRPGUI::MakeText(WidgetTree, TEXT("PauseSubtitleText"), TEXT("九霄传奇 · 修行暂歇"), 16.f, NHRPGUI::GoldSoft(), false);
	NHRPGUI::AddHorizontal(SubtitleRow, SubtitleText, false, FMargin(0.f), HAlign_Center);
	NHRPGUI::AddVertical(Content, SubtitleRow, FMargin(0.f, 0.f, 0.f, 12.f));

	NHRPGUI::AddVertical(Content, NHRPGUI::MakeHairline(WidgetTree, TEXT("PauseDivider"), NHRPGUI::Hairline(), 1.f), FMargin(4.f, 0.f, 4.f, 22.f));

	auto MakeMenuButton = [this](FName Name, const FString& Label, const FLinearColor& IdleColor) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		if (!Button)
		{
			return nullptr;
		}
		Button->SetVisibility(ESlateVisibility::Visible);
		Button->SetBackgroundColor(IdleColor);
		Button->SetColorAndOpacity(FLinearColor::White);
		UTextBlock* LabelText = NHRPGUI::MakeText(WidgetTree, FName(*(Name.ToString() + TEXT("Label"))), Label, 21.f, NHRPGUI::TextPrimary(), true);
		Button->AddChild(LabelText);
		return Button;
	};

	auto AddButtonRow = [this, Content](UButton* Button, FName SizeName, const FMargin& SlotPadding)
	{
		if (!Button)
		{
			return;
		}
		USizeBox* ButtonSize = NHRPGUI::MakeSizeBox(WidgetTree, SizeName, 0.f, 56.f);
		ButtonSize->AddChild(Button);
		NHRPGUI::AddVertical(Content, ButtonSize, SlotPadding, HAlign_Fill);
	};

	ContinueButton = MakeMenuButton(TEXT("ContinueButton"), TEXT("继续游戏"), NHRPGUI::ButtonIdle());
	AddButtonRow(ContinueButton, TEXT("ContinueButtonSize"), FMargin(0.f, 0.f, 0.f, 12.f));

	QuitButton = MakeMenuButton(TEXT("QuitButton"), TEXT("退出游戏"), NHRPGUI::ButtonQuitIdle());
	AddButtonRow(QuitButton, TEXT("QuitButtonSize"), FMargin(0.f, 0.f, 0.f, 0.f));

	UHorizontalBox* HintRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PauseHintRow"));
	UTextBlock* HintText = NHRPGUI::MakeText(WidgetTree, TEXT("PauseHintText"), TEXT("按 Esc 关闭并继续修行"), 14.f, NHRPGUI::TextMuted(), false);
	NHRPGUI::AddHorizontal(HintRow, HintText, false, FMargin(0.f), HAlign_Center);
	NHRPGUI::AddVertical(Content, HintRow, FMargin(0.f, 18.f, 0.f, 0.f));
}

void UNHRPGPauseMenuWidget::HandleContinueClicked()
{
	OnResumeRequested.Broadcast();
}

void UNHRPGPauseMenuWidget::HandleQuitClicked()
{
	OnQuitRequested.Broadcast();
}

void UNHRPGPauseMenuWidget::RequestResume()
{
	OnResumeRequested.Broadcast();
}

void UNHRPGPauseMenuWidget::RequestQuit()
{
	OnQuitRequested.Broadcast();
}
