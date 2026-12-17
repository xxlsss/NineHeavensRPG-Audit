#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/NHRPGCombatTypes.h"
#include "NHRPGCombatComponent.generated.h"

class UAnimSequence;
class USoundBase;

/** 攻击开始（已接受且已进入冷却）；用于动画 / 音效 / 特效扩展。 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNHRPGAttackStartedSignature);

/** 攻击结算；bHitTarget=true 表示造成了正的实际伤害。 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNHRPGAttackResolvedSignature, bool, bHitTarget);

/**
 * 《九霄传奇》基础战斗组件：负责攻击触发、攻击冷却与近战判定，不负责存储生命值。
 *
 * 当前完整实现剑修基础近战普通攻击：
 *  - 从拥有者中心前方 StartOffset 沿 Forward 做单次球体 Sweep（长度 AttackRange、半径 AttackSweepRadius）。
 *  - 只处理最近的首个阻挡命中，忽略自身；命中对象的类型/存活/是否带属性组件分别判定。
 *  - 通过 UNHRPGAttributeComponent::ApplyCombatDamage 统一入口造成伤害，伤害值、冷却、距离与半径均可配置。
 *  - 支持死亡、暂停、冷却拦截；每次 TryBasicAttack 最多造成一次伤害，不存在一刀多次命中。
 *  - OnAttackStarted / OnAttackResolved 委托与 AttackAnimation / AttackSound 为后续动画和音效预留。
 */
UCLASS(ClassGroup=(NineHeavensRPG), meta=(BlueprintSpawnableComponent))
class NINEHEAVENSRPG_API UNHRPGCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNHRPGCombatComponent();

	// ---------- 基础近战配置 ----------

	/** 每次基础攻击的基础伤害（最终伤害还受 DamageMultiplier / Defense / Resistance / 暴击预留字段影响）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="0.0", ClampMax="100000.0"))
	float AttackDamage = 20.f;

	/** 两次基础攻击之间的最短间隔（秒，游戏时间，暂停时冻结）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="0.05", ClampMax="10.0"))
	float AttackCooldown = 0.6f;

	/** Sweep 起点到终点沿角色 Forward 的长度（cm）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="10.0", ClampMax="2000.0"))
	float AttackRange = 190.f;

	/** 近战检测球体半径（cm）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="1.0", ClampMax="500.0"))
	float AttackSweepRadius = 45.f;

	/** Sweep 起点在拥有者 Actor 中心前方的前移量（cm）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="0.0", ClampMax="500.0"))
	float AttackOriginForwardOffset = 25.f;

	/** Sweep 起点相对拥有者 Actor 中心的垂直偏移（cm）；0 表示角色/木桩胶囊中段高度。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="-100.0", ClampMax="200.0"))
	float AttackOriginHeightOffset = 0.f;

	/** 通用伤害倍率（默认 1，预留给后续技能倍率/蓄力）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="0.0"))
	float AttackDamageMultiplier = 1.f;

	/** 暴击倍率预留（当前基础攻击不随机暴击，仅在请求 bCritical=true 时生效）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|BasicAttack", meta=(ClampMin="1.0"))
	float CriticalMultiplier = 1.5f;

	// ---------- 动画 / 音效接口（预留并支持直接配置） ----------

	/** 临时占位攻击动画（默认官方 MM_Attack_01；不是原创剑修动画）。配置后在攻击开始时用 PlayAnimation 播放。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat|Feedback")
	TObjectPtr<UAnimSequence> AttackAnimation;

	/** 攻击音效资源；当前项目没有合适剑击音效，留空，仅预留接口。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat|Feedback")
	TObjectPtr<USoundBase> AttackSound;

	/** 攻击音效音量倍率。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat|Feedback", meta=(ClampMin="0.0", ClampMax="2.0"))
	float AttackSoundVolume = 1.f;

	// ---------- Blueprint 事件钩子 ----------

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNHRPGAttackStartedSignature OnAttackStarted;

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNHRPGAttackResolvedSignature OnAttackResolved;

	// ---------- 操作与查询 ----------

	/**
	 * 尝试执行一次基础近战攻击。
	 * 返回 true 表示本次请求被接受并完成了一次挥击（即使未命中）；false 表示被冷却/暂停/拥有者死亡拦截。
	 * 可通过 LastAttackOutcome、GetLastDamageResult、GetLastHitActor 查询结果。
	 */
	UFUNCTION(BlueprintCallable, Category="Combat|BasicAttack")
	bool TryBasicAttack();

	/** 当前是否允许开始下一次基础攻击（仅检查世界暂停、拥有者存活与冷却；不修改状态）。 */
	UFUNCTION(BlueprintPure, Category="Combat|BasicAttack")
	bool CanBasicAttack() const;

	/** 当前剩余冷却秒数（0 表示可立即攻击）。 */
	UFUNCTION(BlueprintPure, Category="Combat|BasicAttack")
	float GetRemainingCooldown() const;

	UFUNCTION(BlueprintPure, Category="Combat|BasicAttack")
	FNHRPGDamageResult GetLastDamageResult() const { return LastDamageResult; }

	UFUNCTION(BlueprintPure, Category="Combat|BasicAttack")
	AActor* GetLastHitActor() const { return LastHitActor; }

	UFUNCTION(BlueprintPure, Category="Combat|BasicAttack")
	int32 GetAttackExecutionCount() const { return AttackExecutionCount; }

	UFUNCTION(BlueprintPure, Category="Combat|BasicAttack")
	int32 GetHitApplicationCount() const { return HitApplicationCount; }

	/** 上一次 TryBasicAttack 的结果："Hit" / "Miss_*" / "Blocked_*"。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="Combat|BasicAttack")
	FString LastAttackOutcome = TEXT("None");

	/** 最近一次成功命中的统一伤害结果（每次新的可执行挥击会先重置）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="Combat|BasicAttack")
	FNHRPGDamageResult LastDamageResult;

	/** 最近一次挥击的检测命中对象（可能是墙/无效对象/死亡目标；是否造成伤害由 Outcome 判断）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="Combat|BasicAttack")
	TObjectPtr<AActor> LastHitActor;

	/** 被接受并执行的挥击次数（包括未命中）。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="Combat|BasicAttack")
	int32 AttackExecutionCount = 0;

	/** 实际造成正伤害的命中次数。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="Combat|BasicAttack")
	int32 HitApplicationCount = 0;

private:
	void ResolveBasicAttack();
	void PlayAttackFeedback();
	FNHRPGDamageInfo BuildDamageInfo() const;

	bool bHasAttacked = false;
	float LastAttackTime = -1000.f;
};
