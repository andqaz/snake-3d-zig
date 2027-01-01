// Кнопка меню игрового HUD. Controls и Overlay используют одну область в координатах Canvas.
// Отступ и высота совпадают со счётчиком, на маленьких экранах оставляем место для касания.
#include "SnakeMode.h"
#include "SceneTheme.h"
#include "Engine/Canvas.h"

FBox2D ASnakeHUD::PauseBounds() const
{
    float X, Y, W, H, Scale;
    Layout(X, Y, W, H, Scale);
    const float Side = FMath::Max(44.f, (Scene.Phone ? 65.f : 51.f) * Scale);
    const float Margin = 18.f * Scale;
    const FVector2D Origin(Canvas->SizeX - SideInset(Scale) - Side, Margin);
    return FBox2D(Origin, Origin + FVector2D(Side, Side));
}

void ASnakeHUD::DrawPauseButton()
{
    const FBox2D Bounds = PauseBounds();
    const float S = Bounds.GetSize().X / 51.f;
    const auto &Theme = FSceneTheme::For(Scene.Biome);
    auto Box = [&](float X, float Y, float W, float H, float Radius, FColor Color) {
        Tile(Bounds.Min.X + X * S, Bounds.Min.Y + Y * S, W * S, H * S, Radius * S,
             FLinearColor::FromSRGBColor(Color));
    };
    const float Radius = 51 * Theme.Corner;
    Box(0, 3, 51, 51, Radius, Theme.Ink.WithAlpha(110));
    Box(0, 0, 51, 51, Radius, MenuHovered ? Theme.Highlight : Theme.Accent);
    const float Rim = MenuHovered ? 2.f : 1.f;
    Box(Rim, Rim, 51 - 2 * Rim, 51 - 2 * Rim, Radius - Rim, MenuHovered ? Theme.Panel : Theme.Ink);
    const FColor Colors[] = {Theme.Highlight, Theme.Accent, FColor(89, 211, 198)};
    for (int Row = 0; Row < 3; ++Row)
    {
        const float Y = 13 + 10 * Row;
        Box(12, Y + 2, 27, 6, 3, FColor(0, 0, 0, 170));
        Box(12, Y, 27, 6, 3, Colors[Row]);
        Box(14, Y, 23, 2, 1, Theme.Paper.WithAlpha(165));
    }
}
