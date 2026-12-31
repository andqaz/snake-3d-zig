// Поднимает плиты на клетках временной стены. Геометрия и баллистика осыпи следуют времени партии.
#include "Models.h"
namespace SnakeArt
{
namespace
{
struct FStoneColors
{
    FColor Rock, Cap, Seam, Chips;
};
constexpr int Facets = 40;
const FStoneColors Palette[Biomes::Count] = {{{79, 80, 69}, {125, 140, 95}, {41, 48, 31}, {156, 154, 127}},
                                             {{157, 73, 40}, {217, 132, 77}, {88, 41, 30}, {234, 164, 94}},
                                             {{59, 79, 101}, {151, 180, 196}, {32, 43, 63}, {187, 211, 225}},
                                             {{168, 99, 50}, {222, 158, 83}, {111, 63, 32}, {251, 192, 116}},
                                             {{122, 91, 61}, {169, 162, 81}, {69, 49, 39}, {225, 182, 119}}};
// Суперэллипс даёт скруглённые углы и плоские стороны по границам клетки.
FVector Rim(int I)
{
    const double A = 2 * UE_DOUBLE_PI * (I % Facets) / Facets;
    const double X = cos(A), Y = sin(A);
    return FVector(X, Y, 0) / pow(pow(X, 10) + pow(Y, 10), .1);
}
void Block(FSurface &M, FVector P, int Biome, double H, int Seed)
{
    const auto &C = Palette[Biome];
    const double Elevation = (48 + 4 * sin(Seed)) * H;
    const bool Sand = Biome == Biomes::Dunes;
    // Продольные сколы переходят в пласты по высоте, верхний край подсыпается песком или мхом.
    for (int J = 0; J <= 17; ++J)
    {
        const int Start = M.Points.Num();
        const bool Top = J >= 13;
        const bool Joint = J == 4 || J == 9;
        const double Radius = Top ? (17 - J) * 5.18 : Joint ? 22.1 : 24.08;
        for (int I = 0; I <= Facets; ++I)
        {
            const FVector D = Rim(I);
            const FVector Face = FVector(pow(D.X, 9), pow(D.Y, 9), 0).GetSafeNormal();
            const FVector Sample = D * (Radius / 24.);
            const double Noise =
                FMath::PerlinNoise3D(FVector(Sample.X * 1.9, Sample.Y * 1.9, Seed + FMath::Min(J, 13) * .26));
            const double Grain = sin(Sample.X * 7.8 + Seed) * cos(Sample.Y * 9.6 + J * .3);
            const double R = Radius * (1 + .028 * Noise + .008 * Grain);
            double Z = Elevation - 53 + J * 4.15 + Noise * 3 + Grain * .85;
            if (Top)
                Z = Elevation + (J == 13 ? -.8 : .45) + Noise * 1.8 * (Radius / 21.);
            Z -= 2.4 * (1 - H);
            const FVector V = P + D * R + FVector::UpVector * Z;
            FVector N = Top ? FVector::UpVector : Face;
            if (J == 12 || J == 13)
                N = (Face + FVector::UpVector * (J == 12 ? .45 : 1.4)).GetSafeNormal();
            if (!Top && (J == 3 || J == 8))
                N = (Face + FVector::UpVector * .48).GetSafeNormal();
            FColor Tint = Joint ? C.Seam : Top ? C.Cap : C.Rock;
            if (Biome == Biomes::Grove && J >= 10 && Noise > .16)
                Tint = FColor(75, 105, 36);
            if (Biome == Biomes::North && Top && Noise > .16)
                Tint = FColor(206, 225, 226);
            const float Shade = float(.94 + .21 * Noise + .07 * Grain + .04 * cos(J * 1.6 + Seed));
            const FVector2D UV =
                Top ? FVector2D(V.X, V.Y) / (Sand ? 111. : 163.) : FVector2D(I * .032, (Z - Elevation) * .008);
            M.Vertex(V, N, UV, (FLinearColor::FromSRGBColor(Tint) * Shade).ToFColor(true),
                     Top ? FVector::ForwardVector : FVector::UpVector ^ Face);
        }
        if (J)
            M.Strip(Start - Facets - 1, Facets + 1);
    }
}
void Crumble(FSurface &M, FVector P, const FSnakeWall &Wall, int Index, int Biome, FRandomStream &Random)
{
    const bool Sand = Biome == Biomes::Dunes;
    const auto &C = Palette[Biome];
    const bool Down = Wall.Age >= Wall.LowerAt;
    const double Age = Wall.Age - (Down ? Wall.LowerAt : 0);
    if (Age > 2.1)
        return;
    const double Offset = Index * .045;
    for (int I = 0; I < (Sand ? 155 : 36); ++I)
    {
        const FVector D = Rim(Random.RandRange(0, Facets - 1));
        const double Start = Random.FRandRange(0, Down ? .8 : 1.22) + Offset;
        const double Size = Sand ? Random.FRandRange(.23, .92) : Random.FRandRange(.68, 2.65);
        const double Speed = Random.FRandRange(12, 51);
        const double Spin = Random.FRandRange(-570, 570);
        const double T = Age - Start;
        if (T < 0 || T > .78)
            continue;
        // Свободное падение, один затухающий отскок, затем погружение в грунт.
        const double Source = Wall.HeightAt(Index, Wall.Age - T) * 43;
        const double Launch = Down ? 18. : Speed * 1.9;
        constexpr double Gravity = 780;
        const double Hit = (Launch + sqrt(Launch * Launch + 2 * Gravity * Source)) / Gravity;
        const double Bounce = FMath::Max(0., T - Hit);
        const double Z = T < Hit ? Source + Launch * T - .5 * Gravity * T * T
                                 : FMath::Max(0., Bounce * (.27 * Gravity * Hit - .5 * Gravity * Bounce));
        const double R = Size * (1 - FMath::SmoothStep(.45, .78, T)) *
                         (Down ? 1 - FMath::SmoothStep(.82, FSnakeWall::Sink, Age) : 1);
        if (R < .04)
            continue;
        const FVector Center = P + D * (24 + Speed * FMath::Min(T, .39)) + FVector::UpVector * (Z + R * .52);
        M.Oval(Center, {R, R * .71, R * .64}, I % 3 ? C.Chips : C.Rock, Sand ? 4 : 6,
               FRotator(Spin * T, Spin, Spin * T * .62));
    }
}
// Полупрозрачный шлейф с мягкими краями. В барханах ветер уносит пыль вдоль поля.
void Plume(FSurface &Dust, FVector P, const FSnakeWall &Wall, int Index, int Biome, FRotator Camera)
{
    const bool Sand = Biome == Biomes::Dunes;
    const bool Down = Wall.Age >= Wall.LowerAt;
    const double Age = Wall.Age - (Down ? Wall.LowerAt : 0);
    if (Age > 2.0)
        return;
    const FVector Right = Camera.RotateVector(FVector::RightVector), Up = Camera.RotateVector(FVector::UpVector);
    for (int I = 0; I < 20; ++I)
    {
        const double T = (Age - (Down ? .32 : 1.24) * fmod(I * .618 + Index * .231, 1.)) / (Down ? .67 : .76);
        if (T <= 0 || T >= 1)
            continue;
        const FVector Center =
            P + Rim(2 * I) * (23 + 12 * T) + FVector(0, Sand ? T * 18 : 0, 3 + T * (12 + 4 * sin(I)));
        const double Radius = (7 + 12 * T) * (Sand ? 1.24 : 1.);
        for (int J = -2; J <= 2; ++J)
        {
            const int Start = Dust.Points.Num();
            for (int K = -2; K <= 2; ++K)
            {
                FColor C = Palette[Biome].Chips;
                C.A = uint8((Sand ? 152 : 109) * sin(T * UE_DOUBLE_PI) *
                            FMath::Square(FMath::Max(0., 1. - (K * K + J * J) * .25)));
                Dust.Vertex(Center + Radius * (Right * (K * .52) + Up * (J * .37)), FVector::UpVector, {0, 0}, C);
            }
            if (J > -2)
                Dust.Strip(Start - 5, 5);
        }
    }
}
} // namespace
void RockWall(FSurface &M, FSurface &Dust, const FSnakeWall &Wall, int Biome, FRotator Camera)
{
    for (int I = 0; I < Wall.Cells.Num(); ++I)
    {
        const FIntPoint Cell = Wall.Cells[I];
        const int Seed = 77 + Cell.X + Cell.Y * 15;
        FRandomStream Random(Seed);
        const FVector P = FSnakeMatch::Point(Cell);
        // До подъёма плит по периметру проступает трещина.
        const double Crack = FMath::SmoothStep(0., .28, Wall.Age) *
                             (1 - FMath::SmoothStep(Wall.LowerAt, Wall.LowerAt + FSnakeWall::Sink, Wall.Age));
        for (int J = 0; J < 2; ++J)
        {
            const int Start = M.Points.Num();
            for (int K = 0; K <= Facets; ++K)
            {
                const FVector D = Rim(K);
                const double R = 24.7 - J * Crack * (2.4 + sin(D.X * 14 + D.Y * 13 + Seed));
                M.Vertex(P + D * R + FVector::UpVector * .42, FVector::UpVector, {K * .06, J * .1},
                         Palette[Biome].Seam);
            }
            if (J)
                M.Strip(Start - Facets - 1, Facets + 1);
        }
        const double H = Wall.Height(I);
        if (H > 0)
            Block(M, P, Biome, H, Seed);
        Crumble(M, P, Wall, I, Biome, Random);
        Plume(Dust, P, Wall, I, Biome, Camera);
    }
}
} // namespace SnakeArt
