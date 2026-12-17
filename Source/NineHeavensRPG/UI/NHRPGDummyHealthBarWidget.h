#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/NHRPGAttributeComponent.h"
#include "NHRPGDummyHealthBarWidget.generated.h"

class UProgressBar;
class UTextBlock;

/**
 * 训练木桩头顶血条（屏幕空间 UMG，由 UNHRPGTrainingDummy 的 WidgetComponent 显示）。
 * 只读取木桩自己的 UNHRPGAttributeComponent，通过 OnHealthChanged / OnDied 事件更新，无属性副本、无 Tick 刷新。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API UNHRPGDummyHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="UI|DummyHealth")
	void BindToAttributeComponent(UNHRPGAttributeComponent* InAttributes);

	UFUNCTION(BlueprintCallable, Category="UI|DummyHealth")
	void UnbindFromAttributeComponent();

	UFUNCTION(BlueprintCallable, Category="UI|DummyHealth")
	void RefreshAll();

	UFUNCTION(BlueprintPure, Category="UI|DummyHealth")
	UNHRPGAttributeComponent* GetBoundAttributeComponent() const { return BoundAttributes; }

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|DummyHealth")
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|DummyHealth")
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|DummyHealth")
	TObjectPtr<UTextBlock> DeadText;

	UPROPERTY(BlueprintReadOnly, Transient, Category="UI|DummyHealth")
	TObjectPtr<UProgressBar> HealthBar;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UFUNCTION() void HandleHealthChanged(float CurrentHealth, float MaxHealth);
	UFUNCTION() void HandleDied(UNHRPGAttributeComponent* DeadComponent);

private:
	void BuildLayout();
	void UpdateDisplay(float CurrentHealth, float MaxHealth, bool bDead);
	static FString FormatValue(float Value);
	static float ClampPercent(float Percent);

	UPROPERTY(Transient)
	TObjectPtr<UNHRPGAttributeComponent> BoundAttributes;

	bool bLayoutBuilt = false;
};
