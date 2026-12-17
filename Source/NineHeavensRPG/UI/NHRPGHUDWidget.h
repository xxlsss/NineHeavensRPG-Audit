#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NHRPGHUDWidget.generated.h"

class UOverlay;
class UNHRPGAttributeBarsWidget;
class UNHRPGAttributeComponent;
class UNHRPGSkillBarWidget;
class UNHRPGSkillComponent;

/**
 * 《九霄传奇》主 HUD 组合控件。
 *
 * 只负责布局与转发绑定，不保存任何属性副本：
 *  - 左上：UNHRPGAttributeBarsWidget（等级、境界、经验、生命/法力/体力）
 *  - 下方居中：UNHRPGSkillBarWidget（普通攻击 + 技能 1–4 快捷栏，读取技能组数据与冷却状态）
 * 仅在 Controller 调用 BindToAttributeComponent / BindToSkillComponent 时让子控件订阅对应组件，
 * 本控件自身不保存任何属性或技能状态的副本。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API UNHRPGHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UNHRPGHUDWidget(const FObjectInitializer& ObjectInitializer);

	/** 属性条子控件类（默认原生 C++ 类；WBP_NHRPG_HUD 在蓝图默认值中替换为 WBP_NHRPG_AttributeBars）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI|HUD")
	TSubclassOf<UNHRPGAttributeBarsWidget> AttributeBarsWidgetClass;

	/** 技能栏子控件类（默认原生 C++ 类；WBP_NHRPG_HUD 在蓝图默认值中替换为 WBP_NHRPG_SkillBar）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI|HUD")
	TSubclassOf<UNHRPGSkillBarWidget> SkillBarWidgetClass;

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD")
	TObjectPtr<UNHRPGAttributeBarsWidget> AttributeBars;

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD")
	TObjectPtr<UNHRPGSkillBarWidget> SkillBar;

	/** 绑定 / 重新绑定到当前 Pawn 的属性组件；内部转发给属性条子控件。 */
	UFUNCTION(BlueprintCallable, Category="UI|HUD")
	void BindToAttributeComponent(UNHRPGAttributeComponent* InAttributes);

	/** 绑定 / 重新绑定到当前 Pawn 的技能组件；内部转发给技能栏子控件。 */
	UFUNCTION(BlueprintCallable, Category="UI|HUD")
	void BindToSkillComponent(UNHRPGSkillComponent* InSkills);

	UFUNCTION(BlueprintPure, Category="UI|HUD")
	UNHRPGAttributeBarsWidget* GetAttributeBars() const { return AttributeBars; }

	UFUNCTION(BlueprintPure, Category="UI|HUD")
	UNHRPGSkillBarWidget* GetSkillBar() const { return SkillBar; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	void BuildLayout();
	void EnsureSubwidgets();

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> RootOverlay;

	UPROPERTY(Transient)
	TObjectPtr<UNHRPGAttributeComponent> PendingAttributes;

	UPROPERTY(Transient)
	TObjectPtr<UNHRPGSkillComponent> PendingSkills;

	bool bLayoutBuilt = false;
};
