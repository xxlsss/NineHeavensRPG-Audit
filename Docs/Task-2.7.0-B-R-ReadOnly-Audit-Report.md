# 任务 2.7.0-B-R 源码与原始证据只读审计报告

> **审计性质：只读核验。** 本报告由 Agent 对任务 2.7.0-B 实施结果做静态源码审计与既有原始证据的一致性核验；未修改任何产品源码、配置、Blueprint、资产、测试脚本、既有报告或证据；未执行构建、未启动 UE 编辑器/PIE、未执行任何 Git 写操作（无 add/commit/push/reset/revert/clean/restore/checkout/stash）；未修复任何发现的问题。唯一新增文件为本报告 `Docs/Task-2.7.0-B-R-ReadOnly-Audit-Report.md`。

| 项目 | 内容 |
|------|------|
| 审计时间 | 2026-12-17 18:03 起（本机时间） |
| 分支 / HEAD | `master` / `43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`（开工前后一致；未提交） |
| 开工状态 | tracked 修改 7 个（均在 `Source/NineHeavensRPG/`）；staged=0、deleted=0、conflicts=0；未跟踪 37 个（三份既有未跟踪报告、2.7.0-B 完成报告、3 个新增源码文件、`Docs/Evidence/Task-2.7.0-B/` 下 30 个非忽略文件） |
| 源码代码审计结论 | 10 项重点审计全部通过（含明确记录的语义边界/残余风险）；未发现需要修改产品源码的缺陷 |
| 交付物完整性结论 | 9 项交付物路径均存在且可读；`source-diff.patch` 经核验**仅包含 7 个 tracked 修改文件、缺少 3 个新增 untracked 源码文件**，作为“完整源码差异”交付物存在缺口（发现 F-01）。本报告附录 A-2 以只读方式补全了三个新文件的 unified diff，附录 B 给出三个新文件完整内容，便于技术验收顾问独立复核；原 evidence 文件未被改动 |
| 建议 | 源码实现可接受并等待技术验收顾问复核；F-01 是否需要在 `Docs/Evidence/Task-2.7.0-B/source-diff.patch` 中补全，由用户/验收顾问决定并另行授权（本只读任务不修改证据）。未进入 2.7.1 或敌方 AI 开发 |

**证据等级约定**：`【源码实测】` = 本次读取当前工作区源码/头文件确认；`【产物实测】` = 本次读取/解析既有 evidence 文件确认；`【未验证】` = 受只读/不得重编译或 PIE 限制，需验收顾问另行复核。

---

## 一、审阅的源码与证据范围

- 源码：读取当前工作区全部 3 个新增源码文件及 7 个 tracked 修改文件的 diff；对照 `git show HEAD:<path>` 的原头文件声明；对 `Source/` 全部 `.h/.cpp` 做伤害相关调用点枚举。
- 证据：读取/解析 `Docs/Evidence/Task-2.7.0-B/` 下 `source-diff.patch`、`build.log`、`log-scan.json`、`git-before.txt`、`git-after.txt`、`A01-A10-results.json`、`T01-T18-results.json`、`U01-U18-results.json`，并与当前 `git diff -- Source`、当前 `git status` 对照。
- 本任务**不执行**构建、不启动 PIE、不重跑测试；原始测试的运行时有效性以既有原始 JSON/日志与 SHA256 一致性核验为准，未对产品重新做动态验证。

---

## 二、必须提供的交付物核验

> 路径均相对项目根 `[PROJECT_ROOT]\`；SHA256 为本次只读计算结果（UTC+8 2026-12-17）。

| # | 交付物 | 路径 | 大小（字节） | SHA256 | 核验结果 |
|---|--------|------|--------------|--------|----------|
| 1 | `source-diff.patch`（现有 evidence） | `Docs/Evidence/Task-2.7.0-B/source-diff.patch` | 14,680 | `2BCC813E90F9843BDEEF61A4D3A535BA05412DE6BF1CE398B796F137C7997390` | **不完整（F-01）**：与当前 `git diff -- Source` 内容一致，但仅含 7 个 tracked 修改文件；不含 3 个 untracked 新增源码文件。详见第四节 F-01；本报告附录 A/A-2 补全供审阅，原文件未改 |
| 2a | `NHRPGDamageReceiver.h` 完整内容 | `Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h` | 1,402 | `AEF0FCC22D33B0BF31F2829D570FD1DAE81F07DBA59DC5078A129E00372C26C5` | 存在、未跟踪；完整原文见附录 B-1 |
| 2b | `NHRPGDamageDispatch.h` 完整内容 | `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h` | 3,099 | `4DEBA5FF414BC8A4B216FA425639249100633D16B142E05C552BB8F23364CC38` | 存在、未跟踪；完整原文见附录 B-2 |
| 2c | `NHRPGDamageDispatch.cpp` 完整内容 | `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp` | 2,761 | `5B0B830CCB50B87767F68A2D6A17D840B2B81F00B25DC07C71B61C93E67E5C02` | 存在、未跟踪；完整原文见附录 B-3 |
| 3a | 原始测试结果 `A01-A10-results.json` | `Docs/Evidence/Task-2.7.0-B/A01-A10-results.json` | 34,824 | `521F8F14A37E31BAD1151821AA44D49E1B6EDD7F22FFE0BBC80415D1A4C6DBAB` | JSON 可解析；`status=completed`、`all_passed=true`；A01–A10 共 10 项全部 `passed=true`（详见第五节） |
| 3b | 原始测试结果 `T01-T18-results.json` | `Docs/Evidence/Task-2.7.0-B/T01-T18-results.json` | 440,190 | `FE16B4EC0C989AEAF8EDA2479248CDD242632FA9B389024B08C13A2BF1EB623E` | JSON 可解析；`status_summary.total=18, passed=18, failed=0, all_passed=true`；T09 按原规则汇总（详见第五节） |
| 3c | 原始测试结果 `U01-U18-results.json` | `Docs/Evidence/Task-2.7.0-B/U01-U18-results.json` | 58,869 | `90DAD87B30A600BDF77B161C23BA8076F2D0DAFDA456327646A98997ABE021EB` | JSON 可解析；`passed=18, failed=0`；U01–U18 逐项存在且 `passed=true`（详见第五节） |
| 4a | `build.log` | `Docs/Evidence/Task-2.7.0-B/build.log` | 6,240 | `05639C56D71915DE18993F322B02DC5E9E8B15CD811919DF2DE56C0D453E13F7` | 存在、可读；记录实际编译 9 actions、`Result: Succeeded`（详见第五节）；注意该文件命中既有 `.gitignore:28:*.log`，在 Git 中为 ignored（不是 tracked/untracked），但磁盘完整存在 |
| 4b | `log-scan.json` | `Docs/Evidence/Task-2.7.0-B/log-scan.json` | 10,256 | `738FA394F1B753CDB0DB99C6BA73CA9F5A6C79128CE6ABC330EEA115398E9900` | JSON 可解析；`total_lines=3861`、首个 PIE 行 2727、末个 StopPIE 行 3667；启动 Error 13（引擎自检）、PIE 运行期 Error 0/Warning 0、关闭阶段 Error 0/Warning 2（详见第五节） |
| 5a | `git-before.txt` | `Docs/Evidence/Task-2.7.0-B/git-before.txt` | 454 | `2934695342288FDC24E842BA11573D0F1E23497B4CCE8F24975416BBFFB4EEDA` | 记录开工前 `master`/`43d7bf4...`、仅 3 个旧未跟踪报告、diff 空、modified=0/staged=0 |
| 5b | `git-after.txt` | `Docs/Evidence/Task-2.7.0-B/git-after.txt` | 5,503 | `464485B74B70F8B01E8146C9E263B71F9BC7256B6A99D868D6E1D0E512B6D5C9` | 记录 2.7.0-B 完成报告后快照（2026-12-17 14:25:55）：`master`/`43d7bf4...`、7 modified、staged=0、deleted=0、conflicts=0、untracked=37、HEAD 不变。该快照早于本 B-R 报告；当前新增本报告后 untracked=38（其余一致，见第七节）；原文件未改 |

- 所有必需交付物**均实际存在于磁盘**；除 `source-diff.patch` 的完整性缺口 F-01 外，其他交付物内容与声明一致。
- 补充相关文件（非必需列表）：`blueprint-load-check.json` 24,765 字节 SHA256 `5E59C5028AE946306F880F11A251C2DAE0C25DEC9BB9E9335DAEA07F36677853`；`Docs/Task-2.7.0-B-Completion-Report.md` 38,730 字节 SHA256 `9A8FFED4A8049C75494A3D054AF0EE8AD319CDDF7B2178FEEED4D66384A44446`。

---

## 三、只读审计重点：10 项逐项核验

### A-01 分发器是否只执行一个伤害结算分支

- **审计项目**：统一分发入口的结算分支是否互斥、是否存在同一请求二次结算。
- **对应源码**：`Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp`：`NHRPGDamageDispatch::ApplyCombatDamageToActor`，第 15–57 行（校验 18–42；分支 44–56）；声明 `NHRPGDamageDispatch.h` 第 32–50 行。
- **实际代码证据**【源码实测】：
  - 第 18–21 行目标无效/待销毁直接 `return FNHRPGDamageResult()`。
  - 第 27–30 行非空无效 Instigator/Causer 直接返回；第 33–36 行非空 Instigator==Target 或 Causer==Target 直接返回。
  - 第 38–42 行取一次 `TargetAttributes`；若存在且 `IsDead()` 直接返回。
  - 第 45–48 行：`if (INHRPGDamageReceiver* Receiver = Cast<INHRPGDamageReceiver>(Target)) { return Receiver->ReceiveCombatDamage(...); }`
  - 第 51–54 行：仅当无接收分支命中后，`if (TargetAttributes) { return TargetAttributes->ApplyCombatDamage(Request.DamageInfo, Causer); }`
  - 第 56 行返回默认结果。
  - 分发器自身不调用 `ModifyIncomingDamage`，不计算倍率/公式；`UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor`（第 71–83 行）仅构造请求转调同一函数。
- **审计结论**：**通过**。命中接收接口时直接 return，绝不会落入属性组件分支；反之普通目标走属性组件后直接返回；无接收接口且无属性组件返回默认。单次调用至多一个结算分支。校验失败路径不产生扣血/事件/来源更新。
- **说明/边界**：分发器只处理“已经到达本入口的请求”；它不负责 AOE 候选循环去重（环斩/突进各自的 `TSet`/`AddIgnoredActor` 逻辑保持不变），也不做阵营过滤（不在 2.7.0-B 范围）。

### A-02 角色目标是否确实经过 `INHRPGDamageReceiver`

- **审计项目**：ANHRPGCharacter 是否实现接口并实际由分发器通过接口调用，且其受击修正被执行。
- **对应源码**：`Combat/NHRPGDamageReceiver.h`（接口 23–38 行）；`Characters/NHRPGCharacter.h` 第 41、98–101 行；`Characters/NHRPGCharacter.cpp` 第 111–115、117–130 行；`Combat/NHRPGDamageDispatch.cpp` 第 45–48 行。
- **实际代码证据**【源码实测】：
  - `NHRPGDamageReceiver.h` 第 23–38 行定义 `INHRPGDamageReceiver` 纯虚 `ReceiveCombatDamage(const FNHRPGDamageInfo&, AActor* DamageInstigator, AActor* DamageCauser) = 0`（第 34–37 行）。
  - `NHRPGCharacter.h` 第 41 行：`class ... ANHRPGCharacter : public ATP_ThirdPersonCharacter, public INHRPGDamageReceiver`；第 98–101 行声明 `virtual FNHRPGDamageResult ReceiveCombatDamage(...) override;`。
  - `NHRPGCharacter.cpp` 第 111–115 行：`ReceiveCombatDamage` 直接 `return ApplyCombatDamage(DamageInfo, DamageCauser);`；第 117–130 行 `ApplyCombatDamage` 复制 Info，若 `SkillComponent` 存在调用 `SkillComponent->ModifyIncomingDamage(ModifiedInfo)`（第 124–128 行），随后 `return AttributeComponent->ApplyCombatDamage(ModifiedInfo, DamageCauser);`（第 129 行）。
  - 分发器第 45–48 行通过 `Cast<INHRPGDamageReceiver>(Target)` 调用 `ReceiveCombatDamage`。
- **审计结论**：**通过**。原生 `ANHRPGCharacter`（含 `BP_ThirdPersonCharacter` 生成的 C++ 基类）实现接口；角色目标在分发器中命中接口分支，接收者确实执行护盾修正再进入属性组件。U01–U05 的带盾玩家类目标测试值（10/15/12/10、40→20）与源码链一致。
- **边界**：`ReceiveCombatDamage` 的 `DamageInstigator` 形参当前未在 `ANHRPGCharacter` 内使用（为未来威胁/阵营预留）；`DamageCauser` 被继续透传给属性组件。

### A-03 普通目标是否正确回退到属性组件

- **审计项目**：未实现角色接口的非角色目标（如训练木桩）是否走属性组件统一公式，且保持原有行为。
- **对应源码**：`NHRPGDamageDispatch.cpp` 第 50–54 行；`Characters/NHRPGTrainingDummy.h`（类声明未实现 `INHRPGDamageReceiver`）第 28–30 行；`Characters/NHRPGTrainingDummy.cpp` 第 209–212 行；`Components/NHRPGAttributeComponent.cpp` 第 102–143 行。
- **实际代码证据**【源码实测】：
  - 分发器第 50–54 行：未命中接收接口后 `if (TargetAttributes) return TargetAttributes->ApplyCombatDamage(Request.DamageInfo, Causer);`。
  - `ANHRPGTrainingDummy` 继承 `AActor`，头文件第 28–30 行 `UCLASS(Blueprintable) class ANHRPGTrainingDummy : public AActor`，无 `INHRPGDamageReceiver` 基类；C++ 构造挂载 `UNHRPGAttributeComponent`（文件第 35 行）。
  - `ANHRPGTrainingDummy::ApplyCombatDamage` 第 209–212 行仍只是 `AttributeComponent->ApplyCombatDamage(...)` 的转发，本次未修改该文件（`git status` 无 Dummy 改动）。
- **审计结论**：**通过**。对木桩等非角色目标，分发器回退到其 `UNHRPGAttributeComponent::ApplyCombatDamage` 统一公式，不要求木桩实现玩家接口；U06 真实 LMB/One/Two/Three 分别得到 20/30/24/20，A01–A10/T01–T18 既有木桩断言保持通过。
- **说明**：与 B0/2.7.0-A 记录一致，木桩自身的 `ApplyCombatDamage` 包装仍未被这些 C++ 攻击路径直接调用（分发器直接调其属性组件）；这是既有行为，未来若需要木桩覆写可另让其实现接收接口（D-04 扩展口）。

### A-04 `TakeDamage()` 是否存在递归或间接回环

- **审计项目**：公开旧 `UNHRPGAttributeComponent::TakeDamage(float)` 是否可能无限递归或经 Owner/分发器形成环。
- **对应源码**：`Components/NHRPGAttributeComponent.h` 第 150–151 行、`Components/NHRPGAttributeComponent.cpp` 第 38–65 行（`TakeDamage`）、第 67–100 行（`ApplyFinalDamageInternal`）、第 102–143 行（`ApplyCombatDamage`）；`Characters/NHRPGCharacter.cpp` 第 88–115、117–130 行；`Combat/NHRPGDamageDispatch.cpp` 第 15–57 行。
- **实际代码证据**【源码实测】：
  - `TakeDamage` 第 40–43 行：`Amount <= 0 || IsDead()` 返回 0。
  - 第 46–59 行：`if (AActor* OwnerActor = GetOwner()) if (INHRPGDamageReceiver* Receiver = Cast<INHRPGDamageReceiver>(OwnerActor)) { ... return Receiver->ReceiveCombatDamage(Info, nullptr, nullptr).AppliedDamage; }` —— 直接调用 Owner 接收逻辑，**未调用自身 TakeDamage**。
  - 第 62–64 行：Owner 非接收者或为空时 `return ApplyFinalDamageInternal(Amount, nullptr);` —— 直接到终态核心，不经过 ApplyCombatDamage/分发器。
  - `ANHRPGCharacter::ReceiveCombatDamage`（第 111–115 行）→ `ApplyCombatDamage`（第 117–130 行）→ `AttributeComponent->ApplyCombatDamage`（第 129 行）→ 属性组件 `ApplyCombatDamage`（第 102–143 行）→ `ApplyFinalDamageInternal`（第 136 行）；`ApplyFinalDamageInternal` 第 67–100 行内没有任何对 `TakeDamage`、`ApplyCombatDamage`、分发器或 `ReceiveCombatDamage` 的调用。
  - `ANHRPGCharacter::ApplyDamage`（第 88–109 行）→ 分发器 → 接口 → `ReceiveCombatDamage` → `ApplyCombatDamage` → 属性组件 → `ApplyFinalDamageInternal`；同样无回边。
  - 调用点全量枚举（`Source/` 全部 `.h/.cpp`）：`TakeDamage(` 仅有定义（`NHRPGAttributeComponent.cpp:38`）与头文件声明（`.h:151`）；属性组件内部只调用 `ApplyFinalDamageInternal`（第 64、136 行）；无 `ApplyFinalDamageInternal` 内回调；`ApplyCombatDamage(` 调用点仅 Character 第 129 行、Dummy 第 211 行、分发器第 53 行、属性组件自身定义；`ReceiveCombatDamage(` 调用点仅分发器第 47 行、`AttributeComponent::TakeDamage` 第 58 行及定义/声明。
- **审计结论**：**通过（当前代码无递归环）**。U15 在真实 PIE 中直接调用玩家 `attr.take_damage(20)`（护盾中返回 10、HP95→85、来源清空）及木桩 `near_attr.take_damage(20)`（返回 20、HP95→75、来源清空），未出现挂起/崩溃/重复扣血，与静态无环结论一致。
- **残余风险（未修复，仅记录）**：公开 `TakeDamage` 为 `BlueprintCallable`。若未来有新的 `INHRPGDamageReceiver` 实现者在其 `ReceiveCombatDamage` 内部反过来调用 Owner 的 `AttributeComponent->TakeDamage`/`ANHRPGCharacter::ApplyDamage`，当前没有显式重入保护标志，可能形成调用环；现有唯一接收者 `ANHRPGCharacter` 实现不回调 `TakeDamage`/分发器，故**当前无环**。`ANHRPGCharacter::ApplyDamage` 与 `ApplyFinalDamageInternal` 无此风险。

### A-05 `ApplyFinalDamageInternal()` 是否只承担最终扣血且不重复计算公式

- **审计项目**：私有核心是否只做钳制/扣血/来源/事件，是否重复乘算公式或护盾。
- **对应源码**：`NHRPGAttributeComponent.h` 第 227–231 行；`NHRPGAttributeComponent.cpp` 第 67–100 行、第 102–143 行、第 378–384 行（`ModifyIncomingDamage`）。
- **实际代码证据**【源码实测】：
  - `ApplyFinalDamageInternal` 声明为 `private`（`.h` 第 223–231 行）。实现第 69–72 行仅检查 `FinalDamage <= 0 || IsDead()`；第 74–75 行 `MaxHealth = max(0, MaxHealth); Health = Clamp(Health, 0, MaxHealth);`；第 77–83 行 `AppliedDamage = min(Health, FinalDamage)`、`Health = max(0, Health - AppliedDamage)`；第 87 行来源更新；第 89–97 行广播 `OnHealthChanged`、`OnDamaged`、死亡计数与 `OnDied`；第 99 行返回 `AppliedDamage`。
  - 该函数内部**没有** `BaseDamage * DamageMultiplier`、暴击、`Defense`、`Resistance`、`ModifyIncomingDamage` 或 `ShieldReduction` 的任何计算；没有调用其他伤害入口。
  - 公式仅存在于 `ApplyCombatDamage` 第 122–128 行（乘法→暴击→减 Defense→乘 1−Resistance）；护盾修正仅存在于 `ANHRPGCharacter::ApplyCombatDamage` 第 125–128 行调用 `ModifyIncomingDamage`（定义 `NHRPGSkillComponent.cpp` 第 378–384 行，仅 `IsShieldActive()` 时乘 `1−ShieldReduction`）。
- **审计结论**：**通过**。最终核心只做最终数值的钳制/扣血/来源/事件，不重复公式、不重复护盾。U05 40→20、U01–U04 10/15/12/10 与单次扣血结果与之相符。

### A-06 `LastDamageCauser` 是否在 `OnDamaged`、`OnDied` 广播前更新或清空

- **审计项目**：来源更新时机、失败/空来源语义、死亡事件读取当前击杀者。
- **对应源码**：`NHRPGAttributeComponent.cpp` 第 67–100 行（核心）、第 102–143 行（`ApplyCombatDamage`）；`NHRPGAttributeComponent.h` 第 161–166 行 `GetLastDamageCauser`。
- **实际代码证据**【源码实测】：
  - 第 77–83 行先判定 `AppliedDamage > 0` 并扣血；若 `FinalDamage <= 0`/死亡/`AppliedDamage <= 0` 在第 69–72 或 78–81 行提前返回，**不触碰** `LastDamageCauser`。
  - 第 85–87 行：`// 仅真正成功应用的伤害才更新来源；必须在 OnHealthChanged/OnDamaged/OnDied 广播之前完成。` / `LastDamageCauser = IsValid(InDamageCauser) ? InDamageCauser : nullptr;`
  - 第 89–97 行依次 `OnHealthChanged.Broadcast`、`OnDamaged.Broadcast(AppliedDamage, Health)`、若 `Health <= 0.f` 则 `++DiedEventCount; OnDied.Broadcast(this);`。来源赋值行（87）严格位于以上广播之前。
  - 第 102–143 行 `ApplyCombatDamage` 中，提前返回（死亡/BaseDamage<=0/最终伤害过小，第 116–119、130–133 行）不更新来源；调用最终核心（第 136 行）后第 137–142 行仅填写结果字段，**不再有事件后的 `LastDamageCauser` 赋值**（`git diff` 显示原 L108–112 赋值已移除）。
  - 空/失效来源：直接指向核心时，`IsValid(InDamageCauser)` 为假即写 `nullptr`；U16 观测成功伤害后来源为 None 且 `OnDamaged` 回调内读取 None；U14/U15/U17 旧接口成功伤害后来源为 None。`ApplyDamage`/`TakeDamage` 成功路径均传 `nullptr` 来源（Character.cpp 第 106–107 行；AttributeComponent.cpp 第 58、64 行）。
  - `ApplyDamage`/`TakeDamage`/`ApplyCombatDamage` 的入口提前返回（Amount/BaseDamage<=0、已死、目标无效）均在核心之前，不更新来源；U11/U12/U13 验证无效/已死请求后来源未改变、无新事件。
  - `GetLastDamageCauser()` 只读取 `LastDamageCauser.Get()`；无其他赋值点（全量 grep `LastDamageCauser =` 仅在核心第 87 行；声明在 `.h:234`）。
- **审计结论**：**通过（源码层静态确认；U09/U10/U14/U15/U16/U17 原始 PIE JSON 佐证）**。成功伤害来源在 `OnHealthChanged`/`OnDamaged`/`OnDied` 之前写入；空来源成功伤害清空旧来源；拒绝/无效/零伤害/已死请求不更新来源；致死攻击的 `OnDied` 读取到本次击杀者。
- **说明**：`OnHealthChanged` 也在来源更新之后（要求仅强制 OnDamaged/OnDied，本实现同时保证健康事件读取一致）。`ApplyCombatDamage` 直接传非空但失效 `DamageCauser` 时（不经分发器）核心仍会扣血并将来源写 `nullptr`；经分发器时非空失效指针会被 A-01 校验提前拒绝。这两种路径的失效来源处理差异属语义边界，记录于 O-02。

### A-07 普攻、剑气斩、剑影环斩、御剑突进是否全部经过统一入口

- **审计项目**：四条玩家攻击路径的最终结算是否都调用统一分发入口，且未保留旧直调分支。
- **对应源码/证据**：
  - 普通攻击：`Combat/NHRPGCombatComponent.cpp` `ResolveBasicAttack` 第 208–215 行。
  - 剑气斩：`Skills/NHRPGQiBladeProjectile.cpp` `ResolveHit` 第 140–168 行（调用在 158–164）。
  - 剑影环斩：`Skills/NHRPGSkillExecutors.cpp` `FBladeRingExecutor::Execute` 第 131 行调用 `Component.ApplySkillDamageToActor`；`Skills/NHRPGSkillComponent.cpp` `ApplySkillDamageToActor` 第 297–321 行（调用在 315–320）。
  - 御剑突进：`Skills/NHRPGSkillExecutors.cpp` `FQiDashExecutor::Execute` 第 251 行调用 `Component.ApplySkillDamageToActor`；同一 `ApplySkillDamageToActor` 第 320 行调分发器。
- **实际代码证据**【源码实测】：
  - `NHRPGCombatComponent.cpp` 第 208–215 行：构造 `FNHRPGDamageDispatchRequest`（Target=HitActor、Info=BuildDamageInfo()、Instigator=GetOwner()、Causer=GetOwner()）并调用 `LastDamageResult = NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);`；无对 `TargetAttributes->ApplyCombatDamage` 的直接调用（全量 grep `->ApplyCombatDamage(` 仅在 Character 第129、Dummy 第211、Dispatch 第53）。
  - `NHRPGQiBladeProjectile.cpp` 第 158–164 行：构造请求（Target=HitActor、Info=剑气请求、Instigator=Causer、Causer=Causer=`InstigatorActor.Get()`）并调用分发器；原 `Cast<ANHRPGCharacter>` 分支已删除（`git diff` 可见），文件不再包含 `Characters/NHRPGCharacter.h`。
  - `NHRPGSkillComponent.cpp` 第 315–320 行：构造请求（Target=TargetActor、Info=技能请求、Instigator=GetOwner()、Causer=GetOwner()）并 `return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);`；`FBladeRingExecutor` 第 131 行与 `FQiDashExecutor` 第 251 行都调用这个 `ApplySkillDamageToActor`；`FQiShieldExecutor`（第 280–314 行）只调用 `ActivateShield` 与生成 ShieldAura，不造成伤害。
  - `NHRPGPlayerController.cpp` 第 221/244 行仅调用 `CombatComp->TryBasicAttack()` / `SkillComp->TryCastSkill(SlotIndex)`；`TryBasicAttack` 内部仅调用 `ResolveBasicAttack()`（第 125 行）；`TryCastSkill` 通过执行器工厂分派 4 种技能形态；`NHRPGSkillExecutors.cpp` 工厂仅 `QiBladeLine/BladeRing/QiDash/QiShield`（第 323–331 行）。
- **审计结论**：**通过**。四条玩家攻击路径最终均通过唯一 `NHRPGDamageDispatch::ApplyCombatDamageToActor`；剑气护体不造成伤害、保持原逻辑。

### A-08 护盾是否只应用一次

- **审计项目**：剑气护体 50% 修正是否只对角色目标应用一次。分发器与最终核心是否重复修正。
- **对应源码**：`Characters/NHRPGCharacter.cpp` 第 111–130 行；`Skills/NHRPGSkillComponent.cpp` 第 378–384 行；`Combat/NHRPGDamageDispatch.cpp` 第 15–57 行；`Components/NHRPGAttributeComponent.cpp` 第 67–143 行。
- **实际代码证据**【源码实测】：
  - `ModifyIncomingDamage` 全量调用点：仅 `NHRPGCharacter.cpp:127` 一处（`SkillComponent->ModifyIncomingDamage(ModifiedInfo)`），定义在 `SkillComponent.cpp:378–384`，当 `IsShieldActive()` 为真时将 `DamageMultiplier *= clamp(1−ShieldReduction,0,1)`；50% 护盾即乘 0.5。
  - `ANHRPGCharacter::ReceiveCombatDamage` 仅调用 `ApplyCombatDamage` 一次（第114行）；`ApplyCombatDamage` 复制一次 Info、调用一次 `ModifyIncomingDamage`（第124–128行）、调用一次 `AttributeComponent->ApplyCombatDamage`（第129行）。
  - 分发器没有对 `SkillComponent` 的任何调用或对 `DamageInfo` 的修改（第15–57行仅校验/分支/透传）；`AttributeComponent::ApplyFinalDamageInternal` 没有护盾/倍率运算（A-05）；`ApplyCombatDamage` 公式使用已被角色修正的 `ModifiedInfo.DamageMultiplier` 一次（第122行）。
- **审计结论**：**通过**。角色目标护盾只在 `ANHRPGCharacter::ApplyCombatDamage` 中修正一次；不会在分发器或属性组件重复乘算。U01–U05 的实测（10/15/12/10、40→20）与源码一致，未出现 7.5/5/6/10（双倍减伤）结果；U17 到期后恢复 20。

### A-09 旧 `BlueprintCallable` 接口签名是否完整保留

- **审计项目**：五种旧接口的访问性、UFUNCTION 标记、参数类型/顺序/默认值、返回类型是否与 HEAD 完全一致；Dummy 包装是否未改。
- **对应源码**：`NHRPGCharacter.h` 第 90–95 行；`NHRPGAttributeComponent.h` 第 150–159 行；`NHRPGTrainingDummy.h` 第 72–73 行；`NHRPGTrainingDummy.cpp` 第 209–212 行。
- **实际代码证据**【源码实测，与 `git show HEAD:<path>` 对照】：
  - `ANHRPGCharacter::ApplyDamage`：HEAD 与当前均 `UFUNCTION(BlueprintCallable, Category="Combat")` + `float ApplyDamage(float Amount);`（Character.h 当前第90–91行）；仅实现体改变；`git diff` 未触及该 UFUNCTION 行。
  - `ANHRPGCharacter::ApplyCombatDamage`：HEAD 与当前均 `UFUNCTION(BlueprintCallable, Category="Combat")` + `FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);`（第94–95行）；未改。
  - `UNHRPGAttributeComponent::TakeDamage`：HEAD 与当前均 `UFUNCTION(BlueprintCallable, Category="Attributes|Resource")` + `float TakeDamage(float Amount);`（Attr.h 当前第150–151行）；未改签名。
  - `UNHRPGAttributeComponent::ApplyCombatDamage`：HEAD 与当前均 `UFUNCTION(BlueprintCallable, Category="Combat|Damage")` + `FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);`（第158–159行）；未改签名。
  - `ANHRPGTrainingDummy::ApplyCombatDamage`：文件未被修改；第72–73行 `UFUNCTION(BlueprintCallable, Category="Combat")` + `FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);`（与 HEAD 相同）。
  - 头文件 diff 只包含：Character 增加 `#include "Combat/NHRPGDamageReceiver.h"`、继承列表追加 `public INHRPGDamageReceiver`、新增非 UFUNCTION 虚函数 `ReceiveCombatDamage`；Attr 头仅注释与新增 `private float ApplyFinalDamageInternal(...)`；未改任何现有 UFUNCTION 标记/签名；未新增/删除原接口。
  - 全量源码 diff 中未见 `Deprecated` 标记或删除 `UFUNCTION`；Dummy、SkillComponent.h、QiBlade.h 无修改。
- **审计结论**：**通过**。五个旧接口的 `BlueprintCallable` 签名完整保留；`GetLastDamageCauser` 仍为 `BlueprintPure` 且返回类型不变（仅注释更新）；`ApplySkillDamageToActor`/`ModifyIncomingDamage` 非 UFUNCTION 签名未变。新增 `UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor` 是新增 BlueprintCallable 入口（不替换/不改旧接口），记录为新增 API（O-03）。
- **边界**：B-R 无编辑器/PIE，不重新验证蓝图编译器/资产加载；B0 既有静态审计与 2.7.0-B 报告记录的蓝图加载/CDO 结果作为背景，本次仅核验声明的文本/哈希/报告一致性。

### A-10 是否存在其他未迁移的玩家攻击路径

- **审计项目**：除四条已迁移路径外是否还有其他可造成玩家伤害的代码入口（攻击执行器/直接属性调用/蓝图函数库等）。
- **检查方法**：对 `Source/` 全部 `.h/.cpp` 枚举 `TryBasicAttack(`、`TryCastSkill(`、`ResolveBasicAttack(`、`ApplySkillDamageToActor(`、`ResolveHit(`、`ApplyCombatDamageToActor(`、`DispatchCombatDamageToActor(`、`ApplyCombatDamage(`、`TakeDamage(`、`ApplyDamage(`、`ModifyIncomingDamage(`、`FNHRPGDamageInfo` 出现点；读取 `NHRPGPlayerController.cpp`、`NHRPGSkillExecutors.cpp`、`NHRPGSkillTypes.h`、`NHRPGSkillComponent.cpp`、`NHRPGCombatComponent.cpp`、`NHRPGQiBladeProjectile.cpp`、`NHRPGAttributeComponent.cpp`、`NHRPGCharacter.cpp`、`NHRPGTrainingDummy.cpp`。
- **实际证据**【源码实测】：
  - 伤害请求 `FNHRPGDamageInfo` 由四条路径构造：`NHRPGCombatComponent::BuildDamageInfo`（第68–78行，经 ResolveBasicAttack 第209–215行分发）；`NHRPGQiBladeProjectile::ResolveHit`（第150–164行分发）；`NHRPGSkillComponent::ApplySkillDamageToActor`（第308–320行分发，被 `FBladeRingExecutor` 第131行与 `FQiDashExecutor` 第251行共用）；另有旧接口/兼容路径：`ANHRPGCharacter::ApplyDamage`（第95–108行经分发器）、`ANHRPGCharacter::ApplyCombatDamage`（复制/护盾，不改请求字段）、`ANHRPGAttributeComponent::TakeDamage`（第50–58行接收者路由）、`ANHRPGCharacter::ReceiveCombatDamage`（转发）、`UNHRPGAttributeComponent::ApplyCombatDamage`（公式入口）、`ANHRPGTrainingDummy::ApplyCombatDamage`（转发），无其他攻击执行器。
  - 技能工厂（`NHRPGSkillExecutors.cpp` 第323–331行）只创建 `QiBladeLine`、`BladeRing`、`QiDash`、`QiShield`；`QiShield` 执行器（第280–314行）仅激活护盾/生成视觉，不构造伤害请求、不调用伤害入口。
  - `NHRPGPlayerController` 输入只有 `TryBasicAttack()`（第221行）与 `TryCastSkill(SlotIndex)`（第244行），未直接调用属性组件或角色 `ApplyCombatDamage`。
  - 直接调用 `->ApplyCombatDamage(`/`.ApplyCombatDamage(` 仅 3 处：`NHRPGCharacter.cpp:129`（角色接收者内部→属性组件，必经护盾）、`NHRPGTrainingDummy.cpp:211`（木桩旧包装，非玩家攻击路径）、`NHRPGDamageDispatch.cpp:53`（统一分发器普通目标分支）；无其他攻击绕过分发器直调属性组件。
  - `NHRPGSkillEffectActor`（技能占位视觉）无伤害逻辑/无碰撞（2.7.0-A 已审，本次未发现改动；文件不在 diff 中）。
- **审计结论**：**通过（当前 C++ 源码范围）**。所有玩家攻击入口（普攻、剑气斩、剑影环斩、御剑突进）都经过统一分发；护体不造成伤害。未发现其他未迁移的 C++ 玩家攻击路径。
- **范围限制**：本结论是当前 `Source/` 全部 C++ 文件静态枚举；未在 B-R 重复 B0 的 264/资产蓝图图节点审计，也未覆盖 ControlRig 3 个资产的 97 张 RigVM 图、引擎/插件外部资产、运行时字符串/动态脚本；B0 报告已记录已检 17 个标准 Blueprint 类资产 64 图/452 节点中五种旧接口/事件/来源引用为 0，但该结论不扩展到上述未验证范围。**唯一 Blueprint/Python 可调用的额外入口**是新增的 `UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor`（统一命名空间薄适配），以及既有公开的 `ANHRPGCharacter::ApplyCombatDamage`、`UNHRPGAttributeComponent::ApplyCombatDamage`、`TakeDamage`、`ApplyDamage`、木桩包装；其中直接调用 `UNHRPGAttributeComponent::ApplyCombatDamage` 仍可绕过角色 Owner 护盾（既有公开 API，B0 已确认已检蓝图无调用；见 O-02）。该类旧/直调 API 不属于玩家攻击路径，但属于兼容性残余风险。

---

## 四、发现、语义边界与残余风险（只记录，不修复）

### F-01（证据完整性）现有 `source-diff.patch` 不完整，缺少 3 个新增源码文件

- **位置**：`Docs/Evidence/Task-2.7.0-B/source-diff.patch`。
- **实测**：文件 14,680 字节，SHA256 `2BCC813E90F9843BDEEF61A4D3A535BA05412DE6BF1CE398B796F137C7997390`；`diff --git` 仅 7 个路径（`NHRPGCharacter.cpp/.h`、`NHRPGCombatComponent.cpp`、`NHRPGAttributeComponent.cpp/.h`、`NHRPGQiBladeProjectile.cpp`、`NHRPGSkillComponent.cpp`）；与当前 `git diff -- Source` 逐字一致（忽略换行差异）；不包含 `NHRPGDamageReceiver.h`、`NHRPGDamageDispatch.h`、`NHRPGDamageDispatch.cpp`。原因：这三个文件是未跟踪的 `??` 新文件，`git diff` 默认不显示 untracked；2.7.0-B 完成报告也注明该 patch 只含 tracked 修改（尽管同时说明 3 个新文件在工作区）。因此它**不满足本任务“完整的 source-diff.patch”交付要求**。
- **处理**：按本任务只读保护，**未修改**原 `source-diff.patch` 或任何 evidence。为便于独立复核，本报告附录 A 原样呈现现有 patch，附录 A-2 以只读方式生成并呈现三个新增文件的 unified diff（新文件/新增行），附录 B 给出三个新文件完整原文；合并后可获得全部 10 个源文件的完整差异视角。
- **建议**：验收顾问确认是否接受“报告内补全”；若要求 evidence 目录中的 `source-diff.patch` 本身完整，需另行授权补全（需同时处理 `source-diff.patch` 被 Git 跟踪/未跟踪状态与实际内容，不在本只读任务内执行）。

### O-01（语义边界）分发器将 `nullptr` 攻击者/来源视为“匿名/无来源”而非“无效攻击者”拒绝

- **位置**：`NHRPGDamageDispatch.cpp` 第 26–36 行（`IsInvalidNonNullActor` 只拒绝非空无效；self 检查仅在指针非空时）；`NHRPGCharacter.cpp` 第 106–107 行（旧 ApplyDamage 传 null/null）；`NHRPGAttributeComponent.cpp` 第 58、64 行（旧 TakeDamage 传 null 来源）。
- **说明**：`nullptr` 的 `DamageInstigator`/`DamageCauser` 被明确允许用于旧接口/环境路径；成功伤害会清空来源。因此直接调用 `UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor(Target, Info, None, None)` 会被视为匿名成功伤害（例如对玩家造成基础伤害），而非“无效攻击者拒绝”。U11 实测的是非空自我攻击与已销毁 Actor（均被拒绝）；U14/U15/U16/U17 依赖空来源语义。若验收标准把“缺少攻击者”定义为必须拒绝，则该点需另行评审/修改分发器 API（例如区分环境伤害策略）；当前实现与本阶段兼容旧接口的设计一致，**未修复**。

### O-02（既有 API 残余）直接调用 `UNHRPGAttributeComponent::ApplyCombatDamage` 仍绕过角色 Owner 护盾

- **位置**：`NHRPGAttributeComponent.cpp` 第 102–143 行（公开 `BlueprintCallable`）；调用点包括 `NHRPGCharacter.cpp:129`、`NHRPGTrainingDummy.cpp:211`、`NHRPGDamageDispatch.cpp:53`、旧脚本/Blueprint 可直接调用。
- **说明**：本次按任务要求保留该既有公开签名，未改变其 Owner 路由；对玩家 Owner 直接调属性组件 `ApplyCombatDamage` 会执行公式但不经过 `ANHRPGCharacter::ApplyCombatDamage` 的护盾修正；调用 `TakeDamage` 则已路由到 Owner 接收者（护盾生效）。`ApplyDamage` 经分发器也护盾生效。B0 已确认已检蓝图无旧接口调用；旧脚本 `apply_combat_damage` 夹具直接调角色入口（护盾生效），若直接调属性组件仍属未收口旁路（既有 D-04/方案 C 范围）。另：直接经属性组件 `ApplyCombatDamage` 传非空但失效 `DamageCauser` 时核心会扣血并把来源写 `nullptr`；而经分发器时非空失效指针被提前拒绝（U11/U12 语义）。两者差异见 A-01/A-06，记录不改。

### O-03（新增 API）薄适配层是新的 `BlueprintCallable`

- **位置**：`NHRPGDamageDispatch.h` 第 57–70 行、`NHRPGDamageDispatch.cpp` 第 71–83 行。
- **说明**：`UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor` 仅转发统一入口，用于 PIE 自动化测试/未来蓝图；不改变旧接口，但属于新增公开 API。未发现其对现有签名/兼容造成破坏；B-R 未重跑蓝图编译，2.7.0-B 已有全 20 蓝图 Up To Date/无错误日志证据。

### O-04（未验证范围）ControlRig 97 图、未暴露图、引擎/插件资产与运行时动态路径仍未验证

- `Docs/Task-2.7.0-B0-Blueprint-Compatibility-Report.md` 记录的 3 个 ControlRigBlueprint（94+2+1=97 张 RigVM 图）节点级未验证；本 B-R 未启动编辑器/PIE，**不改变**该未验证状态；`source-diff.patch` 与蓝图/资产兼容性未在本任务重跑，仅引用既有证据。运行时直接经反射/控制台/脚本触发路径不在静态源码调用点穷尽范围，但当前 `Source/` 的静态枚举未发现其他 C++ 玩家攻击入口。

---

## 五、原始测试结果、构建与日志证据核验（只读解析，不重跑）

### 5.1 A01–A10

- 文件：`Docs/Evidence/Task-2.7.0-B/A01-A10-results.json`（34,824 字节，SHA256 见第二节）。
- 解析结果：`status=completed`、`all_passed=true`；`tests` 键为 `A01,A02,A03,A04,A05,A06,A07,A08,A09,A10`，全部 `passed=true`（10/10）。
- 与源码核验的关联：A01/A07 QiBlade 木桩 30/来源；A02–A04 角色目标 30/护盾 15/到期 30；A05/A06 死亡木桩/死亡事件单次；A08 LMB 木桩 20；A09 环斩 24/突进 20；A10 原始静态审计项为旧脚本自带。原始文件未重写；本次仅核验 JSON 内容/散列。

### 5.2 T01–T18

- 文件：`Docs/Evidence/Task-2.7.0-B/T01-T18-results.json`（440,190 字节，SHA256 见第二节）。
- 解析结果：`status_summary.total=18`、`passed=18`、`failed=0`、`all_passed=true`；`tests` 完整包含 `T01–T18`（18 项）；T09 为按既有 2.6.2.5 规则的汇总项（`checks` 来自 Phase A `mana_checks`），T09 `status=passed`。
- 文件内含原阶段原始测试数据与断言；本次只读确认 JSON 合法、状态一致；未重新执行 PIE。

### 5.3 U01–U18

- 文件：`Docs/Evidence/Task-2.7.0-B/U01-U18-results.json`（58,869 字节，SHA256 见第二节）。
- 解析结果：`passed=18`、`failed=0`；`test_names` 为 `U01..U18` 全覆盖，每项 `passed=true`。
- 与本次重点条目对应：U01–U04 四攻击路径带盾角色目标实测 10/15/12/10；U05 40→20；U06 木桩 20/30/24/20；U07 单次 20/OnDamaged 1 次；U08 Causer=Dummy_Far（Instigator=玩家）；U09 OnDamaged 内来源=玩家；U10 OnDied 内来源=玩家（旧来源 Dummy_Far）；U11 自身 Instigator/Causer 与已销毁 Instigator 均拒绝且 HP/来源不变；U12 None/无属性组件目标拒绝且无伤害；U13 已死目标拒绝且无新事件；U14 旧 ApplyDamage 无盾 20/护盾 10/来源清空；U15 旧 TakeDamage 玩家 10/木桩 20/来源清空；U16 空 Causer 成功伤害清空并事件内 None；U17 护盾到期后 20；U18 真实交替攻击 HP 100→80→50→26→6、OnDamaged 4 次。原始 JSON 中完整保留输入/结果/目标快照字段；本次只读未改动。
- 说明：B-R 未重跑以上测试，因此“通过”是对既有原始证据的一致性核验（`【产物实测】`），不是本次新执行的动态测试；真实 PIE 执行证据来自 2.7.0-B 归档日志/JSON。

### 5.4 编译与日志

- `build.log`（6,240 字节）：本次只读解析；包含 `Invalidating makefile ... (UHT files changed)`、9 actions（`[1/9] Compile NHRPGDamageDispatch.cpp`、`[2/9] Compile NHRPGQiBladeProjectile.cpp`、`[3/9] Compile NHRPGCharacter.cpp`、`[4/9] Compile NHRPGSkillComponent.cpp`、`[5/9] Compile NHRPGCombatComponent.cpp`、`[6/9] Compile Module.NineHeavensRPG.cpp`、Link lib/DLL、WriteMetadata）、`Total time ... 11.46 seconds`、`Result: Succeeded`；仅有 Fab 插件依赖/Visual Studio 版本两条非阻塞 Warning。未在本次重新编译，原日志文件未改。
- `log-scan.json`（10,256 字节）：`total_lines=3861`、`first_pie_start_line=2727`、`last_pie_stop_line=3667`、`pie_sessions_started=4`、`pie_sessions_stopped=4`；`startup_before_first_pie.error_matches=13`（LogAutomationTest Condition failed，引擎启动自检）、`pie_runtime.error_matches=0`、`pie_runtime.warnings=0`、`editor_shutdown_after_last_stop_pie.error_matches=0`、`editor_shutdown_after_last_stop_pie.warnings=2`（LogHttp shutdown）；`LogNineHeavensRPG Error=0`、`Warning=0`。与 2.7.0-B 完成报告口径一致。本次未读原始 3861 行日志重扫（`pie-test-log.txt` 存在于证据目录；本任务禁止 PIE/重新执行），仅解析 `log-scan.json` 并核验其散列/声明。

### 5.5 Git 留档

- `git-before.txt`（454 字节）：记录开工前 `branch=master`、`HEAD=43d7bf4...`、`git status --short` 仅三份旧未跟踪报告、diff/cached 为空、modified=0/staged=0/untracked=3。
- `git-after.txt`（5,503 字节）：记录 2026-12-17 14:25:55（2.7.0-B 完成报告写入后）`branch=master`、`HEAD=43d7bf4...`、modified=7、staged=0、deleted=0、conflicts=0、untracked=37（其中 `build.log` 因 `.gitignore:28:*.log` 被忽略不计入；证据目录磁盘 31 文件/未跟踪 30）。它与当前开工状态除本 B-R 报告外一致；本报告为唯一新增文件，故写入后当前 untracked 变为 38（详见第七节），原 `git-after.txt` 作为历史快照未修改。

---

## 六、无法验证的项目及原因

| 无法验证/未重新验证项 | 原因 | 可复核依据/说明 |
|------------------------|------|-----------------|
| 重新编译/构建结果、实际可执行二进制是否与源码完全对应 | 本任务禁止重新编译、严格只读 | 仅有既有 `build.log`：记录 9 actions、Succeeded；本次核验日志存在/散列/关键行，不重新执行 UBT |
| 重新启动 UE 编辑器/PIE 重跑 A/T/U、运行时稳定性 | 本任务禁止启动 PIE | 既有原始 JSON/日志显示 2.7.0-B 通过；本次只读解析 JSON 与 `log-scan.json`，不重新执行 |
| 蓝图二进制图节点、运行期反射/控制台/外部脚本调用 | B-R 未重跑编辑器；B0 仅覆盖 17 个标准蓝图类资产 64 图/452 节点 | 引用 B0 报告结论；ControlRig 3 个资产 97 图仍未验证；本次未声称全项目蓝图绝对无引用 |
| ControlRigBlueprint 97 张 RigVM 图内部节点 | 工具 API 不支持节点枚举（B0 已记录） | 保持为未验证范围，不写成无引用 |
| 引擎/插件内容资源（`/Engine`、`/Plugins`） | 不在项目 `Content/` `/Game` 审计范围 | 不纳入结论 |
| 既有原始测试 JSON 的运行时真实性（是否真 PIE/是否被伪造） | 只读核验无法重放历史运行；只能核验 JSON 自洽与摘要/日志/报告一致 | 本次检查了键名、计数、passed、SHA256；原始 PIE 日志在证据目录；如需重新确认需另行授权运行 |
| 未来任意第三方 `INHRPGDamageReceiver` 实现是否会从 `ReceiveCombatDamage` 反向调用 `TakeDamage` 导致递归 | 当前源码仅有一个接收者 `ANHRPGCharacter`，静态无环；无重入保护 | 记录为未来扩展风险（A-04），非当前缺陷 |
| `source-diff.patch` 作为单一文件是否完整 | 既有 evidence 文件不含 3 个 untracked 新文件；本任务禁止修改证据 | 已记录 F-01；报告附录 A/A-2/B 补全；需另行授权修改 evidence 才可让原文件本身完整 |

---

## 七、最终只读 Git 状态（本报告写入后）

- 分支：`master`；HEAD：`43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`（未变；无提交、无推送）。
- Tracked 修改：**7 个**（`NHRPGCharacter.h/.cpp`、`NHRPGAttributeComponent.h/.cpp`、`NHRPGCombatComponent.cpp`、`NHRPGSkillComponent.cpp`、`NHRPGQiBladeProjectile.cpp`）；`git diff --stat` = `7 files changed, 115 insertions(+), 27 deletions(-)`。
- Staged：**0**；删除：**0**；冲突：**0**。
- 未跟踪：开工前 37 个 + 本报告 1 个 = **38 个**（其中 3 个旧报告、`Task-2.7.0-B-Completion-Report.md`、3 个新增源码文件、`Docs/Evidence/Task-2.7.0-B/` 下 30 个非忽略文件、本 `Task-2.7.0-B-R-ReadOnly-Audit-Report.md`；`build.log` 为 disk 证据但被 `.gitignore` 忽略）。
- 本 B-R 仅新增本报告；未修改/删除/覆盖任何既有源码、配置、蓝图、资产、测试脚本、旧报告、旧证据；未执行 Git 写操作、未编译、未启动 PIE。

---

## 八、审计结论与建议

1. **代码实现审计：通过。** 分发器单分支互斥；角色目标经 `INHRPGDamageReceiver` 且护盾只修正一次；普通目标回退属性组件统一公式；`TakeDamage` 当前无递归环；`ApplyFinalDamageInternal` 仅最终扣血/来源/事件、不重复公式；来源在 `OnDamaged`/`OnDied` 前更新/清空；四条玩家攻击全部经统一入口；旧五接口 `BlueprintCallable` 签名完整保留；当前 C++ 源码未发现其他未迁移玩家攻击路径。
2. **证据交付：有条件通过，存在 F-01。** 现有 `source-diff.patch` 只覆盖 7 个 tracked 修改文件，缺 3 个新增 untracked 源码文件；本报告附录 A-2/B 已提供只读补全的完整源码差异与完整新文件内容。其余必需证据文件存在且散列/解析一致（A 10/10、T 18/18、U 18/18，build Succeeded，log-scan 与报告口径吻合）。
3. **语义边界/残余风险（不修复，仅交验收决策）**：O-01 空 Instigator/Causer 为匿名旧/环境路径而非拒绝；O-02 既有公开 `AttributeComponent::ApplyCombatDamage` 直调仍绕过 Owner 护盾（B0 已检蓝图无调用）；O-03 新增薄适配层为公开 BlueprintCallable；O-04 未来第三方接收者回环/ControlRig 97 图/未暴露资产未验证。以上不构成本次 10 项静态审计失败，但应在验收记录中保留声明。
4. **停止声明**：已完成只读审计与本报告，未修改产品代码/证据，未编译、未启动 PIE，未开始 2.7.1 或敌方 AI 开发；等待用户和技术验收顾问审核。

---

## 附录 A：现有 `source-diff.patch` 原文（只读核验；仅 7 个 tracked 修改文件，缺 3 个新文件）

~~~~diff
diff --git a/Source/NineHeavensRPG/Characters/NHRPGCharacter.cpp b/Source/NineHeavensRPG/Characters/NHRPGCharacter.cpp
index 24eba45..b7c44fe 100644
--- a/Source/NineHeavensRPG/Characters/NHRPGCharacter.cpp
+++ b/Source/NineHeavensRPG/Characters/NHRPGCharacter.cpp
@@ -2,6 +2,7 @@
 
 #include "Characters/NHRPGCharacter.h"
 #include "Combat/NHRPGCombatComponent.h"
+#include "Combat/NHRPGDamageDispatch.h"
 #include "Components/NHRPGAttributeComponent.h"
 #include "Components/CapsuleComponent.h"
 #include "Components/SkeletalMeshComponent.h"
@@ -86,7 +87,31 @@ void ANHRPGCharacter::SetCameraArmLength(float NewArmLength)
 
 float ANHRPGCharacter::ApplyDamage(float Amount)
 {
-	return AttributeComponent ? AttributeComponent->TakeDamage(Amount) : 0.f;
+	if (Amount <= 0.f || IsDead())
+	{
+		return 0.f;
+	}
+
+	FNHRPGDamageInfo Info;
+	Info.BaseDamage = Amount;
+	Info.DamageType = ENHRPGDamageType::Physical;
+	Info.DamageMultiplier = 1.f;
+	Info.Defense = 0.f;
+	Info.Resistance = 0.f;
+	Info.bCritical = false;
+
+	FNHRPGDamageDispatchRequest Request;
+	Request.TargetActor = this;
+	Request.DamageInfo = Info;
+	Request.DamageInstigator = nullptr;
+	Request.DamageCauser = nullptr;
+	return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request).AppliedDamage;
+}
+
+FNHRPGDamageResult ANHRPGCharacter::ReceiveCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageInstigator, AActor* DamageCauser)
+{
+	// 统一接收入口：进入既有角色受击入口，由其执行一次护盾修正后进入属性组件统一公式。
+	return ApplyCombatDamage(DamageInfo, DamageCauser);
 }
 
 FNHRPGDamageResult ANHRPGCharacter::ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser)
diff --git a/Source/NineHeavensRPG/Characters/NHRPGCharacter.h b/Source/NineHeavensRPG/Characters/NHRPGCharacter.h
index a8d8273..54044bb 100644
--- a/Source/NineHeavensRPG/Characters/NHRPGCharacter.h
+++ b/Source/NineHeavensRPG/Characters/NHRPGCharacter.h
@@ -5,6 +5,7 @@
 #include "CoreMinimal.h"
 #include "Animation/AnimInstance.h"
 #include "Combat/NHRPGCombatTypes.h"
+#include "Combat/NHRPGDamageReceiver.h"
 #include "Skills/NHRPGSkillComponent.h"
 #include "Characters/ThirdPersonCharacter.h"
 #include "NHRPGCharacter.generated.h"
@@ -37,7 +38,7 @@ enum class ENHRPGMovementState : uint8
  * 不实现锁定目标、战斗镜头或复杂战斗逻辑。
  */
 UCLASS(Blueprintable)
-class NINEHEAVENSRPG_API ANHRPGCharacter : public ATP_ThirdPersonCharacter
+class NINEHEAVENSRPG_API ANHRPGCharacter : public ATP_ThirdPersonCharacter, public INHRPGDamageReceiver
 {
 	GENERATED_BODY()
 
@@ -82,7 +83,10 @@ public:
 
 	// ---------- 玩家接口 ----------
 
-	/** 玩家受伤接口：将伤害转交属性组件；返回实际扣除的生命值。 */
+	/**
+	 * 旧玩家受伤接口（保留 BlueprintCallable 签名）：经统一伤害分发入口进入角色接收/护盾修正/统一公式；
+	 * 无攻击者、无来源，成功造成伤害时清空旧来源；返回实际扣除的生命值。
+	 */
 	UFUNCTION(BlueprintCallable, Category="Combat")
 	float ApplyDamage(float Amount);
 
@@ -90,6 +94,12 @@ public:
 	UFUNCTION(BlueprintCallable, Category="Combat")
 	FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);
 
+	/** INHRPGDamageReceiver：统一接收入口，转发现有角色受击实现（护盾修正只执行一次）。 */
+	virtual FNHRPGDamageResult ReceiveCombatDamage(
+		const FNHRPGDamageInfo& DamageInfo,
+		AActor* DamageInstigator,
+		AActor* DamageCauser) override;
+
 	UFUNCTION(BlueprintPure, Category="Combat")
 	UNHRPGCombatComponent* GetCombatComponent() const { return CombatComponent; }
 
diff --git a/Source/NineHeavensRPG/Combat/NHRPGCombatComponent.cpp b/Source/NineHeavensRPG/Combat/NHRPGCombatComponent.cpp
index 11ba643..8df2ee5 100644
--- a/Source/NineHeavensRPG/Combat/NHRPGCombatComponent.cpp
+++ b/Source/NineHeavensRPG/Combat/NHRPGCombatComponent.cpp
@@ -1,4 +1,5 @@
 #include "Combat/NHRPGCombatComponent.h"
+#include "Combat/NHRPGDamageDispatch.h"
 #include "Components/NHRPGAttributeComponent.h"
 #include "Components/SkeletalMeshComponent.h"
 #include "Animation/AnimSequence.h"
@@ -204,9 +205,14 @@ void UNHRPGCombatComponent::ResolveBasicAttack()
 		return;
 	}
 
-	// 每次 TryBasicAttack 只调用一次单目标 Sweep 与一次 ApplyCombatDamage，同一次挥击不会对同一目标重复结算。
+	// 每次 TryBasicAttack 只调用一次单目标 Sweep 与一次统一伤害分发，同一次挥击不会对同一目标重复结算。
 	const FNHRPGDamageInfo Info = BuildDamageInfo();
-	LastDamageResult = TargetAttributes->ApplyCombatDamage(Info, GetOwner());
+	FNHRPGDamageDispatchRequest Request;
+	Request.TargetActor = HitActor;
+	Request.DamageInfo = Info;
+	Request.DamageInstigator = GetOwner();
+	Request.DamageCauser = GetOwner();
+	LastDamageResult = NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
 	if (LastDamageResult.bApplied)
 	{
 		LastAttackOutcome = TEXT("Hit");
diff --git a/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.cpp b/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.cpp
index 405ed7e..b2422a5 100644
--- a/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.cpp
+++ b/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.cpp
@@ -1,6 +1,7 @@
 // Copyright Epic Games, Inc. All Rights Reserved.
 
 #include "Components/NHRPGAttributeComponent.h"
+#include "Combat/NHRPGDamageReceiver.h"
 #include "GameFramework/Actor.h"
 
 UNHRPGAttributeComponent::UNHRPGAttributeComponent()
@@ -41,10 +42,39 @@ float UNHRPGAttributeComponent::TakeDamage(float Amount)
 		return 0.f;
 	}
 
+	// 遗留接口：Owner 是统一伤害接收者（玩家角色）时，必须路由到 Owner 的受击修正逻辑，避免绕过护盾。
+	if (AActor* OwnerActor = GetOwner())
+	{
+		if (INHRPGDamageReceiver* Receiver = Cast<INHRPGDamageReceiver>(OwnerActor))
+		{
+			FNHRPGDamageInfo Info;
+			Info.BaseDamage = Amount;
+			Info.DamageType = ENHRPGDamageType::Physical;
+			Info.DamageMultiplier = 1.f;
+			Info.Defense = 0.f;
+			Info.Resistance = 0.f;
+			Info.bCritical = false;
+			// 旧接口没有攻击者/来源：显式传 nullptr，成功伤害时由核心清空旧来源。
+			return Receiver->ReceiveCombatDamage(Info, nullptr, nullptr).AppliedDamage;
+		}
+	}
+
+	// Owner 不是统一接收者（木桩等普通非角色对象）：保留旧接口原始扣血语义，直接进入最终扣血核心。
+	// 成功伤害时以 nullptr 来源在事件广播前清空旧来源；失败不更新。
+	return ApplyFinalDamageInternal(Amount, nullptr);
+}
+
+float UNHRPGAttributeComponent::ApplyFinalDamageInternal(float FinalDamage, AActor* InDamageCauser)
+{
+	if (FinalDamage <= 0.f || IsDead())
+	{
+		return 0.f;
+	}
+
 	MaxHealth = FMath::Max(0.f, MaxHealth);
 	Health = FMath::Clamp(Health, 0.f, MaxHealth);
 
-	const float AppliedDamage = FMath::Min(Health, Amount);
+	const float AppliedDamage = FMath::Min(Health, FinalDamage);
 	if (AppliedDamage <= 0.f)
 	{
 		return 0.f;
@@ -52,6 +82,10 @@ float UNHRPGAttributeComponent::TakeDamage(float Amount)
 
 	Health = FMath::Max(0.f, Health - AppliedDamage);
 
+	// 仅真正成功应用的伤害才更新来源；必须在 OnHealthChanged/OnDamaged/OnDied 广播之前完成。
+	// nullptr/失效来源显式写 nullptr，避免把上一次攻击者误认为本次（致死）伤害来源。
+	LastDamageCauser = IsValid(InDamageCauser) ? InDamageCauser : nullptr;
+
 	OnHealthChanged.Broadcast(Health, MaxHealth);
 	OnDamaged.Broadcast(AppliedDamage, Health);
 
@@ -99,17 +133,12 @@ FNHRPGDamageResult UNHRPGAttributeComponent::ApplyCombatDamage(const FNHRPGDamag
 	}
 
 	const bool bWasAlive = !IsDead();
-	const float Applied = TakeDamage(FinalDamage);
+	const float Applied = ApplyFinalDamageInternal(FinalDamage, DamageCauser);
 	Result.AppliedDamage = Applied;
 	Result.RemainingHealth = FMath::Clamp(Health, 0.f, FMath::Max(0.f, MaxHealth));
 	Result.MaxHealth = FMath::Max(0.f, MaxHealth);
 	Result.bApplied = Applied > 0.f;
 	Result.bKilled = bWasAlive && Result.bApplied && IsDead();
-	if (Result.bApplied)
-	{
-		// 仅记录来源，不参与数值计算；供伤害溯源、UI/调试与自动化验收查询。
-		LastDamageCauser = DamageCauser;
-	}
 	return Result;
 }
 
diff --git a/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h b/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h
index 88612de..5e2d66e 100644
--- a/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h
+++ b/Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h
@@ -141,19 +141,27 @@ public:
 
 	// ---------- 资源操作 ----------
 
-	/** 受到伤害；返回实际扣除的生命值。死亡后调用返回 0 且不会重复广播 OnDied。 */
+	/**
+	 * 遗留受击接口（保留 BlueprintCallable 签名）；返回实际扣除的生命值。
+	 * Owner 实现 INHRPGDamageReceiver 时路由到 Owner 的接收逻辑（含角色护盾修正/统一公式）；
+	 * 否则直接进入本组件最终扣血核心（木桩等普通非角色对象）。成功伤害在事件前记录/清空来源；失败不更新来源。
+	 * 死亡后调用返回 0 且不会重复广播 OnDied。
+	 */
 	UFUNCTION(BlueprintCallable, Category="Attributes|Resource")
 	float TakeDamage(float Amount);
 
 	/**
 	 * 统一战斗伤害入口：玩家、训练木桩与未来怪物都通过同一属性组件处理伤害与死亡。
-	 * 内部使用简单预留公式后走 TakeDamage 核心，保持 [0, MaxHealth] 钳制与 OnDied 单次广播。
+	 * 内部使用简单预留公式后走私有最终扣血核心，保持 [0, MaxHealth] 钳制与 OnDied 单次广播。
 	 * 死亡目标、零最终伤害返回 bApplied=false，不触发伤害/死亡事件。
 	 */
 	UFUNCTION(BlueprintCallable, Category="Combat|Damage")
 	FNHRPGDamageResult ApplyCombatDamage(const FNHRPGDamageInfo& DamageInfo, AActor* DamageCauser = nullptr);
 
-	/** 最近一次通过 ApplyCombatDamage 实际造成伤害的来源（弱引用，不阻止 GC；仅用于溯源/验证，不影响伤害流程）。 */
+	/**
+	 * 最近一次成功应用伤害的来源（弱引用，不阻止 GC；仅用于溯源/验证，不影响伤害流程）。
+	 * 成功伤害时在 OnHealthChanged/OnDamaged/OnDied 广播之前更新；nullptr 来源会清空旧来源；失败伤害不更新。
+	 */
 	UFUNCTION(BlueprintPure, Category="Combat|Damage")
 	AActor* GetLastDamageCauser() const { return LastDamageCauser.Get(); }
 
@@ -216,6 +224,12 @@ private:
 	/** 把设计期配置和当前值钳制在合法范围。 */
 	void ClampInitialValues();
 
-	/** 最近一次有效伤害的来源；目标死亡/零伤害请求不会覆盖它。 */
+	/**
+	 * 最终扣血核心：仅负责成功应用后的钳制/扣血、来源记录（先于事件）与事件广播。
+	 * 只由 ApplyCombatDamage 与 TakeDamage（非接收者 Owner）调用；内部不得再调用 TakeDamage/ApplyCombatDamage/分发器。
+	 */
+	float ApplyFinalDamageInternal(float FinalDamage, AActor* InDamageCauser);
+
+	/** 最近一次成功应用伤害的来源；在事件广播前更新/清空；被拒绝/无效/零伤害请求不会覆盖它。 */
 	TWeakObjectPtr<AActor> LastDamageCauser;
 };
diff --git a/Source/NineHeavensRPG/Skills/NHRPGQiBladeProjectile.cpp b/Source/NineHeavensRPG/Skills/NHRPGQiBladeProjectile.cpp
index 5c4442b..c0bf7ae 100644
--- a/Source/NineHeavensRPG/Skills/NHRPGQiBladeProjectile.cpp
+++ b/Source/NineHeavensRPG/Skills/NHRPGQiBladeProjectile.cpp
@@ -1,6 +1,6 @@
 #include "Skills/NHRPGQiBladeProjectile.h"
 #include "Skills/NHRPGSkillEffectActor.h"
-#include "Characters/NHRPGCharacter.h"
+#include "Combat/NHRPGDamageDispatch.h"
 #include "Components/NHRPGAttributeComponent.h"
 #include "Components/StaticMeshComponent.h"
 #include "Engine/StaticMesh.h"
@@ -155,15 +155,13 @@ void ANHRPGQiBladeProjectile::ResolveHit(const FHitResult& Hit)
 		Info.Resistance = 0.f;
 		Info.bCritical = false;
 
-		// 目标为玩家角色时走其 ApplyCombatDamage 覆写（护体减伤生效）；其余目标走属性组件的统一入口。
-		if (ANHRPGCharacter* TargetCharacter = Cast<ANHRPGCharacter>(HitActor))
-		{
-			LastDamageResult = TargetCharacter->ApplyCombatDamage(Info, Causer);
-		}
-		else
-		{
-			LastDamageResult = TargetAttr->ApplyCombatDamage(Info, Causer);
-		}
+		// 所有目标统一经分发入口：实现接收接口的角色走其修正逻辑（护盾生效），普通目标回退属性组件。
+		FNHRPGDamageDispatchRequest Request;
+		Request.TargetActor = HitActor;
+		Request.DamageInfo = Info;
+		Request.DamageInstigator = Causer;
+		Request.DamageCauser = Causer;
+		LastDamageResult = NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
 		LastOutcome = LastDamageResult.bApplied ? TEXT("Hit") : TEXT("Miss_Rejected");
 		UE_LOG(LogNineHeavensRPG, Log, TEXT("NHRPG QiBlade hit: target=%s attackPower=%.1f multiplier=%.2f applied=%.1f remaining=%.1f killed=%d outcome=%s"),
 			*GetNameSafe(HitActor), AttackPower, DamageMultiplier, LastDamageResult.AppliedDamage, LastDamageResult.RemainingHealth, LastDamageResult.bKilled ? 1 : 0, *LastOutcome);
diff --git a/Source/NineHeavensRPG/Skills/NHRPGSkillComponent.cpp b/Source/NineHeavensRPG/Skills/NHRPGSkillComponent.cpp
index f41219b..d4f07e2 100644
--- a/Source/NineHeavensRPG/Skills/NHRPGSkillComponent.cpp
+++ b/Source/NineHeavensRPG/Skills/NHRPGSkillComponent.cpp
@@ -2,6 +2,7 @@
 #include "Skills/NHRPGSkillExecutor.h"
 #include "Skills/NHRPGSkillSetDataAsset.h"
 #include "Combat/NHRPGCombatComponent.h"
+#include "Combat/NHRPGDamageDispatch.h"
 #include "Components/NHRPGAttributeComponent.h"
 #include "Engine/World.h"
 #include "GameFramework/Actor.h"
@@ -311,7 +312,12 @@ FNHRPGDamageResult UNHRPGSkillComponent::ApplySkillDamageToActor(AActor* TargetA
 	Info.Defense = 0.f;
 	Info.Resistance = 0.f;
 	Info.bCritical = false;
-	return TargetAttr->ApplyCombatDamage(Info, GetOwner());
+	FNHRPGDamageDispatchRequest Request;
+	Request.TargetActor = TargetActor;
+	Request.DamageInfo = Info;
+	Request.DamageInstigator = GetOwner();
+	Request.DamageCauser = GetOwner();
+	return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
 }
 
 void UNHRPGSkillComponent::ActivateShield(float Duration, float DamageReduction)
~~~~

## 附录 A-2：三个新增源码文件的 unified diff（只读生成，用于补全审阅；不修改原 evidence 文件）

~~~~diff
diff --git a/Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h b/Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h
new file mode 100644
--- /dev/null
+++ b/Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h
@@ -0,0 +1,38 @@
+#pragma once
+
+#include "CoreMinimal.h"
+#include "UObject/Interface.h"
+#include "Combat/NHRPGCombatTypes.h"
+#include "NHRPGDamageReceiver.generated.h"
+
+class AActor;
+
+UINTERFACE(MinimalAPI)
+class UNHRPGDamageReceiver : public UInterface
+{
+	GENERATED_BODY()
+};
+
+/**
+ * 可受击战斗对象的统一接收接口（纯 C++，不新增蓝图函数）。
+ *
+ * 实现者负责自身的伤害前修正（例如玩家角色的剑气护体减伤、未来的无敌/减伤状态），
+ * 然后只调用一次 UNHRPGAttributeComponent::ApplyCombatDamage 进入统一公式、扣血、来源记录与死亡事件核心。
+ * 分发器对实现本接口的目标只调用本方法，不会再次直接调用属性组件。
+ */
+class INHRPGDamageReceiver
+{
+	GENERATED_BODY()
+
+public:
+	/**
+	 * @param DamageInfo       攻击方已组装好的伤害请求（只读；接收者按自身规则修正副本）。
+	 * @param DamageInstigator 责任攻击者；旧接口/无攻击者调用可为 nullptr。
+	 * @param DamageCauser     直接来源；原样透传给属性组件作为本次伤害来源，nullptr 表示无来源（成功伤害时清空旧来源）。
+	 * @return 最终统一结算结果；bApplied=false 表示被拒绝、零伤害或目标已死亡。
+	 */
+	virtual FNHRPGDamageResult ReceiveCombatDamage(
+		const FNHRPGDamageInfo& DamageInfo,
+		AActor* DamageInstigator,
+		AActor* DamageCauser) = 0;
+};
diff --git a/Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h b/Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h
new file mode 100644
--- /dev/null
+++ b/Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h
@@ -0,0 +1,70 @@
+#pragma once
+
+#include "CoreMinimal.h"
+#include "Combat/NHRPGCombatTypes.h"
+#include "Kismet/BlueprintFunctionLibrary.h"
+#include "NHRPGDamageDispatch.generated.h"
+
+class AActor;
+
+/** 一次统一伤害分发请求（纯 C++ 栈对象；不参与垃圾回收，不应跨帧保存）。 */
+struct FNHRPGDamageDispatchRequest
+{
+	/** 受击目标；必须为有效且非 PendingKill 的 Actor。 */
+	AActor* TargetActor = nullptr;
+
+	/** 已由攻击方按自身配置组装的伤害请求（分发器只读，不再乘倍率/暴击/护盾）。 */
+	FNHRPGDamageInfo DamageInfo;
+
+	/**
+	 * 责任攻击者（玩家/敌方/陷阱拥有者等）。
+	 * nullptr 表示无攻击者（旧接口/环境伤害）；非 nullptr 时必须有效且不能等于 TargetActor。
+	 */
+	AActor* DamageInstigator = nullptr;
+
+	/**
+	 * 直接来源（传给属性组件作为本次伤害来源）。当前四条玩家攻击路径保持既有 Causer 传值不变。
+	 * nullptr 表示无来源；非 nullptr 时必须有效且不能等于 TargetActor；成功伤害时按 Causer 记录/清空旧来源。
+	 */
+	AActor* DamageCauser = nullptr;
+};
+
+namespace NHRPGDamageDispatch
+{
+	/**
+	 * 所有攻击来源的统一伤害分发入口。
+	 *
+	 * 处理顺序：
+	 *  1. 目标有效/非 PendingKill；非 nullptr 的攻击者与来源均须有效且不能是目标自身（无效攻击者/自我伤害直接拒绝）。
+	 *  2. 目标已死亡：返回默认结果（bApplied=false），不触发事件、不更新来源。
+	 *  3. 目标实现 INHRPGDamageReceiver：只调用一次 ReceiveCombatDamage（角色自身修正后进入属性组件）。
+	 *  4. 否则查找 UNHRPGAttributeComponent：只调用一次 ApplyCombatDamage 进入统一公式（木桩等普通目标）。
+	 *  5. 无接收接口且无属性组件：返回默认结果。
+	 *
+	 * 一次调用至多进入一个分支/至多应用一次伤害；分发器本身不计算伤害、不调用护盾修正。
+	 */
+	NINEHEAVENSRPG_API FNHRPGDamageResult ApplyCombatDamageToActor(const FNHRPGDamageDispatchRequest& Request);
+
+	/** 只读查询：目标当前是否有效、非 PendingKill 且具备接收接口或属性组件（不检查存活/不产生副作用）。 */
+	NINEHEAVENSRPG_API bool CanDispatchToActor(const AActor* TargetActor);
+}
+
+/**
+ * 统一伤害分发入口的薄蓝图/Python 适配层。
+ * 不包含任何额外伤害逻辑，仅把参数原样转交 NHRPGDamageDispatch::ApplyCombatDamageToActor；
+ * 现有玩家攻击路径在 C++ 中直接调用命名空间函数，本适配层用于蓝图/自动化测试访问同一入口。
+ */
+UCLASS()
+class NINEHEAVENSRPG_API UNHRPGDamageDispatchLibrary : public UBlueprintFunctionLibrary
+{
+	GENERATED_BODY()
+
+public:
+	/** 与 NHRPGDamageDispatch::ApplyCombatDamageToActor 完全同义；参数语义见 FNHRPGDamageDispatchRequest。 */
+	UFUNCTION(BlueprintCallable, Category="Combat|Damage")
+	static FNHRPGDamageResult DispatchCombatDamageToActor(
+		AActor* TargetActor,
+		const FNHRPGDamageInfo& DamageInfo,
+		AActor* DamageInstigator = nullptr,
+		AActor* DamageCauser = nullptr);
+};
diff --git a/Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp b/Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp
new file mode 100644
--- /dev/null
+++ b/Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp
@@ -0,0 +1,83 @@
+#include "Combat/NHRPGDamageDispatch.h"
+#include "Combat/NHRPGDamageReceiver.h"
+#include "Components/NHRPGAttributeComponent.h"
+#include "GameFramework/Actor.h"
+
+namespace
+{
+	/** 非 nullptr 但无效（含 PendingKill）的指针会被视为无效攻击者/来源并拒绝。 */
+	bool IsInvalidNonNullActor(const AActor* Actor)
+	{
+		return Actor != nullptr && (!IsValid(Actor) || Actor->IsPendingKillPending());
+	}
+}
+
+FNHRPGDamageResult NHRPGDamageDispatch::ApplyCombatDamageToActor(const FNHRPGDamageDispatchRequest& Request)
+{
+	AActor* Target = Request.TargetActor;
+	if (!IsValid(Target) || Target->IsPendingKillPending())
+	{
+		return FNHRPGDamageResult();
+	}
+
+	AActor* Instigator = Request.DamageInstigator;
+	AActor* Causer = Request.DamageCauser;
+
+	// 无效攻击者/来源（非 nullptr 但已失效或待销毁）直接拒绝；nullptr 保留给无来源旧接口与环境伤害。
+	if (IsInvalidNonNullActor(Instigator) || IsInvalidNonNullActor(Causer))
+	{
+		return FNHRPGDamageResult();
+	}
+
+	// 不允许自我伤害：非 nullptr 的攻击者或来源为受击目标自身时拒绝。
+	if ((Instigator != nullptr && Instigator == Target) || (Causer != nullptr && Causer == Target))
+	{
+		return FNHRPGDamageResult();
+	}
+
+	UNHRPGAttributeComponent* TargetAttributes = Target->FindComponentByClass<UNHRPGAttributeComponent>();
+	if (TargetAttributes && TargetAttributes->IsDead())
+	{
+		return FNHRPGDamageResult();
+	}
+
+	// 单分支互斥：实现统一接收接口的目标只走 ReceiveCombatDamage（不得再调用属性组件造成第二次扣血）。
+	if (INHRPGDamageReceiver* Receiver = Cast<INHRPGDamageReceiver>(Target))
+	{
+		return Receiver->ReceiveCombatDamage(Request.DamageInfo, Instigator, Causer);
+	}
+
+	// 普通非角色目标（如训练木桩）：走属性组件统一公式入口。
+	if (TargetAttributes)
+	{
+		return TargetAttributes->ApplyCombatDamage(Request.DamageInfo, Causer);
+	}
+
+	return FNHRPGDamageResult();
+}
+
+bool NHRPGDamageDispatch::CanDispatchToActor(const AActor* TargetActor)
+{
+	if (!IsValid(TargetActor) || TargetActor->IsPendingKillPending())
+	{
+		return false;
+	}
+
+	AActor* MutableTarget = const_cast<AActor*>(TargetActor);
+	return Cast<INHRPGDamageReceiver>(MutableTarget) != nullptr
+		|| TargetActor->FindComponentByClass<UNHRPGAttributeComponent>() != nullptr;
+}
+
+FNHRPGDamageResult UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor(
+	AActor* TargetActor,
+	const FNHRPGDamageInfo& DamageInfo,
+	AActor* DamageInstigator,
+	AActor* DamageCauser)
+{
+	FNHRPGDamageDispatchRequest Request;
+	Request.TargetActor = TargetActor;
+	Request.DamageInfo = DamageInfo;
+	Request.DamageInstigator = DamageInstigator;
+	Request.DamageCauser = DamageCauser;
+	return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
+}
~~~~

## 附录 B：三个新增源码文件完整内容

### B-1 `Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h`

~~~~cpp
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Combat/NHRPGCombatTypes.h"
#include "NHRPGDamageReceiver.generated.h"

class AActor;

UINTERFACE(MinimalAPI)
class UNHRPGDamageReceiver : public UInterface
{
	GENERATED_BODY()
};

/**
 * 可受击战斗对象的统一接收接口（纯 C++，不新增蓝图函数）。
 *
 * 实现者负责自身的伤害前修正（例如玩家角色的剑气护体减伤、未来的无敌/减伤状态），
 * 然后只调用一次 UNHRPGAttributeComponent::ApplyCombatDamage 进入统一公式、扣血、来源记录与死亡事件核心。
 * 分发器对实现本接口的目标只调用本方法，不会再次直接调用属性组件。
 */
class INHRPGDamageReceiver
{
	GENERATED_BODY()

public:
	/**
	 * @param DamageInfo       攻击方已组装好的伤害请求（只读；接收者按自身规则修正副本）。
	 * @param DamageInstigator 责任攻击者；旧接口/无攻击者调用可为 nullptr。
	 * @param DamageCauser     直接来源；原样透传给属性组件作为本次伤害来源，nullptr 表示无来源（成功伤害时清空旧来源）。
	 * @return 最终统一结算结果；bApplied=false 表示被拒绝、零伤害或目标已死亡。
	 */
	virtual FNHRPGDamageResult ReceiveCombatDamage(
		const FNHRPGDamageInfo& DamageInfo,
		AActor* DamageInstigator,
		AActor* DamageCauser) = 0;
};
~~~~

### B-2 `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h`

~~~~cpp
#pragma once

#include "CoreMinimal.h"
#include "Combat/NHRPGCombatTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NHRPGDamageDispatch.generated.h"

class AActor;

/** 一次统一伤害分发请求（纯 C++ 栈对象；不参与垃圾回收，不应跨帧保存）。 */
struct FNHRPGDamageDispatchRequest
{
	/** 受击目标；必须为有效且非 PendingKill 的 Actor。 */
	AActor* TargetActor = nullptr;

	/** 已由攻击方按自身配置组装的伤害请求（分发器只读，不再乘倍率/暴击/护盾）。 */
	FNHRPGDamageInfo DamageInfo;

	/**
	 * 责任攻击者（玩家/敌方/陷阱拥有者等）。
	 * nullptr 表示无攻击者（旧接口/环境伤害）；非 nullptr 时必须有效且不能等于 TargetActor。
	 */
	AActor* DamageInstigator = nullptr;

	/**
	 * 直接来源（传给属性组件作为本次伤害来源）。当前四条玩家攻击路径保持既有 Causer 传值不变。
	 * nullptr 表示无来源；非 nullptr 时必须有效且不能等于 TargetActor；成功伤害时按 Causer 记录/清空旧来源。
	 */
	AActor* DamageCauser = nullptr;
};

namespace NHRPGDamageDispatch
{
	/**
	 * 所有攻击来源的统一伤害分发入口。
	 *
	 * 处理顺序：
	 *  1. 目标有效/非 PendingKill；非 nullptr 的攻击者与来源均须有效且不能是目标自身（无效攻击者/自我伤害直接拒绝）。
	 *  2. 目标已死亡：返回默认结果（bApplied=false），不触发事件、不更新来源。
	 *  3. 目标实现 INHRPGDamageReceiver：只调用一次 ReceiveCombatDamage（角色自身修正后进入属性组件）。
	 *  4. 否则查找 UNHRPGAttributeComponent：只调用一次 ApplyCombatDamage 进入统一公式（木桩等普通目标）。
	 *  5. 无接收接口且无属性组件：返回默认结果。
	 *
	 * 一次调用至多进入一个分支/至多应用一次伤害；分发器本身不计算伤害、不调用护盾修正。
	 */
	NINEHEAVENSRPG_API FNHRPGDamageResult ApplyCombatDamageToActor(const FNHRPGDamageDispatchRequest& Request);

	/** 只读查询：目标当前是否有效、非 PendingKill 且具备接收接口或属性组件（不检查存活/不产生副作用）。 */
	NINEHEAVENSRPG_API bool CanDispatchToActor(const AActor* TargetActor);
}

/**
 * 统一伤害分发入口的薄蓝图/Python 适配层。
 * 不包含任何额外伤害逻辑，仅把参数原样转交 NHRPGDamageDispatch::ApplyCombatDamageToActor；
 * 现有玩家攻击路径在 C++ 中直接调用命名空间函数，本适配层用于蓝图/自动化测试访问同一入口。
 */
UCLASS()
class NINEHEAVENSRPG_API UNHRPGDamageDispatchLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 与 NHRPGDamageDispatch::ApplyCombatDamageToActor 完全同义；参数语义见 FNHRPGDamageDispatchRequest。 */
	UFUNCTION(BlueprintCallable, Category="Combat|Damage")
	static FNHRPGDamageResult DispatchCombatDamageToActor(
		AActor* TargetActor,
		const FNHRPGDamageInfo& DamageInfo,
		AActor* DamageInstigator = nullptr,
		AActor* DamageCauser = nullptr);
};
~~~~

### B-3 `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp`

~~~~cpp
#include "Combat/NHRPGDamageDispatch.h"
#include "Combat/NHRPGDamageReceiver.h"
#include "Components/NHRPGAttributeComponent.h"
#include "GameFramework/Actor.h"

namespace
{
	/** 非 nullptr 但无效（含 PendingKill）的指针会被视为无效攻击者/来源并拒绝。 */
	bool IsInvalidNonNullActor(const AActor* Actor)
	{
		return Actor != nullptr && (!IsValid(Actor) || Actor->IsPendingKillPending());
	}
}

FNHRPGDamageResult NHRPGDamageDispatch::ApplyCombatDamageToActor(const FNHRPGDamageDispatchRequest& Request)
{
	AActor* Target = Request.TargetActor;
	if (!IsValid(Target) || Target->IsPendingKillPending())
	{
		return FNHRPGDamageResult();
	}

	AActor* Instigator = Request.DamageInstigator;
	AActor* Causer = Request.DamageCauser;

	// 无效攻击者/来源（非 nullptr 但已失效或待销毁）直接拒绝；nullptr 保留给无来源旧接口与环境伤害。
	if (IsInvalidNonNullActor(Instigator) || IsInvalidNonNullActor(Causer))
	{
		return FNHRPGDamageResult();
	}

	// 不允许自我伤害：非 nullptr 的攻击者或来源为受击目标自身时拒绝。
	if ((Instigator != nullptr && Instigator == Target) || (Causer != nullptr && Causer == Target))
	{
		return FNHRPGDamageResult();
	}

	UNHRPGAttributeComponent* TargetAttributes = Target->FindComponentByClass<UNHRPGAttributeComponent>();
	if (TargetAttributes && TargetAttributes->IsDead())
	{
		return FNHRPGDamageResult();
	}

	// 单分支互斥：实现统一接收接口的目标只走 ReceiveCombatDamage（不得再调用属性组件造成第二次扣血）。
	if (INHRPGDamageReceiver* Receiver = Cast<INHRPGDamageReceiver>(Target))
	{
		return Receiver->ReceiveCombatDamage(Request.DamageInfo, Instigator, Causer);
	}

	// 普通非角色目标（如训练木桩）：走属性组件统一公式入口。
	if (TargetAttributes)
	{
		return TargetAttributes->ApplyCombatDamage(Request.DamageInfo, Causer);
	}

	return FNHRPGDamageResult();
}

bool NHRPGDamageDispatch::CanDispatchToActor(const AActor* TargetActor)
{
	if (!IsValid(TargetActor) || TargetActor->IsPendingKillPending())
	{
		return false;
	}

	AActor* MutableTarget = const_cast<AActor*>(TargetActor);
	return Cast<INHRPGDamageReceiver>(MutableTarget) != nullptr
		|| TargetActor->FindComponentByClass<UNHRPGAttributeComponent>() != nullptr;
}

FNHRPGDamageResult UNHRPGDamageDispatchLibrary::DispatchCombatDamageToActor(
	AActor* TargetActor,
	const FNHRPGDamageInfo& DamageInfo,
	AActor* DamageInstigator,
	AActor* DamageCauser)
{
	FNHRPGDamageDispatchRequest Request;
	Request.TargetActor = TargetActor;
	Request.DamageInfo = DamageInfo;
	Request.DamageInstigator = DamageInstigator;
	Request.DamageCauser = DamageCauser;
	return NHRPGDamageDispatch::ApplyCombatDamageToActor(Request);
}
~~~~
