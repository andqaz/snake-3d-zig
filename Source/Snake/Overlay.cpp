// Стартовая панель с кинематографическим фоном, типографикой Slate и общим кадрированием интерактивных строк.
#include "SnakeMode.h"
#include "SceneTheme.h"
#include "Engine/Canvas.h"
int ASnakeHUD::MenuRows() const
{
    return Scene.Phone && Rows.Num() > 6 && Canvas->SizeX >= Canvas->SizeY * 1.45f ? (Rows.Num() + 1) / 2
                                                                                   : Rows.Num();
}

float ASnakeHUD::SideInset(float Scale) const
{
    return Scene.Phone ? Canvas->SizeX * .063f : 18.f * Scale;
}

void ASnakeHUD::Layout(float &X, float &Y, float &W, float &H, float &S) const
{
    S = FMath::Min(Canvas->SizeY / 900.f, Canvas->SizeX / 870.f);
    if (Screen == Page::Records)
    {
        W = 302 * S;
        H = 60 * S;
        X = (Canvas->SizeX - W) * .5f;
        Y = Canvas->SizeY * .5f + 330 * S;
        return;
    }
    if (Scene.Phone)
    {
        if (Screen == Page::Play)
        {
            S = FMath::Min(Canvas->SizeY / 535.f, Canvas->SizeX / 1030.f);
            X = Y = W = H = 0;
            return;
        }
        const int Count = MenuRows();
        const bool Split = Count < Rows.Num();
        const float Needed = FMath::Max(600.f, 210.f + 68.f * Count);
        S = FMath::Min(Canvas->SizeY / Needed, Canvas->SizeX / (Split ? 1150.f : 870.f));
        W = 478 * S;
        H = 68 * S;
        X = Split ? (Canvas->SizeX - 2 * W - 24 * S) * .5f : Canvas->SizeX * .072f;
        Y = Canvas->SizeY * .5f + (Screen == Page::Home ? -18.f
                                   : Screen == Page::Result
                                       ? 30.f
                                       : (Screen == Page::Pause ? 85.f : 65.f) - 34.f * Count) *
                                      S;
        return;
    }
    X = FMath::Min(Canvas->SizeX * .072f, 138 * S);
    W = 478 * S;
    H = (Rows.Num() > 8 ? 56 : 68) * S;
    Y = Canvas->SizeY * .5f + (Screen == Page::Home     ? -18
                               : Screen == Page::Result ? 30
                                                        : 72 - H / S * Rows.Num() * .5f) *
                                  S;
}
void ASnakeHUD::Overlay()
{
    const auto &Theme = FSceneTheme::For(Scene.Biome);
    const FColor Paper = Theme.Paper, Muted = Theme.Muted, Accent = Theme.Accent, Gold = Theme.Highlight;
    float X, Y, W, H, S;
    Layout(X, Y, W, H, S);
    float Width = Canvas->SizeX, Height = Canvas->SizeY;
    if (Screen == Page::Language)
    {
        LanguagePanel();
        return;
    }
    if (Screen == Page::Play)
    {
        if (!Scene.Phone && Match.Phase == FSnakeMatch::EPhase::Ready)
        {
            const TCHAR *Keys[] = {TEXT("Стрелки + WASD"), TEXT("Стрелки"), TEXT("WASD"), TEXT("Свои клавиши")};
            Text(Languages.Translate(Keys[Profile.Values[FSnakeProfile::Scheme]]) + TEXT("     /     Esc — ") +
                     Languages.Translate(TEXT("Пауза")),
                 Width * .5f, Height - 18 * S, 18 * S, Paper, true, true);
        }
        ScoreBar(SideInset(S), 18 * S, S);
        ResultFX(S);
        if (Match.Phase == FSnakeMatch::EPhase::Ready || Match.Phase == FSnakeMatch::EPhase::Moving)
            DrawPauseButton();
        return;
    }
    if (Screen == Page::Records)
    {
        RecordsPanel(S);
        Buttons(X, Y, W, H, S);
        return;
    }
    float Fade = FMath::SmoothStep(0., .22, Clock - Opened);
    float End = X + W + 440 * S;
    if (MenuRows() < Rows.Num())
        End += W + 24 * S;
    for (int I = 0; I < 160; I++)
    {
        float T = I / 160.f, A = 1 - FMath::SmoothStep((X + W * .55f) / End, 1.f, T);
        DrawRect(FSceneTheme::Alpha(Theme.Ink, A * .963f), FMath::RoundToFloat(T * End), 0,
                 FMath::RoundToFloat((I + 1) * End / 160.f) - FMath::RoundToFloat(T * End), Height);
    }
    if (Paused || Screen == Page::Result)
        DrawRect(FSceneTheme::Alpha(Theme.Ink, .38f), 0, 0, Width, Height);
    if (Celebrating())
        Fireworks(X + W);
    float Top = Screen == Page::Result  ? Y - 206 * S
                : Screen == Page::Pause ? Y - 171 * S
                : Screen == Page::Home  ? Y - 236 * S
                                        : Y - 145 * S;
    float Shift = (1 - Fade) * 17 * S;
    if (Screen == Page::Home)
        Wordmark(X + Shift, Top + 91 * S, S);
    else
    {
        DrawRect(FLinearColor::FromSRGBColor(Accent), X, Top, 44 * S, 3 * S);
        Text(TEXT("S N A K E"), X + 61 * S, Top, 14 * S, Accent, true);
        Text(Heading, X - 3 * S + Shift, Top + 69 * S, 54 * S, Paper, true, false, W);
    }
    if (Screen == Page::Home)
    {
        Text(TEXT("ЛУЧШИЙ СЧЁТ"), X, Top + 191 * S, 16 * S, Muted, true, false, 145 * S);
        Text(FString::Printf(TEXT("%03d"), Profile.Record()), X + 152 * S, Top + 190 * S, 28 * S, Gold, true);
        DrawRect(FSceneTheme::Alpha(Muted, .4f), X + 226 * S, Top + 190 * S, W - 226 * S, 1);
    }
    if (Screen == Page::Result)
    {
        ScoreBar(X, Top + 105 * S, S);
        Text(Languages.Translate(TEXT("ЛУЧШИЙ СЧЁТ")) + TEXT("   ") + FString::FromInt(Profile.Record()),
             X + 300 * S, Top + 130 * S, 22 * S, Gold, true, false, 175 * S);
        if (NewRecord)
            Text(TEXT("НОВЫЙ РЕКОРД"), X, Top + 172 * S, 21 * S, Gold, true);
    }
    if (Screen == Page::Pause)
        ScoreBar(X, Y - 56 * S, S * .88f);
    Buttons(X, Y, W, H, S);
    if (Screen == Page::Keys)
        Text(TEXT("Выберите направление, чтобы сменить клавишу"), X, Y + H * MenuRows() + 26 * S, 17 * S, Muted,
             false, false, W);
    if (Screen == Page::Graphics)
        Text(TEXT("Трассировка лучей доступна с высокого качества"), X, Y + H * MenuRows() + 21 * S, 16 * S, Muted,
             false, false, W);
    if (!Scene.Phone && Screen == Page::NewGame)
        Text(TEXT("Enter   Выбрать       /       Влево и вправо   Изменить"), X, Height - 56 * S, 16 * S, Muted,
             false, false, W);
    if (Screen == Page::Home)
    {
        const float Right = Width - (Scene.Phone ? SideInset(S) : 24 * S);
        Text(Languages.Translate(TEXT("Версия")) + TEXT(" ") + ProjectVersion, Right, Height - 41 * S, 15 * S,
             Gold, false, false, 410 * S, true);
        Text(TEXT("Copyright © 2026, Andrey Komarov. All Rights Reserved."), Right, Height - 22 * S, 14 * S, Paper,
             false, false, 410 * S, true);
    }
}
void ASnakeHUD::ResultFX(float S)
{
    const auto &Theme = FSceneTheme::For(Scene.Biome);
    double T = Clock - RecordTime;
    float W = Canvas->SizeX, H = Canvas->SizeY;
    if (Match.Phase == FSnakeMatch::EPhase::Dead)
    {
        float D = Match.DefeatAge;

        DrawRect(FSceneTheme::Alpha(Theme.Ink, FMath::SmoothStep(.25f, 1.f, D) * .38f), 0, 0, W, H);
    }
    if (T >= 1.7)
        return;
    float Fade = FMath::Clamp(float(1.7 - T) * 2, 0.f, 1.f);
    for (int I = 0; I < 34; I++)
    {
        float P = I * 2.4f, V = 90 + I % 8 * 25;
        float X = W * .5f + sin(P) * V * T * S, Y = H * .118f + (cos(P) * V * T + 104 * T * T) * S;
        DrawLine(X, Y, X + S * 6 * sin(P), Y + S * 6 * cos(P), FSceneTheme::Alpha(Theme.Highlight, Fade), 2 * S);
    }
    Text(TEXT("НОВЫЙ РЕКОРД"), W * .5f, H * .112f, (20 + 8 * exp(-T * 4)) * S,
         Theme.Highlight.WithAlpha(uint8(255 * Fade)), true, true);
}
