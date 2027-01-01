/**
 * Проверяет суточные настройки, ход часов, источники теней и движение кожи.
 * Вызывается из SnakeCheck только с отдельным тестовым профилем.
 */
#include "SnakeMode.h"
#include "Components/DirectionalLightComponent.h"
#include "UnrealClient.h"
#include "FruitCatalog.h"
#include "Materials/MaterialInstanceDynamic.h"

#if !UE_BUILD_SHIPPING
void ASnakeHUD::VerifyLighting(int Tick)
{
    using Opt = FSnakeProfile;
    auto &V = Profile.Values;
    auto &Light = Scene.Lighting;
    auto CaptureFrame = [](const FString &Name) {
        FScreenshotRequest::RequestScreenshot(Name + TEXT(".png"), true, false);
    };
    if (Tick == 0)
    {
        V[Opt::DayCycle] = 0;
        V[Opt::TimeOfDay] = FDaylight::Noon;
        V[Opt::CycleLength] = 2;
        V[Opt::World] = Biomes::Steppe;
        V[Opt::Weather] = FSnakeWeather::Dry;
        V[Opt::Shadows] = 3;
        V[Opt::AntiAlias] = 3;
        V[Opt::Camera] = 1;
        Apply();
        Open(Page::NewGame);
        Selection = 5;
        Choose(1);
        check(Screen == Page::Lighting);
        Choose(1);
        Selection = 2;
        Choose(1);
        Opt Saved;
        Saved.Load();
        check(Saved.Values[Opt::DayCycle] == 1 && Saved.Values[Opt::CycleLength] == 3);
    }
    if (Tick == 28)
    {
        CaptureFrame(TEXT("DaySettings"));
        check(Light.Hour() > 12.);
        for (int I = 0; I < UE_ARRAY_COUNT(FDaylight::Minutes); ++I)
        {
            Light.Configure(FDaylight::Night, false, I);
            Light.Configure(FDaylight::Night, true, I);
            Light.Update(0, Scene.Biome, Scene.Climate);
            check(Light.Hour() == 0);
            Light.Update(15. * FDaylight::Minutes[I], Scene.Biome, Scene.Climate);
            check(FMath::IsNearlyEqual(Light.Hour(), 6., .00001));
            Light.Update(45. * FDaylight::Minutes[I], Scene.Biome, Scene.Climate);
            check(Light.Hour() < .00001 || Light.Hour() > 23.99999);
        }
    }
    if (Tick >= 44 && Tick < 524)
    {
        const int Clip = (Tick - 44) / 24, World = Clip / 4, Phase = Clip % 4;
        if ((Tick - 44) % 24 == 0)
        {
            V[Opt::DayCycle] = 0;
            V[Opt::World] = World;
            V[Opt::TimeOfDay] = Phase;
            Apply();
            StartRound();
        }
        if ((Tick - 44) % 24 == 22)
        {
            const bool Night = Phase == FDaylight::Night;
            UE_LOG(LogTemp, Display, TEXT("Lighting %d phase %d hour %.2f sun %d %.2f moon %d %.2f"), World, Phase,
                   Light.Hour(), Light.Sun->IsVisible(), Light.Sun->Intensity, Light.Moon->IsVisible(),
                   Light.Moon->Intensity);
            check(Light.Sun->IsVisible() != Night && Light.Moon->IsVisible() == Night);
            CaptureFrame(FString::Printf(TEXT("Daylight%d_%d"), World, Phase));
        }
    }
    if (Tick == 524)
    {
        V[Opt::TimeOfDay] = FDaylight::Noon;
        Apply();
        StartRound();
        Match.Cells = {{-3, 2}, {-3, 1}, {-3, 0}, {-3, -1}, {-3, -2}, {-3, -3}, {-3, -4}, {-3, -5}, {-3, -6}};
        Match.Food = {6, -6};
        Match.Turn({1, 0});
    }
    if (Tick >= 567 && Tick <= 572)
    {
        const auto *Section = Scene.Body->GetProcMeshSection(0);
        check(Section && Section->ProcVertexBuffer.ContainsByPredicate(
                             [](const FProcMeshVertex &Vertex) { return Vertex.UV1.SizeSquared() > 1.; }));
        CaptureFrame(FString::Printf(TEXT("SkinTurn%d"), Tick - 567));
    }
    if (Tick == 578)
    {
        UE_LOG(LogTemp, Display, TEXT("Daylight and skin motion passed"));
        V[Opt::Weather] = FSnakeWeather::Rain;
        Apply();
        StartRound();
    }
    // Проверяем все виды на мокром поле при включённых тенях, в движении и с TSR.
    constexpr int Begin = 728, FramesPerFruit = 24;
    if (Tick >= Begin)
    {
        const int Index = (Tick - Begin) / FramesPerFruit;
        if (Index == Biomes::Count * Fruits::Count)
        {
            UE_LOG(LogTemp, Display, TEXT("Fruit shadows passed"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        const int World = Index / Fruits::Count, Fruit = Index % Fruits::Count;
        const int Frame = (Tick - Begin) % FramesPerFruit;
        if (Frame == 0)
        {
            if (Fruit == 0)
            {
                V[Opt::World] = World;
                Apply();
            }
            StartRound();
            Scene.FruitKind = Fruit;
            Scene.ExtraKind = (Fruit + 1) % Fruits::Count;
            Match.Extra = {{-3, -3}, 20};
            Match.ExtraAge = 1;
            Match.Turn({1, 0});
        }
        else
        {
            check(Scene.Climate.Wetness > .95f && Scene.Produce->IsVisible() && Scene.Produce->CastShadow);
            auto *Ground = CastChecked<UMaterialInstanceDynamic>(Scene.Stone->GetMaterial(0));
            const FLinearColor Base = Ground->K2_GetVectorParameterValue(TEXT("FruitContact"));
            const FLinearColor Projected = Ground->K2_GetVectorParameterValue(TEXT("FruitProjection"));
            check(Base.A > .45f && Base.B > 0 && Projected.A > .04f);
            const auto Extra = Ground->K2_GetVectorParameterValue(TEXT("ExtraFruitContact"));
            check(Scene.ExtraProduce->IsVisible() && Scene.ExtraProduce->CastShadow && Extra.A > .45f);
            const FVector Other = Scene.ExtraProduce->GetComponentLocation();
            check(FVector2D(Other.X - Extra.R, Other.Y - Extra.G).Size() < 12.);
            const FVector P = Scene.Produce->GetComponentLocation();
            check(FVector2D(P.X - Base.R, P.Y - Base.G).Size() < 12.);
            if (Frame == FramesPerFruit - 1)
                CaptureFrame(FString::Printf(TEXT("WetFruit%d_%d"), World, Fruit));
        }
    }
}
#endif
