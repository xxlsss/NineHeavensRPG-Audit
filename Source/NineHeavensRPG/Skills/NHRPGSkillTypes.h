#pragma once

#include "CoreMinimal.h"
#include "Combat/NHRPGCombatTypes.h"
#include "NHRPGSkillTypes.generated.h"

/** 通用技能执行形态；新增技能只需增加形态与对应执行器/数据条目。 */
UENUM(BlueprintType)
enum class ENHRPGSkillKind : uint8
{
	QiBladeLine		UMETA(DisplayName = "直线剑气"),
	BladeRing		UMETA(DisplayName = "环形范围"),
	QiDash			UMETA(DisplayName = "方向突进"),
	QiShield		UMETA(DisplayName = "自身护盾")
};

/**
 * 单个技能的纯数据定义（放在 UNHRPGSkillSetDataAsset 中，与执行逻辑分离）。
 * 技能实际伤害 = 角色当前攻击力（UNHRPGCombatComponent::AttackDamage）× DamageMultiplier。
 */
USTRUCT(BlueprintType)
struct FNHRPGSkillDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Identity") FName SkillId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Identity") FString DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Identity") FString Description;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Identity") FString InputKeyHint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Identity") FString IconGlyph;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Execution") ENHRPGSkillKind SkillKind = ENHRPGSkillKind::QiBladeLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Cost", meta=(ClampMin="0.0")) float ManaCost = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Cooldown", meta=(ClampMin="0.0")) float Cooldown = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Damage", meta=(ClampMin="0.0")) float DamageMultiplier = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Damage") ENHRPGDamageType DamageType = ENHRPGDamageType::Physical;

	/** 直线弹道最大行程（cm）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Geometry", meta=(ClampMin="10.0")) float Range = 900.f;
	/** 弹道碰撞球半径 / 环斩半径 / 突进路径判定半径（cm）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Geometry", meta=(ClampMin="1.0")) float Radius = 35.f;
	/** 弹道飞行速度（cm/s）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Geometry", meta=(ClampMin="1.0")) float Speed = 1800.f;
	/** 突进最大位移（cm）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Geometry", meta=(ClampMin="0.0")) float DashDistance = 600.f;
	/** 护盾持续时间（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Defense", meta=(ClampMin="0.0")) float ShieldDuration = 5.f;
	/** 护盾减伤比例 [0, 0.95]。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill|Defense", meta=(ClampMin="0.0", ClampMax="0.95")) float ShieldDamageReduction = 0.5f;
};

/** 每次施法由技能组件构造并交给执行器的上下文（非 USTRUCT，仅 C++ 内部使用）。 */
struct FNHRPGSkillCastContext
{
	FVector Origin = FVector::ZeroVector;
	FVector Direction = FVector::ForwardVector;
	TWeakObjectPtr<AActor> Instigator;
	int32 SlotIndex = -1;
};
