# Sanitization report

> 原项目（本地 Git 仓库）完全未改动；以下仅记录对验收仓库副本的清洗。

| 文件 | 命中并替换 | 编码处理 |
|---|---|---|
| Docs/Task-2.7.0-B-Completion-Report.md | project_root=2, ue_root=2 |  |
| Docs/Task-2.7.0-B-R-ReadOnly-Audit-Report.md | project_root=1 |  |
| Docs/Evidence/Task-2.7.0-B/build.log | user_profile_path=2, project_root=4, ue_root=2, build_env=2, program_files=1 | encoding=utf-16le-bom-to-utf-8 |
| Docs/Evidence/Task-2.7.0-B/editor-startup-log.txt | user_profile_path=15, username=12, project_root=36, ue_root=903, other_g_drive_path=2, private_ipv4=1, machine_session_ids=1, known_machine_id=1 | encoding=utf-8-bom-to-utf-8 |
| Docs/Evidence/Task-2.7.0-B/log-scan.json | known_telemetry_session=1 | encoding=utf-8-bom-to-utf-8 |
| Docs/Evidence/Task-2.7.0-B/pie-test-log.txt | user_profile_path=16, username=12, project_root=36, ue_root=905, other_g_drive_path=2, private_ipv4=1, machine_session_ids=1, known_machine_id=2, known_telemetry_session=1 | encoding=utf-8-bom-to-utf-8 |
| Docs/Evidence/Task-2.7.0-B/T01-T18-results.json | project_root=1 | encoding=utf-8-bom-to-utf-8 |
| Docs/Evidence/Task-2.7.0-B/Test-Summary.json | project_root=2, ue_root=1 | encoding=utf-8-bom-to-utf-8 |
| Docs/Evidence/Task-2.7.0-B/scripts/build_summary_270b.ps1 | project_root=2 | encoding=utf-8-bom-to-utf-8 |
| Docs/Evidence/Task-2.7.0-B/scripts/run_clean_validation.ps1 | user_profile_path=1, project_root=2, ue_root=1 |  |
| Docs/Evidence/Task-2.7.0-B/scripts/u270b_test.py | project_root=1 |  |
