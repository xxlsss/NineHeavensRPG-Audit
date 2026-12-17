#include "Skills/NHRPGSkillExecutor.h"
#include "Skills/NHRPGSkillComponent.h"
#include "Skills/NHRPGSkillEffectActor.h"
#include "Skills/NHRPGQiBladeProjectile.h"
#include "Combat/NHRPGCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/NHRPGAttributeComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NineHeavensRPG.h"

// 2.6.2 剑气斩；2.6.3 剑影环斩 / 御剑突进 / 剑气护体。
// 所有伤害都经 UNHRPGAttributeComponent::ApplyCombatDamage 统一结算；本文件只负责“技能怎么执行”。
namespace
{
	const FLinearColor QiBladeColor(0.180f, 0.880f, 1.000f, 1.f);
	const FLinearColor BladeRingColor(1.000f, 0.780f, 0.320f, 1.f);
	const FLinearColor QiDashColor(0.420f, 0.900f, 1.000f, 1.f);
	const FLinearColor QiShieldColor(1.000f, 0.820f, 0.380f, 1.f);

	FVector FlattenedDirection(const FVector& InDirection, const AActor* FallbackOwner)
	{
		FVector Dir = FVector(InDirection.X, InDirection.Y, 0.f).GetSafeNormal();
		if (Dir.IsNearlyZero() && FallbackOwner)
		{
			Dir = FallbackOwner->GetActorForwardVector().GetSafeNormal2D();
			if (Dir.IsNearlyZero())
			{
				Dir = FVector::ForwardVector;
			}
		}
		return Dir;
	}

	float ResolveOwnerHalfHeight(const AActor* Owner, float Fallback)
	{
		if (const ACharacter* Character = Cast<ACharacter>(Owner))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				return Capsule->GetScaledCapsuleHalfHeight();
			}
		}
		return Fallback;
	}

	// ---------------- 剑气斩：直线弹道 ----------------
	class FQiBladeLineExecutor final : public INHRPGSkillExecutor
	{
	public:
		virtual bool Execute(UNHRPGSkillComponent& Component, const FNHRPGSkillDefinition& Definition, const FNHRPGSkillCastContext& Context) override
		{
			AActor* Owner = Component.GetOwner();
			UWorld* World = Component.GetWorld();
			if (!Owner || !World)
			{
				return false;
			}
			const FVector Dir = FlattenedDirection(Context.Direction, Owner);
			const float SpawnOffset = FMath::Max(60.f, Definition.Radius);
			// 弹道生成在角色前方，最大行程按“从施法者起算”的 Range 扣除该前移量。
			const float ProjectileMaxDistance = FMath::Max(10.f, Definition.Range - SpawnOffset);
			const FVector SpawnLocation = Context.Origin + Dir * SpawnOffset + FVector(0.f, 0.f, 10.f);

			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = Owner;
			SpawnParams.Instigator = Cast<APawn>(Owner);
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ANHRPGQiBladeProjectile* Projectile = World->SpawnActor<ANHRPGQiBladeProjectile>(ANHRPGQiBladeProjectile::StaticClass(), SpawnLocation, Dir.Rotation(), SpawnParams);
			if (!Projectile)
			{
				return false;
			}
			Projectile->InitializeProjectile(Owner, Component.GetAttackPower(), Definition, Dir, ProjectileMaxDistance);
			UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill QiBladeLine executed: spawn=%s range=%.1f speed=%.1f radius=%.1f"),
				*SpawnLocation.ToCompactString(), Definition.Range, Definition.Speed, Definition.Radius);
			return true;
		}
	};

	// ---------------- 剑影环斩：环形范围（全部合法目标各结算一次，隔墙无效） ----------------
	class FBladeRingExecutor final : public INHRPGSkillExecutor
	{
	public:
		virtual bool Execute(UNHRPGSkillComponent& Component, const FNHRPGSkillDefinition& Definition, const FNHRPGSkillCastContext& Context) override
		{
			AActor* Owner = Component.GetOwner();
			UWorld* World = Component.GetWorld();
			if (!Owner || !World)
			{
				return false;
			}
			const float Radius = FMath::Max(1.f, Definition.Radius);
			const FVector Origin = Context.Origin;

			FCollisionQueryParams OverlapParams(NAME_None, false, Owner);
			TArray<FOverlapResult> Overlaps;
			World->OverlapMultiByChannel(Overlaps, Origin, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Radius), OverlapParams);

			int32 DamagedCount = 0;
			int32 BlockedByWallCount = 0;
			TSet<AActor*> Processed;
			for (const FOverlapResult& Overlap : Overlaps)
			{
				AActor* TargetActor = Overlap.GetActor();
				if (!TargetActor || TargetActor == Owner || Processed.Contains(TargetActor))
				{
					continue;
				}
				Processed.Add(TargetActor);

				UNHRPGAttributeComponent* TargetAttr = TargetActor->FindComponentByClass<UNHRPGAttributeComponent>();
				if (!TargetAttr || TargetAttr->IsDead())
				{
					continue;
				}

				// 环形剑气不穿墙：施法者到目标中心被静态阻挡则跳过该目标。
				FCollisionQueryParams LineOfSightParams(NAME_None, false, Owner);
				LineOfSightParams.AddIgnoredActor(TargetActor);
				FHitResult SightHit;
				if (World->LineTraceSingleByChannel(SightHit, Origin, TargetActor->GetActorLocation(), ECC_Visibility, LineOfSightParams))
				{
					++BlockedByWallCount;
					UE_LOG(LogNineHeavensRPG, Verbose, TEXT("NHRPG skill BladeRing skipped blocked target: %s blockedBy=%s"), *GetNameSafe(TargetActor), *GetNameSafe(SightHit.GetActor()));
					continue;
				}

				const FNHRPGDamageResult Result = Component.ApplySkillDamageToActor(TargetActor, Definition);
				if (Result.bApplied)
				{
					++DamagedCount;
				}
				UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill BladeRing hit: target=%s applied=%.1f remaining=%.1f killed=%d"),
					*GetNameSafe(TargetActor), Result.AppliedDamage, Result.RemainingHealth, Result.bKilled ? 1 : 0);
			}

			// 占位环形视觉：脚下圆盘，自内向外扩张到 Radius。
			const float FeetZ = Origin.Z - ResolveOwnerHalfHeight(Owner, 92.f) + 4.f;
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = Owner;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ANHRPGSkillEffectActor* Ring = World->SpawnActor<ANHRPGSkillEffectActor>(ANHRPGSkillEffectActor::StaticClass(), FVector(Origin.X, Origin.Y, FeetZ), FRotator::ZeroRotator, SpawnParams))
			{
				Ring->InitializeRing(FVector(Origin.X, Origin.Y, FeetZ), Radius, BladeRingColor, 0.35f);
			}

			UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill BladeRing executed: radius=%.1f damaged=%d blockedByWall=%d"), Radius, DamagedCount, BlockedByWallCount);
			return true;
		}
	};

	// ---------------- 御剑突进：沿施法方向位移，路径上每个合法目标各受击一次 ----------------
	class FQiDashExecutor final : public INHRPGSkillExecutor
	{
	public:
		virtual bool Execute(UNHRPGSkillComponent& Component, const FNHRPGSkillDefinition& Definition, const FNHRPGSkillCastContext& Context) override
		{
			AActor* Owner = Component.GetOwner();
			UWorld* World = Component.GetWorld();
			if (!Owner || !World)
			{
				return false;
			}
			const FVector Dir = FlattenedDirection(Context.Direction, Owner);
			const float MaxDistance = FMath::Max(0.f, Definition.DashDistance);
			const FVector Start = Owner->GetActorLocation();

			// 1) 位移扫掠：自身胶囊略收缩以避开地面接触；可承伤目标（木桩/角色）不阻挡位移，墙体/世界几何阻挡。
			FCollisionShape MoveShape = FCollisionShape::MakeSphere(FMath::Clamp(Definition.Radius, 20.f, 80.f));
			if (const ACharacter* Character = Cast<ACharacter>(Owner))
			{
				if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
				{
					const float CapsuleRadius = FMath::Max(1.f, Capsule->GetScaledCapsuleRadius() * 0.95f);
					const float CapsuleHalfHeight = FMath::Max(CapsuleRadius + 1.f, Capsule->GetScaledCapsuleHalfHeight() - 4.f);
					MoveShape = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);
				}
			}

			FCollisionQueryParams MoveParams(NAME_None, false, Owner);
			FVector FinalLocation = Start;
			float Remaining = MaxDistance;
			bool bBlockedByWall = false;
			for (int32 Iteration = 0; Iteration < 64 && Remaining > 0.01f; ++Iteration)
			{
				const FVector Target = FinalLocation + Dir * Remaining;
				FHitResult Hit;
				if (!World->SweepSingleByChannel(Hit, FinalLocation, Target, FQuat::Identity, ECC_Pawn, MoveShape, MoveParams))
				{
					FinalLocation = Target;
					Remaining = 0.f;
					break;
				}
				AActor* HitActor = Hit.GetActor();
				if (HitActor && HitActor != Owner && HitActor->FindComponentByClass<UNHRPGAttributeComponent>())
				{
					// 可承伤目标：穿过继续位移，后续仍会被路径伤害判定命中。
					MoveParams.AddIgnoredActor(HitActor);
					continue;
				}
				FinalLocation = Hit.bStartPenetrating ? FinalLocation : Hit.Location - Dir * 0.5f;
				bBlockedByWall = true;
				break;
			}

			const float MovedDistance = FVector::Dist2D(Start, FinalLocation);
			if (MovedDistance > 0.5f)
			{
				Owner->SetActorLocation(FinalLocation, false, nullptr, ETeleportType::TeleportPhysics);
				if (ACharacter* Character = Cast<ACharacter>(Owner))
				{
					if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
					{
						Movement->StopMovementImmediately();
					}
				}
			}

			// 2) 路径伤害：沿“实际移动路径”用 Radius 球体扫掠，逐个命中可承伤目标；被墙体阻挡即停止。
			int32 DamagedCount = 0;
			if (MovedDistance > 0.5f)
			{
				FCollisionQueryParams DamageParams(NAME_None, false, Owner);
				const FCollisionShape DamageShape = FCollisionShape::MakeSphere(FMath::Max(1.f, Definition.Radius));
				for (int32 Iteration = 0; Iteration < 64; ++Iteration)
				{
					FHitResult Hit;
					if (!World->SweepSingleByChannel(Hit, Start, FinalLocation, FQuat::Identity, ECC_Pawn, DamageShape, DamageParams))
					{
						break;
					}
					AActor* HitActor = Hit.GetActor();
					if (!HitActor)
					{
						break;
					}
					UNHRPGAttributeComponent* TargetAttr = HitActor->FindComponentByClass<UNHRPGAttributeComponent>();
					if (!TargetAttr)
					{
						// 非承伤阻挡物（墙/地面）：突进路径到此为止，不穿透。
						break;
					}
					DamageParams.AddIgnoredActor(HitActor);
					if (HitActor == Owner || TargetAttr->IsDead())
					{
						continue;
					}
					const FNHRPGDamageResult Result = Component.ApplySkillDamageToActor(HitActor, Definition);
					if (Result.bApplied)
					{
						++DamagedCount;
					}
					UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill QiDash hit: target=%s applied=%.1f remaining=%.1f killed=%d"),
						*GetNameSafe(HitActor), Result.AppliedDamage, Result.RemainingHealth, Result.bKilled ? 1 : 0);
				}
			}

			// 3) 占位残影视觉：沿实际路径的长条。
			if (MovedDistance > 1.f)
			{
				FActorSpawnParameters SpawnParams;
				SpawnParams.Owner = Owner;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				if (ANHRPGSkillEffectActor* Streak = World->SpawnActor<ANHRPGSkillEffectActor>(ANHRPGSkillEffectActor::StaticClass(), Start, FRotator::ZeroRotator, SpawnParams))
				{
					Streak->InitializeStreak(Start, FinalLocation, FMath::Clamp(Definition.Radius, 10.f, 80.f), QiDashColor, 0.28f);
				}
			}

			UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill QiDash executed: requested=%.1f moved=%.1f final=%s blockedByWall=%d damaged=%d"),
				MaxDistance, MovedDistance, *FinalLocation.ToCompactString(), bBlockedByWall ? 1 : 0, DamagedCount);
			return true;
		}
	};

	// ---------------- 剑气护体：自身定时减伤护盾 ----------------
	class FQiShieldExecutor final : public INHRPGSkillExecutor
	{
	public:
		virtual bool Execute(UNHRPGSkillComponent& Component, const FNHRPGSkillDefinition& Definition, const FNHRPGSkillCastContext& Context) override
		{
			UNHRPGAttributeComponent* OwnerAttr = Component.GetOwnerAttributeComponent();
			if (!OwnerAttr || OwnerAttr->IsDead())
			{
				return false;
			}
			Component.ActivateShield(Definition.ShieldDuration, Definition.ShieldDamageReduction);
			if (!Component.IsShieldActive())
			{
				return false;
			}

			if (AActor* Owner = Component.GetOwner())
			{
				if (UWorld* World = Component.GetWorld())
				{
					const float HalfHeight = ResolveOwnerHalfHeight(Owner, 92.f);
					FActorSpawnParameters SpawnParams;
					SpawnParams.Owner = Owner;
					SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					if (ANHRPGSkillEffectActor* Aura = World->SpawnActor<ANHRPGSkillEffectActor>(ANHRPGSkillEffectActor::StaticClass(), Owner->GetActorLocation(), FRotator::ZeroRotator, SpawnParams))
					{
						// 吸附在角色脚下并随角色移动；寿命与护盾持续时间一致。
						Aura->InitializeShield(Owner, FVector(0.f, 0.f, -HalfHeight + 5.f), 110.f, QiShieldColor, Definition.ShieldDuration);
					}
				}
			}
			UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG skill QiShield executed: duration=%.2f damageReduction=%.2f"), Definition.ShieldDuration, Component.GetShieldDamageReduction());
			return true;
		}
	};
}

namespace NHRPGSkillExecutorFactory
{
	TUniquePtr<INHRPGSkillExecutor> Create(ENHRPGSkillKind Kind)
	{
		switch (Kind)
		{
		case ENHRPGSkillKind::QiBladeLine:
			return MakeUnique<FQiBladeLineExecutor>();
		case ENHRPGSkillKind::BladeRing:
			return MakeUnique<FBladeRingExecutor>();
		case ENHRPGSkillKind::QiDash:
			return MakeUnique<FQiDashExecutor>();
		case ENHRPGSkillKind::QiShield:
			return MakeUnique<FQiShieldExecutor>();
		default:
			return nullptr;
		}
	}
}
