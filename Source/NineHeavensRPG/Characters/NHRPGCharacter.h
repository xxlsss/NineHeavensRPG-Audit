// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Combat/NHRPGCombatTypes.h"
#include "Combat/NHRPGDamageReceiver.h"
#include "Skills/NHRPGSkillComponent.h"
#include "Characters/ThirdPersonCharacter.h"
#include "NHRPGCharacter.generated.h"

class UNHRPGCombatComponent;
class UNHRPGAttributeComponent;
class USkeletalMesh;

/** 玩家角色对外暴露的简化移动状态（用于移动状态查询与后续动画/UI 接入）。 */
UENUM(BlueprintType)
enum class ENHRPGMovementState : uint8
{
	Idle	UMETA(DisplayName = "待机"),
	Walking	UMETA(DisplayName = "行走"),
	Jumping	UMETA(DisplayName = "跳跃"),
	Falling	UMETA(DisplayName = "下落"),
	Dead	UMETA(DisplayName = "死亡")
};

/**
 * 《九霄传奇》玩家角色。
 *
 * 继承官方模板的 ATP_ThirdPersonCharacter，复用已经验证过的 WASD 移动、鼠标视角、
 * 空格跳跃、朝向控制与弹簧臂摄像机。新增内容：
 *  - 独立属性组件 UNHRPGAttributeComponent（生命、法力、体力、等级、经验、境界）
 *  - 可配置的摄像机臂长与碰撞探测半径，显式开启摄像机碰撞收缩
 *  - 角色受伤接口、死亡处理（停止移动与跳跃，阻止死亡后继续移动/跳跃）
 *  - 移动状态查询与 Blueprint 可调用接口
 *
 * 不实现锁定目标、战斗镜头或复杂战斗逻辑。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API ANHRPGCharacter : public ATP_ThirdPersonCharacter, public INHRPGDamageReceiver
{
	GENERATED_BODY()

public:
	ANHRPGCharacter();

	/** 玩家属性组件。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Attributes")
	TObjectPtr<UNHRPGAttributeComponent> AttributeComponent;

	/** 战斗组件：基础近战攻击触发、冷却与判定（伤害由属性组件统一处理）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<UNHRPGCombatComponent> CombatComponent;

	/** 通用技能组件：四槽技能、独立冷却、灵力消耗与护盾状态（基础攻击仍由 CombatComponent 管理）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skills")
	TObjectPtr<UNHRPGSkillComponent> SkillComponent;

	// ---------- 摄像机配置 ----------

	/** 期望的摄像机臂长（厘米）；运行时会被钳制在 [MinCameraArmLength, MaxCameraArmLength]。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera", meta=(ClampMin="100.0", ClampMax="2000.0"))
	float CameraArmLength = 400.f;

	/** 允许配置的最小摄像机臂长（厘米）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera", meta=(ClampMin="50.0", ClampMax="1000.0"))
	float MinCameraArmLength = 150.f;

	/** 允许配置的最大摄像机臂长（厘米）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera", meta=(ClampMin="100.0", ClampMax="5000.0"))
	float MaxCameraArmLength = 1200.f;

	/** 弹簧臂碰撞探测球半径（厘米）；与 bDoCollisionTest 一起防止摄像机穿入墙体或角色内部。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera", meta=(ClampMin="1.0", ClampMax="64.0"))
	float CameraProbeSize = 12.f;

	// ---------- 移动状态查询配置 ----------

	/** 速度超过该阈值才算在移动（厘米/秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|State", meta=(ClampMin="0.0", ClampMax="500.0"))
	float MovingSpeedThreshold = 10.f;

	// ---------- 玩家接口 ----------

	/**
	 * 旧玩家受伤接口（保留 BlueprintCallable 签名）：经统一伤害分发入口进入角色接收/护盾修正/统一公式；
	 * 无攻击者、无来源，成功造成伤害时清空旧来源；返回实际扣除的生命值。
	 */
	UFUNCTION(BlueprintCallable, Category="Combat")
	float ApplyDamage(float Amount);

	/** 统一战斗伤害入口（与木桩/未来怪物共用属性组件实现）；返回本次伤害处理结果。 */
	UFUNCTION(BlueprintCallable, Category="Combat")
	FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);

	/** INHRPGDamageReceiver：统一接收入口，转发现有角色受击实现（护盾修正只执行一次）。 */
	virtual FNHRPGDamageResult ReceiveCombatDamage(
		const FNHRPGDamageInfo& DamageInfo,
		AActor* DamageInstigator,
		AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category="Combat")
	UNHRPGCombatComponent* GetCombatComponent() const { return CombatComponent; }

	UFUNCTION(BlueprintPure, Category="Skills")
	UNHRPGSkillComponent* GetSkillComponent() const { return SkillComponent; }

	/** 获取属性组件（Blueprint 可读）。 */
	UFUNCTION(BlueprintPure, Category="Attributes")
	UNHRPGAttributeComponent* GetAttributeComponent() const { return AttributeComponent; }

	/** 是否处于死亡状态（以属性组件的生命值为唯一数据源）。 */
	UFUNCTION(BlueprintPure, Category="State")
	bool IsDead() const;

	/** 查询当前简化移动状态。 */
	UFUNCTION(BlueprintPure, Category="Movement")
	ENHRPGMovementState GetMovementState() const;

	/** 是否正在移动（行走、跳跃或下落，不含待机/死亡）。 */
	UFUNCTION(BlueprintPure, Category="Movement")
	bool IsCharacterMoving() const;

	/** 设置并立即应用摄像机臂长（厘米），自动钳制到允许范围。 */
	UFUNCTION(BlueprintCallable, Category="Camera")
	void SetCameraArmLength(float NewArmLength);

	/** 获取当前生效的期望摄像机臂长（厘米）。 */
	UFUNCTION(BlueprintPure, Category="Camera")
	float GetCameraArmLength() const { return CameraArmLength; }

	/** 替换角色外观（骨骼网格与动画蓝图）；传 nullptr 表示保持当前配置。用于后续替换为原创写实角色。 */
	UFUNCTION(BlueprintCallable, Category="Visual")
	void SetCharacterVisuals(USkeletalMesh* NewMesh, TSubclassOf<UAnimInstance> NewAnimClass);

	// ACharacter interface
	virtual void Jump() override;

	// ATP_ThirdPersonCharacter interface
	virtual void DoMove(float Right, float Forward) override;
	virtual void DoJumpStart() override;

protected:
	virtual void BeginPlay() override;

	/** 属性组件进入死亡状态时的角色处理：停止移动与跳跃，保留镜头观察。 */
	UFUNCTION()
	void HandleDied(UNHRPGAttributeComponent* DeadComponent);

	/** 把配置的臂长、探测半径与碰撞开关应用到 SpringArm。 */
	void ApplyCameraSettings();
};
