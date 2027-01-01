/**
 * Взрыв из цветных обёрток вдоль всего маршрута змеи и червя.
 * Вращение, сопротивление воздуха и отскок от пола вычисляются по времени поражения.
 */
#include "Models.h"

namespace
{
const FColor Foil[] = {{255, 40, 97},  {255, 186, 17}, {35, 214, 255},  {142, 73, 255},
                       {54, 255, 122}, {255, 100, 29}, {255, 224, 117}, {255, 65, 196}};

void Wrapper(FSurface &M, FVector Center, FQuat Rotation, double Size, FColor Tint)
{
    // Скрученные концы и светлая полоса образуют одну непрерывную оболочку.
    constexpr double X[] = {-1., -.55, -.36, -.14, .14, .36, .55, 1.};
    constexpr double Radius[] = {.43, .09, .32, .36, .36, .32, .09, .43};
    for (int J = 0; J < 8; ++J)
    {
        const int Start = M.Points.Num();
        for (int I = 0; I <= 6; ++I)
        {
            const double A = I * PI / 3 + X[J] * 1.9;
            const FVector N(0, cos(A), sin(A));
            const FVector P = FVector(X[J], 0, 0) + Radius[J] * N * (I % 2 ? .79 : 1.);
            const FColor Color = J == 3 || J == 4 ? FColor(255, 243, 177) : Tint;
            M.Vertex(Center + Rotation.RotateVector(P * Size), Rotation.RotateVector(N), {I / 6., J / 7.}, Color,
                     Rotation.RotateVector(FVector::ForwardVector));
        }
        if (J)
            M.Strip(Start - 7, 7);
    }
}
} // namespace

void SnakeArt::Wrappers(const FSnakeMatch &G, FSurface &M, FSurface &Glow)
{
    FRandomStream R(557 + G.Score);
    const int Count = FMath::Clamp(G.Cells.Num() * 14, 100, 460);
    for (int I = 0; I < Count; ++I)
    {
        const double U = I / double(Count - 1);
        const double T = FMath::Max(0., G.DefeatAge - U * .13);
        const FVector Source = G.Path(U * (G.Cells.Num() - 1));
        const double Angle = I * 2.39996, Speed = R.FRandRange(85, 360), V = R.FRandRange(130, 410);
        const double Drag = (1 - exp(-2.3 * T)) / 2.3;
        FVector P = Source + FVector(cos(Angle), sin(Angle), 0) * (Speed * Drag);
        constexpr double Gravity = 740., Height = 17.;
        const double Hit = (V + sqrt(V * V + 2 * Gravity * Height)) / Gravity;
        const double Since = FMath::Max(0., T - Hit);
        const double Bounce = (Gravity * Hit - V) * .26;
        P.Z = 3 + (T < Hit ? Height + V * T - .5 * Gravity * T * T
                           : FMath::Max(0., Bounce * Since - .5 * Gravity * Since * Since));
        const double Spin = R.FRandRange(-700, 700) * FMath::Min(T, Hit + .23);
        const double Settle = FMath::SmoothStep(Hit, Hit + .34, T);
        const double Rest = I % 3 == 0 ? .84 : 0.;
        const double Scale =
            R.FRandRange(6, 12) * FMath::Lerp(1., Rest, FMath::SmoothStep(1.48 + U * .4, 2.24, T));
        P.Z = FMath::Lerp(P.Z, .38 * Scale, Settle);
        const auto Color = Foil[I % UE_ARRAY_COUNT(Foil)];
        if (Scale > .15)
            Wrapper(M, P, FRotator(Spin * .54 * (1 - Settle), Angle * 57 + Spin, Spin * 1.7).Quaternion(), Scale,
                    Color);
        if (T < .29 && I % 3 == 0)
            Glow.Oval(P, FVector(5 * (1 - T / .29)), Color, 6);
    }
}
