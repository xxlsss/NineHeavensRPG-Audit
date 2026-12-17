#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Skills/NHRPGSkillTypes.h"
#include "NHRPGSkillComponent.generated.h"

class UNHRPGAttributeComponent;
class UNHRPGSkillSetDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHRPGSkillCastSignature, int32, SlotIndex, FName, SkillId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHRPGSkillCastFailedSignature, int32, SlotIndex, FString, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHRPGSkillStateChangedSignature, int32, SlotIndex, FString, Reason);

/**
 * 通用技能组件：管理技能数据、四槽独立冷却、灵力校验/消耗、执行器分派与护盾状态。
 * 挂在 ANHRPGCharacter 上；基础攻击仍由 UNHRPGCombatComponent 管理，二者互不替代。
 * 技能伤害统一通过 UNHRPGAttributeComponent::ApplyCombatDamage 结算，不绕过死亡/伤害判定。
 */
UCLASS(ClassGroup=(NineHeavensRPG), meta=(BlueprintSpawnableComponent))
class NINEHEAVENSRPG_API UNHRPGSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNHRPGSkillComponent();

	/** 技能组数据；可在蓝图/CDO 指定；为空时 BeginPlay 按项目路径回退加载剑修技能组。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Skills")
	TObjectPtr<UNHRPGSkillSetDataAsset> SkillSet;

	// ---------- 事件（UI / 后续扩展可监听） ----------
	UPROPERTY(BlueprintAssignable, Category="Skills|Events") FNHRPGSkillCastSignature OnSkillCast;
	UPROPERTY(BlueprintAssignable, Category="Skills|Events") FNHRPGSkillCastFailedSignature OnSkillCastFailed;
	UPROPERTY(BlueprintAssignable, Category="Skills|Events") FNHRPGSkillStateChangedSignature OnSkillStateChanged;

	/** 尝试施放指定槽位（0..3）；返回 true 表示已通过所有校验并扣除灵力、进入冷却、执行技能。 */
	UFUNCTION(BlueprintCallable, Category="Skills")
	bool TryCastSkill(int32 SlotIndex);

	/** 当前是否满足施放条件（不产生副作用）。 */
	UFUNCTION(BlueprintPure, Category="Skills")
	bool CanCastSkill(int32 SlotIndex) const;

	/** 剩余冷却秒数（0 表示冷却完成）。 */
	UFUNCTION(BlueprintPure, Category="Skills")
	float GetRemainingCooldown(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills")
	bool IsSkillOnCooldown(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills")
	FString GetLastCastOutcome() const { return LastCastOutcome; }

	UFUNCTION(BlueprintPure, Category="Skills")
	int32 GetLastCastSlot() const { return LastCastSlot; }

	UFUNCTION(BlueprintPure, Category="Skills")
	int32 GetSlotCount() const;

	UFUNCTION(BlueprintPure, Category="Skills")
	int32 GetCastCount(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills|Data")
	FString GetSkillDisplayName(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills|Data")
	FString GetSkillKeyHint(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills|Data")
	FString GetSkillIconGlyph(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills|Data")
	float GetSkillManaCost(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills|Data")
	float GetSkillCooldownTotal(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="Skills|Data")
	float GetSkillDamageMultiplier(int32 SlotIndex) const;

	/** C++ 访问定义（越界返回 false）。 */
	bool GetSkillDefinition(int32 SlotIndex, FNHRPGSkillDefinition& OutDefinition) const;

	UFUNCTION(BlueprintPure, Category="Skills")
	UNHRPGSkillSetDataAsset* GetSkillSet() const { return SkillSet; }

	// ---------- 护盾（剑气护体） ----------
	UFUNCTION(BlueprintPure, Category="Skills|Shield")
	bool IsShieldActive() const;

	UFUNCTION(BlueprintPure, Category="Skills|Shield")
	float GetShieldRemainingTime() const;

	UFUNCTION(BlueprintPure, Category="Skills|Shield")
	float GetShieldDamageReduction() const { return bShieldActive ? ShieldReduction : 0.f; }

	/** 进入护体状态（由 QiShield 执行器调用，或后续 Buff 系统复用）。 */
	void ActivateShield(float Duration, float DamageReduction);

	/** 在玩家受到统一伤害前调用：护盾激活时按比例降低伤害倍率。 */
	void ModifyIncomingDamage(FNHRPGDamageInfo& InOutDamageInfo) const;

	// ---------- 执行器辅助 ----------
	UNHRPGAttributeComponent* GetOwnerAttributeComponent() const;
	/** 角色当前攻击力：取 UNHRPGCombatComponent::AttackDamage；无战斗组件时回退 20。 */
	float GetAttackPower() const;
	/** 对目标统一结算技能伤害：AttackPower × Definition.DamageMultiplier，经属性组件 ApplyCombatDamage。 */
	FNHRPGDamageResult ApplySkillDamageToActor(AActor* TargetActor, const FNHRPGSkillDefinition& Definition) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void EnsureSkillSetLoaded();
	void EnsureRuntimeState();
	bool EvaluateSkillCast(int32 SlotIndex, FString* OutReason) const;
	FVector ResolveCastDirection() const;
	void EndShield();

	UPROPERTY(Transient) TArray<float> CooldownEndTimes;
	UPROPERTY(Transient) TArray<int32> CastCounts;
	UPROPERTY(Transient) bool bShieldActive = false;
	float ShieldEndTime = 0.f;
	float ShieldReduction = 0.f;
	FTimerHandle ShieldTimerHandle;
	FString LastCastOutcome = TEXT("None");
	int32 LastCastSlot = -1;
};
