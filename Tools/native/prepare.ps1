<#
Создаёт отдельную рабочую копию проекта ZIG для сборки Unreal 5.9.
Переносит только необходимые для игры файлы и исключает локальные параметры
Android File Server из передаваемого проекта. Рабочий проект не изменяется.
#>
[CmdletBinding()]
param([string]$Destination)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
if (!$Destination) { $Destination = Join-Path $root 'Saved/Native59/Project' }
if (Test-Path -LiteralPath $Destination) { throw "Каталог уже существует: $Destination" }
New-Item -ItemType Directory -Path $Destination -Force | Out-Null
foreach ($name in 'Source','Content','Config') {
    Copy-Item -LiteralPath (Join-Path $root $name) -Destination $Destination -Recurse
}
$build = New-Item -ItemType Directory -Path "$Destination/Build/Windows" -Force
foreach ($asset in 'Application.ico','Snake.png') {
    Copy-Item -LiteralPath "$root/Build/Windows/$asset" -Destination $build.FullName
}
$project = Get-Content "$root/Snake.uproject" -Raw | ConvertFrom-Json
$project.EngineAssociation = '5.9'
$project | ConvertTo-Json -Depth 8 | Set-Content "$Destination/Snake.uproject" -Encoding utf8NoBOM
$config = "$Destination/Config/DefaultEngine.ini"
$content = Get-Content $config -Raw
$content -replace '(?ms)^\[/Script/AndroidFileServerEditor\.AndroidFileServerRuntimeSettings\].*?(?=^\[|\z)','' |
    Set-Content $config -Encoding utf8NoBOM
Copy-Item "$root/LICENSE.md" $Destination
Write-Output (Resolve-Path "$Destination/Snake.uproject").Path
