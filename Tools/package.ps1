# Упаковка автономной игры Win64 в каталог Release/Windows.
$engine="$HOME\Epic Games\UE_5.9\Engine"
$project=Split-Path $PSScriptRoot
& "$engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$project\Snake.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$project\Release" -unattended -nop4 -utf8output
exit $LASTEXITCODE
