// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/NHRPGCombatTypes.h"
#include "NHRPGAttributeComponent.generated.h"

class AActor;

class UNHRPGAttributeComponent;

/** 修仙境界（任务 2.2 仅提供枚举与默认值，不实现复杂修为换算）。 */
UENUM(BlueprintType)
enum class ENHRPGCultivationRealm : uint8
{
	QiRefining				UMETA(DisplayName = "炼气境"),
	FoundationEstablishment	UMETA(DisplayName = "筑基境"),
	GoldenCore				UMETA(DisplayName = "金丹境"),
	NascentSoul				UMETA(DisplayName = "元婴境"),
	SpiritTransformation	UMETA(DisplayName = "化神境")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHHealthChangedSignature, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHManaChangedSignature, float, CurrentMana, float, MaxMana);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHStaminaChangedSignature, float, CurrentStamina, float, MaxStamina);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHExperienceChangedSignature, int32, CurrentExperience, int32, ExperienceToNextLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNHDamagedSignature, float, DamageAmount, float, RemainingHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNHDiedSignature, UNHRPGAttributeComponent*, AttributeComponent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNHLevelUpSignature, int32, NewLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNHCultivationRealmChangedSignature, ENHRPGCultivationRealm, NewRealm);

/**
 * 玩家角色属性组件。
 *
 * 负责生命、法力、体力、经验、等级与修仙境界。所有修改都通过 BlueprintCallable
 * 方法进行并做边界钳制；变化通过 BlueprintAssignable 事件通知 UI / 其他系统。
 * 默认数值：等级 1，经验 0，生命 / 法力 / 体力上限与当前值均为 100，境界为炼气境。
 */
UCLASS(BlueprintType, ClassGroup=(NineHeavensRPG), meta=(BlueprintSpawnableComponent))
class NINEHEAVENSRPG_API UNHRPGAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNHRPGAttributeComponent();

	// ---------- 基础属性（设计期可配置，运行时只读） ----------

	/** 角色等级，最低为 1。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Base", meta=(ClampMin="1"))
	int32 Level = 1;

	/** 当前等级内已累计的经验值；达到 GetExperienceToNextLevel() 时升级并扣除所需经验。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Base", meta=(ClampMin="0"))
	int32 Experience = 0;

	/** 最大生命值。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Resource", meta=(ClampMin="0"))
	float MaxHealth = 100.f;

	/** 当前生命值。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Resource", meta=(ClampMin="0"))
	float Health = 100.f;

	/** 最大法力值。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Resource", meta=(ClampMin="0"))
	float MaxMana = 100.f;

	/** 当前法力值。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Resource", meta=(ClampMin="0"))
	float Mana = 100.f;

	/** 最大体力值。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Resource", meta=(ClampMin="0"))
	float MaxStamina = 100.f;

	/** 当前体力值。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Resource", meta=(ClampMin="0"))
	float Stamina = 100.f;

	/** 修为境界，默认炼气境。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Cultivation")
	ENHRPGCultivationRealm CultivationRealm = ENHRPGCultivationRealm::QiRefining;

	// ---------- 成长配置 ----------

	/** 1 级升到 2 级所需经验。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Progression", meta=(ClampMin="1"))
	int32 BaseExperienceToLevelUp = 100;

	/** 每提升 1 级，下一级所需经验的增量。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Progression", meta=(ClampMin="0"))
	int32 ExperienceRequirementIncreasePerLevel = 50;

	/** 每次升级增加的生命上限，并恢复全部生命。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Growth", meta=(ClampMin="0"))
	float HealthPerLevel = 20.f;

	/** 每次升级增加的法力上限，并恢复全部法力。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Growth", meta=(ClampMin="0"))
	float ManaPerLevel = 10.f;

	/** 每次升级增加的体力上限，并恢复全部体力。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes|Growth", meta=(ClampMin="0"))
	float StaminaPerLevel = 10.f;

	// ---------- 运行时状态 ----------

	/** OnDied 实际广播的次数；用于验证死亡事件不会在死亡后重复触发。 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Attributes|State")
	int32 DiedEventCount = 0;

	// ---------- 事件（Blueprint 可绑定） ----------

	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHManaChangedSignature OnManaChanged;

	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHStaminaChangedSignature OnStaminaChanged;

	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHExperienceChangedSignature OnExperienceChanged;

	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHDamagedSignature OnDamaged;

	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHDiedSignature OnDied;

	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHLevelUpSignature OnLevelUp;

	/** 修炼境界发生变化时广播（仅在值实际改变时）。 */
	UPROPERTY(BlueprintAssignable, Category="Attributes|Events")
	FNHCultivationRealmChangedSignature OnCultivationRealmChanged;

	// ---------- 资源操作 ----------

	/**
	 * 遗留受击接口（保留 BlueprintCallable 签名）；返回实际扣除的生命值。
	 * Owner 实现 INHRPGDamageReceiver 时路由到 Owner 的接收逻辑（含角色护盾修正/统一公式）；
	 * 否则直接进入本组件最终扣血核心（木桩等普通非角色对象）。成功伤害在事件前记录/清空来源；失败不更新来源。
	 * 死亡后调用返回 0 且不会重复广播 OnDied。
	 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Resource")
	float TakeDamage(float Amount);

	/**
	 * 统一战斗伤害入口：玩家、训练木桩与未来怪物都通过同一属性组件处理伤害与死亡。
	 * 内部使用简单预留公式后走私有最终扣血核心，保持 [0, MaxHealth] 钳制与 OnDied 单次广播。
	 * 死亡目标、零最终伤害返回 bApplied=false，不触发伤害/死亡事件。
	 */
	UFUNCTION(BlueprintCallable, Category="Combat|Damage")
	FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);

	/**
	 * 最近一次成功应用伤害的来源（弱引用，不阻止 GC；仅用于溯源/验证，不影响伤害流程）。
	 * 成功伤害时在 OnHealthChanged/OnDamaged/OnDied 广播之前更新；nullptr 来源会清空旧来源；失败伤害不更新。
	 */
	UFUNCTION(BlueprintPure, Category="Combat|Damage")
	AActor* GetLastDamageCauser() const { return LastDamageCauser.Get(); }

	/** 恢复生命值；返回实际恢复量。死亡状态下不可恢复。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Resource")
	float RestoreHealth(float Amount);

	/** 消耗法力值；返回实际消耗量（法力值不会低于 0）。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Resource")
	float ConsumeMana(float Amount);

	/** 恢复法力值；返回实际恢复量（不会超过最大法力）。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Resource")
	float RestoreMana(float Amount);

	/** 消耗体力值；返回实际消耗量（体力值不会低于 0）。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Resource")
	float ConsumeStamina(float Amount);

	/** 恢复体力值；返回实际恢复量（不会超过最大体力）。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Resource")
	float RestoreStamina(float Amount);

	// ---------- 成长操作 ----------

	/** 增加经验；达到条件自动升级并保留溢出经验，返回本次提升的等级数。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Progression")
	int32 AddExperience(int32 Amount);

	/** 直接提升 1 级：属性上限按配置增长并恢复全部资源；死亡状态下返回 false。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Progression")
	bool LevelUp();

	/** 设置修炼境界；只有值实际变化时才广播 OnCultivationRealmChanged（供 HUD 等监听）。 */
	UFUNCTION(BlueprintCallable, Category="Attributes|Cultivation")
	void SetCultivationRealm(ENHRPGCultivationRealm NewRealm);

	// ---------- 查询 ----------

	UFUNCTION(BlueprintPure, Category="Attributes|State")
	bool IsDead() const;

	UFUNCTION(BlueprintPure, Category="Attributes|Resource")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category="Attributes|Resource")
	float GetManaPercent() const;

	UFUNCTION(BlueprintPure, Category="Attributes|Resource")
	float GetStaminaPercent() const;

	/** 当前等级升到下一级所需经验（按等级单调递增）。 */
	UFUNCTION(BlueprintPure, Category="Attributes|Progression")
	int32 GetExperienceToNextLevel() const;

protected:
	virtual void BeginPlay() override;

private:
	/** 把设计期配置和当前值钳制在合法范围。 */
	void ClampInitialValues();

	/**
	 * 最终扣血核心：仅负责成功应用后的钳制/扣血、来源记录（先于事件）与事件广播。
	 * 只由 ApplyCombatDamage 与 TakeDamage（非接收者 Owner）调用；内部不得再调用 TakeDamage/ApplyCombatDamage/分发器。
	 */
	float ApplyFinalDamageInternal(float FinalDamage, AActor* InDamageCauser);

	/** 最近一次成功应用伤害的来源；在事件广播前更新/清空；被拒绝/无效/零伤害请求不会覆盖它。 */
	TWeakObjectPtr<AActor> LastDamageCauser;
};
