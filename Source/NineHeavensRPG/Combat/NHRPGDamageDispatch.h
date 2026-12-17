#pragma once

#include "CoreMinimal.h"
#include "Combat/NHRPGCombatTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NHRPGDamageDispatch.generated.h"

class AActor;

/** 一次统一伤害分发请求（纯 C++ 栈对象；不参与垃圾回收，不应跨帧保存）。 */
struct FNHRPGDamageDispatchRequest
{
	/** 受击目标；必须为有效且非 PendingKill 的 Actor。 */
	AActor* TargetActor = nullptr;

	/** 已由攻击方按自身配置组装的伤害请求（分发器只读，不再乘倍率/暴击/护盾）。 */
	FNHRPGDamageInfo DamageInfo;

	/**
	 * 责任攻击者（玩家/敌方/陷阱拥有者等）。
	 * nullptr 表示无攻击者（旧接口/环境伤害）；非 nullptr 时必须有效且不能等于 TargetActor。
	 */
	AActor* DamageInstigator = nullptr;

	/**
	 * 直接来源（传给属性组件作为本次伤害来源）。当前四条玩家攻击路径保持既有 Causer 传值不变。
	 * nullptr 表示无来源；非 nullptr 时必须有效且不能等于 TargetActor；成功伤害时按 Causer 记录/清空旧来源。
	 */
	AActor* DamageCauser = nullptr;
};

namespace NHRPGDamageDispatch
{
	/**
	 * 所有攻击来源的统一伤害分发入口。
	 *
	 * 处理顺序：
	 *  1. 目标有效/非 PendingKill；非 nullptr 的攻击者与来源均须有效且不能是目标自身（无效攻击者/自我伤害直接拒绝）。
	 *  2. 目标已死亡：返回默认结果（bApplied=false），不触发事件、不更新来源。
	 *  3. 目标实现 INHRPGDamageReceiver：只调用一次 ReceiveCombatDamage（角色自身修正后进入属性组件）。
	 *  4. 否则查找 UNHRPGAttributeComponent：只调用一次 ApplyCombatDamage 进入统一公式（木桩等普通目标）。
	 *  5. 无接收接口且无属性组件：返回默认结果。
	 *
	 * 一次调用至多进入一个分支/至多应用一次伤害；分发器本身不计算伤害、不调用护盾修正。
	 */
	NINEHEAVENSRPG_API FNHRPGDamageResult ApplyCombatDamageToActor(const FNHRPGDamageDispatchRequest& Request);

	/** 只读查询：目标当前是否有效、非 PendingKill 且具备接收接口或属性组件（不检查存活/不产生副作用）。 */
	NINEHEAVENSRPG_API bool CanDispatchToActor(const AActor* TargetActor);
}

/**
 * 统一伤害分发入口的薄蓝图/Python 适配层。
 * 不包含任何额外伤害逻辑，仅把参数原样转交 NHRPGDamageDispatch::ApplyCombatDamageToActor；
 * 现有玩家攻击路径在 C++ 中直接调用命名空间函数，本适配层用于蓝图/自动化测试访问同一入口。
 */
UCLASS()
class NINEHEAVENSRPG_API UNHRPGDamageDispatchLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 与 NHRPGDamageDispatch::ApplyCombatDamageToActor 完全同义；参数语义见 FNHRPGDamageDispatchRequest。 */
	UFUNCTION(BlueprintCallable, Category="Combat|Damage")
	static FNHRPGDamageResult DispatchCombatDamageToActor(
		AActor* TargetActor,
		const FNHRPGDamageInfo& DamageInfo,
		AActor* DamageInstigator = nullptr,
		AActor* DamageCauser = nullptr);
};
