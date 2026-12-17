#pragma once

#include "CoreMinimal.h"
#include "Skills/NHRPGSkillTypes.h"

class UNHRPGSkillComponent;

/**
 * 通用技能执行接口：把“技能如何执行”从“技能是什么数据”和“技能组件状态管理”中解耦。
 * 每种 ENHRPGSkillKind 对应一个轻量执行器；执行器只读取 FNHRPGSkillDefinition 与施法上下文，
 * 通过 UNHRPGSkillComponent 暴露的辅助接口（攻击力、统一伤害、方向、占位视觉生成）完成具体效果。
 */
class INHRPGSkillExecutor
{
public:
	virtual ~INHRPGSkillExecutor() = default;

	/** 执行前的额外条件（例如目标/方向）；默认允许。 */
	virtual bool CanExecute(const UNHRPGSkillComponent& Component, const FNHRPGSkillDefinition& Definition, const FNHRPGSkillCastContext& Context) const
	{
		return true;
	}

	/** 执行技能效果；只有技能组件已完成灵力扣除与冷却登记后才会调用。 */
	virtual bool Execute(UNHRPGSkillComponent& Component, const FNHRPGSkillDefinition& Definition, const FNHRPGSkillCastContext& Context) = 0;
};

/** 按技能形态创建执行器；未实现形态返回 nullptr。 */
namespace NHRPGSkillExecutorFactory
{
	TUniquePtr<INHRPGSkillExecutor> Create(ENHRPGSkillKind Kind);
}
