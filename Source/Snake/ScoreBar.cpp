// Рисует счёт и активное время партии через общие примитивы меню Unreal Canvas.
#include "SnakeMode.h"
#include "SceneTheme.h"
void ASnakeHUD::ScoreBar(float X, float Y, float S)
{
    const auto &Theme = FSceneTheme::For(Scene.Biome);
    const float Radius = 51 * Theme.Corner;
    auto Box = [&](float A, float B, float W, float H, float R, FColor C) {
        Tile(X + A * S, Y + B * S, W * S, H * S, R * S, FLinearColor::FromSRGBColor(C));
    };
    auto Stroke = [&](float A, float B, float C, float D, float W, FColor Ink) {
        DrawLine(X + A * S, Y + B * S, X + C * S, Y + D * S, FLinearColor::FromSRGBColor(Ink), W * S);
    };
    Box(0, 3, 265, 51, Radius, Theme.Ink.WithAlpha(95));
    Box(0, 0, 265, 51, Radius, Theme.Accent);
    Box(1, 1, 263, 49, Radius - 1, Theme.Ink.WithAlpha(247));
    Box(117, 12, 1, 27, 0, Theme.Edge);
    const float Pulse = Match.BiteAge < .32 ? sin(Match.BiteAge * UE_PI / .32) : 0;
    Badge(21, X + 30 * S, Y + 25 * S, (37 + 4 * Pulse) * S);
    Badge(22, X + 150 * S, Y + 25 * S, 40 * S);
    // Стрелка связана с временем активной партии, поэтому останавливается на паузе.
    const double Angle = Match.Elapsed * UE_DOUBLE_PI / 30;
    Stroke(150, 26, 150 + 8 * sin(Angle), 26 - 8 * cos(Angle), 2, Theme.Paper);
    Stroke(150, 26, 145, 24, 1.8f, Theme.Highlight);
    Box(148, 24, 4, 4, 2, Theme.Highlight);
    int Seconds = int(Match.Elapsed);
    Text(FString::Printf(TEXT("%03d"), Match.Score), 78 * S + X, Y + 25 * S, 26 * S, Theme.Paper, true, true);
    Text(FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60), X + 207 * S, Y + 25 * S, 24 * S,
         Theme.Paper, true, true);
}
