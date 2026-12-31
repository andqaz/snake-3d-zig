// Непрерывная поверхность змеи. Кубическая кривая сглаживает маршрут, кольца задают профиль головы и хвоста.
#include "Models.h"
namespace SnakeArt
{
namespace
{
// Сглаживаем неподвижные углы маршрута, затем сдвигаем кольца по нему.
// При интерполяции уже движущихся звеньев изгиб менял длину дважды за клетку.
FVector SkinPath(const FSnakeMatch &G, double S)
{
    const double Along = S - G.Fraction;
    const int I = FMath::Clamp(FMath::RoundToInt(Along), 0, G.Cells.Num() - 1);
    const FIntPoint Center = G.Cells[I];
    const FVector In = FSnakeMatch::Point(I ? Center - G.Cells[I - 1] : G.Direction * -1);
    const FVector Out = G.Cells.IsValidIndex(I + 1) ? FSnakeMatch::Point(G.Cells[I + 1] - Center) : In;
    const double U = Along - I;
    const double Blend = .5 * FMath::Square(FMath::Max(0., U + .5));
    return FSnakeMatch::Point(Center) + In * U + (Out - In) * Blend;
}

// Бегущая волна от шеи к хвосту. Фаза привязана к пути и замирает на паузе.
double Slither(const FSnakeMatch &G, int Biome, double S)
{
    const double Pace = Biome == Biomes::Steppe   ? 1.36
                        : Biome == Biomes::Canyon ? 1.27
                        : Biome == Biomes::North  ? 1.64
                                                  : 1.48;
    const double Phase = (Biome == Biomes::North ? 2.82 : 2.44) * S - Pace * G.DistanceTravelled;
    const double Fade =
        FMath::SmoothStep(0., .38, G.DistanceTravelled) * (1 - FMath::SmoothStep(0., .45, G.DefeatAge));
    return Fade * (.88 * sin(Phase) + .12 * sin(1.72 * Phase + .37));
}
} // namespace
FFeedPose Feeding(int Biome, const FSnakeMatch &G, double Time)
{
    double Approach = 0;
    if (G.Phase == FSnakeMatch::EPhase::Moving || G.Phase == FSnakeMatch::EPhase::Pause)
        for (int I = 1; I <= 3; ++I)
            if (G.Cells[0] + G.Direction * I == G.Food)
                Approach = 3 - I + G.Fraction;
    const double Fall = G.Phase == FSnakeMatch::EPhase::Dead ? FMath::SmoothStep(0., .62, G.DefeatAge) : 0;
    const double Jolt = Fall > 0 ? sin(G.DefeatAge * 24) * exp(-G.DefeatAge * 4) : 0;
    const bool Viper = Biome == Biomes::Canyon || Biome == Biomes::Steppe;
    const bool North = Biome == Biomes::North;
    const double Windup = FMath::SmoothStep(.36, 1.68, Approach);
    const double Strike = FMath::SmoothStep(Viper ? 1.78 : 1.57, 2.26, Approach);
    const double Relax = 1 - FMath::SmoothStep(2.36, 3., Approach);
    const double Intake = G.Catch();
    const double Jaw =
        FMath::SmoothStep(Viper ? 1.45 : 1.22, 2.04, Approach) * (1 - FMath::SmoothStep(2.46, 3., Approach));
    // Пик растяжения проходит через щёки в момент перехода на новую клетку.
    const double Throat =
        FMath::Max(FMath::SmoothStep(.45, 1., Intake), 1 - FMath::SmoothStep(.02, .25, G.BiteAge));
    const FVector Back = (G.Link(1) - G.Link(0)).GetSafeNormal();
    const FVector Side = FVector::UpVector ^ Back;
    const double Raise = (Viper ? 17. : North ? 10. : 14.) * Windup * (1 - .65 * Strike) * Relax;
    const double Pull = (Windup * (Viper ? 13. : 8.) * (1 - Strike) - Strike * (Viper ? 10. : 6.)) * Relax;
    const FVector Center =
        G.Link(0) + Back * (7 * Jolt + Pull) + Side * (5 * Jolt + (North ? -5. : 3.) * Windup * (1 - Strike)) +
        FVector::UpVector * (19 + (1 - Fall) * .65 * sin(Time * 1.7) - 8 * Fall + Raise + 4 * Throat);
    const double Sway = Slither(G, Biome, 0) * (1 - Windup) * (1 - Throat);
    const FVector Heading = (Back + Side * (Sway * .039)).GetSafeNormal();
    return {Center + Side * (Sway * 1.45), Heading, Jaw, Intake, Throat};
}
void Reptile(int Biome, const FSnakeMatch &G, double Time, const FFeedPose &Pose, FSurface &Skin,
             FSurface &Details)
{
    const double Fall = G.Phase == FSnakeMatch::EPhase::Dead ? FMath::SmoothStep(0., .62, G.DefeatAge) : 0;
    const double Jolt = Fall > 0 ? sin(G.DefeatAge * 24) * exp(-G.DefeatAge * 4) : 0;
    const double End = G.Cells.Num() - 1;
    const double Tail = End - (G.Score > 0 ? 1 - FMath::SmoothStep(0., .24, G.BiteAge) : 0.);
    const bool Horns = Biome == Biomes::Canyon;
    const bool Frost = Biome == Biomes::North;
    const bool Steppe = Biome == Biomes::Steppe;
    const double WidthFactor = Steppe ? 1.055 : Horns ? 1.1 : Frost ? .89 : 1.;
    const FColor Main = Steppe  ? FColor(172, 143, 104)
                        : Horns ? FColor(184, 107, 61)
                        : Frost ? FColor(137, 156, 166)
                                : FColor(76, 145, 64);
    const FColor Ink = Steppe  ? FColor(48, 32, 28)
                       : Horns ? FColor(85, 32, 17)
                       : Frost ? FColor(26, 53, 79)
                               : FColor(22, 55, 31);
    const FColor Light = Steppe  ? FColor(223, 195, 141)
                         : Horns ? FColor(255, 202, 126)
                         : Frost ? FColor(217, 243, 239)
                                 : FColor(208, 199, 112);
    auto Path = [&](double S) { return SkinPath(G, S); };
    const FVector Up = FVector::UpVector;
    SerpentHead(Biome, Pose,
                (1 - Fall) * (1 - Pose.Jaw) * (1 - Pose.Throat) * pow(FMath::Max(0., sin(Time * 3.2)), 6), Skin,
                Details);

    constexpr int Around = SerpentSides;
    auto Ring = [&](FVector P, FVector T, double Width, double Height, double S) {
        FVector Y = Up ^ T;
        Width = FMath::Min(Width * WidthFactor, FSnakeMatch::Pitch * .48);
        int Base = Skin.Points.Num();
        for (int J = 0; J <= Around; J++)
        {
            double U = double(J) / Around, A = U * PI * 2;
            FVector Normal = (Y * cos(A) + Up * sin(A)).GetSafeNormal();
            FVector Pos = P + Y * (Width * cos(A)) + Up * (Height * sin(A));
            double H = sin(A), L = cos(A);
            FColor C = Main;
            double Wave = sin(S * 5.4);
            if (Steppe)
            {
                const double Zig = .32 * asin(sin(6.2 * S));
                const double D = abs(L - Zig);
                if (H > 0 && D < .37)
                    C = D < .26 ? Ink : Light;
                if (abs(H - .21) < .23 && cos(12.4 * S + L) > .28)
                    C = Ink;
            }
            else if (Horns)
            {
                double Diamond = fabs(L) + fabs(Wave) * .97;
                if (H > 0 && Diamond < 1.05)
                    C = Diamond < .79 ? Ink : Light;
                if (H < .35 && cos(10.8 * S) > .35)
                    C = Ink;
            }
            else if (Frost)
            {
                double Line = fabs(L - .53 * asin(Wave) * .64);
                if (H > 0 && Line < .48)
                    C = Line < .34 ? Ink : Light;
                if (H < .31 && cos(S * 10) > .05)
                    C = Ink;
            }
            else
            {
                if (cos(5.2 * S + 2.3 * H + L) > .24)
                    C = Ink;
                if (fabs(H - .18) < .085 || (cos(5.2 * S + 2.3 * H + L) > .86 && sin(16 * A + S) > .1))
                    C = Light;
            }
            if (H < -.39)
                C = FColor(241, 218, 155);
            Skin.Vertex(Pos, Normal, {S * .56, U}, C, T);
        }
        Skin.Strip(Base - Around - 1, Around + 1);
    };
    for (int K = 10; K <= End * 15; K++)
    {
        double S = K / 15.;
        FVector P = Path(FMath::Min(S, Tail)),
                T = (Path(FMath::Min(End, S + .01)) - Path(S - .01)).GetSafeNormal();
        double R = (12 + (Horns ? 6. : 3.) * FMath::Min(1., (S - .5) * .64)) *
                   FMath::Min(1., pow(FMath::Max(0., Tail - S) / FMath::Min(4., Tail * .68), .67));
        // Волна растяжения глотки проходит по телу после каждого укуса.
        const double Start = FMath::SmoothStep(.54, 1., Pose.Intake) * exp(-FMath::Square((S - .42) / .56));
        const double Travel = exp(-FMath::Square((S - .42 - G.BiteAge * (Frost ? 4.3 : 5.2)) / .56)) *
                              (1 - FMath::SmoothStep(.22, .85, G.BiteAge));
        const double Pulse = FMath::Max(Start, Travel) * FMath::SmoothStep(0., .85, End - S);
        R += 9.8 * Pulse;
        R *= 1 - .19 * Fall + .09 * Jolt * cos(3 * S);
        P.Z = R * .84 + 1;
        // В повороте исходная кривая уже смещена к соседнему звену.
        // Резервируем ширину тела, включая проходящий по шее плод.
        const double Bend = (Path(FMath::Min(End, S + .5)) - 2 * P + Path(S - .5)).Size2D();
        const double Straight = 1 - FMath::SmoothStep(.4, 6., Bend);
        const double Limit = FMath::Max(0., FSnakeMatch::Pitch * .5 - 1. - R * WidthFactor);
        const double Amplitude = FMath::Min(Limit, Horns ? 5.5 : Frost ? 7.2 : 6.8) * Straight;
        const double Idle = G.Phase == FSnakeMatch::EPhase::Ready ? 1.8 * sin(S * 2.9 - Time * 2) : 0;
        const double Shift = (Amplitude * Slither(G, Biome, S) + Idle) * FMath::SmoothStep(0., .38, Tail - S);
        P += (Up ^ T) * Shift;
        const double Slope =
            Amplitude * (Slither(G, Biome, S + .02) - Slither(G, Biome, S - .02)) / (.04 * FSnakeMatch::Pitch);
        T = (T + (Up ^ T) * Slope).GetSafeNormal();
        const double Neck = 1 - FMath::SmoothStep(.5, 1.34, S);
        P = FMath::Lerp(P, Pose.Center + Pose.Back * (S * FSnakeMatch::Pitch) + Up * (Pulse * 4), Neck);
        T = FMath::Lerp(T, Pose.Back, Neck).GetSafeNormal();
        Ring(P, T, R, R * .84, S);
    }
}
} // namespace SnakeArt
