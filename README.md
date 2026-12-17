# NineHeavensRPG Audit — 任务 2.7.0-B / 2.7.0-B-R 源码与证据验收包

本仓库是 NineHeavensRPG 的**只读验收副本**，不是完整游戏工程；未包含游戏资产（Content）、配置、Blueprint、二进制、中间文件或其余项目文档。

## 源码基线

- 原始项目分支：`master`
- 原始项目 HEAD：`43d7bf4b4f5ce19937efa9b5b0a7c6d093844db3`
- 原始项目未配置 Git remote；本仓库是独立验收仓库。

## 内容导航

| 路径 | 内容 |
|---|---|
| `Source/NineHeavensRPG/` | 当前任务相关 C++ 源码（完整目录树镜像，已脱敏检查） |
| `Docs/Task-2.7.0-B-Completion-Report.md` | 任务 2.7.0-B 完成报告 |
| `Docs/Task-2.7.0-B-R-ReadOnly-Audit-Report.md` | 任务 2.7.0-B-R 只读审计报告 |
| `Docs/Evidence/Task-2.7.0-B/` | 原始测试结果 JSON（A01–A10、T01–T18、U01–U18）、Test-Summary、blueprint-load-check、log-scan、编译日志 build.log、PIE 日志 pie-test-log.txt/editor-startup-log.txt、raw 原始输出、测试脚本、source-diff.patch、git-before/after 留档 |
| `Git/project-history.txt` | 原项目完整提交历史（含 --stat --summary；作者邮箱已脱敏） |
| `Git/new-source-diff.patch` | 3 个未跟踪新增 C++ 源码文件的 unified diff（补全 tracked source-diff.patch 未含新增文件的部分） |
| `Git/worktree-status.txt` | 导出时原项目 git status --short -uall 快照（仅相对路径） |
| `SANITIZATION-REPORT.md` | 本次脱敏/编码转换逐文件统计 |

## 验收要点

- 测试 JSON、编译日志、PIE 日志均位于 `Docs/Evidence/Task-2.7.0-B/`：
  - 测试结果：`A01-A10-results.json`、`T01-T18-results.json`、`U01-U18-results.json`、`Test-Summary.json`、`blueprint-load-check.json`、`log-scan.json` 及 `raw/` 原始阶段结果。
  - 编译：`build.log`。
  - PIE：`pie-test-log.txt`、`editor-startup-log.txt` 及 raw stdout/日志。
- 源码差异：`Docs/Evidence/Task-2.7.0-B/source-diff.patch` 覆盖 7 个 tracked 修改文件（+115/−27）；`Git/new-source-diff.patch` 覆盖 3 个未跟踪新增 C++ 文件（NHRPGDamageReceiver.h、NHRPGDamageDispatch.h、NHRPGDamageDispatch.cpp）。
- 提交记录：`Git/project-history.txt` 收录导出时项目全部 14 条提交；本验收仓库自身仅包含验收快照提交。

## 脱敏与只读说明

- 原项目工作区未做任何修改；敏感清洗只作用于本验收副本。
- 已扫描并清除个人用户名、本地绝对路径（用户目录/项目盘符/引擎与构建工具路径）、局域网 IP、UE MachineId/loginid/SessionID 等设备或会话标识，以及潜在邮箱与令牌模式。未发现 API Key、GitHub Token、AWS Key 或私钥。
- 清洗后的占位符包括 `[USER_PROFILE]`、`[PROJECT_ROOT]`、`[UE_ROOT]`、`[BUILD_ENV]`、`[LOCAL_PATH]`、`[REDACTED_USER]`、`[REDACTED_IP]`、`[REDACTED_ID]`、`[REDACTED_EMAIL]`。原日志/报告中的 SHA-256 对应原始未脱敏文件；本仓库脱敏后文件字节与哈希可能不同，属预期。
- `build.log` 等 UTF-16 LE BOM 日志已转码为 UTF-8 以便 GitHub 直接预览；内容与脱敏后原文一致。
- 详见 `SANITIZATION-REPORT.md`。
