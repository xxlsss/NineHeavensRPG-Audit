#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/NHRPGCombatTypes.h"
#include "Components/NHRPGAttributeComponent.h"
#include "NHRPGTrainingDummy.generated.h"

class UCapsuleComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;
class UWidgetComponent;
class UNHRPGDummyHealthBarWidget;

/** 木桩受击事件（仅在实际扣除正伤害时广播）；用于未来命中飘字、音效、特效。 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHRPGDummyDamagedSignature, float, DamageAmount, float, RemainingHealth);

/**
 * 训练木桩：由引擎基础几何体拼装的可辨识占位木桩（非正式美术）。
 *
 *  - 根 UCapsuleComponent（ECC_Pawn、Block 全部通道）作为受击/阻挡碰撞体；视觉组件不参与碰撞。
 *  - 独立 UNHRPGAttributeComponent 保存生命值、处理统一伤害与死亡事件（死亡后不再接受有效伤害）。
 *  - 头顶屏幕空间 WidgetComponent 显示 WBP_NHRPG_DummyHealthBar，事件驱动刷新文本与血条。
 *  - 受击时材质短暂高亮闪烁（命中反馈）+ OnDummyDamaged 事件；生命归零显示“已击败”，不再接受伤害。
 *  - ResetDummy() 可恢复至 MaxHealth 并重新成为可攻击目标（DiedEventCount 保留为历史计数）。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API ANHRPGTrainingDummy : public AActor
{
	GENERATED_BODY()

public:
	ANHRPGTrainingDummy();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy")
	TObjectPtr<UCapsuleComponent> CollisionCapsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy")
	TObjectPtr<UNHRPGAttributeComponent> AttributeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy|UI")
	TObjectPtr<UWidgetComponent> HealthBarWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy|Visuals")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy|Visuals")
	TObjectPtr<UStaticMeshComponent> PostMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy|Visuals")
	TObjectPtr<UStaticMeshComponent> ArmUpperMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy|Visuals")
	TObjectPtr<UStaticMeshComponent> ArmLowerMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dummy|Visuals")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	/** 头顶血条 WBP 类；BP_NHRPG_TrainingDummy 默认值指向 WBP_NHRPG_DummyHealthBar_C，原生回退类同为完整实现。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Dummy|UI")
	TSubclassOf<UNHRPGDummyHealthBarWidget> HealthBarWidgetClass;

	/** 受击高亮闪烁时长（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dummy|Feedback", meta=(ClampMin="0.02", ClampMax="2.0"))
	float HitFlashDuration = 0.15f;

	UPROPERTY(BlueprintAssignable, Category="Dummy|Events")
	FNHRPGDummyDamagedSignature OnDummyDamaged;

	/** 统一战斗伤害入口（转发到本木桩的属性组件）。 */
	UFUNCTION(BlueprintCallable, Category="Combat")
	FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);

	/** 重置木桩：恢复至 MaxHealth、清除闪烁并恢复正常外观；可再次作为测试目标。 */
	UFUNCTION(BlueprintCallable, Category="Dummy")
	void ResetDummy();

	UFUNCTION(BlueprintPure, Category="Dummy")
	bool IsDead() const;

	UFUNCTION(BlueprintPure, Category="Dummy")
	UNHRPGAttributeComponent* GetAttributeComponent() const { return AttributeComponent; }

	UFUNCTION(BlueprintPure, Category="Dummy")
	float GetHealth() const { return AttributeComponent ? AttributeComponent->Health : 0.f; }

	UFUNCTION(BlueprintPure, Category="Dummy")
	float GetMaxHealth() const { return AttributeComponent ? AttributeComponent->MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category="Dummy|UI")
	UNHRPGDummyHealthBarWidget* GetHealthBarWidget() const { return DummyHealthBarWidget; }

protected:
	virtual void BeginPlay() override;

	UFUNCTION() void HandleOwnerDamaged(float DamageAmount, float RemainingHealth);
	UFUNCTION() void HandleOwnerDied(UNHRPGAttributeComponent* DeadComponent);

private:
	void ApplyDummyMaterial();
	void PlayHitFlash();
	void EndHitFlash();
	void SetDummyColor(const FLinearColor& Color);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DummyMaterials;

	UPROPERTY(Transient)
	TObjectPtr<UNHRPGDummyHealthBarWidget> DummyHealthBarWidget;

	FTimerHandle HitFlashTimer;
	bool bHitFlashActive = false;
};
