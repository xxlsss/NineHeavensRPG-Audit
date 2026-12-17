#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NHRPGSkillBarWidget.generated.h"

class UBorder;
class UTextBlock;
class UNHRPGSkillComponent;

/**
 * 屏幕下方居中的技能快捷栏。
 *
 * 5 个槽位：普通攻击（鼠标左键）/ 技能 1–4（数字键 1–4，数据来自 UNHRPGSkillComponent 的技能组）。
 * 绑定技能组件后：名称、键位提示、文字图标均从技能组数据读取；冷却期间在槽位上显示遮罩与剩余秒数。
 * 本控件只做展示，不修改任何技能、冷却或属性状态。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API UNHRPGSkillBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 槽位名称文本（5 个）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|SkillBar")
	TArray<TObjectPtr<UTextBlock>> SkillNameTexts;

	/** 键位提示文本（5 个）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|SkillBar")
	TArray<TObjectPtr<UTextBlock>> KeyHintTexts;

	/** 独立图标占位（5 个统一风格的文字图标）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|SkillBar")
	TArray<TObjectPtr<UTextBlock>> IconGlyphTexts;

	/** 冷却遮罩（无冷却时 Hidden，冷却中 HitTestInvisible 显示）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|SkillBar")
	TArray<TObjectPtr<UBorder>> CooldownMasks;

	/** 冷却时间文本（冷却中显示剩余秒数，否则 Hidden）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|SkillBar")
	TArray<TObjectPtr<UTextBlock>> CooldownTexts;

	/** 绑定技能组件（由 HUD 转发）；绑定后立即刷新名称/键位/图标并开始冷却读秒。 */
	UFUNCTION(BlueprintCallable, Category="UI|SkillBar")
	void BindToSkillComponent(UNHRPGSkillComponent* InSkillComponent);

	UFUNCTION(BlueprintPure, Category="UI|SkillBar")
	UNHRPGSkillComponent* GetBoundSkillComponent() const { return BoundSkillComponent; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildLayout();
	void RefreshSkillData();
	void RefreshCooldownDisplay();

	UPROPERTY(Transient)
	TObjectPtr<UNHRPGSkillComponent> BoundSkillComponent;

	/** 是否已成功从技能组读取到槽位数据（技能组件 BeginPlay 晚于首次绑定时会在后续 Tick 重试）。 */
	bool bSkillDataApplied = false;

	bool bLayoutBuilt = false;
};
