<#
.SYNOPSIS
    ssp_doom の計算（YAYA のインタプリタ）を yaya.exe で測る・結果を比べる
.DESCRIPTION
    ssp_doom の辞書（ghost\master の *.dic と maps\E1M1.txt）を作業用ディレクトリに写し、yaya_base を外して
    bench_doom.dic（request が「?? 式」を EVAL する）を足し、EXE 構成の yaya.exe に DlInit() のあと式を順に実行させる。
    -Set bench  : BenchFrames を 3 回（20 / 200 / 200 フレーム）。1 フレームの ms（avg と、20 フレームごとのブロックの最小）と chk（digest）
    -Set play   : BenchPlay を 2 回（300 フレームずつ）。基準版と digest が一致すること
    -Set phases : 各段の ms
    ゲームは決定的なので、変更の前後で chk / digest が一致することが、結果が変わっていないことの強い確認になる。
    時計は GETTICKCOUNT（約 15.6ms 刻み）で、PC のノイズが大きい。**変更の前後は交互に何度か流して、best_block の最小で比べる**。
.EXAMPLE
    pwsh -NoProfile -File tests/doom/run_doom_bench.ps1 -Exe C:\work\base\yaya.exe -Set play
    pwsh -NoProfile -File tests/doom/run_doom_bench.ps1 -Exe Release_EXE\yaya.exe -Set play
#>
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [string]$Master = 'D:\ssp_src_set\ssp\ghost\ssp_doom\ghost\master',
    [ValidateSet('bench', 'play', 'phases')][string]$Set = 'bench',
    [string]$WorkDir = (Join-Path $env:TEMP 'yaya_doom_bench')
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$yrun = Join-Path $here '..\bench\yrun.ps1'

if (Test-Path $WorkDir) { Remove-Item $WorkDir -Recurse -Force }
New-Item -ItemType Directory -Force "$WorkDir\maps" | Out-Null
Copy-Item "$Master\*.dic" $WorkDir
Copy-Item "$Master\maps\E1M1.txt" "$WorkDir\maps"
Copy-Item "$Master\yaya_variable.cfg" $WorkDir
Copy-Item (Join-Path $here 'bench_doom.dic') $WorkDir
# ゴーストの yaya.txt から yaya_base（SHIORI/3.0 の枠組み）を外し、request だけを持つ bench_doom.dic を足す
$yt = Get-Content "$Master\yaya.txt" -Encoding utf8 | Where-Object { $_ -notmatch 'yaya_base' }
[IO.File]::WriteAllLines("$WorkDir\yaya.txt", [string[]]($yt + 'dic, bench_doom.dic, UTF-8'), (New-Object Text.UTF8Encoding($false)))

$exprs = switch ($Set) {
    'bench'  { @('DlInit()', 'BenchFrames(20)', 'BenchFrames(200)', 'BenchFrames(200)') }
    'play'   { @('DlInit()', 'BenchPlay(300)', 'BenchPlay(300)') }
    'phases' { @('DlInit()', 'BenchPhases(100)', 'BenchPhases(100)') }
}
& $yrun -Exe $Exe -Dir $WorkDir -Exprs $exprs | Format-List | Out-String -Width 4000
