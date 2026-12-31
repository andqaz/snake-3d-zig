// Цель сборки Unreal для модуля Snake.
using UnrealBuildTool;
/// <summary>Настройки сборки Game.</summary>
public class SnakeTarget : TargetRules {
 /// <summary>Регистрирует игровой модуль для выбранной платформы.</summary>
 public SnakeTarget(TargetInfo target):base(target){
 Type=TargetType.Game;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("Snake");
 }
}

