#include "Skills/NHRPGSkillComponent.h"
#include "Skills/NHRPGSkillExecutor.h"
#include "Skills/NHRPGSkillSetDataAsset.h"
#include "Combat/NHRPGCombatComponent.h"
#include "Combat/NHRPGDamageDispatch.h"
#include "Components/NHRPGAttributeComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "NineHeavensRPG.h"
#include "TimerManager.h"

namespace
{
	const TCHAR* const JianXiuSkillSetPath = TEXT("/Game/NineHeavensRPG/Data/Skills/DA_NHRPG_JianXiuSkillSet.DA_NHRPG_JianXiuSkillSet");
}

UNHRPGSkillComponent::UNHRPGSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNHRPGSkillComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureSkillSetLoaded();
	EnsureRuntimeState();
	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill component ready: skillSet=%s slots=%d"), *GetNameSafe(SkillSet), GetSlotCount());
}

void UNHRPGSkillComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShieldTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void UNHRPGSkillComponent::EnsureSkillSetLoaded()
{
	if (SkillSet && SkillSet->Skills.Num() > 0)
	{
		return;
	}
	if (UNHRPGSkillSetDataAsset* Loaded = LoadObject<UNHRPGSkillSetDataAsset>(nullptr, JianXiuSkillSetPath))
	{
		SkillSet = Loaded;
	}
}

void UNHRPGSkillComponent::EnsureRuntimeState()
{
	const int32 Num = GetSlotCount();
	if (CooldownEndTimes.Num() != Num)
	{
		CooldownEndTimes.Init(0.f, Num);
	}
	if (CastCounts.Num() != Num)
	{
		CastCounts.Init(0, Num);
	}
}

bool UNHRPGSkillComponent::GetSkillDefinition(int32 SlotIndex, FNHRPGSkillDefinition& OutDefinition) const
{
	if (!SkillSet || !SkillSet->Skills.IsValidIndex(SlotIndex))
	{
		return false;
	}
	OutDefinition = SkillSet->Skills[SlotIndex];
	return true;
}

int32 UNHRPGSkillComponent::GetSlotCount() const
{
	return SkillSet ? SkillSet->Skills.Num() : 0;
}

int32 UNHRPGSkillComponent::GetCastCount(int32 SlotIndex) const
{
	return CastCounts.IsValidIndex(SlotIndex) ? CastCounts[SlotIndex] : 0;
}

FString UNHRPGSkillComponent::GetSkillDisplayName(int32 SlotIndex) const
{
	FNHRPGSkillDefinition Def;
	return GetSkillDefinition(SlotIndex, Def) ? Def.DisplayName : FString();
}

FString UNHRPGSkillComponent::GetSkillKeyHint(int32 SlotIndex) const
{
	FNHRPGSkillDefinition Def;
	return GetSkillDefinition(SlotIndex, Def) ? Def.InputKeyHint : FString();
}

FString UNHRPGSkillComponent::GetSkillIconGlyph(int32 SlotIndex) const
{
	FNHRPGSkillDefinition Def;
	return GetSkillDefinition(SlotIndex, Def) ? Def.IconGlyph : FString();
}

float UNHRPGSkillComponent::GetSkillManaCost(int32 SlotIndex) const
{
	FNHRPGSkillDefinition Def;
	return GetSkillDefinition(SlotIndex, Def) ? Def.ManaCost : 0.f;
}

float UNHRPGSkillComponent::GetSkillCooldownTotal(int32 SlotIndex) const
{
	FNHRPGSkillDefinition Def;
	return GetSkillDefinition(SlotIndex, Def) ? Def.Cooldown : 0.f;
}

float UNHRPGSkillComponent::GetSkillDamageMultiplier(int32 SlotIndex) const
{
	FNHRPGSkillDefinition Def;
	return GetSkillDefinition(SlotIndex, Def) ? Def.DamageMultiplier : 0.f;
}

float UNHRPGSkillComponent::GetRemainingCooldown(int32 SlotIndex) const
{
	if (!GetWorld() || !CooldownEndTimes.IsValidIndex(SlotIndex))
	{
		return 0.f;
	}
	return FMath::Max(0.f, CooldownEndTimes[SlotIndex] - GetWorld()->GetTimeSeconds());
}

bool UNHRPGSkillComponent::IsSkillOnCooldown(int32 SlotIndex) const
{
	return GetRemainingCooldown(SlotIndex) > KINDA_SMALL_NUMBER;
}

bool UNHRPGSkillComponent::EvaluateSkillCast(int32 SlotIndex, FString* OutReason) const
{
	auto Fail = [OutReason](const TCHAR* Reason) -> bool
	{
		if (OutReason) { *OutReason = Reason; }
		return false;
	};

	if (!SkillSet || !SkillSet->Skills.IsValidIndex(SlotIndex))
	{
		return Fail(TEXT("Blocked_NoSkill"));
	}
	if (!GetWorld() || UGameplayStatics::IsGamePaused(this))
	{
		return Fail(TEXT("Blocked_Paused"));
	}
	const UNHRPGAttributeComponent* Attr = GetOwnerAttributeComponent();
	if (!Attr || Attr->IsDead())
	{
		return Fail(TEXT("Blocked_OwnerDead"));
	}
	if (IsSkillOnCooldown(SlotIndex))
	{
		return Fail(TEXT("Blocked_Cooldown"));
	}
	const FNHRPGSkillDefinition& Def = SkillSet->Skills[SlotIndex];
	if (Def.ManaCost > 0.f && Attr->Mana + 0.001f < Def.ManaCost)
	{
		return Fail(TEXT("Blocked_NoMana"));
	}
	if (!NHRPGSkillExecutorFactory::Create(Def.SkillKind))
	{
		return Fail(TEXT("Blocked_NotImplemented"));
	}
	return true;
}

bool UNHRPGSkillComponent::CanCastSkill(int32 SlotIndex) const
{
	return EvaluateSkillCast(SlotIndex, nullptr);
}

FVector UNHRPGSkillComponent::ResolveCastDirection() const
{
	if (const AActor* OwnerActor = GetOwner())
	{
		const FVector Velocity = OwnerActor->GetVelocity();
		if (Velocity.Size2D() > 20.f)
		{
			return Velocity.GetSafeNormal2D();
		}
		return OwnerActor->GetActorForwardVector();
	}
	return FVector::ForwardVector;
}

bool UNHRPGSkillComponent::TryCastSkill(int32 SlotIndex)
{
	if (!GetOwner())
	{
		LastCastSlot = SlotIndex;
		LastCastOutcome = TEXT("Blocked_NoOwner");
		return false;
	}
	EnsureSkillSetLoaded();
	EnsureRuntimeState();

	FString Reason;
	if (!EvaluateSkillCast(SlotIndex, &Reason))
	{
		LastCastSlot = SlotIndex;
		LastCastOutcome = Reason;
		OnSkillCastFailed.Broadcast(SlotIndex, Reason);
		return false;
	}

	const FNHRPGSkillDefinition Def = SkillSet->Skills[SlotIndex];
	TUniquePtr<INHRPGSkillExecutor> Executor = NHRPGSkillExecutorFactory::Create(Def.SkillKind);
	if (!Executor)
	{
		LastCastSlot = SlotIndex;
		LastCastOutcome = TEXT("Blocked_NotImplemented");
		OnSkillCastFailed.Broadcast(SlotIndex, LastCastOutcome);
		return false;
	}

	FNHRPGSkillCastContext Context;
	Context.Origin = GetOwner()->GetActorLocation();
	Context.Direction = ResolveCastDirection();
	Context.Instigator = GetOwner();
	Context.SlotIndex = SlotIndex;

	if (!Executor->CanExecute(*this, Def, Context))
	{
		LastCastSlot = SlotIndex;
		LastCastOutcome = TEXT("Blocked_Prerequisite");
		OnSkillCastFailed.Broadcast(SlotIndex, LastCastOutcome);
		return false;
	}

	// 校验全部通过后才扣灵力 / 进入冷却 / 执行；失败路径不产生任何消耗。
	UNHRPGAttributeComponent* Attr = GetOwnerAttributeComponent();
	if (!Attr || Attr->IsDead())
	{
		LastCastSlot = SlotIndex;
		LastCastOutcome = TEXT("Blocked_OwnerDead");
		OnSkillCastFailed.Broadcast(SlotIndex, LastCastOutcome);
		return false;
	}
	float Consumed = 0.f;
	if (Def.ManaCost > 0.f)
	{
		Consumed = Attr->ConsumeMana(Def.ManaCost);
		if (Consumed + 0.001f < Def.ManaCost)
		{
			LastCastSlot = SlotIndex;
			LastCastOutcome = TEXT("Blocked_NoMana");
			OnSkillCastFailed.Broadcast(SlotIndex, LastCastOutcome);
			return false;
		}
	}

	const float Now = GetWorld()->GetTimeSeconds();
	CooldownEndTimes[SlotIndex] = Now + FMath::Max(0.f, Def.Cooldown);
	++CastCounts[SlotIndex];
	LastCastSlot = SlotIndex;
	LastCastOutcome = TEXT("Cast");

	OnSkillCast.Broadcast(SlotIndex, Def.SkillId);
	OnSkillStateChanged.Broadcast(SlotIndex, TEXT("Cast"));
	const bool bExecuted = Executor->Execute(*this, Def, Context);
	if (!bExecuted)
	{
		LastCastOutcome = TEXT("Failed_Execution");
		OnSkillCastFailed.Broadcast(SlotIndex, LastCastOutcome);
		UE_LOG(LogNineHeavensRPG, Warning, TEXT("NHRPG skill execution failed: slot=%d id=%s"), SlotIndex, *Def.SkillId.ToString());
		return false;
	}

	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill cast: slot=%d id=%s manaCost=%.1f manaConsumed=%.1f remainingMana=%.1f cooldown=%.2f attackPower=%.1f multiplier=%.2f"),
		SlotIndex, *Def.SkillId.ToString(), Def.ManaCost, Consumed, Attr ? Attr->Mana : -1.f, Def.Cooldown, GetAttackPower(), Def.DamageMultiplier);
	return true;
}

UNHRPGAttributeComponent* UNHRPGSkillComponent::GetOwnerAttributeComponent() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor ? OwnerActor->FindComponentByClass<UNHRPGAttributeComponent>() : nullptr;
}

float UNHRPGSkillComponent::GetAttackPower() const
{
	if (const AActor* OwnerActor = GetOwner())
	{
		if (const UNHRPGCombatComponent* CombatComp = OwnerActor->FindComponentByClass<UNHRPGCombatComponent>())
		{
			return FMath::Max(0.f, CombatComp->AttackDamage);
		}
	}
	return 20.f;
}

FNHRPGDamageResult UNHRPGSkillComponent::ApplySkillDamageToActor(AActor* TargetActor, const FNHRPGSkillDefinition& Definition) const
{
	if (!TargetActor)
	{
		return FNHRPGDamageResult();
	}
	UNHRPGAttributeComponent* TargetAttr = TargetActor->FindComponentByClass<UNHRPGAttributeComponent>();
	if (!TargetAttr || TargetAttr->IsDead())
	{
		return FNHRPGDamageResult();
	}
	FNHRPGDamageInfo Info;
	Info.BaseDamage = GetAttackPower();
	Info.DamageType = Definition.DamageType;
	Info.DamageMultiplier = FMath::Max(0.f, Definition.DamageMultiplier);
	Info.Defense = 0.f;
	Info.Resistance = 0.f;
	Info.bCritical = false;
	FNHRPGDamageDispatchRequest Request;
	Request.TargetActor = TargetActor;
	Request.DamageInfo = Info;
	Request.DamageInstigator = GetOwner();
	Request.DamageCauser = GetOwner();
	return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
}

void UNHRPGSkillComponent::ActivateShield(float Duration, float DamageReduction)
{
	if (!GetWorld())
	{
		return;
	}
	const float ClampedDuration = FMath::Max(0.f, Duration);
	if (ClampedDuration <= KINDA_SMALL_NUMBER)
	{
		EndShield();
		return;
	}
	bShieldActive = true;
	ShieldReduction = FMath::Clamp(DamageReduction, 0.f, 0.95f);
	ShieldEndTime = GetWorld()->GetTimeSeconds() + ClampedDuration;
	GetWorld()->GetTimerManager().SetTimer(ShieldTimerHandle, this, &UNHRPGSkillComponent::EndShield, ClampedDuration, false);
	OnSkillStateChanged.Broadcast(3, TEXT("ShieldStarted"));
	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill shield activated: duration=%.2f damageReduction=%.2f"), ClampedDuration, ShieldReduction);
}

void UNHRPGSkillComponent::EndShield()
{
	if (!bShieldActive)
	{
		return;
	}
	bShieldActive = false;
	ShieldReduction = 0.f;
	ShieldEndTime = 0.f;
	OnSkillStateChanged.Broadcast(3, TEXT("ShieldEnded"));
	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill shield ended."));
}

bool UNHRPGSkillComponent::IsShieldActive() const
{
	if (!bShieldActive)
	{
		return false;
	}
	if (const UNHRPGAttributeComponent* Attr = GetOwnerAttributeComponent())
	{
		return !Attr->IsDead();
	}
	return true;
}

float UNHRPGSkillComponent::GetShieldRemainingTime() const
{
	if (!IsShieldActive() || !GetWorld())
	{
		return 0.f;
	}
	return FMath::Max(0.f, ShieldEndTime - GetWorld()->GetTimeSeconds());
}

void UNHRPGSkillComponent::ModifyIncomingDamage(FNHRPGDamageInfo& InOutDamageInfo) const
{
	if (IsShieldActive())
	{
		InOutDamageInfo.DamageMultiplier *= FMath::Clamp(1.f - ShieldReduction, 0.f, 1.f);
	}
}
