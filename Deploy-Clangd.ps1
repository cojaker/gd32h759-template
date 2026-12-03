<#
  clangd 工程配置一键部署（Trae / VS Code）
  生成：<工程根目录>\.clangd
  说明：只影响 IDE 的代码补全/跳转/诊断，Keil 编译不读取该文件。
        需要安装扩展 llvm-vs-code-extensions.vscode-clangd。

  用法（在工程根目录执行）：
    powershell -NoProfile -ExecutionPolicy Bypass -File .\Deploy-Clangd.ps1

  可选参数：
    -Root <目录>   指定工程根目录（默认脚本所在目录）
    -NoCheck       跳过 clangd 验证
#>
param(
    [string]$Root = $PSScriptRoot,
    [switch]$NoCheck
)

$ErrorActionPreference = 'Stop'
$OutputEncoding = [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)

if (-not $Root) { $Root = (Get-Location).Path }
$Root = [IO.Path]::GetFullPath($Root)

# ---------- 1. 校验固件库目录 ----------
$cmsis  = Join-Path $Root 'Firmware\CMSIS\GD\GD32H7xx\Include'
$periph = Join-Path $Root 'Firmware\GD32H7xx_standard_peripheral\Include'
$user   = Join-Path $Root 'User'

$missing = @()
foreach ($p in @($cmsis, $periph, $user)) {
    if (-not (Test-Path -LiteralPath $p)) { $missing += $p }
}
if ($missing.Count -gt 0) {
    Write-Host "以下目录不存在，请确认 -Root 指向工程根目录：" -ForegroundColor Red
    $missing | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
    exit 3
}

Write-Host "工程根目录: $Root" -ForegroundColor Cyan

# ---------- 2. 生成 .clangd ----------
$cmsisF  = $cmsis.Replace('\', '/')
$periphF = $periph.Replace('\', '/')
$userF   = $user.Replace('\', '/')

# Keil 用 ARMCLANG 编译，标准库头文件（stdio.h 等）在 ARMCLANG\include 下
function Find-ArmclangInclude {
    $cands = @()
    if ($env:KEIL_UV4) { $cands += (Join-Path (Split-Path (Split-Path $env:KEIL_UV4 -Parent) -Parent) 'ARMCLANG\include') }
    $cands += @('C:\Keil_v5\ARM\ARMCLANG\include', 'C:\Keil\ARM\ARMCLANG\include')
    foreach ($k in @('HKLM:\SOFTWARE\WOW6432Node\Keil\Products\MDK',
                     'HKLM:\SOFTWARE\Keil\Products\MDK',
                     'HKCU:\SOFTWARE\Keil\Products\MDK')) {
        try {
            $p = (Get-ItemProperty -Path $k -ErrorAction Stop).Path
            if ($p) { $cands += (Join-Path $p 'ARM\ARMCLANG\include') }
        } catch { }
    }
    foreach ($c in $cands) {
        if ($c -and (Test-Path -LiteralPath $c)) { return $c }
    }
    return $null
}

$armclang = Find-ArmclangInclude
$addLines = @(
    '    - --target=arm-none-eabi',
    '    - -mcpu=cortex-m7',
    '    - -mthumb',
    '    - -DGD32H7XX',
    '    - -D__ARMCC_VERSION=6120000',
    ('    - -I' + $cmsisF),
    ('    - -I' + $periphF),
    ('    - -I' + $userF)
)
if ($armclang) {
    $addLines += ('    - -isystem' + $armclang.Replace('\', '/'))
    Write-Host "ARMCLANG 头文件: $armclang" -ForegroundColor Cyan
} else {
    Write-Host "未找到 ARMCLANG\include，stdio.h 等标准库头文件可能报错。" -ForegroundColor Yellow
}

$clangdText = @"
Diagnostics:
  Suppress:
    - unused-includes

CompileFlags:
  Add:
$($addLines -join "`r`n")
"@

$clangdPath = Join-Path $Root '.clangd'
if (Test-Path -LiteralPath $clangdPath) {
    $bak = "$clangdPath.bak_" + (Get-Date -Format 'yyyyMMddHHmmss')
    Copy-Item -LiteralPath $clangdPath -Destination $bak
    Write-Host "已备份原 .clangd -> $bak" -ForegroundColor Yellow
}
[IO.File]::WriteAllText($clangdPath, $clangdText, (New-Object System.Text.UTF8Encoding($false)))
Write-Host "已生成: $clangdPath" -ForegroundColor Green

# ---------- 3. 查找 clangd 并验证 ----------
function Find-Clangd {
    $cmd = Get-Command clangd -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    $roots = @(
        (Join-Path $env:APPDATA 'Trae CN\User\globalStorage'),
        (Join-Path $env:APPDATA 'Trae\User\globalStorage'),
        (Join-Path $env:APPDATA 'Code\User\globalStorage')
    ) | Where-Object { Test-Path -LiteralPath $_ }

    foreach ($r in $roots) {
        $exe = Get-ChildItem -LiteralPath $r -Recurse -Filter 'clangd.exe' -File -ErrorAction SilentlyContinue |
               Select-Object -First 1
        if ($exe) { return $exe.FullName }
    }
    return $null
}

if (-not $NoCheck) {
    $clangd = Find-Clangd
    if (-not $clangd) {
        Write-Host "未找到 clangd.exe（扩展安装后首次打开工程会自动下载），已跳过验证。" -ForegroundColor Yellow
    } else {
        $targets = @()
        foreach ($n in @('main.c', 'led.c', 'gd32h7xx_it.c')) {
            $f = Join-Path $user $n
            if (Test-Path -LiteralPath $f) { $targets += $f }
        }

        if ($targets.Count -eq 0) {
            Write-Host "User 目录下没有可验证的 .c 文件，已跳过验证。" -ForegroundColor Yellow
        } else {
            Write-Host "`n开始 clangd 验证..." -ForegroundColor Cyan
            $failed = $false
            # clangd 把进度/结果写到 stderr，PowerShell 5 会转成 NativeCommandError，
            # 这里临时放宽 ErrorActionPreference，否则上面的 Stop 会直接中断
            $prevEap = $ErrorActionPreference
            $ErrorActionPreference = 'Continue'
            foreach ($t in $targets) {
                Write-Host "== $t"
                $out = @(& $clangd --check=$t 2>&1 | ForEach-Object { $_.ToString() })
                $out | Where-Object { $_ -match '^E\[|All checks' } | ForEach-Object { Write-Host $_ }
                if ($out -match 'All checks completed, 0 errors') {
                    Write-Host "   OK" -ForegroundColor Green
                } else {
                    $failed = $true
                }
            }
            $ErrorActionPreference = $prevEap
            if ($failed) {
                Write-Host "`n存在 clangd 报错，请检查上面的输出。" -ForegroundColor Red
                exit 5
            }
        }
    }
}

Write-Host "`n完成。若 IDE 里仍有波浪线，执行命令：clangd: Restart language server。" -ForegroundColor Green
