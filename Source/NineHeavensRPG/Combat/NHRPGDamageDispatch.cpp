#include "Combat/NHRPGDamageDispatch.h"
#include "Combat/NHRPGDamageReceiver.h"
#include "Components/NHRPGAttributeComponent.h"
#include "GameFramework/Actor.h"

namespace
{
	/** 非 nullptr 但无效（含 PendingKill）的指针会被视为无效攻击者/来源并拒绝。 */
	bool IsInvalidNonNullActor(const AActor* Actor)
	{
		return Actor != nullptr && (!IsValid(Actor) || Actor->IsPendingKillPending());
	}
}

FNHRPGDamageResult NHRPGDamageDispatch::ApplyCombatDamageToActor(const FNHRPGDamageDispatchRequest& Request)
{
	AActor* Target = Request.TargetActor;
	if (!IsValid(Target) || Target->IsPendingKillPending())
	{
		return FNHRPGDamageResult();
	}

	AActor* Instigator = Request.DamageInstigator;
	AActor* Causer = Request.DamageCauser;

	// 无效攻击者/来源（非 nullptr 但已失效或待销毁）直接拒绝；nullptr 保留给无来源旧接口与环境伤害。
	if (IsInvalidNonNullActor(Instigator) || IsInvalidNonNullActor(Causer))
	{
		return FNHRPGDamageResult();
	}

	// 不允许自我伤害：非 nullptr 的攻击者或来源为受击目标自身时拒绝。
	if ((Instigator != nullptr && Instigator == Target) || (Causer != nullptr && Causer == Target))
	{
		return FNHRPGDamageResult();
	}

	UNHRPGAttributeComponent* TargetAttributes = Target->FindComponentByClass<UNHRPGAttributeComponent>();
	if (TargetAttributes && TargetAttributes->IsDead())
	{
		return FNHRPGDamageResult();
	}

	// 单分支互斥：实现统一接收接口的目标只走 ReceiveCombatDamage（不得再调用属性组件造成第二次扣血）。
	if (INHRPGDamageReceiver* Receiver = Cast<INHRPGDamageReceiver>(Target))
	{
		return Receiver->ReceiveCombatDamage(Request.DamageInfo, Instigator, Causer);
	}

	// 普通非角色目标（如训练木桩）：走属性组件统一公式入口。
	if (TargetAttributes)
	{
		return TargetAttributes->ApplyCombatDamage(Request.DamageInfo, Causer);
	}

	return FNHRPGDamageResult();
}

bool NHRPGDamageDispatch::CanDispatchToActor(const AActor* TargetActor)
{
	if (!IsValid(TargetActor) || TargetActor->IsPendingKillPending())
	{
		return false;
	}

	AActor* MutableTarget = const_cast<AActor*>(TargetActor);
	return Cast<INHRPGDamageReceiver>(MutableTarget) != nullptr
		|| TargetActor->FindComponentByClass<UNHRPGAttributeComponent>() != nullptr;
}

FNHRPGDamageResult UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor(
	AActor* TargetActor,
	const FNHRPGDamageInfo& DamageInfo,
	AActor* DamageInstigator,
	AActor* DamageCauser)
{
	FNHRPGDamageDispatchRequest Request;
	Request.TargetActor = TargetActor;
	Request.DamageInfo = DamageInfo;
	Request.DamageInstigator = DamageInstigator;
	Request.DamageCauser = DamageCauser;
	return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
}
