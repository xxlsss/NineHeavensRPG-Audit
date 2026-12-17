#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Skills/NHRPGSkillTypes.h"
#include "NHRPGQiBladeProjectile.generated.h"

class UStaticMeshComponent;

/**
 * 剑气斩弹道（占位视觉 + 直线碰撞判定）。
 * 由 QiBladeLine 执行器生成；每帧使用球体 Sweep 前进，只处理首个阻挡命中：
 *  - 带属性组件的存活目标：统一结算技能伤害（AttackPower × DamageMultiplier，目标为玩家角色时走其 ApplyCombatDamage 护盾减免），命中即销毁；
 *  - 带属性组件但已死亡的目标：不造成伤害并销毁；
 *  - 墙体/无效阻挡物：不造成伤害并销毁，不穿透；
 *  - 超过最大行程：自动销毁（LastOutcome = "Expired"）。
 * 视觉为纯色占位几何体，不是正式美术。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API ANHRPGQiBladeProjectile : public AActor
{
	GENERATED_BODY()

public:
	ANHRPGQiBladeProjectile();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="QiBlade")
	TObjectPtr<UStaticMeshComponent> VisualMesh;

	/** 由执行器调用；MaxDistance 为弹道自身的最大行程（cm，已扣除生成前移量）。 */
	void InitializeProjectile(AActor* InInstigator, float InAttackPower, const FNHRPGSkillDefinition& InDefinition, const FVector& InDirection, float InMaxDistance);

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") float AttackPower = 20.f;
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") float DamageMultiplier = 1.5f;
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") ENHRPGDamageType DamageType = ENHRPGDamageType::Physical;
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") float Speed = 1800.f;
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") float MaxDistance = 900.f;
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") float HitRadius = 35.f;
	/** "Flying" / "Hit" / "Miss_DeadTarget" / "Miss_BlockedByWorld" / "Miss_Rejected" / "Expired"。 */
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") FString LastOutcome = TEXT("Flying");
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") TObjectPtr<AActor> LastHitActor;
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") FNHRPGDamageResult LastDamageResult;
	UPROPERTY(BlueprintReadOnly, Transient, Category="QiBlade") float TraveledDistance = 0.f;

private:
	void ResolveHit(const FHitResult& Hit);
	/** 在真实命中位置生成一次性蓝白冲击闪光（纯视觉：无碰撞、无伤害、不参与结算）。 */
	void SpawnImpactEffect(const FHitResult& Hit);

	TWeakObjectPtr<AActor> InstigatorActor;
	FVector TravelDirection = FVector::ForwardVector;
	bool bResolved = false;
};
