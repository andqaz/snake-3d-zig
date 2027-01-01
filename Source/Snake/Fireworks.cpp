/**
 * Салют на экране поражения. HUD рисует залпы поверх игрового мира.
 * Траектории вычисляются по времени открытия страницы без таймеров и акторов сцены.
 */
#include "SnakeMode.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
enum class ESalvoClip
{
    Rise,
    Pop,
    Bloom,
    Finale
};
struct FSalvo
{
    float Start, X, Y, Radius;
    FColor Color;
    ESalvoClip Burst;
    float Pitch;
};
const FSalvo Salvos[] = {
    {.16f, .42f, .33f, .28f, {255, 179, 48}, ESalvoClip::Bloom, 1.02f},
    {.66f, .75f, .46f, .235f, {53, 226, 255}, ESalvoClip::Pop, .94f},
    {1.14f, .25f, .56f, .205f, {255, 73, 103}, ESalvoClip::Pop, 1.09f},
    {1.94f, .68f, .25f, .202f, {255, 137, 43}, ESalvoClip::Bloom, 1.13f},
    {2.14f, .41f, .39f, .314f, {255, 209, 91}, ESalvoClip::Finale, 1.f},
};
constexpr float LiftTime = .52f;
constexpr float Lifetime = 1.65f;

// Один радиальный профиль служит ядром искры и вытягивается вдоль её следа.
UTexture2D *MakeSpark()
{
    constexpr int32 Size = 64;
    TArray64<uint8> Pixels;
    Pixels.Reserve(Size * Size * 4);
    for (int Y = 0; Y < Size; ++Y)
        for (int X = 0; X < Size; ++X)
        {
            const float R2 =
                FMath::Square((2 * X + 1 - Size) / float(Size)) + FMath::Square((2 * Y + 1 - Size) / float(Size));
            const uint8 Value = FMath::RoundToInt(255.f * FMath::Exp(-7.f * R2));
            Pixels.Append({Value, Value, Value, 255});
        }
    auto *Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None, Pixels);
    if (Texture)
    {
        Texture->SRGB = false;
        Texture->NeverStream = true;
        Texture->UpdateResource();
    }
    return Texture;
}
} // namespace

void ASnakeHUD::LoadSalvoAudio()
{
    for (const TCHAR *Name : {TEXT("SalvoRise"), TEXT("SalvoPop"), TEXT("SalvoBloom"), TEXT("SalvoFinale")})
    {
        const FString Path = FString::Printf(TEXT("/Game/Sounds/%s.%s"), Name, Name);
        SalvoClips.Add(LoadObject<USoundWave>(nullptr, *Path));
    }
}

void ASnakeHUD::UpdateSalvoAudio(double Age)
{
    const float Gain = Profile.Effect(FSnakeProfile::RecordFX) * .072f;
    auto Trigger = [&](ESalvoClip Clip, float At, float Pitch, float Offset) {
        if (Gain <= 0 || PreviousSalvoTime >= At || Age < At || !SalvoClips[int(Clip)])
            return;
        if (auto *Voice = UGameplayStatics::SpawnSound2D(this, SalvoClips[int(Clip)], Gain, Pitch, Offset))
            SalvoChannels.Add(Voice);
    };
    for (const FSalvo &Shell : Salvos)
    {
        // Первая ракета уже летит при открытии экрана. Обрезаем начало свиста,
        // чтобы его конец совпал со вспышкой даже на первом коротком взлёте.
        const float Launch = FMath::Max(0.f, Shell.Start - LiftTime);
        if (Age < Shell.Start)
            Trigger(ESalvoClip::Rise, Launch, 1.f, FMath::Max(0.f, LiftTime + float(Age) - Shell.Start));
        Trigger(Shell.Burst, Shell.Start, Shell.Pitch, 0);
    }
    PreviousSalvoTime = Age;
}

bool ASnakeHUD::Celebrating() const
{
    return Screen == Page::Result && NewRecord && Match.Phase == FSnakeMatch::EPhase::Dead &&
           Clock - Opened < Salvos[UE_ARRAY_COUNT(Salvos) - 1].Start + Lifetime;
}

void ASnakeHUD::Fireworks(float PanelRight)
{
    if (!SparkTexture)
        SparkTexture = MakeSpark();
    if (!SparkTexture)
        return;
    UpdateSalvoAudio(Clock - Opened);
    const float Room = Canvas->SizeX - PanelRight;
    const float Size = FMath::Min(Room, float(Canvas->SizeY));
    const float Unit = Size / 900.f;
    auto Glow = [&](FVector2D P, float W, float H, FLinearColor Color, float Light, float Angle = 0.f) {
        if (Light < .01f)
            return;
        Color *= Light;
        Color.A = 1.f;
        DrawTexture(SparkTexture, P.X - W * .5f, P.Y - H * .5f, W, H, 0, 0, 1, 1, Color, BLEND_Additive, 1, false,
                    Angle, {.5, .5});
    };
    auto Trail = [&](FVector2D A, FVector2D B, float Width, FLinearColor Color, float Light) {
        const FVector2D D = B - A;
        Glow((A + B) * .5, D.Size() * 2.4f + Width, Width, Color, Light,
             FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)));
    };
    const FLinearColor Warm(1.f, .74f, .36f);
    for (const auto &Shell : Salvos)
    {
        const float T = Clock - Opened - Shell.Start;
        if (T < -LiftTime || T >= Lifetime)
            continue;
        const FVector2D Center(PanelRight + Room * Shell.X, Canvas->SizeY * Shell.Y);
        const FLinearColor Tint = FLinearColor::FromSRGBColor(Shell.Color);
        if (T < 0)
        {
            auto Launch = [&](float Age) {
                return Center +
                       FVector2D((Shell.X - .5f) * Room * Age, Canvas->SizeY * (1 - Shell.Y) * Age * (1 + Age));
            };
            const FVector2D Tip = Launch(-T);
            Glow(Tip, 42 * Unit, 42 * Unit, Warm, 1);
            Glow(Tip, 14 * Unit, 14 * Unit, FLinearColor::White, 2);
            for (int I = 0; I < 16; ++I)
            {
                const float Age = I * .011f - T;
                Trail(Launch(Age), Launch(Age + .011f), Unit * (7 - I * .32f), Warm, 1 - I / 16.f);
            }
            continue;
        }
        Glow(Center, Size * .32f, Size * .32f, Tint, 1.5f * FMath::Exp(-9 * T));
        // Спираль Фибоначчи распределяет направления по сфере, глубина влияет на яркость.
        constexpr int Count = 96;
        for (int I = 0; I < Count; ++I)
        {
            const float Z = 2 * (I + .5f) / Count - 1;
            const float Angle = I * 2.399963f + Shell.Start * 13;
            const float Seed = FMath::Frac(I * .618034f + Shell.Start);
            const float End = Lifetime - .53f * Seed;
            if (T >= End)
                continue;
            const FVector2D Velocity = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) *
                                       (Size * Shell.Radius * FMath::Sqrt(1 - Z * Z) * (.72f + .28f * Seed));
            auto Point = [&](float Age) {
                return Center + Velocity * (1 - FMath::Exp(-2.8f * Age)) +
                       FVector2D(.018f * Age, .126f * Age * Age) * Size;
            };
            const float Light = (1 - FMath::SmoothStep(End * .47f, End, T)) * (.82f + .22f * Z) *
                                (.83f + .17f * FMath::Sin(T * 23 + I * 13)) * FMath::SmoothStep(.0f, .085f, T);
            if (Light < .02f)
                continue;
            const FVector2D Tip = Point(T);
            const FLinearColor Color = I % 5 ? Tint : Warm;
            const float Step = FMath::Min(T, .11f + .17f * T) / 6;
            for (int K = 0; K < 6; ++K)
                Trail(Point(T - K * Step), Point(T - (K + 1) * Step), Unit * (5.5f - K * .55f), Color,
                      Light * (1 - K / 6.f));
            Glow(Tip, 23 * Unit, 23 * Unit, Color, Light * .52f);
            Glow(Tip, 8 * Unit, 8 * Unit, Color + FLinearColor::White * .6f, Light * 1.8f);
        }
    }
}
