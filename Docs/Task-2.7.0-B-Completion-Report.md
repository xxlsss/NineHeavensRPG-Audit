# 任务 2.7.0-B 完成报告：统一伤害分发入口实施与回归验收

> **完成状态：已实施并完成真实 UE5.9 Development Editor 编译、蓝图加载检查、真实 PIE 回归与专项测试。** 实际代码修改限制在 2.7.0-B 统一伤害分发/旧接口收口范围；未进入 2.7.1、未实现敌方 AI/寻路/仇恨/掉落/装备/技能树/新战斗技能；未执行 Git 提交/推送/reset/revert/clean；未修改 README、DevelopmentLog、Project-Master-Board、配置、资产、旧测试脚本、旧报告或旧证据。

| 项目 | 结果 |
|------|------|
| 分支 / HEAD（前后一致） | `master` / `43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`（未产生新提交） |
| 编译 | **通过**（`Result: Succeeded`，实际编译 9 个 action，非 `Target is up to date`；详见第三节） |
| 蓝图加载检查 | **通过**：258 个 `/Game` 资产；20 个 Blueprint 派生资产全部加载且 `BS_UP_TO_DATE`；关键 CDO 数值保持；PIE 前后 dirty content/map = 0；Content 资产无修改 |
| A01–A10 回归 | **10 / 10 通过**（既有脚本原样复用，真实 PIE） |
| T01–T18 回归 | **18 / 18 通过**（既有 phase A/B/C/D 脚本原样复用，T09 按原规则汇总，真实 PIE） |
| U01–U18 专项 | **18 / 18 通过**（真实 PIE，真实 InputToolset 攻击 + 真实组件/分发适配层/事件回调断言） |
| PIE 运行期错误 | **0**（Error/Fatal/Assertion failed/Ensure failed/Unhandled Exception/Critical error 均为 0；Warning 0；项目 `LogNineHeavensRPG` Error/Warning 0；Python 错误/Traceback 0） |
| 编辑器启动阶段 | 13 条 `LogAutomationTest: Error: Condition failed`（首次 StartPIE 之前，引擎/编辑器自检，非项目代码/PIE 运行期）；启动 Warning 3 条；编辑器关闭阶段 2 条 `LogHttp: Warning`（与 PIE 运行期严格区分） |
| 未通过 / 未执行 / 部分通过 | **0 / 0 / 0**（本任务要求范围内全部执行并通过；无法验证范围见第九节） |
| 新增正式报告 | 本报告 `Docs/Task-2.7.0-B-Completion-Report.md` |
| 独立证据目录 | `Docs/Evidence/Task-2.7.0-B/`（磁盘 31 个文件，详见第十一节；其中 `build.log` 命中既有 `.gitignore` 的 `*.log` 被忽略，其余 30 个为未跟踪） |

---

## 一、开工前只读检查与基线核对

- 开始检查时间：2026-12-17 13:46:43（本机时间）；目录 `[PROJECT_ROOT]`。
- `git branch --show-current`：`master`；`git rev-parse HEAD`：`43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`，与指定历史基线一致。
- `git status --short`：仅 3 个指定未跟踪报告：
  `Docs/Task-2.6.2-G1.2-Git-Archive-Report.md`、`Docs/Task-2.7.0-A-Architecture-Design-Report.md`、`Docs/Task-2.7.0-B0-Blueprint-Compatibility-Report.md`。
- `git diff --stat` 与 `git diff --cached --stat` 均为空；modified=0、staged=0、deleted=0、conflicts=0、untracked=3。源码/工作区状态与报告记录一致，**无异常**，按授权进入实施。
- 已阅读并核对：`Docs/Task-2.7.0-A-Architecture-Design-Report.md`、`Docs/Task-2.7.0-B0-Blueprint-Compatibility-Report.md`、`Docs/Task-2.6.2.4.1-Damage-Architecture-Review.md`、`Docs/Task-2.6.2.5-Completion-Report.md`；核对 A/B0 的接口命名、B+ 方案、旧接口约束、B0 的五接口/四事件/来源读取零引用结论与 ControlRig 97 图未验证范围。
- 上述三份既有未跟踪报告全程**未暂存、未提交、未修改、未删除**；开工基线留档于 `Docs/Evidence/Task-2.7.0-B/git-before.txt`。

---

## 二、实施内容与修改文件

### 2.1 最终统一调用链与防递归设计

#### 统一入口（`NHRPGDamageDispatch.h/.cpp`）

- 新增纯 C++ 请求结构 `FNHRPGDamageDispatchRequest { TargetActor, DamageInfo, DamageInstigator, DamageCauser }` 与命名空间函数：
  - `NHRPGDamageDispatch::ApplyCombatDamageToActor(const FNHRPGDamageDispatchRequest&)`：统一分发主入口。
  - `NHRPGDamageDispatch::CanDispatchToActor(const AActor*)`：只读能力查询。
- 另增一个**薄蓝图/Python 适配层** `UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor(TargetActor, DamageInfo, DamageInstigator = nullptr, DamageCauser = nullptr)`（`UFUNCTION(BlueprintCallable)`），内部不含任何额外伤害逻辑，仅构造请求并调用同一命名空间入口，供 PIE 自动化测试及未来蓝图安全访问统一入口；不修改任何既有 UFUNCTION 签名。
- 分发顺序（单次调用只会走一个结算分支）：
  1. **目标校验**：`!IsValid(TargetActor) || IsPendingKillPending()` → 返回默认 `FNHRPGDamageResult`（`bApplied=false`，不扣血/不触发事件/不更新来源）。
  2. **攻击者/来源校验**：`DamageInstigator` 或 `DamageCauser` 若为非 `nullptr` 但无效/待销毁 → **拒绝**；若非 `nullptr` 且等于 `TargetActor`（自我伤害）→ **拒绝**。`nullptr` 明确定义为“无攻击者/无来源”的旧接口或环境路径（允许，用于 `ApplyDamage`/`TakeDamage` 兼容）。无效/自我请求不扣血、不触发事件、不更新来源。
  3. **死亡目标校验**：目标存在 `UNHRPGAttributeComponent` 且 `IsDead()` → 返回默认结果，不重复触发事件、不更新来源。
  4. **角色接收分支**：目标实现 `INHRPGDamageReceiver` → 仅调用一次 `Receiver->ReceiveCombatDamage(DamageInfo, DamageInstigator, DamageCauser)` 并直接返回；不再调用属性组件，防止第二次扣血。
  5. **普通目标分支**：未实现接收接口但存在 `UNHRPGAttributeComponent`（训练木桩等）→ 仅调用一次 `AttributeComponent->ApplyCombatDamage(DamageInfo, Causer)`，保持木桩 20/30/24/20 行为。
  6. 无接收接口且无属性组件 → 返回默认结果。

#### 统一接收接口（`NHRPGDamageReceiver.h`）

- 新增纯 C++ `UINTERFACE`/`INHRPGDamageReceiver`，唯一虚函数：
  `ReceiveCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageInstigator, AActor* DamageCauser) = 0`。
- **`ANHRPGCharacter`** 实现该接口：`ReceiveCombatDamage` 转发到既有 `ApplyCombatDamage(DamageInfo, DamageCauser)`；后者仍只在内部调用 **一次** `UNHRPGSkillComponent::ModifyIncomingDamage`（剑气护体 50%）后进入属性组件统一公式。护盾修正不会在分发器或属性组件再次执行。
- `DamageInstigator` 与 `DamageCauser` 分离传递：当前路径两者传值相同（保持 A07 等旧测试语义：QiBlade 的 Causer 仍为施法者）；属性组件 `LastDamageCauser` 仍记录 `DamageCauser`。

#### 属性组件最终扣血核心与事件时序（`NHRPGAttributeComponent.h/.cpp`）

- 抽取私有 `ApplyFinalDamageInternal(float FinalDamage, AActor* InDamageCauser)`：仅负责成功应用后的钳制、扣血、来源更新及事件广播；**只**由 `ApplyCombatDamage` 与 `TakeDamage`（非接收者 Owner）调用。
- 成功应用流程：`AppliedDamage = min(Health, FinalDamage)`；`AppliedDamage > 0` 后先扣血，再执行
  `LastDamageCauser = IsValid(InDamageCauser) ? InDamageCauser : nullptr;`
  然后才广播 `OnHealthChanged` → `OnDamaged` → 若死亡 `DiedEventCount++` / `OnDied`。
- 语义结果：
  - 仅真正成功应用的伤害才更新来源；`OnDamaged`/`OnDied` 回调内读取 `GetLastDamageCauser()` 得到本次来源（而非上一次攻击者）。
  - 成功伤害但 `DamageCauser == nullptr`（或失效指针直接传到属性组件）：**清空旧来源**，事件内读取为 `nullptr`，不会沿用上一次攻击者。
  - 被拒绝/目标已死/伤害未应用的请求：不更新来源、不扣血、不触发事件、不重复死亡。
- `ApplyCombatDamage` 的公开签名/公式/结果字段**未变**；内部调用从 `TakeDamage(FinalDamage)` 改为 `ApplyFinalDamageInternal(FinalDamage, DamageCauser)`；移除原先事件之后的 `LastDamageCauser` 赋值。

#### 旧接口兼容（全部保留原公开签名与 `BlueprintCallable`）

| 接口 | 新内部行为 | 递归防护/说明 |
|------|------------|---------------|
| `ANHRPGCharacter::ApplyDamage(float)` | `Amount<=0 || IsDead()` 返回 0；否则构造中性 `FNHRPGDamageInfo{BaseDamage=Amount, Multiplier=1` 等}，经统一分发入口（Instigator=nullptr, Causer=nullptr）→ 角色接收 → 护盾一次 → 统一公式 → 属性核心；返回 `AppliedDamage` | 不再直接调用 `AttributeComponent->TakeDamage`；无回边 |
| `ANHRPGCharacter::ApplyCombatDamage(...)` | 保持原签名/实现：复制 Info → `ModifyIncomingDamage` 一次 → `AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser)` | 未改动公开签名/公式；仅被角色接收接口转发，以及旧蓝图/旧脚本直接调用 |
| `UNHRPGAttributeComponent::TakeDamage(float)` | `Amount<=0 || IsDead()` 返回 0；若 Owner（`GetOwner()`）实现 `INHRPGDamageReceiver` → 构造中性 Info → **调用 Owner 的 `ReceiveCombatDamage(Info, nullptr, nullptr)`** 并返回 `AppliedDamage`（玩家因此获得护盾/公式/来源清空）；若 Owner 不是接收者（木桩/普通非角色/无 Owner）→ 直接调用 `ApplyFinalDamageInternal(Amount, nullptr)`（保留旧原始扣血数值语义，事件前清空来源） | 公开 `TakeDamage` 不调用自身/不形成环；最终核心不再调用 `TakeDamage`/`ApplyCombatDamage`/分发器；玩家 `attr.take_damage(20)` 护盾中返回 10，木桩返回 20（见 U15） |
| `UNHRPGAttributeComponent::ApplyCombatDamage(...)` | 签名/公式不变；最终调用 `ApplyFinalDamageInternal`；来源在成功扣血后、事件广播前写入 | 无递归；作为普通属性目标/旧脚本的统一公式入口保留 |
| `ANHRPGTrainingDummy::ApplyCombatDamage(...)` | **未修改**；仍转发到 `AttributeComponent->ApplyCombatDamage` | 旧签名保持不变；当前四条玩家攻击通过分发器对非角色目标回退到属性组件（与既有行为等价） |

#### 四条玩家攻击路径迁移

| 来源 | 文件/位置 | 新调用 | 保持不变的语义 |
|------|-----------|--------|----------------|
| 普通攻击 | `Combat/NHRPGCombatComponent.cpp::ResolveBasicAttack` | 构造请求 `{TargetActor=HitActor, Info, Instigator=GetOwner(), Causer=GetOwner()}` → `NHRPGDamageDispatch::ApplyCombatDamageToActor` | 单次 Sweep、命中/墙体/死亡结果、冷却、AttackOutcome/计数/动画/音效；Causer=Owner |
| 剑气斩 | `Skills/NHRPGQiBladeProjectile.cpp::ResolveHit` | 移除 `Cast<ANHRPGCharacter>` 分支与 Character include；角色/非角色统一构造请求 `{HitActor, Info, Instigator=Causer, Causer=Causer}` → 分发器 | 弹道 Sweep/速度/射程/命中即销毁、Impact 0.18s 蓝白视觉、Miss_* 结果；Causer=施法者（弱引用失效时为 nullptr） |
| 剑影环斩 | `Skills/NHRPGSkillComponent.cpp::ApplySkillDamageToActor`（被 `FBladeRingExecutor` 调用） | 保留目标/死亡前置判断与 Info 组装；改为 `{TargetActor, Info, Instigator=GetOwner(), Causer=GetOwner()}` → 分发器 | 范围 280、逐个目标一次、遮挡/去重、0.35s Ring 视觉；数值 20×1.2=24（盾下 12） |
| 御剑突进 | 同上（被 `FQiDashExecutor` 调用） | 同上 | 突进位移 600、路径逐目标一次、0.28s 残影；数值 20×1.0=20（盾下 10） |
| 剑气护体 | `NHRPGSkillComponent::ActivateShield/ModifyIncomingDamage`、`FQiShieldExecutor` | **未修改**（不造成攻击伤害） | 5s、50% 减伤、到期/EndPlay 清理、ShieldAura 视觉；只有 `ANHRPGCharacter::ApplyCombatDamage` 调用一次修正 |

- 未修改 `FNHRPGDamageInfo` 字段/公式、技能 DataAsset 数值、冷却、灵力消耗、范围/半径/速度/位移、视觉参数；普通攻击/木桩/dummy 既有行为保持。`NHRPGQiBladeProjectile.cpp` 不再依赖 `ANHRPGCharacter` 具体类，分发器不包含任何角色头（无循环依赖）。

### 2.2 修改/新增文件清单

**新增产品源码（3 个，均未跟踪、未提交）**
1. `Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h`
2. `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h`（含薄适配 `UNHRPGDamageDispatchLibrary`）
3. `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp`

**修改产品源码（7 个 tracked modified；`git diff --stat` = 7 files changed, 115 insertions(+), 27 deletions(-)）**
1. `Source/NineHeavensRPG/Characters/NHRPGCharacter.h` — 包含接收接口头、继承 `INHRPGDamageReceiver`、声明 `ReceiveCombatDamage`；保留全部原 UFUNCTION。
2. `Source/NineHeavensRPG/Characters/NHRPGCharacter.cpp` — 实现 `ReceiveCombatDamage`；`ApplyDamage` 经分发器转发；加入 dispatch include。
3. `Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h` — 增加私有 `ApplyFinalDamageInternal` 声明与注释更新；**未删改原 UFUNCTION/签名**。
4. `Source/NineHeavensRPG/Components/NHRPGAttributeComponent.cpp` — `TakeDamage` Owner 接收路由/普通 Owner 最终核心；提取私有最终核心并在事件前更新/清空来源；`ApplyCombatDamage` 改调最终核心；移除事件后来源赋值。
5. `Source/NineHeavensRPG/Combat/NHRPGCombatComponent.cpp` — 普攻结算改走分发器。
6. `Source/NineHeavensRPG/Skills/NHRPGSkillComponent.cpp` — `ApplySkillDamageToActor` 改走分发器（环斩/突进共用）。
7. `Source/NineHeavensRPG/Skills/NHRPGQiBladeProjectile.cpp` — 移除具体角色 Cast 分支，统一分发；保持 Impact/Outcome/Causer。

**未修改**：`NHRPGTrainingDummy.h/.cpp`、`NHRPGSkillExecutors.cpp`、`NHRPGSkillSetDataAsset`/技能 DataAsset、所有 `.uasset/.umap`、所有 `Config/*.ini`、`NineHeavensRPG.build.cs`、`README.md`、`Docs/DevelopmentLog.md`、`Docs/Project-Master-Board.html`、任何历史报告/证据/旧测试脚本；未新增敌方/AI/阵营代码。

**新增证据与测试（未跟踪、未提交）**：`Docs/Evidence/Task-2.7.0-B/` 磁盘 31 个文件（见第十一节；其中 `build.log` 因命中既有 `.gitignore:28:*.log` 被忽略，未计入 untracked，文件完整保留在磁盘）；测试脚本位于被忽略的 `Saved/Task27/`（运行入口与副本归档在证据目录 `scripts/`）；正式报告为本文件。未执行任何 Git 写操作。

---

## 三、编译结果（真实 UE5.9 Development Editor）

- 环境：`[UE_ROOT]\Engine\Build\BatchFiles\Build.bat`，Visual Studio 14.52.37032 toolchain，Windows SDK 10.0.26100.0，Unreal Build Accelerator local executor。
- 编译命令（最终构建）：
  ```text
  [UE_ROOT]\Engine\Build\BatchFiles\Build.bat NineHeavensRPGEditor Win64 Development -Project=[PROJECT_ROOT]\NineHeavensRPG.uproject -WaitMutex -NoHotReload
  ```
- **实际执行编译**：是。最终构建日志 `build.log` 记录 `Using UBA local executor to run 9 action(s)`，包含：
  `[1/9] Compile NHRPGDamageDispatch.cpp`、`[2/9] Compile NHRPGQiBladeProjectile.cpp`、`[3/9] Compile NHRPGCharacter.cpp`、`[4/9] Compile NHRPGSkillComponent.cpp`、`[5/9] Compile NHRPGCombatComponent.cpp`、`[6/9] Compile Module.NineHeavensRPG.cpp`、`Link UnrealEditor-NineHeavensRPG.lib`、`Link UnrealEditor-NineHeavensRPG.dll`、`WriteMetadata NineHeavensRPGEditor.target`；耗时 11.46 s。首次构建（新增接收接口/分发器后）另记录 `UHT processed ... 7 generated files`、10 actions、179.27 s，`NHRPGAttributeComponent.cpp` 等全部编译；**并非仅返回 `Target is up to date`**（`Target is up to date` 只出现在本轮开工前历史构建日志，不在本次最终日志中）。
- **最终结果：`Result: Succeeded`，退出码 0。** 日志归档：`Docs/Evidence/Task-2.7.0-B/build.log`。
- 编译告警（非阻塞、非本次源码引入）：① `Plugin 'Fab' does not list plugin 'ToolsetRegistry' as a dependency...`（工程插件既有告警）；② Visual Studio 编译器版本 14.52.37032 比引擎偏好版本新（工具链既有提示）。未见项目源码编译错误或新增告警。
- 编辑器启动：最终干净验证使用新启动的 UE5.9 Development Editor 进程（`UnrealEditor.exe ...uproject -nosplash`），窗口移出可视区；MCP 就绪后执行蓝图检查与 4 个真实 PIE 会话，最后无保存关闭（`EDITOR_CLOSED=True`）。启动日志完整保留在 `pie-test-log.txt` 前 2726 行，另摘出 `editor-startup-log.txt`。
- 未执行 CompileBlueprint/Compile All / Save All / 资产重定向 / 自动修复；未启动 PIE 以外的模拟测试替代真实 PIE。

---

## 四、蓝图兼容性检查结果

- 加载检查（`Saved/Task27/bp_check.py`，结果 `blueprint-load-check.json` 的 `before_pie` 与 `after_pie`）：
  - AssetRegistry `/Game` 总数 **258**；Blueprint 派生资产 **20**（8 Blueprint + 7 WidgetBlueprint + 2 AnimBlueprint + 3 ControlRigBlueprint）全部读取，`NOT_UP_TO_DATE = 0`。
  - 重点 8 个资产全部 `BS_UP_TO_DATE` 且正常加载：
    - `BP_ThirdPersonCharacter`（父类 `NHRPGCharacter`）
    - `BP_NHRPG_TrainingDummy`（父类 `NHRPGTrainingDummy`）
    - `ABP_NHRPGCharacter`（父类 `AnimInstance`）
    - `WBP_NHRPG_HUD`（父类 `NHRPGHUDWidget`）
    - `WBP_NHRPG_AttributeBars`（父类 `NHRPGAttributeBarsWidget`）
    - `WBP_NHRPG_SkillBar`（父类 `NHRPGSkillBarWidget`）
    - `WBP_NHRPG_DummyHealthBar`（父类 `NHRPGDummyHealthBarWidget`）
    - `WBP_NHRPG_PauseMenu`（父类 `NHRPGPauseMenuWidget`）
  - PIE 测试前后 `get_dirty_content_packages()` = **0**、`get_dirty_map_packages()` = **0**；Content 下 `.uasset/.umap` 在开工后修改数 = **0**；未保存/未改写任何蓝图资产。
  - 蓝图编译错误：加载状态全部 Up To Date；干净日志中 `LogBlueprint.*Error` / `Failed to compile` = **0**，未调用 CompileBlueprint/Compile All；按加载与日志检查未观察到新增蓝图编译错误。
- **CDO 默认值（真实读取，与 B0 基线一致）**：
  - `BP_ThirdPersonCharacter` AttributeComponent：Health=**100**、MaxHealth=**100**、Mana=**100**、MaxMana=**100**、Stamina=**100**、MaxStamina=**100**、Level=**1**。
  - 普通攻击/CombatComponent：AttackDamage=**20**、AttackCooldown=**0.6**（float 0.6000000238418579）、AttackRange=**190**、AttackSweepRadius=**45**、AttackOriginForwardOffset=**25**、AttackOriginHeightOffset=**0**、AttackDamageMultiplier=**1**、CriticalMultiplier=**1.5**。
  - `BP_NHRPG_TrainingDummy` AttributeComponent：Health=**100**、MaxHealth=**100**、Mana=**100**、MaxMana=**100**、Stamina=**100**、MaxStamina=**100**、Level=**1**；无 CombatComponent/SkillComponent。
- 新适配层在编辑器中可用：`NHRPGDamageDispatchLibrary = True`，方法 `dispatch_combat_damage_to_actor`（PIE 中成功调用，见 U 测试）。
- **ControlRigBlueprint 的 97 张未验证图表继续作为未验证范围**（3 个资产 `CR_Mannequin_Body`/`FootIK`/`Procedural`）；本次未将其写成已确认无引用，也未修改它们。

---

## 五、A01–A10 既有伤害来源回归（真实 PIE）

- 脚本：`Saved/Task262/verify_damage_2624.py`（既有脚本原样复用，未修改旧脚本/旧断言）；在最终构建上、全新 PIE 会话中执行；原始返回 `raw/A01-A10-stdout.txt`，解析结果 `A01-A10-results.json`。
- 结果：**10 / 10 通过，failed=0，all_passed=true**。
  - A01 QiBlade 命中木桩 30（100→70）、A02 QiBlade 命中 ANHRPGCharacter 目标 30（100→70）、A03 带盾目标 15（100→85）、A04 护盾过期恢复 30（85→55）、A05 死亡木桩不再受伤、A06 致死 QiBlade 死亡事件只一次、A07 来源记录=施法者、A08 普攻木桩 20 不耗蓝、A09 环斩 24/QiDash 20 与位移 600、A10 静态审计（旧脚本自带）均 `passed=True`。
- 说明：A02–A04 目标仍为原脚本的玩家类 ANHRPGCharacter 夹具（未启用阵营过滤，2.7.0-B 未引入阵营）；A03/A04 再次证明 QiBlade→角色接收→护盾仍为 15（非 7.5）、到期 30。

---

## 六、T01–T18 既有四技能/普攻 PIE 集成回归

- 脚本原样复用：`Docs/Evidence/Task-2.6.2.5/scripts` 同源 `Saved/Task262/phase_a_2625.py`、`phase_b_2625.py`、`phase_c_2625.py`、`phase_d_2625.py`；未修改任何旧脚本或旧证据。测试流程与 2.6.2.5 一致：
  - PIE 第 1 轮（干净重启）：Phase A → Phase B → Phase C 同一持续 PIE；
  - PIE 第 2 轮（干净重启）：Phase D（T18 三轮循环 → T14 死亡拦截）；
  - T09 按原规则由 Phase A 四项 `mana_checks` 汇总（真实施法前后实测）；`build_summary_270b.ps1` 生成 `T01-T18-results.json`，未覆盖 2.6.2.5 旧结果。
- 结果：**18 / 18 通过，failed=0，all_passed=true**（T01、T02、T06、T07、T08 [Phase A]；T03、T04、T05、T10、T11、T12、T13 [Phase B]；T15、T16、T17 [Phase C]；T14、T18 [Phase D]；T09 汇总通过）。
- 关键既有断言保持：普攻木桩 20、QiBlade 30/单次结算/Impact 0.18s/蓝白视觉、环斩 24、突进 20/位移 600、护体 5s/50%（40→20→到期 40）、灵力扣除 20/35/25/30、冷却/无灵力/冷却中/暂停/死亡拦截、T15 UI 同步、T16 连按风暴、T17 死亡/目标销毁/视觉清理、T18 三轮循环与事件计数均通过；无回归。
- 原始阶段结果：`raw/phase-a/b/c/d.json` 与 `raw/phase-*-stdout.txt`；汇总：`T01-T18-results.json`。

---

## 七、U01–U18 统一伤害入口专项（真实 PIE）

- 执行环境：最终构建后干净重启的 UE5.9 PIE；玩家实际输入经 `InputToolset.InputToolset.ApplyInput`（LeftMouseButton / One / Two / Three / Four）；直接分发入口经薄适配层 `NHRPGDamageDispatchLibrary.DispatchCombatDamageToActor`；带盾角色目标为控制台 `Summon /Script/NineHeavensRPG.NHRPGCharacter` 生成的原生 ANHRPGCharacter 夹具，目标自身 `TryCastSkill(3)` 开真实剑气护体（与 A03 相同夹具方式）；盾失效/夹具治疗/传送/重置仅用于测试准备，未伪造返回值或直接写生命值。
- 原始返回：`raw/U01-U18-stdout.txt`；解析结果：`U01-U18-results.json`（`passed=18, failed=0, test_names` 完整 U01–U18）。
- 所有 18 项均 **passed=True**：

| 编号 | 验证内容（标题） | 关键实测结果 | 状态 |
|------|------------------|--------------|------|
| U01 | 普通攻击统一分发（带盾角色目标 20→10） | 真实 LMB；原生 ANHRPGCharacter 目标 50% 护盾；目标 HP 100→90，Δ=**10.0**（非20）；命中 Hit；来源=玩家 | 通过 |
| U02 | 剑气斩统一分发（带盾角色目标 30→15，单次减伤） | 真实 One；目标 HP 100→85，Δ=**15.0**（非30/7.5）；施法计数+1、灵力100→80、弹道结束残留0、来源=玩家 | 通过 |
| U03 | 剑影环斩统一分发（带盾角色目标 24→12，单次减伤） | 真实 Two；目标 HP 100→88，Δ=**12.0**（非24/6）；其他木桩不变（夹具将 Dummy_Far 移出环斩范围）；来源=玩家 | 通过 |
| U04 | 御剑突进统一分发（带盾角色目标 20→10，单次减伤） | 真实 Three；目标 HP 100→90，Δ=**10.0**（非20/5）；位移 **600.0**；来源=玩家、无残留弹道 | 通过 |
| U05 | 角色目标护盾只应用一次（40→20，而非40/10） | 统一分发 Info(40×1.0) 对带盾原生角色：final=**20.0**、applied=**20.0**、bApplied=true；HP 100→80 | 通过 |
| U06 | 非角色目标（木桩）正常扣血 | 真实输入 LMB/One/Two/Three 分别对 reset 后木桩：**20 / 30 / 24 / 20**（100→80/70/76/80）；来源均为玩家；木桩不套用玩家护盾 | 通过 |
| U07 | 伤害只应用一次 | 直接分发 20 对木桩：HP 100→80（Δ20）、applied=final=20、OnDamaged 回调**恰好 1 次**、DiedEventCount 不变 | 通过 |
| U08 | DamageCauser 正确记录（Instigator≠Causer） | 分发 Info20, Instigator=玩家, DamageCauser=Dummy_Far：HP 100→80；`GetLastDamageCauser`=**Dummy_Far**（非玩家） | 通过 |
| U09 | OnDamaged 读取本次伤害来源 | 旧来源 Dummy_Far、HP95；真实 LMB 命中后 Δ20→HP75；OnDamaged 回调内读取来源=**玩家**、damage=20/remaining=75 | 通过 |
| U10 | OnDied 读取本次击杀来源 | 旧来源 Dummy_Far、预伤80后HP20；真实 One 剑气斩致死30→HP0；OnDied 回调内读取来源=**玩家**（非旧来源 Dummy_Far）；DiedEventCount +1 | 通过 |
| U11 | 无效/不允许的攻击者不更新来源 | 旧来源 Dummy_Far、HP95；Instigator=目标自身 或 DamageCauser=目标自身 → 均 bApplied=false、HP95、来源仍 Dummy_Far；另以**已销毁 Actor** 作 Instigator 同样被拒绝（HP95、来源不变） | 通过 |
| U12 | 无效目标不造成伤害 | 分发 Target=None：applied=0、bApplied=false；Target=地图 StaticMeshActor（无接口/无属性组件）：applied=0、bApplied=false；无崩溃、玩家 HP 100 不变 | 通过 |
| U13 | 死亡目标不重复受伤/事件 | 分发999致死木桩（HP0、死亡计数1）后再次分发20及旧 ApplyCombatDamage 20 → 均 bApplied=false、applied=0、HP0、DiedEventCount 仍1、新 OnDamaged/OnDied 回调 0 次 | 通过 |
| U14 | 旧 ANHRPGCharacter::ApplyDamage(float) 兼容 | 无盾：先置旧来源Dummy_Far、HP95 → `pawn.apply_damage(20)` 返回**20**、HP75、来源清空为 None；真实 Four 开盾后 HP100 → 调用返回**10**、HP90、来源 None（无递归、单次减伤） | 通过 |
| U15 | 旧 UNHRPGAttributeComponent::TakeDamage(float) 兼容 | 玩家护盾中 `attr.take_damage(20)`：旧来源Dummy_Near、HP95→85、返回**10**、来源清空；木桩 `near_attr.take_damage(20)`：旧来源玩家、HP95→75、返回**20**（原始核心）、来源清空；无递归 | 通过 |
| U16 | 空 DamageCauser 不沿用旧来源 | 真实 LMB 后木桩 HP80、来源=玩家；分发 Instigator=玩家、DamageCauser=None 施加5 → HP75、applied=5、来源 **None**；OnDamaged 回调内读取来源=**None** | 通过 |
| U17 | 护盾过期后恢复完整伤害 | U14 开盾后续测：护盾剩余 3.934s 时 active；等待到期后 active=false、reduction=0；旧 ApplyDamage(20) 返回**20**、HP100→80、来源 None | 通过 |
| U18 | 多种攻击交替不会重复扣血 | 真实输入序列 LMB→One→Two→Three：Dummy_Near HP **100→80→50→26→6**；OnDamaged **4 次**且每次来源=玩家；灵力100→20；CastCount 4,3,3,1（各+1）；无死亡；冷却启动正确；弹道/视觉残留0；护盾未激活；UI 同步通过 | 通过 |

- **测试驱动迭代说明（非产品缺陷）**：U 测试脚本首次执行出现 Python 属性名 `b_critical` 不存在（DamageInfo 不设置默认 false 字段即可）、事件回调参数个数错误（OnDamaged 需 2 参、OnDied 需 1 参）、结果结构布尔字段名应为 `applied` 而非 `b_applied` 等测试驱动问题；另 U03 初始夹具将 Dummy_Far 留在 (200,-600)，其与玩家 (-100,-700) 距离 316.23 < 环斩碰撞球半径280 + 木桩胶囊半径38=318，属于真实环斩范围命中（非产品重复扣血/非 bug），故按 T06 同样方式把该木桩移出范围后通过。以上仅修改自建测试脚本/夹具，**未因这些失败修改产品代码**；最终干净验证日志仅包含最终脚本的成功运行，无上述脚本错误。

### 7.1 关键数值与语义汇总结论

- 护盾 50% 目标：普通攻击 **20→10**、剑气斩 **30→15**、剑影环斩 **24→12**、御剑突进 **20→10**；无双重减伤（无 7.5/5/6），角色目标经分发器→`INHRPGDamageReceiver`→`ApplyCombatDamage` 一次修正→属性组件。
- 木桩：**20 / 30 / 24 / 20** 不变；走属性组件统一公式兜底，不受玩家护盾影响。
- 来源：成功伤害在 `OnDamaged`/`OnDied` 前更新/清空；U09/U10 回调内读到本次来源；空来源成功伤害清空旧来源（U14/U15/U16/U17），被拒/已死/无效目标不更新来源（U11/U12/U13）；`DamageCauser` 与 `Instigator` 分离记录（U08）。
- 旧接口：所有原 UFUNCTION 签名保留；`ApplyDamage` 带盾减伤、无盾 20、来源清空；`TakeDamage` 对玩家 Owner 走接收/护盾（20→10）、对木桩走最终核心（20），无递归；`ApplyCombatDamage`/Dummy 包装签名不变。

---

## 八、日志扫描结果（严格区分阶段）

- 归档日志：`Docs/Evidence/Task-2.7.0-B/pie-test-log.txt`（**最终构建后单独启动的干净编辑器进程**的完整日志，共 **3861 行**；非开发迭代日志；含蓝图加载检查与 4 次真实 PIE：StartPIE 行 2727/2897/3217/3424，StopPIE 行 2879/3199/3406/3667；首个 PIE 日志行 **2727**，最后 StopPIE 行 3667）。另有 `editor-startup-log.txt`（首次 StartPIE 之前的 2726 行摘录）与 `log-scan.json/.txt`。
- **编辑器启动阶段（首次 StartPIE 之前，行 <2727）**：
  - 错误匹配 **13 条**，全部为 `LogAutomationTest: Error: Condition failed`（行 1898–1910，引擎/编辑器启动自检输出，非项目代码/PIE 运行期；与历史 2.6.2.5 记录的启动自检同类）。
  - Warning 行 **3 条**：`LogTextureGraph: Warning`（与布局/资源反序列化相关）、MCP 许可提示 `LogModelContextProtocol: Warning`、`LogLayoutService: Warning`（布局版本）；均非项目运行错误。
- **PIE 运行期（首个 StartPIE 行 2727 至最后 StopPIE 行 3667，4 个 PIE 会话）**：
  - Error/Fatal/Assertion failed/Ensure condition failed/Unhandled Exception/Critical error：**全部 0**。
  - Warning 行：**0**。
  - `LogNineHeavensRPG: Error` = **0**、`LogNineHeavensRPG: Warning` = **0**（该模块日志共 566 行，均为正常 Log 级技能/攻击/木桩等记录）。
  - `LogPython: Error`/Traceback/RuntimeError = **0**；`LogPlayLevel: Error` = **0**；`LogBlueprint.*Error`/`Failed to compile` = **0**。
- **编辑器关闭阶段（最后 StopPIE 之后，>3667）**：Error **0**；Warning **2 条**，为 `LogHttp: Warning: [FHttpManager::Shutdown] Unbinding delegates for 1 outstanding Http Requests`（退出时取消未完成 HTTP 请求，行3852–3853），非 PIE 运行期/项目代码错误。
- **结论口径**：不笼统声称整个编辑器进程 0 错误；准确结论为——启动阶段有 13 条引擎自检 Error 与 3 条 Warning，**真实 PIE 运行期 Error/Warning/项目模块 Error/警告/Python 错误均为 0**，关闭阶段有 2 条 LogHttp Warning。
- 编译日志（UBT）本身无 `Error`；仅有插件依赖/编译器版本 2 条非阻塞告警（见第三节）。

---

## 九、未通过 / 未执行 / 部分通过 / 无法验证

| 分类 | 内容 |
|------|------|
| 未通过 | **无（0）**。A01–A10、T01–T18、U01–U18 全部通过；编译成功；蓝图检查通过。 |
| 未执行 | **本任务要求范围内无（0）**。未执行项仅限明确不在本阶段授权范围的 2.7.1、敌方 AI/寻路/仇恨/掉落/装备/技能树/新技能、Git 提交/推送、全量旧蓝图重编译/重定向/保存。 |
| 部分通过 | **无（0）**。U 测试驱动迭代中脚本问题已修正并在最终干净 PIE 全部重跑通过（见第七节说明），不将中间失败记作最终部分通过。 |
| 无法验证 / 残留范围 | ① **ControlRigBlueprint 3 个资产的 97 张内部 RigVM 图**：仍未有节点级验证（延续 B0，不写成已确认无引用）。② 引擎/插件外部资产、`ListGraphs` 未暴露图、运行时字符串路径/动态委托不在此次图节点/测试范围。③ 未调用 CompileBlueprint/Compile All 做全量蓝图编译诊断；以真实编辑器加载全部 20 个派生资产 `BS_UP_TO_DATE`、零 Blueprint 错误日志、PIE 正常运行与 CDO 检查作为兼容性验证依据。④ 未新增截图；本阶段无视觉资产改动，功能与 HUD 同步由真实 PIE JSON 断言及既有 T 截图证据覆盖，旧截图未覆盖。⑤ 直接由蓝图/脚本调用 `UNHRPGAttributeComponent::ApplyCombatDamage` 仍可绕过 Owner 角色护盾（既有公开 API 保留；B0 已确认已检蓝图无此调用；旧本地脚本如直接调用该属性入口仍属残留旁路）。 |

---

## 十、风险、行为变化与后续建议

1. **旧接口行为变化（符合任务要求）**：`ANHRPGCharacter::ApplyDamage` 无盾数值不变（20），带盾现在扣减为 10 并清空来源；`UNHRPGAttributeComponent::TakeDamage` 在玩家 Owner 上走接收/护盾（带盾 20→10），在木桩等非接收者 Owner 上保留原始核心（20）；两者成功应用但无来源时均清空旧来源；失败不更新。历史本地脚本 `Saved/Task22`/`Saved/Task24` 若重跑，在无盾场景数值不变，但带盾/来源语义可能不同（符合新规范）；本轮未修改旧脚本/旧蓝图；旧 UFUNCTION 签名全部保留、无 Deprecated/删除。
2. **分发器匿名来源语义**：`DamageInstigator`/`DamageCauser` 为 `nullptr` 允许用于旧接口/环境（成功清空来源）；非空但无效或等于 Target 的请求被拒绝（U11/U12 覆盖）。未来如需严格“无攻击者一律拒绝”，需另设环境伤害 API/策略，不在本阶段。
3. **新增公开适配层**：`UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor` 为薄 Blueprint/Python 入口，仅转发统一命名空间，不改变原接口；后续如需收窄蓝图暴露面可单独评估。
4. **阵营/敌方未实现**：本阶段仅校验非空攻击者/来源有效且非自身，不包含 Player/Enemy/Neutral 阵营过滤、AI、新敌方类；按 2.7.0-A 规划留待 2.7.1+。
5. **直调属性入口残留**：`AttributeComponent::ApplyCombatDamage` 仍为 `BlueprintCallable`，直接调用不经过角色覆写（既有公开签名按任务要求保留）；B0 已确认已检蓝图 0 调用；未来若希望彻底禁止旁路，可另行评估访问收窄或方案 C（护盾下沉），不在 2.7.0-B 范围。
6. **测试覆盖**：真实 PIE 验证了四条玩家攻击（含带盾角色目标与木桩）、直接分发 API、旧接口、事件回调来源、来源清空、无效参数/自身/死亡目标、护盾到期与交替攻击不重复；未执行多人/敌方 AI 集成/正式美术视觉逐帧审查/性能压测（不在本阶段范围）。未新增截图，无视觉回归投诉依据仅限既有 T 套件与 HUD 断言。
7. **旧报告/证据保护**：2.6.2.3–2.6.2.5 与 A/B0 报告、旧证据、旧测试脚本均未修改/覆盖；本任务证据独立存于 `Docs/Evidence/Task-2.7.0-B/`。
8. **下一步**：本阶段完成后停止；等待用户和技术验收顾问审核；未获批准不得自动进入 2.7.1 或敌方 AI 开发。

---

## 十一、证据归档清单（`Docs/Evidence/Task-2.7.0-B/`，31 个文件）

**编译与日志**
- `build.log`（最终 UBT 编译日志）
- `pie-test-log.txt`（最终干净编辑器完整日志，3861 行）
- `editor-startup-log.txt`（首次 StartPIE 前启动段摘录）
- `log-scan.json` / `log-scan.txt`（分类扫描结果）

**测试结果**
- `A01-A10-results.json`（10/10）
- `T01-T18-results.json`（18/18，含 T09 汇总）
- `U01-U18-results.json`（18/18）
- `Test-Summary.json`（编译/蓝图/测试/关键数值/日志汇总）
- `raw/A01-A10-stdout.txt`、`raw/U01-U18-stdout.txt`
- `raw/phase-a.json`、`raw/phase-b.json`、`raw/phase-c.json`、`raw/phase-d.json` 与对应 `raw/phase-*-stdout.txt`（8 个）
- `raw/bp-check-pre-stdout.txt`、`raw/bp-check-post-stdout.txt`、`raw/bp-load-check-pre.json`、`raw/bp-load-check-post.json`

**蓝图与基线/源码记录**
- `blueprint-load-check.json`（PIE 前后两轮加载/CDO/脏资产结果）
- `git-before.txt`、`git-after.txt`
- `source-diff.patch`（7 个 tracked 源码修改 diff；3 个新源码文件在工作区/见源码清单）

**可复现脚本副本**
- `scripts/u270b_test.py`（U01–U18 真实 PIE 脚本）
- `scripts/bp_check.py`（蓝图加载/CDO 检查）
- `scripts/run_clean_validation.ps1`（干净验证编排）
- `scripts/build_summary_270b.ps1`（T 汇总生成）

- 未新增截图；旧 2.6.2.5 截图/视觉证据保持原样。

---

## 十二、最终 Git 状态（报告写入后终检）

- 分支：`master`；HEAD：`43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`（**与开工前相同，未提交、未推送**）。
- **tracked 修改（7 个，均为本任务授权源码）**：`NHRPGCharacter.h/.cpp`、`NHRPGAttributeComponent.h/.cpp`、`NHRPGCombatComponent.cpp`、`NHRPGSkillComponent.cpp`、`NHRPGQiBladeProjectile.cpp`；`git diff --stat` = `7 files changed, 115 insertions(+), 27 deletions(-)`；无其他 tracked 文件修改（Content、Config、README、DevelopmentLog、Project-Master-Board、旧报告/证据均无 diff）。
- **未跟踪（共 37 个，均保留原样未暂存/未提交）**：
  - 前序报告 3 个：`Docs/Task-2.6.2-G1.2-Git-Archive-Report.md`、`Docs/Task-2.7.0-A-Architecture-Design-Report.md`、`Docs/Task-2.7.0-B0-Blueprint-Compatibility-Report.md`；
  - 新增产品源码 3 个：`Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h`、`Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h`、`Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp`；
  - 新增证据目录 `Docs/Evidence/Task-2.7.0-B/` 下 **30 个未跟踪文件**（目录磁盘共 31 个文件：其中 `build.log` 命中既有 `.gitignore:28:*.log` 被忽略，不计入 untracked，但已完整归档；其余 30 个为未跟踪；见第十一节）；
  - 本完成报告 1 个：`Docs/Task-2.7.0-B-Completion-Report.md`。
- staged 文件：**0**；删除文件：**0**；冲突文件：**0**；`git diff --cached --stat` 为空。
- 未执行 `git add`、`git commit`、`git push`、`git reset`、`git revert`、`git clean`、`git checkout`、`git restore`、`git stash` 等 Git 写操作；未删除/覆盖任何既有未跟踪报告；`Saved/Task27` 下自建测试脚本属于被忽略的本地测试驱动（不入 Git，不影响 tracked 状态）；`Saved/Logs` 等编辑器自动日志亦为忽略运行产物。
- `git-after.txt` 记录写入本报告后的完整 `git status --short -uall` 与未跟踪清单（该文件自身已计入 31 个证据文件/30 个未跟踪证据文件；终检确认上述 37 个未跟踪文件与 7 个 tracked 修改一致；`build.log` 为 ignored、未暂存未提交）。

---

## 十三、完成停止声明

- 已完成 2.7.0-B 全部授权实施、实际编译、蓝图加载/CDO 检查、A01–A10/T01–T18/U01–U18 真实 PIE 回归、日志扫描与独立证据归档；本报告为本任务正式完成报告。
- **未进入 2.7.1，未开始任何敌方 AI/寻路/仇恨/掉落/装备/技能树/新技能开发；未自动提交/推送；等待用户和技术验收顾问审核通过后再继续。**
