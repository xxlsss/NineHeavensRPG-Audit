# 任务 2.7.1-A 敌方角色基础架构设计（九霄传奇 / NineHeavensRPG）

> **任务性质：只读架构调查 + 技术设计；未编码、未修改/新建源码、未修改蓝图/配置/DataAsset、未编译、未启动 UE/PIE、未执行任何 Git 写操作。本报告是本次唯一新增产物。**
>
> **标记约定**
> - **【事实】**：本次从当前工作区真实源码、配置、资产目录或既有证据中只读核对到的现状。
> - **【设计建议】**：面向 2.7.1 及后续阶段的新架构/接口/流程建议，**当前尚未实现、未编译、未在 PIE 验证**；代码片段均为设计草案，不是现有源码。
> - **【待验证】**：必须等 2.7.1-B 授权后经真实编译、编辑器/蓝图检查或 PIE 才能确认的事项。
>
> **审查状态**：等待 ChatGPT 技术审查。未经明确批准，不开始 2.7.1-B。

---

## 一、现有架构调查

### 1.1 基线、工作区与任务边界【事实】

- 分支：`master`；HEAD：`43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`（2.6.2 活文档收尾提交）。
- 当前工作区并非干净 HEAD：本次调查开始前有 **7 个 tracked 源码修改**、**41 个 untracked 文件**、**0 staged / 0 deleted / 0 conflicts**。其中 2.7.0-B 的统一伤害入口实现（新增 `NHRPGDamageReceiver.h`、`NHRPGDamageDispatch.h/.cpp`，修改 7 个源码文件）及 2.7.0-B 完成报告/证据尚未提交，位于当前工作区。
- 本设计以**当前工作区（含未提交的 2.7.0-B 实现）**为现状基线；如果直接检出历史 HEAD `43d7bf4...`，将没有 2.7.0-B 的统一分发文件。**2.7.1-B 实施前必须先完成并确认 2.7.0-B 的归档/提交边界**，不得把未提交工作区当已归档基线。
- 本次只读调查未编译、未运行 PIE；既有的 A01–A10 / T01–T18 / U01–U18 结果来自已归档的 2.7.0-B 报告与证据，本次未重跑，不将其作为本次新测试结果。

### 1.2 现有源码/组件/资产事实表

| 类 / 文件 | 当前实际实现（【事实】+ 关键位置） | 对本任务的约束/启示 |
|---|---|---|
| `ANHRPGCharacter`（`Characters/NHRPGCharacter.h/.cpp`） | 继承 `ATP_ThirdPersonCharacter` 并实现 `INHRPGDamageReceiver`（h:41）；构造挂载 `AttributeComponent`、`CombatComponent`、`SkillComponent`（cpp:14–21）；`ReceiveCombatDamage`→`ApplyCombatDamage`（cpp:111–115）；`ApplyCombatDamage` 复制 Info，若存在 `SkillComponent` 调用一次 `ModifyIncomingDamage`，再调用属性组件一次（cpp:117–130）；`ApplyDamage(float)` 经分发器（cpp:88–109）；`HandleDied` 停止跳跃并 `StopMovementImmediately`/`DisableMovement`（cpp:193–207）；无阵营组件 | 玩家保留现有类与接口，不改成通用敌人基类；玩家需要补阵营归属；既有蓝图/签名不可破坏 |
| `ATP_ThirdPersonCharacter` / `ATP_ThirdPersonPlayerController`（`Characters/ThirdPersonCharacter.*`、`Systems/ThirdPerson*`） | 官方第三人称模板基类；包含玩家相机/输入/移动设施；`NHRPGCharacter` 在其上扩展 | 不适合作为敌人基类：会带入玩家相机/输入语义；敌人应从 `ACharacter` 组合复用组件 |
| `UNHRPGAttributeComponent`（`Components/NHRPGAttributeComponent.h/.cpp`） | 持有 `Level/Experience/MaxHealth/Health/MaxMana/Mana/MaxStamina/Stamina/CultivationRealm/DiedEventCount`；事件 `OnHealthChanged/OnDamaged/OnDied` 等（h:52–140）；`BeginPlay` 调 `ClampInitialValues`（cpp:12–36）；`ApplyCombatDamage` 内做占位公式后调用私有最终核心 `ApplyFinalDamageInternal`（cpp:67–143）；核心先扣血、写 `LastDamageCauser`，再广播 `OnHealthChanged→OnDamaged→（若死亡）++DiedEventCount→OnDied`（cpp:67–100）；`IsDead()` 为 `Health <= 0.f`（cpp:329–332）；`TakeDamage` 对实现 `INHRPGDamageReceiver` 的 Owner 调 `ReceiveCombatDamage(Info,nullptr,nullptr)`（cpp:38–65） | 敌人**直接复用**该组件作为生命值/死亡/公式/事件的唯一数据源；当前没有公开的 `InitializeResources`/重置方法，建议新增初始化辅助以服务 DataAsset 初始化与 `ResetEnemy()`，同时不得改公式或事件语义 |
| `UNHRPGCombatComponent`（`Combat/NHRPGCombatComponent.h/.cpp`） | 基础近战攻击；配置 `AttackDamage/AttackCooldown/AttackRange/AttackSweepRadius/AttackOriginForwardOffset/AttackOriginHeightOffset/AttackDamageMultiplier/CriticalMultiplier`（h:38–67）；`TryBasicAttack` 在冷却/暂停/Owner 死亡时拦截（cpp:81–131）；`ResolveBasicAttack` 以 Owner 位置/前向做单次 `ECC_Pawn` Sweep，拒绝自身/无属性/已死目标，最后构造请求调用统一分发器（cpp:156–225）；反馈只找 Owner 的骨骼网格播放占位动画并播放可选音效（cpp:133–154） | 逻辑基本 Owner 无关，可挂到敌人用于 2.7.4 近战；**当前无阵营过滤、无 `ResetCombatState`、默认动画是官方 Unarmed 占位**；2.7.1-B 只挂载/按 DataAsset 写入参数，不启用 AI 攻击；阵营过滤与重置在后续阶段接入 |
| `UNHRPGSkillComponent`（`Skills/NHRPGSkillComponent.*`） | 四槽剑修技能/冷却/灵力/护盾；`SkillSet` 为空时 `EnsureSkillSetLoaded()` 自动加载 `/Game/NineHeavensRPG/Data/Skills/DA_NHRPG_JianXiuSkillSet`（cpp:15、40–49）；`ModifyIncomingDamage` 按活跃护盾乘减伤（cpp:378–384） | **基础近战敌人不挂 `UNHRPGSkillComponent`**；否则未显式配置 `SkillSet` 时会自动获得玩家剑修技能与护盾语义。未来技能型敌人必须独立配置 SkillSet，不在本阶段设计/实现 |
| `ANHRPGTrainingDummy`（`Characters/NHRPGTrainingDummy.h/.cpp`） | 继承 `AActor`（h:29）；根胶囊 `ECC_Pawn`/Block 全部通道 + `UNHRPGAttributeComponent`（cpp:26–35）；`BeginPlay` 绑定 `OnDamaged/OnDied`（cpp:86–127）；`ResetDummy` 直接设 `Health = MaxHealth`、广播 `OnHealthChanged`、保留 `DiedEventCount`（cpp:214–239）；死亡不销毁、保留碰撞与材质变色（cpp:197–207）；**不实现 `INHRPGDamageReceiver`，无 FactionComponent**；`ApplyCombatDamage` 包装转发属性组件（cpp:209–212）；当前所有 C++ 玩家攻击走分发器，命中无接口目标时回退调用其属性组件（`NHRPGDamageDispatch.cpp:50–54`） | **木桩行为不得修改**；继续无阵营组件，按设计回退 `Neutral`；验证玩家仍能以 20/30/24/20 命中木桩，保留其 `ResetDummy` 行为与历史事件计数语义 |
| `NHRPGDamageReceiver.h`（`Combat/NHRPGDamageReceiver.h`） | 纯 C++ `INHRPGDamageReceiver::ReceiveCombatDamage(const FNHRPGDamageInfo&, AActor* DamageInstigator, AActor* DamageCauser)`（h:23–38） | 敌人基类实现该接口，成为与玩家对称的统一受击接收者；接口可扩展但当前签名建议保持 |
| `NHRPGDamageDispatch.h/.cpp`（`Combat/NHRPGDamageDispatch.*`） | `FNHRPGDamageDispatchRequest{TargetActor, DamageInfo, DamageInstigator, DamageCauser}`（h:11–30）；`ApplyCombatDamageToActor` 校验目标有效/非 PendingKill、非空无效攻击者/来源、禁止自我伤害、目标死亡拒绝；命中 `INHRPGDamageReceiver` 直接 return 接收者结果，否则回退 `TargetAttributes->ApplyCombatDamage`（cpp:15–57）；`UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor` 为薄适配层（cpp:71–83） | **不得另建第二套伤害系统**；敌人作为目标自然走现有分发器；分发器当前**不做阵营判定**（设计将阵营过滤放到目标选择层，见第四节） |
| `FNHRPGDamageInfo` / `FNHRPGDamageResult`（`Combat/NHRPGCombatTypes.h`） | 字段 `BaseDamage/DamageType/DamageMultiplier/Defense/Resistance/bCritical/CriticalMultiplier`（Info）；结果字段 `BaseDamage/FinalDamage/AppliedDamage/RemainingHealth/MaxHealth/...bApplied/bKilled`；公式在 `UNHRPGAttributeComponent::ApplyCombatDamage`（cpp:102–143） | 敌人攻击方只组装 Info，不重算公式；敌人受击方复用同一结构/公式/结果结构 |
| 玩家四条攻击路径（`Combat/NHRPGCombatComponent.cpp:208–215`；`Skills/NHRPGQiBladeProjectile.cpp:140–168`；`Skills/NHRPGSkillExecutors.cpp:131`、`251`→`NHRPGSkillComponent.cpp:297–321`） | 普攻、剑气斩、剑影环斩、御剑突进均已调用 `NHRPGDamageDispatch::ApplyCombatDamageToActor`；`QiBlade` 对目标统一经分发器；环斩 `OverlapMultiByChannel(ECC_Pawn)` 后按属性组件/存活/视线过滤（Executors cpp:98–137）；突进按 `ECC_Pawn` 球扫掠候选并按属性组件/存活过滤（cpp:222–259）；当前**无阵营过滤**，任何带属性组件的合法目标都会被结算（仅自身/死亡等被拒） | 敌人若为 `ACharacter` 且胶囊响应 `ECC_Pawn` 并挂属性组件，现有四条玩家攻击无需改分发器即可命中；**2.7.1-B 不启用玩家攻击阵营过滤**以保持旧 A/T 回归（见第四节/风险节）；2.7.4 再统一接入 |
| `ANHRPGPlayerController`（`Systems/NHRPGPlayerController.*`） | 本地玩家输入/暂停/HUD 驱动；从受控 Pawn 获取 Combat/Skill 组件 | 敌人不得依赖玩家 Controller/输入；AI 控制器在 2.7.2+ 独立引入 |
| `ATP_ThirdPersonGameMode`（`Systems/ThirdPersonGameMode.*`） | 官方模板桩类；仅由 `BP_ThirdPersonGameMode` 指定 Pawn/HUD/PlayerController；`DefaultEngine.ini` 默认 GameMode 指向该蓝图 | **当前没有全局战斗/遭遇管理器**；“战斗结束”只能先做敌人自身状态与钩子，不能声称已有全局战斗系统 |
| `NineHeavensRPG.build.cs` | 依赖：`Core/CoreUObject/Engine/InputCore/EnhancedInput/UMG/Slate/SlateCore`；无 `AIModule`/`NavigationSystem`/`GameplayTasks`；公开 include 路径包含 `Characters/Components/Combat/Systems/Data/UI` | 2.7.1-B 新增文件位于现有 include 目录，**无需修改 Build.cs**；AI 模块依赖留到 2.7.2/2.7.3，届时另行编译验证 |
| 项目插件/内容调查 | `.uproject` 启用 `EnhancedInput/ModelingToolsEditorMode/StateTree/GameplayStateTree/ControlRig/FullBodyIK`；源码中无 `AIModule`/StateTree/Perception/Faction/Enemy/Threat/Aggro 相关实现（仅 `SetCanEverAffectNavigation(false)` 与技能执行器局部变量 `SpawnLocation` 等同名命中）；`Content/NineHeavensRPG/Data` 下仅见 `Skills/DA_NHRPG_JianXiuSkillSet.uasset`，无敌人 DataAsset/Blueprint | 当前不存在敌人、阵营、AI、仇恨、出生点/重置的既有实现；StateTree/GameplayStateTree 只是启用未使用，不作为 2.7.1 依赖；不修改既有资产/DataAsset |

### 1.3 当前差距清单（2.7.1-A 要回答的问题）【事实推导】

1. 没有 `ANHRPGEnemyCharacter`、`UNHRPGEnemyDataAsset`、`UNHRPGFactionComponent`、`ENHRPGCombatTeam` 或目标过滤函数。
2. 属性组件没有公开的“按外部配置初始化资源/重置”方法；木桩 `ResetDummy` 直接写属性字段，不能直接作为敌人通用重置范式。
3. `UNHRPGCombatComponent` 可作为敌人未来近战组件，但当前没有阵营筛选/重置接口；`UNHRPGSkillComponent` 有默认剑修技能回退，不能默认挂给敌人。
4. 现有玩家攻击四条路径均经统一分发器，但没有阵营目标筛选；2.7.0-B 旧测试 A02–A04 使用第二个 `ANHRPGCharacter` 作为玩家同阵营目标，若立刻在玩家攻击上启用 `HostileOnly` 会与旧断言冲突（详见风险节）。
5. 没有 AI 控制器/感知/仇恨/移动行为；没有全局战斗结束/遭遇系统；没有掉落/经验接口；没有敌人蓝图/资产（且本任务禁止创建/修改资产）。

---

## 二、推荐敌方角色继承结构【设计建议】

### 2.1 继承关系

```text
AActor
└─ APawn
   └─ ACharacter（胶囊 + CharacterMovement + SkeletalMesh，预留 AI 导航移动）
      └─ ANHRPGEnemyCharacter（UCLASS(Blueprintable)）
           implements INHRPGDamageReceiver（纯 C++ 接口）
```

- **推荐基类：`ANHRPGEnemyCharacter : public ACharacter, public INHRPGDamageReceiver`**。
- **不继承** `ANHRPGCharacter` 或 `ATP_ThirdPersonCharacter`：
  - 避免把玩家相机臂/镜头、EnhancedInput/PlayerController 输入、玩家移动状态查询、旧 `ApplyDamage` 语义以及 `SkillComponent` 的默认剑修技能加载带入敌人；
  - 保持玩家类与玩家蓝图 `BP_ThirdPersonCharacter` 现有行为不变，不重构玩家继承链；
  - 与木桩不同：敌人应拥有 `ACharacter` 的胶囊/CharacterMovement/骨骼网格及未来 `AIController` 导航基础，故选 `ACharacter` 而非 `AActor`。
- `UCLASS(Blueprintable)` 支持未来以蓝图派生不同敌人外观/动画/参数；核心规则在 C++ 基类与组件中，蓝图只做配置与扩展表现，不复制战斗核心逻辑。
- 2.7.1-B 构造中建议 `AutoPossessAI = EAutoPossessAI::Disabled`（不自动生成 AIController）；2.7.2 引入 `ANHRPGEnemyAIController` 后再配置 `AIControllerClass`/`AutoPossessAI`。

### 2.2 组件结构与职责

| 成员（设计建议） | 类型 | 默认配置/职责 | 设计理由 |
|---|---|---|---|
| `AttributeComponent` | `UNHRPGAttributeComponent*`（VisibleAnywhere, BlueprintReadOnly） | 必须挂载；由 `EnemyDefinition` 初始化 Health/MaxHealth 等 | 唯一生命/死亡/公式/事件数据源；复用现有组件，不新建属性系统 |
| `CombatComponent` | `UNHRPGCombatComponent*`（VisibleAnywhere, BlueprintReadOnly） | 挂载；初始 `AttackDamage/AttackCooldown/AttackRange/AttackSweepRadius/...` 由 `EnemyDefinition` 写入；不自动攻击 | 复用已 Owner 无关且已接统一分发器的近战组件；2.7.4 AI 只需在 Attack 状态调用 `TryBasicAttack()`；不在本阶段实现 AI |
| `FactionComponent` | `UNHRPGFactionComponent*`（VisibleAnywhere, BlueprintReadOnly） | 构造中设为 `ENHRPGCombatTeam::Enemy` | 统一阵营归属、可查询、可由蓝图配置/扩展；见第四节 |
| `EnemyDefinition` | `UNHRPGEnemyDataAsset*`（EditAnywhere, BlueprintReadOnly, Category="Enemy\|Config"） | 敌人唯一数值/身份配置入口；可为空时安全回退并日志警告，正式敌人必须配置 | 数值进资产外部配置，避免硬编码；不修改已有 DataAsset |
| 根胶囊/CharacterMovement/骨骼网格 | 来自 `ACharacter` | 胶囊 `ECC_Pawn` 可被玩家 Sweep 命中；网格仅视觉无碰撞；未来 AI 移动用 CharacterMovement | 保证既有玩家四条攻击和木桩/敌人统一命中通道；具体碰撞 Profile 需在 2.7.1-B PIE 验证 |
| `SpawnLocation`/`SpawnRotation` | `FVector`/`FRotator`（BlueprintReadOnly, Transient/Instance） | `BeginPlay` 记录初始出生位置/朝向；供 `ResetEnemy()` 与未来 AI Leash/Return 使用 | 任务要求“出生位置记录”；不依赖硬编码关卡坐标 |
| `CombatState` | `ENHRPGEnemyCombatState`（Idle / InCombat / Dead） | 初始 `Idle`；死亡进入 `Dead`；见第六节 | 提供最小“战斗结束”状态，不引入 AI 行为状态机；AI 细分状态留给 AIController |
| `bInvulnerable`（建议预留） | `bool`（默认 false，protected，可 BlueprintReadOnly 或预留控制接口） | `ReceiveCombatDamage` 入口直接拒绝并返回默认结果 | 后续无敌/受击阶段可复用；2.7.1-B 默认 false 不改变测试数值；若评审希望更小范围可在实现阶段暂缓该字段，但接口草图保留门控位置 |
| `OnEnemyDamaged` / `OnEnemyDefeated`（建议） | BlueprintAssignable 动态委托 | 由 `AttributeComponent->OnDamaged/OnDied` 转发/处理；见第六节 | 为蓝图表现、未来掉落/经验/仇恨监听提供事件；不重复广播死亡事件 |
| 技能组件 | **不挂载** `UNHRPGSkillComponent` | 基础近战敌人不需要玩家剑修技能/护盾 | 避免默认 `DA_NHRPG_JianXiuSkillSet` 自动加载污染敌人；未来技能型敌人单独评审并显式注入自有 SkillSet |

### 2.3 关键接口草案（【设计建议】，不是当前源码）

```cpp
// Characters/NHRPGEnemyCharacter.h（草案，未编译/未实现）
UENUM(BlueprintType)
enum class ENHRPGEnemyCombatState : uint8
{
    Idle        UMETA(DisplayName = "待机/脱战"),
    InCombat    UMETA(DisplayName = "战斗中"),
    Dead        UMETA(DisplayName = "死亡/战斗结束")
};

UCLASS(Blueprintable)
class NINEHEAVENSRPG_API ANHRPGEnemyCharacter : public ACharacter, public INHRPGDamageReceiver
{
    GENERATED_BODY()
public:
    ANHRPGEnemyCharacter();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Attributes")
    TObjectPtr<UNHRPGAttributeComponent> AttributeComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    TObjectPtr<UNHRPGCombatComponent> CombatComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Faction")
    TObjectPtr<UNHRPGFactionComponent> FactionComponent;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy|Config")
    TObjectPtr<UNHRPGEnemyDataAsset> EnemyDefinition;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Enemy|State")
    ENHRPGEnemyCombatState CombatState = ENHRPGEnemyCombatState::Idle;

    UFUNCTION(BlueprintPure, Category="Enemy|State")
    bool IsDead() const;

    UFUNCTION(BlueprintPure, Category="Enemy|State")
    bool IsInCombat() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Spawn")
    FVector GetInitialSpawnLocation() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Spawn")
    FRotator GetInitialSpawnRotation() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Config")
    UNHRPGEnemyDataAsset* GetEnemyDefinition() const;

    UFUNCTION(BlueprintCallable, Category="Enemy|State")
    bool BeginCombat();

    UFUNCTION(BlueprintCallable, Category="Enemy|State")
    void EndCombat();

    UFUNCTION(BlueprintCallable, Category="Enemy|Lifecycle")
    void ResetEnemy();

    virtual FNHRPGDamageResult ReceiveCombatDamage(
        const FNHRPGDamageInfo& DamageInfo,
        AActor* DamageInstigator,
        AActor* DamageCauser) override;

    // 蓝图可监听：受击/击败后钩子；具体未来掉落/经验实现不挂在这里的直接逻辑里
    UPROPERTY(BlueprintAssignable, Category="Enemy|Events")
    FNHRPGEnemyDamagedSignature OnEnemyDamaged;

    UPROPERTY(BlueprintAssignable, Category="Enemy|Events")
    FNHRPGEnemyDefeatedSignature OnEnemyDefeated;

protected:
    virtual void BeginPlay() override;
    virtual void ModifyIncomingDamageBeforeApply(FNHRPGDamageInfo& InOutDamageInfo) const; // 默认空实现；未来减伤/无敌扩展的唯一接收修正点

    UFUNCTION() void HandleOwnerDamaged(float DamageAmount, float RemainingHealth);
    UFUNCTION() void HandleOwnerDied(UNHRPGAttributeComponent* DeadComponent);
    virtual void HandleDefeatRewardHooks(const FNHRPGEnemyDefeatContext& Context); // 2.7.1-B 默认空实现，未来掉落/经验接入点

private:
    void ApplyEnemyDefinition();
    FVector InitialSpawnLocation = FVector::ZeroVector;
    FRotator InitialSpawnRotation = FRotator::ZeroRotator;
    bool bDeathHandled = false;
    bool bInvulnerable = false; // 预留；默认 false
    // 待定/按实现裁剪：受击上下文、计时器等；不复制生命或死亡计数
};
```

> 说明：上述草案只表达推荐契约；`FNHRPGEnemyDamagedSignature`/`FNHRPGEnemyDefeatedSignature` 与 `FNHRPGEnemyDefeatContext` 的具体字段在第六节说明。**所有新增类、成员、函数均未在本任务创建；2.7.1-B 前需经技术评审冻结命名与签名。**

### 2.4 敌人数据资产 `UNHRPGEnemyDataAsset`【设计建议】

建议新增类 `Data/NHRPGEnemyDataAsset.h`（继承 `UPrimaryDataAsset` 或 `UDataAsset`；推荐 `UPrimaryDataAsset`，便于未来按 AssetManager 类型加载；实际 `.uasset` 创建属未来编辑器资产任务，本任务禁止创建/修改资产）。全部可调数值由资产提供，代码不硬编码敌人/技能数值。

| 字段（建议） | 类型/默认建议 | 阶段 | 说明 |
|---|---|---:|---|
| `EnemyId` | `FName` | 2.7.1-B | 稳定 ID，用于日志、未来掉落/经验/存档索引；不依赖对象名 |
| `DisplayName` | `FText` | 2.7.1-B | UI/调试显示名 |
| `MaxHealth` | `float`（如默认 100，ClampMin=1） | 2.7.1-B | 初始化 `AttributeComponent` 的 MaxHealth/Health |
| `AttackDamage` | `float`（如默认 20，ClampMin=0） | 2.7.1-B | 写入 `CombatComponent.AttackDamage`；实际伤害仍由统一公式结算 |
| `AttackCooldown` | `float`（ClampMin=0.05） | 2.7.1-B | 写入 `CombatComponent.AttackCooldown` |
| `AttackRange` | `float`（ClampMin=10） | 2.7.1-B | 写入 `CombatComponent.AttackRange` |
| `AttackSweepRadius` | `float`（ClampMin=1） | 2.7.1-B | 写入 `CombatComponent.AttackSweepRadius` |
| `MoveSpeed` | `float`（ClampMin=0） | 2.7.1-B 预留，2.7.3 使用 | 写入 `CharacterMovement->MaxWalkSpeed`；2.7.1 不启用 AI 移动 |
| `AggroRadius` | `float` | 2.7.1-B 预留，2.7.2/3 使用 | 仇恨/索敌半径；未来感知/目标选择 |
| `LeashRadius` | `float` | 2.7.1-B 预留，2.7.3 使用 | 脱战/返回出生点限制 |
| 感知参数（`SightRadius`/`LoseSightRadius`/`PerceptionHalfAngleDegrees` 等） | float | 2.7.2 扩展 | 2.7.1-B 不声明或仅占位；由 2.7.2 评审后加入 |
| 掉落/经验参数 | 暂无 | 未来 2.7.x | **本阶段不实现**；通过第六节钩子扩展，不提前加入功能性掉落/经验字段/表 |

- 初始化入口：`ANHRPGEnemyCharacter::BeginPlay()` 中调用 `ApplyEnemyDefinition()`：调用属性组件资源初始化、设置 `CombatComponent` 参数、设置 `CharacterMovement->MaxWalkSpeed`、保证 `FactionComponent.Team=Enemy`；若 `EnemyDefinition==nullptr` 则日志警告并使用组件安全默认（仅编辑器预览/测试夹具；正式敌人须配置）。不在每次伤害时读取/覆盖数值。
- 数值一致性：运行时所有影响战斗的数值来自 `EnemyDefinition`（或组件 Blueprint 默认），不硬编码在 AI/伤害路径；后续成长系统可在生成时按等级生成 `EnemyDefinition` 的运行时副本/缩放表（另阶段设计）。

### 2.5 敌人受击接收实现草案（【设计建议】）

```cpp
FNHRPGDamageResult ANHRPGEnemyCharacter::ReceiveCombatDamage(
    const FNHRPGDamageInfo& DamageInfo,
    AActor* DamageInstigator,
    AActor* DamageCauser)
{
    if (!AttributeComponent || bInvulnerable || AttributeComponent->IsDead())
    {
        return FNHRPGDamageResult();
    }

    // 2.7.1-B 可仅保存最近一次上下文供后续 AI/死亡钩子使用；不写入生命/不重复公式
    PendingDamageInstigator = DamageInstigator;
    PendingDamageCauser = DamageCauser;

    FNHRPGDamageInfo ModifiedInfo = DamageInfo;
    ModifyIncomingDamageBeforeApply(ModifiedInfo); // 默认 no-op；未来敌人减伤只执行一次

    const FNHRPGDamageResult Result = AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser);
    if (!Result.bApplied)
    {
        PendingDamageInstigator = nullptr;
        PendingDamageCauser = nullptr;
    }
    return Result;
}
```

- 敌人**不调用玩家 `UNHRPGSkillComponent::ModifyIncomingDamage`**：不把玩家剑修护盾/技能默认回退耦合进敌人；未来敌人减伤/护盾必须在自己的接收者覆盖点做一次，再进入属性组件公式一次。
- 属性组件 `ApplyCombatDamage` 自己会拒绝已死目标、零基础/零最终伤害；敌人接收入口的 `IsDead`/`bInvulnerable` 只是防御性入口门控（不更新来源、不广播事件）。死亡判定仍以 `AttributeComponent->IsDead()` 为唯一源。
- 分发器已经先做目标有效性/非空无效攻击者/自我伤害/死亡检查，并只调用接收者一次（【事实】，`NHRPGDamageDispatch.cpp:15–57`）；敌人实现接口后自动接入，无需改分发器。

---

## 三、组件关系图【设计建议，基于现有组件事实】

```text
                            ┌──────────────────────────────┐
                            │  ANHRPGEnemyCharacter        │
                            │  ACharacter + INHRPGDamage   │
                            └──────────────┬───────────────┘
                                           │ owns
              ┌────────────────────────────┼─────────────────────────────┐
              ▼                            ▼                             ▼
 ┌────────────────────────┐    ┌────────────────────────┐    ┌─────────────────────────┐
 │ UNHRPGAttributeComponent│    │ UNHRPGCombatComponent  │    │ UNHRPGFactionComponent  │
 │ Health/MaxHealth        │    │ AttackDamage/Cooldown  │    │ Team = Enemy            │
 │ IsDead/OnDamaged/OnDied │    │ TryBasicAttack()       │    │ GetTeam()/SetTeam()     │
 └──────────┬─────────────┘    │ → 统一分发器（2.7.4）   │    └────────────┬────────────┘
            │ events           └───────────┬────────────┘                 │
            │                           │ uses                          │ queried by
            ▼                           ▼                               ▼
  Enemy HandleOwnerDamaged     NHRPGDamageDispatch          NHRPGCombatTargetFilter
  Enemy HandleOwnerDied        → TargetActor                GetActorTeam / IsHostileTarget
  OnEnemyDamaged/OnEnemyDefeated  → INHRPGDamageReceiver     （2.7.1-B 建立纯查询；2.7.4 接入各攻击入口）
            │                           │
            │                           ├─ 玩家目标：ANHRPGCharacter::ReceiveCombatDamage
            │                           │      → ApplyCombatDamage
            │                           │      → ModifyIncomingDamage（护盾一次）
            │                           │      → AttributeComponent::ApplyCombatDamage
            │                           └─ 普通目标/木桩：AttributeComponent::ApplyCombatDamage（现有回退）
            ▼
  UNHRPGEnemyDataAsset（外部配置：Health/Attack/MoveSpeed/Aggro/Leash…）
```

**组件关系要点**

- **单一生命源**：只有 `AttributeComponent.Health/IsDead/OnDied/DiedEventCount` 维护生命与死亡；敌人不另设 `CurrentHP`/`bDead` 作为第二数据源（`bDeathHandled` 仅是一次性副作用防重标记，`IsDead()` 始终委托属性组件）。
- **单一伤害入口**：敌人作为受击目标走 `NHRPGDamageDispatch → INHRPGDamageReceiver`；敌人未来作为攻击者走 `CombatComponent::TryBasicAttack()` → 同一分发器；统一公式只在 `AttributeComponent::ApplyCombatDamage` 执行一次。
- **阵营不是伤害核心**：`FactionComponent` 只回答“我是谁”；`NHRPGCombatTargetFilter` 只回答“能否把 X 当攻击目标”；`NHRPGDamageDispatch` 只做合法性校验与统一结算（不内置阵营判定）。三者解耦，环境/脚本/直接分发仍保持原语义。
- **蓝图层**：敌人蓝图可替换网格/动画/音效、配置 `EnemyDefinition`、监听 `OnEnemyDamaged/OnEnemyDefeated` 做表现；不要求蓝图复制受击扣血/死亡逻辑。玩家现有 `ANHRPGCharacter` 组件关系不变（仅新增阵营组件，见第九节）。

---

## 四、阵营关系设计【设计建议】

### 4.1 数据模型

```cpp
// Combat/NHRPGCombatTypes.h 追加 UENUM（草案，未实现）
UENUM(BlueprintType)
enum class ENHRPGCombatTeam : uint8
{
    Neutral = 0  UMETA(DisplayName = "中立"),
    Player  = 1  UMETA(DisplayName = "玩家阵营"),
    Enemy   = 2  UMETA(DisplayName = "敌方阵营")
    // 未来如需要：Ally / Summon / 子阵营；本阶段不提前加入未使用枚举值
};
```

```cpp
// Combat/NHRPGFactionComponent.h（草案）
UCLASS(BlueprintType, ClassGroup=(NineHeavensRPG), meta=(BlueprintSpawnableComponent))
class NINEHEAVENSRPG_API UNHRPGFactionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Faction")
    ENHRPGCombatTeam Team = ENHRPGCombatTeam::Neutral;

    UFUNCTION(BlueprintPure, Category="Faction")
    ENHRPGCombatTeam GetTeam() const { return Team; }

    UFUNCTION(BlueprintCallable, Category="Faction")
    void SetTeam(ENHRPGCombatTeam NewTeam) { Team = NewTeam; }
};

// Combat/NHRPGCombatTargetFilter.h（草案，纯查询，无状态）
namespace NHRPGCombatTargetFilter
{
    // 无阵营组件/无效 Actor 回退 Neutral
    NINEHEAVENSRPG_API ENHRPGCombatTeam GetActorTeam(const AActor* Actor);

    // true 仅当：Source/Target 均有效、Source != Target、SourceTeam != Neutral、
    // 且 TargetTeam != SourceTeam；死亡/无属性组件由攻击目标选择与分发器另行检查。
    NINEHEAVENSRPG_API bool IsHostileTarget(const AActor* SourceActor, const AActor* TargetActor);
}
```

**归属【设计建议】**

- `ANHRPGCharacter` 构造挂载 `FactionComponent`，默认 `Player`（单一玩家阵营；见风险：影响既有蓝图 CDO，需检查）。
- `ANHRPGEnemyCharacter` 构造挂载 `FactionComponent`，默认 `Enemy`。
- `ANHRPGTrainingDummy` **不新增/修改组件**；`GetActorTeam` 对无组件 Actor 回退 `Neutral`，木桩保持中立。
- 未来召唤物/友方 NPC：可共享召唤者 Team（Player/Enemy）或未来扩展 `Ally`/关系策略；不改变筛选调用点。

### 4.2 阵营交互规则表

| 攻击者（Source） | 目标（Target） | `IsHostileTarget` 设计结果 | 说明 |
|---|---|---|---|
| Player | Enemy | **允许（true）** | 玩家普攻/四技能/未来招式可伤害敌人 |
| Enemy | Player | **允许（true）** | 敌人未来近战/技能可伤害玩家；走玩家接收/护盾 |
| Player | Enemy/Player 自身 | **拒绝（false）** | 自身攻击拒绝；与分发器 self 校验双保险 |
| Player | Player（其他玩家/临时夹具） | **拒绝（false）** | 同阵营默认无友伤；2.7.4 前玩家攻击暂不启用过滤以保旧 A/T |
| Enemy | Enemy（同阵营/自身） | **拒绝（false）** | 敌人不攻击同类/自己 |
| Player | Neutral（木桩/中立怪） | **允许（true）** | 保持玩家能攻击训练木桩（20/30/24/20 回归前提） |
| Enemy | Neutral（木桩/中立怪） | **规则层允许（true）**，AI 目标选择默认**不主动选择** | 规则对称且允许敌方 AOE/误伤设计空间；但 2.7.2+ AI 索敌仅选 Player 队伍，避免敌人无端打木桩；若未来设计禁止敌方 AOE 伤中立，可在各自攻击源策略加白名单/过滤 |
| Neutral | 任意对象（Player/Enemy/Neutral） | **拒绝（false）** | 中立单位默认不主动敌对；若未来“中立怪被激怒”改为 Enemy 或引入显式敌对策略，不在 2.7.1 实现 |
| 任意 | 无效/PendingKill/死亡目标 | 查询先判有效与 Source!=Target；存活/属性由目标选择与分发器检查 | 死亡目标不会产生有效伤害/事件；直接调分发器仍走统一死亡拦截 |
| 环境/脚本伤害 | 任意合法目标 | **不走 `IsHostileTarget`**，直接调用 `NHRPGDamageDispatch` | 保持环境/剧情/自伤语义；阵营过滤是攻击目标选择层职责，不是伤害核心职责 |

**规则落地职责【设计建议】**

- `NHRPGDamageDispatch`：保持现有校验/单分支/结算职责，**不加阵营判断**（【事实】分发器当前无 Faction 依赖，且 A/T/U 既有语义依赖直接分发；避免把环境伤害与同队规则耦合进核心）。
- 攻击目标选择层统一调用 `NHRPGCombatTargetFilter::IsHostileTarget(Owner/Instigator, Candidate)`：
  - 玩家/敌人普攻 `UNHRPGCombatComponent::ResolveBasicAttack` 的首个阻挡命中需要跳过同阵营/自身（后续 2.7.4；注意同阵营目标目前会作为阻挡命中返回 `Miss_BlockedByWorld/Hit`，需设计“忽略同阵营继续 Sweep”还是“拒绝本次命中”，2.7.4 专项设计并验证）。
  - `FBladeRingExecutor`/`FQiDashExecutor` 候选循环跳过同阵营；`NHRPGQiBladeProjectile::ResolveHit` 对同阵营目标不结算且按 2.7.4 设计决定是否继续推进（当前单次 Sweep 命中即解析，需专项改造）。
  - 未来 `ANHRPGEnemyAIController` 目标选择只取 `Player` 队伍、存活、可见目标；不选 Neutral/Enemy。
- **2.7.1-B 阶段落地范围**：建立枚举 + `UNHRPGFactionComponent` + `NHRPGCombatTargetFilter` 纯查询 + 玩家/敌人默认挂载；**不在 2.7.1-B 对现有玩家四条攻击启用 `HostileOnly` 过滤**，以保持 A01–A10 / T01–T18 旧回归（尤其 A02–A04 使用第二个 `ANHRPGCharacter` 作为受击目标）；新敌人受击测试可直接通过统一分发器或现有玩家攻击（无过滤时同样可命中 Enemy）。2.7.4 正式接入所有攻击源并同步处理旧测试夹具（显式设目标 Team=Enemy 并记录，不静默改断言）。

### 4.3 玩家阵营扩展预留结论

- **需要预留**：将归属放进独立 `UNHRPGFactionComponent`，查询集中到 `NHRPGCombatTargetFilter`，枚举底层 uint8/BlueprintType，使未来加入 `Ally`、召唤物共享 Team、阵营关系矩阵或 `IGenericTeamAgentInterface` 映射时，不需要改动伤害分发器/属性组件/已有攻击调用点。
- **不需要现在实现**：不提前加入 `Ally`/`Summon` 枚举值或友伤开关，不做多人队伍系统；2.7.1-B 只做 Player/Enemy/Neutral 三值与统一过滤函数，保持最小可审查面。

---

## 五、统一伤害调用流程图【设计建议 + 现有事实标注】

### 5.1 玩家 → 敌人（作为伤害目标）

```text
玩家输入 / 现有四条攻击路径（【事实】2.7.0-B 已全部接入）
  普攻 ResolveBasicAttack | 剑气斩 QiBlade::ResolveHit |
  剑影环斩 FBladeRingExecutor | 御剑突进 FQiDashExecutor
          │ 构造 FNHRPGDamageInfo（Base/Multiplier/…）+ Request
          │ Instigator = 玩家角色；Causer = 玩家角色（QiBlade 当前为施法者）
          ▼
NHRPGDamageDispatch::ApplyCombatDamageToActor(Request)        【现有事实】
  ├─ 目标无效/PendingKill → 默认结果
  ├─ 非空无效 Instigator/Causer → 默认结果
  ├─ Instigator==Target 或 Causer==Target → 默认结果
  ├─ 目标属性组件 IsDead() → 默认结果
  ├─ Cast<INHRPGDamageReceiver>(Target) 成功 → return ReceiveCombatDamage(...)（单分支）
  └─ 否则有属性组件 → return AttributeComponent->ApplyCombatDamage(...)（普通目标回退）
          │ 敌人命中接口分支
          ▼
ANHRPGEnemyCharacter::ReceiveCombatDamage(Info, Instigator, Causer)   【设计建议】
  ├─ !AttributeComponent || bInvulnerable || IsDead() → 默认结果（不写来源/不触发事件）
  ├─ 记录本次 Instigator/Causer 上下文（供 OnDamaged/OnDied 钩子/未来仇恨/掉落）
  ├─ ModifiedInfo = Info；ModifyIncomingDamageBeforeApply(ModifiedInfo) 默认 no-op，最多一次
  └─ return AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser)
          ▼
UNHRPGAttributeComponent::ApplyCombatDamage(...)（【现有事实】）
  ├─ 死亡或 BaseDamage<=0 → 返回 bApplied=false
  ├─ 公式：Base × Multiplier ×（暴击时 Crit）− Defense → ×(1−Resistance)
  ├─ FinalDamage<=epsilon → 返回 bApplied=false
  └─ ApplyFinalDamageInternal(FinalDamage, DamageCauser)
          ├─ AppliedDamage=min(Health, FinalDamage)；>0 才扣血
          ├─ LastDamageCauser = IsValid(Causer) ? Causer : nullptr   （事件之前）
          ├─ OnHealthChanged → OnDamaged →（Health<=0）++DiedEventCount → OnDied
          └─ 返回 Applied/Max/Remaining/bApplied/bKilled
          ▼
敌人 HandleOwnerDamaged（受击表现/未来仇恨）；HandleOwnerDied（见第六节）
```

- 四条玩家攻击**无需改分发器/属性组件**即可命中实现接口的敌人；`ANHRPGEnemyCharacter::ReceiveCombatDamage` 执行一次后直接进属性组件，不会再次进入 `ANHRPGCharacter` 分支或重复扣血。
- 若未来在 2.7.4 启用阵营过滤，`Player→Enemy` 允许；`Player→Player` 拒绝；2.7.1-B 暂不启用玩家攻击过滤，因此旧测试不受影响（见第四节）。

### 5.2 敌人 → 玩家（未来 2.7.4 攻击方，非本阶段实现）

```text
未来 ANHRPGEnemyAIController 在 Attack 状态（2.7.2/2.7.3 之后）
  → ANHRPGEnemyCharacter::CombatComponent->TryBasicAttack()   （2.7.4 接入；2.7.1 不调用）
      → 敌人位置/前向 Sweep(ECC_Pawn)；目标筛选接入 NHRPGCombatTargetFilter（2.7.4）
      → 构造 Request{
            TargetActor = 玩家/未来敌对目标,
            DamageInfo  = 由 EnemyDefinition 的 AttackDamage/倍率等组装,
            DamageInstigator = 敌人角色（责任攻击者）,
            DamageCauser     = 敌人角色（直接来源；未来远程弹道/武器可改为弹道/武器 Actor）
        }
      → NHRPGDamageDispatch::ApplyCombatDamageToActor(Request)
          → 玩家 ANHRPGCharacter::ReceiveCombatDamage
          → ANHRPGCharacter::ApplyCombatDamage
              → SkillComponent->ModifyIncomingDamage（护盾只一次）
              → AttributeComponent->ApplyCombatDamage（统一公式/来源/事件）
```

- 示例期望（未来 2.7.4 测试基准，非本阶段运行）：敌人 AttackDamage=20 对无盾玩家应扣 20；玩家 50% 剑气护体下应扣 10（不是 5）；`LastDamageCauser` 记录为 Causer（敌人/弹道）；`Instigator` 与 `Causer` 分离传递。
- 攻击方参数全部来自 `EnemyDefinition`，不硬编码，不新建第二套敌方攻击/伤害公式。

### 5.3 `Instigator` 与 `Causer` 语义【设计建议，结合现有事实】

| 场景 | `DamageInstigator` | `DamageCauser` | 当前/未来用途 |
|---|---|---|---|
| 玩家普攻/环斩/突进（【事实】现有） | `GetOwner()` 玩家角色 | `GetOwner()` 玩家角色 | —— |
| 玩家剑气斩（【事实】现有） | `Causer`（施法者/InstigatorActor） | 施法者 | 保持 A07/T04 旧语义 |
| 敌人普攻（未来） | 敌人角色 | 敌人角色（或武器 Actor，若实现武器） | 未来仇恨/击杀归属用 Instigator；来源用 Causer |
| 敌方远程弹道/技能（未来） | 施放敌人 | 弹道/效果 Actor（或敌人，按攻击定义） | 同上；`LastDamageCauser` 只记录 Causer，不自动等价 Instigator |
| 旧 `ApplyDamage` / `TakeDamage` / 无来源环境 | `nullptr` | `nullptr` | 允许；成功伤害清空旧来源 |

- **现有事实**：`UNHRPGAttributeComponent::LastDamageCauser` 只保存 `DamageCauser`（`ApplyFinalDamageInternal` cpp:87）；`DamageInstigator` 只透传到 `ReceiveCombatDamage`，属性组件当前不持久化它；玩家 `ReceiveCombatDamage` 当前忽略 Instigator。
- **设计建议**：敌人 `ReceiveCombatDamage` 在调用属性组件之前捕获本次 `Instigator/Causer`（弱引用/Transient），供 `OnEnemyDamaged/OnEnemyDefeated` 钩子与未来仇恨系统使用；未来击杀归属/经验奖励必须使用 **Instigator**，弹道/武器作为 Causer 时不得误把弹道当击杀者；若通过旧直接属性入口/环境路径（Instigator 为空）死亡，钩子回退 `GetLastDamageCauser()` 并明确 `Instigator=nullptr`，不编造来源。**不修改现有属性组件事件签名，不在本阶段新增映射表**。

---

## 六、死亡机制与重置/扩展钩子【设计建议，基于现有事实】

### 6.1 死亡流程

```text
致命伤害进入（经分发器→敌人 ReceiveCombatDamage→属性组件 ApplyCombatDamage）
  │
  ▼
UNHRPGAttributeComponent::ApplyFinalDamageInternal（【事实】）
  ├─ FinalDamage<=0 || IsDead() → 返回 0（不更新来源/不触发事件）
  ├─ 扣血，AppliedDamage>0
  ├─ LastDamageCauser = IsValid(InDamageCauser) ? InDamageCauser : nullptr（事件之前）
  ├─ OnHealthChanged.Broadcast
  ├─ OnDamaged.Broadcast(AppliedDamage, Health)
  └─ 若 Health<=0：++DiedEventCount；OnDied.Broadcast(this)
          │ 同步回调（调用栈内，不可在此直接 Destroy Actor）
          ▼
ANHRPGEnemyCharacter::HandleOwnerDied(DeadComponent)（【设计建议】）
  ├─ DeadComponent != AttributeComponent → 忽略
  ├─ bDeathHandled == true → 直接返回（幂等；重复/重入保护）
  ├─ bDeathHandled = true
  ├─ 记录 DefeatContext{Enemy=this, Instigator=最近有效 Instigator, Causer=LastDamageCauser/捕获值,
  │                     EnemyId=EnemyDefinition?…, DeathLocation=GetActorLocation()}
  ├─ 若之前 InCombat：CombatState=Dead，广播战斗结束/状态变化一次（reason=Death）
  │  否则直接 CombatState=Dead
  ├─ 停止移动与未来 AI/攻击：StopMovementImmediately + DisableMovement；
  │  清理由敌人自身持有的计时器（若未来有）；禁用后续 Tick/攻击入口
  ├─ 表现（2.7.1-B 最小可留空/占位，2.7.5 完善）：不在此函数 Destroy、不重复广播 OnDied
  ├─ 尸体保留：默认 LifeSpan=0；保留 Actor/网格表现；碰撞策略按配置（见 6.2）
  └─ 调用 HandleDefeatRewardHooks(DefeatContext)（默认空实现；未来掉落/经验接入）
```

### 6.2 死亡/重复伤害/结束/尸体规则

| 设计项 | 建议方案 |
|---|---|
| 死亡状态 | 唯一事实源：`AttributeComponent->IsDead()`（`Health<=0`）；`ANHRPGEnemyCharacter::IsDead()` 只委托；`CombatState` 额外表示 `Dead`（用于战斗结束/停止控制），不另存生命值或第二个死亡布尔计数 |
| 重复伤害拦截 | 三层现有+设计门控：①分发器在目标属性组件 `IsDead()` 时直接返回默认结果（现有事实 cpp:38–42）；②敌人 `ReceiveCombatDamage` 入口 `!AttributeComponent || bInvulnerable || IsDead()` 返回默认（不更新来源、不进公式/事件）；③属性组件 `ApplyCombatDamage`/最终核心拒绝死亡（现有事实）；死亡后 `DiedEventCount` 不增加、`OnDamaged/OnDied` 不再广播 |
| 死亡事件 | 只由 `AttributeComponent::OnDied` 广播一次；敌人在 `BeginPlay` 用 `AddUniqueDynamic` 绑定；`bDeathHandled` 仅防自身副作用重复；敌人**不**递增 `DiedEventCount`、不手动广播 `OnDied`；蓝图通过 `OnEnemyDefeated` 一次性收到；`OnEnemyDamaged` 由 `OnDamaged` 转发（仅实际正伤害时） |
| 战斗结束状态 | 敌人自身 `CombatState: Idle / InCombat / Dead`；`BeginCombat()`（仅存活且 Idle→InCombat）、`EndCombat()`（仅 InCombat→Idle，脱战/丢失目标/Leash 回程用）、死亡时由 `HandleOwnerDied` 置 Dead 并广播一次“战斗结束（原因=死亡）”；**当前无全局遭遇/战斗管理器**（GameMode 为模板桩），本阶段不新建全局系统；未来遭遇/战斗导演可监听敌人状态与 `OnEnemyDefeated`。AI 细分状态（Chase/Attack/Return）留给 `ANHRPGEnemyAIController`（2.7.2/2.7.3），不塞进基础类 |
| 尸体保留 | 默认不销毁：`bDeathHandled` 后保持 Actor 存活、网格/表现保留（死亡姿态/材质由 2.7.5 做）；`LifeSpan` 默认 0（永久保留直到遭遇/关卡清理）；`CorpseLifetime` 可未来配置，0=不自动销毁；不在 `OnDied` 调用栈内 `Destroy()`；若未来使用 Timer 延迟处理，必须由敌人在 `EndPlay`/重置时清理 Timer；2.7.1-B 不实现正式死亡动画/掉落物/尸体物理 |
| 尸体碰撞 | 默认：停止移动并关闭对 Pawn 的阻挡（避免尸体堵住玩家/敌人移动），保留可被查询/可交互（若后续需要拾取改用 Visibility/自定义通道）；具体用 `CapsuleComponent` 通道设置在 2.7.1-B PIE 验证（碰撞 Profile/哪些通道忽略）。也可按 `EnemyDefinition` 未来做 `bDisableCollisionOnDeath`；**2.7.1-B 先实现最小合理默认并记日志/PIE验证**，不修改玩家/木桩碰撞 |
| 重置机制 | 见 6.3；提供 `ResetEnemy()`，不自动周期重生（无 AI/遭遇系统） |
| 未来掉落接口 | 预留 `OnEnemyDefeated` + `HandleDefeatRewardHooks(const FNHRPGEnemyDefeatContext&)`（默认空实现/BlueprintNativeEvent 可选）；2.7.1-B **不创建**掉落物品 Actor/DataAsset/背包/拾取系统；未来掉落系统只订阅/覆写钩子，不修改伤害核心 |
| 未来经验奖励接口 | 同一 `DefeatContext` 提供 `Instigator`/`Causer`/`EnemyId`；未来经验系统用 `Instigator` 查找玩家属性/任务系统并调用`AddExperience`（现有属性组件有 `AddExperience`，但 2.7.1-B **不调用**）；`EnemyDefinition` 暂不定义奖励数值/掉落表，待奖励系统设计后另阶段新增字段；**本阶段不实现经验奖励** |
| 环境/无攻击者死亡 | 旧 `TakeDamage`/环境直接调用属性组件时 `Instigator=nullptr`、`Causer` 可能为 nullptr/环境 Actor；`HandleOwnerDied` 的 `DefeatContext` 如实记录空来源或 `LastDamageCauser`；不依赖事件内旧来源（2.7.0-B 已保证来源在事件前更新/清空） |

### 6.3 `ResetEnemy()` 建议流程【设计建议】

```text
ResetEnemy()
  ├─ 如正在受击/未来 AI/攻击中：先中止自身控制/计时（2.7.1 无 AI；2.7.3+ 需停 AIController 动作）
  ├─ 清除敌人自身计时器/临时状态（bDeathHandled=false；bInvulnerable 按定义复位；CombatState=Idle）
  ├─ AttributeComponent->InitializeResources(定义值...)：恢复 MaxHealth/Health 等；成功广播 OnHealthChanged；
  │    不触发 OnDamaged/OnDied；不重置 DiedEventCount（历史计数保留，便于测试/与木桩一致）；
  │    清空 LastDamageCauser（避免旧击杀者残留）；具体签名见第九节
  ├─ 恢复胶囊/移动：恢复碰撞响应（按出生默认）、EnableMovement 或 ResetMovementState；
  │    StopMovementImmediately；未来 CombatComponent/ AIController 状态复位（2.7.4+ 需相应 Reset 接口）
  ├─ 传送到 InitialSpawnLocation/InitialSpawnRotation（SetActorLocationAndRotation+TeleportPhysics；
  │    或 TeleportTo；不改变关卡默认布置）
  ├─ 重新允许受击（属性组件已非死亡；bDeathHandled=false）；不重新广播死亡事件；不重建 Actor
  └─ 更新 UI/表现（若有）并记录日志
```

- `InitialSpawnLocation/Rotation` 在 `BeginPlay` 记录；`ResetEnemy` 不依赖关卡硬编码坐标，且不调用 `Destroy`/重新 Spawn，测试/遭遇可预测。
- 2.7.1-B 只重置基础类/属性/移动/位置；**战斗组件冷却复位与 AI 控制器复位**在 2.7.4+/2.7.2 需分别补接口（当前 `UNHRPGCombatComponent` 的 `bHasAttacked/LastAttackTime` 为 private，无 reset 方法）；不要提前把后续 AI 逻辑塞进基础类。
- 重置唯一性：`ResetEnemy` 在单机/授权下发调用；不设计多人复制/权限；若未来联机需另设服务器权威约束。

---

## 七、未来 AI 扩展接口（本阶段不实现 AI）【设计建议】

> 以下全部是后续阶段接口预留；**2.7.1-B 不创建 AI 控制器、不添加 `AIModule/NavigationSystem/GameplayTasks`、不写 Tick/感知/移动/攻击行为**。

| 能力 | 未来阶段与所有权 | 依赖的敌人基类接口/事件 | 数据来源 | 验收注意 |
|---|---|---|---|---|
| 感知系统 | 2.7.2 `ANHRPGEnemyAIController` 持有 `UAIPerceptionComponent` + Sight 配置 | 敌人 `GetActorLocation`/Faction/IsDead；控制器感知玩家 | `EnemyDefinition` 扩展 `SightRadius/LoseSightRadius/FieldOfViewAngle`（2.7.2 增加） | 需新增 `AIModule/NavigationSystem/GameplayTasks` 到 `NineHeavensRPG.build.cs` 并真实编译验证（【待验证】）；感知不改变敌人基础类生命逻辑 |
| 目标选择 | 2.7.2 `ANHRPGEnemyAIController` | `NHRPGCombatTargetFilter::IsHostileTarget` + 仅选 `Player` 队伍、有效存活、可见 | 同上 | Enemy/Neutral 不被自动选为目标；目标死亡/丢失清空；控制器不选玩家以外目标 |
| 仇恨记录 | 2.7.2/2.7.3（可放 `ANHRPGEnemyAIController` 或独立 `UNHRPGThreatComponent`，2.7.2 评审定） | 敌人 `ReceiveCombatDamage` 捕获 `DamageInstigator/DamageCauser`；`OnEnemyDamaged/OnEnemyDefeated` 提供本次上下文；`GetLastDamageCauser` 仅作 Causer 回退 | 未来仇恨表按 `Instigator` 聚合，不用弹道 Causer 顶替攻击者 | 现有 `LastDamageCauser` 只存 Causer（【事实】）；新增钩子需在 2.7.1-B 捕获上下文且不改变属性组件事件顺序，测试需覆盖弹道 Causer≠Instigator 场景（未来阶段） |
| 追击 | 2.7.3 `ANHRPGEnemyAIController` 最小 C++ FSM（Idle/Chase/Attack-Prepare/Return/Dead） | AI 调 `Enemy->BeginCombat()`/`EndCombat()`、`GetInitialSpawnLocation()`、`GetAggroRadius()/GetLeashRadius()`、`Enemy->CombatComponent` 参数；死亡事件停控制器 | `EnemyDefinition` 的 `MoveSpeed/AggroRadius/LeashRadius` | 需导航（NavMesh 可用性未验证）；无导航时另评审官方移动回退方案；不在 2.7.1-B 实现 |
| 攻击行为 | 2.7.4 `ANHRPGEnemyAIController` Attack 状态 + 现有 `CombatComponent::TryBasicAttack` | 复用 `TryBasicAttack()`→统一分发器；2.7.4 在 `ResolveBasicAttack` 接入 `IsHostileTarget`/跳过同阵营；敌人 Recieve 目标为玩家走护盾 | `EnemyDefinition.AttackDamage/AttackCooldown/AttackRange/AttackSweepRadius`；动画/音效可由 BP 覆盖 | 不改玩家技能数值；验证无盾 20/盾 10（示例）、一次挥击一次结算、同阵营/自身拒绝 |
| 脱战返回出生点 | 2.7.3 `ANHRPGEnemyAIController`（Leash 超限/目标丢失/目标死亡） | `GetInitialSpawnLocation/Rotation()`；到达/放弃时 `EndCombat()`；不直接传送（AI 移动）；`ResetEnemy()` 仅用于测试/遭遇重置 | `EnemyDefinition.LeashRadius/MoveSpeed` | 返回过程受碰撞/导航限制；击杀死亡后不返回；区分 `CombatState.Dead` 与活着脱战 `Idle` |
| 全局战斗结束/遭遇 | 未来遭遇/战斗导演（当前无；GameMode 为模板桩） | 监听每敌人 `CombatState` 变化/`OnEnemyDefeated`；不要求 2.7.1 新建单例/GameMode 业务 | 未来遭遇配置 | 本阶段只保证单敌人可查询状态/死亡结束；不声称已存在全局系统 |

**推荐预留的最小钩子（2.7.1-B 可只实现空实现/事件，不实现 AI）：**

- 查询接口：`IsDead()`、`IsInCombat()`、`GetInitialSpawnLocation()`、`GetInitialSpawnRotation()`、`GetEnemyDefinition()`、`GetAttributeComponent()`、`GetCombatComponent()`、`GetFactionComponent()`、`GetAggroRadius()/GetLeashRadius()`（若 DataAsset 预留字段）。
- 状态接口：`BeginCombat()`、`EndCombat()`、`ResetEnemy()`；`CombatState` 只读 + 状态变化事件（可选）。
- 事件/上下文：`OnEnemyDamaged`（经原 `OnDamaged` 转发）、`OnEnemyDefeated`（一次性，含 `FNHRPGEnemyDefeatContext` 的 Instigator/Causer/EnemyId/DeathLocation）；`HandleDefeatRewardHooks` 默认空实现（供 2.7.5+掉落/经验扩展）。
- 敌人基类不自带 AI Tick/寻路；未来 AI 控制器通过上述接口驱动，避免把 AI/仇恨/掉落逻辑耦合进 `ANHRPGAttributeComponent` 或 `NHRPGDamageDispatch`。
- **AIModule 引入计划**：2.7.2/2.7.3 再在 `NineHeavensRPG.build.cs` 添加 `AIModule`、`NavigationSystem`、`GameplayTasks`（按实际 include 最小化），并真实编译验证；2.7.1-B 不修改 `Build.cs`。Existing `.uproject` 的 `StateTree/GameplayStateTree` 插件虽启用但当前无源码使用，不作为必需依赖；2.7.3 用最小 C++ FSM，是否使用 StateTree 另评审。

---

## 八、潜在风险与缓解

| # | 风险 | 依据/影响 | 缓解/验收要求 |
|---:|---|---|---|
| 1 | **2.7.0-B 尚未提交/归档**，工作区与 HEAD 不一致 | 当前 HEAD `43d7bf4...` 不含 2.7.0-B 分发/接口；若 2.7.1-B 直接从 HEAD 开工会丢失依赖；证据/报告也 untracked | 2.7.1-B 前先由负责人完成 2.7.0-B 提交/归档并记录基线；2.7.1-B 以确认后的基线为起点，不混入未验收变更；本任务不提交 |
| 2 | 给 `ANHRPGCharacter` 增加 `FactionComponent` 可能影响既有 `BP_ThirdPersonCharacter` CDO/蓝图加载 | C++ 父类新增默认子对象组件；玩家蓝图派生资产可能继承组件，CDO/依赖变化；2.7.0-B B0 曾验证当前资产兼容但未验证此改动 | 2.7.1-B 仅加组件/默认 Team=Player，不改既有 UFUNCTION/伤害签名；编译后做真实编辑器蓝图加载/CDO/脏包检查（同 B0 方法）；若资产出现不兼容则回退方案（例如 `GetActorTeam` 识别 `ANHRPGCharacter` 而不加组件）并记录；不修改/重定向既有蓝图资产除非另授权 |
| 3 | 分发器不做阵营判断，直接调用仍可伤害同阵营目标 | 2.7.0-B 分发器仅校验有效性/自身/死亡；阵营过滤放在目标选择层；若未来只依赖分发器会误以为友伤已禁止 | 所有玩家/敌人的攻击目标选择必须统一调用 `NHRPGCombatTargetFilter::IsHostileTarget`；2.7.4 前测试明确不启用玩家攻击过滤；测试矩阵覆盖 `IsHostileTarget` 真值表；直接分发/环境伤害保留原语义（文档明确） |
| 4 | 旧 A02–A04 玩家同阵营目标夹具冲突 | 旧测试用 `Summon ANHRPGCharacter` 作为受击/护盾目标；若玩家攻击启用过滤，Player→Player 被拒导致旧回归失败 | 2.7.1-B 不在玩家攻击启用过滤；2.7.4 启用时仅将测试夹具目标 Team 改 Enemy 并记录（不改断言/数值）；或经评审另行决定；不静默改变旧测试 |
| 5 | 旧接口/旁路绕过敌人接收门控/护盾/减伤 | 公开 `UNHRPGAttributeComponent::ApplyCombatDamage` 仍可在蓝图/脚本直接调用，绕过 `ANHRPGEnemyCharacter::ReceiveCombatDamage`（`bInvulnerable`/未来减伤）；B0 已确认已检蓝图无旧接口调用，但残留 API 仍在 | 游戏 C++ 路径一律走 `NHRPGDamageDispatch`；2.7.1-B 测试验证玩家四技能/普攻走接口；文档记录直调属性组件的残余，不删除/改旧 UFUNCTION；未来经蓝图审计后考虑收窄访问或在属性核心统一防护（另立项） |
| 6 | `Instigator` 当前不持久化、`LastDamageCauser` 只存 Causer | 未来弹道/武器攻击弹道是 Causer，Instigator 才是敌人；仅读 `GetLastDamageCauser` 会把弹道当击杀者/仇恨对象；旧事件无 Instigator 参数 | 2.7.1-B 敌人 `ReceiveCombatDamage` 在属性调用前捕获 Instigator/Causer 上下文供 `OnEnemyDamaged/OnEnemyDefeated`；未来掉落/经验/仇恨使用 Instigator；无来源路径回退空并如实记录；不改现有属性事件签名/顺序 |
| 7 | `OnDied` 同步回调内重入/销毁风险 | `ApplyFinalDamageInternal` 在调用栈内广播 `OnDied`；若监听器销毁 Actor/再受伤/改 Health/DiedEventCount，可能弱引用失效/重复事件 | `HandleOwnerDied` 只做幂等副作用（`bDeathHandled`），不 Destroy、不重入伤害、不写生命/死亡计数；尸体默认保留、延迟清理由未来阶段用安全的 Timer/Actor 生命周期管理；所有 Timer 在 EndPlay/Reset 清理 |
| 8 | 敌人 `ReceiveCombatDamage` 重复执行护盾/减伤/公式 | 若错误调用玩家 `ModifyIncomingDamage` 或在敌人接收器又调用属性公式二次；或敌人挂了默认玩家剑修技能组件 | 敌人接收器只调用 `AttributeComponent->ApplyCombatDamage` 一次；`ModifyIncomingDamageBeforeApply` 默认空且仅一次；基础敌人不挂 `UNHRPGSkillComponent`；测试断言带盾玩家目标仍 10/15/12/10（不改），敌人无盾 20/30/24/20 |
| 9 | 复用 `UNHRPGCombatComponent` 的缺口 | 当前按 Owner 位置/前向 Sweep，单选首个阻挡目标；无阵营筛选、无攻击重置；默认官方临时动画；若同阵营目标阻挡，过滤后可能需要“跳过继续 Sweep”设计 | 2.7.1-B 仅挂载/配置数值，不启用 AI 攻击；2.7.4 专项设计目标筛选（包括跳过同阵营/弹道处理）并测试；后续补 CombatComponent 冷却复位接口；动画/音效由敌人蓝图覆盖占位资源，不改玩家技能数值 |
| 10 | 碰撞/命中几何与尸体碰撞 | 敌人 `ACharacter` 胶囊默认 Profile/通道需确保玩家普攻/QiBlade/环斩/突进能命中；若死亡禁用碰撞方式不当可能阻挡玩家/攻击或使尸体穿模 | 2.7.1-B 在真实 PIE 验证四条玩家攻击命中新敌人（ECC_Pawn）；明确胶囊/网格碰撞；死亡停移动并按设计设置对 Pawn 忽略/Query 保留；不修改木桩碰撞；测试检查尸体不阻塞/无残留 |
| 11 | DataAsset 数值外置与缺失 | 若 `EnemyDefinition` 为空/字段非法（MaxHealth<=0、冷却过短等）可能产生负血、除零或硬编码回退悄悄生效 | `ApplyEnemyDefinition` 做合法性校验（Clamp/日志警告/回退安全默认）；正式敌人必须有 DataAsset；所有敌人/攻击数值由资产提供；不改现有 `DA_NHRPG_JianXiuSkillSet.uasset`；数值测试从资产读取实际期望 |
| 12 | 修改 `UNHRPGAttributeComponent` 初始化方法影响玩家/木桩 | 属性组件是玩家、木桩共用核心；若 `InitializeResources` 误广播 OnDamaged/OnDied、重置 DiedEventCount 或改公式，会破坏旧测试/语义 | 新方法只用于设置资源上限/当前值并广播资源变化（OnHealthChanged 等），不广播 OnDamaged/OnDied、不改公式/死亡核心/事件顺序、不重置历史 `DiedEventCount`；保留所有现有 UFUNCTION 签名；2.7.1-B 跑 A/T/U 回归验证无变化；如评审认为风险大于收益，可采用敌人 `ResetEnemy` 直接安全写入+广播的备选方案，但仍不得改公式 |
| 13 | UE5.9 AI/导航/StateTree 兼容性未验证 | 2.7.1-B 设计不编译/不运行；未来 2.7.2/3 才加 AIModule/NavigationSystem/GameplayTasks；当前无 NavMesh 证据、StateTree 插件仅启用未使用 | 2.7.2/2.7.3 授权后实际添加依赖并编译；先检查测试地图 NavMesh；优先最小 C++ FSM；引入失败即停在该阶段，不把未验证 API 写入 2.7.1-B |
| 14 | 全局战斗结束/掉落/经验被误解为已包含 | 当前 GameMode 模板桩无战斗管理器；2.7.1-B 设计为每敌人状态+钩子，不实现全局遭遇/掉落/经验 | 本报告/后续任务明确区分：2.7.1-B 只做 `CombatState` 与空钩子；掉落/经验/遭遇系统分别立项设计；不自动扩范围 |
| 15 | 资产/蓝图改动与归档保护 | 2.7.1-B 不应修改已有 DataAsset/Blueprint/Config；新敌人蓝图/DataAsset `.uasset` 创建需要编辑器资产授权；历史证据/报告不可改 | 2.7.1-B 代码文件仅新增/修改清单内源码；不创建/修改 `.uasset/.umap/.ini`；测试夹具尽量用原生 C++/运行时对象；若需新 BP/DataAsset，另立编辑器授权步骤并保留旧证据不覆盖 |

---

## 九、需要修改的文件清单（2.7.1-B 实施建议；本任务均未改动）

> 以下为**设计建议**的 2.7.1-B 范围，不是本任务执行结果；实际开工以批准后的任务书为准。所有路径相对项目根 `G:\NineHeavensRPG\`。

### 9.1 新增源码（建议）

| 文件 | 类型 | 建议职责 | 2.7.1-B 最小范围 |
|---|---|---|---|
| `Source/NineHeavensRPG/Characters/NHRPGEnemyCharacter.h` | 新增 | 敌人基类声明：继承 `ACharacter`+`INHRPGDamageReceiver`；Attribute/Combat/Faction/Definition；状态/事件/接收/重置/出生点/扩展钩子 | 提供类、组件、初始化/受击/死亡/重置/战斗状态；不含 AI 行为 |
| `Source/NineHeavensRPG/Characters/NHRPGEnemyCharacter.cpp` | 新增 | 构造/ BeginPlay / ApplyEnemyDefinition / ReceiveCombatDamage / HandleOwnerDamaged/Died / BeginCombat/EndCombat / ResetEnemy / 事件转发 | 同上；默认无 AI、无攻击触发、无掉落/经验实现 |
| `Source/NineHeavensRPG/Combat/NHRPGFactionComponent.h/.cpp` | 新增 | `UNHRPGFactionComponent`：Team 属性、Get/Set；默认 Neutral，由所属类设为 Player/Enemy | 最小组件；可 BlueprintReadWrite/BlueprintPure |
| `Source/NineHeavensRPG/Combat/NHRPGCombatTargetFilter.h/.cpp` | 新增 | `GetActorTeam`、`IsHostileTarget` 纯查询；无状态/无对象依赖；规则见第四节 | 2.7.1-B 只建立并单测/查询；不改现有攻击过滤 |
| `Source/NineHeavensRPG/Data/NHRPGEnemyDataAsset.h` | 新增 | `UNHRPGEnemyDataAsset`（建议 `UPrimaryDataAsset`）字段：EnemyId/DisplayName/MaxHealth/AttackDamage/AttackCooldown/AttackRange/AttackSweepRadius/MoveSpeed/AggroRadius/LeashRadius；必要时 `.cpp` 仅用于验证辅助 | 不创建 `.uasset`；不改已有 DataAsset；所有字段供未来数值配置 |

### 9.2 修改现有源码（建议）

| 文件 | 建议修改内容 | 明确不改/保护项 |
|---|---|---|
| `Source/NineHeavensRPG/Combat/NHRPGCombatTypes.h` | 追加 `UENUM(BlueprintType) enum class ENHRPGCombatTeam : uint8 { Neutral=0, Player=1, Enemy=2 }`（放在文件合适位置，保留现有 `ENHRPGDamageType`/`FNHRPGDamageInfo`/`FNHRPGDamageResult` 不变） | 不改现有枚举数值/结构字段/公式字段/蓝图签名；不提前加 Ally/Summon |
| `Source/NineHeavensRPG/Characters/NHRPGCharacter.h/.cpp` | 构造中新增 `UNHRPGFactionComponent` 默认 `Team=Player`；可选 `GetFactionComponent()` BlueprintPure；包含 Faction 头 | 不改现有 `ApplyDamage/ApplyCombatDamage/ReceiveCombatDamage` 签名与行为、不改相机/技能/输入/移动；不启用玩家攻击阵营过滤（2.7.4 再评估）；不修改既有蓝图资产 |
| `Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h/.cpp` | 新增公开资源初始化/重置辅助（建议名 `InitializeResources(float InMaxHealth, float InMaxMana, float InMaxStamina, bool bRefillCurrent = true)`；具体签名 2.7.1-B 评审冻结）：设置上限/当前值并钳制，广播对应资源变化；清空 `LastDamageCauser`（供敌人初始化/Reset），不广播 OnDamaged/OnDied、不重置 `DiedEventCount` 历史计数；敌人 `ApplyEnemyDefinition`/`ResetEnemy` 使用 | **不改**现有 `ApplyCombatDamage` 公式/扣血核心/事件顺序/`TakeDamage` 路由/`LastDamageCauser` 事件前写入语义；不删改任何 UFUNCTION 签名；不改变玩家默认资源初始化（玩家不调用新方法或行为等价）；不修改木桩代码 |

### 9.3 明确不改的文件/范围（2.7.1-B 建议）

- **不改**：`Combat/NHRPGDamageDispatch.h/.cpp`、`Combat/NHRPGDamageReceiver.h`、`Combat/NHRPGCombatComponent.*`（2.7.4 才做阵营筛选/冷却重置）、`Skills/NHRPGQiBladeProjectile.*`、`Skills/NHRPGSkillExecutors.cpp`、`Skills/NHRPGSkillComponent.*`、`Characters/NHRPGTrainingDummy.*`、`Characters/ThirdPersonCharacter.*`、`Systems/*`、`UI/*`、`NineHeavensRPG.build.cs`、所有 `Config/*.ini`、所有现有 `.uasset/.umap`、`Content/NineHeavensRPG/Data/Skills/DA_NHRPG_JianXiuSkillSet.uasset`、README/DevelopmentLog/Project-Master-Board、历史报告/证据（含 2.7.0-B 及 B-R/F01 证据）。
- **未来新增（非 2.7.1-B）**：`AI/NHRPGEnemyAIController.h/.cpp`（2.7.2/2.7.3）、可能的 `Combat/NHRPGThreatComponent.h/.cpp`（2.7.2/3 视设计）、敌人 `.uasset` DataAsset/Blueprint（需编辑器授权）、2.7.4 的阵营筛选/CombatComponent 重置修改、2.7.5 的敌人表现/血条/可能的新 WBP、未来掉落/经验系统文件/资产（未设计实现）。
- **2.7.1-B 测试/证据（不在本任务创建）**：建议新测试脚本放本地 `Saved/Task271/`（ignored），证据归档新目录 `Docs/Evidence/Task-2.7.1-B/`，完成报告 `Docs/Task-2.7.1-B-Completion-Report.md`；不覆盖旧证据/报告。

---

## 十、分阶段实施计划【设计建议】

| 阶段 | 范围/交付 | 明确不做 | 进入下一阶段的门禁/验证（未来阶段） |
|---|---|---|---|
| **2.7.1-A（本任务）** | 只读调查 + 本架构设计报告；列出事实/建议/风险/文件清单/计划 | 不编码、不建源码/资产、不编译、不 PIE、不改 Git、不开始 B | 技术评审（ChatGPT/负责人）批准本设计后再授权 2.7.1-B |
| **2.7.1-B（下一步，尚未开始）** | 建议按最小增量实施：① `ENHRPGCombatTeam`+`NHRPGCombatTargetFilter`；② `UNHRPGFactionComponent`；③ 玩家 `FactionComponent=Player`；④ `UNHRPGAttributeComponent::InitializeResources`（保持公式/事件不变）；⑤ `NHRPGEnemyDataAsset` 类；⑥ `ANHRPGEnemyCharacter`（继承/组件/接收/死亡/出生点/Reset/战斗状态/钩子；无 AI/攻击/掉落/经验）；不启用玩家攻击阵营过滤 | 不实现 AI、感知、仇恨、追击、攻击行为；不实现掉落/经验；不创建/修改 `.uasset/.umap/.ini`；不改木桩/玩家旧签名/既有测试；不提交前阶段证据 | 真实 UE5.9 编译 Succeeded；蓝图加载/CDO 检查（含新增 Faction 对 `BP_ThirdPersonCharacter` 的影响）；E01–E07/F01 等新测试；A01–A10、T01–T18、U01–U18 回归全通过；日志扫描/PIE 运行期 0 错误；证据/完成报告归档；不改产品源码以外资产（新测试夹具除外）；经批准才进入 2.7.2 |
| **2.7.1-C（可选编辑器资产任务，需另授权）** | 创建新 `DA_NHRPG_Enemy_*` DataAsset 与少量原生/Blueprint 测试敌人（不改现有 DataAsset/BP），并做真实资产加载验证 | 不修改旧资产/不大量生成关卡敌人；不在本阶段自动做 | 资产加载/引用/烹饪/Blueprint Up To Date 检查；敌人可由测试夹具生成并按 DataAsset 初始化；是否拆到 B 内由评审决定 |
| **2.7.2** | `ANHRPGEnemyAIController` + AI Perception/Sight；目标选择只取存活 Player 队伍；`IGenericTeamAgentInterface` 映射；扩展感知 DataAsset 字段；必要时 Build.cs 加 `AIModule/NavigationSystem/GameplayTasks` 并真实编译 | 不实现移动追击/攻击伤害；不改玩家/旧技能 | P01–P08：感知/目标选择（Enemy/Neutral 不选）、丢失目标/死亡清空、无副作用；A/T 回归 |
| **2.7.3** | 最小 C++ FSM：Idle→Chase→Attack-Prepare→Return/Idle；MoveToActor/Leash/返回出生点；死亡/暂停门控；检查测试地图 NavMesh（必要时资产授权） | 不实现实际攻击伤害（或按评审仅占位动画）；不改玩家核心 | B01–B08：状态转换、移动不穿墙、Leash、暂停/死亡冻结、目标丢失返回；A/T 回归 |
| **2.7.4** | AI Attack 状态触发 `UNHRPGCombatComponent::TryBasicAttack()`；接入 `IsHostileTarget` 到普攻/四技能/敌人目标选择；必要时处理同阵营目标在 Sweep/弹道中的跳过/继续；处理旧 A02–A04 夹具目标 Team 与 CombatComponent 重置 | 不新建第二套攻击/伤害系统；不改公式/数值；不扩大技能范围 | C01–C10、F01–F08、S01–S04：敌人→无盾玩家 20/带盾 10/到期 20、一次护盾、玩家→敌人 20/30/24/20、同阵营/自己/死亡拒绝、来源正确、A/T 回归（夹具适配记录） |
| **2.7.5** | 敌人受击/死亡表现、无敌/受击硬直/可选击退、尸体寿命/碰撞表现、可选血条、掉落/经验的空钩子接入表现层但不实现奖励系统；DataAsset 可选表现字段 | 不自动实现掉落/经验系统（另立项）；不改伤害公式/旧证据 | R01–R08：受击/死亡反馈、事件一次、无敌拒绝不写来源、硬直/击退（若实现）、尸体/无残留/无悬挂 Timer；A/T/新矩阵回归 |
| **2.7.6** | 玩家+敌人真实 PIE 全集成验收：四技能+普攻 vs 敌人/木桩/无盾/带盾玩家；AI 感知/追击/近战/死亡/重置（若实现）；多轮循环/目标销毁/暂停/日志/证据归档 | 原则上不改运行源码；发现缺陷单独最小修复获批；不覆盖旧证据 | A01–A10、T01–T18、U/F/S/C/E/P/B/R 全部通过；日志 PIE 运行期错误 0；Actor 残留/性能/视觉证据；完成报告明确 passed/failed/未执行/无法验证；经批准才进入 2.8/下一阶段 |

**通用门禁（未来阶段）**：每阶段先获任务授权 → 只改本阶段清单 → 真实编译 → 自动化/真实 PIE（不能以静态/单测替代关键 PIE 验证）→ A/T 旧回归或经批准的夹具适配 → 数值来自 DataAsset → 证据与报告独立归档（不覆盖旧证据）→ 独立提交/回滚边界（由负责人授权）→ 未验证项如实列出，失败/阻塞即停在当前阶段。

---

## 交付声明

- 本次唯一新增产物：`Docs/Task-2.7.1-A-Architecture-Design.md`。
- **未修改/新建任何源码、蓝图、Config、DataAsset、历史报告或证据；未编译、未启动 UE/PIE、未执行 Git 提交/推送/reset/clean 等写操作。**
- **未开始 2.7.1-B，未开始 AI/掉落/经验系统实现。**
- 等待 ChatGPT/负责人技术审查；审查通过并明确授权后才可进入 2.7.1-B。
