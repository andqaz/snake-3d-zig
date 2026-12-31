// Дикоплодные растения предгорий Жетысу. Создаёт для каталога сетки яблок, урюка и ягодных кистей.
// Высота основания и размеры согласованы с анимацией захвата в Habitat.
#include "FruitCatalog.h"

namespace Fruits
{
namespace
{
void Orchard(FSurface &M, Kind Species)
{
    const bool Stone = Species == Kind::WildApricot, Purple = Species == Kind::Nedzvetsky;
    const double Height = Stone ? 20. : 17.;
    const FLinearColor Base = FLinearColor::FromSRGBColor(Stone    ? FColor(250, 177, 48)
                                                          : Purple ? FColor(141, 19, 67)
                                                                   : FColor(192, 217, 59));
    const FLinearColor Blush = FLinearColor::FromSRGBColor(Purple  ? FColor(70, 14, 46)
                                                           : Stone ? FColor(232, 84, 29)
                                                                   : FColor(213, 36, 22));
    for (int J = 0; J <= 36; J++)
    {
        const double V = J / 36., Z = sin(UE_DOUBLE_PI * (V - .5)), R = sqrt(FMath::Max(0., 1. - Z * Z));
        const int Start = M.Points.Num();
        for (int I = 0; I <= 64; I++)
        {
            const double U = I / 64., A = 2 * UE_DOUBLE_PI * U;
            FVector N(R * cos(A), R * sin(A), Z);
            const double Furrow = pow(FMath::Max(0., cos(A + .15 * Z)), 70.);
            double Radius = Stone ? 17.7 - 2.3 * Furrow : 18.4 + 1.9 * Z + .68 * sin(5 * A);
            FVector P(N.X * Radius, N.Y * Radius, Height * (Z + 1) - (Stone ? 2.3 : 5.2) * pow(Z, 11));
            const double Flush = FMath::SmoothStep(-.52, .76, N.Y + .3 * Z + .09 * sin(27 * A + 2 * Z));
            FLinearColor Dye = FMath::Lerp(Base, Blush, Flush) * (.94 + .06 * sin(A * 17 + Z * 4));
            if (Stone)
                Dye *= 1 - .32 * Furrow;
            const double Grain = sin(33 * A + J) * cos(24 * Z + 13 * A);
            Dye *= 1. + .075 * Grain;
            N = (N + FVector(Grain, sin(22 * A + J), cos(J * 2. - 17 * A)) * (Stone ? .026 : .014))
                    .GetSafeNormal();
            M.Vertex(P, N, {U, V}, Dye.ToFColor(true), {-sin(A), cos(A), 0});
        }
        if (J)
            M.Strip(Start - 65, 65);
    }
    Twig(M, {0, 0, Height * 2 - 6}, {4, 0, 42}, 1.3);
    Leaf(M, {4, 0, 42}, .17, Stone ? 15 : 21);
    if (!Stone)
        Leaf(M, {4, 0, 42}, -1.94, 11);
}

void Raceme(FSurface &M, Kind Species)
{
    const bool Long = Species == Kind::Barberry, Black = Species == Kind::MeyerCurrant,
               Umbel = Species == Kind::WildRowan;
    const int BerryCount = Long ? 9 : Black ? 8 : Umbel ? 12 : 5;
    const double W = Long ? 5.1 : Black ? 7.3 : Umbel ? 6.5 : 9.8;
    const double H = Long ? 10. : W;
    const FColor Color = Long    ? FColor(178, 18, 41)
                         : Black ? FColor(64, 31, 82)
                         : Umbel ? FColor(246, 82, 13)
                                 : FColor(201, 22, 24);
    const FVector Crown(0, 0, 41);
    for (int I = 0; I < BerryCount; I++)
    {
        const double A = 2.4 * I, T = double(I) / (BerryCount - 1);
        const FVector Side(cos(A), sin(A), 0);
        const double Radius = Umbel ? 16 * sqrt(T) : I == 0 ? 0 : 8 + 6 * T;
        FVector Center = Side * Radius + FVector(0, 0, H + (Umbel ? 10 * T : 22 * T));
        const FVector Axis = (FVector::UpVector - Side * (Long ? .48 : .21)).GetSafeNormal();
        const FVector Joint = Umbel           ? FMath::Lerp(Center, Crown, .56)
                              : Black || Long ? FVector(0, 0, FMath::Min(40., Center.Z + 8))
                                              : Crown;
        Twig(M, Center + Axis * (H * .6), Joint, .53);
        if (Umbel)
            Twig(M, Joint, Crown, .49);
        const auto Dye = FLinearColor::FromSRGBColor(Color) * (.78 + .28 * T);
        M.Oval(Center, {H, W, W}, Dye.ToFColor(true), 20, Axis.Rotation());
        const FVector Base = Center - Axis * (H * .99);
        Calyx(M, Base, -Axis, W * (Long ? .17 : .25), {88, 37, 16});
    }
    Twig(M, Crown - FVector(0, 0, Black || Long ? 29. : 4.), Crown + FVector(0, 0, 4), .89);
    Leaf(M, Crown, 1.1, 18, Long ? .18 : .32, .22);
    Leaf(M, Crown, -1.9, 14, .26, .12);
}
} // namespace
void SteppeFruit(FSurface &M, Kind Species)
{
    if (Species == Kind::Sievers || Species == Kind::Nedzvetsky || Species == Kind::WildApricot)
        Orchard(M, Species);
    else
        Raceme(M, Species);
}
} // namespace Fruits
