#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/NHRPGAttributeComponent.h"
#include "NHRPGAttributeBarsWidget.generated.h"

class UProgressBar;
class UTextBlock;

/**
 * 左上角角色状态面板：等级、境界、经验与生命 / 法力 / 体力条。
 *
 * 全部显示值来自 UNHRPGAttributeComponent；通过其 BlueprintAssignable 动态委托事件驱动更新，
 * 仅在首次绑定 / 重新 Possess / 属性变化时刷新，不使用 NativeTick 每帧轮询。
 * Widget Tree 在 C++ 中真实构建，WBP_NHRPG_AttributeBars 是本类的 Widget Blueprint 子类。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API UNHRPGAttributeBarsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 绑定属性组件并读取初始值；会先解除旧绑定，支持重新 Possess / 重生后重绑。 */
	UFUNCTION(BlueprintCallable, Category="UI|HUD")
	void BindToAttributeComponent(UNHRPGAttributeComponent* InAttributes);

	/** 解除所有属性委托，不销毁控件。 */
	UFUNCTION(BlueprintCallable, Category="UI|HUD")
	void UnbindFromAttributeComponent();

	/** 从属性组件读取一次完整快照并刷新 UI（初始化 / 重绑时使用）。 */
	UFUNCTION(BlueprintCallable, Category="UI|HUD")
	void RefreshAll();

	// 运行时可读控件引用：用于 Blueprint 扩展与自动化验证。
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UTextBlock> LevelText;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UTextBlock> RealmText;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UTextBlock> ExperienceText;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UTextBlock> HealthText;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UTextBlock> ManaText;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UTextBlock> StaminaText;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UProgressBar> ManaBar;
	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|HUD") TObjectPtr<UProgressBar> StaminaBar;

	/** 当前绑定的属性组件。 */
	UFUNCTION(BlueprintPure, Category="UI|HUD")
	UNHRPGAttributeComponent* GetBoundAttributeComponent() const { return BoundAttributes; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UFUNCTION() void HandleHealthChanged(float CurrentHealth, float MaxHealth);
	UFUNCTION() void HandleManaChanged(float CurrentMana, float MaxMana);
	UFUNCTION() void HandleStaminaChanged(float CurrentStamina, float MaxStamina);
	UFUNCTION() void HandleExperienceChanged(int32 CurrentExperience, int32 RequiredExperience);
	UFUNCTION() void HandleLevelUp(int32 NewLevel);
	UFUNCTION() void HandleCultivationRealmChanged(ENHRPGCultivationRealm NewRealm);

private:
	void BuildLayout();
	static FString FormatValue(float Value);
	static FString GetRealmDisplayName(ENHRPGCultivationRealm Realm);
	static float ClampPercent(float Percent);

	UPROPERTY(Transient)
	TObjectPtr<UNHRPGAttributeComponent> BoundAttributes;

	bool bLayoutBuilt = false;
};
