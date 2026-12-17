#include "Systems/NHRPGPlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/NHRPGCombatComponent.h"
#include "Components/Button.h"
#include "Components/NHRPGAttributeComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NineHeavensRPG.h"
#include "Skills/NHRPGSkillComponent.h"

namespace
{
	constexpr int32 NHRPGHUDZOrder = 0;
	constexpr int32 NHRPGPauseMenuZOrder = 100;
}

ANHRPGPlayerController::ANHRPGPlayerController()
{
	// 暂停菜单打开后世界被 SetPause(true) 暂停；控制器仍需处理 Esc 等输入。
	bShouldPerformFullTickWhenPaused = true;

	// 默认使用 C++ 原生控件；BP_ThirdPersonPlayerController 的默认值会覆盖为 WBP_ 蓝图子类。
	HUDWidgetClass = UNHRPGHUDWidget::StaticClass();
	PauseMenuWidgetClass = UNHRPGPauseMenuWidget::StaticClass();
}

void ANHRPGPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// 项目专属战斗输入：仅在本控制器注册一次；不修改官方 IMC_Default。
	if (IsLocalPlayerController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			if (CombatMappingContext)
			{
				Subsystem->AddMappingContext(CombatMappingContext, 0);
			}
		}

		if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
		{
			if (BasicAttackAction)
			{
				// 只绑定 Started：一次按下只发出一个攻击请求；按住或连续点击仍由组件冷却门控拦截。
				EnhancedInput->BindAction(BasicAttackAction, ETriggerEvent::Started, this, &ANHRPGPlayerController::HandleBasicAttackInput);
			}
			if (SkillActions.IsValidIndex(0) && SkillActions[0])
			{
				EnhancedInput->BindAction(SkillActions[0], ETriggerEvent::Started, this, &ANHRPGPlayerController::HandleSkill1Input);
			}
			if (SkillActions.IsValidIndex(1) && SkillActions[1])
			{
				EnhancedInput->BindAction(SkillActions[1], ETriggerEvent::Started, this, &ANHRPGPlayerController::HandleSkill2Input);
			}
			if (SkillActions.IsValidIndex(2) && SkillActions[2])
			{
				EnhancedInput->BindAction(SkillActions[2], ETriggerEvent::Started, this, &ANHRPGPlayerController::HandleSkill3Input);
			}
			if (SkillActions.IsValidIndex(3) && SkillActions[3])
			{
				EnhancedInput->BindAction(SkillActions[3], ETriggerEvent::Started, this, &ANHRPGPlayerController::HandleSkill4Input);
			}
		}
	}

	if (InputComponent)
	{
		// 现有 Enhanced Input 资产不含暂停动作，因此用最小化的按键绑定处理 Esc；
		// bExecuteWhenPaused 保证菜单打开（世界暂停）时仍可再次按 Esc 关闭。
		FInputKeyBinding& PauseBinding = InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANHRPGPlayerController::HandlePauseInput);
		PauseBinding.bExecuteWhenPaused = true;
	}
}

void ANHRPGPlayerController::BeginPlay()
{
	Super::BeginPlay();
	bHasBegunPlay = true;
	ApplyCameraPitchLimits();

	if (IsLocalPlayerController())
	{
		EnsureUI();
		RefreshHUDBinding();
	}
}

void ANHRPGPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ApplyCameraPitchLimits();

	if (bHasBegunPlay && IsLocalPlayerController())
	{
		// 重新 Possess / 重生时复用已有 HUD 与暂停菜单，只重新绑定新 Pawn 的属性组件。
		EnsureUI();
		RefreshHUDBinding();
	}
}

void ANHRPGPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PauseMenuWidget)
	{
		PauseMenuWidget->OnResumeRequested.RemoveDynamic(this, &ANHRPGPlayerController::HandleResumeRequested);
		PauseMenuWidget->OnQuitRequested.RemoveDynamic(this, &ANHRPGPlayerController::HandleQuitRequested);
		PauseMenuWidget->RemoveFromParent();
		PauseMenuWidget = nullptr;
	}

	if (HUDWidget)
	{
		HUDWidget->RemoveFromParent();
		HUDWidget = nullptr;
	}

	bPauseMenuOpen = false;
	Super::EndPlay(EndPlayReason);
}

void ANHRPGPlayerController::EnsureUI()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	EnsureHUD();
	EnsurePauseMenu();
}

void ANHRPGPlayerController::EnsureHUD()
{
	if (IsValid(HUDWidget))
	{
		return;
	}

	UClass* WidgetClass = HUDWidgetClass ? HUDWidgetClass.Get() : UNHRPGHUDWidget::StaticClass();
	HUDWidget = CreateWidget<UNHRPGHUDWidget>(this, WidgetClass);
	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		HUDWidget->AddToViewport(NHRPGHUDZOrder);
		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG HUD created: %s"), *GetNameSafe(HUDWidget->GetClass()));
	}
	else
	{
		UE_LOG(LogNineHeavensRPG, Error, TEXT("Failed to create NHRPG HUD widget."));
	}
}

void ANHRPGPlayerController::EnsurePauseMenu()
{
	if (IsValid(PauseMenuWidget))
	{
		return;
	}

	UClass* MenuClass = PauseMenuWidgetClass ? PauseMenuWidgetClass.Get() : UNHRPGPauseMenuWidget::StaticClass();
	PauseMenuWidget = CreateWidget<UNHRPGPauseMenuWidget>(this, MenuClass);
	if (PauseMenuWidget)
	{
		PauseMenuWidget->OnResumeRequested.AddUniqueDynamic(this, &ANHRPGPlayerController::HandleResumeRequested);
		PauseMenuWidget->OnQuitRequested.AddUniqueDynamic(this, &ANHRPGPlayerController::HandleQuitRequested);
		PauseMenuWidget->AddToViewport(NHRPGPauseMenuZOrder);
		PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG pause menu created (hidden): %s"), *GetNameSafe(PauseMenuWidget->GetClass()));
	}
	else
	{
		UE_LOG(LogNineHeavensRPG, Error, TEXT("Failed to create NHRPG pause menu widget."));
	}
}

void ANHRPGPlayerController::RefreshHUDBinding()
{
	if (!HUDWidget)
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();
	UNHRPGAttributeComponent* Attributes = ControlledPawn ? ControlledPawn->FindComponentByClass<UNHRPGAttributeComponent>() : nullptr;
	UNHRPGSkillComponent* Skills = ControlledPawn ? ControlledPawn->FindComponentByClass<UNHRPGSkillComponent>() : nullptr;

	HUDWidget->BindToAttributeComponent(Attributes);
	HUDWidget->BindToSkillComponent(Skills);
}

void ANHRPGPlayerController::HandlePauseInput()
{
	TogglePauseMenu();
}

void ANHRPGPlayerController::HandleBasicAttackInput()
{
	// 暂停菜单打开或世界暂停时，客户端输入不触发任何攻击。
	if (bPauseMenuOpen || IsPaused())
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}

	if (UNHRPGCombatComponent* CombatComp = ControlledPawn->FindComponentByClass<UNHRPGCombatComponent>())
	{
		CombatComp->TryBasicAttack();
	}
}

void ANHRPGPlayerController::HandleSkill1Input() { HandleSkillInput(0); }
void ANHRPGPlayerController::HandleSkill2Input() { HandleSkillInput(1); }
void ANHRPGPlayerController::HandleSkill3Input() { HandleSkillInput(2); }
void ANHRPGPlayerController::HandleSkill4Input() { HandleSkillInput(3); }

void ANHRPGPlayerController::HandleSkillInput(int32 SlotIndex)
{
	// 暂停菜单打开或世界暂停时技能输入无效；死亡/冷却/灵力等由技能组件统一校验。
	if (bPauseMenuOpen || IsPaused())
	{
		return;
	}
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}
	if (UNHRPGSkillComponent* SkillComp = ControlledPawn->FindComponentByClass<UNHRPGSkillComponent>())
	{
		SkillComp->TryCastSkill(SlotIndex);
	}
}

void ANHRPGPlayerController::TogglePauseMenu()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	EnsureUI();
	if (!PauseMenuWidget)
	{
		return;
	}

	if (bPauseMenuOpen)
	{
		ClosePauseMenu();
	}
	else
	{
		OpenPauseMenu();
	}
}

void ANHRPGPlayerController::OpenPauseMenu()
{
	if (!PauseMenuWidget || bPauseMenuOpen)
	{
		return;
	}

	bPauseMenuOpen = true;
	PauseMenuWidget->SetVisibility(ESlateVisibility::Visible);

	// 暂停世界，并切换为可交互的光标模式；HUD 与暂停菜单继续显示。
	SetPause(true);
	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
	SetInputMode(InputMode);

	if (PauseMenuWidget->ContinueButton)
	{
		PauseMenuWidget->ContinueButton->SetKeyboardFocus();
	}

	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG pause menu opened; game paused."));
}

void ANHRPGPlayerController::ClosePauseMenu()
{
	if (!bPauseMenuOpen)
	{
		return;
	}

	bPauseMenuOpen = false;

	if (PauseMenuWidget)
	{
		PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 恢复游戏输入：隐藏光标、回到 GameOnly 输入模式并解除暂停。
	bShowMouseCursor = false;
	FInputModeGameOnly GameOnly;
	SetInputMode(GameOnly);
	SetPause(false);

	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG pause menu closed; game resumed."));
}

void ANHRPGPlayerController::HandleResumeRequested()
{
	ClosePauseMenu();
}

void ANHRPGPlayerController::HandleQuitRequested()
{
	QuitGameFromPauseMenu();
}

void ANHRPGPlayerController::QuitGameFromPauseMenu()
{
	// 先恢复输入/解除暂停，再请求退出；PIE 中 QuitGame 只结束当前 PIE 会话，不会关闭编辑器。
	ClosePauseMenu();
	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG quit requested from pause menu."));
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void ANHRPGPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// 保证 PlayerCameraManager 始终使用设计期/运行期配置的俯仰范围。
	ApplyCameraPitchLimits();

	// 在输入处理之后再做一次控制旋转钳制，确保任何输入来源都不能越过镜头俯仰限制。
	// 注意：引擎 ProcessViewRotation 会把负俯仰表示为 0..360（例如 -65° 存为 295°），
	// 因此必须使用 ClampAngle 而不是普通 Clamp，否则向下视角会被错误钳到上限。
	FRotator CurrentControlRotation = GetControlRotation();
	const float ClampedPitch = FMath::ClampAngle(CurrentControlRotation.Pitch, MinCameraPitch, MaxCameraPitch);
	if (!FMath::IsNearlyEqual(CurrentControlRotation.Pitch, ClampedPitch, 0.01f))
	{
		CurrentControlRotation.Pitch = ClampedPitch;
		SetControlRotation(CurrentControlRotation);
	}
}

void ANHRPGPlayerController::SetCameraPitchLimits(float NewMinPitch, float NewMaxPitch)
{
	float Lower = FMath::Clamp(NewMinPitch, -85.f, 85.f);
	float Upper = FMath::Clamp(NewMaxPitch, -85.f, 85.f);
	if (Lower > Upper)
	{
		Swap(Lower, Upper);
	}

	MinCameraPitch = Lower;
	MaxCameraPitch = Upper;
	ApplyCameraPitchLimits();
}

void ANHRPGPlayerController::ApplyCameraPitchLimits()
{
	MinCameraPitch = FMath::Clamp(MinCameraPitch, -85.f, 85.f);
	MaxCameraPitch = FMath::Clamp(MaxCameraPitch, -85.f, 85.f);
	if (MinCameraPitch > MaxCameraPitch)
	{
		Swap(MinCameraPitch, MaxCameraPitch);
	}

	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = MinCameraPitch;
		PlayerCameraManager->ViewPitchMax = MaxCameraPitch;
	}
}
