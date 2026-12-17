#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NHRPGSkillEffectActor.generated.h"

class UStaticMeshComponent;

/** 技能占位视觉形态。 */
UENUM(BlueprintType)
enum class ENHRPGSkillEffectStyle : uint8
{
	Ring		UMETA(DisplayName = "环形剑气"),
	DashStreak	UMETA(DisplayName = "突进残影"),
	ShieldAura	UMETA(DisplayName = "护体光阵"),
	Impact		UMETA(DisplayName = "命中冲击")
};

/**
 * 技能占位视觉（纯色基础几何体 + 自动销毁）。
 * 只负责让技能效果在画面上可辨认，不参与碰撞、不造成伤害；不是正式美术资源。
 *  - Ring：脚下向外扩张的扁平圆盘（剑影环斩）；
 *  - DashStreak：沿突进路径的残影长条，短时间收缩淡出（御剑突进）；
 *  - ShieldAura：吸附在施法者脚下、随护盾持续时间存在的脉动光盘（剑气护体）；
 *  - Impact：命中位置短暂扩张的蓝白球体闪光（剑气斩命中冲击，纯视觉）。
 */
UCLASS(Blueprintable)
class NINEHEAVENSRPG_API ANHRPGSkillEffectActor : public AActor
{
	GENERATED_BODY()

public:
	ANHRPGSkillEffectActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SkillEffect")
	TObjectPtr<UStaticMeshComponent> VisualMesh;

	UPROPERTY(BlueprintReadOnly, Transient, Category="SkillEffect")
	ENHRPGSkillEffectStyle EffectStyle = ENHRPGSkillEffectStyle::Ring;

	UPROPERTY(BlueprintReadOnly, Transient, Category="SkillEffect")
	float EffectDuration = 0.25f;

	/** 在世界坐标 CenterFeet 处生成向外扩张的环形占位光盘。 */
	void InitializeRing(const FVector& CenterFeet, float Radius, const FLinearColor& Color, float Duration);

	/** 在世界坐标 Start→End 之间生成残影长条（半宽 HalfWidth cm）。 */
	void InitializeStreak(const FVector& Start, const FVector& End, float HalfWidth, const FLinearColor& Color, float Duration);

	/** 吸附到 FollowActor 根组件，在 RelativeLocation 处生成脉动光盘（护体），生命周期 = Duration。 */
	void InitializeShield(AActor* FollowActor, const FVector& RelativeLocation, float Radius, const FLinearColor& Color, float Duration);

	/** 在世界坐标 HitLocation 处生成短暂扩张的球体冲击闪光（纯视觉），生命周期 = Duration。 */
	void InitializeImpact(const FVector& HitLocation, float Radius, const FLinearColor& Color, float Duration);

	virtual void Tick(float DeltaSeconds) override;

private:
	void ApplyColor(const FLinearColor& Color);

	float EffectElapsed = 0.f;
	float EffectRadius = 100.f;
	FVector StreakBaseScale = FVector::OneVector;
};
