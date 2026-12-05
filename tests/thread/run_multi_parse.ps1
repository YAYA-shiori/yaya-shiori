<#
.SYNOPSIS
    複数の VM（multi_load）を別々のスレッドから同時に EVAL させる試験（multi_parse.c）を流す
.DESCRIPTION
    multi_parse.c を VC6 の cl（32bit）でビルドし、-Dll の yaya.dll（32bit）に対して、
    名前の組み合わせ（共通 / 新規 / 両方）× 同期（なし / 全スレッドが同時に request に入る）を -Runs 回ずつ走らせる。
    失敗が 1 回でもあれば終了コード 1。作業は %TEMP%\yaya_multi_parse に写して行う（リポジトリは汚れない）。

    比較の目安（2026-12-05、8 コア）: Tc608-8 は同期ありで 40 回中 5〜9 回失敗（_argv/_argc/_FUNC_NAME_ の名前を
    全 VM で共有した std::string をコピーして、VC6 の参照カウントが壊れていた）。直した版は 0 回。
.EXAMPLE
    pwsh -NoProfile -File tests/thread/run_multi_parse.ps1 -Dll Release\yaya.dll
#>
param(
    [Parameter(Mandatory = $true)][string]$Dll,
    [int]$Runs = 30,
    [int]$Threads = 8,
    [int]$Iterations = 200,
    [string]$WorkDir = (Join-Path $env:TEMP 'yaya_multi_parse')
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (Test-Path -LiteralPath $WorkDir) { Remove-Item -LiteralPath $WorkDir -Recurse -Force }
New-Item -ItemType Directory -Path "$WorkDir\ghost\yaya_base" | Out-Null

# 試験用のゴースト: request が「?? 式」を EVAL する
"charset.dic, UTF-8`r`ncharset.file, UTF-8`r`nlooplimit, 0`r`nfncdepth, 128`r`ndic, mp.dic, UTF-8" | Set-Content "$WorkDir\ghost\yaya.txt" -Encoding UTF8
@"
load
{
}
unload
{
}
request
{
	'!! ' + EVAL(SUBSTR(_argv[0], 3, STRLEN(_argv[0])))
}
"@ | Set-Content "$WorkDir\ghost\mp.dic" -Encoding UTF8

# ビルド（VC6 の cl が PATH で先に見つかる前提。/Fe: の形は VC6 が受け付けない）
Push-Location $WorkDir
try {
    cmd /c "cl /nologo /MT /Fe$WorkDir\multi_parse.exe /Fo$WorkDir\ $here\multi_parse.c user32.lib 2>&1" | Out-Null
} finally { Pop-Location }
if (-not (Test-Path "$WorkDir\multi_parse.exe")) { throw 'multi_parse.exe をビルドできませんでした（VC6 の cl が PATH にあるか）' }

$dll = (Resolve-Path -LiteralPath $Dll).Path
Set-Location -LiteralPath $WorkDir   # 失敗した要求を fail_req.txt として cwd に書くので、リポジトリで走らせない
$bad = 0
foreach ($sync in 0, 1) {
    foreach ($mode in 0, 1, 2) {
        $fail = 0
        for ($i = 0; $i -lt $Runs; $i++) {
            & "$WorkDir\multi_parse.exe" $dll "$WorkDir\ghost" $Threads $Iterations 10 $mode $sync | Out-Null
            if ($LASTEXITCODE -ne 0) { $fail++ }
        }
        $bad += $fail
        "{0}  mode={1} sync={2}: {3} / {4} runs failed" -f $(if ($fail) { 'NG' } else { 'ok' }), $mode, $sync, $fail, $Runs
    }
}
if ($bad) { "FAILED ($bad)"; exit 1 }
'ALL OK'
