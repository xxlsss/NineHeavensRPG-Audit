// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ThirdPersonGameMode.generated.h"

/**
 * 第三人称基础 GameMode（官方模板类名保留，供 BP_ThirdPersonGameMode 继承）。
 * 具体的 Pawn / PlayerController 在 Blueprint 子类中配置。
 */
UCLASS(abstract)
class NINEHEAVENSRPG_API ATP_ThirdPersonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	/** Constructor */
	ATP_ThirdPersonGameMode();
};
