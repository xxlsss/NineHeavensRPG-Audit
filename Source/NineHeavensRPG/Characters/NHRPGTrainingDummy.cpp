#include "Characters/NHRPGTrainingDummy.h"
#include "Components/CapsuleComponent.h"
#include "Components/NHRPGAttributeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NineHeavensRPG.h"
#include "TimerManager.h"
#include "UI/NHRPGDummyHealthBarWidget.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor DummyNormalWood(0.360f, 0.215f, 0.105f, 1.f);
	const FLinearColor DummyHitFlash(1.000f, 0.760f, 0.380f, 1.f);
	const FLinearColor DummyDefeatedTint(0.130f, 0.100f, 0.075f, 1.f);
}

ANHRPGTrainingDummy::ANHRPGTrainingDummy()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
	RootComponent = CollisionCapsule;
	CollisionCapsule->InitCapsuleSize(38.f, 92.f);
	CollisionCapsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionCapsule->SetCollisionObjectType(ECC_Pawn);
	CollisionCapsule->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionCapsule->SetGenerateOverlapEvents(false);
	CollisionCapsule->SetCanEverAffectNavigation(false);

	AttributeComponent = CreateDefaultSubobject<UNHRPGAttributeComponent>(TEXT("AttributeComponent"));

	auto CreateDummyMesh = [this](const TCHAR* Name, const FVector& Location, const FVector& Scale) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		MeshComp->SetupAttachment(CollisionCapsule);
		MeshComp->SetRelativeLocation(Location);
		MeshComp->SetRelativeScale3D(Scale);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComp->SetGenerateOverlapEvents(false);
		MeshComp->SetCanEverAffectNavigation(false);
		return MeshComp;
	};

	// 占位木桩：引擎 Cylinder/Cube/Sphere 组合为底座 + 立柱 + 横臂 + 圆形头部，总高约 181 cm。
	BaseMesh = CreateDummyMesh(TEXT("BaseMesh"), FVector(0.f, 0.f, -86.f), FVector(0.95f, 0.95f, 0.12f));
	PostMesh = CreateDummyMesh(TEXT("PostMesh"), FVector(0.f, 0.f, -20.f), FVector(0.36f, 0.36f, 1.44f));
	ArmUpperMesh = CreateDummyMesh(TEXT("ArmUpperMesh"), FVector(0.f, 0.f, 24.f), FVector(1.30f, 0.14f, 0.14f));
	ArmLowerMesh = CreateDummyMesh(TEXT("ArmLowerMesh"), FVector(0.f, 0.f, -8.f), FVector(1.00f, 0.12f, 0.12f));
	HeadMesh = CreateDummyMesh(TEXT("HeadMesh"), FVector(0.f, 0.f, 68.f), FVector(0.42f, 0.42f, 0.42f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (CylinderFinder.Succeeded())
	{
		BaseMesh->SetStaticMesh(CylinderFinder.Object);
		PostMesh->SetStaticMesh(CylinderFinder.Object);
	}
	if (CubeFinder.Succeeded())
	{
		ArmUpperMesh->SetStaticMesh(CubeFinder.Object);
		ArmLowerMesh->SetStaticMesh(CubeFinder.Object);
	}
	if (SphereFinder.Succeeded())
	{
		HeadMesh->SetStaticMesh(SphereFinder.Object);
	}

	HealthBarWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidget"));
	HealthBarWidgetComponent->SetupAttachment(CollisionCapsule);
	HealthBarWidgetComponent->SetRelativeLocation(FVector(0.f, 0.f, 175.f));
	HealthBarWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBarWidgetComponent->SetDrawSize(FVector2D(340.f, 110.f));
	HealthBarWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HealthBarWidgetComponent->SetGenerateOverlapEvents(false);
	HealthBarWidgetComponent->SetCastShadow(false);

	HealthBarWidgetClass = UNHRPGDummyHealthBarWidget::StaticClass();
}

void ANHRPGTrainingDummy::BeginPlay()
{
	Super::BeginPlay();

	ApplyDummyMaterial();

	if (AttributeComponent)
	{
		AttributeComponent->OnDamaged.AddUniqueDynamic(this, &ANHRPGTrainingDummy::HandleOwnerDamaged);
		AttributeComponent->OnDied.AddUniqueDynamic(this, &ANHRPGTrainingDummy::HandleOwnerDied);
	}

	if (HealthBarWidgetComponent)
	{
		UClass* BarClass = HealthBarWidgetClass ? HealthBarWidgetClass.Get() : nullptr;
		if (!BarClass || BarClass == UNHRPGDummyHealthBarWidget::StaticClass())
		{
			// 优先使用项目 Widget Blueprint 子类；若蓝图默认值未配置则回退原生类。
			if (UClass* WbpBarClass = LoadClass<UNHRPGDummyHealthBarWidget>(nullptr, TEXT("/Game/NineHeavensRPG/UI/HUD/WBP_NHRPG_DummyHealthBar.WBP_NHRPG_DummyHealthBar_C")))
			{
				BarClass = WbpBarClass;
			}
		}
		if (!BarClass)
		{
			BarClass = UNHRPGDummyHealthBarWidget::StaticClass();
		}
		HealthBarWidgetComponent->SetWidgetClass(BarClass);
		HealthBarWidgetComponent->InitWidget();
		DummyHealthBarWidget = Cast<UNHRPGDummyHealthBarWidget>(HealthBarWidgetComponent->GetUserWidgetObject());
		if (DummyHealthBarWidget)
		{
			DummyHealthBarWidget->BindToAttributeComponent(AttributeComponent);
		}
		else
		{
			UE_LOG(LogNineHeavensRPG, Warning, TEXT("TrainingDummy: failed to create dummy health bar widget (%s)"), *GetNameSafe(this));
		}
	}

	UE_LOG(LogNineHeavensRPG, Log, TEXT("TrainingDummy ready: %s HP=%.1f/%.1f"), *GetNameSafe(this), GetHealth(), GetMaxHealth());
}

void ANHRPGTrainingDummy::ApplyDummyMaterial()
{
	// 项目自建纯色木色材质（基色向量参数 BaseColor）；缺失时回退引擎基础形状材质，受击血条反馈仍有效。
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NineHeavensRPG/Materials/M_NHRPG_TrainingDummy.M_NHRPG_TrainingDummy"));
	if (!BaseMaterial)
	{
		BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (!BaseMaterial)
	{
		return;
	}

	DummyMaterials.Reset();
	UStaticMeshComponent* MeshComps[] = { BaseMesh.Get(), PostMesh.Get(), ArmUpperMesh.Get(), ArmLowerMesh.Get(), HeadMesh.Get() };
	for (UStaticMeshComponent* MeshComp : MeshComps)
	{
		if (!MeshComp)
		{
			continue;
		}
		if (UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this))
		{
			MeshComp->SetMaterial(0, DynamicMaterial);
			DummyMaterials.Add(DynamicMaterial);
		}
	}
	SetDummyColor(DummyNormalWood);
}

void ANHRPGTrainingDummy::SetDummyColor(const FLinearColor& Color)
{
	for (UMaterialInstanceDynamic* DynamicMaterial : DummyMaterials)
	{
		if (DynamicMaterial)
		{
			DynamicMaterial->SetVectorParameterValue(FName(TEXT("BaseColor")), Color);
		}
	}
}

void ANHRPGTrainingDummy::PlayHitFlash()
{
	if (DummyMaterials.Num() == 0)
	{
		return;
	}
	bHitFlashActive = true;
	SetDummyColor(DummyHitFlash);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(HitFlashTimer, this, &ANHRPGTrainingDummy::EndHitFlash, FMath::Max(0.02f, HitFlashDuration), false);
	}
}

void ANHRPGTrainingDummy::EndHitFlash()
{
	bHitFlashActive = false;
	SetDummyColor((AttributeComponent && AttributeComponent->IsDead()) ? DummyDefeatedTint : DummyNormalWood);
}

void ANHRPGTrainingDummy::HandleOwnerDamaged(float DamageAmount, float RemainingHealth)
{
	PlayHitFlash();
	OnDummyDamaged.Broadcast(DamageAmount, RemainingHealth);
	UE_LOG(LogNineHeavensRPG, Log, TEXT("TrainingDummy damaged: %s damage=%.1f remaining=%.1f"), *GetNameSafe(this), DamageAmount, RemainingHealth);
}

void ANHRPGTrainingDummy::HandleOwnerDied(UNHRPGAttributeComponent* DeadComponent)
{
	if (DeadComponent != AttributeComponent)
	{
		return;
	}

	// 进入失败/击败外观；死亡事件由属性组件保证只广播一次。碰撞保留以便作为已击败的实体道具。
	SetDummyColor(DummyDefeatedTint);
	UE_LOG(LogNineHeavensRPG, Log, TEXT("TrainingDummy defeated: %s diedEventCount=%d"), *GetNameSafe(this), AttributeComponent ? AttributeComponent->DiedEventCount : -1);
}

FNHRPGDamageResult ANHRPGTrainingDummy::ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser)
{
	return AttributeComponent ? AttributeComponent->ApplyCombatDamage(DamageInfo, DamageCauser) : FNHRPGDamageResult();
}

void ANHRPGTrainingDummy::ResetDummy()
{
	if (!AttributeComponent)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitFlashTimer);
	}
	bHitFlashActive = false;
	SetDummyColor(DummyNormalWood);

	if (AttributeComponent->MaxHealth <= 0.f)
	{
		AttributeComponent->MaxHealth = 100.f;
	}
	AttributeComponent->Health = AttributeComponent->MaxHealth;
	AttributeComponent->OnHealthChanged.Broadcast(AttributeComponent->Health, AttributeComponent->MaxHealth);
	if (DummyHealthBarWidget)
	{
		DummyHealthBarWidget->RefreshAll();
	}
	UE_LOG(LogNineHeavensRPG, Log, TEXT("TrainingDummy reset: %s HP=%.1f/%.1f"), *GetNameSafe(this), GetHealth(), GetMaxHealth());
}

bool ANHRPGTrainingDummy::IsDead() const
{
	return AttributeComponent && AttributeComponent->IsDead();
}
