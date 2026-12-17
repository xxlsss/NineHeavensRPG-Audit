#include "Combat/NHRPGCombatComponent.h"
#include "Combat/NHRPGDamageDispatch.h"
#include "Components/NHRPGAttributeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "NineHeavensRPG.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

UNHRPGCombatComponent::UNHRPGCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 现有官方 Unarmed 攻击动画作为临时占位；后续可替换为原创剑修 Montage/AnimSequence。
	static ConstructorHelpers::FObjectFinder<UAnimSequence> PlaceholderAttackAnim(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	if (PlaceholderAttackAnim.Succeeded())
	{
		AttackAnimation = PlaceholderAttackAnim.Object;
	}
}

bool UNHRPGCombatComponent::CanBasicAttack() const
{
	if (!GetWorld() || !GetOwner() || GetOwner()->IsPendingKillPending())
	{
		return false;
	}

	if (UGameplayStatics::IsGamePaused(this))
	{
		return false;
	}

	if (const UNHRPGAttributeComponent* OwnerAttributes = GetOwner()->FindComponentByClass<UNHRPGAttributeComponent>())
	{
		if (OwnerAttributes->IsDead())
		{
			return false;
		}
	}

	if (bHasAttacked)
	{
		const float Cooldown = FMath::Max(0.05f, AttackCooldown);
		if (GetWorld()->GetTimeSeconds() - LastAttackTime < Cooldown - KINDA_SMALL_NUMBER)
		{
			return false;
		}
	}

	return true;
}

float UNHRPGCombatComponent::GetRemainingCooldown() const
{
	if (!bHasAttacked || !GetWorld())
	{
		return 0.f;
	}
	return FMath::Max(0.f, FMath::Max(0.05f, AttackCooldown) - (GetWorld()->GetTimeSeconds() - LastAttackTime));
}

FNHRPGDamageInfo UNHRPGCombatComponent::BuildDamageInfo() const
{
	FNHRPGDamageInfo Info;
	Info.BaseDamage = FMath::Max(0.f, AttackDamage);
	Info.DamageType = ENHRPGDamageType::Physical;
	Info.DamageMultiplier = FMath::Max(0.f, AttackDamageMultiplier);
	Info.Defense = 0.f;
	Info.Resistance = 0.f;
	Info.bCritical = false;
	Info.CriticalMultiplier = FMath::Max(1.f, CriticalMultiplier);
	return Info;
}

bool UNHRPGCombatComponent::TryBasicAttack()
{
	if (!GetOwner() || !GetWorld())
	{
		LastAttackOutcome = TEXT("Blocked_NoOwner");
		return false;
	}

	if (UGameplayStatics::IsGamePaused(this))
	{
		LastAttackOutcome = TEXT("Blocked_Paused");
		return false;
	}

	if (const UNHRPGAttributeComponent* OwnerAttributes = GetOwner()->FindComponentByClass<UNHRPGAttributeComponent>())
	{
		if (OwnerAttributes->IsDead())
		{
			LastAttackOutcome = TEXT("Blocked_OwnerDead");
			return false;
		}
	}

	if (bHasAttacked)
	{
		const float Cooldown = FMath::Max(0.05f, AttackCooldown);
		const float Elapsed = GetWorld()->GetTimeSeconds() - LastAttackTime;
		if (Elapsed < Cooldown - KINDA_SMALL_NUMBER)
		{
			LastAttackOutcome = TEXT("Blocked_Cooldown");
			return false;
		}
	}

	// 被接受的挥击：记录开始时间并立即进入冷却；未命中也消耗本次攻击与冷却。
	bHasAttacked = true;
	LastAttackTime = GetWorld()->GetTimeSeconds();
	++AttackExecutionCount;
	LastHitActor = nullptr;
	LastDamageResult = FNHRPGDamageResult();
	LastAttackOutcome = TEXT("Miss_NoTarget");

	OnAttackStarted.Broadcast();
	PlayAttackFeedback();
	ResolveBasicAttack();

	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG basic attack executed: count=%d outcome=%s remainingHealth=%.1f applied=%.1f"),
		AttackExecutionCount, *LastAttackOutcome, LastDamageResult.RemainingHealth, LastDamageResult.AppliedDamage);
	OnAttackResolved.Broadcast(LastAttackOutcome == TEXT("Hit"));
	return true;
}

void UNHRPGCombatComponent::PlayAttackFeedback()
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	// 临时占位动画：官方 Unarmed 攻击序列；完整剑修 Montage/原创音效留待后续制作。
	if (AttackAnimation)
	{
		if (USkeletalMeshComponent* MeshComp = OwnerActor->FindComponentByClass<USkeletalMeshComponent>())
		{
			MeshComp->PlayAnimation(AttackAnimation, false);
		}
	}

	if (AttackSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AttackSound, OwnerActor->GetActorLocation(), FRotator::ZeroRotator, AttackSoundVolume);
	}
}

void UNHRPGCombatComponent::ResolveBasicAttack()
{
	const AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!OwnerActor || !World)
	{
		LastAttackOutcome = TEXT("Miss_NoWorld");
		return;
	}

	const FVector Forward = OwnerActor->GetActorForwardVector();
	const FVector Start = OwnerActor->GetActorLocation()
		+ Forward * FMath::Max(0.f, AttackOriginForwardOffset)
		+ FVector(0.f, 0.f, AttackOriginHeightOffset);
	const FVector End = Start + Forward * FMath::Max(10.f, AttackRange);
	const float Radius = FMath::Max(1.f, AttackSweepRadius);

	FCollisionQueryParams Params(FName(TEXT("NHRPGCombatBasicAttack")), false, OwnerActor);
	Params.AddIgnoredActor(OwnerActor);

	FHitResult Hit;
	const bool bHit = World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Radius), Params);
	AActor* HitActor = bHit ? Hit.GetActor() : nullptr;
	if (!HitActor)
	{
		LastAttackOutcome = TEXT("Miss_NoTarget");
		return;
	}

	LastHitActor = HitActor;

	if (HitActor == OwnerActor)
	{
		// 正常情况下 ECC_Pawn Sweep 的 IgnoreActor 已排除自身；双重保险，不允许自伤。
		LastAttackOutcome = TEXT("Miss_Self");
		return;
	}

	// 首个阻挡命中不是带属性组件的可伤害目标（如墙体、门、装饰物）时，本次攻击被阻挡，不穿透。
	UNHRPGAttributeComponent* TargetAttributes = HitActor->FindComponentByClass<UNHRPGAttributeComponent>();
	if (!TargetAttributes)
	{
		LastAttackOutcome = TEXT("Miss_BlockedByWorld");
		return;
	}

	if (TargetAttributes->IsDead())
	{
		LastAttackOutcome = TEXT("Miss_DeadTarget");
		return;
	}

	// 每次 TryBasicAttack 只调用一次单目标 Sweep 与一次统一伤害分发，同一次挥击不会对同一目标重复结算。
	const FNHRPGDamageInfo Info = BuildDamageInfo();
	FNHRPGDamageDispatchRequest Request;
	Request.TargetActor = HitActor;
	Request.DamageInfo = Info;
	Request.DamageInstigator = GetOwner();
	Request.DamageCauser = GetOwner();
	LastDamageResult = NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
	if (LastDamageResult.bApplied)
	{
		LastAttackOutcome = TEXT("Hit");
		++HitApplicationCount;
	}
	else
	{
		LastAttackOutcome = TEXT("Miss_ZeroDamage");
	}
}
