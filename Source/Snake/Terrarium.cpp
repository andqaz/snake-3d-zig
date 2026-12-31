// Рельеф из природного камня, сколотые края плит и розетки листьев вокруг поля.
#include "Models.h"
namespace SnakeArt
{
namespace
{
void Tile(FSurface &M, FVector P, FColor C, FRandomStream &Rand)
{
    constexpr int W = 11;
    FVector2D Offset(Rand.FRand() * 5, Rand.FRand() * 5);
    for (int J = 0; J < W; J++)
    {
        int Base = M.Points.Num();
        for (int I = 0; I < W; I++)
        {
            auto Axis = [](int A) { return A == 0 ? -24.93 : A == 10 ? 24.93 : (A - 5) * 5.97; };
            const bool X = I == 0 || I == 10, Y = J == 0 || J == 10;
            FVector V(Axis(I), Axis(J), X || Y ? -Rand.FRandRange(.6, 1.65) : Rand.FRandRange(-.12, .12));
            if (X && Y)
                V *= .97;
            FVector N(X ? V.X * .023 : 0, Y ? V.Y * .023 : 0, 1);
            M.Vertex(P + V, N.GetSafeNormal(), Offset + FVector2D(V.X, V.Y) * .006, C);
        }
        if (J)
            M.Strip(Base - W, W);
    }
}
void Rosette(FSurface &M, FVector P, double Radius, int Biome, FRandomStream &Rand)
{
    int Count = Biome == 1 ? 22 : 14;
    for (int I = 0; I < Count; I++)
    {
        double A = I * 2.39996 + P.X, Level = double(I) / Count;
        FVector Axis(cos(A), sin(A), 0), Cross(-sin(A), cos(A), 0);
        double L = Radius * Rand.FRandRange(.65, 1.24);
        FLinearColor Color = Biome == 1   ? FLinearColor(.23f, .38f, .28f)
                             : Biome == 2 ? FLinearColor(.11f, .27f, .25f)
                                          : FLinearColor(.16f, .34f, .038f);
        if (Biome == 0 && Rand.FRand() < .08)
            Color = FLinearColor(.51f, .24f, .04f);
        for (int J = 0; J <= 9; J++)
        {
            int Base = M.Points.Num();
            double T = J / 9., H = (.36 + Level) * T - (Biome == 1 ? .2 : .84) * T * T;
            FVector Center = P + L * (Axis * T * (1 - Level * .62) + FVector(0, 0, H));
            double Width = L * (Biome == 1 ? .095 : .145) * pow(sin(T * UE_DOUBLE_PI), .78);
            for (int K = -2; K <= 2; K++)
            {
                double U = -.5 * K;
                FVector V = Center + Cross * (U * Width) +
                            FVector(0, 0, Width * (.32 * FMath::Abs(U) + .09 * cos(T * 19)));
                FVector N = FVector(0, 0, 1) - Axis * (.36 + Level - 1.5 * T) - Cross * (U * .43);
                FColor C = (Color * ((.21 + .76 * T) * (K == 0 ? 1.38 : 1))).ToFColor(true);
                M.Vertex(V, N.GetSafeNormal(), {T, U}, C, Axis);
            }
            if (J)
                M.Strip(Base - 5, 5);
        }
    }
}
} // namespace
void Landscape(int Biome, FSurface &Stone, FSurface &Green)
{
    FRandomStream Rand(578 + Biome);
    const FColor Floor[] = {FColor(137, 143, 131), FColor(216, 167, 121), FColor(105, 132, 149)};
    const FColor Rock[] = {FColor(88, 87, 76), FColor(169, 95, 57), FColor(74, 86, 98)};
    for (int X = -7; X <= 7; X++)
        for (int Y = -7; Y <= 7; Y++)
        {
            auto Tint = FLinearColor::FromSRGBColor(Floor[Biome]) * Rand.FRandRange(.88, 1.06);
            Tile(Stone, {X * 50., Y * 50., -.15}, Tint.ToFColor(true), Rand);
        }
    Stone.Oval({0, 0, -120}, {1650, 1650, 116}, {49, 43, 37}, 64);
    for (int I = 0; I < 850; I++)
    {
        double X = Rand.FRandRange(-940, 940), Y = Rand.FRandRange(-940, 940);
        double Dist = FMath::Max(FMath::Abs(X), FMath::Abs(Y)) - 375;
        if (Dist < 9)
            continue;
        double R = Rand.FRandRange(.35, 1) * FMath::Min(Dist * .9, 137.);
        FVector P(X, Y, -R * .41 - 4);
        int Start = Stone.Points.Num();
        Stone.Oval(P, {R, R * .84, R * Rand.FRandRange(.7, 1.48)}, Rock[Biome], 24, FRotator(X, Y, 18));
        for (int K = Start; K < Stone.Points.Num(); K++)
        {
            FVector &V = Stone.Points[K];
            double Noise = FMath::PerlinNoise3D(V * .028) + .38 * FMath::PerlinNoise3D(V * .13);
            V += Stone.Normals[K] * (Noise * R * .23);
            V.Z *= Biome == 1 ? 1.44 : .76;
            if (Biome == 0 && V.Z > 0 && Noise > .08)
                Stone.Colors[K] = FColor(17, 29, 6);
        }
    }
    for (int Side = 0; Side < 4; Side++)
    {
        auto Rot = FRotator(0, Side * 90, 0);
        for (int I = 0; I < 80; I++)
        {
            FVector P = Rot.RotateVector({Rand.FRandRange(381, 399), Rand.FRandRange(-388, 388), -2});
            double R = Rand.FRandRange(2, 9);
            Stone.Oval(P, {R, R * .79, R * .81}, Rock[Biome], 8);
        }
        for (int I = 0; I < 83; I++)
        {
            double R = Rand.FRandRange(14, 93);
            FVector P = Rot.RotateVector({378 + R * .94 + Rand.FRandRange(0, 65), Rand.FRandRange(-720, 720), 15});
            Rosette(Green, P, R, Biome, Rand);
        }
    }
}
} // namespace SnakeArt
