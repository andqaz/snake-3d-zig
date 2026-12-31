// Плоды каньона и оазиса для Fruit. Профиль кожуры задаёт также поверхность крепления чешуек и шипов.
#include "FruitCatalog.h"
namespace Fruits
{
namespace
{
void DateBunch(FSurface &M, bool Gold)
{
    for (int I = 0; I < 6; ++I)
    {
        const double A = I * 2.39996;
        const FVector P(11 * cos(A), 11 * sin(A), 14 + I * 3.);
        const FColor Skin = Gold ? FColor(255, 163 + I * 10, 32) : FColor(135 + I * 14, 42 + I * 7, 19);
        const FVector Branch = FVector(0, 0, 42) - P;
        const int First = M.Points.Num();
        M.Oval(P, {13.4, 7.4, 7.4}, Skin, 36, Branch.Rotation());
        // У зрелых фиников кожица собирается в продольные складки.
        for (int J = First; J < M.Points.Num() && !Gold; J++)
        {
            const double Longitude = M.UV[J].X * 2 * UE_DOUBLE_PI, V = M.UV[J].Y;
            const double Groove = pow(abs(sin(6 * Longitude + 1.2 * sin(V * 6) + I)), 8.) * sin(V * UE_DOUBLE_PI);
            M.Points[J] -= M.Normals[J] * (.63 * Groove);
            M.Colors[J].R = uint8(M.Colors[J].R * (1. - .34 * Groove));
        }
        M.Oval(P + Branch.GetSafeNormal() * 12, {2, 4, 4}, {181, 130, 48}, 14, Branch.Rotation());
        Twig(M, P + Branch.GetSafeNormal() * 10, P + Branch, .82);
    }
    Twig(M, {0, 0, 42}, {2, 1, 47}, 1.45);
}
// Мясистые прицветники питахайи растут вдоль кожуры и отгибаются наружу к концу.
void Bract(FSurface &M, FVector P, FVector Out, double Z)
{
    const FVector Side = FVector::UpVector ^ Out;
    for (int J = 0; J <= 12; J++)
    {
        const int Start = M.Points.Num();
        const double T = J / 12., Width = 5.75 * pow(1. - T, .66) * (.85 + .44 * sin(T * UE_DOUBLE_PI));
        // Повторяем меридиан плода до свободного кончика, чтобы основание
        // прицветника не утопало в кожуре у нижнего полюса.
        const double Latitude = asin(Z);
        const double Lift = FMath::Lerp(.59, .22, FMath::SmoothStep(.3, .92, Z));
        const double Radial = 16 * (cos(Latitude + T * Lift) - cos(Latitude));
        const double Height = 22 * (sin(Latitude + T * Lift) - Z);
        const double Curl = FMath::SmoothStep(.28, 1., T);
        const FVector Center = P + Out * (Radial - .55 + 2.7 * sin(T * UE_DOUBLE_PI) + 4.45 * Curl) +
                               FVector::UpVector * (Height + T * T * (3. + 6. * FMath::Max(0., Z))) +
                               Side * (1.35 * T * T);
        for (int I = -5; I <= 5; I++)
        {
            const double V = I * .2;
            FVector Q = Center + Side * (Width * V) - Out * (Width * .23 * V * V);
            FVector N = (Out + Side * V * .64 - FVector::UpVector * (.15 + T * .55)).GetSafeNormal();
            FLinearColor C = FMath::Lerp(FLinearColor(.91f, .026f, .18f), FLinearColor(.23f, .58f, .044f),
                                         FMath::SmoothStep(.34, .78, T));
            C *= 1. - .34 * abs(V);
            M.Vertex(Q, N, {T, V}, C.ToFColor(true), Side);
        }
        if (J)
            M.Strip(Start - 11, 11);
    }
}
// Заострённый вырост с изгибом кончика и переходом цвета от основания.
void Spike(FSurface &M, FVector Root, FVector Out, double Length, double Width, FColor Base, FColor Tip)
{
    const FVector Side = (FVector::UpVector ^ Out).GetSafeNormal();
    const FVector Top = Out ^ Side;
    for (int J = 0; J <= 6; ++J)
    {
        const int Start = M.Points.Num();
        const double T = J / 6.;
        const FVector P = Root + Length * (Out * T + Top * (.34 * T * T));
        for (int I = 0; I <= 10; ++I)
        {
            const double A = -I * UE_DOUBLE_PI / 5;
            const FVector N = Side * cos(A) + Top * sin(A);
            const FColor C =
                FMath::Lerp(FLinearColor::FromSRGBColor(Base), FLinearColor::FromSRGBColor(Tip), float(T))
                    .ToFColor(true);
            M.Vertex(P + N * (Width * (1 - T)), (N + Out * .4).GetSafeNormal(), {T, I * .1}, C, Out);
        }
        if (J)
            M.Strip(Start - 11, 11);
    }
}
} // namespace
void DryFruit(FSurface &M, Kind K)
{
    if (K == Kind::Dates || K == Kind::GoldenDates)
    {
        DateBunch(M, K == Kind::GoldenDates);
        return;
    }
    const bool Cactus = K == Kind::PricklyPear, Yellow = K == Kind::Barrel, Dragon = K == Kind::Pitaya;
    const bool Red = K == Kind::Pomegranate, Fig = K == Kind::Fig, Stone = K == Kind::Apricot;
    const bool Green = K == Kind::Watermelon, Horn = K == Kind::Kiwano, Pale = K == Kind::Melon;
    const double H = Fig || Dragon || Cactus ? 22 : Stone || Red ? 17 : 19;
    const FColor Base = Cactus   ? FColor(221, 28, 96)
                        : Yellow ? FColor(254, 202, 36)
                        : Dragon ? FColor(245, 26, 102)
                        : Red    ? FColor(190, 17, 27)
                        : Fig    ? FColor(104, 56, 123)
                        : Stone  ? FColor(255, 151, 42)
                        : Green  ? FColor(47, 117, 31)
                        : Horn   ? FColor(255, 141, 16)
                        : Pale   ? FColor(238, 191, 72)
                                 : FColor(170, 54, 23);
    auto Point = [&](double Z, double A) {
        const double Lobes = cos(10 * A + .42 * sin(4 * Z));
        double R = Green    ? 21
                   : Pale   ? 20 - 1.2 * Lobes
                   : Fig    ? 15 - 6 * Z + 1.8 * cos(Z * 4)
                   : Cactus ? 14 + 4 * Z
                   : Yellow ? 12.7 + 2 * Z
                   : Red    ? 18 + .65 * cos(6 * A)
                   : Stone  ? 17 - 1.5 * pow(FMath::Max(0., cos(A)), 36)
                   : Dragon ? 16
                   : Horn   ? 14.4
                            : 13.5;
        R *= sqrt(FMath::Max(0., 1 - Z * Z));
        const double Groove = Stone ? 1.4 * pow(FMath::Max(0., Z), 11) : 0.;
        return FVector(R * cos(A) * (Pale ? 1.16 : 1.), R * sin(A), H * (1 + Z) - Groove);
    };
    for (int J = 0; J <= 40; ++J)
    {
        const int Start = M.Points.Num();
        const double V = J / 40., Z = sin((V - .5) * UE_DOUBLE_PI);
        for (int I = 0; I <= 80; ++I)
        {
            const double A = I * UE_DOUBLE_PI / 40;
            const double Grain = sin(37 * A + J) * cos(19 * A - J * .87);
            const FVector P = Point(Z, A);
            const FVector Tangent = abs(Z) > .999 ? FVector(-sin(A), cos(A), 0)
                                                  : (Point(Z, A + .002) - Point(Z, A - .002)).GetSafeNormal();
            const FVector Along = Point(FMath::Min(1., Z + .004), A) - Point(FMath::Max(-1., Z - .004), A);
            const FVector Normal = ((Tangent ^ Along).GetSafeNormal() + Tangent * (Grain * .042)).GetSafeNormal();
            auto C = FLinearColor::FromSRGBColor(Base);
            if (Green)
                C = FMath::Lerp(C, FLinearColor(.39f, .68f, .067f),
                                float(FMath::SmoothStep(-.2, .52, cos(11 * A + .39 * sin(7 * Z) + Grain * .42))));
            if (Fig || Cactus)
                C.G += .27f * float(pow(Fig ? V : 1 - V, 4));
            if (Stone)
                C.G *= float(.28 + .72 * (.5 + .5 * sin(A)));
            if (Pale)
            {
                const double Net = pow(abs(sin(17 * A + .47 * sin(11 * Z)) * cos(22 * Z + sin(8 * A))), 5.);
                C = FMath::Lerp(C, FLinearColor(.98f, .78f, .37f), Net);
                C *= .87 - .13 * cos(10 * A + .42 * sin(4 * Z));
            }
            if (Fig)
                C *= .89 + .1 * cos(13 * A + Z);
            if (Horn)
                C.G += .17f * float(FMath::Max(0., Grain));
            if (Stone)
                C *= 1. - .29 * pow(FMath::Max(0., cos(A)), 36.);
            C *= float(.93 + .09 * V + .104 * Grain + .05 * sin(9 * A));
            C.A = 1;
            M.Vertex(P, Normal, {I / 80., V}, C.ToFColor(true), Tangent);
        }
        if (J)
            M.Strip(Start - 81, 81);
    }
    if (Cactus || Yellow || Dragon || Horn)
    {
        const int SpikeCount = Dragon ? 19 : Horn ? 32 : 67;
        for (int I = 0; I < SpikeCount; ++I)
        {
            const double Z = 1.8 * (I + .5) / SpikeCount - .9, A = I * 2.39996;
            const FVector Out(cos(A), sin(A), 0);
            const FVector P = Point(Z, A);
            if (Dragon)
                Bract(M, P, Out, Z);
            else if (Horn)
                Spike(M, P - Out * .81, (Out + FVector::UpVector * Z).GetSafeNormal(), 5.4, 2.65, Base,
                      {206, 134, 27});
            else
            {
                const FVector Direction = (Out + FVector::UpVector * Z).GetSafeNormal();
                M.Oval(P - Direction * .18, {.42, .78, .78}, Yellow ? FColor(170, 100, 18) : FColor(254, 145, 72),
                       10, Direction.Rotation());
                if (Cactus)
                    Spike(M, P, Direction, 1.08, .28, {197, 98, 41}, {255, 215, 125});
            }
        }
    }
    if (Red || Cactus || Yellow)
    {
        M.Oval({0, 0, 2 * H}, {5, 5, 2}, {104, 36, 17}, 18);
        for (int I = 0; I < 7; ++I)
        {
            const double A = I * 2 * UE_DOUBLE_PI / 7;
            const FVector Out(cos(A), sin(A), 0);
            Spike(M, FVector(0, 0, 2 * H - 1) + Out * 3, (Out * .45 + FVector::UpVector).GetSafeNormal(),
                  Red ? 7 : 4, 2.1, Base, {115, 55, 25});
        }
    }
    else
    {
        if (Dragon)
        {
            for (int I = 0; I < 6; I++)
            {
                double A = I * 1.047;
                Bract(M, Point(.89, A), FVector(cos(A), sin(A), 0), .89);
            }
            return;
        }
        const FVector Tip(2, 0, 2 * H + (Horn ? 2. : 5.));
        Twig(M, {0, 0, 2 * H - 3}, Tip, Green || Pale ? 1.66 : 1.08);
        if (!Green && !Horn && !Pale)
            Leaf(M, Tip, 1.16, 15, .235, .21);
    }
}
} // namespace Fruits
