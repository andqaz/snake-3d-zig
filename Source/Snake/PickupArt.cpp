/**
 * Динамические модели предметов. Собирает в сетках Habitat глянцевую оболочку,
 * украшения выбранного мира и светящиеся искры по игровому времени Match.
 */
#include "Models.h"

namespace
{
struct FFinish
{
    FColor Heart, Metal, Trim;
};

const FFinish Finishes[Biomes::Count] = {
    {{244, 29, 69}, {26, 54, 50}, {114, 225, 76}},   {{255, 66, 39}, {54, 33, 39}, {255, 139, 61}},
    {{235, 39, 117}, {34, 55, 92}, {126, 231, 255}}, {{224, 24, 61}, {70, 43, 28}, {255, 202, 90}},
    {{241, 29, 94}, {43, 42, 34}, {244, 191, 81}},
};

FVector Outline(double A)
{
    const double S = sin(A);
    return {2 + 13 * cos(A) - 5 * cos(2 * A) - 2 * cos(3 * A) - cos(4 * A), 16 * S * S * S, 0};
}

void Heart(FSurface &M, FColor Tint, FColor Trim, int World)
{
    const int Steps = World == Biomes::North ? 24 : 56;
    for (int J = 0; J <= 20; ++J)
    {
        const int Start = M.Points.Num();
        const double B = (J / 20. - .5) * PI;
        for (int I = 0; I <= Steps; ++I)
        {
            const double A = (I + .5) * 2 * PI / Steps;
            const FVector Edge = Outline(A);
            const FVector T = (Outline(A + .01) - Outline(A - .01)).GetSafeNormal();
            const FVector P = Edge * cos(B) + FVector::UpVector * (10 * sin(B));
            const FVector N = (T ^ (FVector::UpVector * (10 * cos(B)) - Edge * sin(B))).GetSafeNormal();
            M.Vertex(P, N, {I / double(Steps), J / 20.}, J == 9 || J == 11 ? Trim : Tint, T);
        }
        if (J)
            M.Strip(Start - Steps - 1, Steps + 1);
    }
    M.Oval({6, -7, 8.4}, {3.6, 1.45, .85}, {255, 210, 198}, 12, FRotator(-19, -33, 0));
}

void Bomb(FSurface &M, FSurface &Glow, const FFinish &Style, double Time, double Left)
{
    M.Oval({}, {15, 15, 15}, Style.Metal, 28);
    M.Oval({}, {15.35, 15.35, 3.5}, Style.Trim, 24);
    const FVector Axis(.8, .48, .36);
    M.Oval(Axis * 14, {4, 5, 5}, Style.Trim, 16, Axis.Rotation());
    FVector Tip;
    for (int I = 0; I <= 10; ++I)
    {
        const double U = I * .1 * (.55 + .45 * Left / 8.);
        Tip = Axis * 17 + FVector(3 * sin(PI * U), 10 * U, 5 * U);
        M.Oval(Tip, {1.35, 1.35, 1.35}, I % 2 ? FColor(179, 101, 33) : FColor(255, 208, 115), 6);
    }
    Glow.Oval(Tip, {2.3, 2.3, 2.3}, {255, 151, 31}, 8);
    for (int I = 0; I < 9; ++I)
    {
        const double T = FMath::Frac(Time * 5 + I * .37), A = I * 2.4;
        const FVector D(cos(A), sin(A), .45);
        Glow.Oval(Tip + D * (T * 8), {1.8 - T, .52, .52}, {255, 205, 68}, 6, D.Rotation());
    }
    // Контрастная метка опасности обращена к камере, а не к горизонту.
    const FColor Warning(255, 75, 43);
    M.Oval({-2, 0, 15}, {6.3, 1.95, 1.2}, Warning, 14, FRotator(8, 0, 0));
    M.Oval({-11, 0, 10.7}, {2, 2, 1.5}, Warning);
}

// Ободок карманных часов, эмалевый циферблат и заводная головка.
void PocketWatch(FSurface &M, FSurface &Glow, const FFinish &Style, double Age, double Left)
{
    const FColor Gold(248, 166, 42), Ink(21, 39, 62);
    M.Oval({}, {16, 16, 5}, Style.Metal, 32);
    M.Oval({0, 0, 4}, {14, 14, 1.2}, {255, 244, 199}, 32);
    M.Oval({16, 0, 0}, {3, 3.6, 2.4}, Gold, 14);
    for (int I = 0; I <= 48; ++I)
    {
        const double A = I * PI / 24.;
        const FVector Radial(cos(A), sin(A), 0), Tangent(-sin(A), cos(A), 0);
        const int Start = M.Points.Num();
        for (int J = 0; J <= 10; ++J)
        {
            const double B = J * PI / 5.;
            const FVector N = Radial * cos(B) + FVector::UpVector * sin(B);
            M.Vertex(Radial * 14.4 + FVector(0, 0, 3) + N * 2.1, N, {I / 48., J / 10.}, J == 3 ? Style.Trim : Gold,
                     Tangent);
        }
        if (I)
            M.Strip(Start - 11, 11);
    }
    for (int I = 0; I < 12; ++I)
    {
        const double A = I * PI / 6.;
        M.Oval({10.7 * cos(A), 10.7 * sin(A), 4.85}, {I % 3 ? .86 : 1.48, .64, .45}, Ink, 8,
               FRotator(0, I * 30, 0));
    }
    auto Hand = [&](double Angle, double Length, double Width, double Height, FColor Tint) {
        const FRotator R(0, Angle, 0);
        M.Oval(R.Vector() * (Length * .45) + FVector(0, 0, Height), {Length * .58, Width, .58}, Tint, 12, R);
    };
    Hand(-60 + 3 * Age, 7, 1.34, 5.6, Ink);
    Hand(60 + 36 * Age, 10, .95, 6.2, Ink);
    Hand(360 * Age / FSnakeMatch::ClockLifetime, 11, .53, 6.8, {231, 44, 18});
    M.Oval({0, 0, 7.3}, {1.8, 1.8, 1}, Gold);
    // Световые метки гаснут по одной за секунду.
    for (int I = 0; I < FMath::CeilToInt(Left); ++I)
    {
        const double A = -I * 2 * PI / FSnakeMatch::ClockLifetime;
        Glow.Oval({14.4 * cos(A), 14.4 * sin(A), 5.15}, {.9, .9, .65}, Style.Trim, 8);
    }
}

void Ornament(FSurface &M, int World, FColor Trim)
{
    if (World == Biomes::Grove)
    {
        for (int Sign : {-1, 1})
            M.Oval({13, Sign * -5., 3}, {7, 2.7, 1.2}, Trim, 12, FRotator(22, Sign * -36, 0));
    }
    else if (World == Biomes::Steppe)
    {
        for (int I = 0; I < 8; ++I)
            M.Oval({9. + I, -9. - .67 * I + (I % 2) * 2, 6}, {2.7, 1.1, .85}, Trim, 8,
                   FRotator(0, I % 2 ? 12 : -78, 0));
    }
    else
    {
        FRandomStream R(127);
        const bool Sand = World == Biomes::Dunes;
        for (int I = 0; I < (Sand ? 44 : 5); ++I)
        {
            const double A = R.FRandRange(0, 2 * PI);
            const FVector P =
                Sand ? FVector(cos(A) * 14, sin(A) * 14, R.FRandRange(-3, 5)) : FVector(10. + I, -11 + I * 1.6, 4);
            M.Oval(P, Sand ? FVector(.84) : FVector(4, 1.6, 1.7), Trim, 6, FRotator(29, A * 55, 0));
        }
    }
}
} // namespace

void SnakeArt::Pickups(const FSnakeMatch &G, int World, FSurface &Details, FSurface &Light)
{
    const auto &Style = Finishes[World];
    for (const auto *Item : {&G.Heart, &G.Bomb, &G.Clock})
    {
        if (Item->Left <= 0)
            continue;
        const bool Hazard = Item == &G.Bomb;
        const bool Watch = Item == &G.Clock;
        const double Age = (Watch ? FSnakeMatch::ClockLifetime : Hazard ? 8. : 10.) - Item->Left;
        const double Beat = 7 * Age + 4 * FMath::Square(FMath::Max(0., 2. - Item->Left));
        const double Pulse = FMath::Pow(.5 + .5 * cos(Beat), 5.);
        const double Catch = G.IntakeAt(Item->Cell);
        const double Size =
            (.99 + Pulse * (Hazard ? .055 : .14)) * FMath::SmoothStep(0., .24, Age) * (1 - .96 * Catch);
        if (Size < .01)
            continue;
        const FVector Center = FMath::Lerp(FSnakeMatch::Point(Item->Cell), G.Link(0), Catch) +
                               FVector::UpVector * (20 + 2.2 * sin(4 * Age));
        const FQuat Q = FRotator(23 + 5 * sin(3 * Age), 12 * sin(2.4 * Age), 7 * cos(3 * Age)).Quaternion();
        const int Start = Details.Points.Num(), FirstLight = Light.Points.Num();
        if (Watch)
            PocketWatch(Details, Light, Style, Age, Item->Left);
        else if (Hazard)
            Bomb(Details, Light, Style, Age, Item->Left);
        else
            Heart(Details, Style.Heart, Style.Trim, World);
        if (!Watch)
            Ornament(Details, World, Style.Trim);
        auto Transform = [&](FSurface &M, int First) {
            for (int I = First; I < M.Points.Num(); ++I)
            {
                M.Points[I] = Center + Q.RotateVector(M.Points[I] * Size);
                M.Normals[I] = Q.RotateVector(M.Normals[I]);
                M.Tangents[I].TangentX = Q.RotateVector(M.Tangents[I].TangentX);
            }
        };
        Transform(Details, Start);
        Transform(Light, FirstLight);
    }
}
