// Движение мелких насекомых, листопада и снега над окружением поля.
#include "Models.h"
namespace SnakeArt
{
void Wildlife(int Biome, double Time, FSurface &Wings, FSurface &Lights)
{
    for (int I = 0; I < 88; I++)
    {
        double A = I * 2.4 + Time * .045, R = 442 + 84 * sin(I * 4.7);
        FVector P(R * cos(A), R * sin(A) * 1.55, 74 + 56 * sin(Time * .82 + I));
        double S = .94 + .65 * sin(I + Time * 2);
        if (Biome == Biomes::Steppe)
        {
            Wings.Oval(P, {S * 2.2, S * .48, S * .39}, {255, 226, 151}, 6, FRotator(0, Time * 55 + I * 23, 0));
        }
        else if (Biome == 2)
        {
            P.Z = 230 - fmod(I * 47. + Time * 53, 230.);
            P.Y += 29 * cos(Time + I);
            Wings.Oval(P, {S, S, S}, {215, 239, 255}, 6);
        }
        else
        {
            Lights.Oval(P, {S, S, S}, Biome ? FColor(251, 117, 32) : FColor(246, 215, 78), 6);
        }
    }
    for (int I = 0; I < 16; I++)
    {
        double T = Time + I * 31.3, A = I * 2.4 + .13 * sin(T);
        double R = 420 + 41 * cos(.81 * T);
        FVector P(R * cos(A), R * sin(A) * 1.44, 78 + 24 * cos(2 * T));
        if (Biome && Biome != Biomes::Steppe)
        {
            P.Z = 212 - fmod(47. * I + Time * 38, 210.);
            Wings.Oval(P, {7, 2, .45}, Biome == 1 ? FColor(193, 102, 40) : FColor(73, 128, 126), 8,
                       FRotator(T * 132, T * 62, T * 99));
            continue;
        }
        Wings.Oval(P, {5, 1, 1}, {48, 25, 12}, 8, FRotator(0, T * 26, 0));
        for (int Sign : {-1, 1})
        {
            double B = (.28 + .92 * sin(21 * T)) * Sign;
            FRotator Q(0, T * 26, B * 180 / PI);
            FVector V = Q.RotateVector({0, Sign * 5., 0});
            Wings.Oval(P + V, {5.4, 6, .52}, {27, 21, 15}, 12, Q);
            Wings.Oval(P + V + FVector(0, 0, .28), {4.5, 4.9, .55},
                       I % 2 ? FColor(247, 147, 31) : FColor(62, 185, 242), 12, Q);
        }
    }
}
} // namespace SnakeArt
