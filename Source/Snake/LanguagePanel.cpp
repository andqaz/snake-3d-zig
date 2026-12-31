// Единый экран первого запуска и смены языка. Навигацию клавиатурой и геймпадом обрабатывает Controls.
#include "SnakeMode.h"
#include "SceneTheme.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

void ASnakeHUD::SelectLanguage()
{
    Languages.Current = Selection;
    Profile.Language = Languages.Codes[Selection];
    Profile.Save();
    Open(FirstLanguage ? Page::Home : Page::Options);
    FirstLanguage = false;
    Cue(TEXT("Click"));
}
void ASnakeHUD::LanguagePanel()
{
    const auto &Theme = FSceneTheme::For(Scene.Biome);
    const float W = Canvas->SizeX, H = Canvas->SizeY, S = FMath::Min(W / 870.f, H / 900.f);
    const float X = W * .5f - 336 * S, Y = H * .5f - 194 * S;
    DrawRect(FSceneTheme::Alpha(Theme.Ink, .62f), 0, 0, W, H);
    Tile(X - 32 * S, Y - 132 * S, 736 * S, 606 * S, 31 * S, FSceneTheme::Alpha(Theme.Ink, .96f));
    Text(TEXT("S N A K E"), W * .5f, Y - 94 * S, 18 * S, Theme.Accent, true, true);
    Text(Heading, W * .5f, Y - 48 * S, 38 * S, Theme.Paper, true, true, 650 * S);
    float Mx = 0, My = 0;
    const bool Mouse = PlayerOwner->GetMousePosition(Mx, My);
    const bool Press = PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool Release = PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton);
    const bool Moved = Mouse && Cursor != FVector2D(Mx, My);
    Cursor = {Mx, My};
    for (int I = 0; I < Languages.Names.Num(); ++I)
    {
        const float L = X + (I % 3) * 226 * S, T = Y + (I / 3) * 60 * S;
        const bool Over = Mouse && Mx >= L && Mx < L + 218 * S && My >= T && My < T + 50 * S;
        if (Over && (Moved || Press))
            Selection = I;
        if (Over && Press)
            Held = I;
        if (Over && Release && Held == I)
        {
            Selection = I;
            SelectLanguage();
            return;
        }
        const bool Focused = Selection == I;
        if (I == Languages.Current)
            Tile(L - 2 * S, T - 2 * S, 222 * S, 54 * S, 15 * S, FLinearColor::FromSRGBColor(Theme.Highlight));
        Tile(L, T, 218 * S, 50 * S, 13 * S, FLinearColor::FromSRGBColor(Focused ? Theme.Accent : Theme.Panel));
        Text(Languages.Names[I], L + 109 * S, T + 25 * S, 21 * S, Focused ? Theme.Ink : Theme.Paper, true, true,
             193 * S);
    }
    if (Release)
        Held = -1;
    Text(TEXT("Enter   Выбрать       /       Влево и вправо   Изменить"), W * .5f, Y + 438 * S, 17 * S,
         Theme.Muted, false, true, 645 * S);
}
