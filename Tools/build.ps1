# Сборка игрового модуля для установленного редактора Unreal Engine.
$engine="$HOME\Epic Games\UE_5.9\Engine"
& "$engine\Build\BatchFiles\Build.bat" SnakeEditor Win64 Development "-Project=$PSScriptRoot\..\Snake.uproject" -WaitMutex
exit $LASTEXITCODE
