<#
Запускает Unreal AutomationTool для одной настольной платформы ZIG.
Использует копию prepare.ps1 и отдельные каталоги staging, чтобы не заменять
готовую Windows-сборку и не смешивать исполняемые файлы разных архитектур.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Engine,
    [Parameter(Mandatory)][ValidateSet('WinARM64','Linux','LinuxArm64','Win64')][string]$Target,
    [string]$LinuxSDK
)
$ErrorActionPreference = 'Stop'
$work = (Resolve-Path "$PSScriptRoot/../../Saved/Native59").Path
$project = (Resolve-Path "$work/Project/Snake.uproject").Path
$uat = (Resolve-Path "$Engine/Build/BatchFiles/RunUAT.bat").Path
$build = Get-Content "$Engine/Build/Build.version" -Raw | ConvertFrom-Json
if ($build.MajorVersion -ne 5 -or $build.MinorVersion -ne 9) {throw "Требуется Unreal Engine 5.9"}
$platform = if ($Target -like 'Linux*') {$Target} else {'Win64'}
$arch = if ($Target -like '*ARM64') {'arm64'} else {'x64'}
if ($platform -like 'Linux*' -and $LinuxSDK) {
    $env:LINUX_MULTIARCH_ROOT = (Resolve-Path -LiteralPath $LinuxSDK).Path
}
$log = Join-Path $work "$Target.log"
$parameters = @('BuildCookRun', "-project=$project", "-platform=$platform",
    "-clientarchitecture=$arch", '-clientconfig=Shipping', '-build', '-cook',
    '-stage', '-pak', '-nodebuginfo', "-stagingdirectory=$work/Stage-$Target",
    '-unattended', '-nop4', '-utf8output')
& $uat @parameters *> $log
if ($LASTEXITCODE) {
    Get-Content -LiteralPath $log -Tail 26
    throw "Ошибка сборки $Target, журнал $log"
}
Get-Content -LiteralPath $log -Tail 8
