// Цель сборки Unreal для модуля Snake.
using UnrealBuildTool;
/// <summary>Настройки сборки Editor.</summary>
public class SnakeEditorTarget : TargetRules {
 /// <summary>Регистрирует игровой модуль для выбранной платформы.</summary>
 public SnakeEditorTarget(TargetInfo target):base(target){
 Type=TargetType.Editor;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("Snake");
 }
}

