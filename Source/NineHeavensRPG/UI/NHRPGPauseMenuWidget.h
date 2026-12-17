#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NHRPGPauseMenuWidget.generated.h"

class UButton;
class UTextBlock;

/** 暂停菜单按钮动作（无参动态多播委托）。 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNHPauseMenuActionSignature);

/**
 * 《九霄传奇》暂停菜单：仅提供“继续游戏”和“退出游戏”。
 *
 * 菜单本身不直接暂停世界或切换输入模式，而是广播请求，由拥有它的 ANHRPGPlayerController
 * 统一负责暂停、输入模式、鼠标光标、退出游戏与单实例管理。
 * 设置 / 存档 / 背包菜单不在本阶段实现。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API UNHRPGPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 点击“继续游戏”时广播。 */
	UPROPERTY(BlueprintAssignable, Category="UI|Pause")
	FNHPauseMenuActionSignature OnResumeRequested;

	/** 点击“退出游戏”时广播。 */
	UPROPERTY(BlueprintAssignable, Category="UI|Pause")
	FNHPauseMenuActionSignature OnQuitRequested;

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|Pause")
	TObjectPtr<UButton> ContinueButton;

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|Pause")
	TObjectPtr<UButton> QuitButton;

	/** 触发继续游戏请求（供 Blueprint / 自动化测试使用；实际恢复逻辑在 PlayerController）。 */
	UFUNCTION(BlueprintCallable, Category="UI|Pause")
	void RequestResume();

	/** 触发退出游戏请求（供 Blueprint / 自动化测试使用；实际退出逻辑在 PlayerController）。 */
	UFUNCTION(BlueprintCallable, Category="UI|Pause")
	void RequestQuit();

	UFUNCTION(BlueprintPure, Category="UI|Pause")
	UButton* GetContinueButton() const { return ContinueButton; }

	UFUNCTION(BlueprintPure, Category="UI|Pause")
	UButton* GetQuitButton() const { return QuitButton; }

protected:
	virtual void NativeOnInitialized() override;

	UFUNCTION() void HandleContinueClicked();
	UFUNCTION() void HandleQuitClicked();

private:
	void BuildLayout();
	bool bLayoutBuilt = false;
};
