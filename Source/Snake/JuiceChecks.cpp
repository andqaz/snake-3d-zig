// Проверка полного цикла сока в упакованной игре. Ключ -SnakeJuiceCheck
// использует тестовый профиль SnakeCheck и сохраняет кадры реального поля.
#include "SnakeMode.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void ASnakeHUD::VerifyJuice(int Frame)
{
    constexpr int FramesPerScene = 146;
    const int Case = Frame / FramesPerScene, Tick = Frame % FramesPerScene;
    if (Case >= 3)
    {
        UE_LOG(LogTemp, Display, TEXT("Fruit juice passed"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto CaptureFrame = [&](const TCHAR *Name) {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Juice%d_%s.png"), Case, Name), true, false);
    };
    if (!Tick)
    {
        auto &V = Profile.Values;
        V[FSnakeProfile::World] = Case == 2 ? Biomes::Dunes : Biomes::Grove;
        V[FSnakeProfile::Weather] = Case == 1 ? FSnakeWeather::Rain : FSnakeWeather::Dry;
        V[FSnakeProfile::Camera] = 1;
        Apply();
        Scene.Climate.Wetness = Scene.Climate.RainAmount = Case == 1 ? 1 : 0;
        StartRound();
        Scene.FruitKind = Case == 2 ? 1 : 0;
        Match.Rate = 1;
        Match.Food = {2, 0};
        Match.Turn({1, 0});
        return;
    }
    auto *Ground = CastChecked<UMaterialInstanceDynamic>(Scene.Stone->GetMaterial(0));
    const bool Painted = Ground->K2_GetScalarParameterValue(TEXT("JuiceActive")) > .5f;
    if (Tick == 2)
        check(!Painted);
    if (Tick == 13)
    {
        check(Match.Score == 1);
        Match.Food = {-4, -4};
        CaptureFrame(TEXT("Flight"));
    }
    if (Tick == 36)
    {
        check(Painted);
        CaptureFrame(TEXT("Impact"));
        Match.Turn({0, 1});
    }
    if (Tick == 64)
    {
        Match.Phase = FSnakeMatch::EPhase::Ready;
        CaptureFrame(TEXT("Trail"));
    }
    if (Tick == 84 || Tick == 110 || Tick == 130)
    {
        FSurface Gloss;
        const double Seconds = Tick == 84 ? 3. : Tick == 110 ? 8. : 14.;
        for (int I = 0; I < int(Seconds * 10); ++I)
            Scene.Juice.Frame(Match, Scene.Climate, Scene.Biome, .1, Gloss);
    }
    if (Tick == 96 || Tick == 122 || Tick == 141)
    {
        check(Painted == (Tick != 141));
        CaptureFrame(Tick == 96 ? TEXT("Soak") : Tick == 122 ? TEXT("Fade") : TEXT("Clean"));
    }
}
#endif
