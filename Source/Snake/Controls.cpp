// Объединяет ввод мыши, клавиатуры и геймпада. Переназначение влияет только на движение.
#include "SnakeMode.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
using Opt = FSnakeProfile;

bool ASnakeHUD::ReadPointer(float &X, float &Y, bool &Pressed, bool &Released)
{
    Pressed = PlayerOwner->WasInputKeyJustPressed(EKeys::TouchKeys[ETouchIndex::Touch1]);
    Released = PlayerOwner->WasInputKeyJustReleased(EKeys::TouchKeys[ETouchIndex::Touch1]);
    bool Down = false;
    PlayerOwner->GetInputTouchState(ETouchIndex::Touch1, X, Y, Down);
    if (Down || Pressed || Released)
        return true;
    Pressed = PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    Released = PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton);
    return PlayerOwner->GetMousePosition(X, Y);
}

void ASnakeHUD::Swipe()
{
    float X, Y;
    bool Down;
    PlayerOwner->GetInputTouchState(ETouchIndex::Touch1, X, Y, Down);
    const FVector2D Point(X, Y);
    if (PlayerOwner->WasInputKeyJustPressed(EKeys::TouchKeys[ETouchIndex::Touch1]))
    {
        GestureStart = Point;
        TrackingSwipe = true;
    }
    if (!TrackingSwipe)
        return;
    const FVector2D Delta = Point - GestureStart;
    const double Threshold = FMath::Min(Canvas->SizeX, Canvas->SizeY) * .045;
    if (Delta.Size() >= Threshold)
    {
        const bool Horizontal = FMath::Abs(Delta.X) > FMath::Abs(Delta.Y);
        Match.Turn(Horizontal ? FIntPoint(Delta.X > 0 ? 1 : -1, 0) : FIntPoint(0, Delta.Y > 0 ? 1 : -1));
        TrackingSwipe = false;
    }
    else if (!Down)
    {
        TrackingSwipe = false;
        Return();
    }
}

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
        float X, Y;
        bool Pressed, Released;
        MenuHovered = ReadPointer(X, Y, Pressed, Released) && PauseBounds().IsInside(FVector2D(X, Y));
        // Касание кнопки не должно одновременно начинать свайп и менять направление.
        if (MenuHovered && Pressed)
        {
            Return();
            return;
        }
        Swipe();
        if (Screen != Page::Play)
            return;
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
        Choose(Opt::AudioSwitch(Rows[Selection].Id) == Opt::Count ? 1 : 0);
        return;
    }
    if ((Move(2) || Move(3)) && Rows[Selection].Id < Opt::Count)
    {
        Choose(Move(2) ? -1 : 1);
        return;
    }
    float X, Y, W, H, S, Mx, My;
    Layout(X, Y, W, H, S);
    bool Pressed, Released;
    if (!ReadPointer(Mx, My, Pressed, Released))
        return;
    bool Changed = Cursor != FVector2D(Mx, My);
    Cursor = {Mx, My};
    if (Mx < X || Mx > X + W || My < Y || My >= Y + H * Rows.Num())
    {
        Held = -1;
        return;
    }
    if (Changed || Pressed)
        Selection = int((My - Y) / H);
    if (Pressed)
        Held = Selection;
    if (Released && Held == Selection)
    {
        Held = -1;
        const auto Switch = Opt::AudioSwitch(Rows[Selection].Id);
        if (Switch != Opt::Count && (Mx < X + W * .40f || (Mx >= X + W * .79f && Mx < X + W * .91f)))
            Choose(0);
        else if (Switch != Opt::Count && Mx > X + W * .47f && Mx < X + W * .79f)
        {
            Profile.Values[Switch] = 1;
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
