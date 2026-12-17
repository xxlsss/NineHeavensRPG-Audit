#pragma once

#include "CoreMinimal.h"
#include "NHRPGCombatTypes.generated.h"

/** 基础伤害类型；当前只作为请求/结果的透传元数据，后续可扩展抗性等规则。 */
UENUM(BlueprintType)
enum class ENHRPGDamageType : uint8
{
	Physical	UMETA(DisplayName = "物理"),
	Magical		UMETA(DisplayName = "法术"),
	TrueDamage	UMETA(DisplayName = "真实")
};

/**
 * 战斗请求：由攻击者（UNHRPGCombatComponent、技能或未来敌人）构造并交给统一伤害接收入口。
 *
 * 当前采用简单占位公式：BaseDamage × DamageMultiplier ×（暴击时 CriticalMultiplier）
 * − Defense 后按 Resistance 比例减免；默认值全部中性，不改变 20 点基础伤害。
 * 这些字段为后续伤害类型、暴击、防御、抗性与伤害倍率扩展预留，不在本阶段实现复杂养成公式。
 */
USTRUCT(BlueprintType)
struct FNHRPGDamageInfo
{
	GENERATED_BODY()

	FNHRPGDamageInfo() = default;

	explicit FNHRPGDamageInfo(float InBaseDamage)
		: BaseDamage(InBaseDamage)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Damage")
	float BaseDamage = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Damage")
	ENHRPGDamageType DamageType = ENHRPGDamageType::Physical;

	/** 通用伤害倍率（技能倍率/蓄力倍率预留）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Damage", meta=(ClampMin="0.0"))
	float DamageMultiplier = 1.f;

	/** 固定减伤预留；默认 0，不影响基础伤害。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Damage", meta=(ClampMin="0.0"))
	float Defense = 0.f;

	/** 百分比减伤预留，范围 [0, 0.95]；默认 0。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Damage", meta=(ClampMin="0.0", ClampMax="0.95"))
	float Resistance = 0.f;

	/** 是否暴击预留；默认 false，基础攻击不随机暴击。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Damage")
	bool bCritical = false;

	/** 暴击倍率预留；仅在 bCritical=true 时生效。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Damage", meta=(ClampMin="1.0"))
	float CriticalMultiplier = 1.5f;
};

/** 一次伤害请求的处理结果；无论命中、格挡、目标已死亡均可安全读取。 */
USTRUCT(BlueprintType)
struct FNHRPGDamageResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") float BaseDamage = 0.f;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") float FinalDamage = 0.f;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") float AppliedDamage = 0.f;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") float RemainingHealth = 0.f;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") float MaxHealth = 0.f;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") ENHRPGDamageType DamageType = ENHRPGDamageType::Physical;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") bool bCritical = false;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") bool bApplied = false;
	UPROPERTY(BlueprintReadOnly, Category="Combat|Result") bool bKilled = false;
};
