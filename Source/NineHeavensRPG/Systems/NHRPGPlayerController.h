// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Systems/ThirdPersonPlayerController.h"
#include "UI/NHRPGHUDWidget.h"
#include "UI/NHRPGPauseMenuWidget.h"
#include "NHRPGPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * 《九霄传奇》玩家控制器。
 *
 * 继承官方模板的 ATP_ThirdPersonPlayerController：
 *  - 复用其 Enhanced Input Mapping Context 注册逻辑（每个本地玩家只注册一次）
 *  - 增加可配置的镜头俯仰限制（默认 [-65°, 60°]），同时写入 PlayerCameraManager 并在 PlayerTick 中钳制
 * 同时是 UI 的唯一所有者：创建 HUD 与暂停菜单、绑定当前 Pawn 的属性组件、管理暂停 / 鼠标 / 输入模式。
 * 不修改默认 Pawn、不重复 Possess、不新增 Enhanced Input 映射上下文。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API ANHRPGPlayerController : public ATP_ThirdPersonPlayerController
{
	GENERATED_BODY()

public:
	ANHRPGPlayerController();

	/** 镜头最低俯仰角（度），负值表示向下看；范围 [-85, 85]。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera", meta=(ClampMin="-85.0", ClampMax="85.0"))
	float MinCameraPitch = -65.f;

	/** 镜头最高俯仰角（度），正值表示向上看；范围 [-85, 85]。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera", meta=(ClampMin="-85.0", ClampMax="85.0"))
	float MaxCameraPitch = 60.f;

	/** 设置镜头俯仰限制，并在下一步立即生效；如果参数顺序反了会自动交换。 */
	UFUNCTION(BlueprintCallable, Category="Camera")
	void SetCameraPitchLimits(float NewMinPitch, float NewMaxPitch);

	// ---------- UI ----------

	/** HUD 控件类；默认 C++ 原生类，BP_ThirdPersonPlayerController 默认值中设置为 WBP_NHRPG_HUD_C。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI|HUD")
	TSubclassOf<UNHRPGHUDWidget> HUDWidgetClass;

	/** 暂停菜单控件类；默认 C++ 原生类，BP_ThirdPersonPlayerController 默认值中设置为 WBP_NHRPG_PauseMenu_C。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI|Pause")
	TSubclassOf<UNHRPGPauseMenuWidget> PauseMenuWidgetClass;

	/** 当前唯一的 HUD 实例（由本控制器创建并加入视口）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD")
	TObjectPtr<UNHRPGHUDWidget> HUDWidget;

	/** 当前唯一的暂停菜单实例（默认 Collapsed；由本控制器显示/隐藏）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|Pause")
	TObjectPtr<UNHRPGPauseMenuWidget> PauseMenuWidget;

	// ---------- 基础战斗输入（项目专属，不改官方 IMC_Default） ----------

	/** 战斗输入映射上下文 IMC_NHRPG_Combat（鼠标左键映射到 IA_Attack）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input|Combat")
	TObjectPtr<UInputMappingContext> CombatMappingContext;

	/** 基础攻击动作 IA_Attack；Started 事件仅触发一次攻击请求，按住不会绕过冷却连续结算。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input|Combat")
	TObjectPtr<UInputAction> BasicAttackAction;

	/** 四个技能动作 IA_Skill1..4（与 IMC_NHRPG_Combat 的数字键 1..4 映射）；CDO 中配置。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input|Skills")
	TArray<TObjectPtr<UInputAction>> SkillActions;

	/** 切换暂停菜单（打开时暂停游戏并切换为带鼠标的 UI 交互；关闭时恢复游戏输入）。 */
	UFUNCTION(BlueprintCallable, Category="UI|Pause")
	void TogglePauseMenu();

	/** 关闭暂停菜单并恢复游戏；若未打开则无副作用。 */
	UFUNCTION(BlueprintCallable, Category="UI|Pause")
	void ClosePauseMenu();

	UFUNCTION(BlueprintPure, Category="UI|Pause")
	bool IsPauseMenuOpen() const { return bPauseMenuOpen; }

	UFUNCTION(BlueprintPure, Category="UI|HUD")
	UNHRPGHUDWidget* GetHUDWidget() const { return HUDWidget; }

	UFUNCTION(BlueprintPure, Category="UI|Pause")
	UNHRPGPauseMenuWidget* GetPauseMenuWidget() const { return PauseMenuWidget; }

	/** 确保 HUD 与暂停菜单已创建（单实例）；可在蓝图初始化流程中安全重复调用。 */
	UFUNCTION(BlueprintCallable, Category="UI")
	void EnsureUI();

	/** 让 HUD 重新绑定到当前 Possess 的 Pawn 的属性组件。 */
	UFUNCTION(BlueprintCallable, Category="UI|HUD")
	void RefreshHUDBinding();

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** 把 Min/MaxCameraPitch 规范化并同步到 PlayerCameraManager。 */
	void ApplyCameraPitchLimits();

	void EnsureHUD();
	void EnsurePauseMenu();
	void OpenPauseMenu();
	void HandlePauseInput();
	void HandleBasicAttackInput();
	void HandleSkillInput(int32 SlotIndex);
	void HandleSkill1Input();
	void HandleSkill2Input();
	void HandleSkill3Input();
	void HandleSkill4Input();

	UFUNCTION() void HandleResumeRequested();
	UFUNCTION() void HandleQuitRequested();

	void QuitGameFromPauseMenu();

	bool bHasBegunPlay = false;
	bool bPauseMenuOpen = false;
};
