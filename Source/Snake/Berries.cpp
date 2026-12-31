// Геометрия лесных и северных ягод. Собирает кисти, чашелистики и костянки для Fruit.
#include "FruitCatalog.h"
namespace Fruits
{
namespace
{
void Bramble(FSurface &M, Kind K)
{
    const bool Gold = K == Kind::Cloudberry, Dark = K == Kind::Blackberry;
    // Костянки смещены на золотой угол. У морошки меньше долек, у ежевики округлая вершина.
    const int Pieces = Gold ? 17 : Dark ? 72 : 56;
    const double Size = Gold ? 6.25 : Dark ? 3.85 : 4.05;
    const double Height = Gold ? 12. : Dark ? 16.2 : 15.6;
    const FColor Core = Dark ? FColor(40, 15, 45) : Gold ? FColor(217, 101, 8) : FColor(151, 14, 29);
    M.Oval({0, 0, Height + Size}, {13, 13, Height}, Core, 30);
    for (int I = 0; I < Pieces; I++)
    {
        const double Z = 1.84 * (I + .5) / Pieces - 1., A = I * 2.39996;
        const double R = (Gold ? 12.5 : 13.3) * (1 + (Gold ? .06 : Dark ? .1 : .28) * Z) * sqrt(1 - Z * Z);
        const int Hue = int(14 * sin(4 * A));
        FColor C = Gold   ? FColor(253, 145 + Hue * 2, 20)
                   : Dark ? FColor(52 + Hue, 25, 71 + Hue)
                          : FColor(211 + Hue, 18, 49 + Hue);
        const double W = Size * (1 + .077 * cos(7 * A));
        M.Oval({R * cos(A), R * sin(A), Size + Height * (1 + Z)}, {W, W, W * 1.08}, C, 18);
    }
    const FVector Top(0, 0, Size + Height * 2);
    for (int I = 0; I < 6; I++)
        Leaf(M, Top, I * 1.047, Gold ? 18 : 16, Gold ? .31 : .215, -.12 + .08 * sin(I));
    Twig(M, Top - FVector(0, 0, 2), Top + FVector(1, -1, 6), 1.);
}
} // namespace
void Berries(FSurface &M, Kind K)
{
    if (K == Kind::Raspberry || K == Kind::Blackberry || K == Kind::Cloudberry)
    {
        Bramble(M, K);
        return;
    }
    const bool Blue = K == Kind::Bilberry, Black = K == Kind::Crowberry, Amber = K == Kind::Buckthorn;
    const bool Red = K == Kind::Cranberry, Rowan = K == Kind::Rowan;
    const int N = Rowan ? 14 : Amber ? 10 : Black ? 6 : Blue ? 3 : Red ? 2 : 5;
    const double R = Rowan ? 5.7 : Amber ? 6.2 : Black ? 8.9 : Blue ? 11.2 : Red ? 11.1 : 9.6;
    const FVector Stem(0, 0, 37);
    for (int I = 0; I < N; ++I)
    {
        const double A = I * 2.39996;
        const double D = Red ? 10.9 : Rowan ? sqrt(I) * 4.65 : Amber ? 8.5 : 11.4;
        const double Z = R + (Red ? I * 6 : Rowan ? 2 + I * .8 : Amber ? 2 + I * 2.34 : I * 21. / N);
        const FVector P(D * cos(A), D * sin(A), Z);
        const FColor C = Blue    ? FColor(64 + I * 10, 88, 166)
                         : Black ? FColor(35 + I * 3, 35, 65 + I * 5)
                         : Amber ? FColor(255, 116 + I * 8, 16)
                         : Rowan ? FColor(243, 48 + I * 3, 14)
                         : Red   ? FColor(177 + I * 30, 9, 42)
                                 : FColor(228, 22 + I * 5, 36);
        const double Height = R * (Amber ? 1.32 : Blue ? .87 : 1.);
        M.Oval(P, {R, R, Height}, C, 30);
        FVector Joint = Stem;
        if (Amber)
            Joint.Z = Z + 2.;
        if (Rowan)
            Joint = Stem * .68 + P * .32;
        Twig(M, P, Joint, Rowan ? .4 : .59);
        if (Rowan)
            Twig(M, Joint, Stem, .43);
        // На свободной стороне ягоды остаётся звёздчатый след цветка.
        const FVector Out = FVector(cos(A), sin(A), .18 + .32 * sin(I)).GetSafeNormal();
        const FVector Tip = P + Out * FVector(R, R, Height) * .991;
        Calyx(M, Tip, Out, R * (Blue ? .32 : Amber ? .105 : .195), Blue ? FColor(29, 42, 88) : FColor(90, 43, 23));
    }
    Twig(M, Amber ? FVector(0, 0, 6) : Stem - FVector(0, 0, 1), Stem + FVector(1, 0, 4), .94);
    if (Rowan || Amber)
    {
        for (int I = 0; I < 6; I++)
            Leaf(M, Stem + FVector(0, 0, .47 * I), .62 + I * 1.047, Amber ? 21. : 14., Amber ? .09 : .19, .14);
    }
    else
    {
        Leaf(M, Stem, .62, 17, Black ? .12 : .32, .19);
        Leaf(M, Stem, -2.37, 14, Black ? .11 : .29, .25);
    }
}
} // namespace Fruits
