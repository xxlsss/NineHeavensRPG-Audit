#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Skills/NHRPGSkillTypes.h"
#include "NHRPGSkillSetDataAsset.generated.h"

/** 一个职业 / 角色可用的技能组；按槽位顺序保存定义（本阶段 4 个剑修基础技能）。 */
UCLASS(BlueprintType)
class NINEHEAVENSRPG_API UNHRPGSkillSetDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skills")
	TArray<FNHRPGSkillDefinition> Skills;
};
