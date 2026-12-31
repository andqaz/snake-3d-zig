// Объединяет ввод мыши, клавиатуры и геймпада. Переназначение влияет только на движение.
#include "SnakeMode.h"
#include "GameFramework/PlayerController.h"
using Opt = FSnakeProfile;
void ASnakeHUD::Controls()
{
    auto Hit = [&](FKey K) { return PlayerOwner->WasInputKeyJustPressed(K); };
    if (Capture >= 0)
    {
        if (Hit(EKeys::Escape))
        {
            Capture = -1;
            BuildRows();
            return;
        }
        TArray<FKey> Keys;
        EKeys::GetAllKeys(Keys);
        for (auto K : Keys)
        {
            if (!K.IsBindableToActions() || K.IsMouseButton() || K.IsGamepadKey() || K.IsAxis1D() ||
                K == EKeys::P || K == EKeys::Enter || K == EKeys::SpaceBar || !Hit(K))
                continue;
            for (auto &Bound : Profile.Custom)
                if (Bound == K)
                    Bound = Profile.Custom[Capture];
            Profile.Custom[Capture] = K;
            Profile.Values[Opt::Scheme] = 3;
            Profile.Save();
            Capture = -1;
            BuildRows();
            break;
        }
        return;
    }
    if (Hit(EKeys::Escape) || Hit(EKeys::Gamepad_Special_Right) || Hit(EKeys::Gamepad_FaceButton_Right) ||
        (Hit(EKeys::P) && (Screen == Page::Play || Screen == Page::Pause)) || Hit(EKeys::RightMouseButton))
    {
        Return();
        return;
    }
    const bool OK = Hit(EKeys::Enter) || Hit(EKeys::SpaceBar) || Hit(EKeys::Gamepad_FaceButton_Bottom);
    const FKey Arrows[] = {EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right};
    const FKey Letters[] = {EKeys::W, EKeys::S, EKeys::A, EKeys::D};
    const FKey Pad[] = {EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left,
                        EKeys::Gamepad_DPad_Right};
    const FKey Stick[] = {EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down,
                          EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftStick_Right};
    int Scheme = Screen == Page::Play ? Profile.Values[Opt::Scheme] : 0;
    auto Move = [&](int I) {
        return Hit(Pad[I]) || Hit(Stick[I]) ||
               (Scheme == 3 ? Hit(Profile.Custom[I])
                            : ((Scheme != 2 && Hit(Arrows[I])) || (Scheme != 1 && Hit(Letters[I]))));
    };
    if (Screen == Page::Language)
    {
        const int Count = Languages.Names.Num();
        const int Shift = Move(0) ? -3 : Move(1) ? 3 : Move(2) ? -1 : Move(3) ? 1 : 0;
        if (Shift)
        {
            Selection = (Selection + Count + Shift) % Count;
            Cue(TEXT("Click"));
        }
        if (OK)
            SelectLanguage();
        return;
    }
    if (Screen == Page::Play)
    {
        const FIntPoint D[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
        for (int I = 0; I < 4; I++)
            if (Move(I))
                Match.Turn(D[I]);
        if (OK && Match.Phase == FSnakeMatch::EPhase::Ready)
            Match.Turn({1, 0});
        return;
    }
    if (Screen == Page::Result && Hit(EKeys::R))
    {
        StartRound();
        return;
    }
    if (Move(0) || Move(1))
    {
        Selection = (Selection + Rows.Num() + (Move(1) ? 1 : -1)) % Rows.Num();
        Cue(TEXT("Click"));
    }
    if (OK)
    {
        Choose(1);
        return;
    }
    if ((Move(2) || Move(3)) && Rows[Selection].Id < Opt::Count)
    {
        Choose(Move(2) ? -1 : 1);
        return;
    }
    float X, Y, W, H, S, Mx, My;
    Layout(X, Y, W, H, S);
    if (!PlayerOwner->GetMousePosition(Mx, My))
        return;
    bool Changed = Cursor != FVector2D(Mx, My);
    Cursor = {Mx, My};
    if (Mx < X || Mx > X + W || My < Y || My >= Y + H * Rows.Num())
    {
        Held = -1;
        return;
    }
    if (Changed || Hit(EKeys::LeftMouseButton))
        Selection = int((My - Y) / H);
    if (Hit(EKeys::LeftMouseButton))
        Held = Selection;
    if (PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton) && Held == Selection)
    {
        Held = -1;
        if (Screen == Page::Audio && Rows[Selection].Id < Opt::Count && Mx > X + W * .47f && Mx < X + W * .79f)
        {
            Profile.Values[Rows[Selection].Id] =
                FMath::Clamp(FMath::RoundToInt((Mx - X - W * .47f) / (W * .032f)), 0, 10);
            Apply();
            Profile.Save();
            BuildRows();
            Cue(TEXT("Click"));
        }
        else
            Choose(Mx >= X + W * .34f && Mx < X + W * .56f ? -1 : 1);
        return;
    }
    if (Rows[Selection].Id < Opt::Count && (Hit(EKeys::MouseScrollDown) || Hit(EKeys::MouseScrollUp)))
        Choose(Hit(EKeys::MouseScrollUp) ? 1 : -1);
}
