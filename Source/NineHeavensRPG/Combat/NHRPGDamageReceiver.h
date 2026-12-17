#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Combat/NHRPGCombatTypes.h"
#include "NHRPGDamageReceiver.generated.h"

class AActor;

UINTERFACE(MinimalAPI)
class UNHRPGDamageReceiver : public UInterface
{
	GENERATED_BODY()
};

/**
 * 可受击战斗对象的统一接收接口（纯 C++，不新增蓝图函数）。
 *
 * 实现者负责自身的伤害前修正（例如玩家角色的剑气护体减伤、未来的无敌/减伤状态），
 * 然后只调用一次 UNHRPGAttributeComponent::ApplyCombatDamage 进入统一公式、扣血、来源记录与死亡事件核心。
 * 分发器对实现本接口的目标只调用本方法，不会再次直接调用属性组件。
 */
class INHRPGDamageReceiver
{
	GENERATED_BODY()

public:
	/**
	 * @param DamageInfo       攻击方已组装好的伤害请求（只读；接收者按自身规则修正副本）。
	 * @param DamageInstigator 责任攻击者；旧接口/无攻击者调用可为 nullptr。
	 * @param DamageCauser     直接来源；原样透传给属性组件作为本次伤害来源，nullptr 表示无来源（成功伤害时清空旧来源）。
	 * @return 最终统一结算结果；bApplied=false 表示被拒绝、零伤害或目标已死亡。
	 */
	virtual FNHRPGDamageResult ReceiveCombatDamage(
		const FNHRPGDamageInfo& DamageInfo,
		AActor* DamageInstigator,
		AActor* DamageCauser) = 0;
};
