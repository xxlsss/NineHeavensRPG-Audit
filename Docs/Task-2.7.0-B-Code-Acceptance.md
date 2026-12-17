# 任务 2.7.0-B 代码验收文档

**统一伤害分发入口实施与回归验收（代码侧最终验收索引）**

> 文档性质：面向独立验收的**代码验收文档**（只读源码核查 + 已归档编译/PIE 证据索引）。本文档不重新运行编译或 PIE，不修改任何产品源码、历史证据、README 或其他文档。
>
> 验收对象：**任务 2.7.0-B 已实现代码**（统一伤害分发入口、接收接口、属性核心收口、四条玩家攻击迁移、旧接口兼容与 F-01 证据归档）。不包含尚未开始的 2.7.1-B；不改变 2.7.1-A-R 完整设计文档待全文核验、2.7.1-B 尚未批准的当前状态。

---

## 一、身份、基线与发布位置

| 项目 | 内容 |
|---|---|
| 审计仓库 | `xxlsss/NineHeavensRPG-Audit`（分支 `main`） |
| 本文件路径 | `Docs/Task-2.7.0-B-Code-Acceptance.md` |
| 产品源码基线提交 | `43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3` |
| 审计仓库初始快照 | `a5d7dee9d640671757680713bddb224d61144f85` |
| 统一伤害 Diff 合并提交 | `ef06dfbf0e4de0e60db9aa473445b00503f1a2ce` |
| F-01 完整 Diff 重建提交 | `91774f8132928d559fdb8e2a52c26ad29d8c694f` |
| 2.7.1-A 设计文档发布提交 | `85036a53a68b285f9fa82bf8aad51a062c75311d`（本文件发布前审计 HEAD） |
| 本文件发布提交 | 新增提交，仅包含本 Markdown 文件；提交 SHA 见 Git 历史与交付回复 |
| 验收依据 | 审计仓库当前源码快照 + `Docs/Evidence/Task-2.7.0-B/` 归档证据 + `Docs/Task-2.7.0-B-Completion-Report.md` + `Docs/Task-2.7.0-B-R-ReadOnly-Audit-Report.md` + F-01 最终验收结论 |
| 文档结论 | **2.7.0-B 代码验收：PASS**（技术实现审查通过、F-01 归档缺陷已闭合；已知残余边界见第六节，须保留声明） |

> 本文档仅新增于审计仓库；不向产品源码仓库写入，不修改审计仓库既有源码、证据、README 或其他文档。

---

## 二、验收结论摘要

| 验收维度 | 结果 | 关键证据 |
|---|---|---|
| 统一入口代码实现 | **通过** | 分发器单分支互斥；四条玩家攻击全部经统一入口；`TakeDamage` 无递归；护盾只修正一次；属性核心只做最终扣血/来源/事件（B-R 审计 A-01–A-10 全部通过） |
| 真实编译（UE 5.9.0 Development Editor） | **通过** | `build.log`：最终 9 actions / 11.46s / `Result: Succeeded`；首次完整构建 10 actions / 179.27s / Succeeded（Test-Summary `compile.note`）；退出码 0 |
| 蓝图兼容性 | **通过** | 258 个资产可读、20 个 Blueprint 派生资产全部加载且 `BS_UP_TO_DATE`、`not_up_to_date=0`、PIE 前后脏包/脏图 0；CDO 关键数值保持（玩家 HP=100、MaxHP=100、AttackDamage=20、Cooldown=0.6、Range=190、SweepRadius=45 等）；分发适配库可用 |
| A01–A10 既有伤害回归（真实 PIE） | **通过** | 10/10，failed=0，not_executed=0，partial=0 |
| T01–T18 既有四技能/普攻回归（真实 PIE） | **通过** | 18/18，failed=0，not_executed=0，partial=0 |
| U01–U18 统一伤害入口专项（真实 PIE） | **通过** | 18/18，failed=0；护盾 50% 下实测扣血 10/15/12/10（非 7.5/5/6），木桩 20/30/24/20 不变 |
| 日志口径 | **通过（口径已限定）** | 真实 PIE 运行期（首个 StartPIE 至最后 StopPIE，4 个会话）Error/Fatal/Assertion/Ensure/Critical 全部 0、Warning 0、项目模块 Error/Warning 0、Python 错误 0；启动阶段 13 条引擎自检 Error 与关闭阶段 2 条 `LogHttp` Warning 单列，不笼统声称整个进程 0 错误 |
| F-01 证据完整性 | **已闭合** | `source-diff.patch` 现为 10 文件完整 Diff：22,572 字节，SHA-256 `449E56A02D137F3FCDFE50C7550144F3005EC908171506851B11E41D454E1DF4`；7 修改段与基线 diff 一致，3 新增段与真实源码逐字节一致、blob/index 匹配；基线回放 48 文件一致；F-01 最终验收 PASS |
| 遗留范围/残余边界 | **已登记，不阻断 2.7.0-B 验收** | O-01 空来源语义、O-02 直调属性入口旁路、O-03 新增薄适配层、O-04 未验证范围；嵌套致死下属性核心重入边界；敌对阵营/AI 不在本阶段（详见第六节） |

**代码验收结论：** 2.7.0-B 统一伤害分发入口实现满足本阶段代码验收要求；A/T/U 回归、编译、蓝图兼容与 F-01 证据完整性均已闭合。**无未通过的必需验收项。**

---

## 三、源码变更清单（全部 10 个源码文件）

相对基线 `43d7bf4...`：7 个 tracked 修改文件（`+115/−27`）+ 3 个新增文件（`+191/−0`），合计 **+306/−27**；`source-diff.patch` 为 22,572 字节 / 521 行 / SHA-256 `449E56A0...`。

| # | 源码文件（相对仓库根） | 属性 | 行数 | 字节 | 源码 SHA-256 | Diff 增/删 |
|---:|---|---|---:|---:|---|---|
| 1 | `Source/NineHeavensRPG/Characters/NHRPGCharacter.cpp` | 修改 | 207 | 5,307 | `66A82517D5783482A1D8E44C6E5BBCCB74A56AC11C3CC55528B11F66C54119EC` | +26/−1 |
| 2 | `Source/NineHeavensRPG/Characters/NHRPGCharacter.h` | 修改 | 153 | 6,474 | `243663189350E6DA18D5E281CC2DBEF4F7666DC639F97DE867252E2CC1EB23A4` | +12/−2 |
| 3 | `Source/NineHeavensRPG/Combat/NHRPGCombatComponent.cpp` | 修改 | 225 | 6,465 | `306AB638D44208B87AB17D05ED12A3818E948EA1B2326FC398FE41ED1F9E8824` | +8/−2 |
| 4 | `Source/NineHeavensRPG/Components/NHRPGAttributeComponent.cpp` | 修改 | 347 | 9,409 | `BED3891FED3FFB4AAC0546BFB41FC307EECA9D015C5319A17A416ABA6D6CC60D` | +36/−7 |
| 5 | `Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h` | 修改 | 235 | 10,282 | `C7AD55168E3BE2AA008254D26395E75C17F67DF556675668B616780CC7794D87` | +18/−4 |
| 6 | `Source/NineHeavensRPG/Skills/NHRPGQiBladeProjectile.cpp` | 修改 | 205 | 7,500 | `10DF922FA194078342F82255301BB3F8E4633262F611B5324CDD40BE2047A2DB` | +8/−10 |
| 7 | `Source/NineHeavensRPG/Skills/NHRPGSkillComponent.cpp` | 修改 | 384 | 10,664 | `C05E695D967AEBCEE7FCEE4BA430954004329FE9E4B8DCB735E8D6DF09C6483B` | +7/−1 |
| 8 | `Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h` | **新增** | 38 | 1,402 | `AEF0FCC22D33B0BF31F2829D570FD1DAE81F07DBA59DC5078A129E00372C26C5` | +38/−0 |
| 9 | `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h` | **新增** | 70 | 3,099 | `4DEBA5FF414BC8A4B216FA425639249100633D16B142E05C552BB8F23364CC38` | +70/−0 |
| 10 | `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp` | **新增** | 83 | 2,761 | `5B0B830CCB50B87767F68A2D6A17D840B2B81F00B25DC07C71B61C93E67E5C02` | +83/−0 |

> 注：上表 `NHRPGCharacter.cpp` 字节数为 **5,307**（实测值）；行数按 `Get-Content` 统计。所有哈希与审计仓库当前 `Source/` 快照及 F-01 校验记录一致。

### 3.1 各文件职责

- `Combat/NHRPGDamageReceiver.h`（新增）：纯 C++ `INHRPGDamageReceiver` 接口，声明 `ReceiveCombatDamage(const FNHRPGDamageInfo&, AActor* DamageInstigator, AActor* DamageCauser)`。无 UObject 继承负担，供角色与未来敌人统一实现。
- `Combat/NHRPGDamageDispatch.h/.cpp`（新增）：定义 `FNHRPGDamageDispatchRequest{TargetActor, DamageInfo, DamageInstigator, DamageCauser}`、命名空间入口 `NHRPGDamageDispatch::ApplyCombatDamageToActor(const Request&)` / `CanDispatchToActor`，并提供薄 `UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor` 蓝图/Python 适配（只转调，不叠加公式）。
- `Characters/NHRPGCharacter.h/.cpp`（修改）：声明实现 `INHRPGDamageReceiver`；`ReceiveCombatDamage` 转发到既有 `ApplyCombatDamage`（存在 `SkillComponent` 时仅调用一次 `ModifyIncomingDamage`，再调用属性组件一次）；旧 `ApplyDamage(float)` 改为经统一分发器（无可访问攻击者/来源）；原有 UFUNCTION 签名/相机/技能/移动保持不变。
- `Components/NHRPGAttributeComponent.h/.cpp`（修改）：`TakeDamage(float)` 在 Owner 实现接收接口时路由至 `ReceiveCombatDamage(Info, nullptr, nullptr).AppliedDamage`（玩家经护盾/公式一次），否则直接走最终核心（木桩回退）；新增私有 `ApplyFinalDamageInternal` 集中处理钳制、扣血、`LastDamageCauser`（事件之前更新/清空）、`OnHealthChanged→OnDamaged→（若死亡）++DiedEventCount→OnDied`；`ApplyCombatDamage` 保持原公式与结果结构并调用该核心；死亡/零基础/零最终伤害提前返回、不触发事件。
- `Combat/NHRPGCombatComponent.cpp`（修改）：玩家普攻 `ResolveBasicAttack` 命中合法目标后构造请求并调用统一分发器（`DamageInstigator=Causer=GetOwner()`），每次 `TryBasicAttack` 最多结算一次。
- `Skills/NHRPGSkillComponent.cpp`（修改）：`ApplySkillDamageToActor` 对合法/存活目标构造请求并调用统一分发器（`Instigator/Causer=GetOwner()`），供剑影环斩与御剑突进共用。
- `Skills/NHRPGQiBladeProjectile.cpp`（修改）：`ResolveHit` 对有效/存活目标构造请求经统一分发器（`Instigator=Causer=InstigatorActor`/施法者），非有效/死亡/世界阻挡分别记录 `Miss_*` 并生成原有冲击表现/销毁。

---

## 四、代码验收逐项核对

### 4.1 分发器校验顺序与单分支（`NHRPGDamageDispatch.cpp`）

`NHRPGDamageDispatch::ApplyCombatDamageToActor(Request)` 实施（L15–L57）：
1. 目标无效 / `PendingKill` → 返回默认结果；
2. `DamageInstigator` / `DamageCauser` 非 `nullptr` 但无效或 `PendingKill` → 拒绝；
3. `DamageInstigator == Target` 或 `DamageCauser == Target` → 拒绝（禁止自伤）；
4. 目标含属性组件且 `IsDead()` → 返回默认结果（死亡目标不再结算）；
5. 目标实现 `INHRPGDamageReceiver` → 仅调用一次 `ReceiveCombatDamage(...)` 并 `return` 其结果；
6. 否则若目标有属性组件 → 仅调用一次 `AttributeComponent->ApplyCombatDamage(Request.DamageInfo, Request.DamageCauser)` 并返回；
7. 否则返回默认结果。

- **无第二条伤害公式、无重复属性分支**；角色目标不会在接口分支之后再走属性兜底。
- 分发器不内置阵营/仇恨/掉落/护盾计算；`DamageInstigator`/`Causer` 为 `nullptr` 时视为匿名旧接口/环境路径（O-01，见第六节）。

### 4.2 玩家接收与护盾单次修正（`ANHRPGCharacter`）

- `ANHRPGCharacter : ATP_ThirdPersonCharacter, INHRPGDamageReceiver`；`ReceiveCombatDamage` → `ApplyCombatDamage(DamageInfo, DamageCauser)`；`ApplyCombatDamage` 复制 Info，若存在 `SkillComponent` 调用一次 `ModifyIncomingDamage(ModifiedInfo)`，随后 `AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser)` 一次。
- 因此通过任何统一入口（普攻、剑气斩、环斩、突进、分发器 API、`ApplyDamage`、玩家 Owner 的 `TakeDamage`）命中带盾玩家时，护盾只乘一次；**50% 护盾下实际伤害为 10/15/12/10**，不存在二次 5/7.5/6 的结果（U01–U05、U17）。
- 无护盾角色/木桩不改变原始数值（20/30/24/20；U06、U18）。

### 4.3 属性核心与旧接口收口（`UNHRPGAttributeComponent`）

- **最终核心单一职责**：`ApplyFinalDamageInternal(FinalDamage, InDamageCauser)` 只做 `FinalDamage<=0 || IsDead()` 守卫、Health 钳制、`AppliedDamage=min(Health, FinalDamage)`、扣血、来源记录（`LastDamageCauser = IsValid(Causer) ? Causer : nullptr`，成功伤害在事件前更新/清空）、事件广播与 `++DiedEventCount`（Health<=0 时）。不再计算公式，不再调用分发器/入口，无递归环。
- **公式入口**：`ApplyCombatDamage` 保持既有公式 `Base × max(0,Multiplier) ×（暴击时 CriticalMultiplier）− Defense → ×(1−Resistance)` 与结果结构；死亡/`BaseDamage<=0`/最终伤害≤epsilon 返回 `bApplied=false` 且不触发事件/不更新来源；`bKilled` 仅在由生到死且实际应用时置真。
- **`TakeDamage(float)` 兼容包装**：`Amount<=0 || IsDead()` 返回 0；Owner 为接收者 → 构造中性 Info 调 `Receiver->ReceiveCombatDamage(Info, nullptr, nullptr)` 返回 `AppliedDamage`（玩家经护盾/公式一次）；否则直接 `ApplyFinalDamageInternal(Amount, nullptr)`（木桩等回退）；无递归、死亡/零伤害安全；成功无来源时清空旧来源，失败不更新。
- **`ApplyDamage(float)`（玩家旧接口）**：`Amount<=0 || IsDead()` 返回 0；否则构造中性 Info 经统一分发器请求自身（`Instigator=Causer=nullptr`），返回 `AppliedDamage`；无盾 20、带盾 10、清空旧来源（U14）。
- **事件时序/来源**：成功伤害在 `OnHealthChanged`/`OnDamaged`/`OnDied` 广播前写入或清空 `LastDamageCauser`；失败/被拒/死亡/零伤请求不改来源、不广播 `OnDamaged/OnDied`；U08–U10、U15、U16 实测通过。

### 4.4 四条玩家攻击统一迁移

| 攻击来源 | 调用位置 | 请求构造（Instigator/Causer） | 结果 |
|---|---|---|---|
| 普通攻击 | `Combat/NHRPGCombatComponent.cpp::ResolveBasicAttack`（L208–L215 附近） | Owner / Owner | 经分发器；带盾目标 20→10；木桩 20 |
| 剑气斩 | `Skills/NHRPGQiBladeProjectile.cpp::ResolveHit` | 施法者 / 施法者（`InstigatorActor`） | 经分发器；带盾 30→15；木桩 30；击杀/冲击表现保持 |
| 剑影环斩 | `Skills/NHRPGSkillExecutors.cpp::FBladeRingExecutor` → `UNHRPGSkillComponent::ApplySkillDamageToActor` | `GetOwner()` / `GetOwner()` | 经分发器；带盾 24→12；木桩 24 |
| 御剑突进 | `Skills/NHRPGSkillExecutors.cpp::FQiDashExecutor` → `UNHRPGSkillComponent::ApplySkillDamageToActor` | `GetOwner()` / `GetOwner()` | 经分发器；带盾 20→10；木桩 20 |

- 当前 `Source/` 全部 C++ 源码静态枚举未发现其他绕过统一入口的玩家攻击结算路径（B-R A-07/A-10 通过）。
- 2.7.0-B **未引入** 敌方角色、阵营过滤、AI、新伤害类型/技能；`NHRPGDamageDispatch` 不判断阵营；玩家攻击尚未接入 2.7.4 计划的 `HostileOnly` 过滤。

### 4.5 旧接口/蓝图签名兼容性

- 以下旧 `BlueprintCallable` 签名保持：`ANHRPGCharacter::ApplyDamage(float)`、`ANHRPGCharacter::ApplyCombatDamage(const FNHRPGDamageInfo&, AActor*)`、`UNHRPGAttributeComponent::TakeDamage(float)`、`UNHRPGAttributeComponent::ApplyCombatDamage(const FNHRPGDamageInfo&, AActor*)`、`ANHRPGTrainingDummy::ApplyCombatDamage(...)`（包装不变）；`GetLastDamageCauser()`/`DiedEventCount`/事件签名均未删除/改型。
- 新增 `UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor` 为公开薄适配层（O-03）；不改变旧接口节点。
- 真实 UE5.9 编辑器检查：20 个派生 Blueprint 全部加载且 `BS_UP_TO_DATE`，无编译错误日志；关键 CDO 默认值保持；未执行全量 `CompileAllBlueprints`/ControlRig 97 图节点验证（O-04 范围）。

### 4.6 数值与语义验收矩阵（真实 PIE 实测）

| 目标/攻击 | 普攻 | 剑气斩 | 剑影环斩 | 御剑突进 | 证据 |
|---|---:|---:|---:|---:|---|
| 带 50% 护盾 `ANHRPGCharacter` 实际扣血 | **10** | **15** | **12** | **10** | U01–U04；`key_values` `basic_shield_20_to_10=10` 等 |
| 无护盾/规范预期基础值 | 20 | 30 | 24 | 20 | U06、U18；原既有无盾回归 |
| 训练木桩实际扣血 | **20** | **30** | **24** | **20** | U06；A/T 旧回归 |
| 旧 `ApplyDamage(float)` | 无盾 20 / 护盾 10 / 空来源清空 | — | — | — | U14 |
| 旧 `TakeDamage(float)` | 玩家 Owner 20→10（护盾一次）；木桩 Owner 20；无递归 | — | — | — | U15 |
| 多技能交替（LMB→One→Two→Three） | HP 100→80→50→26→6，`OnDamaged` 4 次 | — | — | — | U18 |

- U 专项全部 18 项（U01–U18）通过，覆盖：带盾四技能单次减伤、木桩兜底、单次应用（HP 100→80、OnDamaged 1 次）、`DamageCauser` 与 `Instigator` 分离、`OnDamaged/OnDied` 内读取本次来源、无效攻击者/目标/死亡目标安全拒绝、旧接口兼容、空来源清空、护盾过期恢复、交替攻击无重复扣血。
- A01–A10（10/10）与 T01–T18（18/18）原测试断言在最终 2.7.0-B 构建真实 PIE 重跑全部通过。

---

## 五、构建、蓝图、PIE 与日志证据索引

所有路径相对审计仓库根 `Docs/Evidence/Task-2.7.0-B/`（除非另行注明）。

| 证据 | 关键结果 | 备注/哈希 |
|---|---|---|
| `build.log`（3,120 字节，SHA-256 `533A9BFC102E82841362479F98A6CEE4881AB23742A704F0B3C875DB63D90E8D`） | 最终构建 9 actions：`Compile NHRPGDamageDispatch.cpp`、`NHRPGQiBladeProjectile.cpp`、`NHRPGCharacter.cpp`、`NHRPGSkillComponent.cpp`、`NHRPGCombatComponent.cpp`、`Module.NineHeavensRPG.cpp`，链接编辑器 lib/dll、写元数据；**`Result: Succeeded`**，exit 0，11.46s；UBA 本地执行 | 两条既有非阻塞告警：Visual Studio 编译器版本非首选、插件依赖提示；无 Error。Test-Summary `compile.note` 记录首次完整构建 10 actions / 179.27s / Succeeded |
| `blueprint-load-check.json`（24,765 字节，SHA-256 `5E59C5028AE946306F880F11A251C2DAE0C25DEC9BB9E9335DAEA07F36677853`） | 资产 258；20 个 Blueprint 派生资产全部加载、`BS_UP_TO_DATE`、`not_up_to_date=0`；PIE 前后 `dirty_after=0`、`dirty_maps_after=0`；`dispatch_library_available=true`；CDO 关键值保持（玩家 HP=100/MaxHealth=100/Mana=100/Stamina=100；AttackDamage=20/Cooldown≈0.6/Range=190/SweepRadius=45/OriginForward=25；木桩 HP=100） | PIE 前/后各检查一次；检查日志错误匹配 0 |
| `Test-Summary.json`（23,601 字节，SHA-256 `35552A8A12703010CB6BE9CEACA5426597BD173AFB07C4245C54B0D25ADE5ABD`） | `A01_A10:10/10/0`；`T01_T18:18/18/0`；`U01_U18:18/18/0`；`key_values` 数值/来源/事件/交替 HP 序列全部匹配 | 汇总再分发见 A01–A10/T01–T18/U01–U18-results.json |
| `A01-A10-results.json`（34,824 字节） | 状态 completed，`all_passed=true`，10 项通过 | 最终 PIE 世界 `MAP_NHRPG_CombatTest`；测试用 `BP_ThirdPersonCharacter`/`BP_ThirdPersonPlayerController` |
| `T01-T18-results.json`（440,183 字节） | 18/18 通过；复用既有 `phase_a/b/c/d_2625.py` 未修改脚本重跑；4 个 session | 原断言未改；T09 按既有聚合规则生成 |
| `U01-U18-results.json`（58,869 字节） | `passed=18`、`failed=0`；详见 `Test-Summary.json` 的 U_items | 真实 InputToolset 用于玩家普通攻击/技能；U11/U12 等经薄适配层直调；带盾夹具为原生 ANHRPGCharacter 召唤并自行施放护盾；测试仅用恢复/重置夹具，不直接写生命字段 |
| `log-scan.json`（10,230 字节，SHA-256 `FDF7E8CB8D8144E21D9F1AD940F79097381BB5F34A1572962FA0556E5231DFD3`）与 `log-scan.txt`、`pie-test-log.txt`（508,964 字节，SHA-256 `95920B24F5BCDE52354EA0725B45CA47AA471EEE7E0914A324145C3B2EFE2BF1`） | 最终干净编辑器进程日志 3,861 行；4 次 Start/Stop PIE（Start 2727/2897/3217/3424；Stop 2879/3199/3406/3667）；**PIE 运行期（2727–3667）Error/Warning/项目模块 Error/Warning/Python 错误/Blueprint 错误全部 0**；启动阶段（<2727）13 条 `LogAutomationTest: Error: Condition failed`（行 1898–1910，引擎启动自检）与 3 条非项目 Warning；关闭阶段（>3667）2 条 `LogHttp: Warning`（行 3852–3853，HTTP shutdown）；全进程不宣称 0 错误 | `log-scan.json` `pie_runtime.error_matches=0`、`warnings=0`；`LogNineHeavensRPG` 566 行均正常 Log；`editor-startup-log.txt` 为首次 StartPIE 前 2726 行摘录 |
| `source-diff.patch`（22,572 字节，SHA-256 `449E56A02D137F3FCDFE50C7550144F3005EC908171506851B11E41D454E1DF4`） | 10 文件完整 Diff（7 修改 + 3 新增），521 行；7 修改段与基线 `git diff` 逐段一致；3 新增段含完整源码与标准 `index` 行 | 审计提交 `91774f8`；`git apply --check --whitespace=error-all` 通过；从基线 `43d7bf4` 回放应用后 48 个源码文件与审计快照一致（缺失 0、不一致 0）；详见 `F01-diff-validation.md` |
| `F01-diff-validation.md`（12,435 字节，SHA-256 `0615032E37F2E95AADD297F2CD6EDDDB78C1642E89B771C48F18832E03B42ADD`） | F-01 最终校验报告：PASS；审计版本 22,503→22,572（补 3 条 `index` 行共 69 字节）；`Git/new-source-diff.patch` 保留未改（8,137 字节，SHA-256 `4F053EC7104711D8D80050FCFD9C377D328D14F1DCFDFD0F2704F6C9C2664F8E`） | 独立验收已确认 F-01 PASS；旧证据/报告未修改 |
| `Docs/Task-2.7.0-B-Completion-Report.md` | 完成报告：编译/蓝图/A/T/U/日志/风险/证据/停止声明 | 与 Test-Summary/log-scan 口径一致；F-01 归档缺陷在后续 `91774f8` 闭合 |
| `Docs/Task-2.7.0-B-R-ReadOnly-Audit-Report.md` | 源码与原始证据只读审计：10 项 A-01–A-10 通过；F-01 缺新增文件（已闭合）；O-01–O-04 边界登记 | B-R 审计结论“代码实现审计：通过；证据交付有条件通过（F-01）”；F-01 现已 PASS |

### 5.1 编译关键点

- 最终构建真实执行（非 `Target is up to date`）：UHT 第一轮处理后生成 7 个文件；首次完整构建 10 actions / 179.27s Succeeded；加入蓝图适配层后的最终构建 9 actions / 11.46s Succeeded，exit code 0，`Result: Succeeded`。
- `NHRPGDamageDispatch.cpp` 被编译；`NHRPGQiBladeProjectile.cpp`、`NHRPGCharacter.cpp`、`NHRPGSkillComponent.cpp`、`NHRPGCombatComponent.cpp`、`Module.NineHeavensRPG.cpp` 均重新编译并链接；无新增 Error/Warning（仅 2 条既有非阻塞告警）。

### 5.2 日志口径（必须按分段阅读）

- **启动阶段**：13 条 `LogAutomationTest: Error: Condition failed`（行 1898–1910，发生在第一个 StartPIE 之前，属引擎编辑器启动自检；非项目代码/PIE 运行期）与 3 条非项目 Warning。
- **PIE 运行期**（4 个会话，行 2727–3667）：`error_matches=0`、`warnings=0`；`LogNineHeavensRPG: Error=0`、`Warning=0`；`Fatal/Assertion/Ensure/Unhandled/Critical=0`；`LogPython: Error/Traceback/RuntimeError=0`；`LogBlueprint.*Error=0`、`Failed to compile=0`；`LogPlayLevel: Error=0`。
- **关闭阶段**：2 条 `LogHttp: Warning`（行 3852–3853，退出时未完成 HTTP 请求，非 PIE/项目代码错误）。
- 结论禁止简化成“整个编辑器进程 0 错误”；正确口径是“真实 PIE 运行期 Error/Warning/项目模块错误为 0，启动阶段 13 条引擎自检 Error 与关闭阶段 2 条 HTTP Warning 单列”。

---

## 六、已知残余边界与风险（不阻断本次代码验收，必须保留声明）

| 编号 | 边界/风险 | 现状与依据 | 对验收的影响/后续建议 |
|---|---|---|---|
| O-01 | 分发器将 `nullptr` Instigator/Causer 视为匿名旧接口/环境路径，而非“无效攻击者”拒绝 | `NHRPGDamageDispatch.cpp` 对非空但无效/PendingKill 才拒绝；`nullptr` 允许；成功应用时清空旧来源；U11/U12/U14/U15/U16 覆盖 | 符合 2.7.0-B 旧接口/环境兼容语义；若未来需要“无攻击者一律拒绝”，需另设环境伤害入口/策略，不在本阶段修改 |
| O-02 | 直接调用公开 `UNHRPGAttributeComponent::ApplyCombatDamage` 仍可绕过 Owner 护盾/角色覆写 | 该既有 BlueprintCallable 签名按要求保留；B0 已检蓝图 0 处直接调用；旧本地脚本如直调属性入口仍属残留旁路；经分发器/接口路径正常生效 | 游戏 C++ 路径一律经统一分发器；后续蓝图/脚本审计后另评估访问收窄或方案 C，不擅自删除旧签名 |
| O-03 | 新增 `UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor` 是公开薄适配层 | 仅转调命名空间入口，不含伤害公式/状态；`dispatch_library_available=true`、方法数 1 | 属预期新增 API；后续如需收窄蓝图暴露面另行评估 |
| O-04 | 蓝图/资产未验证范围 | ControlRigBlueprint 3 个资产 97 张 RigVM 图未做节点级验证；引擎/插件外部资产、未暴露图、运行时字符串路径/动态委托不在范围；未执行全量 `CompileAllBlueprints` | 当前以“20 个派生资产全部加载 BS_UP_TO_DATE、CDO 保持、PIE 无 Blueprint 错误”为兼容性依据；O-04 边界保留，不写成已确认无引用 |
| 既有核心重入边界 | 在 `OnDamaged` 同步回调内嵌套致死时，现有属性组件最终核心可能再次检查 `Health<=0` 并第二次广播 `OnDied`/递增 `DiedEventCount` | 2.7.0-B 仅按要求将来源更新提前到事件前，未改属性核心公式/事件顺序；该边界在 2.7.1-A-R 设计文档 6.2 已登记；2.7.1-B 设计亦明确不扩大修改范围 | **风险已登记不等于运行时问题已解决**；2.7.0-B 当前验收不将其当作已修复项；若未来要保证嵌套致死单次死亡事件，应另立最小修复任务并补真实 PIE 重入测试，不混入本次代码验收 |
| 范围外 | 敌方角色、阵营/目标过滤、AI/感知/寻仇、掉落/经验、技能树等未实现；2.7.1-B 尚未批准 | 2.7.0-B 分发器无阵营判断；四条玩家攻击未启用 `HostileOnly`；无敌人资产/类 | 属后续阶段范围；本文件不构成 2.7.1-B 批准，也不改变 2.7.1-A-R 完整设计文档待最终全文核验的状态 |
| 历史脚本/视觉 | 旧本地脚本 `Saved/Task22`/`Saved/Task24` 中带盾/来源语义可能随新规范变化；本阶段无视觉资产改动、未新增截图 | 旧脚本/旧蓝图未修改；旧 UFUNCTION 签名保留；历史回归 A/T/U 通过；未做性能压测/正式美术逐帧审查 | 历史脚本重跑如需适配另记录；视觉/性能压测不在 2.7.0-B 范围 |
| 文档归档 | 审计仓库 `README.md` 是早期快照导航，未随 F-01/2.7.1-A 更新；不属于 2.7.0-B 代码实现与 F-01 证据文件 | F-01 最终验收以 `source-diff.patch` / `F01-diff-validation.md` 与固定提交为准；README 修正需另立文档维护授权 | 本文件不改 README；不因 README 陈旧重复打开已 PASS 的 F-01 归档缺陷 |

---

## 七、验收清单（Checklist）

- [x] 统一伤害入口：`NHRPGDamageDispatch` 单分支、只调用一次接收者或属性组件；无第二套伤害公式。
- [x] 玩家 `ANHRPGCharacter` 实现 `INHRPGDamageReceiver`；护盾 `ModifyIncomingDamage` 仅一次；带盾实测 10/15/12/10。
- [x] 四条玩家攻击（普攻/剑气斩/剑影环斩/御剑突进）全部经统一分发器；无其他绕过 C++ 攻击路径。
- [x] 木桩与无盾目标数值保持 20/30/24/20；旧 `TakeDamage`/`ApplyDamage` 兼容行为符合规范且无递归。
- [x] 来源在 `OnHealthChanged/OnDamaged/OnDied` 前更新或清空；成功无来源清空旧来源；被拒/死亡/零伤不更新来源。
- [x] 死亡/无效/自身/重复伤害安全拒绝；`DiedEventCount`/事件不重复（正常非嵌套重入路径，U13）。
- [x] 真实 UE5.9 编译 Succeeded；20 个 Blueprint 资产加载 BS_UP_TO_DATE，0 脏包/脏图；CDO 关键数值保持。
- [x] 真实 PIE：A01–A10 10/10、T01–T18 18/18、U01–U18 18/18，全部无 failed/未执行/部分通过。
- [x] PIE 运行期 Error/Warning/项目模块错误/Python 错误/Blueprint 错误为 0（分段口径如 5.2）。
- [x] F-01 证据闭合：`source-diff.patch` 覆盖 10 文件，新增 3 文件与真实源码逐字节一致、blob/index 匹配，基线回放 48 文件一致；`Git/new-source-diff.patch` 保留。
- [x] 残余边界 O-01–O-04、既有核心嵌套致死重入边界与范围外事项已登记；不据“已登记”宣称运行时问题已修复。
- [x] 本文件为审计仓库新增单文件；产品源码/证据/README 未修改；未重跑编译/PIE；未开始 2.7.1-B。

---

## 八、独立核对方式（只读）

1. 查看完整源码差异：`Docs/Evidence/Task-2.7.0-B/source-diff.patch`（或对应审计提交 `91774f8` 的 Raw）；核对 10 个文件路径、7 修改/3 新增、SHA-256 `449E56A0...`。
2. 查看关键实现：`Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp`、`.../NHRPGDamageReceiver.h`、`Characters/NHRPGCharacter.cpp`、`Components/NHRPGAttributeComponent.cpp`、`Combat/NHRPGCombatComponent.cpp`、`Skills/NHRPGQiBladeProjectile.cpp`、`Skills/NHRPGSkillComponent.cpp`。
3. 查看测试数值与断言：`Docs/Evidence/Task-2.7.0-B/Test-Summary.json` 及 `A01-A10-results.json`、`T01-T18-results.json`、`U01-U18-results.json`、`blueprint-load-check.json`、`log-scan.json`、`build.log`。
4. 查看 F-01 校验：`Docs/Evidence/Task-2.7.0-B/F01-diff-validation.md`。
5. 本文件为代码验收索引与结论；独立验收方可要求补充/重跑，但重跑编译/PIE 需另行授权，不在本文档发布操作内。

---

## 九、发布声明

- 本文件仅新增于审计仓库 `xxlsss/NineHeavensRPG-Audit` 的 `main` 分支，路径 `Docs/Task-2.7.0-B-Code-Acceptance.md`；仅提交这一个新增 Markdown 文件。
- 未修改原有证据、`README.md`、其他文档、产品源码仓库、蓝图/Config/DataAsset/地图；未重新编译、未启动 UE、未运行 PIE。
- 2.7.0-B 代码验收结论为 **PASS**（基于已归档真实编译/蓝图/PIE 证据、源码差异与独立 B-R/F-01 验收）；2.7.1-B 仍未批准，2.7.1-A-R 完整设计文档逐字核验状态不变。
