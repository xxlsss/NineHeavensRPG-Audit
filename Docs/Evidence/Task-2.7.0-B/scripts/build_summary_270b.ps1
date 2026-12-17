$ErrorActionPreference = 'Stop'
$root = '[PROJECT_ROOT]'
$ev = Join-Path $root 'Docs\Evidence\Task-2.7.0-B'
$tmp = Join-Path $root 'Saved\Task27'
$a = Get-Content (Join-Path $tmp 'phase-a-27.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$b = Get-Content (Join-Path $tmp 'phase-b-27.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$c = Get-Content (Join-Path $tmp 'phase-c-27.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$d = Get-Content (Join-Path $tmp 'phase-d-27.json') -Raw -Encoding UTF8 | ConvertFrom-Json

function StatusStr($rawPassed) { if ($rawPassed) { 'passed' } else { 'failed' } }

$t09ok = $true
foreach ($m in $a.mana_checks) {
  if ([Math]::Abs(($m.after - $m.before) + $m.expected_cost) -gt 0.001) { $t09ok = $false }
}
$t09 = [ordered]@{
  status = StatusStr $t09ok
  phase = 'A'
  title = '四技能分别扣除正确灵力'
  method = '在四技能各自的真实按键成功施法前后读取 UNHRPGAttributeComponent.Mana（T02/T06/T07/T08）；每项施法前以测试夹具 RestoreMana 回满100'
  checks = $a.mana_checks
  note = '四项独立实测来自同一干净 PIE 会话内对应技能用例；本项为跨用例灵力汇总校验（沿用既有 T09 汇总规则），未追加额外施法'
}

$tests = [ordered]@{}
$tests.T01 = [ordered]@{ status = StatusStr $a.tests.T01.passed; phase = 'A'; raw = $a.tests.T01 }
$tests.T02 = [ordered]@{ status = StatusStr $a.tests.T02.passed; phase = 'A'; raw = $a.tests.T02 }
$tests.T03 = [ordered]@{ status = StatusStr $b.tests.T03.passed; phase = 'B'; raw = $b.tests.T03 }
$tests.T04 = [ordered]@{ status = StatusStr $b.tests.T04.passed; phase = 'B'; raw = $b.tests.T04 }
$tests.T05 = [ordered]@{ status = StatusStr $b.tests.T05.passed; phase = 'B'; raw = $b.tests.T05 }
$tests.T06 = [ordered]@{ status = StatusStr $a.tests.T06.passed; phase = 'A'; raw = $a.tests.T06 }
$tests.T07 = [ordered]@{ status = StatusStr $a.tests.T07.passed; phase = 'A'; raw = $a.tests.T07 }
$tests.T08 = [ordered]@{ status = StatusStr $a.tests.T08.passed; phase = 'A'; raw = $a.tests.T08 }
$tests.T09 = [ordered]@{ status = $t09.status; phase = 'A'; title = $t09.title; method = $t09.method; checks = $t09.checks; note = $t09.note }
$tests.T10 = [ordered]@{ status = StatusStr $b.tests.T10.passed; phase = 'B'; raw = $b.tests.T10 }
$tests.T11 = [ordered]@{ status = StatusStr $b.tests.T11.passed; phase = 'B'; raw = $b.tests.T11 }
$tests.T12 = [ordered]@{ status = StatusStr $b.tests.T12.passed; phase = 'B'; raw = $b.tests.T12 }
$tests.T13 = [ordered]@{ status = StatusStr $b.tests.T13.passed; phase = 'B'; raw = $b.tests.T13 }
$tests.T14 = [ordered]@{ status = StatusStr $d.T14.passed; phase = 'D'; raw = $d.T14 }
$tests.T15 = [ordered]@{ status = StatusStr $c.tests.T15.passed; phase = 'C'; raw = $c.tests.T15 }
$tests.T16 = [ordered]@{ status = StatusStr $c.tests.T16.passed; phase = 'C'; raw = $c.tests.T16 }
$tests.T17 = [ordered]@{ status = StatusStr $c.tests.T17.passed; phase = 'C'; raw = $c.tests.T17 }
$tests.T18 = [ordered]@{ status = StatusStr $d.T18.passed; phase = 'D'; raw = $d.T18 }
$passed = @($tests.Values | Where-Object { $_.status -eq 'passed' }).Count
$failed = @($tests.Values | Where-Object { $_.status -eq 'failed' }).Count
$result = [ordered]@{
  task = '2.7.0-B'
  title = '剑修四技能/普通攻击回归 PIE 测试结果 T01–T18'
  generated_at = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
  source = '原样复用既有 phase_a/b/c/d_2625.py 测试脚本与断言（未修改旧脚本/旧证据）；在最终 2.7.0-B Development Editor 构建上真实 PIE 重跑'
  environment = [ordered]@{
    engine = 'Unreal Engine 5.9.0 (Development Editor build)'
    project = '[PROJECT_ROOT]\NineHeavensRPG.uproject'
    map = '/Game/NineHeavensRPG/Maps/MAP_NHRPG_CombatTest'
    input_method = 'InputToolset.InputToolset.ApplyInput 真实键位注入：LeftMouseButton / One / Two / Three / Four / Escape'
    test_execution = 'Unreal Python via Unreal MCP inside real PIE; no mocks or unit tests substituted'
  }
  sessions = [ordered]@{
    functional_1 = 'PIE 第1轮（干净重启）：Phase A (T01,T02,T06,T07,T08) → Phase B (T03,T04,T05,T10,T11,T12,T13) → Phase C (T15,T17,T16) 同一持续 PIE 会话；T09 由 Phase A 灵力数据汇总'
    functional_2 = 'PIE 第2轮（干净重启）：Phase D (T18 三轮完整循环 → T14 死亡拦截)'
  }
  status_summary = [ordered]@{ total = 18; passed = $passed; failed = $failed; not_executed = 0; partial = 0; all_passed = ($passed -eq 18 -and $failed -eq 0) }
  tests = $tests
  raw_phase_results = @('raw/phase-a-27.json','raw/phase-b-27.json','raw/phase-c-27.json','raw/phase-d-27.json')
}
$result | ConvertTo-Json -Depth 40 | Set-Content (Join-Path $ev 'T01-T18-results.json') -Encoding UTF8
Write-Output ("T_SUMMARY total=18 passed={0} failed={1} all_passed={2}" -f $passed, $failed, ($passed -eq 18 -and $failed -eq 0))
