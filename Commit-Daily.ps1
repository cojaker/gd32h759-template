<#
  每日代码提交：汇总当天改动，按统一规范生成提交信息并提交/推送

  提交信息规范：
    <类型>(<模块>): <一句话变更内容>
    <空行>
    变更文件:
    - User/xxx.c
    详细说明:
    - 改了什么、为什么改

  类型取值：feat 新功能 / fix 缺陷修复 / refactor 重构 / perf 性能优化
            docs 文档注释 / test 测试代码 / chore 构建与杂项

  用法：
    .\Commit-Daily.ps1 -Type feat -Scope sdram -Summary "新增SDRAM读写自检"
    .\Commit-Daily.ps1 -Type fix -Scope usart -Summary "修复字符串发送末尾未等TC" -Detail "发送结束后等待TC标志，避免最后一个字节被截断"
    .\Commit-Daily.ps1                      # 不传参数则交互式填写
    .\Commit-Daily.ps1 -NoPush              # 只提交不推送
#>
param(
    [ValidateSet('feat','fix','refactor','perf','docs','test','chore')]
    [string]$Type = 'feat',
    [string]$Scope = '',
    [string]$Summary = '',
    [string]$Detail = '',
    [switch]$NoPush
)

$ErrorActionPreference = 'Stop'
$OutputEncoding = [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)

$git = 'git'
if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    $git = 'C:\Program Files\Git\cmd\git.exe'
    if (-not (Test-Path -LiteralPath $git)) {
        Write-Host "未找到 git.exe，请先安装 Git。" -ForegroundColor Red
        exit 4
    }
}

Set-Location -LiteralPath $PSScriptRoot

$isRepo = & $git rev-parse --is-inside-work-tree 2>$null
if ($isRepo -ne 'true') {
    Write-Host "当前目录不是 git 仓库：$PSScriptRoot" -ForegroundColor Red
    exit 3
}

$status = & $git status --porcelain
if (-not $status) {
    Write-Host "没有待提交的改动。" -ForegroundColor Yellow
    exit 0
}

$changed = @()
foreach ($line in $status) {
    $path = $line.Substring(3).Trim()
    if ($path.Contains('->')) { $path = ($path -split '->')[-1].Trim() }
    $changed += $path
}

Write-Host "本次改动 $($changed.Count) 个文件：" -ForegroundColor Cyan
$changed | ForEach-Object { Write-Host "  $_" }

if (-not $Scope) {
    $first = $changed[0] -replace '\\', '/'
    if ($first.Contains('/')) { $Scope = ($first -split '/')[0] } else { $Scope = 'project' }
}
if (-not $Summary) {
    $Summary = Read-Host "一句话变更内容（必填）"
    if (-not $Summary) { Write-Host "变更内容不能为空。" -ForegroundColor Red; exit 2 }
}

$title = "$Type($Scope): $Summary"
$body = "变更文件:`r`n"
$changed | ForEach-Object { $body += "- $_`r`n" }
if ($Detail) { $body += "`r`n详细说明:`r`n$Detail" }

& $git add -A
& $git commit -m $title -m $body
if ($LASTEXITCODE -ne 0) {
    Write-Host "提交失败。" -ForegroundColor Red
    exit $LASTEXITCODE
}

if (-not $NoPush) {
    $remotes = & $git remote
    if ($remotes -contains 'origin') {
        & $git push origin HEAD
        if ($LASTEXITCODE -ne 0) {
            Write-Host "已提交，但推送失败，请检查远程与凭据。" -ForegroundColor Yellow
            exit $LASTEXITCODE
        }
        Write-Host "已推送到 origin。" -ForegroundColor Green
    } else {
        Write-Host "未配置 origin，仅本地提交。" -ForegroundColor Yellow
    }
}

Write-Host "`n提交完成：$title" -ForegroundColor Green