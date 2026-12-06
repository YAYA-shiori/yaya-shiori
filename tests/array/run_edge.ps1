<#
.SYNOPSIS
    配列・ハッシュの要素の読み書きの回帰試験: edge.dic の関数を yaya.exe（EXE 構成）で実行し、結果を行ごとに出す
.DESCRIPTION
    -Out で出力を保存し、-Baseline に以前の出力を渡すと違う行だけを表示する（差があれば終了コード 1）。
    あわせて、yaya_log.txt（警告・エラーの記録）も比べる。
.EXAMPLE
    pwsh -NoProfile -File tests/array/run_edge.ps1 -Exe Release_EXE\yaya.exe -Out before.txt
    pwsh -NoProfile -File tests/array/run_edge.ps1 -Exe Release_EXE\yaya.exe -Baseline before.txt
#>
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [string]$Out,
    [string]$Baseline,
    [string]$WorkDir = (Join-Path $env:TEMP 'yaya_array_test')
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$yrun = Join-Path $here '..\bench\yrun.ps1'

if (Test-Path $WorkDir) { Remove-Item $WorkDir -Recurse -Force }
New-Item -ItemType Directory -Force $WorkDir | Out-Null
Copy-Item (Join-Path $here 'edge.dic'), (Join-Path $here 'yaya.txt') $WorkDir -Force

$src = Get-Content (Join-Path $here 'edge.dic') -Encoding utf8
$exprs = @(foreach ($l in $src) { if ($l -match '^E\.(\w+)\s*$' -and $l -notmatch '^E\.(S|J|Two|Inc|Mut|WSet|WGet)\s*$') { $Matches[1] } }) | ForEach-Object { "E.$_()" }
$rows = & $yrun -Exe $Exe -Dir $WorkDir -Exprs $exprs
$lines = @(foreach ($r in $rows) { if ($r.Expr -ne '(load)') { '{0} => {1}' -f $r.Expr, $r.Result } })
$logf = Join-Path $WorkDir 'yaya_log.txt'
if (Test-Path $logf) {
    # 時刻などの揺れる部分を除いて、警告・エラーの行だけ比べる
    $lines += @(Get-Content $logf -Encoding utf8 | Where-Object { $_ -match '^\[?[WEN]\d{4}|warning|error' -or $_ -match 'W\d{4}|E\d{4}' } | ForEach-Object { 'LOG: ' + ($_ -replace '^\d[\d/: .-]*', '') })
}

if ($Out) {
    [IO.File]::WriteAllLines($Out, [string[]]$lines, (New-Object Text.UTF8Encoding($false)))
}
$lines | Write-Host

if ($Baseline) {
    $a = @(Get-Content $Baseline -Encoding utf8)
    $diff = 0
    for ($i = 0; $i -lt [math]::Max($a.Count, $lines.Count); $i++) {
        if ($a[$i] -ne $lines[$i]) { $diff++; Write-Host ('BASE: ' + $a[$i]); Write-Host ('NEW : ' + $lines[$i]) }
    }
    Write-Host ("compared {0} lines: {1} differences" -f $lines.Count, $diff)
    if ($diff) { exit 1 }
}
