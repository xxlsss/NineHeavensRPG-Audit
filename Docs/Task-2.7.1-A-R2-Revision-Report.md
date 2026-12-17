# 任务 2.7.1-A-R2 定向修订交付报告（仅 F3）

> 对应设计文档：`G:\NineHeavensRPG\Docs\Task-2.7.1-A-Architecture-Design.md`
>
> 本报告为 2.7.1-A-R2 修订的交付说明与核对清单，不改动已发布审计仓库中的初版或 R1 文件；2.7.1-B 尚未批准。

---

## 1. 文件身份

| 项目 | 修订前（本地 R1） | 修订后（R2） |
|---|---:|---:|
| 字节数 | 109,616 | **145,409** |
| 行数 | 818 | **952** |
| SHA-256 | `703E31AD89A36897C2990F38B940CA59CA6245D776BAFE186C4910E99A2866EB` | **`18E9FC4F383822E9489EAB922A43DE3C0840E1DAFFFBBC266FDB07E674FF8A71`** |
| 编码/换行 | UTF-8 无 BOM、LF | UTF-8 无 BOM、LF |

- 相对 R1 的变更：**1 file changed, 206 insertions(+), 72 deletions(-)，40 hunks**。
- 对比基准：审计仓库固定提交 `0d187b794972e8bb1fc87870d620be49d4151aa8` 中的 R1 文件（内容与本地修订前 SHA `703E...` 一致）。

---

## 2. 修改清单

| 修改项 | 原设计问题 | 新设计内容 | 修改理由 | 影响其他章节 |
|---|---|---|---|---|
| 头部修订说明 | 文档版本仍为 A-R/R1 | 新增 **2.7.1-A-R2 定向修订说明**，声明仅处理 F3-01/F3-02 与 Mana/Stamina，其余冻结 | 版本可追踪、范围可审计 | 全文版本口径 |
| **2.2 组件结构表、三 组件图** | 状态枚举无恢复失败态；无重置事务字段；Mana/Stamina 未约定 | `CombatState` 增加 `RecoveryFailed`；新增 `bResetInProgress`、`bRecoveryFailed` 及只读 getter；标明基础敌人 Mana/Stamina=0；补充重置事务与失败隔离说明 | 同步 R2 事务/失败状态设计 | 2.3、6.3、7、9、10 |
| **2.3 类接口草案** | 无事务/恢复失败状态成员；`ResetEnemy` 仅笼统返回 bool | `ENHRPGEnemyCombatState` 增加 `RecoveryFailed`；新增 `IsResetInProgress()`、`IsRecoveryFailed()`；私有 `FEnemyResetTransactionState`、`bResetInProgress=false`、`bRecoveryFailed=false`；`ResetEnemy` 注释限定为 Dead+有效死亡快照、事务提交后广播 | 提供可编码的接口契约 | 2.5、6.2、6.3、7、9、10 |
| **2.4 补充说明 / 2.5 接收门控 / 5.1、5.3、6.1** | 伤害入口仅在创建上下文前检查配置/死亡/无敌，未含重置保护；重置清理仅笼统写“成功时” | `ReceiveCombatDamage` 在创建 `FScopedEnemyDamageContext` **之前**增加 `bResetInProgress || bRecoveryFailed` 门控；拒绝时不改四弱引用/深度/来源/不广播；重置清理限定为成功提交时；初始化显式零 Mana/Stamina 且静默写入 | F3-01 入口保护需要覆盖伤害接收；避免编码时遗漏 | 2.5、5.1、5.3、6.1、6.2、6.3、7、8、9、10 |
| **6.2 死亡/重复伤害/结束/尸体/重置规则表** | 重复伤害门控未含重置/恢复失败；战斗结束状态未定义 RecoveryFailed；重置行为与 R2 不一致；缺 Mana/Stamina | 更新状态枚举（含 RecoveryFailed）；伤害门控加入 `bResetInProgress/bRecoveryFailed`；定义 Begin/End 门控、Dead→RecoveryFailed 受控隔离；重置改为事务摘要；尸体碰撞改为事务内原子恢复并支持回滚失败状态 | 表格与 6.3 事务流程保持一致 | 6.3、7、8、10 |
| **6.3 `ResetEnemy()` 重置事务（核心重写）** | R1 重置在资源恢复时立即 `OnHealthChanged` 广播、可重入；只写“尝试回滚 OldTransform”而未验证回滚成功；无恢复失败状态；存活状态也可重置 | 新增 6.3.1–6.3.9：入口保护矩阵、阶段 A 前置检查、阶段 B 进入事务保存旧状态、阶段 C 静默内部恢复、提交点先清 `bResetInProgress` 再统一广播一次 `OnHealthChanged`；传送/回滚均校验返回值和最终 Transform；回滚失败/内部恢复无法完整回滚→Critical + `bRecoveryFailed=true` + `CombatState=RecoveryFailed`；完整失败路径状态表与内部恢复回滚细分表 | 解决 F3-01 同步事件重入与 F3-02 回滚保证 | 6.4、7、8、9、10.1、附修订记录 |
| **6.4 基础敌人 Mana/Stamina 约定（新增）** | DataAsset 无 MaxMana/MaxStamina，但 Reset 提到“Mana/Stamina 按实现约定恢复”，易被实现为隐式默认/擅自加字段 | 明确基础敌人 **不使用 Mana/Stamina**；保留 AttributeComponent 既有字段；不新增 DataAsset 字段；初始化/重置显式传 `InMaxMana=0/InMaxStamina=0` 使四项=0；`InitializeResources(bool bBroadcastEvents...)` 静默/通知路径；新增仅 C++ 内部 `CaptureResourceSnapshot/RestoreResourceSnapshot` 供回滚；玩家流程不变 | 消除 F4/F3 之间的隐式资源歧义 | 2.2、2.4、6.3、8、9.2、10.1 |
| **7 未来 AI 接口** | AI 驱动条件仅排除 Uninitialized/Dead；查询接口缺事务/恢复失败 getter | 感知/追击/攻击明确排除 `IsResetInProgress()`、`IsRecoveryFailed()`、`RecoveryFailed`；补充 getter 与状态说明；不增加任何 AI 实现 | 避免未来 AI 驱动重置中或恢复失败对象 | 8、10 |
| **8 风险表** | 旧风险未覆盖重置中途广播/回滚未验证；`InitializeResources` 签名/Mana/Stamina 未同步 | 修订 #5/#7/#10/#12；新增 #16 重置事务重入/回滚失败未知状态；明确 Critical、`RecoveryFailed`、E13–E18 门禁 | 风险与 R2 失败路径、测试门禁对齐 | 9、10 |
| **9 文件清单** | 仅列 `InitializeResources` 旧签名；Enemy 类未列事务/恢复失败字段 | 路径仍为原 5 个新增 + 3 个修改文件，无新增文件；更新 NHRPGEnemyCharacter.h/.cpp、NHRPGAttributeComponent.h/.cpp 的 R2 函数/字段/API 职责描述；9.3 不变 | 实施清单精确到 R2 接口 | 10 |
| **10 实施计划 + 10.1 测试门禁** | 仅 E01–E12，缺 R2 专项 | 2.7.1-A 行更新为 A/A-R/R2；新增 **10.1 F3-R2 专项门禁 E13–E18**，覆盖入口拒绝/上下文不变/事件时机/回调重入/传送回滚成功失败/内部恢复失败/恢复失败状态/Mana-Stamina；保留 A/T/U 及 E01–E12 | 为后续实现提供可验证门禁 | 附修订记录 |
| **附修订记录 / 交付声明** | 仅 R1 记录/交付声明 | 新增 **2.7.1-A-R2 定向修订记录**；交付声明更新为 R2，明确只改本地设计文档 | 审计追踪与交付边界 | 无 |

---

## 3. F3-01 核对表

| 要求 | 落实位置 | 结果 |
|---|---|---|
| 新增 `bool bResetInProgress = false;` | 2.3 L267；2.2 L88；6.3.1 | 完成 |
| `ResetEnemy` 首先检查事务状态；`bResetInProgress==true` 拒绝重复/递归 Reset | 6.3.1 入口矩阵、6.3.2 阶段 A 第 1 条 | 完成 |
| 重置期间不允许开始新战斗：`BeginCombat()` 返回 false、`EndCombat()` 无效 | 6.3.1 矩阵、6.3.3、6.2 战斗结束状态 | 完成 |
| 重置期间拒绝 `ReceiveCombatDamage`，**在创建 `FScopedEnemyDamageContext` 之前**检查 | 2.5 L362–L365；5.1 L559；6.1 L628；6.2 L675；6.3.1 矩阵 | 完成（全文统一） |
| 被拒绝伤害不改 PendingInstigator/PendingCauser/LastValidInstigator/LastValidCauser/ActiveDamageContextDepth；不广播伤害/受击/死亡事件；不改来源/不扣血 | 2.5 L388；6.2 L675；6.3.1 矩阵；2.3 事件说明 | 完成 |
| 阶段 A 前置检查：bResetInProgress、bRecoveryFailed、配置有效、Dead+快照有效、ActiveDamageContextDepth==0、出生点/朝向有限；失败无任何副作用/事件 | 6.3.2（7 条检查+失败规则）；6.3.9 失败表 | 完成 |
| 阶段 B：设置 `bResetInProgress=true`、记录事务开始状态、保存 OldTransform/旧资源快照/旧碰撞/旧战斗状态/bDeathHandled/bInvulnerable/旧四上下文与深度/旧移动状态 | 6.3.3 | 完成 |
| 阶段 C：停止移动/清理 Timer、传送恢复位置、静默恢复资源、恢复死亡前碰撞、清上下文、恢复死亡标志/无敌标志、设 Idle（仅在全部可失败步骤成功后） | 6.3.4（1–5 步） | 完成 |
| 阶段 C 不广播 `OnHealthChanged/OnDamaged/OnDied` 及其他事件；不改变 DiedEventCount | 6.3.4 开头与各步；6.2 死亡事件行 | 完成 |
| 静默资源恢复接口：`InitializeResources(..., bool bBroadcastEvents, bool bRefillCurrent)`；false 不广播任何资源事件；true 仅成功后按既有语义通知；不改公式/事件签名/顺序 | 6.4；9.2；8 #12；6.3.4 第 3 步 | 完成（签名已冻结并说明兼容性） |
| 提交点：全部内部恢复成功→确认状态→先清 `bResetInProgress`→再统一广播 **一次** `OnHealthChanged`→不广播 `OnDamaged/OnDied/OnEnemyDamaged/OnEnemyDefeated`→返回 true；广播后不再写状态 | 6.3.5；10.1 E14 | 完成 |
| 回调时敌人已完整可用 Idle（Health=MaxHealth、Mana/Stamina=0、碰撞/Transform/移动/上下文/死亡标志已恢复）；回调直接再次 ResetEnemy 被拒（非死亡），不发生重入；可正常受伤/进入新死亡周期 | 6.3.5；6.3.2 第 4 条；10.1 E14 | 完成 |
| `DiedEventCount` 不因重置改变；不重播 OnDied；再次死亡正常递增 | 6.3.3/6.3.4/6.3.5；6.2；10.1 E14/E18 | 完成 |
| 其他公开入口保护：ResetEnemy、ReceiveCombatDamage、BeginCombat、EndCombat、ModifyIncomingDamageBeforeApply、InitializeResources 定位（非 Blueprint 内部 API）；直接调用属性组件旧 API 残余边界明确 | 6.3.1 入口矩阵；8 #5；2.5 残余边界 | 完成 |

---

## 4. F3-02 核对表

| 要求 | 落实位置 | 结果 |
|---|---|---|
| 传送前保存 OldTransform/旧资源/原碰撞状态/原战斗状态/原死亡标志/原无敌/旧上下文/旧移动状态；不在传送成功前提交资源/碰撞/上下文 | 6.3.3；6.3.4 顺序（传送在资源/碰撞/上下文之前） | 完成 |
| 调用 `SetActorLocationAndRotation(...)` 必须检查实际返回值与结果变换；失败立即停止后续恢复，不恢复资源/碰撞、不清上下文、不改 DiedEventCount、不广播 OnHealthChanged、不设 Idle | 6.3.4 第 2 步；6.3.6 | 完成 |
| 回滚调用必须检查返回值，并校验最终 Transform 与 OldTransform 一致；同时检查旧移动状态恢复结果；不得把“调用了回滚”当成功 | 6.3.6 第 3 步；6.3.7 第 2 步；8 #10/#16 | 完成 |
| 传送失败且回滚成功：记录失败；`bResetInProgress=false`；保持 `bRecoveryFailed=false`、`CombatState=Dead`、原资源/碰撞/上下文/旧移动状态/`DiedEventCount`；快照保留可重试；返回 false | 6.3.6 第 4 步；6.3.9；10.1 E15 | 完成 |
| 传送失败且回滚失败：独立 Critical 日志含原 Transform/目标 Transform/回滚结果/最终状态；不继续复活/恢复碰撞/清上下文/设 Idle/广播/不宣称 Transform 已恢复；置 `bResetInProgress=false`、`bRecoveryFailed=true`、`CombatState=RecoveryFailed`；返回 false | 6.3.6 第 5 步；6.3.8；6.3.9；10.1 E16 | 完成 |
| 新增恢复失败状态：`bRecoveryFailed` + `CombatState=RecoveryFailed`，不等于 Dead/Idle；禁止正常战斗/伤害/普通 Reset；后续只能通过显式受控恢复流程（如销毁重建）；有 Critical 日志与测试覆盖 | 2.2、2.3、6.3.1/6.3.8/6.3.9、7、8 #16、10.1 E16/E17 | 完成 |
| 内部恢复失败（InitializeResources 或 RestorePreDeathCollisionSnapshot 返回失败）：停止后续恢复、不提前清上下文、不设 Idle/不改死亡标志/不广播；按事务保存状态执行可检查回滚（资源快照、碰撞、Transform、移动状态），检查返回值和结果；回滚全部成功恢复原 Dead 状态并返回 false；任一步失败/无法确认→Critical + `bRecoveryFailed=true`/`CombatState=RecoveryFailed`，返回 false | 6.3.7；6.3.9 内部回滚细分表；10.1 E17 | 完成 |
| 失败路径状态表（前置失败/传送失败回滚成功/传送失败回滚失败/内部恢复失败/全部成功） | 6.3.9（按要求的五列完整列出，另附内部回滚细分表） | 完成 |

---

## 5. Mana/Stamina 核对

| 问题 | R2 明确约定 |
|---|---|
| 2.7.1-B 基础敌人是否使用 Mana | **不使用**，不挂技能组件、无消耗 |
| 是否使用 Stamina | **不使用**，无闪避/体力动作 |
| 是否保留 AttributeComponent 现有字段 | **保留**，兼容玩家与既有技能/测试；仅基础敌人显式设为 0 |
| 是否参与基础敌人战斗逻辑 | **不参与**；仅作为 AttributeComponent 兼容字段存在，不参与公式/事件战斗判断 |
| ResetEnemy 如何处理 | 阶段 C 静默 `InitializeResources(MaxHealth, 0.f, 0.f, bBroadcastEvents=false, bRefillCurrent=true)`，将 `MaxMana=Mana=MaxStamina=Stamina=0`；提交只广播一次 `OnHealthChanged`，不广播 `OnManaChanged/OnStaminaChanged/OnDamaged/OnDied`；回滚时 `RestoreResourceSnapshot` 恢复旧快照（合法基础敌人旧值也为 0）；不保留玩家 100 默认 |
| InitializeResources 对资源规则 | 签名冻结为 `bool InitializeResources(float InMaxHealth, float InMaxMana, float InMaxStamina, bool bBroadcastEvents = true, bool bRefillCurrent = true)`；先校验后原子应用；`bRefillCurrent=true` 当前值=上限；`bBroadcastEvents=false` 完全静默；true 仅成功后按既有资源语义广播；清空 `LastDamageCauser`、不重置 `DiedEventCount`、不广播 OnDamaged/OnDied；失败不改任何资源/来源/不广播 |
| 是否擅自新增 DataAsset 字段 | **未新增** `MaxMana`/`MaxStamina`；6.4 明确冻结 F4 字段/范围/校验表 |
| 是否隐式沿用玩家 CDO 默认 | **禁止**；初始化/重置显式传 0/0；8 #12 与 10.1 E18 验证 |
| 是否影响玩家资源初始化/技能消耗 | **不影响**；玩家不调用该敌人初始化路径；既有 AttributeComponent 字段默认值/公式/事件与玩家技能逻辑不变 |

---

## 6. 全文一致性检查

- 关键术语均在全文同步出现并被检查：`bResetInProgress`、`bRecoveryFailed`、`RecoveryFailed`、`ResetEnemy`、`ReceiveCombatDamage`、`BeginCombat`、`EndCombat`、`InitializeResources`、`bBroadcastEvents`、`OnHealthChanged`、`OnDamaged`、`OnDied`、`CombatState`、`bDeathHandled`、`bInvulnerable`、`DiedEventCount`、四个 Pending/LastValid 成员、`ActiveDamageContextDepth`、`Mana`、`Stamina`。
- 搜索并确认已清除的旧描述（均 **0 命中**）：
  - `void ResetEnemy`
  - `存活状态下直接重置`
  - `存活仍存活`
  - `恢复 MaxHealth/Health 等并广播 OnHealthChanged`
  - `只在成功传送后调用` / `ResetEnemy 仅在传送成功后调用`
  - `ResetEnemy 成功时清空四个弱引用`
  - `若死亡状态却缺少快照，ResetEnemy() 返回 false 并报错`（旧表述已改为阶段 A 前置检查拒绝）
- 状态枚举全文统一为 `Uninitialized / Idle / InCombat / Dead / RecoveryFailed`（历史 R1 修订记录行除外，属冻结历史记录）；AI/查询/状态接口/保存测试门禁均同步。
- 结构检查：十个主章节完整 + 6.4 + 10.1 + 附录修订记录；代码围栏 18 个成对闭合；UTF-8 无 BOM、LF。
- 明确的残余边界仍保留：旧公开 `AttributeComponent::ApplyCombatDamage/TakeDamage` 直调可绕过敌人入口保护（风险 #5）；嵌套致死下现有属性组件核心可能重复广播 `OnDied` 的边界仍登记为未在运行时修复；`ResetEnemy` 只有 `Dead` + 有效死亡碰撞快照可执行（存活 Reset 不再支持，避免非死亡状态的新事务/递归）。

---

## 7. 冻结项保护

| 冻结项 | 核对结果 |
|---|---|
| **F1 阵营规则** | 未修改：4.2 八行真值表与 R1 **逐行完全一致**（8/8 行）；`IsHostileTarget` 不查死亡/属性、Neutral 回退、`Enemy→Neutral` 规则层允许、2.7.1-B 不启用玩家攻击 `HostileOnly` 均保持；4.1/4.2/4.3 无内容改动 |
| **F2 伤害上下文核心** | 四弱引用成员 `PendingDamageInstigator/PendingDamageCauser/LastValidDamageInstigator/LastValidDamageCauser` 与 `ActiveDamageContextDepth` 声明原样保留；RAII 嵌套语义、事件载荷 `FNHRPGEnemyDamageContextPayload/FNHRPGEnemyDefeatContext`、`Instigator/Causer` 区分、直调回退、失败不覆盖 LastValid 语义未改；仅在 `ReceiveCombatDamage` 入口门控新增 F3 要求的 `bResetInProgress/bRecoveryFailed` 前置保护并明确不改四弱引用/深度/来源/事件 |
| **F4 DataAsset** | `EnemyDefinition` 10 个字段及范围/校验/正式与夹具 fail-closed 规则未改：字段表 10 行与 R1 **逐行完全一致**；仅新增“不新增 MaxMana/MaxStamina 字段、基础敌人显式 0”的说明，无字段/范围改动 |
| **实施边界与文件清单** | 类继承仍为 `ACharacter + INHRPGDamageReceiver`；文件路径清单未变（无新增/删除源码文件）；未增加 AI/AIModule/感知/追击/攻击行为；未启用玩家攻击阵营过滤；2.7.2–2.7.6 阶段划分保持不变；仅更新文件职责描述以反映 R2 新增字段/API |
| **历史归档** | 未修改产品源码、蓝图、Config、DataAsset、地图、README、DevelopmentLog、Project Master Board、2.7.0-B 证据、F-01 Diff/校验报告、2.7.0-B-Code-Acceptance.md；审计仓库未触碰（HEAD 仍 `0d187b794972e8bb1fc87870d620be49d4151aa8`，工作区干净；初版 SHA `79E99F08...`、R1 SHA `703E31AD...` 均未变） |

---

## 8. 工作区状态

| 检查项 | 结果 |
|---|---|
| 只修改指定 Markdown 文件 | **是**：`G:\NineHeavensRPG\Docs\Task-2.7.1-A-Architecture-Design.md`（仍为原有 untracked 工作文档） |
| 产品源码修改数（本任务） | **0**（原有 7 个 tracked 2.7.0-B 修改未触碰，仍 `7 files changed, 115 insertions(+), 27 deletions(-)`） |
| Git 工作区 | `master` / HEAD `43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`；7 modified、0 staged、43 untracked、0 deleted、0 conflicts（仅沿用任务前状态，无新增/删除文件） |
| 其他文件 | 2.7.1-A-R 验收文件 SHA 仍 `19C7F22B8CF9A755001CB8B30481155661E8DE9A21AE68DDD3CCF20D52602593`；未修改 |
| 审计仓库 | HEAD `0d187b794972e8bb1fc87870d620be49d4151aa8`，工作区干净；未做任何写操作 |
| UE 编译次数 | **0** |
| PIE 执行次数 | **0** |
| Git 写操作 | **0**（未 add/commit/push/reset/clean/revert/checkout） |
| 删除/清理文件 | **0** |
| 2.7.1-B | **未开始**，未创建敌人类 |

R2 修订完成，已停止；未发布 GitHub、未修改审计仓库；等待 ChatGPT 对 R2 完整文档独立验收。
