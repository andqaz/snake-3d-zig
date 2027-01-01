// Скруглённые клавиши, стрелки настройки, индикаторы уровня и плавный фокус меню Snake.
#include "SnakeMode.h"
#include "SceneTheme.h"
#include "Engine/World.h"
void ASnakeHUD::Tile(float X, float Y, float W, float H, float Radius, FLinearColor Color)
{
    const int R = FMath::Min(FMath::RoundToInt(Radius), FMath::FloorToInt(FMath::Min(W, H) / 2));
    const float Top = FMath::RoundToFloat(Y), Bottom = FMath::RoundToFloat(Y + H);
    if (Bottom - Top > 2 * R)
        DrawRect(Color, X, Top + R, W, Bottom - Top - 2 * R);
    for (int I = 0; I < R; I++)
    {
        const float Cut = R - FMath::Sqrt(R * R - FMath::Square(R - I - .5f));
        DrawRect(Color, X + Cut, Top + I, W - 2 * Cut, 1);
        DrawRect(Color, X + Cut, Bottom - 1 - I, W - 2 * Cut, 1);
    }
}
void ASnakeHUD::Buttons(float X, float Y, float W, float H, float S)
{
    const auto &Theme = FSceneTheme::For(Scene.Biome);
    const FColor Ink = Theme.Ink, Paper = Theme.Paper, Light = Theme.Muted, Accent = Theme.Accent;
    const bool Icons = Screen == Page::Home || Screen == Page::NewGame || Screen == Page::Options ||
                       Screen == Page::Pause || Screen == Page::Result || Screen == Page::Audio;
    const int Count = MenuRows();
    Focus.SetNumZeroed(Rows.Num());
    for (int I = 0; I < Rows.Num(); I++)
    {
        const Row &R = Rows[I];
        const bool Active = Selection == I, Pressed = Active && Held == I;
        float &F = Focus[I];
        F = FMath::FInterpTo(F, Active ? 1.f : 0.f, GetWorld()->GetDeltaSeconds(), 18);
        const float Enter = FMath::SmoothStep(0., .24, Clock - Opened - .018 * I);
        float L = X + (I / Count) * (W + 24 * S) + S * (F * 5 - (1 - Enter) * 23);
        float Cy = Y + (I % Count + .5f) * H + S * (Pressed ? 2 : 0);
        float Height = H * .84f, Top = Cy - Height / 2, Round = Height * Theme.Corner;
        auto Tint = [&](FColor A, FColor B) {
            return FMath::Lerp(FLinearColor::FromSRGBColor(A), FLinearColor::FromSRGBColor(B), F);
        };
        FLinearColor Border = Tint(Theme.Edge, Theme.Highlight);
        FLinearColor Fill = Tint(Theme.Panel, Accent);
        if (Pressed)
            Fill = Fill * .79f;
        Tile(L, Top + (Pressed ? 1 : 4) * S, W, Height, Round, Tint(Theme.Ink, Theme.Edge));
        Tile(L, Top, W, Height, Round, Border);
        Tile(L + S, Top + S, W - 2 * S, Height - 2 * S, Round - S, Fill);
        DrawRect({1, 1, 1, .11f}, L + Round, Top + S, W - 2 * Round, S);
        const FColor Caption = F > .28f ? Ink : Paper;
        if (Icons)
            Icon(R.Id, L + 31 * S, Cy, S * (1 + .095f * F));
        Text(R.Label, L + (Icons ? 57 : 18) * S, Cy, (Icons ? 22 : 20) * S, Caption, true, false,
             (R.Value.IsEmpty() ? 380
              : Icons           ? 136
                                : 180) *
                 S);
        const auto Switch = FSnakeProfile::AudioSwitch(R.Id);
        const bool Mixer = Switch != FSnakeProfile::Count;
        const bool Muted = Mixer && (!Profile.Values[Switch] || !Profile.Values[R.Id]);
        if (Muted)
        {
            DrawLine(L + 16 * S, Cy - 15 * S, L + 46 * S, Cy + 15 * S, FLinearColor::Black, 5 * S);
            DrawLine(L + 16 * S, Cy - 15 * S, L + 46 * S, Cy + 15 * S,
                     FLinearColor::FromSRGBColor(FColor(255, 106, 70)), 3 * S);
        }
        if (!R.Value.IsEmpty())
        {
            const bool RoundPage = Screen == Page::NewGame;
            Text(R.Value,
                 L + W * (Mixer       ? .856f
                          : RoundPage ? .694f
                                      : .707f),
                 Cy, (RoundPage ? 17 : 18) * S, F > .28f ? Ink : Light, true, true,
                 (Mixer       ? 75
                  : RoundPage ? 194
                              : 182) *
                     S);
            if (Mixer)
            {
                for (int J = 0; J < 10; J++)
                {
                    auto C = FLinearColor::FromSRGBColor(F > .28f ? Ink : Accent);
                    if (Muted || J >= Profile.Values[R.Id])
                        C.A = .21f;
                    Tile(L + W * (.48f + .031f * J), Cy - 9 * S, 10 * S, 18 * S, 3 * S, C);
                }
            }
        }
        const bool Adjust = R.Id < FSnakeProfile::Count;
        if (!Adjust && !R.Value.IsEmpty() && R.Id != DaySettings)
            continue;
        for (int D : {-1, 1})
        {
            if (!Adjust && D < 0)
                continue;
            float Pos = L + W * (D < 0 ? .444f : .942f);
            if (Adjust)
                Tile(Pos - 15 * S, Cy - 15 * S, 30 * S, 30 * S, 30 * S * Theme.Corner,
                     Active ? FSceneTheme::Alpha(Ink, .15f) : FSceneTheme::Alpha(Theme.Edge, .5f));
            for (int Sign : {-1, 1})
                DrawLine(Pos - D * 2.5f * S, Cy + Sign * 5 * S, Pos + D * 2.5f * S, Cy,
                         FLinearColor::FromSRGBColor(F > .28f ? Ink : Light), 2 * S);
        }
    }
}
