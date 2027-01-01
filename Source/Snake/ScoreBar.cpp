// Рисует счёт и активное время партии через общие примитивы меню Unreal Canvas.
#include "SnakeMode.h"
#include "SceneTheme.h"
#include "Engine/Canvas.h"
void ASnakeHUD::ScoreBar(float X, float Y, float S)
{
    const auto &Theme = FSceneTheme::For(Scene.Biome);
    // На экранах около 16:9 длинная плашка заходит на первые клетки поля.
    const bool Stack = Scene.Phone && Screen == Page::Play && Canvas->SizeX < 2.45f * Canvas->SizeY;
    if (Stack)
        S = FMath::Min(S, Canvas->SizeX / 1160.f);
    const float Radius = 51 * Theme.Corner;
    auto Box = [&](float A, float B, float W, float H, float R, FColor C) {
        Tile(X + A * S, Y + B * S, W * S, H * S, R * S, FLinearColor::FromSRGBColor(C));
    };
    auto Stroke = [&](float A, float B, float C, float D, float W, FColor Ink) {
        DrawLine(X + A * S, Y + B * S, X + C * S, Y + D * S, FLinearColor::FromSRGBColor(Ink), W * S);
    };
    const float Width = Stack ? 145 : 265;
    const float Height = Stack ? 102 : 51;
    Box(0, 3, Width, Height, Radius, Theme.Ink.WithAlpha(95));
    Box(0, 0, Width, Height, Radius, Theme.Accent);
    Box(1, 1, Width - 2, Height - 2, Radius - 1, Theme.Ink.WithAlpha(247));
    if (Stack)
        Box(12, 51, Width - 24, 1, 0, Theme.Edge);
    else
        Box(117, 12, 1, 27, 0, Theme.Edge);
    const float Pulse = Match.BiteAge < .32 ? sin(Match.BiteAge * UE_PI / .32) : 0;
    Badge(21, X + 30 * S, Y + 25 * S, (37 + 4 * Pulse) * S);
    Text(FString::Printf(TEXT("%03d"), Match.Score), 78 * S + X, Y + 25 * S, 26 * S, Theme.Paper, true, true);
    const float DialX = Stack ? 30 : 150;
    const float DialY = Stack ? 77 : 26;
    Badge(22, X + DialX * S, Y + (DialY - 1) * S, 40 * S);
    // Стрелка связана с временем активной партии, поэтому останавливается на паузе.
    const double Angle = Match.Elapsed * UE_DOUBLE_PI / 30;
    Stroke(DialX, DialY, DialX + 8 * sin(Angle), DialY - 8 * cos(Angle), 2, Theme.Paper);
    Stroke(DialX, DialY, DialX - 5, DialY - 2, 1.8f, Theme.Highlight);
    Box(DialX - 2, DialY - 2, 4, 4, 2, Theme.Highlight);
    const int Seconds = int(Match.Elapsed);
    Text(FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60), X + (DialX + 57) * S, Y + (DialY - 1) * S,
         24 * S, Theme.Paper, true, true);
}
