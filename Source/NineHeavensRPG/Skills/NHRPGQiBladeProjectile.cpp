#include "Skills/NHRPGQiBladeProjectile.h"
#include "Skills/NHRPGSkillEffectActor.h"
#include "Combat/NHRPGDamageDispatch.h"
#include "Components/NHRPGAttributeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NineHeavensRPG.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 占位剑气颜色（明亮蓝白：天蓝到冷白渐变感，避免纯白过曝）；不是正式美术配色。
	const FLinearColor QiBladeColor(0.340f, 0.660f, 1.000f, 1.f);
	// 命中冲击占位闪光（蓝白）与寿命（秒）：纯视觉常量，不参与碰撞或伤害。
	const FLinearColor QiBladeImpactColor(0.420f, 0.740f, 1.000f, 1.f);
	constexpr float QiBladeImpactDuration = 0.18f;
}

ANHRPGQiBladeProjectile::ANHRPGQiBladeProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("QiBladeVisual"));
	RootComponent = VisualMesh;
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMesh->SetGenerateOverlapEvents(false);
	VisualMesh->SetCanEverAffectNavigation(false);
	VisualMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		VisualMesh->SetStaticMesh(CubeFinder.Object);
	}
	// 100cm 立方体缩成约 200×9×9cm 的细长剑气；朝向由 TravelDirection 决定（Actor 前向 = +X）。
	VisualMesh->SetRelativeScale3D(FVector(2.0f, 0.09f, 0.09f));
}

void ANHRPGQiBladeProjectile::InitializeProjectile(AActor* InInstigator, float InAttackPower, const FNHRPGSkillDefinition& InDefinition, const FVector& InDirection, float InMaxDistance)
{
	InstigatorActor = InInstigator;
	AttackPower = FMath::Max(0.f, InAttackPower);
	DamageMultiplier = FMath::Max(0.f, InDefinition.DamageMultiplier);
	DamageType = InDefinition.DamageType;
	Speed = FMath::Max(1.f, InDefinition.Speed);
	MaxDistance = FMath::Max(10.f, InMaxDistance);
	HitRadius = FMath::Max(1.f, InDefinition.Radius);

	TravelDirection = FVector(InDirection.X, InDirection.Y, 0.f).GetSafeNormal();
	if (TravelDirection.IsNearlyZero())
	{
		TravelDirection = FVector::ForwardVector;
	}
	TraveledDistance = 0.f;
	LastOutcome = TEXT("Flying");
	bResolved = false;
	LastHitActor = nullptr;
	LastDamageResult = FNHRPGDamageResult();

	SetActorRotation(TravelDirection.Rotation());

	if (VisualMesh)
	{
		if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			if (UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this))
			{
				DynamicMaterial->SetVectorParameterValue(FName(TEXT("Color")), QiBladeColor);
				DynamicMaterial->SetVectorParameterValue(FName(TEXT("BaseColor")), QiBladeColor);
				VisualMesh->SetMaterial(0, DynamicMaterial);
			}
		}
	}

	UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG QiBlade projectile flying: instigator=%s attackPower=%.1f multiplier=%.2f speed=%.1f maxDistance=%.1f radius=%.1f"),
		*GetNameSafe(InstigatorActor.Get()), AttackPower, DamageMultiplier, Speed, MaxDistance, HitRadius);
}

void ANHRPGQiBladeProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bResolved)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Remaining = MaxDistance - TraveledDistance;
	if (Remaining <= KINDA_SMALL_NUMBER)
	{
		LastOutcome = TEXT("Expired");
		bResolved = true;
		Destroy();
		return;
	}

	const float Step = FMath::Min(Remaining, Speed * FMath::Max(0.f, DeltaSeconds));
	if (Step <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const FVector Start = GetActorLocation();
	const FVector End = Start + TravelDirection * Step;
	FCollisionQueryParams QueryParams(NAME_None, false, this);
	if (AActor* Causer = InstigatorActor.Get())
	{
		QueryParams.AddIgnoredActor(Causer);
	}

	FHitResult Hit;
	const FCollisionShape Shape = FCollisionShape::MakeSphere(HitRadius);
	const bool bHit = World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Pawn, Shape, QueryParams);
	if (bHit)
	{
		ResolveHit(Hit);
		return;
	}

	SetActorLocation(End, false);
	TraveledDistance += Step;
	if (TraveledDistance >= MaxDistance - KINDA_SMALL_NUMBER)
	{
		LastOutcome = TEXT("Expired");
		bResolved = true;
		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG QiBlade projectile expired: distance=%.1f"), TraveledDistance);
		Destroy();
	}
}

void ANHRPGQiBladeProjectile::ResolveHit(const FHitResult& Hit)
{
	bResolved = true;
	AActor* HitActor = Hit.GetActor();
	LastHitActor = HitActor;
	AActor* Causer = InstigatorActor.Get();

	UNHRPGAttributeComponent* TargetAttr = HitActor ? HitActor->FindComponentByClass<UNHRPGAttributeComponent>() : nullptr;
	if (TargetAttr && !TargetAttr->IsDead())
	{
		FNHRPGDamageInfo Info;
		Info.BaseDamage = AttackPower;
		Info.DamageType = DamageType;
		Info.DamageMultiplier = DamageMultiplier;
		Info.Defense = 0.f;
		Info.Resistance = 0.f;
		Info.bCritical = false;

		// 所有目标统一经分发入口：实现接收接口的角色走其修正逻辑（护盾生效），普通目标回退属性组件。
		FNHRPGDamageDispatchRequest Request;
		Request.TargetActor = HitActor;
		Request.DamageInfo = Info;
		Request.DamageInstigator = Causer;
		Request.DamageCauser = Causer;
		LastDamageResult = NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
		LastOutcome = LastDamageResult.bApplied ? TEXT("Hit") : TEXT("Miss_Rejected");
		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG QiBlade hit: target=%s attackPower=%.1f multiplier=%.2f applied=%.1f remaining=%.1f killed=%d outcome=%s"),
			*GetNameSafe(HitActor), AttackPower, DamageMultiplier, LastDamageResult.AppliedDamage, LastDamageResult.RemainingHealth, LastDamageResult.bKilled ? 1 : 0, *LastOutcome);
	}
	else if (TargetAttr)
	{
		LastOutcome = TEXT("Miss_DeadTarget");
		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG QiBlade blocked by dead target: %s"), *GetNameSafe(HitActor));
	}
	else
	{
		LastOutcome = TEXT("Miss_BlockedByWorld");
		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG QiBlade blocked by world: hitActor=%s component=%s"), *GetNameSafe(HitActor), *GetNameSafe(Hit.GetComponent()));
	}
	// 视觉：结算与命中结果确定后，在真实命中点生成一次性冲击闪光；不改变任何伤害/碰撞/销毁语义。
	SpawnImpactEffect(Hit);
	Destroy();
}

void ANHRPGQiBladeProjectile::SpawnImpactEffect(const FHitResult& Hit)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FVector ImpactLocation = Hit.ImpactPoint;
	if (ImpactLocation.IsNearlyZero())
	{
		ImpactLocation = Hit.Location;
	}
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = InstigatorActor.Get();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ANHRPGSkillEffectActor* Impact = World->SpawnActor<ANHRPGSkillEffectActor>(ANHRPGSkillEffectActor::StaticClass(), ImpactLocation, FRotator::ZeroRotator, SpawnParams))
	{
		const float ImpactRadius = FMath::Max(24.f, HitRadius * 1.5f);
		Impact->InitializeImpact(ImpactLocation, ImpactRadius, QiBladeImpactColor, QiBladeImpactDuration);
		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG QiBlade impact spawned: location=%s radius=%.1f duration=%.2f"), *ImpactLocation.ToCompactString(), ImpactRadius, QiBladeImpactDuration);
	}
}
