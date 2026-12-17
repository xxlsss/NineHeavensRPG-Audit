#include "Skills/NHRPGSkillEffectActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* const CylinderMeshPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const CubeMeshPath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const SphereMeshPath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const BasicShapeMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
}

ANHRPGSkillEffectActor::ANHRPGSkillEffectActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkillEffectVisual"));
	RootComponent = VisualMesh;
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMesh->SetGenerateOverlapEvents(false);
	VisualMesh->SetCanEverAffectNavigation(false);
	VisualMesh->SetCastShadow(false);
	VisualMesh->SetVisibility(false);
}

void ANHRPGSkillEffectActor::ApplyColor(const FLinearColor& Color)
{
	if (!VisualMesh)
	{
		return;
	}
	if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, BasicShapeMaterialPath))
	{
		if (UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this))
		{
			// 引擎 BasicShapeMaterial 的参数名为 "Color"；同时写 BaseColor 以兼容项目自建纯色材质。
			DynamicMaterial->SetVectorParameterValue(FName(TEXT("Color")), Color);
			DynamicMaterial->SetVectorParameterValue(FName(TEXT("BaseColor")), Color);
			VisualMesh->SetMaterial(0, DynamicMaterial);
		}
	}
}

void ANHRPGSkillEffectActor::InitializeRing(const FVector& CenterFeet, float Radius, const FLinearColor& Color, float Duration)
{
	EffectStyle = ENHRPGSkillEffectStyle::Ring;
	EffectDuration = FMath::Max(0.05f, Duration);
	EffectElapsed = 0.f;
	EffectRadius = FMath::Max(10.f, Radius);

	UStaticMesh* CylinderAsset = LoadObject<UStaticMesh>(nullptr, CylinderMeshPath);
	if (VisualMesh && CylinderAsset)
	{
		VisualMesh->SetStaticMesh(CylinderAsset);
	}
	SetActorLocationAndRotation(CenterFeet, FRotator::ZeroRotator);
	if (VisualMesh)
	{
		VisualMesh->SetVisibility(true);
	}
	ApplyColor(Color);
	SetLifeSpan(EffectDuration);
	Tick(0.f);
}

void ANHRPGSkillEffectActor::InitializeStreak(const FVector& Start, const FVector& End, float HalfWidth, const FLinearColor& Color, float Duration)
{
	EffectStyle = ENHRPGSkillEffectStyle::DashStreak;
	EffectDuration = FMath::Max(0.05f, Duration);
	EffectElapsed = 0.f;

	FVector Delta = End - Start;
	float Length = Delta.Size();
	FRotator Rotation = FRotator::ZeroRotator;
	if (Length > 1.f)
	{
		Rotation = Delta.Rotation();
	}
	else
	{
		Length = 1.f;
	}
	const float Width = FMath::Max(4.f, HalfWidth * 2.f);
	StreakBaseScale = FVector(Length / 100.f, Width / 100.f, 0.10f);

	UStaticMesh* CubeAsset = LoadObject<UStaticMesh>(nullptr, CubeMeshPath);
	if (VisualMesh && CubeAsset)
	{
		VisualMesh->SetStaticMesh(CubeAsset);
		VisualMesh->SetRelativeScale3D(StreakBaseScale);
	}
	SetActorLocationAndRotation((Start + End) * 0.5f, Rotation);
	if (VisualMesh)
	{
		VisualMesh->SetVisibility(true);
	}
	ApplyColor(Color);
	SetLifeSpan(EffectDuration);
}

void ANHRPGSkillEffectActor::InitializeShield(AActor* FollowActor, const FVector& RelativeLocation, float Radius, const FLinearColor& Color, float Duration)
{
	EffectStyle = ENHRPGSkillEffectStyle::ShieldAura;
	EffectDuration = FMath::Max(0.05f, Duration);
	EffectElapsed = 0.f;
	EffectRadius = FMath::Max(10.f, Radius);

	UStaticMesh* CylinderAsset = LoadObject<UStaticMesh>(nullptr, CylinderMeshPath);
	if (VisualMesh && CylinderAsset)
	{
		VisualMesh->SetStaticMesh(CylinderAsset);
	}
	if (FollowActor && FollowActor->GetRootComponent())
	{
		AttachToComponent(FollowActor->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		SetActorRelativeLocation(RelativeLocation);
	}
	else if (FollowActor)
	{
		SetActorLocation(FollowActor->GetActorLocation() + RelativeLocation);
	}
	if (VisualMesh)
	{
		VisualMesh->SetVisibility(true);
	}
	ApplyColor(Color);
	SetLifeSpan(EffectDuration);
	Tick(0.f);
}

void ANHRPGSkillEffectActor::InitializeImpact(const FVector& HitLocation, float Radius, const FLinearColor& Color, float Duration)
{
	EffectStyle = ENHRPGSkillEffectStyle::Impact;
	EffectDuration = FMath::Max(0.05f, Duration);
	EffectElapsed = 0.f;
	EffectRadius = FMath::Max(8.f, Radius);

	UStaticMesh* SphereAsset = LoadObject<UStaticMesh>(nullptr, SphereMeshPath);
	if (VisualMesh && SphereAsset)
	{
		VisualMesh->SetStaticMesh(SphereAsset);
	}
	SetActorLocationAndRotation(HitLocation, FRotator::ZeroRotator);
	if (VisualMesh)
	{
		VisualMesh->SetVisibility(true);
	}
	ApplyColor(Color);
	SetLifeSpan(EffectDuration);
	Tick(0.f);
}

void ANHRPGSkillEffectActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	EffectElapsed += DeltaSeconds;
	if (!VisualMesh)
	{
		return;
	}
	const float Alpha = FMath::Clamp(EffectElapsed / FMath::Max(0.01f, EffectDuration), 0.f, 1.f);
	switch (EffectStyle)
	{
	case ENHRPGSkillEffectStyle::Ring:
	{
		const float Ease = 1.f - FMath::Square(1.f - Alpha);
		const float Diameter = FMath::Max(1.f, EffectRadius * 2.f * FMath::Lerp(0.20f, 1.f, Ease));
		VisualMesh->SetRelativeScale3D(FVector(Diameter / 100.f, Diameter / 100.f, 0.06f));
		break;
	}
	case ENHRPGSkillEffectStyle::DashStreak:
	{
		const float Fade = 1.f - 0.85f * Alpha;
		VisualMesh->SetRelativeScale3D(FVector(StreakBaseScale.X, StreakBaseScale.Y * Fade, StreakBaseScale.Z * Fade));
		break;
	}
	case ENHRPGSkillEffectStyle::ShieldAura:
	{
		const float Pulse = 1.f + 0.05f * FMath::Sin(EffectElapsed * 6.f);
		const float Diameter = FMath::Max(1.f, EffectRadius * 2.f * Pulse);
		VisualMesh->SetRelativeScale3D(FVector(Diameter / 100.f, Diameter / 100.f, 0.05f));
		break;
	}
	case ENHRPGSkillEffectStyle::Impact:
	{
		// 短暂扩张球：从 25% 起步按缓出曲线扩张到目标直径，寿命结束由 SetLifeSpan 自动销毁。
		const float Ease = 1.f - FMath::Square(1.f - Alpha);
		const float Diameter = FMath::Max(1.f, EffectRadius * 2.f * FMath::Lerp(0.25f, 1.f, Ease));
		VisualMesh->SetRelativeScale3D(FVector(Diameter / 100.f, Diameter / 100.f, Diameter / 100.f));
		break;
	}
	default:
		break;
	}
}
