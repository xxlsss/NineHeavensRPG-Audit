// Copyright Epic Games, Inc. All Rights Reserved.

#include "Characters/NHRPGCharacter.h"
#include "Combat/NHRPGCombatComponent.h"
#include "Combat/NHRPGDamageDispatch.h"
#include "Components/NHRPGAttributeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"

ANHRPGCharacter::ANHRPGCharacter()
{
	AttributeComponent = CreateDefaultSubobject<UNHRPGAttributeComponent>(TEXT("AttributeComponent"));
	CombatComponent = CreateDefaultSubobject<UNHRPGCombatComponent>(TEXT("CombatComponent"));
	SkillComponent = CreateDefaultSubobject<UNHRPGSkillComponent>(TEXT("SkillComponent"));

	ApplyCameraSettings();
}

void ANHRPGCharacter::SetCharacterVisuals(USkeletalMesh* NewMesh, TSubclassOf<UAnimInstance> NewAnimClass)
{
	USkeletalMeshComponent* CharacterMesh = GetMesh();
	if (!CharacterMesh)
	{
		return;
	}

	if (NewMesh)
	{
		CharacterMesh->SetSkeletalMeshAsset(NewMesh);
	}

	if (NewAnimClass)
	{
		CharacterMesh->SetAnimInstanceClass(NewAnimClass);
	}
}

void ANHRPGCharacter::BeginPlay()
{
	Super::BeginPlay();

	ApplyCameraSettings();

	if (AttributeComponent)
	{
		AttributeComponent->OnDied.AddDynamic(this, &ANHRPGCharacter::HandleDied);

		// 如果属性在蓝图默认值中就是 0 生命（编辑期测试配置），补执行一次死亡状态处理。
		if (AttributeComponent->IsDead())
		{
			HandleDied(AttributeComponent);
		}
	}
}

void ANHRPGCharacter::ApplyCameraSettings()
{
	const float MinLength = FMath::Max(1.f, MinCameraArmLength);
	const float MaxLength = FMath::Max(MinLength, MaxCameraArmLength);
	CameraArmLength = FMath::Clamp(CameraArmLength, MinLength, MaxLength);
	CameraProbeSize = FMath::Clamp(CameraProbeSize, 1.f, 64.f);

	if (USpringArmComponent* SpringArm = GetCameraBoom())
	{
		SpringArm->TargetArmLength = CameraArmLength;
		SpringArm->bDoCollisionTest = true;
		SpringArm->ProbeSize = CameraProbeSize;
		SpringArm->bUsePawnControlRotation = true;
	}
}

void ANHRPGCharacter::SetCameraArmLength(float NewArmLength)
{
	const float MinLength = FMath::Max(1.f, MinCameraArmLength);
	const float MaxLength = FMath::Max(MinLength, MaxCameraArmLength);
	CameraArmLength = FMath::Clamp(NewArmLength, MinLength, MaxLength);

	if (USpringArmComponent* SpringArm = GetCameraBoom())
	{
		SpringArm->TargetArmLength = CameraArmLength;
	}
}

float ANHRPGCharacter::ApplyDamage(float Amount)
{
	if (Amount <= 0.f || IsDead())
	{
		return 0.f;
	}

	FNHRPGDamageInfo Info;
	Info.BaseDamage = Amount;
	Info.DamageType = ENHRPGDamageType::Physical;
	Info.DamageMultiplier = 1.f;
	Info.Defense = 0.f;
	Info.Resistance = 0.f;
	Info.bCritical = false;

	FNHRPGDamageDispatchRequest Request;
	Request.TargetActor = this;
	Request.DamageInfo = Info;
	Request.DamageInstigator = nullptr;
	Request.DamageCauser = nullptr;
	return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request).AppliedDamage;
}

FNHRPGDamageResult ANHRPGCharacter::ReceiveCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageInstigator, AActor* DamageCauser)
{
	// 统一接收入口：进入既有角色受击入口，由其执行一次护盾修正后进入属性组件统一公式。
	return ApplyCombatDamage(DamageInfo, DamageCauser);
}

FNHRPGDamageResult ANHRPGCharacter::ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser)
{
	if (!AttributeComponent)
	{
		return FNHRPGDamageResult();
	}
	// 护体等防御型 Buff 只在此处调整玩家即将承受的伤害请求；核心钳制/死亡/事件仍由属性组件统一处理。
	FNHRPGDamageInfo ModifiedInfo = DamageInfo;
	if (SkillComponent)
	{
		SkillComponent->ModifyIncomingDamage(ModifiedInfo);
	}
	return AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser);
}

bool ANHRPGCharacter::IsDead() const
{
	return AttributeComponent ? AttributeComponent->IsDead() : false;
}

ENHRPGMovementState ANHRPGCharacter::GetMovementState() const
{
	if (IsDead())
	{
		return ENHRPGMovementState::Dead;
	}

	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement)
	{
		return ENHRPGMovementState::Idle;
	}

	if (Movement->IsFalling())
	{
		return GetVelocity().Z > 0.f ? ENHRPGMovementState::Jumping : ENHRPGMovementState::Falling;
	}

	return GetVelocity().Size2D() > FMath::Max(0.f, MovingSpeedThreshold)
		? ENHRPGMovementState::Walking
		: ENHRPGMovementState::Idle;
}

bool ANHRPGCharacter::IsCharacterMoving() const
{
	const ENHRPGMovementState State = GetMovementState();
	return State == ENHRPGMovementState::Walking
		|| State == ENHRPGMovementState::Jumping
		|| State == ENHRPGMovementState::Falling;
}

void ANHRPGCharacter::Jump()
{
	if (IsDead())
	{
		return;
	}

	Super::Jump();
}

void ANHRPGCharacter::DoMove(float Right, float Forward)
{
	if (IsDead())
	{
		return;
	}

	Super::DoMove(Right, Forward);
}

void ANHRPGCharacter::DoJumpStart()
{
	Jump();
}

void ANHRPGCharacter::HandleDied(UNHRPGAttributeComponent* DeadComponent)
{
	if (DeadComponent != AttributeComponent)
	{
		return;
	}

	StopJumping();

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
}
