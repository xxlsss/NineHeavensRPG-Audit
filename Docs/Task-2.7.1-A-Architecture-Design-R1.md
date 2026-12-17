# 任务 2.7.1-A 敌方角色基础架构设计（九霄传奇 / NineHeavensRPG）

> **2.7.1-A-R 修订说明**：本版根据技术验收意见修订 F1–F4（阵营真值表、伤害上下文与重入隔离、死亡碰撞与重置/传送失败、DataAsset 配置校验与正式/测试夹具区分），并同步检查相关章节、代码草案、组件图、风险表、文件清单和测试门禁。本修订仍为**只读架构设计文档修订**：未修改任何 `.h/.cpp`、蓝图、DataAsset、Config、地图、历史证据或其他文档；未编译、未启动 UE、未运行 PIE；未执行任何 Git 写操作；未开始 2.7.1-B。

> **任务性质：只读架构调查 + 技术设计；未编码、未修改/新建源码、未修改蓝图/配置/DataAsset、未编译、未启动 UE/PIE、未执行任何 Git 写操作。本报告为本次唯一交付的设计文档（2.7.1-A-R 仅修订本文件）。**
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
- 当前工作区并非干净 HEAD：本次调查开始前有 **7 个 tracked 源码修改**、**41 个 untracked 文件**、**0 staged / 0 deleted / 0 conflicts**；本设计报告新增后为 42 个 untracked。2.7.0-B 的统一伤害入口实现（新增 `NHRPGDamageReceiver.h`、`NHRPGDamageDispatch.h/.cpp`，修改 7 个源码文件）位于当前产品工作区；产品本地仓库的 HEAD 仍为 `43d7bf4...`，并未在本任务中修改或提交。
- 审计仓库 `xxlsss/NineHeavensRPG-Audit` 已完成 2.7.0-B 证据归档并通过 F-01 最终验收（主 Diff 经校验包含全部 10 个源码文件；审计 HEAD 见外部交付记录，本设计文档不把审计归档混同于产品源码提交）。**2.7.1-B 实施时仍必须以包含已验收 2.7.0-B 实现的工作区/批准基线为起点**；如果直接检出产品历史 HEAD `43d7bf4...`，将没有 2.7.0-B 的统一分发文件。不得把产品未提交工作区当成已提交基线，也不得在实施时意外丢失 2.7.0-B 修改。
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
| `AttributeComponent` | `UNHRPGAttributeComponent*`（VisibleAnywhere, BlueprintReadOnly） | 必须挂载；仅在 `EnemyDefinition` 通过校验后按其 MaxHealth 等完成初始化；非法配置不初始化/不启用战斗 | 唯一生命/死亡/公式/事件数据源；复用现有组件，不新建属性系统 |
| `CombatComponent` | `UNHRPGCombatComponent*`（VisibleAnywhere, BlueprintReadOnly） | 挂载；仅在合法 `EnemyDefinition` 应用时写入 `AttackDamage/AttackCooldown/AttackRange/AttackSweepRadius/...`；不自动攻击 | 复用已 Owner 无关且已接统一分发器的近战组件；2.7.4 AI 只需在 Attack 状态调用 `TryBasicAttack()`；不在本阶段实现 AI |
| `FactionComponent` | `UNHRPGFactionComponent*`（VisibleAnywhere, BlueprintReadOnly） | 构造中设为 `ENHRPGCombatTeam::Enemy` | 统一阵营归属、可查询、可由蓝图配置/扩展；见第四节 |
| `EnemyDefinition` | `UNHRPGEnemyDataAsset*`（EditAnywhere, BlueprintReadOnly, Category="Enemy\|Config"） | **正式敌人必须提供合法资产**。缺失或校验失败时记录 `Error` 并 fail-closed（不初始化战斗、不进入 Idle/InCombat、不可承伤、不能开始战斗），**绝不悄悄使用属性/战斗组件默认值** | 数值进资产外部配置，避免硬编码；校验与夹具规则见 2.4；不修改已有 DataAsset |
| `bIsTestFixture` / `bEnemyConfigValid` | `bool`（前者 EditAnywhere/BlueprintReadOnly，默认 false；后者 VisibleInstanceOnly/BlueprintReadOnly/Transient，默认 false） | 仅测试夹具显式设 `bIsTestFixture=true`；无论正式或夹具都必须通过合法性校验，成功后 `bEnemyConfigValid=true`；夹具成功时输出显式日志 | 区分正式敌人与测试夹具，禁止通过夹具标志绕过校验或使用隐式默认值 |
| 根胶囊/CharacterMovement/骨骼网格 | 来自 `ACharacter` | 胶囊 `ECC_Pawn` 可被玩家 Sweep 命中；网格仅视觉无碰撞；未来 AI 移动用 CharacterMovement | 保证既有玩家四条攻击和木桩/敌人统一命中通道；死亡前碰撞快照/恢复见 6.2/6.3，具体碰撞 Profile 需在 2.7.1-B PIE 验证 |
| `InitialSpawnLocation`/`InitialSpawnRotation` | `FVector`/`FRotator`（VisibleInstanceOnly, BlueprintReadOnly） | `BeginPlay` 记录初始出生位置/朝向；供 `ResetEnemy()` 与未来 AI Leash/Return 使用 | 任务要求“出生位置记录”；不依赖硬编码关卡坐标；传送失败处理见 6.3 |
| `CombatState` | `ENHRPGEnemyCombatState`（Uninitialized / Idle / InCombat / Dead） | 初始 `Uninitialized`；合法配置应用成功后进入 `Idle`；死亡进入 `Dead`；非法配置保持 `Uninitialized`；见第六节 | 提供最小“战斗结束”状态，不引入 AI 行为状态机；AI 细分状态留给 AIController |
| `bInvulnerable`（建议预留） | `bool`（默认 false，protected，可 BlueprintReadOnly 或预留控制接口） | `ReceiveCombatDamage` 入口直接拒绝并返回默认结果（不建立伤害上下文） | 后续无敌/受击阶段可复用；2.7.1-B 默认 false 不改变测试数值；若评审希望更小范围可在实现阶段暂缓该字段，但接口草图保留门控位置 |
| `OnEnemyDamaged` / `OnEnemyDefeated`（建议） | BlueprintAssignable 动态委托，载荷为值传递的 `FNHRPGEnemyDamageContextPayload` / `FNHRPGEnemyDefeatContext` | 由 `AttributeComponent->OnDamaged/OnDied` 转发；事件载荷使用**本次正在执行的伤害上下文**（嵌套时经作用域隔离），不支持上下文时按直接属性调用回退并如实标记；见 2.5、5.3、6.1 | 为蓝图表现、未来掉落/经验/仇恨监听提供一次性正确上下文；不重复广播死亡事件；内部成员使用弱引用，事件载荷为事件发生时的快照 |
| 技能组件 | **不挂载** `UNHRPGSkillComponent` | 基础近战敌人不需要玩家剑修技能/护盾 | 避免默认 `DA_NHRPG_JianXiuSkillSet` 自动加载污染敌人；未来技能型敌人单独评审并显式注入自有 SkillSet |

### 2.3 关键接口草案（【设计建议】，不是当前源码）

```cpp
// Characters/NHRPGEnemyCharacter.h（草案，未编译/未实现）
UENUM(BlueprintType)
enum class ENHRPGEnemyCombatState : uint8
{
    Uninitialized UMETA(DisplayName = "未初始化/配置无效"),
    Idle        UMETA(DisplayName = "待机/脱战"),
    InCombat    UMETA(DisplayName = "战斗中"),
    Dead        UMETA(DisplayName = "死亡/战斗结束")
};

/** 单次受击事件载荷：值传递快照；Instigator/Causer 为事件发生时的本请求来源。 */
USTRUCT(BlueprintType)
struct FNHRPGEnemyDamageContextPayload
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    TObjectPtr<AActor> Instigator = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    TObjectPtr<AActor> Causer = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    float AppliedDamage = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    float RemainingHealth = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    bool bKilled = false;

    /** true 仅表示事件来自绕过 ReceiveCombatDamage 的直接属性调用，按 LastDamageCauser 回退。 */
    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    bool bFromAttributeDirectCall = false;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNHRPGEnemyDamagedSignature, FNHRPGEnemyDamageContextPayload, Context);

/** 击败事件载荷：一次性快照；未来掉落/经验/仇恨应使用本上下文而非事后读取可变成员。 */
USTRUCT(BlueprintType)
struct FNHRPGEnemyDefeatContext
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    TObjectPtr<AActor> EnemyActor = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    TObjectPtr<AActor> Instigator = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    TObjectPtr<AActor> Causer = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    FName EnemyId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    FVector DeathLocation = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category="Enemy|Context")
    bool bFromAttributeDirectCall = false;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNHRPGEnemyDefeatedSignature, FNHRPGEnemyDefeatContext, Context);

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

    /** 仅测试夹具显式设为 true；正式敌人保持 false；不绕过配置校验。 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy|Config|Test")
    bool bIsTestFixture = false;

    /** 仅在 ApplyEnemyDefinition 完整校验并成功应用后为 true。 */
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Enemy|Config")
    bool bEnemyConfigValid = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Enemy|State")
    ENHRPGEnemyCombatState CombatState = ENHRPGEnemyCombatState::Uninitialized;

    UFUNCTION(BlueprintPure, Category="Enemy|State")
    bool IsDead() const;

    UFUNCTION(BlueprintPure, Category="Enemy|State")
    bool IsInCombat() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Config")
    bool IsEnemyConfigValid() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Spawn")
    FVector GetInitialSpawnLocation() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Spawn")
    FRotator GetInitialSpawnRotation() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Config")
    UNHRPGEnemyDataAsset* GetEnemyDefinition() const;

    /** 最近一次实际成功造成伤害的上下文（弱引用诊断用；不作为当前事件或奖励归属的权威来源）。 */
    UFUNCTION(BlueprintPure, Category="Enemy|Context")
    AActor* GetLastValidDamageInstigator() const;

    UFUNCTION(BlueprintPure, Category="Enemy|Context")
    AActor* GetLastValidDamageCauser() const;

    UFUNCTION(BlueprintCallable, Category="Enemy|State")
    bool BeginCombat();

    UFUNCTION(BlueprintCallable, Category="Enemy|State")
    void EndCombat();

    /** true 表示完整重置成功；配置无效、伤害上下文活跃、死亡却缺碰撞快照或出生点传送失败时返回 false 且不部分重置。 */
    UFUNCTION(BlueprintCallable, Category="Enemy|Lifecycle")
    bool ResetEnemy();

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
    struct FScopedEnemyDamageContext; // RAII 上下文作用域，定义见 .cpp 草案（2.5）

    /** 校验并原子应用 EnemyDefinition；失败时保持 Uninitialized/非承伤；返回是否成功。 */
    bool ApplyEnemyDefinition();

    void SavePreDeathCollisionSnapshot();
    void ApplyDeathCollisionAndMovement();
    bool RestorePreDeathCollisionSnapshot();

    FVector InitialSpawnLocation = FVector::ZeroVector;
    FRotator InitialSpawnRotation = FRotator::ZeroRotator;
    bool bDeathHandled = false;
    bool bInvulnerable = false; // 预留；默认 false

    // ---------- 伤害上下文（弱引用；不延长 Actor 生命周期，不复制生命/死亡计数） ----------
    TWeakObjectPtr<AActor> PendingDamageInstigator; // 当前正在执行的接收请求（作用域内可见）
    TWeakObjectPtr<AActor> PendingDamageCauser;     // 当前正在执行的接收请求（作用域内可见）
    TWeakObjectPtr<AActor> LastValidDamageInstigator; // 最近一次 bApplied && AppliedDamage>0 的请求
    TWeakObjectPtr<AActor> LastValidDamageCauser;     // 仅诊断/最近有效上下文；失败请求不更新
    int32 ActiveDamageContextDepth = 0; // 当前活跃接收调用层数；>0 表示处于某次 ReceiveCombatDamage 作用域

    // ---------- 死亡前胶囊碰撞快照（见 6.2/6.3） ----------
    FCollisionResponseContainer SavedCapsuleResponses;
    ECollisionEnabled::Type SavedCapsuleCollisionEnabled = ECollisionEnabled::QueryAndPhysics;
    ECollisionChannel SavedCapsuleObjectType = ECC_Pawn;
    bool bSavedCapsuleGenerateOverlapEvents = false;
    bool bHasSavedCapsuleCollisionSnapshot = false;
};
```

> 说明：上述草案只表达推荐契约；事件委托参数按值传递 `FNHRPGEnemyDamageContextPayload` / `FNHRPGEnemyDefeatContext`，内部存储使用 `TWeakObjectPtr<AActor>`。**所有新增类、成员、函数均未在本任务创建；2.7.1-B 前需经技术评审冻结命名与签名。**

### 2.4 敌人数据资产 `UNHRPGEnemyDataAsset`【设计建议】

建议新增类 `Data/NHRPGEnemyDataAsset.h/.cpp`（继承 `UPrimaryDataAsset` 或 `UDataAsset`；推荐 `UPrimaryDataAsset`，便于未来按 AssetManager 类型加载；`.cpp` 放 `IsDefinitionValid` 校验实现；实际 `.uasset` 创建属未来编辑器资产任务，本任务禁止创建/修改资产）。

**字段、合法范围与 Clamp/拒绝策略（【设计建议】）**

| 字段（建议） | 类型 / 建议默认 | 合法范围 | 越界/非法策略 | 阶段与用途 |
|---|---|---|---|---|
| `EnemyId` | `FName` / 空 | 非空且 `!= NAME_None` | **拒绝整个定义**（不能自动生成/替换 ID） | 2.7.1-B；稳定 ID，用于日志、未来掉落/经验/存档索引；不依赖对象名 |
| `DisplayName` | `FText` / 空 | 去除首尾空白后非空 | **拒绝整个定义** | 2.7.1-B；UI/调试显示名 |
| `MaxHealth` | `float` / 100 | `IsFinite` 且 `1.0f ≤ MaxHealth ≤ 1,000,000.0f` | **拒绝整个定义**（不静默 Clamp 为 1 或默认值） | 2.7.1-B；初始化 `AttributeComponent` 的 MaxHealth/Health |
| `AttackDamage` | `float` / 20 | `IsFinite` 且 `0.0f ≤ AttackDamage ≤ 100,000.0f` | **拒绝整个定义** | 2.7.1-B；写入 `CombatComponent.AttackDamage`；实际伤害仍由统一公式结算 |
| `AttackCooldown` | `float` / 0.6 | `IsFinite` 且 `0.05f ≤ AttackCooldown ≤ 10.0f`（对齐现有 CombatComponent 约束） | **拒绝整个定义** | 2.7.1-B；写入 `CombatComponent.AttackCooldown` |
| `AttackRange` | `float` / 190 | `IsFinite` 且 `10.0f ≤ AttackRange ≤ 2000.0f`（对齐现有 CombatComponent 约束） | **拒绝整个定义** | 2.7.1-B；写入 `CombatComponent.AttackRange` |
| `AttackSweepRadius` | `float` / 45 | `IsFinite` 且 `1.0f ≤ AttackSweepRadius ≤ 500.0f`（对齐现有 CombatComponent 约束） | **拒绝整个定义** | 2.7.1-B；写入 `CombatComponent.AttackSweepRadius` |
| `MoveSpeed` | `float` / 300 | `IsFinite` 且 `0.0f ≤ MoveSpeed ≤ 2000.0f` | **拒绝整个定义** | 2.7.1-B 应用/预留，2.7.3 使用；写入 `CharacterMovement->MaxWalkSpeed`；2.7.1 不启用 AI 移动 |
| `AggroRadius` | `float` / 1200 | `IsFinite` 且 `0.0f ≤ AggroRadius ≤ 100000.0f` | **拒绝整个定义** | 2.7.1-B 预留，2.7.2/3 使用；仇恨/索敌半径 |
| `LeashRadius` | `float` / 1800 | `IsFinite` 且 `0.0f ≤ LeashRadius ≤ 200000.0f`；若 `AggroRadius>0 && LeashRadius>0` 则须 `LeashRadius ≥ AggroRadius` | **拒绝整个定义**（跨字段违规同样拒绝） | 2.7.1-B 预留，2.7.3 使用；脱战/返回出生点限制；0 的精确语义在 2.7.2/2.7.3 评审明确 |
| 感知参数（`SightRadius`/`LoseSightRadius`/`PerceptionHalfAngleDegrees` 等） | float | 2.7.2 定义 | 2.7.2 使用同一 `IsDefinitionValid` 规则扩展 | 2.7.1-B 不声明或仅占位；由 2.7.2 评审后加入 |
| 掉落/经验参数 | 暂无 | 未来 2.7.x 定义 | 未来定义校验与拒收 | **本阶段不实现**；通过第六节钩子扩展，不提前加入功能性掉落/经验字段/表 |

**统一校验与拒绝策略（F4）**

- `UNHRPGEnemyDataAsset::IsDefinitionValid(FString* OutReason = nullptr) const` 是唯一校验入口；必须检查所有字段为有限数值、范围合法、必需 FText/FName 非空、跨字段 `LeashRadius ≥ AggroRadius`（当两者均 >0 时）。**本设计不使用 Clamp 掩盖非法配置**：任何字段非法/非有限/缺失都会**拒绝整个定义**并给出具体原因；不做部分字段应用、不自动替换为属性/战斗组件 CDO 默认值（如 100 血、20 攻击）。类字段上的默认值只用于编辑器新建资产时的初始填写，绝不作为运行时缺省回退。
- `ApplyEnemyDefinition()` 必须**先完整校验，再一次性应用**：校验通过前不改写 `AttributeComponent` / `CombatComponent` / `CharacterMovement` / `CombatState`；校验失败则不初始化、不进入战斗、置 `bEnemyConfigValid=false`、`CombatState=Uninitialized` 并 `UE_LOG(LogNineHeavensRPG, Error, ...)` 输出原因。
- 初始化入口：`BeginPlay()` 记录出生位置/朝向，绑定属性事件，然后调用 `ApplyEnemyDefinition()`；若成功（`bEnemyConfigValid=true`）则调用属性资源初始化、写入 CombatComponent 参数与 `CharacterMovement->MaxWalkSpeed`、确认 `FactionComponent.Team=Enemy`，最终 `CombatState=Idle`；若失败则保持失败关闭状态。`ApplyEnemyDefinition()` 不被写入路径/伤害路径重复调用，运行中不按伤害刷新配置；后续成长缩放另阶段设计。

**正式敌人与测试夹具配置规则（F4）**

| 使用场景 | 配置要求 | 缺失/非法时的行为 | 日志要求 |
|---|---|---|---|
| **正式敌人**（`bIsTestFixture=false`，默认） | 必须提供非空且通过 `IsDefinitionValid` 的 `EnemyDefinition` 资产；所有战斗/移动数值只能来自该合法资产 | **禁止回退默认值**。`bEnemyConfigValid=false`、`CombatState=Uninitialized`；`ReceiveCombatDamage` 入口直接返回默认结果；`BeginCombat()` 返回 false；不启动 AI/攻击；`ResetEnemy()` 返回 false；不初始化属性/战斗参数；作为失败关闭的非战斗占位对象保留并报错 | `Error` 日志包含敌人对象名、配置缺失或 `OutReason` 详情 |
| **测试夹具**（`bIsTestFixture=true` 显式设置，仅测试代码/夹具使用） | 必须显式提供测试专用合法配置：正式配置资产，或测试运行时创建的 `UNHRPGEnemyDataAsset`（含全部字段的显式测试值）；同样必须通过全部 `IsDefinitionValid` 校验；不得依赖 CDO 默认值 | 与正式敌人同样 fail-closed（`bEnemyConfigValid=false` / `Uninitialized` / 不可承伤 / 不可开始战斗 / `ResetEnemy=false`）；仍输出 `Error` 原因 | 校验成功时输出 `Log` 级别、可变标签 `bIsTestFixture=true` 的测试配置日志；校验失败仍 `Error` |
| 无敌人配置的旧木桩/玩家 | 不适用本节（木桩不挂 `UNHRPGEnemyDataAsset`，默认 Neutral；玩家不变） | 保持既有行为 | 不新增 |

- 2.7.1-B 的测试夹具可在生成前设置 `bIsTestFixture=true` 并赋一个运行时 `UNHRPGEnemyDataAsset`（字段全部显式赋值且在合法范围内）；测试必须断言 `IsEnemyConfigValid()==true`、`CombatState==Idle` 且日志含夹具标记。**禁止**任何代码在 `EnemyDefinition==nullptr` 或校验失败时悄悄套用属性/战斗默认值继续战斗。
- 非法正式敌人不参与 AI/战斗、也不被现有玩家四条攻击有效扣血（`ReceiveCombatDamage` 门控）；这避免用 CDO 默认数值“看起来能打”。AI 阶段（2.7.2+）同样以 `bEnemyConfigValid`/`CombatState` 为前置门控，不驱动非法配置敌人。直接调用 `CombatComponent::TryBasicAttack()` 属于不受支持的绕过路径（2.7.1-B 没有 AI/自动攻击触发）；所有游戏路径必须经敌人状态门控与统一分发器。

### 2.5 敌人受击接收实现草案（【设计建议】）

```cpp
// .cpp 草案：仅表达上下文作用域；不是当前源码
struct ANHRPGEnemyCharacter::FScopedEnemyDamageContext
{
    FScopedEnemyDamageContext(ANHRPGEnemyCharacter* InOwner, AActor* InInstigator, AActor* InCauser)
        : Owner(InOwner)
        , SavedInstigator(InOwner->PendingDamageInstigator)
        , SavedCauser(InOwner->PendingDamageCauser)
        , SavedDepth(InOwner->ActiveDamageContextDepth)
    {
        InOwner->PendingDamageInstigator = InInstigator; // 隐式转为 TWeakObjectPtr<AActor>
        InOwner->PendingDamageCauser = InCauser;
        InOwner->ActiveDamageContextDepth = SavedDepth + 1;
    }
    ~FScopedEnemyDamageContext()
    {
        if (Owner)
        {
            Owner->PendingDamageInstigator = SavedInstigator; // 恢复外层上下文
            Owner->PendingDamageCauser = SavedCauser;
            Owner->ActiveDamageContextDepth = SavedDepth;
        }
    }
    ANHRPGEnemyCharacter* Owner = nullptr;
    TWeakObjectPtr<AActor> SavedInstigator;
    TWeakObjectPtr<AActor> SavedCauser;
    int32 SavedDepth = 0;
};

FNHRPGDamageResult ANHRPGEnemyCharacter::ReceiveCombatDamage(
    const FNHRPGDamageInfo& DamageInfo,
    AActor* DamageInstigator,
    AActor* DamageCauser)
{
    // 入口拒绝：不建立上下文作用域，不修改 Pending/LastValid，不覆盖 LastDamageCauser，不广播事件
    if (!bEnemyConfigValid || !AttributeComponent || bInvulnerable || AttributeComponent->IsDead())
    {
        return FNHRPGDamageResult();
    }

    // 每次请求建立独立作用域：保存外层 Pending，设置本次 Pending，退出时恢复外层
    FScopedEnemyDamageContext Scope(this, DamageInstigator, DamageCauser);

    FNHRPGDamageInfo ModifiedInfo = DamageInfo;
    ModifyIncomingDamageBeforeApply(ModifiedInfo); // 默认 no-op；未来敌人减伤只执行一次

    const FNHRPGDamageResult Result = AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser);
    if (Result.bApplied && Result.AppliedDamage > 0.f)
    {
        // 仅实际成功造成伤害才形成有效上下文；此时 Pending 已由内层作用域恢复回本请求
        LastValidDamageInstigator = PendingDamageInstigator;
        LastValidDamageCauser = PendingDamageCauser;
    }
    // Scope 析构：恢复外层 Pending/ActiveDepth；失败请求不会提交 LastValid
    return Result;
}
```

- **上下文成员与弱引用类型（F2）**：私有成员为 `TWeakObjectPtr<AActor> PendingDamageInstigator;`、`TWeakObjectPtr<AActor> PendingDamageCauser;`、`TWeakObjectPtr<AActor> LastValidDamageInstigator;`、`TWeakObjectPtr<AActor> LastValidDamageCauser;` 以及 `int32 ActiveDamageContextDepth = 0;`。事件载荷使用 `TObjectPtr<AActor>` / 值类型快照（事件发生时由弱引用 `.Get()` 转为快照，弱引用已失效则载荷为空，不解引用悬空对象）；弱引用不延长 Actor 生命周期。`AttributeComponent->LastDamageCauser` 仍是属性组件自身的 Causer 记录（现有事实），敌人上下文不修改它。
- **更新规则**：入口拒绝（`!bEnemyConfigValid`、`!AttributeComponent`、`bInvulnerable`、`IsDead()`）时**完全不更新**任何上下文与来源；通过入口后由 `FScopedEnemyDamageContext` 保存外层 Pending 及深度、将 Pending 设为本次 `(DamageInstigator, DamageCauser)` 并递增深度。属性组件返回后，仅当 `Result.bApplied && Result.AppliedDamage > 0.f` 才把本次 Pending 复制到 `LastValidDamageInstigator/LastValidDamageCauser`；`bApplied=false`、零伤害、零基础、死亡等失败请求**不提交** `LastValid`，析构恢复外层 Pending，上一次有效上下文保持不变。即使本次成功，`LastValid` 也是在本方法返回前才写入；事件回调发生在 `ApplyCombatDamage` 内部，因此**事件回调不得读取 `LastValid` 作为本次来源**，必须使用活跃的 `Pending`。
- **事件上下文（F2）**：`HandleOwnerDamaged` / `HandleOwnerDied` 若 `ActiveDamageContextDepth > 0`，从当前活跃 `PendingDamageInstigator.Get()` / `PendingDamageCauser.Get()` 构造本次载荷（`bFromAttributeDirectCall=false`）；若 `ActiveDamageContextDepth == 0`（说明调用方绕过敌人 `ReceiveCombatDamage`，直接调用属性组件），则以 `Instigator=nullptr`、`Causer=AttributeComponent->GetLastDamageCauser()`、`bFromAttributeDirectCall=true` 构造载荷（属性组件在事件前已更新来源）。`OnEnemyDamaged` 载荷填充本次 `AppliedDamage`、`RemainingHealth`、`bKilled=(RemainingHealth<=0.f)`；`OnEnemyDefeated` 载荷填充当前活跃上下文的 `Instigator/Causer`、`EnemyActor=this`、`EnemyId`（来自 `EnemyDefinition`，非法/为空时 `NAME_None`）、`DeathLocation=GetActorLocation()` 及 `bFromAttributeDirectCall`。禁止用 `LastValid` 编造本次事件来源。**已知残余边界**：上述直调回退只能识别“无任何活跃外层作用域”的直调；若在外层 `ReceiveCombatDamage` 的作用域内（例如 `OnEnemyDamaged` 回调里）绕过敌人接收者直接调用属性组件，`ActiveDamageContextDepth` 仍 >0，事件会读到外层 Pending，无法与本次外层请求区分。该用法为不受支持的绕过路径，游戏/蓝图逻辑必须经统一分发器/接收者；不在属性组件现有事件签名上强行加令牌，以免修改核心。
- **嵌套伤害/事件重入隔离（F2）**：每次 `ReceiveCombatDamage` 内的 `FScopedEnemyDamageContext` 保存并在析构时恢复外层 Pending 对与 `ActiveDamageContextDepth`。若在 `OnDamaged/OnEnemyDamaged` 回调中触发内层伤害（例如未来反伤/连锁效果），内层作用域仅覆盖内层调用期间：内层事件/死亡读到内层 Pending；内层返回后自动恢复外层 Pending，外层后续回调（如外层 `OnDied`）仍读到外层本次请求上下文，不被内层覆盖。内层成功后写 `LastValid=内层`，随后外层返回并成功时再写 `LastValid=外层`（最近完成的有效请求）；内层失败不写 `LastValid`，外层成功仍正常覆盖。若外层失败则无提交、最终保留外层进入前的 `LastValid`/内层已提交值，绝不因失败请求写入无效上下文。
- **重置清理（F2）**：`ResetEnemy()` 成功时清空四个弱引用（`PendingDamageInstigator/Causer`、`LastValidDamageInstigator/Causer` 置空），并将 `ActiveDamageContextDepth` 置 0；`InitializeResources` 同时清空属性组件 `LastDamageCauser`。若 `ActiveDamageContextDepth > 0`（在伤害回调中重入调用 Reset），`ResetEnemy()` 拒绝执行并记录警告，避免破坏外层调用上下文；详见 6.3。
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
  （读活跃 Pending → 值载荷；     → INHRPGDamageReceiver     （仅有效 Actor/自身/队伍；不查死亡/属性；
   直调属性时回退 LastDamageCauser  （Cast 成功只调接收者一次）  2.7.1-B 建纯查询；2.7.4 接入攻击入口）
            │                           │
            │                           ├─ 玩家目标：ANHRPGCharacter::ReceiveCombatDamage
            │                           │      → ApplyCombatDamage
            │                           │      → ModifyIncomingDamage（护盾一次）
            │                           │      → AttributeComponent::ApplyCombatDamage
            │                           └─ 普通目标/木桩：AttributeComponent::ApplyCombatDamage（现有回退）
            ▼
  UNHRPGEnemyDataAsset（必须通过 IsDefinitionValid 才能应用：Health/Attack/MoveSpeed/Aggro/Leash…）

  ANHRPGEnemyCharacter 自身状态：bEnemyConfigValid（非法配置保持 Uninitialized / 不可承伤 / 不可开始战斗）；
  伤害上下文 = 4 个 TWeakObjectPtr<AActor>（Pending 两 + LastValid 两）+ ActiveDamageContextDepth
  + RAII FScopedEnemyDamageContext（嵌套保存/恢复，失败不提交 LastValid）；
  死亡碰撞快照（CollisionEnabled/ObjectType/ResponseContainer/GenerateOverlapEvents）由 HandleOwnerDied 保存、ResetEnemy 成功后精确恢复。
```

**组件关系要点**

- **单一生命源**：只有 `AttributeComponent.Health/IsDead/OnDied/DiedEventCount` 维护生命与死亡；敌人不另设 `CurrentHP`/`bDead` 作为第二数据源（`bDeathHandled` 仅是一次性副作用防重标记，`IsDead()` 始终委托属性组件）。
- **单一伤害入口**：敌人作为受击目标走 `NHRPGDamageDispatch → INHRPGDamageReceiver`；敌人未来作为攻击者走 `CombatComponent::TryBasicAttack()` → 同一分发器；统一公式只在 `AttributeComponent::ApplyCombatDamage` 执行一次。
- **阵营不是伤害核心**：`FactionComponent` 只回答“我是谁”；`NHRPGCombatTargetFilter` 只回答“能否把 X 当攻击目标”；`NHRPGDamageDispatch` 只做合法性校验与统一结算（不内置阵营判定）。三者解耦，环境/脚本/直接分发仍保持原语义。
- **阵营查询边界（F1）**：`IsHostileTarget` 只检查有效 Actor、自身与 `ENHRPGCombatTeam` 规则（Player→Enemy / Enemy→Player / Player→Neutral / Enemy→Neutral 允许；Player→Player / Enemy→Enemy / Neutral→任何 / 任意→自身拒绝），**不检查 `IsDead()`，也不检查/要求 `UNHRPGAttributeComponent`**；存活/属性检查由攻击目标选择层与 `NHRPGDamageDispatch` 另行完成。
- **配置与上下文（F2/F4）**：敌人仅在 `EnemyDefinition` 通过 `IsDefinitionValid` 后才应用数值并从 `Uninitialized` 进入 `Idle`；缺失/非法配置（正式或测试夹具）均 fail-closed，不初始化战斗也不承伤，正式敌人绝不回退组件默认值；测试夹具显式 `bIsTestFixture=true` 并仍须合法配置，成功时输出日志。事件载荷只取当前活跃 `PendingDamageInstigator/Causer`（直调属性才回退属性组件的 `LastDamageCauser` 并标记），成功实际扣血后才提交 `LastValid*`；`ResetEnemy` 成功后清空上下文并恢复碰撞快照（细节见 2.4/2.5/6.2/6.3）。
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

    // 仅检查：Source/Target 均为有效 Actor、Source != Target、SourceTeam != Neutral、
    // 且 TargetTeam != SourceTeam。本函数不检查死亡(IsDead)与属性组件(UNHRPGAttributeComponent)；
    // 死亡/无属性目标由各攻击目标选择层与 NHRPGDamageDispatch 负责拒绝。
    NINEHEAVENSRPG_API bool IsHostileTarget(const AActor* SourceActor, const AActor* TargetActor);
}
```

**归属【设计建议】**

- `ANHRPGCharacter` 构造挂载 `FactionComponent`，默认 `Player`（单一玩家阵营；见风险：影响既有蓝图 CDO，需检查）。
- `ANHRPGEnemyCharacter` 构造挂载 `FactionComponent`，默认 `Enemy`。
- `ANHRPGTrainingDummy` **不新增/修改组件**；`GetActorTeam` 对无组件 Actor 回退 `Neutral`，木桩保持中立。
- 未来召唤物/友方 NPC：可共享召唤者 Team（Player/Enemy）或未来扩展 `Ally`/关系策略；不改变筛选调用点。

### 4.2 阵营交互规则表

**统一规则（F1 修订）：** 下表仅针对有效 Actor（非空且非 PendingKill）之间的阵营关系；“任意 → 自身”一律拒绝。`Player→Enemy` 只出现在“允许”一行，不再与“自身”混写，也不再存在互相矛盾的表项。

| 攻击者（Source） | 目标（Target） | `IsHostileTarget` 设计结果 | 说明 |
|---|---|---|---|
| Player | Enemy | **允许（true）** | 玩家普攻/四技能/未来招式可伤害敌人 |
| Enemy | Player | **允许（true）** | 敌人未来近战/技能可伤害玩家；走玩家接收/护盾 |
| Player | Player | **拒绝（false）** | 同阵营默认无友伤（含其他玩家/临时夹具）；2.7.4 前玩家攻击暂不启用过滤以保旧 A/T |
| Enemy | Enemy | **拒绝（false）** | 敌人不攻击同阵营同类 |
| Player | Neutral（木桩/中立怪） | **允许（true）** | 保持玩家能攻击训练木桩（20/30/24/20 回归前提） |
| Enemy | Neutral（木桩/中立怪） | **允许（true，规则层）**；未来 AI 目标选择默认**不主动选择** Neutral | 规则对称且允许敌方 AOE/误伤设计空间；但 2.7.2+ AI 索敌仅选存活 Player 队伍，避免敌人无端打木桩；若未来设计禁止敌方 AOE 伤中立，可在各自攻击源策略加白名单/过滤 |
| Neutral | 任意对象（Player/Enemy/Neutral） | **拒绝（false）** | 中立单位默认不主动敌对；若未来“中立怪被激怒”改为 Enemy 或引入显式敌对策略，不在 2.7.1 实现 |
| 任意（Player/Enemy/Neutral） | 自身（Source == Target） | **拒绝（false）** | 任何阵营都不允许自伤；与分发器自身校验双保险 |

**`IsHostileTarget` 的职责边界（F1 明确）：**

- 判定表达式（仅此而已）：`IsValid(SourceActor) && IsValid(TargetActor) && SourceActor != TargetActor && GetActorTeam(SourceActor) != Neutral && GetActorTeam(SourceActor) != GetActorTeam(TargetActor)`；无 `FactionComponent` 的 Actor 在 `GetActorTeam` 回退 `Neutral`；无效输入返回 `false`。
- **`IsHostileTarget` 不检查死亡状态（不调用 `IsDead()`），也不检查/要求属性组件（不调用 `FindComponentByClass<UNHRPGAttributeComponent>()`）**。一个有效但已死亡、或无属性组件的 Actor，只要双方阵营为 Player/Enemy 等敌对组合，本函数仍返回 `true`；这类目标的拒绝由**调用方**和**统一分发器**负责：普攻 `ResolveBasicAttack`、环斩/突进候选循环在使用 `IsHostileTarget` 同时检查属性组件/存活；未来 AI 目标选择另查存活/可见；`NHRPGDamageDispatch` 对已死目标/无属性目标按既有逻辑拒绝。测试必须分别覆盖“阵营查询”和“死亡/无属性拒绝”，不得把 `IsHostileTarget(alive/dead)` 当成存活检查。
- **不在此真值表内的路径**：环境/脚本伤害及直接调用 `NHRPGDamageDispatch` 的攻击不经过 `IsHostileTarget`，分发器也**不内置阵营判断**；`Neutral→任意` 仅约束主动攻击目标选择，若环境/脚本直接分发仍按统一伤害与死亡规则结算。友军目标在 2.7.4 之前对玩家旧四条攻击尚未启用过滤（见下方落地范围），因此旧测试中的 `Player→Player` 临时夹具仍可走旧行为；2.7.4 正式启用后由目标选择层拒绝并同步记录夹具适配。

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
  ├─ !bEnemyConfigValid || !AttributeComponent || bInvulnerable || IsDead() → 默认结果
  │    （不建立上下文/不更新来源/不广播事件）
  ├─ 进入 FScopedEnemyDamageContext：保存外层 Pending/Depth → Pending=本次 (Instigator,Causer)，Depth++
  ├─ ModifiedInfo = Info；ModifyIncomingDamageBeforeApply(ModifiedInfo) 默认 no-op，最多一次
  ├─ AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser)（【现有事实】）
  │    ├─ 死亡或 BaseDamage<=0 → 返回 bApplied=false（无事件；不提交 LastValid）
  │    ├─ 公式：Base × Multiplier ×（暴击时 Crit）− Defense → ×(1−Resistance)
  │    ├─ FinalDamage<=epsilon → 返回 bApplied=false（无事件；不提交 LastValid）
  │    └─ ApplyFinalDamageInternal(FinalDamage, DamageCauser)
  │         ├─ AppliedDamage=min(Health, FinalDamage)；>0 才扣血
  │         ├─ LastDamageCauser = IsValid(Causer) ? Causer : nullptr（事件之前）
  │         ├─ OnHealthChanged → OnDamaged →（Health<=0）++DiedEventCount → OnDied
  │         │    └─ 同步回调敌人 HandleOwnerDamaged/Died：
  │         │         用当前活跃 Pending 构造本次事件载荷（嵌套伤害经作用域保存/恢复隔离）；
  │         │         仅当 Depth==0（绕过接收者的直接属性调用）才按 LastDamageCauser 回退并置 bFromAttributeDirectCall=true
  │         └─ 返回 Applied/Max/Remaining/bApplied/bKilled
  ├─ 仅当 Result.bApplied && Result.AppliedDamage>0：LastValid=本次 Pending；
  │   失败请求不提交 LastValid（上次有效上下文保持不变）
  └─ Scope 析构恢复外层 Pending/Depth；成功/失败均不残留本次 Pending
```

- 四条玩家攻击**无需改分发器/属性组件**即可命中实现接口的敌人；`ANHRPGEnemyCharacter::ReceiveCombatDamage` 执行一次后直接进属性组件，不会再次进入 `ANHRPGCharacter` 分支或重复扣血。
- **上下文时序（F2）**：`OnEnemyDamaged`/`OnEnemyDefeated` 在 `ApplyCombatDamage` 内部同步触发，此时 `LastValid` 尚未写入（返回前才提交）；处理器必须读取活跃的 `PendingDamageInstigator/PendingDamageCauser`（或直接属性调用回退值），详细规则与嵌套隔离见 2.5。嵌套内层调用结束后恢复外层 Pending，外层事件不会被内层来源覆盖。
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
- **设计建议（F2 统一上下文）**：敌人内部使用 `TWeakObjectPtr<AActor> PendingDamageInstigator/PendingDamageCauser` 保存当前正在执行的接收请求、`TWeakObjectPtr<AActor> LastValidDamageInstigator/LastValidDamageCauser` 保存最近一次 `bApplied && AppliedDamage>0` 的有效请求，并用 `ActiveDamageContextDepth` 与 RAII `FScopedEnemyDamageContext` 实现嵌套保存/恢复（2.3、2.5）。每次通过入口的请求临时覆盖 Pending；失败/零伤害请求不提交 LastValid 且恢复外层 Pending；只有成功实际造成伤害才提交 LastValid。`OnEnemyDamaged/OnEnemyDefeated` 在事件发生时从**活跃 Pending**（而非 LastValid）构造值传递载荷；若 `ActiveDamageContextDepth==0`（绕过 `ReceiveCombatDamage` 直接调用属性组件/旧入口），则回退 `Causer=AttributeComponent->GetLastDamageCauser()`、`Instigator=nullptr`，并置 `bFromAttributeDirectCall=true`，不编造来源。嵌套伤害由内层作用域覆盖并在返回时恢复外层，外层 Pending 不被内层覆盖（2.5）。`ResetEnemy` 成功时清空四个弱引用与深度 0（见 6.3）。未来击杀归属/经验奖励/仇恨必须使用事件载荷中的 **Instigator**（掉落/击败载荷为 `FNHRPGEnemyDefeatContext` 快照；`LastValid*` 仅作诊断/最近有效上下文，不作为奖励权威）；弹道/武器作为 Causer 时不得误把弹道当击杀者。**不修改现有属性组件事件签名，不在本阶段新增映射表**。

---

## 六、死亡机制与重置/扩展钩子【设计建议，基于现有事实】

### 6.1 死亡流程

```text
致命伤害进入（经分发器→敌人 ReceiveCombatDamage→属性组件 ApplyCombatDamage）
  │
  ├─ ReceiveCombatDamage：入口门控通过后建立 FScopedEnemyDamageContext
  │    PendingDamageInstigator/Causer = 本次请求；ActiveDamageContextDepth++（保存外层，退出恢复）
  ▼
UNHRPGAttributeComponent::ApplyFinalDamageInternal（【事实】）
  ├─ FinalDamage<=0 || IsDead() → 返回 0（不更新来源/不触发事件）
  ├─ 扣血，AppliedDamage>0
  ├─ LastDamageCauser = IsValid(InDamageCauser) ? InDamageCauser : nullptr（事件之前）
  ├─ OnHealthChanged.Broadcast
  ├─ OnDamaged.Broadcast(AppliedDamage, Health)
  │    └─ 敌人 HandleOwnerDamaged：若 ActiveDamageContextDepth>0，用当前活跃 Pending 构造
  │         FNHRPGEnemyDamageContextPayload（Instigator/Causer/Applied/Remaining/bKilled）；
  │         若 Depth==0（绕过接收者的直接属性调用），回退 Instigator=nullptr、
  │         Causer=AttributeComponent->GetLastDamageCauser()、bFromAttributeDirectCall=true；
  │         广播 OnEnemyDamaged（不读取尚未提交的 LastValid；嵌套时作用域已恢复外层 Pending）
  └─ 若 Health<=0：++DiedEventCount；OnDied.Broadcast(this)
          │ 同步回调（调用栈内，不可在此直接 Destroy Actor）
          ▼
ANHRPGEnemyCharacter::HandleOwnerDied(DeadComponent)（【设计建议】）
  ├─ DeadComponent != AttributeComponent → 忽略
  ├─ bDeathHandled == true → 直接返回（幂等；重复/重入保护）
  ├─ bDeathHandled = true
  ├─ 构造 FNHRPGEnemyDefeatContext 快照：
  │    EnemyActor=this；若 ActiveDamageContextDepth>0 取当前活跃 Pending 的 Instigator/Causer；
  │    若 Depth==0（直接属性调用）则 Instigator=nullptr、Causer=AttributeComponent->GetLastDamageCauser()、
  │    bFromAttributeDirectCall=true；EnemyId=EnemyDefinition ? EnemyDefinition->EnemyId : NAME_None；
  │    DeathLocation=GetActorLocation()（不读取 LastValid 作为本次事件来源）
  ├─ SavePreDeathCollisionSnapshot()：在任何碰撞/移动修改前，若未有快照则保存胶囊
  │    CollisionEnabled/ObjectType/ResponseContainer/GenerateOverlapEvents（bHasSaved...=true）
  ├─ 若之前 InCombat：CombatState=Dead，广播战斗结束/状态变化一次（reason=Death）
  │  否则直接 CombatState=Dead
  ├─ 停止移动与未来 AI/攻击：StopMovementImmediately + DisableMovement；
  │  清理由敌人自身持有的计时器（若未来有）；禁用后续 Tick/攻击入口
  ├─ 表现（2.7.1-B 最小可留空/占位，2.7.5 完善）：不在此函数 Destroy、不重复广播 OnDied
  ├─ 尸体保留：默认 LifeSpan=0；保留 Actor/网格表现；
  │  按 6.2 修改碰撞：SetCollisionEnabled(QueryOnly)、响应 ECC_Pawn=ECR_Ignore、SetGenerateOverlapEvents(false)
  ├─ OnEnemyDefeated.Broadcast(DefeatContext)（一次性；值传递快照）
  ├─ HandleDefeatRewardHooks(DefeatContext)（默认空实现；未来掉落/经验接入）
  └─ 返回 ApplyCombatDamage 后：仅当 Result.bApplied && Result.AppliedDamage>0 时 ReceiveCombatDamage
       才把本次 Pending 提交到 LastValid；Scope 析构恢复外层 Pending/Depth
```

### 6.2 死亡/重复伤害/结束/尸体规则

| 设计项 | 建议方案 |
|---|---|
| 死亡状态 | 唯一事实源：`AttributeComponent->IsDead()`（`Health<=0`）；`ANHRPGEnemyCharacter::IsDead()` 只委托；`CombatState` 额外表示 `Uninitialized / Idle / InCombat / Dead`（`Dead` 用于战斗结束/停止控制；非法配置保持 `Uninitialized`，不进入 Idle/InCombat），不另存生命值或第二个死亡布尔计数 |
| 重复伤害拦截 | 三层现有+设计门控：①分发器在目标属性组件 `IsDead()` 时直接返回默认结果（现有事实 cpp:38–42）；②敌人 `ReceiveCombatDamage` 入口 `!bEnemyConfigValid || !AttributeComponent || bInvulnerable || IsDead()` 返回默认（不建立上下文、不更新 Pending/LastValid/来源、不进公式/事件）；③属性组件 `ApplyCombatDamage`/最终核心拒绝死亡（现有事实）；死亡后 `DiedEventCount` 不增加、`OnDamaged/OnDied` 不再广播。`bDeathHandled` 亦防 `HandleOwnerDied` 重入重复执行副作用 |
| 死亡事件 | 正常致死路径由 `AttributeComponent::OnDied` 在属性组件最终扣血核心中广播（该核心在 `OnDamaged` 之后检查 `Health<=0` 时 `++DiedEventCount` 并广播；单次正常伤害只广播一次；【事实】其现有实现没有针对“在 `OnDamaged` 同步回调内嵌套致死”的重入保护）；敌人在 `BeginPlay` 用 `AddUniqueDynamic` 绑定；`bDeathHandled` 保证 `HandleOwnerDied` 的碰撞快照/状态转换/奖励钩子/`OnEnemyDefeated` 只执行一次；敌人**不**递增/修改 `DiedEventCount`、不手动广播 `OnDied`；`OnEnemyDamaged` 由 `OnDamaged` 在 `AppliedDamage>0` 时生成；`OnEnemyDefeated` 由 `HandleOwnerDied` 生成一次并携带本次活跃 Pending（或直调回退）的 `FNHRPGEnemyDefeatContext` 快照。**嵌套致死边界**：若在 `OnDamaged` 回调内再次造成致命伤害并触发内层死亡，内层先完成死亡处理，最外层属性核心返回其 `OnDamaged` 后仍可能因现有代码再次检查 `Health<=0` 而第二次广播 `OnDied`/递增 `DiedEventCount`；这是现有属性组件的同步重入边界（2.7.1-B 不改公式/核心/事件顺序），敌人的 `bDeathHandled` 仍使 `OnEnemyDefeated` 与自身死亡副作用只一次、RAII 上下文仍隔离外层/内层；测试须明确不能把“嵌套致死下 `OnDied`/`DiedEventCount` 仍严格一次”写成既有核心保证，也不以此为由扩大 2.7.1-B 修改范围 |
| 战斗结束状态 | 敌人自身 `CombatState: Uninitialized / Idle / InCombat / Dead`；仅合法配置应用成功后进入 `Idle`；`BeginCombat()`（仅 `bEnemyConfigValid && !IsDead() && Idle→InCombat`）、`EndCombat()`（仅 InCombat→Idle，脱战/丢失目标/Leash 回程用）、死亡时由 `HandleOwnerDied` 置 `Dead` 并广播一次“战斗结束（原因=死亡）”；**当前无全局遭遇/战斗管理器**（GameMode 为模板桩），本阶段不新建全局系统；未来遭遇/战斗导演可监听敌人状态与 `OnEnemyDefeated`。AI 细分状态（Chase/Attack/Return）留给 `ANHRPGEnemyAIController`（2.7.2/2.7.3），不塞进基础类 |
| 尸体保留 | 默认不销毁：`bDeathHandled` 后保持 Actor 存活、网格/表现保留（死亡姿态/材质由 2.7.5 做）；`LifeSpan` 默认 0（永久保留直到遭遇/关卡清理）；`CorpseLifetime` 可未来配置，0=不自动销毁；不在 `OnDied` 调用栈内 `Destroy()`；若未来使用 Timer 延迟处理，必须由敌人在 `EndPlay`/重置时清理 Timer；2.7.1-B 不实现正式死亡动画/掉落物/尸体物理 |
| 尸体碰撞（F3：精确保存→修改→恢复） | **死亡前保存**：`HandleOwnerDied` 在第一次修改碰撞/移动之前调用 `SavePreDeathCollisionSnapshot()`，若 `bHasSavedCapsuleCollisionSnapshot==false`，保存根胶囊的 `CollisionEnabled`、`CollisionObjectType`、`CollisionResponseContainer`（`GetCollisionResponseToChannels()`）与 `GenerateOverlapEvents`，然后置 `bHasSavedCapsuleCollisionSnapshot=true`；已有快照不覆盖。**死亡时修改**：默认 `SetCollisionEnabled(ECollisionEnabled::QueryOnly)`、`SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore)`、`SetGenerateOverlapEvents(false)`；保留其他查询通道以便未来交互/可见性，不修改网格/不修改玩家/木桩碰撞；2.7.1-B 用真实 PIE 确认玩家（移动/攻击）可穿过尸体且无阻挡异常。**重置恢复**：`ResetEnemy()` 仅在成功传送后调用 `RestorePreDeathCollisionSnapshot()`：`SetCollisionObjectType(SavedCapsuleObjectType)`、`SetCollisionEnabled(SavedCapsuleCollisionEnabled)`、`SetCollisionResponseToChannels(SavedCapsuleResponses)`、`SetGenerateOverlapEvents(bSavedCapsuleGenerateOverlapEvents)`，成功后清 `bHasSavedCapsuleCollisionSnapshot=false`；不按“默认值/猜测”恢复。若死亡状态却缺少快照，`ResetEnemy()` 返回 false 并报错（不半恢复）。未来 `bDisableCollisionOnDeath` 等可配置开关另阶段评审，2.7.1-B 先固定为上述显式默认并在 PIE 验证 |
| 重置机制 | 见 6.3；提供 `bool ResetEnemy()`，成功才完整重置并清理上下文/恢复碰撞/传送；失败不部分生效并返回 false；不自动周期重生（无 AI/遭遇系统）。**保留 `DiedEventCount` 历史计数，不重复广播 `OnDied`** |
| 未来掉落接口 | 预留 `OnEnemyDefeated` + `HandleDefeatRewardHooks(const FNHRPGEnemyDefeatContext&)`（默认空实现/BlueprintNativeEvent 可选）；载荷为事件发生的值快照，避免事后读取可变 Pending/LastValid；2.7.1-B **不创建**掉落物品 Actor/DataAsset/背包/拾取系统；未来掉落系统只订阅/覆写钩子，不修改伤害核心 |
| 未来经验奖励接口 | 同一 `FNHRPGEnemyDefeatContext` 快照提供 `Instigator`/`Causer`/`EnemyId`；未来经验系统用 `Instigator` 查找玩家属性/任务系统并调用`AddExperience`（现有属性组件有 `AddExperience`，但 2.7.1-B **不调用**）；`EnemyDefinition` 暂不定义奖励数值/掉落表，待奖励系统设计后另阶段新增字段；**本阶段不实现经验奖励** |
| 环境/无攻击者死亡 | 旧 `TakeDamage`/环境直接调用属性组件时 `ActiveDamageContextDepth==0`，敌人事件载荷按直调规则回退：`Instigator=nullptr`、`Causer=AttributeComponent->GetLastDamageCauser()`（可能为 nullptr/环境 Actor），并标记 `bFromAttributeDirectCall=true`；不读取可能陈旧的 `LastValid` 编造本次来源；2.7.0-B 已保证来源在事件前更新/清空。直调属性组件绕过敌人入口门控（含非法配置门控/`bInvulnerable`）是已知残余边界（见风险 #5），游戏路径必须走统一分发器 |

### 6.3 `ResetEnemy()` 建议流程【设计建议】

```text
bool ResetEnemy()
  ├─ 前置守卫（均不修改任何状态，失败直接 return false）：
  │    ├─ !bEnemyConfigValid → 记录 Error/Warning（先完成合法配置初始化再允许重置）
  │    ├─ ActiveDamageContextDepth > 0 → 记录 Warning，拒绝在伤害事件/接收回调中重入重置
  │    └─ 若 AttributeComponent->IsDead() 且 !bHasSavedCapsuleCollisionSnapshot → 记录 Error（无死亡前快照，无法精确恢复碰撞）
  ├─ 传送尝试（发生在任何状态清理/属性复活/碰撞恢复/上下文清理之前）：
  │    ├─ 校验 InitialSpawnLocation 与 InitialSpawnRotation 的所有分量为有限值；否则记录 Error 并 return false
  │    ├─ 记录 OldTransform=GetActorTransform() 供失败回滚；
  │    │    调用 SetActorLocationAndRotation(InitialSpawnLocation, InitialSpawnRotation, false, nullptr,
  │    │    ETeleportType::TeleportPhysics) 并检查返回值；
  │    └─ 若返回 false（或目标变换非有限）：记录 Error；如变换已部分改变则尝试以 TeleportPhysics 恢复
│       OldTransform；不进行后续重置，保持原状态（死亡仍死亡/存活仍存活；属性、碰撞、DiedEventCount、
  │       上下文均不变；bHasSavedCollisionSnapshot 保留以便修正出生点后重试）；return false
  ├─ 仅当传送成功：
  │    ├─ StopMovementImmediately；恢复移动模式（SetMovementMode(MOVE_Walking) 等；2.7.1 无 AI 路径）
  │    ├─ 清理由敌人自身持有的计时器；停用未来的 AI/攻击动作（2.7.3/2.7.4+ 需对应重置接口）
  │    ├─ AttributeComponent->InitializeResources(EnemyDefinition 的合法值，Mana/Stamina 按实现约定)：
  │    │    恢复 MaxHealth/Health 等并广播 OnHealthChanged；不广播 OnDamaged/OnDied；
  │    │    不重置 DiedEventCount（历史计数保留，如死亡一次后仍为 1，再次死亡才增至 2）；
  │    │    清空属性组件 LastDamageCauser；具体签名见第九节
  │    ├─ 若 bHasSavedCapsuleCollisionSnapshot：RestorePreDeathCollisionSnapshot() 精确恢复
  │    │    SavedCapsuleObjectType/SavedCapsuleCollisionEnabled/SavedCapsuleResponses/
  │    │    bSavedCapsuleGenerateOverlapEvents 并清快照标志；存活状态下直接重置时不修改碰撞
  │    ├─ 清空 PendingDamageInstigator/PendingDamageCauser/LastValidDamageInstigator/LastValidDamageCauser
  │    │    并置 ActiveDamageContextDepth=0（此时守卫保证为 0）；bDeathHandled=false；bInvulnerable=false；
  │    │    bEnemyConfigValid 保持 true；CombatState=Idle（不重新广播 OnDied/OnEnemyDefeated）
  │    ├─ 不 Destroy、不重新 Spawn Actor；更新 UI/表现（若有）并记录日志
  │    └─ return true
```

- `InitialSpawnLocation/Rotation` 在 `BeginPlay` 记录；`ResetEnemy` 不依赖关卡硬编码坐标，且不调用 `Destroy`/重新 Spawn，测试/遭遇可预测。
- **传送失败策略（F3）**：出生点无效/非有限或 `SetActorLocationAndRotation(..., false, nullptr, ETeleportType::TeleportPhysics)` 返回 false 时，重置在**任何复活/碰撞恢复/上下文清理之前**中止并返回 false，记录 Error；不会出现“血量已回满但仍在原处/碰撞/来源已清”的半重置。死亡状态保持死亡（`IsDead()` 仍 true、`CombatState=Dead`、碰撞仍为死亡配置、`DiedEventCount` 不变）；死亡前碰撞快照保留供修正出生点后重试。传送需要 `TeleportPhysics`（不扫掠穿越地形/尸体），出生点本身必须位于可行走且无阻挡区域；若未来需占用检测，另在 2.7.3/遭遇生成层设计，不改变本失败语义。
- **死亡碰撞精确恢复（F3）**：快照保存/恢复的是具体胶囊属性（启用类型、对象类型、响应容器、重叠事件开关），不是“按默认重建”；`RestorePreDeathCollisionSnapshot` 成功后清快照标志，下一次死亡重新保存当时实际碰撞。重置成功不重新广播 `OnDied`、不改变 `DiedEventCount`；若重置后再次被击杀，属性组件正常 `++DiedEventCount` 并广播一次新的 `OnDied`，`bDeathHandled` 已复位使 `OnEnemyDefeated` 对新一次死亡再发一次；历史计数为累计值（与木桩 `ResetDummy` 保留历史计数一致，但不直接写属性字段，而经 `InitializeResources`）。
- 2.7.1-B 只重置基础类/属性/移动/位置；**战斗组件冷却复位与 AI 控制器复位**在 2.7.4+/2.7.2 需分别补接口（当前 `UNHRPGCombatComponent` 的 `bHasAttacked/LastAttackTime` 为 private，无 reset 方法）；不要提前把后续 AI 逻辑塞进基础类。
- 重置唯一性：`ResetEnemy` 在单机/授权下发调用；不设计多人复制/权限；若未来联机需另设服务器权威约束。

---

## 七、未来 AI 扩展接口（本阶段不实现 AI）【设计建议】

> 以下全部是后续阶段接口预留；**2.7.1-B 不创建 AI 控制器、不添加 `AIModule/NavigationSystem/GameplayTasks`、不写 Tick/感知/移动/攻击行为**。

| 能力 | 未来阶段与所有权 | 依赖的敌人基类接口/事件 | 数据来源 | 验收注意 |
|---|---|---|---|---|
| 感知系统 | 2.7.2 `ANHRPGEnemyAIController` 持有 `UAIPerceptionComponent` + Sight 配置 | 仅驱动 `bEnemyConfigValid && CombatState != Uninitialized/Dead` 的敌人；读取 `GetActorLocation`/Faction/IsDead；控制器感知玩家 | 合法 `EnemyDefinition` 扩展 `SightRadius/LoseSightRadius/FieldOfViewAngle`（2.7.2 增加，同 `IsDefinitionValid` 扩展校验） | 需新增 `AIModule/NavigationSystem/GameplayTasks` 到 `NineHeavensRPG.build.cs` 并真实编译验证（【待验证】）；感知不改变敌人基础类生命逻辑；非法配置不驱动 |
| 目标选择 | 2.7.2 `ANHRPGEnemyAIController` | `NHRPGCombatTargetFilter::IsHostileTarget`（仅队伍/自身/有效性）+ 调用方另查存活与属性/可见性；只选 `Player` 队伍、有效存活、可见目标 | 同上 | `IsHostileTarget` 不负责死亡/属性检查，控制器必须自行做存活/可见检查；Enemy/Neutral 不被自动选为目标；目标死亡/丢失清空；控制器不选玩家以外目标 |
| 仇恨记录 | 2.7.2/2.7.3（可放 `ANHRPGEnemyAIController` 或独立 `UNHRPGThreatComponent`，2.7.2 评审定） | 敌人 `ReceiveCombatDamage` 用 RAII `FScopedEnemyDamageContext` 维护 `TWeakObjectPtr<AActor>` Pending/LastValid 四成员与嵌套深度（2.3/2.5）；`OnEnemyDamaged/OnEnemyDefeated` 的载荷快照提供本次 `Instigator/Causer`；`LastValid*` 仅诊断；直调属性时载荷回退 `GetLastDamageCauser()` 并标记 `bFromAttributeDirectCall=true` | 未来仇恨表按 `Instigator` 聚合，不用弹道 Causer 顶替攻击者；事件载荷而非事后读取 LastValid 为权威 | 现有 `LastDamageCauser` 只存 Causer（【事实】）；2.7.1-B 必须实现上下文隔离/失败不覆盖上次有效上下文（F2）；测试覆盖失败请求、嵌套重入、弹道 Causer≠Instigator、直调回退标记（部分为未来阶段扩展）；不改属性组件事件签名/顺序 |
| 追击 | 2.7.3 `ANHRPGEnemyAIController` 最小 C++ FSM（Uninitialized 不入场；Idle/Chase/Attack-Prepare/Return/Dead） | AI 仅在 `bEnemyConfigValid` 时驱动；调 `BeginCombat()`/`EndCombat()`、`GetInitialSpawnLocation()`、`GetAggroRadius()/GetLeashRadius()`、`CombatComponent` 参数；死亡事件停控制器 | 合法 `EnemyDefinition` 的 `MoveSpeed/AggroRadius/LeashRadius` | 需导航（NavMesh 可用性未验证）；无导航时另评审官方移动回退方案；不在 2.7.1-B 实现 |
| 攻击行为 | 2.7.4 `ANHRPGEnemyAIController` Attack 状态 + 现有 `CombatComponent::TryBasicAttack` | 仅合法配置且存活/非无敌敌人经 AI 状态触发；复用 `TryBasicAttack()`→统一分发器；2.7.4 在 `ResolveBasicAttack` 接入 `IsHostileTarget`（调用方仍检查属性/存活）并跳过同阵营；敌人 Receive 目标为玩家走护盾 | 合法 `EnemyDefinition.AttackDamage/AttackCooldown/AttackRange/AttackSweepRadius`；动画/音效可由 BP 覆盖 | 不改玩家技能数值；验证无盾 20/盾 10（示例）、一次挥击一次结算、同阵营/自身拒绝；非法配置/Uninitialized 敌人不得攻击 |
| 脱战返回出生点 | 2.7.3 `ANHRPGEnemyAIController`（Leash 超限/目标丢失/目标死亡） | `GetInitialSpawnLocation/Rotation()`；到达/放弃时 `EndCombat()`；不直接传送（AI 移动）；`ResetEnemy()` 返回 bool，仅用于测试/遭遇重置（失败保持原因见 6.3） | `EnemyDefinition.LeashRadius/MoveSpeed`；InitialSpawnLocation/Rotation 有限 | 返回过程受碰撞/导航/Leash 限制；击杀死亡后不返回；区分 `CombatState.Dead` 与活着脱战 `Idle`；`ResetEnemy` 传送失败不得半重置 |
| 全局战斗结束/遭遇 | 未来遭遇/战斗导演（当前无；GameMode 为模板桩） | 监听每敌人 `CombatState` 变化/`OnEnemyDefeated`；不要求 2.7.1 新建单例/GameMode 业务 | 未来遭遇配置 | 本阶段只保证单敌人可查询状态/死亡结束；不声称已存在全局系统 |

**推荐预留的最小钩子（2.7.1-B 可只实现空实现/事件，不实现 AI）：**

- 查询接口：`IsDead()`、`IsInCombat()`、`IsEnemyConfigValid()`、`GetInitialSpawnLocation()`、`GetInitialSpawnRotation()`、`GetEnemyDefinition()`、`GetLastValidDamageInstigator()`、`GetLastValidDamageCauser()`（最近有效上下文，仅诊断）、`GetAttributeComponent()`、`GetCombatComponent()`、`GetFactionComponent()`、`GetAggroRadius()/GetLeashRadius()`（若 DataAsset 预留字段）。
- 状态接口：`BeginCombat()`、`EndCombat()`、`bool ResetEnemy()`；`CombatState`（`Uninitialized/Idle/InCombat/Dead`）只读 + 状态变化事件（可选）；非法配置不进 Idle/InCombat。
- 事件/上下文：`OnEnemyDamaged`（由 `OnDamaged` 转发，载荷 `FNHRPGEnemyDamageContextPayload`：本次活跃 Pending 或直调回退 + Applied/Remaining/bKilled）、`OnEnemyDefeated`（一次，载荷 `FNHRPGEnemyDefeatContext`：活跃 Pending 或直调回退的 Instigator/Causer、EnemyId、DeathLocation、bFromAttributeDirectCall）；内部上下文字段为 `TWeakObjectPtr<AActor>` 四成员 + `ActiveDamageContextDepth`，RAII 作用域嵌套保存/恢复（2.3/2.5）；`HandleDefeatRewardHooks` 默认空实现（供 2.7.5+掉落/经验扩展）。
- 敌人基类不自带 AI Tick/寻路；未来 AI 控制器通过上述接口驱动，避免把 AI/仇恨/掉落逻辑耦合进 `ANHRPGAttributeComponent` 或 `NHRPGDamageDispatch`。
- **AIModule 引入计划**：2.7.2/2.7.3 再在 `NineHeavensRPG.build.cs` 添加 `AIModule`、`NavigationSystem`、`GameplayTasks`（按实际 include 最小化），并真实编译验证；2.7.1-B 不修改 `Build.cs`。现有 `.uproject` 的 `StateTree/GameplayStateTree` 插件虽启用但当前无源码使用，不作为必需依赖；2.7.3 用最小 C++ FSM，是否使用 StateTree 另评审。

---

## 八、潜在风险与缓解

| # | 风险 | 依据/影响 | 缓解/验收要求 |
|---:|---|---|---|
| 1 | **产品本地工作区与 HEAD 不一致**（2.7.0-B 修改未提交；归档已通过） | 2.7.0-B 技术验收及审计仓库 F-01 归档已通过并可标记完成；但产品本地仓库 HEAD 仍为 `43d7bf4...`，7 个修改/新增实现位于未提交工作区；若 2.7.1-B 直接从产品 HEAD 检出会丢失已验收的 2.7.0-B 分发/接口 | 2.7.1-B 以包含已验收 2.7.0-B 实现的工作区/经批准基线为起点，并在开工前由负责人确认/记录代码基线；本修订任务不动 Git；不把审计仓库归档混同于产品源码提交；不得 reset/clean 丢失现有修改 |
| 2 | 给 `ANHRPGCharacter` 增加 `FactionComponent` 可能影响既有 `BP_ThirdPersonCharacter` CDO/蓝图加载 | C++ 父类新增默认子对象组件；玩家蓝图派生资产可能继承组件，CDO/依赖变化；2.7.0-B B0 曾验证当前资产兼容但未验证此改动 | 2.7.1-B 仅加组件/默认 Team=Player，不改既有 UFUNCTION/伤害签名；编译后做真实编辑器蓝图加载/CDO/脏包检查（同 B0 方法）；若资产出现不兼容则回退方案（例如 `GetActorTeam` 识别 `ANHRPGCharacter` 而不加组件）并记录；不修改/重定向既有蓝图资产除非另授权 |
| 3 | 分发器不做阵营判断，直接调用仍可伤害同阵营目标；`IsHostileTarget` 不查死亡/属性 | 2.7.0-B 分发器仅校验有效性/自身/死亡；阵营过滤放在目标选择层；`IsHostileTarget` 仅查有效 Actor/自身/队伍（F1），若调用方误把它当存活/属性检查会选中死尸/无属性目标 | 所有玩家/敌人的攻击目标选择必须统一调用 `NHRPGCombatTargetFilter::IsHostileTarget`，并由调用方另行检查属性组件/存活/可见性；2.7.4 前测试明确不启用玩家攻击过滤；测试矩阵分别覆盖 `IsHostileTarget` 8 行真值表与死亡/无属性拒绝；直接分发/环境伤害保留原语义（文档明确） |
| 4 | 旧 A02–A04 玩家同阵营目标夹具冲突 | 旧测试用 `Summon ANHRPGCharacter` 作为受击/护盾目标；若玩家攻击启用过滤，Player→Player 被拒导致旧回归失败 | 2.7.1-B 不在玩家攻击启用过滤；2.7.4 启用时仅将测试夹具目标 Team 改 Enemy 并记录（不改断言/数值）；或经评审另行决定；不静默改变旧测试 |
| 5 | 旧接口/旁路绕过敌人接收门控/护盾/减伤/非法配置门控 | 公开 `UNHRPGAttributeComponent::ApplyCombatDamage` 仍可在蓝图/脚本直接调用，绕过 `ANHRPGEnemyCharacter::ReceiveCombatDamage`（`bEnemyConfigValid`/`bInvulnerable`/未来减伤/上下文作用域）；B0 已确认已检蓝图无旧接口调用，但残留 API 仍在；直调时敌人事件改为回退 `LastDamageCauser`、`Instigator=nullptr`、`bFromAttributeDirectCall=true`，不能保证本次请求的完整上下文 | 游戏 C++ 路径一律走 `NHRPGDamageDispatch`；2.7.1-B 测试验证玩家四技能/普攻走接口；非法配置敌人 `ReceiveCombatDamage` fail-closed（直调属性仍为已知残余边界，须在文档/验收注明）；不删除/改旧 UFUNCTION；未来经蓝图审计后考虑收窄访问或在属性核心统一防护（另立项） |
| 6 | 伤害上下文被失败请求覆盖、嵌套重入覆盖外层、事件来源错误 | 简单单字段 Pending 会在嵌套伤害/事件重入时被内层覆盖；失败请求若直接提交 LastValid 会污染有效上下文；`LastDamageCauser` 当前只存 Causer、Instigator 不持久化；事件回调发生在 ApplyCombatDamage 返回前，LastValid 尚未提交 | 2.7.1-B 按 2.3/2.5/6.1：四个 `TWeakObjectPtr<AActor>` 成员（Pending 两 + LastValid 两）+ `ActiveDamageContextDepth`；RAII `FScopedEnemyDamageContext` 保存/恢复外层 Pending/Depth；仅 `bApplied && AppliedDamage>0` 才提交 LastValid；失败请求不提交且恢复外层；`OnEnemyDamaged/OnEnemyDefeated` 只用活跃 Pending（直调才回退并标记）；Reset 清空四弱引用/深度；新增 E10/E11 等测试覆盖失败请求、零伤害、嵌套内层成功/失败、直调回退、Reset 清理；未来掉落/经验/仇恨使用事件载荷中的 Instigator；不改属性事件签名/顺序 |
| 7 | `OnDied` 同步回调内重入/销毁/Reset 风险 | `ApplyFinalDamageInternal` 在调用栈内广播 `OnDied`；若监听器销毁 Actor/再受伤/嵌套调用/调用 ResetEnemy，可能弱引用失效/重复事件/上下文错乱/半重置 | `HandleOwnerDied` 只做幂等副作用（`bDeathHandled`），不 Destroy、不重入伤害、不写生命/死亡计数；事件只读活跃 Pending；嵌套伤害靠 RAII 作用域隔离（2.5）；`ResetEnemy()` 在 `ActiveDamageContextDepth>0` 时拒绝执行并返回 false；尸体默认保留、延迟清理由未来阶段用安全的 Timer/Actor 生命周期管理；所有 Timer 在 EndPlay/Reset 清理 |
| 8 | 敌人 `ReceiveCombatDamage` 重复执行护盾/减伤/公式 | 若错误调用玩家 `ModifyIncomingDamage` 或在敌人接收器又调用属性公式二次；或敌人挂了默认玩家剑修技能组件 | 敌人接收器只调用 `AttributeComponent->ApplyCombatDamage` 一次；`ModifyIncomingDamageBeforeApply` 默认空且仅一次；基础敌人不挂 `UNHRPGSkillComponent`；测试断言带盾玩家目标仍 10/15/12/10（不改），敌人无盾 20/30/24/20 |
| 9 | 复用 `UNHRPGCombatComponent` 的缺口 | 当前按 Owner 位置/前向 Sweep，单选首个阻挡目标；无阵营筛选、无攻击重置；默认官方临时动画；若同阵营目标阻挡，过滤后可能需要“跳过继续 Sweep”设计 | 2.7.1-B 仅挂载/配置数值，不启用 AI 攻击；2.7.4 专项设计目标筛选（包括跳过同阵营/弹道处理）并测试；后续补 CombatComponent 冷却复位接口；动画/音效由敌人蓝图覆盖占位资源，不改玩家技能数值 |
| 10 | 碰撞/命中几何、尸体碰撞与重置/传送失败 | 敌人 `ACharacter` 胶囊默认 Profile/通道需确保玩家普攻/QiBlade/环斩/突进能命中；死亡改碰撞若不保存精确快照/恢复不当会阻挡或穿模；`ResetEnemy` 出生点无效或传送失败若先复活/清状态会造成半重置 | 2.7.1-B 在真实 PIE 验证四条玩家攻击命中新敌人（ECC_Pawn）；`HandleOwnerDied` 在任何改动前保存胶囊 CollisionEnabled/ObjectType/ResponseContainer/GenerateOverlapEvents；死亡时固定 `QueryOnly + ECC_Pawn=ECR_Ignore + GenerateOverlapEvents(false)`；`ResetEnemy()` 前置守卫（配置有效、无活跃伤害上下文、死亡需有快照、出生点有限），**先尝试 `SetActorLocationAndRotation(..., false, nullptr, TeleportPhysics)` 并检查返回值，失败则回滚变换并中止（保持死亡/存活原状态、属性/碰撞/上下文/`DiedEventCount` 不变，返回 false）**；成功后才恢复碰撞快照精确字段、`InitializeResources`（保留 `DiedEventCount`、不广播 OnDied）、清空上下文、进入 Idle；不修改木桩碰撞；测试检查失败不半重置、成功后多次死亡计数递增、无残留 |
| 11 | DataAsset 缺失/非法/数值越界与夹具隐式回退 | 若 `EnemyDefinition` 为空/字段非法（MaxHealth<=0、非有限、冷却越界、空 ID、Leash<Aggro 等）可能产生负血、除零，或硬编码/CDO 回退悄悄生效；测试夹具若共享默认值会掩盖配置问题 | 按 2.4：唯一校验入口 `IsDefinitionValid` 对全部字段合法范围逐一检查，**拒绝整个定义而非 Clamp/填默认**；正式敌人必须提供合法资产，缺失/非法 → Error + `bEnemyConfigValid=false` + `CombatState=Uninitialized` + `ReceiveCombatDamage` 默认拒绝 + `BeginCombat=false` + `ResetEnemy=false`（失败关闭，不初始化/不战斗）；测试夹具须显式 `bIsTestFixture=true` 并提供显式合法配置（可通过运行时 DataAsset），成功输出带夹具标记日志、失败同样 fail-closed + Error；不改已有 `DA_NHRPG_JianXiuSkillSet.uasset`；新增测试验证缺失/非法正式配置无默认值可打、夹具成功/失败日志与状态 |
| 12 | 修改 `UNHRPGAttributeComponent` 初始化方法影响玩家/木桩 | 属性组件是玩家、木桩共用核心；若 `InitializeResources` 误广播 OnDamaged/OnDied、重置 DiedEventCount 或改公式，会破坏旧测试/语义 | 新方法只用于设置资源上限/当前值并广播资源变化（OnHealthChanged 等），不广播 OnDamaged/OnDied、不改公式/死亡核心/事件顺序、不重置历史 `DiedEventCount`；保留所有现有 UFUNCTION 签名；`ResetEnemy` 仅在传送成功后调用，并清空属性 `LastDamageCauser`；2.7.1-B 跑 A/T/U 回归验证无变化；不自动周期重生；不得以直接改 Health 替代（仍保留木桩原实现不动） |
| 13 | UE5.9 AI/导航/StateTree 兼容性未验证 | 2.7.1-B 设计不编译/不运行；未来 2.7.2/3 才加 AIModule/NavigationSystem/GameplayTasks；当前无 NavMesh 证据、StateTree 插件仅启用未使用 | 2.7.2/2.7.3 授权后实际添加依赖并编译；先检查测试地图 NavMesh；优先最小 C++ FSM；引入失败即停在该阶段，不把未验证 API 写入 2.7.1-B |
| 14 | 全局战斗结束/掉落/经验被误解为已包含 | 当前 GameMode 模板桩无战斗管理器；2.7.1-B 设计为每敌人状态+钩子，不实现全局遭遇/掉落/经验 | 本报告/后续任务明确区分：2.7.1-B 只做 `CombatState` 与空钩子；掉落/经验/遭遇系统分别立项设计；不自动扩范围 |
| 15 | 资产/蓝图改动与归档保护 | 2.7.1-B 不应修改已有 DataAsset/Blueprint/Config；新敌人蓝图/DataAsset `.uasset` 创建需要编辑器资产授权；历史证据/报告不可改 | 2.7.1-B 代码文件仅新增/修改清单内源码；不创建/修改 `.uasset/.umap/.ini`；测试夹具尽量用原生 C++/运行时对象；若需新 BP/DataAsset，另立编辑器授权步骤并保留旧证据不覆盖 |

---

## 九、需要修改的文件清单（2.7.1-B 实施建议；本任务均未改动）

> 以下为**设计建议**的 2.7.1-B 范围，不是本任务执行结果；实际开工以批准后的任务书为准。所有路径相对项目根 `G:\NineHeavensRPG\`。

### 9.1 新增源码（建议）

| 文件 | 类型 | 建议职责 | 2.7.1-B 最小范围 |
|---|---|---|---|
| `Source/NineHeavensRPG/Characters/NHRPGEnemyCharacter.h` | 新增 | 敌人基类声明：继承 `ACharacter`+`INHRPGDamageReceiver`；Attribute/Combat/Faction/Definition；`bIsTestFixture/bEnemyConfigValid`；`ENHRPGEnemyCombatState(Uninitialized/Idle/InCombat/Dead)`；事件载荷 `FNHRPGEnemyDamageContextPayload`/`FNHRPGEnemyDefeatContext`；四弱引用上下文成员 + 嵌套深度；碰撞快照成员；状态/事件/接收/`bool ResetEnemy()`/出生点/扩展钩子 | 提供类、组件、初始化/配置校验/受击/死亡/重置/战斗状态；不含 AI 行为；`IsHostileTarget` 规则不在敌人类中重复实现 |
| `Source/NineHeavensRPG/Characters/NHRPGEnemyCharacter.cpp` | 新增 | 构造/ BeginPlay / ApplyEnemyDefinition（校验失败 fail-closed）/ ReceiveCombatDamage（RAII `FScopedEnemyDamageContext`、仅成功提交 LastValid）/ HandleOwnerDamaged/Died（活跃 Pending → 值载荷，直调回退并标记）/ BeginCombat/EndCombat / SavePreDeathCollisionSnapshot / ApplyDeathCollisionAndMovement / RestorePreDeathCollisionSnapshot / `ResetEnemy()`（失败不半重置）/ 事件转发 | 同上；默认无 AI、无攻击触发、无掉落/经验实现；不改属性/战斗/分发核心 |
| `Source/NineHeavensRPG/Combat/NHRPGFactionComponent.h/.cpp` | 新增 | `UNHRPGFactionComponent`：Team 属性、Get/Set；默认 Neutral，由所属类设为 Player/Enemy | 最小组件；可 BlueprintReadWrite/BlueprintPure |
| `Source/NineHeavensRPG/Combat/NHRPGCombatTargetFilter.h/.cpp` | 新增 | `GetActorTeam`、`IsHostileTarget` 纯查询；**只检查有效 Actor、自身、阵营规则**；不检查死亡/属性组件（调用方另查）；规则见第四节 | 2.7.1-B 只建立并单测/查询；不改现有攻击过滤 |
| `Source/NineHeavensRPG/Data/NHRPGEnemyDataAsset.h/.cpp` | 新增 | `UNHRPGEnemyDataAsset`（建议 `UPrimaryDataAsset`）字段：EnemyId/DisplayName/MaxHealth/AttackDamage/AttackCooldown/AttackRange/AttackSweepRadius/MoveSpeed/AggroRadius/LeashRadius；`.cpp` 实现唯一校验入口 `IsDefinitionValid(FString* OutReason)`（范围/有限性/空值/跨字段，拒绝而非 Clamp） | 不创建 `.uasset`；不改已有 DataAsset；所有字段供未来数值配置；正式/夹具规则见 2.4 |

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
| **2.7.1-A / A-R（本次修订）** | 只读调查 + 本架构设计报告；2.7.1-A-R 根据技术验收意见修订 F1–F4 并同步全文章节/草案/风险/清单/门禁 | 不编码、不建源码/资产、不编译、不 PIE、不改 Git、不开始 B；2.7.1-A-R 仅修订本设计文档 | 独立技术评审（ChatGPT/负责人）批准本修订设计后再授权 2.7.1-B |
| **2.7.1-B（下一步，尚未开始）** | 建议按最小增量实施：① `ENHRPGCombatTeam`+`NHRPGCombatTargetFilter`（8 行统一真值表；不查死亡/属性）；② `UNHRPGFactionComponent`；③ 玩家 `FactionComponent=Player`；④ `UNHRPGAttributeComponent::InitializeResources`（保持公式/事件顺序不变）；⑤ `NHRPGEnemyDataAsset` 类 + `IsDefinitionValid` 严格范围校验（拒绝而非 Clamp）；⑥ `ANHRPGEnemyCharacter`（继承/组件/配置 fail-closed/测试夹具显式配置日志/RAII 上下文隔离/死亡前碰撞快照/失败不半重置的 `bool ResetEnemy()`/出生点/战斗状态/钩子；无 AI/攻击/掉落/经验）；不启用玩家攻击阵营过滤 | 不实现 AI、感知、仇恨、追击、攻击行为；不实现掉落/经验；不创建/修改 `.uasset/.umap/.ini`；不改木桩/玩家旧签名/既有测试；不提交前阶段证据 | 真实 UE5.9 编译 Succeeded；蓝图加载/CDO 检查（含新增 Faction 对 `BP_ThirdPersonCharacter` 的影响）；E01–E07/F01 等既有设计测试；**新增测试至少覆盖**：`F01a` `IsHostileTarget` 统一 8 行真值表（含 8 个指定组合、无矛盾），并单测其不检查死亡/属性（死尸/无属性仍返回队伍结果，调用方/分发器拒绝）；`E08` 正式敌人缺失/非法配置 fail-closed（无 CDO 默认可打、`Uninitialized`、Error 日志）；`E09` 测试夹具显式合法配置成功（`Idle`、夹具日志）与显式非法配置失败；`E10` 伤害上下文（入口拒绝不改上下文、失败/零伤害不覆盖 LastValid、成功提交、OnEnemyDamaged/OnEnemyDefeated 用本次 Pending、嵌套内层成功/失败后外层上下文不被覆盖、直调回退标记）；`E11` 死亡碰撞快照精确保存/修改/恢复与 `ResetEnemy` 传送失败不半重置（属性/碰撞/上下文/`DiedEventCount` 不变，返回 false）；`E12` 重置后 `DiedEventCount` 保留、不重广播 OnDied、再次死亡正常递增且 OnEnemyDefeated 新一次、四弱引用/深度清零；A01–A10、T01–T18、U01–U18 回归全通过；日志扫描/PIE 运行期 0 错误；证据/完成报告归档；不改产品源码以外资产（新测试夹具除外）；经批准才进入 2.7.2 |
| **2.7.1-C（可选编辑器资产任务，需另授权）** | 创建新 `DA_NHRPG_Enemy_*` DataAsset 与少量原生/Blueprint 测试敌人（不改现有 DataAsset/BP），并做真实资产加载验证 | 不修改旧资产/不大量生成关卡敌人；不在本阶段自动做 | 资产加载/引用/烹饪/Blueprint Up To Date 检查；敌人可由测试夹具生成并按 DataAsset 初始化；是否拆到 B 内由评审决定 |
| **2.7.2** | `ANHRPGEnemyAIController` + AI Perception/Sight；目标选择只取存活 Player 队伍；`IGenericTeamAgentInterface` 映射；扩展感知 DataAsset 字段；必要时 Build.cs 加 `AIModule/NavigationSystem/GameplayTasks` 并真实编译 | 不实现移动追击/攻击伤害；不改玩家/旧技能 | P01–P08：感知/目标选择（Enemy/Neutral 不选）、丢失目标/死亡清空、无副作用；A/T 回归 |
| **2.7.3** | 最小 C++ FSM：Idle→Chase→Attack-Prepare→Return/Idle；MoveToActor/Leash/返回出生点；死亡/暂停门控；检查测试地图 NavMesh（必要时资产授权） | 不实现实际攻击伤害（或按评审仅占位动画）；不改玩家核心 | B01–B08：状态转换、移动不穿墙、Leash、暂停/死亡冻结、目标丢失返回；A/T 回归 |
| **2.7.4** | AI Attack 状态触发 `UNHRPGCombatComponent::TryBasicAttack()`；接入 `IsHostileTarget` 到普攻/四技能/敌人目标选择；必要时处理同阵营目标在 Sweep/弹道中的跳过/继续；处理旧 A02–A04 夹具目标 Team 与 CombatComponent 重置 | 不新建第二套攻击/伤害系统；不改公式/数值；不扩大技能范围 | C01–C10、F01–F08、S01–S04：敌人→无盾玩家 20/带盾 10/到期 20、一次护盾、玩家→敌人 20/30/24/20、同阵营/自己/死亡拒绝、来源正确、A/T 回归（夹具适配记录） |
| **2.7.5** | 敌人受击/死亡表现、无敌/受击硬直/可选击退、可选尸体寿命扩展与视觉表现、可选血条、掉落/经验的空钩子接入表现层但不实现奖励系统；DataAsset 可选表现字段（核心碰撞快照/恢复已在 2.7.1-B，本轮仅扩展表现/配置） | 不自动实现掉落/经验系统（另立项）；不改伤害公式/旧证据；不改变 2.7.1-B 已验收的碰撞恢复/失败不半重置语义 | R01–R08：受击/死亡反馈、事件一次、无敌拒绝不写来源、硬直/击退（若实现）、尸体/无残留/无悬挂 Timer；A/T/新矩阵回归 |
| **2.7.6** | 玩家+敌人真实 PIE 全集成验收：四技能+普攻 vs 敌人/木桩/无盾/带盾玩家；AI 感知/追击/近战/死亡/重置（若实现）；多轮循环/目标销毁/暂停/日志/证据归档 | 原则上不改运行源码；发现缺陷单独最小修复获批；不覆盖旧证据 | A01–A10、T01–T18、U/F/S/C/E/P/B/R 全部通过；日志 PIE 运行期错误 0；Actor 残留/性能/视觉证据；完成报告明确 passed/failed/未执行/无法验证；经批准才进入 2.8/下一阶段 |

**通用门禁（未来阶段）**：每阶段先获任务授权 → 只改本阶段清单 → 真实编译 → 自动化/真实 PIE（不能以静态/单测替代关键 PIE 验证）→ A/T 旧回归或经批准的夹具适配 → 数值来自 DataAsset → 证据与报告独立归档（不覆盖旧证据）→ 独立提交/回滚边界（由负责人授权）→ 未验证项如实列出，失败/阻塞即停在当前阶段。

---

## 附：2.7.1-A-R 修订记录

| 验收项 | 主要修订章节 | 修订原因与结果 |
|---|---|---|
| **F1 阵营关系真值表** | 2.2、三、4.1、4.2、七、八 | 删除原表把 `Player→Enemy` 与 `Player→自身` 混写的矛盾行；统一为 8 行：Player→Enemy / Enemy→Player / Player→Neutral / Enemy→Neutral 允许，Player→Player / Enemy→Enemy / Neutral→任意 / 任意→自身拒绝；明确 `IsHostileTarget` 只检查有效 Actor、自身与队伍规则，**不检查 `IsDead()` 与 `UNHRPGAttributeComponent`**，由攻击目标选择层与分发器另行检查。 |
| **F2 伤害上下文** | 2.2、2.3、2.5、三、5.1、5.3、6.1、6.2、6.3、七、八、九、十 | 统一声明四个 `TWeakObjectPtr<AActor>` 成员（Pending 两 + LastValid 两）与 `ActiveDamageContextDepth`；以 RAII `FScopedEnemyDamageContext` 保存/恢复外层 Pending/深度实现嵌套隔离；仅 `bApplied && AppliedDamage>0` 才提交 LastValid，失败/零伤害/入口拒绝不覆盖上次有效上下文；`OnEnemyDamaged/OnEnemyDefeated` 使用活跃本次 Pending 的值载荷（仅无活跃作用域的直接属性调用回退 `LastDamageCauser` 并标记 `bFromAttributeDirectCall`）；`ResetEnemy` 成功后清空四弱引用/深度；注明嵌套致死下现有属性核心的重入边界。 |
| **F3 死亡碰撞与重置** | 2.3、2.4、三、6.1、6.2、6.3、七、八、九、十 | 明确 `HandleOwnerDied` 在任何碰撞改动前保存胶囊 `CollisionEnabled`/`ObjectType`/`ResponseContainer`/`GenerateOverlapEvents` 快照；死亡时固定 `QueryOnly + ECC_Pawn=ECR_Ignore + GenerateOverlapEvents(false)`；`ResetEnemy()` 改为返回 `bool`，前置守卫（配置有效、无活跃伤害上下文、死亡需有快照、出生点有限），先尝试 `SetActorLocationAndRotation(..., false, nullptr, TeleportPhysics)`，失败回滚变换并中止、保持原状态/上下文/属性/碰撞/`DiedEventCount` 不变、返回 false；成功后才精确恢复快照、`InitializeResources` 并清空上下文/进入 Idle；保留 `DiedEventCount` 历史计数、不重复广播 `OnDied`、再次死亡正常递增。 |
| **F4 DataAsset 配置规则** | 2.2、2.3、2.4、三、七、八、九、十 | 给出全部字段的合法范围与**拒绝整个定义、不静默 Clamp/不填战斗默认值**策略；正式敌人缺失/非法配置必须 `Error + bEnemyConfigValid=false + CombatState=Uninitialized + ReceiveCombatDamage 拒绝 + BeginCombat=false + ResetEnemy=false`（失败关闭、不初始化/不承伤/不战斗）；测试夹具必须显式 `bIsTestFixture=true` 并提供显式合法配置（可用运行时 DataAsset），同样校验，成功输出夹具日志、失败同样 fail-closed；增加配置/上下文/碰撞/重置测试门禁项。 |
| **同步一致性** | 全文 + 一、八、九、十 | 更新风险 #1（2.7.0-B 归档已通过/产品本地工作区仍与 HEAD 不一致）、#3（`IsHostileTarget` 边界）、#5–#7、#10–#12；更新组件图、事件载荷、文件清单（`NHRPGEnemyDataAsset.h/.cpp`）、阶段门禁与交付声明；保留原架构决策：继承 `ACharacter`、实现 `INHRPGDamageReceiver`、复用 Attribute/Combat/Faction、不挂默认剑修 SkillComponent、不改 `NHRPGDamageDispatch`、2.7.1-B 不启用 AI/不加 AIModule、不启用玩家攻击 HostileOnly、不改玩家/木桩/已有伤害数值。 |

---

## 交付声明

- 本次任务（2.7.1-A-R）唯一交付/修改文件：`Docs/Task-2.7.1-A-Architecture-Design.md`（在原 2.7.1-A 文档上修订 F1–F4 并同步相关章节）。（2.7.1-A 初次调查时新增了该文件；2.7.1-A-R 不再新增其他文件。）
- **未修改/新建任何源码、蓝图、Config、DataAsset、地图、README/DevelopmentLog/项目主看板、历史报告或证据；未编译、未启动 UE/PIE；未执行 git add/commit/push/reset/clean/revert/checkout 等写操作。**
- **未开始 2.7.1-B，未开始 AI/掉落/经验系统实现。**
- 等待独立技术验收；本修订设计通过并明确批准后才可进入 2.7.1-B。
