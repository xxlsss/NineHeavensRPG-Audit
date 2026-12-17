$ErrorActionPreference = 'Continue'
$root = '[PROJECT_ROOT]'
Set-Location $root
$raw = Join-Path $root 'Saved\Task27\raw'
New-Item -ItemType Directory -Force -Path $raw | Out-Null
$script:mcp = Join-Path $root 'Scripts\UnrealMcp.ps1'

function Mcp-Tool {
    param([string]$Toolset, [string]$Tool, [int]$TimeoutSec = 120)
    $out = powershell.exe -NoProfile -ExecutionPolicy Bypass -File $script:mcp -Toolset $Toolset -Tool $Tool -ArgumentsJson '{}' -TimeoutSec $TimeoutSec 2>&1 | Out-String
    Write-Output ("MCP {0}.{1}: {2}" -f $Toolset, $Tool, $out.Trim())
}

function Run-PyFile {
    param([string]$ScriptPath, [string]$BaseName, [string]$OutJson, [int]$TimeoutSec = 900)
    $so = Join-Path $raw ($BaseName + '-stdout.txt')
    $se = Join-Path $raw ($BaseName + '-stderr.txt')
    $p = Start-Process -FilePath 'powershell.exe' -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $script:mcp, '-PythonFile', $ScriptPath, '-TimeoutSec', [string]$TimeoutSec) -RedirectStandardOutput $so -RedirectStandardError $se -PassThru -Wait -NoNewWindow
    Write-Output ("PY {0}: exit={1} stdout={2} stderr={3}" -f $BaseName, $p.ExitCode, (Get-Item $so).Length, (Get-Item $se).Length)
    if ($p.ExitCode -ne 0) {
        if ((Get-Item $se).Length -gt 0) { Get-Content $se -TotalCount 5 | ForEach-Object { Write-Output ("STDERR " + $_) } }
        return $false
    }
    try {
        $outer = Get-Content $so -Raw -Encoding UTF8 | ConvertFrom-Json
        $inner = $outer.returnValue | ConvertFrom-Json
        $inner | ConvertTo-Json -Depth 60 | Set-Content $OutJson -Encoding UTF8
        return $true
    } catch {
        Write-Output ("PARSE_FAILED {0}: {1}" -f $BaseName, $_.Exception.Message)
        return $false
    }
}

# 0) Fresh editor process (real UE5.9 Development Editor)
$editor = Start-Process -FilePath '[UE_ROOT]\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList '"[PROJECT_ROOT]\NineHeavensRPG.uproject" -nosplash' -PassThru
Write-Output ("START_EDITOR pid={0}" -f $editor.Id)
$ready = $false
for ($i = 0; $i -lt 150; $i++) {
    if (Get-NetTCPConnection -LocalPort 8000 -State Listen -ErrorAction SilentlyContinue) { $ready = $true; break }
    Start-Sleep -Seconds 3
}
Write-Output ("MCP_READY={0}" -f $ready)
if (-not $ready) { throw 'editor MCP not ready' }
Start-Sleep -Seconds 4
powershell.exe -NoProfile -ExecutionPolicy Bypass -File '[USER_PROFILE]\.dsh\skill-bundles\dev-modes\helpers\window-quiet.ps1' -Action hide -ProcessId $editor.Id -WaitSeconds 20 | Out-Null

# 1) Blueprint load / status / CDO check before PIE
Run-PyFile 'Saved\Task27\bp_check.py' 'bp-check-pre' 'Saved\Task27\bp-load-check-pre.json' 180 | Out-Null
Copy-Item (Join-Path $raw 'bp-check-pre-stdout.txt') (Join-Path $root 'Saved\Task27\bp-check-pre-raw.txt') -Force

# 2) A01-A10 regression in fresh PIE
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StartPIE'
Start-Sleep -Seconds 9
Run-PyFile 'Saved\Task262\verify_damage_2624.py' 'A01-A10' 'Saved\Task27\A01-A10-results.json' 600 | Out-Null

# 3) T Phase A/B/C in same PIE (fresh restart)
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StopPIE'
Start-Sleep -Seconds 4
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StartPIE'
Start-Sleep -Seconds 9
Run-PyFile 'Saved\Task262\phase_a_2625.py' 'FinalT-phase_a_2625' 'Saved\Task27\phase-a-27.json' 600 | Out-Null
Run-PyFile 'Saved\Task262\phase_b_2625.py' 'FinalT-phase_b_2625' 'Saved\Task27\phase-b-27.json' 600 | Out-Null
Run-PyFile 'Saved\Task262\phase_c_2625.py' 'FinalT-phase_c_2625' 'Saved\Task27\phase-c-27.json' 600 | Out-Null

# 4) T Phase D in fresh PIE (T18 multi-loop then T14 death)
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StopPIE'
Start-Sleep -Seconds 4
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StartPIE'
Start-Sleep -Seconds 9
Run-PyFile 'Saved\Task262\phase_d_2625.py' 'FinalT-phase_d_2625' 'Saved\Task27\phase-d-27.json' 600 | Out-Null

# 5) U01-U18 in fresh PIE
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StopPIE'
Start-Sleep -Seconds 4
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StartPIE'
Start-Sleep -Seconds 9
Run-PyFile 'Saved\Task27\u270b_test.py' 'U01-U18' 'Saved\Task27\U01-U18-results.json' 900 | Out-Null

# 6) stop PIE, final template dirty/asset check
Mcp-Tool 'EditorToolset.EditorAppToolset' 'StopPIE'
Start-Sleep -Seconds 3
Run-PyFile 'Saved\Task27\bp_check.py' 'bp-check-post' 'Saved\Task27\bp-load-check-post.json' 180 | Out-Null

# 7) close editor gracefully without saving
$p = Get-Process UnrealEditor -ErrorAction SilentlyContinue | Select-Object -First 1
if ($p) {
    $p.CloseMainWindow() | Out-Null
    if (-not $p.WaitForExit(30000)) { Stop-Process -Id $p.Id -Force; Start-Sleep -Seconds 3 }
}
Write-Output ("EDITOR_CLOSED={0}" -f (-not [bool](Get-Process UnrealEditor -ErrorAction SilentlyContinue)))
Start-Sleep -Seconds 2
$log = Join-Path $root 'Saved\Logs\NineHeavensRPG.log'
$dest = Join-Path $root 'Docs\Evidence\Task-2.7.0-B\pie-test-log.txt'
Copy-Item $log $dest -Force
Write-Output ("LOG_ARCHIVED bytes={0}" -f (Get-Item $dest).Length)
