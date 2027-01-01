// Погодные компоненты Unreal. Время удара капель разделяется с материалом Rain.hlsl.
#include "Weather.h"
#include "Surface.h"
#include "HAL/IConsoleManager.h"
#include "Match.h"
#include "Camera/CameraActor.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Materials/MaterialInstanceDynamic.h"
namespace
{
void Clouds(UProceduralMeshComponent *Sky)
{
    FSurface Dome;
    constexpr int W = 101;
    for (int J = 0; J <= 40; J++)
    {
        int Start = Dome.Points.Num();
        double B = (J / 40. - .13) * 1.79;
        for (int I = 0; I < W; I++)
        {
            double A = I * UE_DOUBLE_PI * 2 / (W - 1);
            FVector N(cos(A) * cos(B), sin(A) * cos(B), sin(B));
            double Cover = FMath::PerlinNoise3D(N * 4.7) + .37 * FMath::PerlinNoise3D(N * 13.);
            float Bright = FMath::Clamp(float(.6 + .63 * Cover), .16f, 1.f);
            Dome.Vertex(N * 3200, -N, {0, 0}, (FLinearColor(.69f, .83f, 1) * Bright).ToFColor(true));
        }
        if (J)
            Dome.Strip(Start - W, W);
    }
    Dome.Upload(Sky);
}
// Капля в полёте вытянута по вектору скорости. Удар распадается на короткие баллистические дуги.
void Streak(FSurface &Out, FVector From, FVector To, FVector Width, uint8 Opacity)
{
    const int Start = Out.Points.Num();
    for (int I = 0; I < 3; I++)
    {
        FVector P = FMath::Lerp(From, To, I == 0 ? 0. : I == 1 ? .22 : 1.);
        FColor Ice(199, 222, 245, I == 2 ? 0 : Opacity);
        auto Edge = Width * (I == 2 ? .3 : 1.);
        Out.Vertex(P - Edge, FVector::UpVector, {0, 0}, Ice);
        Out.Vertex(P + Edge, FVector::UpVector, {1, 0}, Ice);
    }
    Out.Strip(Start, 2);
    Out.Strip(Start + 2, 2);
}
void Shower(FSurface &Out, double Time, float Strength, const FSnakeMatch &Match, FVector Offset)
{
    const double T = Time * .85;
    auto Frac = [](double X) { return X - floor(X); };
    for (int X = -14; X < 14; X++)
        for (int Y = -18; Y < 18; Y++)
        {
            double Key = (X + 25) * 97 + (Y + 25) * 163;
            double Epoch = T + Frac(Key * .0137), Tick = floor(Epoch);
            double Age = Frac(Epoch) / .85;
            auto Center = [&](double K) {
                return FVector((X + .5 + (Frac(Key * .037 + K * .313) - .5) * .48) * 42,
                               (Y + .5 + (Frac(Key * .081 + K * .667) - .5) * .48) * 42, 0);
            };
            const double Remaining = 1 / .85 - Age;
            if (Remaining < .57)
            {
                double Speed = 795 + 175 * Frac(Key * .389);
                FVector V(72, 97, -Speed);
                FVector Drop = Center(Tick + 1) - V * Remaining;
                double Width = (.37 + .22 * Frac(Key * .758)) * (Offset.IsZero() ? 1. : .57);
                Streak(Out, Drop, Drop - V * (Offset.IsZero() ? .033 : .017), {0, Width, 0},
                       uint8(Strength * (99 + 62 * Frac(Key * .19))));
            }
            if (Age > .165)
                continue;
            FVector P = Center(Tick);
            if (FMath::Max(abs(P.X), abs(P.Y)) > 373)
                continue;
            if (!Offset.SizeSquared() &&
                (FVector::DistSquared2D(P, FSnakeMatch::Point(Match.Food)) < 420 ||
                 (Match.Extra.Left > 0 && FVector::DistSquared2D(P, FSnakeMatch::Point(Match.Extra.Cell)) < 420)))
                continue;
            bool Body = false;
            for (int I = 0; I < Match.Cells.Num(); I++)
            {
                if (FVector::DistSquared2D(P, Match.Link(I) + Offset) < 460)
                {
                    Body = true;
                    break;
                }
            }
            if (Body)
                continue;
            double Fade = 1 - Age / .165;
            for (int J = 0; J < 4; J++)
            {
                double A = Key + J * 1.571;
                FVector D(cos(A), sin(A), 0), V = D * (30 + J * 8) + FVector(0, 0, 79 + J * 8);
                FVector Q = P + V * Age - FVector(0, 0, 590 * Age * Age);
                if (Q.Z < .1)
                    continue;
                Streak(Out, Q, Q + (V - FVector(0, 0, 1180 * Age)) * .021, {0, .71, 0},
                       uint8(230 * Strength * Fade));
            }
        }
}
} // namespace
void FSnakeWeather::Ground(UProceduralMeshComponent *Stone, bool Sandy)
{
    auto *Rainstone = LoadObject<UMaterialInterface>(nullptr, Sandy ? TEXT("/Game/M_Dune.M_Dune")
                                                                    : TEXT("/Game/M_Rainstone.M_Rainstone"));
    Wet = Stone->CreateDynamicMaterialInstance(0, Rainstone);
}
void FSnakeWeather::FruitContact(FVector Base, double Radius, FVector SunDirection, bool Secondary)
{
    static const FName Contacts[] = {TEXT("FruitContact"), TEXT("ExtraFruitContact")};
    static const FName Projections[] = {TEXT("FruitProjection"), TEXT("ExtraFruitProjection")};
    const FName Contact = Contacts[Secondary], Projection = Projections[Secondary];
    if (Radius < .1)
    {
        Wet->SetVectorParameterValue(Contact, FLinearColor::Transparent);
        Wet->SetVectorParameterValue(Projection, FLinearColor::Transparent);
        return;
    }

    // При покачивании нижняя точка плода отрывается от поля. Расширяем полутень
    // плавно, сохраняя её видимой за силуэтом даже при вертикальном ракурсе.
    const double Height = FMath::Max(0., Base.Z);
    const double Spread = Radius + .34 * FMath::Min(Height, Radius);
    const double Coverage = FMath::SmoothStep(.1, 3., Radius) / (1. + .38 * FMath::Square(Height / Radius));
    Wet->SetVectorParameterValue(Contact, FLinearColor(Base.X, Base.Y, 1. / Spread, .82 * Coverage));

    // В сумерках основной луч меняет направление. Гасим только проекцию,
    // чтобы при переходе от Солнца к Луне тень не перескакивала через плод.
    static const auto *Quality = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ShadowQuality"));
    const bool Fallback = Quality && Quality->GetInt() == 0;
    const double Altitude = FMath::Abs(SunDirection.Z);
    const double Direct = FMath::SmoothStep(.025, .22, Altitude) * (1. - .35 * RainAmount - .22 * Haze);
    const double Reach = FMath::Min(1.45, (Radius + Height) / (Spread * FMath::Max(.1, Altitude)));
    const FVector Shift = SunDirection * Reach;
    const double Stretch = .34 * (1. - Altitude);
    const double Density = (Fallback ? .62 : .23) * Coverage * Direct;
    Wet->SetVectorParameterValue(Projection, FLinearColor(Shift.X, Shift.Y, Stretch, Density));
}
void FSnakeWeather::Setup(ACameraActor *Camera)
{
    auto Make = [&](const TCHAR *Path) {
        auto *Part = NewObject<UProceduralMeshComponent>(Camera);
        Part->RegisterComponent();
        Part->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, Path));
        Part->SetCastShadow(false);
        return Part;
    };
    Sky = Make(TEXT("/Game/M_DaySky.M_DaySky"));
    SkyMaterial = Sky->CreateDynamicMaterialInstance(0);
    Clouds(Sky);
    Drops = Make(TEXT("/Game/M_Drizzle.M_Drizzle"));
    Drops->SetVisibleInRayTracing(false);
    Fog = Camera->GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
    Fog->SetMobility(EComponentMobility::Movable);
    Fog->SetFogInscatteringColor({.49f, .63f, .71f});
    Fog->SetFogHeightFalloff(.26f);
    Fog->SetFogMaxOpacity(.13f);
    Fog->SetFogDensity(0);
}
void FSnakeWeather::SkyColor(FLinearColor Color)
{
    Color.A = 1.f;
    SkyMaterial->SetVectorParameterValue(TEXT("SkyLight"), Color);
    Fog->SetFogInscatteringColor(Color * FLinearColor(.49f, .63f, .71f));
}
void FSnakeWeather::Select(int Choice)
{
    const bool Auto = Choice == Automatic;
    if (!Auto || !Cycling)
        CycleSeconds = RoundBlend = 0;
    Cycling = Auto;
    if (!Auto)
        Setting = static_cast<Mode>(FMath::Clamp(Choice, int(Dry), int(Showers)));
}

bool FSnakeWeather::BeginRound()
{
    if (!Cycling)
        return false;

    // Ненулевой сдвиг исключает повтор даже при нескольких быстрых перезапусках.
    Setting = static_cast<Mode>((int(Setting) + FMath::RandRange(1, int(Automatic) - 1)) % int(Automatic));
    CycleSeconds = 0;
    RoundBlend = 1.25;
    return true;
}

bool FSnakeWeather::Advance(double Seconds)
{
    if (!Cycling || Seconds <= 0 || !FMath::IsFinite(Seconds))
        return false;
    constexpr double Period = 5 * 60;
    CycleSeconds += Seconds;
    if (CycleSeconds < Period)
        return false;

    // За один переход меняется только одна составляющая — дождь или дымка.
    constexpr Mode Next[] = {Mist, Dry, Showers, Rain};
    const int Steps = int(FMath::Fmod(CycleSeconds, Period * UE_ARRAY_COUNT(Next)) / Period);
    CycleSeconds = FMath::Fmod(CycleSeconds, Period);
    for (int I = 0; I < Steps; ++I)
        Setting = Next[Setting];
    return Steps != 0;
}

void FSnakeWeather::Frame(double Dt, double Time, const FSnakeMatch &Match, FVector Offset)
{
    auto Move = [&](float A, float B, float Rate) { return FMath::FInterpConstantTo(A, B, float(Dt), Rate); };
    // В начале короткой партии смена видна сразу. Лужи по-прежнему высыхают постепенно.
    const bool Slow = Cycling && RoundBlend <= 0;
    RoundBlend = FMath::Max(0., RoundBlend - Dt);
    RainAmount = Move(RainAmount, Raining() ? 1 : 0, Slow ? .23f : 1.55f);
    Wetness = Move(Wetness, Raining() ? 1 : 0, Raining() ? .28f : .105f);
    Haze = Move(Haze, Setting == Mist || Setting == Showers ? 1 : 0, Slow ? .16f : .92f);
    Fog->SetFogDensity(Haze * .119f + RainAmount * .018f);
    Wet->SetScalarParameterValue(TEXT("Wetness"), Wetness);
    Wet->SetScalarParameterValue(TEXT("Rain"), RainAmount);
    if (RainAmount > 0)
    {
        Wet->SetScalarParameterValue(TEXT("RainTime"), float(Time));
        FSurface RainMesh;
        Shower(RainMesh, Time, RainAmount, Match, Offset);
        RainMesh.Upload(Drops, true);
        Visible = true;
    }
    else if (Visible)
    {
        Drops->ClearAllMeshSections();
        Visible = false;
    }
}
