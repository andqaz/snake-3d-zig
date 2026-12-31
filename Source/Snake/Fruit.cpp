// Параметрические плоды с рельефной кожурой, семенами, черенками и движением вокруг центра тяжести.
#include "Models.h"
#include "FruitCatalog.h"
namespace Fruits
{
namespace
{
void Cluster(FSurface &M, bool Grapes)
{
    const FVector Joint(0, 0, 39);
    if (Grapes)
    {
        Twig(M, {0, 0, 6}, Joint, 1.05);
        for (int I = 0; I < 18; I++)
        {
            const double A = I * 2.39996, T = I / 17., R = 12.3 * sqrt(T);
            const FVector P(R * cos(A), R * sin(A), 7.2 + 25 * T + 1.15 * sin(6 * A));
            Twig(M, P, {0, 0, P.Z + 5}, .47);
            const double W = 6.15 + .61 * cos(A);
            M.Oval(P, {W, W, 7.1}, {uint8(73 + 17 * sin(A)), 44, uint8(115 + 16 * cos(4 * A))}, 22);
        }
        for (int I = -2; I <= 2; I++)
            Leaf(M, Joint, .75 + I * .66, 17. - abs(I) * 2.5, .32, .08);
    }
    else
    {
        for (int Sign : {-1, 1})
        {
            const FVector P(0, 11.55 * Sign, 12. + Sign * 1.6);
            const int First = M.Points.Num();
            M.Oval(P, {11.8, 11.65, 11.}, Sign > 0 ? FColor(164, 7, 27) : FColor(204, 14, 32), 40);
            for (int I = First; I < M.Points.Num(); I++)
            {
                auto &Q = M.Points[I];
                const double Z = (Q.Z - P.Z) / 11.;
                Q.X *= 1 + .12 * Z;
                Q.Z -= 3.1 * pow(FMath::Max(Z, 0.), 10.);
            }
            Twig(M, P + FVector(0, 0, 6.5), Joint, .72);
        }
        Leaf(M, Joint, .8, 17, .25, .2);
    }
    Twig(M, Joint, Joint + FVector(1, -1, 4), .94);
}

// Лунки и семянки используют одну и ту же поверхность, включая сужение к кончику.
void Strawberry(FSurface &M)
{
    auto Point = [](double T, double A) {
        double Z = sin(T), Radius = (16.7 + 7.4 * Z) * cos(T) * (1 + .018 * sin(5 * A));
        return FVector(Radius * cos(A), Radius * sin(A), 20 * (1 + Z) - 3.3 * pow(FMath::Max(Z, 0.), 8.));
    };
    constexpr int Rings = 12, Columns = 161;
    for (int J = 0; J <= 100; J++)
    {
        const double T = UE_DOUBLE_PI * (J / 100. - .5);
        const int Base = M.Points.Num();
        for (int I = 0; I < Columns; I++)
        {
            double A = UE_DOUBLE_PI * 2 * I / (Columns - 1);
            FVector P = Point(T, A);
            const FVector Across(-sin(A), cos(A), 0);
            const FVector Along = (Point(T + .001, A) - Point(T - .001, A)).GetSafeNormal();
            FVector N = (Across ^ Along).GetSafeNormal();
            const int Row = FMath::Clamp(FMath::RoundToInt((T + 1.25) / .21), 0, Rings - 1);
            double B = -1.25 + .21 * Row;
            const int Num = FMath::Max(5, FMath::RoundToInt(Point(B, 0).X * 1.37));
            const double D = FMath::UnwindRadians((A - Row * 2.4) * Num) / Num;
            double X = D * P.Size2D(), Y = (T - B) * 17.;
            const double Pit = exp(-1.1 * X * X - .63 * Y * Y);
            P -= N * (.61 * Pit);
            N = (N - (Across * X + Along * (.65 * Y)) * Pit).GetSafeNormal();
            auto C = FLinearColor::FromSRGBColor({225, 13, 23}) * (.91 + .12 * sin(3 * A + T) - .48 * Pit);
            C.G += .065f * float(pow(FMath::Max(0., sin(T)), 6));
            M.Vertex(P, N, {I / 160., J / 100.}, C.ToFColor(true), Across);
        }
        if (J)
            M.Strip(Base - Columns, Columns);
    }
    for (int Row = 0; Row < Rings; Row++)
    {
        const double T = -1.25 + .21 * Row;
        const int Num = FMath::Max(5, FMath::RoundToInt(Point(T, 0).X * 1.37));
        for (int I = 0; I < Num; I++)
        {
            const double A = Row * 2.4 + I * 2 * UE_DOUBLE_PI / Num;
            const FVector Along = (Point(T + .001, A) - Point(T - .001, A)).GetSafeNormal();
            const FVector N = FVector(-sin(A), cos(A), 0) ^ Along;
            M.Oval(Point(T, A) - N * .26, {.78, .39, .33}, {243, 176, 69}, 10, Along.Rotation());
        }
    }
    for (int I = 0; I < 9; I++)
        Leaf(M, {0, 0, 37.4}, I * .698, 13. + 1.7 * cos(I * 4.), .175, -.13 + .08 * cos(I));
    Twig(M, {0, 0, 35.}, {2, 1, 44}, 1.04);
}
void Pome(FSurface &M, Kind K)
{
    const bool Pear = K == Kind::Pear, Orange = K == Kind::Orange, Plum = K == Kind::Plum;
    const FColor BaseColors[] = {{235, 27, 16}, {209, 223, 43}, {235, 12, 34}, {255, 132, 8}, {131, 48, 143}};
    const double H = Pear ? 24 : Plum ? 20 : 18;
    constexpr int W = 65;
    for (int J = 0; J <= 40; J++)
    {
        double V = J / 40., A = UE_DOUBLE_PI * (V - .5), Z = sin(A);
        int Base = M.Points.Num();
        for (int I = 0; I < W; I++)
        {
            double U = I / 64., B = U * 2 * UE_DOUBLE_PI;
            double R = 19 + .45 * sin(5 * B) + Z * 1.6;
            if (Pear)
                R = 14.4 - 6.8 * Z + 2.3 * cos(5 * Z + 1.38);

            if (Plum)
                R = 16 - 1.8 * pow(FMath::Max(0., cos(B)), 28);
            const double Grain = sin(37 * B + J) * cos(24 * A + B * 14);
            if (Orange)
                R = 19 + Grain * .33;
            FVector N(cos(B) * cos(A), sin(B) * cos(A), Z);
            FVector P = N * FVector(R, R, H) + FVector(0, 0, H - (K == Kind::Apple ? 5. : 1.4) * pow(Z, 13));
            // Микрорельеф кожуры меняет блик при повороте плода.
            double Rough = Orange ? .067 : .013;
            N = (N + FVector(Grain, sin(31 * A + 11 * B), cos(22 * B - 19 * A)) * Rough).GetSafeNormal();
            auto Tint = FLinearColor::FromSRGBColor(BaseColors[int(K)]) * (.84 + .17 * V + .10 * Grain);
            if (Pear || K == Kind::Apple)
                Tint.G += .011f * float(1 + sin(13 * B + A));
            if (Pear)
                Tint.R += .18f * float(FMath::Max(0., sin(B)) * V);
            if (K == Kind::Apple)
                Tint.G += .08f * float(pow(FMath::Max(0., cos(B + .5)), 4) * V);
            M.Vertex(P, N, {U, V}, Tint.ToFColor(true), {-sin(B), cos(B), 0});
        }
        if (J)
            M.Strip(Base - W, W);
    }
    const double Top = H * 2 - (K == Kind::Apple ? 5. : 1.4);
    const FVector Tip(2, 1, Top + (Orange ? 3. : 10.));
    Twig(M, {0, 0, Top - 1}, Tip, Orange ? 1.55 : 1.15);
    if (Orange)
        for (int I = 0; I < 5; I++)
            Leaf(M, {0, 0, Top + .4}, I * 1.257, 4, .38, -.03);
    Leaf(M, Tip, 1.02, Orange ? 12 : 16, .245, .23);
    if (K == Kind::Apple || Pear)
        Calyx(M, {0, 0, K == Kind::Apple ? 4.9 : 1.3}, -FVector::UpVector, 2.1, {108, 66, 23});
}
} // namespace
} // namespace Fruits
namespace SnakeArt
{
void Fruit(int Kind, int Biome, FSurface &M)
{
    const int First = M.Points.Num();
    using E = Fruits::Kind;
    check(Biome >= 0 && Biome < Biomes::Count && Kind >= 0 && Kind < Fruits::Count);
    const E Species = Fruits::Catalog[Biome][Kind];
    switch (Species)
    {
    case E::Sievers:
    case E::Hawthorn:
    case E::Barberry:
    case E::MeyerCurrant:
    case E::WildApricot:
    case E::WildRowan:
    case E::Nedzvetsky:
        Fruits::SteppeFruit(M, Species);
        break;
    case E::Strawberry:
        Fruits::Strawberry(M);
        break;
    case E::Apple:
    case E::Pear:
    case E::Orange:
    case E::Plum:
        Fruits::Pome(M, Species);
        break;
    case E::Grapes:
    case E::Cherry:
        Fruits::Cluster(M, Species == E::Grapes);
        break;
    case E::Raspberry:
    case E::Blackberry:
    case E::Cloudberry:
    case E::Bilberry:
    case E::Lingonberry:
    case E::Cranberry:
    case E::Rowan:
    case E::Buckthorn:
    case E::Crowberry:
        Fruits::Berries(M, Species);
        break;
    default:
        Fruits::DryFruit(M, Species);
    }
    // При одновременном крене 7° и тангаже 6° горизонтальное смещение
    // верхушки ограничено 0,161 её высоты. Масштаб вычисляем один раз при смене плода.
    const double Limit = FSnakeMatch::Pitch * .49;
    double Reach = Limit;
    for (int I = First; I < M.Points.Num(); ++I)
        Reach = FMath::Max(Reach, M.Points[I].Size2D() + .161 * abs(M.Points[I].Z));
    if (Reach > Limit)
        for (int I = First; I < M.Points.Num(); ++I)
            M.Points[I] *= Limit / Reach;
    if (Biome == Biomes::Dunes)
    {
        // Песок оседает в основании и на наветренной стороне, оставаясь на кожуре при повороте.
        FRandomStream Seed(501 + Kind);
        const int End = M.Points.Num();
        for (int I = First; I < End; I++)
        {
            const FVector V = M.Points[I], N = M.Normals[I];
            const float Coat = FMath::Clamp(
                .68 - .019 * V.Z - .19 * N.Y + .21 * sin(.53 * V.X + .47 * V.Z) + Seed.FRand() * .25, 0., .84);

            const FColor Base = M.Colors[I];
            M.Colors[I] = FMath::Lerp(FLinearColor(Base.R / 255.f, Base.G / 255.f, Base.B / 255.f),
                                      FLinearColor(.88f, .48f, .15f), Coat * Coat)
                              .ToFColor(false);
            if (Seed.FRand() < Coat * FMath::Min(.48, 2300. / (End - First)))
                M.Oval(V + N * .11, {.32, .28, .24}, {244, 193, 119}, 6);
        }
    }
}
} // namespace SnakeArt
