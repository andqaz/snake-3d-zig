// Предгорная степь. Поле плавно переходит в холмы с ковылями и цветущими маками.
// Группы растительности состоят из 50 вершин для ветрового материала Habitat.
#include "Models.h"

namespace SnakeArt
{
namespace
{
double Elevation(double X, double Y)
{
    const double Edge = FMath::Max(abs(X), abs(Y)) - 375.;
    const double Relief = FMath::SmoothStep(0., 210., Edge);
    return Relief * (52 + 36 * sin(.021 * X + .007 * Y) + 32 * cos(.013 * Y)) + .19 * sin(.08 * X) * sin(.115 * Y);
}

void Meadow(FSurface &Ground)
{
    constexpr int Half = 126;
    // Сгущаем сетку вдоль швов, сохраняя шаг клеток 50 см.
    auto Coord = [](int I) {
        const double Snap = abs(I) % 10 == 4 ? 3.85 : abs(I) % 10 == 6 ? -3.85 : 0.;
        return I * (5. + .024 * FMath::Square(FMath::Max(0, abs(I) - 82))) + FMath::Sign(I) * Snap;
    };
    for (int J = -Half; J <= Half; J++)
    {
        const int Start = Ground.Points.Num();
        for (int I = -Half; I <= Half; I++)
        {
            double X = Coord(I), Y = Coord(J), Z = Elevation(X, Y);
            FVector P(X, Y, Z);
            double Edge = FMath::Max(abs(X), abs(Y)) - 375;
            const double Grain = FMath::PerlinNoise2D({X * .072, Y * .072});
            const double Patch = FMath::PerlinNoise2D({X * .011, Y * .011}) + .28 * Grain;
            const double Line = Edge <= 0 && (abs(I) % 10 == 5 || abs(J) % 10 == 5) ? 1. : 0.;
            const double Border = exp(-FMath::Square(Edge / 6.));
            FLinearColor Tint = FMath::Lerp(FLinearColor(.27f, .255f, .10f), FLinearColor(.70f, .50f, .25f),
                                            FMath::Clamp(.55 + Patch, 0., 1.));
            const double Check =
                Edge <= 0 && (FMath::RoundToInt(X / 50.) + FMath::RoundToInt(Y / 50.)) % 2 ? .94 : 1.;
            Tint *= (1 - .32 * Line - .42 * Border) * (.96 + .13 * Grain) * Check;
            P.Z -= .46 * Line + .82 * Border;
            FVector Normal(Elevation(X - 1, Y) - Elevation(X + 1, Y), Elevation(X, Y - 1) - Elevation(X, Y + 1),
                           2);
            Ground.Vertex(P, Normal.GetSafeNormal(), {X / 114., Y / 114.}, Tint.ToFColor(true));
        }
        if (J > -Half)
            Ground.Strip(Start - 2 * Half - 1, 2 * Half + 1);
    }
}

// Пять коротких травинок составляют одну группу ветра. У всех одна фаза у земли.
void Tuft(FSurface &Grass, FVector Root, double Height, double Phase)
{
    for (int I = 0; I < 5; I++)
    {
        const double A = Phase + I * 2.4;
        const FVector Axis(cos(A), sin(A), 0), Side(-sin(A), cos(A), 0);
        for (int J = 0; J <= 4; J++)
        {
            const double T = .25 * J;
            const FVector Center =
                Root + Axis * (3. + Height * T * T * .84) + FVector(0, 0, Height * T * (.57 + .10 * I));
            const FVector N = (FVector::UpVector - Axis * (1. - T)).GetSafeNormal();
            const FColor C =
                FMath::Lerp(FLinearColor(.052f, .066f, .012f), FLinearColor(.47f, .42f, .094f), T).ToFColor(true);
            for (int Sign : {1, -1})
                Grass.Vertex(Center + Side * (Sign * (1.35 - 1.32 * T)), N, {T, 0}, C, Side);
            if (J)
                Grass.Strip(Grass.Points.Num() - 4, 2);
        }
    }
}

// Венчик из пяти лепестков с тёмным основанием. Вершины движутся вместе с концом стебля.
void Poppy(FSurface &Grass, FVector Tip, double Angle)
{
    for (int I = 0; I < 10; I++)
    {
        const double A = Angle + I * UE_DOUBLE_PI / 5.;
        const FVector Out(cos(A), sin(A), 0);
        const int Start = Grass.Points.Num();
        for (int J = 0; J <= 4; J++)
        {
            const double T = J * .25;
            const double R = T * (8.2 + .65 * cos(5 * A));
            const double Z = T * T * (5.4 + 1.5 * sin(5 * A)) + .24 * cos(3 * A);
            FVector N = (FVector::UpVector - Out * T).GetSafeNormal();
            FColor C = J == 0   ? FColor(255, 173, 19)
                       : J == 1 ? FColor(55, 16, 18)
                       : J == 4 ? FColor(255, 83, 44)
                                : FColor(214, 23, 13);
            Grass.Vertex(Tip + Out * R + FVector(0, 0, Z), N, {1., T}, C, Out);
        }
        if (I)
            Grass.Strip(Start - 5, 5);
        if (I == 9)
            for (int K = 0; K < 4; K++)
            {
                const int B = Start + K;
                Grass.Indices.Append({B, B - 45, B + 1, B + 1, B - 45, B - 44});
            }
    }
}

void Feather(FSurface &Grass, FVector Root, double Angle, double Height, bool Seed, bool Bloom)
{
    const FVector Axis(cos(Angle), sin(Angle), 0), Side(-sin(Angle), cos(Angle), 0);
    for (int J = 0; J < 10; J++)
    {
        const double T = J / 9.;
        const double Plume = Seed ? FMath::SmoothStep(.53, .8, T) : 0.;
        const double Lean = Bloom ? .07 : Seed ? .32 : .78;
        const FVector Center = Root + Height * (FVector::UpVector * (T - .18 * T * T * Lean) +
                                                Axis * Lean * T * T + FVector(.04, .15, 0) * T * T);
        const double Width = Bloom ? .66 : Seed ? .58 + 2.15 * Plume : 2.25 * (1 - T);
        const int Start = Grass.Points.Num();
        for (int K = -2; K <= 2; K++)
        {
            const double U = -.5 * K;

            FVector P = Center + Side * U * (J == 9 ? .05 : Width) + FVector::UpVector * (.43 * abs(U) * Width);
            FVector N = (FVector::UpVector * .65 - Axis * (1 - T) - Side * (.45 * U)).GetSafeNormal();
            auto Dye = FMath::Lerp(FLinearColor(.078f, .105f, .019f), FLinearColor(.59f, .46f, .112f), T);
            if (Seed)
                Dye = FMath::Lerp(Dye, FLinearColor(.98f, .84f, .51f), Plume);
            Grass.Vertex(P, N, {T, U}, (Dye * (K == 0 ? 1.1 : .88)).ToFColor(true), Side);
        }
        if (J)
            Grass.Strip(Start - 5, 5);
        if (Bloom && J == 9)
            Poppy(Grass, Center, Angle);
    }
}
} // namespace
void Steppe(FSurface &Ground, FSurface &Grass)
{
    Meadow(Ground);
    FRandomStream Rand(74031);
    for (int Side = 0; Side < 4; Side++)
    {
        const FRotator Turn(0, Side * 90., 0);
        for (int I = 0; I < 790; I++)
        {
            const double Margin = 6. + 215 * FMath::Square(Rand.FRand());
            FVector P = Turn.RotateVector({375. + Margin, Rand.FRandRange(-520, 520), 0});
            P.Z = Elevation(P.X, P.Y) - 1.;
            Tuft(Grass, P, FMath::Min(Margin * .85, Rand.FRandRange(9., 33.)), I * 1.53);
        }
        for (int I = 0; I < 166; I++)
        {
            double Margin = 12. + 380 * FMath::Square(Rand.FRand());
            FVector Root = Turn.RotateVector({375. + Margin, Rand.FRandRange(-600, 600), 0});
            Root.Z = Elevation(Root.X, Root.Y) - .8;
            double Height = Rand.FRandRange(27, 82) * FMath::SmoothStep(-28., 58., Margin);
            for (int K = 0; K < 10; K++)
            {
                const double A = 2.4 * K + I;
                const bool Seed = K < 3;
                Feather(Grass, Root + FVector(cos(A), sin(A), 0) * 4., A,
                        Height * Rand.FRandRange(.68, 1.2) * (Seed ? 1.35 : .78), Seed, K == 4 && I % 5 == 0);
            }
            if (I % 4 == 0)
            {
                double R = Rand.FRandRange(4, 17);
                Ground.Oval(Root + Turn.RotateVector({R * 1.4, 0, 0}), {R, R * .73, R * .44}, {130, 104, 78}, 12,
                            FRotator(0, I * 37., 9));
            }
        }
    }
}
} // namespace SnakeArt
