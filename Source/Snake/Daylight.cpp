/**
 * Суточное освещение игрового поля на равноденствие.
 * Учитывает широту и ориентацию каждой сцены, влажность воздуха и осадки.
 * Солнце и Луна поочерёдно создают тени, в сумерках поле освещает небо.
 */
#include "Daylight.h"
#include "Biomes.h"
#include "Weather.h"
#include "Components/DirectionalLightComponent.h"

namespace
{
struct FRegion
{
    double Latitude, North;
    FLinearColor Noon, Dusk, Moon;
};

const FRegion Regions[] = {
    {31, 36, {1, .89f, .68f}, {1, .44f, .2f}, {.36f, .67f, 1}},
    {37, 121, {1, .68f, .42f}, {1, .26f, .09f}, {.56f, .55f, 1}},
    {62, 206, {.72f, .85f, 1}, {1, .53f, .42f}, {.4f, .75f, 1}},
    {24, 125, {1, .83f, .57f}, {1, .36f, .1f}, {.51f, .61f, 1}},
    {47, 48, {1, .87f, .65f}, {1, .39f, .14f}, {.41f, .62f, 1}},
};
static_assert(UE_ARRAY_COUNT(Regions) == Biomes::Count);

void KeyLight(UDirectionalLightComponent *Light, FVector Ray, FLinearColor Tint, float Power, float Angle)
{
    if (Power <= .0001f)
    {
        if (Light->IsVisible())
            Light->SetVisibility(false);
        return;
    }
    Light->SetWorldRotation(Ray.Rotation());
    Light->SetLightColor(Tint);
    Light->SetIntensity(Power);
    Light->SetLightSourceAngle(Angle);
    if (!Light->IsVisible())
        Light->SetVisibility(true);
}
} // namespace

void FDaylight::Configure(int Start, bool Cycle, int Rate)
{
    constexpr double StartHours[] = {7.25, 12., 17.15, 0.};
    if (Start != Preset || !Cycle)
        Hours = StartHours[Start];
    Preset = Start;
    Speed = Cycle ? 24. / (60. * Minutes[Rate]) : 0.;
}

FVector FDaylight::Update(double Delta, int World, FSnakeWeather &Weather)
{
    Hours = FMath::Fmod(Hours + Delta * Speed, 24.);
    const auto &Region = Regions[World];
    const double Latitude = FMath::DegreesToRadians(Region.Latitude);
    const double H = FMath::DegreesToRadians((Hours - 12.) * 15.);
    // Направление лучей в локальной системе север-восток-верх. Луна противостоит Солнцу.
    const FVector Ray = FVector(sin(Latitude) * cos(H), sin(H), -cos(Latitude) * cos(H))
                            .RotateAngleAxis(Region.North, FVector::UpVector);
    const float Alt = -Ray.Z;
    const float Day = FMath::SmoothStep(-.18f, .24f, Alt);
    const float High = FMath::SmoothStep(.035f, .49f, Alt);
    const float Twilight = FMath::SmoothStep(-.16f, .04f, Alt) * (1 - High);
    const float Cloud = .65f * Weather.RainAmount + .35f * Weather.Haze;
    const FLinearColor Horizon = Hours < 12 ? FLinearColor(1, .59f, .31f) : Region.Dusk;
    const FLinearColor Direct = FMath::Lerp(Horizon, Region.Noon, High);
    const float Power = FMath::SmoothStep(.015f, .19f, Alt) * (4.8f + 2.2f * High) * (1 - .55f * Cloud);
    const float Moonlight = 1.28f * FMath::SmoothStep(.02f, .32f, -Alt) * (1 - .43f * Cloud);
    KeyLight(Sun, Ray, Direct, Power, 1.5f + 2 * (1 - High) + 7 * Cloud);
    KeyLight(Moon, -Ray, Region.Moon, Moonlight, 3.f + 6 * Cloud);

    const FLinearColor Sky = FMath::Lerp(FLinearColor(.09f, .16f, .34f), FLinearColor(.55f, .74f, 1), Day);
    const FLinearColor Ambient = FMath::Lerp(Sky, Horizon, .28f * Twilight);
    Fill->SetLightColor(Ambient);
    Fill->SetIntensity(1.75f + .65f * Twilight + .32f * Cloud);
    Weather.SkyColor(FMath::Lerp(Region.Moon * .09f, FLinearColor::White, Day) * (1 - .42f * Cloud) +
                     Horizon * (.38f * Twilight));
    return Alt >= 0 ? Ray : -Ray;
}
