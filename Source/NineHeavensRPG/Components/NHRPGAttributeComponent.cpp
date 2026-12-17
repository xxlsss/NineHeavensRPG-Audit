// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/NHRPGAttributeComponent.h"
#include "Combat/NHRPGDamageReceiver.h"
#include "GameFramework/Actor.h"

UNHRPGAttributeComponent::UNHRPGAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNHRPGAttributeComponent::BeginPlay()
{
	Super::BeginPlay();
	ClampInitialValues();
}

void UNHRPGAttributeComponent::ClampInitialValues()
{
	Level = FMath::Max(1, Level);
	Experience = FMath::Max(0, Experience);

	BaseExperienceToLevelUp = FMath::Max(1, BaseExperienceToLevelUp);
	ExperienceRequirementIncreasePerLevel = FMath::Max(0, ExperienceRequirementIncreasePerLevel);
	HealthPerLevel = FMath::Max(0.f, HealthPerLevel);
	ManaPerLevel = FMath::Max(0.f, ManaPerLevel);
	StaminaPerLevel = FMath::Max(0.f, StaminaPerLevel);

	MaxHealth = FMath::Max(0.f, MaxHealth);
	MaxMana = FMath::Max(0.f, MaxMana);
	MaxStamina = FMath::Max(0.f, MaxStamina);

	Health = FMath::Clamp(Health, 0.f, MaxHealth);
	Mana = FMath::Clamp(Mana, 0.f, MaxMana);
	Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);
}

float UNHRPGAttributeComponent::TakeDamage(float Amount)
{
	if (Amount <= 0.f || IsDead())
	{
		return 0.f;
	}

	// 遗留接口：Owner 是统一伤害接收者（玩家角色）时，必须路由到 Owner 的受击修正逻辑，避免绕过护盾。
	if (AActor* OwnerActor = GetOwner())
	{
		if (INHRPGDamageReceiver* Receiver = Cast<INHRPGDamageReceiver>(OwnerActor))
		{
			FNHRPGDamageInfo Info;
			Info.BaseDamage = Amount;
			Info.DamageType = ENHRPGDamageType::Physical;
			Info.DamageMultiplier = 1.f;
			Info.Defense = 0.f;
			Info.Resistance = 0.f;
			Info.bCritical = false;
			// 旧接口没有攻击者/来源：显式传 nullptr，成功伤害时由核心清空旧来源。
			return Receiver->ReceiveCombatDamage(Info, nullptr, nullptr).AppliedDamage;
		}
	}

	// Owner 不是统一接收者（木桩等普通非角色对象）：保留旧接口原始扣血语义，直接进入最终扣血核心。
	// 成功伤害时以 nullptr 来源在事件广播前清空旧来源；失败不更新。
	return ApplyFinalDamageInternal(Amount, nullptr);
}

float UNHRPGAttributeComponent::ApplyFinalDamageInternal(float FinalDamage, AActor* InDamageCauser)
{
	if (FinalDamage <= 0.f || IsDead())
	{
		return 0.f;
	}

	MaxHealth = FMath::Max(0.f, MaxHealth);
	Health = FMath::Clamp(Health, 0.f, MaxHealth);

	const float AppliedDamage = FMath::Min(Health, FinalDamage);
	if (AppliedDamage <= 0.f)
	{
		return 0.f;
	}

	Health = FMath::Max(0.f, Health - AppliedDamage);

	// 仅真正成功应用的伤害才更新来源；必须在 OnHealthChanged/OnDamaged/OnDied 广播之前完成。
	// nullptr/失效来源显式写 nullptr，避免把上一次攻击者误认为本次（致死）伤害来源。
	LastDamageCauser = IsValid(InDamageCauser) ? InDamageCauser : nullptr;

	OnHealthChanged.Broadcast(Health, MaxHealth);
	OnDamaged.Broadcast(AppliedDamage, Health);

	// 只在实际进入死亡状态时广播一次；死亡后后续 TakeDamage 在入口处直接返回。
	if (Health <= 0.f)
	{
		++DiedEventCount;
		OnDied.Broadcast(this);
	}

	return AppliedDamage;
}

FNHRPGDamageResult UNHRPGAttributeComponent::ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser)
{
	FNHRPGDamageResult Result;
	Result.BaseDamage = FMath::Max(0.f, DamageInfo.BaseDamage);
	Result.DamageType = DamageInfo.DamageType;
	Result.bCritical = DamageInfo.bCritical;
	Result.MaxHealth = FMath::Max(0.f, MaxHealth);
	Result.RemainingHealth = FMath::Clamp(Health, 0.f, Result.MaxHealth);
	Result.FinalDamage = 0.f;
	Result.AppliedDamage = 0.f;
	Result.bApplied = false;
	Result.bKilled = false;

	// 死亡目标不再接受有效伤害，也不重复触发死亡事件。
	if (IsDead() || Result.BaseDamage <= 0.f)
	{
		return Result;
	}

	// 简单占位公式：基础 × 倍率 × 暴击（可选）− 固定防御，再按抗性比例减免。
	float FinalDamage = Result.BaseDamage * FMath::Max(0.f, DamageInfo.DamageMultiplier);
	if (DamageInfo.bCritical)
	{
		FinalDamage *= FMath::Max(1.f, DamageInfo.CriticalMultiplier);
	}
	FinalDamage = FMath::Max(0.f, FinalDamage - FMath::Max(0.f, DamageInfo.Defense));
	FinalDamage *= 1.f - FMath::Clamp(DamageInfo.Resistance, 0.f, 0.95f);
	Result.FinalDamage = FinalDamage;
	if (FinalDamage <= KINDA_SMALL_NUMBER)
	{
		return Result;
	}

	const bool bWasAlive = !IsDead();
	const float Applied = ApplyFinalDamageInternal(FinalDamage, DamageCauser);
	Result.AppliedDamage = Applied;
	Result.RemainingHealth = FMath::Clamp(Health, 0.f, FMath::Max(0.f, MaxHealth));
	Result.MaxHealth = FMath::Max(0.f, MaxHealth);
	Result.bApplied = Applied > 0.f;
	Result.bKilled = bWasAlive && Result.bApplied && IsDead();
	return Result;
}

float UNHRPGAttributeComponent::RestoreHealth(float Amount)
{
	if (Amount <= 0.f || IsDead())
	{
		return 0.f;
	}

	MaxHealth = FMath::Max(0.f, MaxHealth);
	Health = FMath::Clamp(Health, 0.f, MaxHealth);

	const float Restored = FMath::Min(FMath::Max(0.f, MaxHealth - Health), Amount);
	if (Restored <= 0.f)
	{
		return 0.f;
	}

	Health += Restored;
	OnHealthChanged.Broadcast(Health, MaxHealth);
	return Restored;
}

float UNHRPGAttributeComponent::ConsumeMana(float Amount)
{
	if (Amount <= 0.f || IsDead())
	{
		return 0.f;
	}

	MaxMana = FMath::Max(0.f, MaxMana);
	Mana = FMath::Clamp(Mana, 0.f, MaxMana);

	const float Consumed = FMath::Min(Mana, Amount);
	if (Consumed <= 0.f)
	{
		return 0.f;
	}

	Mana = FMath::Max(0.f, Mana - Consumed);
	OnManaChanged.Broadcast(Mana, MaxMana);
	return Consumed;
}

float UNHRPGAttributeComponent::RestoreMana(float Amount)
{
	if (Amount <= 0.f || IsDead())
	{
		return 0.f;
	}

	MaxMana = FMath::Max(0.f, MaxMana);
	Mana = FMath::Clamp(Mana, 0.f, MaxMana);

	const float Restored = FMath::Min(FMath::Max(0.f, MaxMana - Mana), Amount);
	if (Restored <= 0.f)
	{
		return 0.f;
	}

	Mana += Restored;
	OnManaChanged.Broadcast(Mana, MaxMana);
	return Restored;
}

float UNHRPGAttributeComponent::ConsumeStamina(float Amount)
{
	if (Amount <= 0.f || IsDead())
	{
		return 0.f;
	}

	MaxStamina = FMath::Max(0.f, MaxStamina);
	Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);

	const float Consumed = FMath::Min(Stamina, Amount);
	if (Consumed <= 0.f)
	{
		return 0.f;
	}

	Stamina = FMath::Max(0.f, Stamina - Consumed);
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
	return Consumed;
}

float UNHRPGAttributeComponent::RestoreStamina(float Amount)
{
	if (Amount <= 0.f || IsDead())
	{
		return 0.f;
	}

	MaxStamina = FMath::Max(0.f, MaxStamina);
	Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);

	const float Restored = FMath::Min(FMath::Max(0.f, MaxStamina - Stamina), Amount);
	if (Restored <= 0.f)
	{
		return 0.f;
	}

	Stamina += Restored;
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
	return Restored;
}

int32 UNHRPGAttributeComponent::GetExperienceToNextLevel() const
{
	const int64 BaseRequired = static_cast<int64>(FMath::Max(1, BaseExperienceToLevelUp));
	const int64 PerLevelIncrease = static_cast<int64>(FMath::Max(0, ExperienceRequirementIncreasePerLevel));
	const int64 CompletedLevelUps = static_cast<int64>(FMath::Max(0, Level - 1));
	const int64 Required = BaseRequired + PerLevelIncrease * CompletedLevelUps;

	return static_cast<int32>(FMath::Clamp<int64>(Required, 1, TNumericLimits<int32>::Max()));
}

int32 UNHRPGAttributeComponent::AddExperience(int32 Amount)
{
	if (Amount <= 0 || IsDead())
	{
		return 0;
	}

	Experience = static_cast<int32>(
		FMath::Min<int64>(static_cast<int64>(Experience) + static_cast<int64>(Amount), TNumericLimits<int32>::Max()));

	int32 LevelsGained = 0;
	while (Experience >= GetExperienceToNextLevel())
	{
		const int32 RequiredExperience = GetExperienceToNextLevel();
		Experience -= RequiredExperience;

		if (!LevelUp())
		{
			break;
		}

		++LevelsGained;
	}

	OnExperienceChanged.Broadcast(Experience, GetExperienceToNextLevel());
	return LevelsGained;
}

bool UNHRPGAttributeComponent::LevelUp()
{
	if (IsDead() || Level >= TNumericLimits<int32>::Max())
	{
		return false;
	}

	++Level;
	MaxHealth += FMath::Max(0.f, HealthPerLevel);
	MaxMana += FMath::Max(0.f, ManaPerLevel);
	MaxStamina += FMath::Max(0.f, StaminaPerLevel);

	// 升级后恢复全部资源，保证新等级的战斗续航。
	Health = MaxHealth;
	Mana = MaxMana;
	Stamina = MaxStamina;

	OnLevelUp.Broadcast(Level);
	OnHealthChanged.Broadcast(Health, MaxHealth);
	OnManaChanged.Broadcast(Mana, MaxMana);
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
	OnExperienceChanged.Broadcast(Experience, GetExperienceToNextLevel());
	return true;
}

void UNHRPGAttributeComponent::SetCultivationRealm(ENHRPGCultivationRealm NewRealm)
{
	if (static_cast<uint8>(NewRealm) > static_cast<uint8>(ENHRPGCultivationRealm::SpiritTransformation))
	{
		return;
	}

	if (CultivationRealm == NewRealm)
	{
		return;
	}

	CultivationRealm = NewRealm;
	OnCultivationRealmChanged.Broadcast(CultivationRealm);
}

bool UNHRPGAttributeComponent::IsDead() const
{
	return Health <= 0.f;
}

float UNHRPGAttributeComponent::GetHealthPercent() const
{
	return MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 0.f;
}

float UNHRPGAttributeComponent::GetManaPercent() const
{
	return MaxMana > 0.f ? FMath::Clamp(Mana / MaxMana, 0.f, 1.f) : 0.f;
}

float UNHRPGAttributeComponent::GetStaminaPercent() const
{
	return MaxStamina > 0.f ? FMath::Clamp(Stamina / MaxStamina, 0.f, 1.f) : 0.f;
}
