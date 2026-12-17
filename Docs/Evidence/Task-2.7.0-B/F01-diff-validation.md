# F-01 完整 Diff 合并与归档校验报告

> **执行结果：PASS**
>
> 任务性质：仅修复审计仓库 `xxlsss/NineHeavensRPG-Audit` 的证据归档，重建完整十文件 `source-diff.patch` 并发布。原产品项目 `G:\NineHeavensRPG` 未做任何写入；未修改产品源码、蓝图、Content/Config、历史测试 JSON、原始编译/PIE 日志、完成报告或 B-R 审计报告；未编译、未启动 UE/PIE；未开始 2.7.1。

## 一、基线与执行前状态

| 项目 | 实测值 |
|---|---|
| 产品项目基线 / 当前 HEAD | `master` / `43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`（两者一致；基线含 2.7.0-B 提交前源码） |
| 产品项目工作区（任务前后保持不变） | 7 个 tracked 修改（相对基线）、0 staged、42 untracked（含 2.7.0-B/证据/F01 与 2.7.1-A 报告等既有文件）、0 deleted、0 conflicts |
| 审计仓库本地路径 | `C:\Users\xxlsss\NineHeavensRPG-Audit` |
| 审计仓库分支 | `main`（跟踪 `origin/main`，`https://github.com/xxlsss/NineHeavensRPG-Audit.git`） |
| 任务开始时审计仓库本地 HEAD | `ef06dfbf0e4de0e60db9aa473445b00503f1a2ce` |
| 任务开始时 `origin/main`（`git ls-remote`） | `ef06dfbf0e4de0e60db9aa473445b00503f1a2ce`（与本地一致；开始时工作区 clean、无未推送提交） |
| 可信基线提交 | `43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`（`git archive` 回放基线） |

### 执行前已有证据文件（只读实测）

| 文件 | 任务开始时字节数 | SHA-256 | 说明 |
|---|---:|---|---|
| `Docs/Evidence/Task-2.7.0-B/source-diff.patch`（任务前版本） | 22,503 | `BA1850A651D690603909E38074EFB9ADDCA2E29334C74D3DD2B143D7ECA5B88F` | 上一个审计提交 `ef06dfb` 已将旧七文件补丁 + 既有 `Git/new-source-diff.patch` 合并为十段，但新增三段缺少 Git 原生 `index` 行 |
| `Git/new-source-diff.patch`（保留文件） | 8,137 | `4F053EC7104711D8D80050FCFD9C377D328D14F1DCFDFD0F2704F6C9C2664F8E` | 三新增文件 Diff（无 `index` 行）；**本任务保留原样，未删除、未覆盖，前后 SHA-256 不变** |
| 首次快照 `a5d7dee` 中的旧七文件补丁（历史 Git 对象） | 14,369 | `3138614630FC16F70471E82A114F7A46FF88C0690413EEB1EE25856882451F0B` | 仅 7 个修改文件的历史证据（从 `a5d7dee:.../source-diff.patch` 只读读取）；已包含在本次重建的七个修改段中 |
| 原产品项目原始旧补丁（历史本地证据，不在审计仓库提交内） | 14,680 | `2BCC813E90F9843BDEEF61A4D3A535BA05412DE6BF1CE398B796F137C7997390` | 归档前原始 7 文件补丁（UTF-8 BOM + CRLF）；仅作历史对照，本任务未修改原产品项目 |

> 说明：当前审计仓库在本次任务前已含 `ef06dfb` 的部分合并结果，用户所述“七文件 + 三文件”拆分状态对应审计仓库首次快照与历史本地证据。本任务不再简单拼接旧文件，而是**从可信基线提交与真实源码差异重新构建**，补上 Git 原生 `index` 行并重新校验、提交、推送。

## 二、重建完整 Diff（F01-02）

| 项目 | 实测结果 |
|---|---|
| 输出路径 | `Docs/Evidence/Task-2.7.0-B/source-diff.patch` |
| 构建来源 | 七个修改文件：`git -C G:\NineHeavensRPG -c core.safecrlf=false diff --no-color 43d7bf4... -- Source/NineHeavensRPG`（真实基线 vs 当前源码）；三个新增文件：`git -C G:\NineHeavensRPG -c core.safecrlf=false diff --no-index --no-color -- /dev/null <相对路径>`（实际源码 vs 空文件）；全部段按路径字典序合并 |
| 合并前输入 | 七文件 tracked diff：14,366 字节 / `CFB402AF3D2862137815192C9BA778160591C048A55B360A8C3C45DEE11608DE`；三新增文件段来自实际源码 |
| 文件大小 | **22,572 字节**（修复前审计版本 22,503 → 修复后 22,572，增加 3 条 `index` 行共 69 字节） |
| SHA-256 | **`449E56A02D137F3FCDFE50C7550144F3005EC908171506851B11E41D454E1DF4`** |
| 编码/换行 | UTF-8 无 BOM + LF；严格 UTF-8 解码通过；无 CR |
| `diff --git` 段数 / 唯一路径 | **10 / 10**；无重复区块、无无关文件、无缺失文件 |
| 新增/修改属性 | 修改 7 段 + 新增 3 段；新增段均含 `new file mode 100644`、`index 0000000..<blob>`、`--- /dev/null`、`+++ b/Source/...`、`@@ -0,0 +1,N @@` 与完整源码 |
| 行变更合计 | **+306 / −27**（修改段 +115/−27；新增段 +191/−0） |
| 源码/二进制混入 | 无报告文字/测试日志/二进制，无 `GIT binary patch` / `Binary files` 标记 |

### 十个源码文件清单、属性与覆盖

| # | 源码文件（相对审计仓库根） | 新增/修改 | 当前字节数 | 当前源码 SHA-256 | Diff 增/删行 | 覆盖 |
|---:|---|---|---:|---|---|---|
| 1 | `Source/NineHeavensRPG/Characters/NHRPGCharacter.cpp` | 修改 | 5,307 | `66A82517D5783482A1D8E44C6E5BBCCB74A56AC11C3CC55528B11F66C54119EC` | +26 / −1 | 10/10 |
| 2 | `Source/NineHeavensRPG/Characters/NHRPGCharacter.h` | 修改 | 6,474 | `243663189350E6DA18D5E281CC2DBEF4F7666DC639F97DE867252E2CC1EB23A4` | +12 / −2 | 10/10 |
| 3 | `Source/NineHeavensRPG/Combat/NHRPGCombatComponent.cpp` | 修改 | 6,465 | `306AB638D44208B87AB17D05ED12A3818E948EA1B2326FC398FE41ED1F9E8824` | +8 / −2 | 10/10 |
| 4 | `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp` | **新增** | 2,761 | `5B0B830CCB50B87767F68A2D6A17D840B2B81F00B25DC07C71B61C93E67E5C02` | +83 / −0 | 10/10 |
| 5 | `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h` | **新增** | 3,099 | `4DEBA5FF414BC8A4B216FA425639249100633D16B142E05C552BB8F23364CC38` | +70 / −0 | 10/10 |
| 6 | `Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h` | **新增** | 1,402 | `AEF0FCC22D33B0BF31F2829D570FD1DAE81F07DBA59DC5078A129E00372C26C5` | +38 / −0 | 10/10 |
| 7 | `Source/NineHeavensRPG/Components/NHRPGAttributeComponent.cpp` | 修改 | 9,409 | `BED3891FED3FFB4AAC0546BFB41FC307EECA9D015C5319A17A416ABA6D6CC60D` | +36 / −7 | 10/10 |
| 8 | `Source/NineHeavensRPG/Components/NHRPGAttributeComponent.h` | 修改 | 10,282 | `C7AD55168E3BE2AA008254D26395E75C17F67DF556675668B616780CC7794D87` | +18 / −4 | 10/10 |
| 9 | `Source/NineHeavensRPG/Skills/NHRPGQiBladeProjectile.cpp` | 修改 | 7,500 | `10DF922FA194078342F82255301BB3F8E4633262F611B5324CDD40BE2047A2DB` | +8 / −10 | 10/10 |
| 10 | `Source/NineHeavensRPG/Skills/NHRPGSkillComponent.cpp` | 修改 | 10,664 | `C05E695D967AEBCEE7FCEE4BA430954004329FE9E4B8DCB735E8D6DF09C6483B` | +7 / −1 | 10/10 |

- 覆盖检查：目标集合 10 个路径全部出现；缺失 0、额外 0、重复 0；七个修改段与基线 diff **逐段完全一致**（`tracked_7_exact_match = true`）。
- 审计仓库 `Source/NineHeavensRPG/` 48 个文件与原产品项目当前 `Source/NineHeavensRPG/` 48 个文件逐文件 SHA-256 比对：**0 不一致**。

## 三、新增文件逐字节核验与 Diff 完整性验证（F01-03）

### 3.1 三个新增文件逐字节核验（全部通过）

| 新增文件 | hunk 声明行 / 实际 `+` 行 | 重建字节 / 实际源码字节 | 与审计仓库实际源码逐字节一致 | 与原项目源码一致 | 源码 SHA-256 | Git blob / Diff `index` |
|---|---|---:|---|---|---|---|
| `Source/NineHeavensRPG/Combat/NHRPGDamageReceiver.h` | 38 / 38 | 1,402 / 1,402 | **是** | 是 | `AEF0FCC22D33B0BF31F2829D570FD1DAE81F07DBA59DC5078A129E00372C26C5` | `806651bd134e7b09699c46821dae5eae6295a520` / `806651b`（匹配） |
| `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.h` | 70 / 70 | 3,099 / 3,099 | **是** | 是 | `4DEBA5FF414BC8A4B216FA425639249100633D16B142E05C552BB8F23364CC38` | `ab2175c0121657a0327e945386c67f99d6c8a029` / `ab2175c`（匹配） |
| `Source/NineHeavensRPG/Combat/NHRPGDamageDispatch.cpp` | 83 / 83 | 2,761 / 2,761 | **是** | 是 | `5B0B830CCB50B87767F68A2D6A17D840B2B81F00B25DC07C71B61C93E67E5C02` | `272a9bcc06b95d7c3c8a6fb2333725c00189966d` / `272a9bc`（匹配） |

- 核验方法：从最终 Diff 的三个新增段提取全部 `+` 内容行，按 LF 语义重建字节序列，与审计仓库真实源码逐字节比较长度与内容；三个文件全部一致，且仓库际哈希一致；`git hash-object --no-filters` 得到的 blob 哈希与 Diff `index` 前缀匹配。
- 无 `\ No newline at end of file` 标记；三文件均以 LF 完整结尾，无截断、无遗漏。

### 3.2 Diff 解析、可应用性与反向核对

| 验证 | 结果 |
|---|---|
| Diff 解析 | 严格 UTF-8 解码通过；无 BOM、无 CR；`diff --git` 10 段、唯一路径 10、缺失 0、额外 0、重复 0 |
| 七个修改段完整性 | 与 `git diff 43d7bf4... -- Source/NineHeavensRPG` 逐段文本完全一致；+115/−27 |
| 三新增段属性 | 3 个 `new file mode 100644`、3 个 `--- /dev/null`；标准新增文件语义，含完整源码与 blob index |
| 空白错误 | `git apply --check --whitespace=error-all <最终 Diff>` 退出码 **0**、无输出（无空白错误）；未自动格式化源码 |
| 基线回放（可信基线） | 从 `43d7bf4...` 临时导出 `Source/NineHeavensRPG`（`core.autocrlf=false`），`git apply --check` 退出码 0、`git apply` 退出码 0；应用后 48 个源码文件与审计仓库 48 个源码文件逐文件 SHA-256 比较：缺失 0、不一致 **0** |
| 原工作区反向检查 | 审计仓库只读 `git apply --check --reverse --whitespace=nowarn <最终 Diff>` 退出码 **0**、无输出；未写入任何文件 |
| 源码与 Diff 一致性 | 不一致 **0**；最终 Diff 可独立从基线重建当前全部 48 个源码文件，新增三文件逐字节一致 |

## 四、Git 工作区状态与安全边界

- **任务前审计仓库**：分支 `main`，HEAD `ef06dfbf0e4de0e60db9aa473445b00503f1a2ce`，`origin/main` 同一 SHA；工作区 clean；无未推送提交。
- **本任务修改的审计仓库文件（仅两个）**：
  1. `Docs/Evidence/Task-2.7.0-B/source-diff.patch`（修改：重建为十文件完整 Diff）
  2. `Docs/Evidence/Task-2.7.0-B/F01-diff-validation.md`（更新：本报告）
- **提交前审计仓库工作区**：仅上述两个文件变更/更新；`Git/new-source-diff.patch` 未修改（仍 8,137 字节 / `4F053...`）；其他文件无变更。
- **本任务 Git 写操作**：仅暂存上述两个文件、创建本次证据修复提交、推送至 `origin/main`（普通 push，无 force）；不执行 reset/clean/revert/切分支。
- **原产品项目**：未写入任何文件；HEAD 仍为 `43d7bf4...`，7 modified、0 staged、42 untracked、0 deleted、0 conflicts；7 个 tracked 修改的 diff stat 仍为 `7 files changed, 115 insertions(+), 27 deletions(-)`。
- **产品源码是否修改：否。** 48 个源码文件任务前后 SHA-256 未变；审计仓库 Source 与原项目 Source 一致。
- **历史测试证据是否修改：否。** 未修改测试 JSON、`build.log`、PIE 日志、`log-scan.json`、完成报告或 B-R 审计报告；只重写/更新本任务允许的两个证据文件。
- **删除文件：否。** `Git/new-source-diff.patch` 保留未删；无任何文件删除或覆盖其他文件。

## 五、发布后状态记录

- 本报告与重建后的 `source-diff.patch` 将作为**唯一一个证据修复提交**推送到审计仓库 `origin/main`。
- 提交前 `local HEAD == origin/main == ef06dfbf0e4de0e60db9aa473445b00503f1a2ce`，未推送提交数 = **0**；本次修复提交推送完成后应再次核对本地 HEAD 与远端 main 一致且未推送提交 = 0（最终交付另见对话校验结果）。
- 待发布修复提交的预期内容：来源为可信基线 `43d7bf4...` + 实际源码；完整 Diff 22,572 字节 / `449E56A02D137F3FCDFE50C7550144F3005EC908171506851B11E41D454E1DF4`；校验报告即本文件。

## 六、验收结论

- [x] 十个源码文件全部覆盖（修改 7 + 新增 3，无遗漏/无重复/无无关文件）。
- [x] 七个修改文件差异完整，与可信基线真实 diff 一致。
- [x] 三个新增文件包含完整源码，与真实源码逐字节一致，blob/index 匹配。
- [x] Diff 可正常解析，UTF-8 无 BOM + LF，无空白错误，可对基线干净应用并重建全部 48 个源码文件。
- [x] `Git/new-source-diff.patch` 保留未删未改。
- [x] 产品源码、历史测试证据、原日志、历史报告均未修改；未编译、未跑 PIE；未进入 2.7.1。
- [x] 仅暂存/提交允许的两个证据文件并推送；最终状态见对话交付。

**最终结果：PASS。**
