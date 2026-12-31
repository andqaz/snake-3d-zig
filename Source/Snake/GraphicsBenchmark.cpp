// Подбор настроек Snake по измерениям Unreal. Повторный запуск на том же устройстве пропускает тест.
#include "Profile.h"
#include "Scalability.h"
bool FSnakeProfile::DetectGraphics()
{
    const FString Device = FPlatformMisc::GetPrimaryGPUBrand() + TEXT(" / ") + FPlatformMisc::GetCPUBrand();
    if (!Values[AutoGraphics] || GraphicsDevice == Device)
        return false;
    const auto Quality = Scalability::BenchmarkQualityLevels(3);
    if (!(Quality.CPUBenchmarkResults > 0 && Quality.GPUBenchmarkResults > 0))
    {
        UE_LOG(LogTemp, Warning, TEXT("Graphics benchmark unavailable, keeping current quality"));
        return false;
    }
    Values[Shadows] = FMath::Clamp(Quality.ShadowQuality, 0, 3);
    Values[Reflections] = FMath::Clamp(Quality.ReflectionQuality, 0, 3);
    Values[Indirect] = FMath::Clamp(Quality.GlobalIlluminationQuality, 0, 3);
    Values[Resolution] = 5;
    GraphicsDevice = Device;
    UE_LOG(LogTemp, Display, TEXT("Auto graphics CPU %.1f GPU %.1f tiers %d/%d/%d"), Quality.CPUBenchmarkResults,
           Quality.GPUBenchmarkResults, Values[Shadows], Values[Reflections], Values[Indirect]);
    return true;
}
